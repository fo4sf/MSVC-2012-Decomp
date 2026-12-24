// Vectoriser: splits a counted loop in two, one that takes `count` iterations at a time and a copy that does the rest, and
// tests in front of the first whether it has anything to do.
// build: ltcg
#include "loop_split_b204.h"

struct ThreadState {
    char field_8[0x10734];
    int profile;                        // 0x1073c; 2: a profile is in use
    char field_10740[0x1c];
    int field_1075c;
    char field_10760[0x114e4 - 0x10760];
    int field_114e4;
};
struct ThreadBlock { int field_0[2]; ThreadState state; };
__declspec(thread) ThreadBlock tls_0;
#define tls tls_0.state

extern const unsigned char TupCCInverse[];

char *getmem(unsigned pool, unsigned size);
tagSYMBOL *newlabel();
int FgNumberBlocksHelper(tagFLOWGRAPH *graph, tagSYMBOL *symbol, int);
void SymSetSyDef(tagSYM *sym, Tuple *def);
void VNF_ConstructDoLoopGraphHelper(Tuple *loop);
void VNF_CopyDebugTagsAndRegion(Tuple *to, Tuple *from);
void VNF_IncrementalUpdateFlowGraphForDoLoop(tagFUNC *func, Tuple *loop);

// Its own file: tuple/instrblock.cpp. The body stands here because the caller keeps edx over the call
// (docs/codegen.md, Calls and the whole-program link).
__declspec(noinline) tagBLOCK *Tuple::FindBlock(Tuple *t)
{
    do {
        if (t->kind == KIND_BLOCK)
            return t->block;
        t = t->prev;
    } while (t);
    return 0;
}

// Its own file: tupleType/init.cpp. The body shows that the alignment is not read.
__declspec(noinline) void TupleType::Init(TyBaseType base, unsigned short size, TyFEAlign)
{
    bits = (size & 0xfff) | ((base & 0x1f) << 12);
}

// A second caller with another base type, so that the link does not take the first one's for a constant.
TupleType TypeOfSize(TyBaseType base, unsigned short size)
{
    return TupleType(base, size, TYFE_DEFAULT);
}

static __forceinline void Link(tagBLOCK *a, tagBLOCK *b)
{
    a->next = b;
    b->prev = a;
}

static __forceinline void SetDef(tagSYM *sym, Tuple *def)
{
    if (!sym->base->next)
        sym->def = def;
    else
        SymSetSyDef(sym, def);
}

static __forceinline tagBLOCK *LastBlock(Tuple *loop) { return Tuple::FindBlock(loop->loop->exitEnd->prev); }

// @ 0x101a6a10 forced 0,1,2,3,5,20,23,26/4,6,7,8,9,10,11,12,13,14,15,16,17,18,19,21,22,24,25; frame align pad; reg t1042 ecx; reg t1053 eax; reg t1057 eax; reg t1094 ecx
Tuple *sub_101a6a10(tagFUNC *func, Tuple *loop, int count)
{
    LoopInfo *info = loop->loop;
    info->field_14 = Tuple::Copy(info->upper, MEMPOOL_0);
    tls.field_114e4 = 0;
    Tuple *copy = Tuple::Copy(loop, MEMPOOL_0);
    loop->loop->field_44 = true;
    copy->loop->field_44 = true;
    Tuple::InsertAfter(loop, copy);

    // The copy's blocks go behind the loop's.
    tagBLOCK *block = Tuple::FindBlock(loop);
    tagBLOCK *after = LastBlock(loop)->next;
    tagBLOCK *copyBlock = VNF_InsertStmtBlock(func, block, copy);
    VNF_IncrementalUpdateFlowGraphForDoLoop(func, copy);
    Link(block, loop->loop->entry->block);
    Link(LastBlock(loop), copyBlock);
    Link(copyBlock, copy->loop->entry->block);
    Link(LastBlock(copy), after);
    copyBlock->last = copy->next;
    copy->loop->sibling = loop->loop->sibling;
    loop->loop->sibling = copy;
    copy->loop->outer = loop->loop->outer;
    VNF_ConstructDoLoopGraphHelper(copy);

    // The copy starts where the loop stops.
    if (!loop->dst)
        Tuple::AppendDst(loop, Tuple::Copy(loop->loop->iv, MEMPOOL_0));
    Tuple *start = Tuple::Copy(loop->dst, MEMPOOL_0);
    copy->loop->lower = start;

    // The loop's new upper bound: upper - trip / count * stride.
    Tuple *upper = Tuple::Copy(loop->loop->upper, MEMPOOL_0);
    TupleType type = upper->type;
    Tuple *stride = Tuple::Copy(loop->loop->stride, MEMPOOL_0);
    Tuple *trip = VNF_GenerateTripCount(loop, type, false, loop);
    __int64 step = count;
    Tuple *divisor = Tuple::MakeIntConst(type, step);
    SetDef(trip->sym, 0);
    Tuple::ChangeToSym(trip);
    Tuple *stepVar = Tuple::MakeTmpVar(type);
    Tuple::MakeUnary(OP_ASSIGN, type, stepVar, divisor, Tuple::InsertBefore, loop);
    Tuple *where = loop->loop->entryEnd;
    Tuple *rest = Tuple::MakeTmpBinary(OP_DIV, type, trip, stepVar, Tuple::InsertBefore, where);
    Tuple *times = rest->dst;
    rest = Tuple::MakeTmpBinary(OP_MUL, type, times, Tuple::Copy(stride, MEMPOOL_0), Tuple::InsertBefore, where);
    Tuple *bound = Tuple::MakeTmpVar(type);
    bound = Tuple::MakeBinary(OP_SUB, type, bound, upper, rest->dst, Tuple::InsertBefore, where);
    info = loop->loop;
    info->upper = Tuple::Copy(bound->dst, MEMPOOL_0);
    loop->loop->upperDef = bound;
    loop->loop->divisor = divisor;
    loop->loop->tripCount = stepVar;
    loop->loop->stride = Tuple::MakeIntConst(loop->loop->upper->type, step);
    VNF_InsertStmtBlock(func, block, loop);
    VNF_InsertStmtBlock(func, Tuple::FindBlock(copy), copy);
    FgNumberBlocksHelper(func->graph, func->symbol, 1);

    if (tls.profile == 2 && !tls.field_1075c) {
        LoopCounts *counts = loop->loop->counts;
        if (counts->flags & 0x10)
            counts->count /= step;
        LoopCounts *copyCounts = copy->loop->counts;
        if (copyCounts->flags & 0x10)
            copyCounts->count -= counts->count * step;
        if (copy->loop->field_38) {
            LoopCounts *branch = copy->loop->branchCounts;
            if (branch->flags & 0x10 && counts->entries > 0) {
                if (!branch->count)
                    branch->count = 1;
                if (!branch->entries)
                    branch->entries = 1;
            }
        }
    }

    // Straight to the copy when the loop would not run at all.
    Tuple *label = Tuple::MakeLabel(newlabel());
    Tuple::InsertBefore(copy, label);
    VNF_InsertStmtBlock(func, Tuple::FindBlock(label), copy);
    tagBLOCK *test = Tuple::FindBlock(loop);
    Tuple *before = VNF_InsertStmtBlock(func, test, test->first->next)->first;
    info = loop->loop;
    Tuple *lower = info->lower;
    TupleType compared = info->type;
    Tuple *a = Tuple::ChangeLeafType(Tuple::Copy(lower, MEMPOOL_0), compared);
    Tuple *b = Tuple::ChangeLeafType(Tuple::Copy(upper, MEMPOOL_0), compared);
    Tuple *compare = Tuple::MakeTmpCompare(OP_COMPARE, compared, a, b, Tuple::InsertBefore, before);
    VNF_CopyDebugTagsAndRegion(compare, loop->loop->origin);
    Tuple *branch = Tuple::MakeBranch(OP_BRANCH, TupCCInverse[loop->loop->condition], label, compare->dst, compare,
                                      Tuple::InsertBefore, before);
    VNF_CopyDebugTagsAndRegion(branch, loop->loop->origin);
    if (tls.profile == 2 && loop->loop->branchCounts) {
        branch->counts = (LoopCounts *)getmem(0, sizeof(LoopCounts));
        *branch->counts = *loop->loop->branchCounts;
    }

    // The same when there are fewer than `count` iterations.
    loop->loop->scalarCount = trip;
    Tuple *least = loop->loop->tripCount;
    TupleType wide(TY_2, loop->loop->type.Size(), TYFE_DEFAULT);
    a = Tuple::ChangeLeafType(Tuple::Copy(trip, MEMPOOL_0), wide);
    b = Tuple::ChangeLeafType(Tuple::Copy(least, MEMPOOL_0), wide);
    compare = Tuple::MakeTmpCompare(OP_COMPARE, wide, a, b, Tuple::InsertBefore, before);
    VNF_CopyDebugTagsAndRegion(compare, loop->loop->origin);
    branch = Tuple::MakeBranch(OP_BRANCH, 3, label, compare->dst, compare, Tuple::InsertBefore, before);
    branch->src->next->operandFlags |= 0x4000;
    VNF_CopyDebugTagsAndRegion(branch, loop->loop->origin);
    if (tls.profile == 2 && loop->loop->branchCounts) {
        branch->counts = (LoopCounts *)getmem(0, sizeof(LoopCounts));
        *branch->counts = *loop->loop->branchCounts;
        branch->counts->field_15 = branch->condition & 0x1f;
    }
    return copy;
}
