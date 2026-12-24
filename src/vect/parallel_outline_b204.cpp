// Vectoriser: moves a loop that can run on several threads into a function of its own, and puts a call of the run-time
// library's `C2VectParallel` in its place.
// build: ltcg
#include "loop_split_b204.h"

extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

enum LUR_ANALYSIS_RESULT { LUR_PARALLELIZED = 0 };

struct tagBV {
    struct tagSBV *head;
    int pool : 8;
    unsigned size : 24;
};

class VectorizerDiagnosticManager {
public:
    void QueueParallelizationDiagnostic(Tuple *loop, LUR_ANALYSIS_RESULT why);
};

struct ScopeSymbol {
    char field_0[8];
    unsigned char kind;                 // 8
    char field_9[0x37];
    int field_40;
    char field_44[0x20];
};
struct SymbolChunk {
    SymbolChunk *next;
    ScopeSymbol *end;
    int field_8;
    ScopeSymbol first[1];
};
struct SymbolTable { char field_0[0x10]; SymbolChunk *chunks; };

// The names give the offsets in the thread's block, 8 more than here.
struct ThreadState {
    char field_8[0xb910];
    tagSYMBOL *field_b918;
    char field_b91c[0xebec - 0xb914];
    int *field_ebf4;                    // by symbol set
    tagBV *field_ebf8;
    tagBV *field_ebfc;
    tagBV *field_ec00;
    char field_ec04[0xec34 - 0xebfc];
    unsigned field_ec3c;                // two symbol sets
    unsigned field_ec40;
    char field_ec44[0xf5a8 - 0xec3c];
    VectorizerDiagnosticManager *diagnostics;   // 0xf5b0
    char field_f5b4[2];
    bool field_f5b6;
    char field_f5b7[0xf5d4 - 0xf5af];
    tagBV *written;                     // 0xf5dc
    char field_f5e0[0x10734 - 0xf5d8];
    int profile;                        // 0x1073c; 2: a profile is in use
    char field_10740[0x1152c - 0x10738];
    SymbolTable *symbols;               // 0x11534
};
struct ThreadBlock { int field_0[2]; ThreadState state; };
__declspec(thread) ThreadBlock tls_0;
#define tls tls_0.state

extern TupleType g_103f38a0, g_103f38a4, g_103f38a8;

int sub_101e7ce0(tagFUNC *func, Tuple *loop, tagBV *written, Tuple **badInstr, Tuple **badLeaf, unsigned *unroll);
bool sub_101e8a90(Tuple *loop);
tagBV *BvAllocPbv(tagMEMPOOL pool);
void SbvFreeList(tagBV *);
void SbvSetBit(tagBV *, unsigned long);
void SymSetAddrTaken(tagSYM *);
Tuple *VNF_UnrollLoop(tagFUNC *, Tuple *);
void VNF_InsertZeroTripTest(Tuple *, Tuple *, Tuple *, Tuple *, Tuple *, Tuple *);
tagSYMBOL *libentry(const char *name, int, unsigned long);
tagSYMBOL *OtlRecordOutlineEntry(tagSYMBOL *, char *, int);
tagFUNC *OtlMakeOutlineFunctionFromTuples(tagFUNC *, tagSYMBOL *, Tuple *, Tuple *, Tuple *, int, int);
unsigned SSGetPASIndex(tagSYMBOL *);
void BuildPASListForIndex(unsigned, unsigned);

// These callees have a body here because the caller keeps ecx or edx over the call (docs/codegen.md, Calls and the
// whole-program link). Their own files: tuple/instrblock.cpp, tuple/list_edits.cpp, tuple/insert_ranges.cpp,
// interf/asmalias.cpp, bitvect/storage.cpp.
__declspec(noinline) tagBLOCK *Tuple::FindBlock(Tuple *t)
{
    do {
        if (t->kind == KIND_BLOCK)
            return t->block;
        t = t->prev;
    } while (t);
    return 0;
}

__declspec(noinline) void Tuple::UnlinkList(Tuple *first, Tuple *last)
{
    if (first->prev)
        first->prev->next = last->next;
    if (last->next)
        last->next->prev = first->prev;
    first->prev = 0;
    last->next = 0;
}

// A stand-in, not the unroller (that is in vect_vnf/unroll.cpp): it only shows the link that the first argument is not
// read.
__declspec(noinline) Tuple *VNF_UnrollLoop(tagFUNC *, Tuple *loop)
{
    loop->operandFlags = 0;
    return loop->loop->sibling;
}

struct tagBLKNEST { int field_0[4]; Tuple *first; Tuple *last; int field_18; char field_1c[0xc]; };
char *getmem(unsigned pool, unsigned size);
tagFUNC *OtlMakeOutlineFunction(tagFUNC *, tagSYMBOL *, tagBLKNEST *, Tuple *, int, int);

// Its own file: outline/makefunc.cpp. It does not look at the last two arguments.
__declspec(noinline) tagFUNC *OtlMakeOutlineFunctionFromTuples(tagFUNC *func, tagSYMBOL *symbol, Tuple *first,
                                                               Tuple *last, Tuple *call, int, int)
{
    tagBLKNEST *nest = (tagBLKNEST *)getmem(8, sizeof(tagBLKNEST));
    nest->field_18 = 0;
    nest->first = first;
    nest->last = last;
    return OtlMakeOutlineFunction(func, symbol, nest, call, 0, 1);
}

int LoopIsLegal(tagFUNC *func, Tuple *loop);

// A stand-in for the function in legality_b163.cpp, much shorter than that one: all that matters here is that the link
// sees that it writes through the last three arguments and does not keep them.
__declspec(noinline) int sub_101e7ce0(tagFUNC *func, Tuple *loop, tagBV *written, Tuple **badInstr, Tuple **badLeaf,
                                      unsigned *unroll)
{
    *badInstr = 0;
    *badLeaf = 0;
    int reason = LoopIsLegal(func, loop);
    if (reason)
        return reason;
    *unroll = loop->loop->level;
    for (Tuple *t = loop->loop->body->next; t; t = t->next) {
        if (t->dst) {
            *badInstr = t;
            *badLeaf = t->dst;
            return 0x2d;
        }
        SbvSetBit(written, t->operandFlags);
    }
    return 0;
}

__declspec(noinline) void SymSetAddrTaken(tagSYM *sym)
{
    if (!(sym->flags & 2)) {
        for (tagSYM *s = sym->first; s; s = s->next)
            s->flags |= 2;
    }
}

struct tagSBV { int field_0[3]; tagSBV *next; };
extern tagSBV *g_freeWords;

// A stand-in with the free list in a plain global: in the original it belongs to the thread's state.
__declspec(noinline) void SbvFreeList(tagBV *set)
{
    tagSBV *last = set->head;
    if (last) {
        while (last->next)
            last = last->next;
        last->next = g_freeWords;
        g_freeWords = set->head;
        set->head = 0;
    }
}

// The original reads these again at every use.
static __forceinline Tuple *EntryOf(LoopInfo *info) { return *(Tuple *volatile *)&info->entry; }
static __forceinline Tuple *EntryEndOf(LoopInfo *info) { return *(Tuple *volatile *)&info->entryEnd; }
static __forceinline TupleType TypeOf(Tuple *t) { __assume(t != 0); return t->type; }
static __forceinline Tuple *NextOf(Tuple *t) { Tuple *next = t->next; __assume(t != 0); return next; }
static __forceinline Tuple *PrevOf(Tuple *t) { Tuple *prev = t->prev; __assume(t != 0); return prev; }
static __forceinline unsigned char ConditionOf(LoopInfo *info) { return *(volatile unsigned char *)&info->condition; }
static __forceinline Tuple *GuardOf(LoopInfo *info) { return *(Tuple *volatile *)&info->field_88; }

static __forceinline VectorizerDiagnosticManager *Diagnostics()
{
    ThreadState *state = &tls;
    __assume(state != 0);
    return state->diagnostics;
}

static __forceinline void ForgetOutlinedSymbols()
{
    for (SymbolChunk *chunk = tls.symbols->chunks; chunk; chunk = chunk->next) {
        for (ScopeSymbol *symbol = chunk->first; symbol < chunk->end; symbol++) {
            if (symbol->kind != 0x10)
                symbol->field_40 = 0;
        }
    }
}

static __forceinline void AddArgument(Tuple *call, Tuple *value)
{
    Tuple::InsertSrc2(call, Tuple::UseLeaf(value->dst));
}

static __forceinline unsigned LeafMask(Tuple *leaf)
{
    unsigned mask = (1u << leaf->kind) & 0xffe;
    __assume(mask <= 0xffe);
    return mask;
}

static __forceinline void Link(tagBLOCK *a, tagBLOCK *b)
{
    a->next = b;
    b->prev = a;
}

// @ 0x101e81c0 forced csplit _upperArg$1; csplit _lowerArg$1; csplit _before$1; csplit _after$1; csplit _sibling$1; corder _schedule < _unroll < _func < _loop < _badInstr < _block; slot _set -4; slot _count -8; reg t1440 ecx; reg s1733 edx; reg t1441 ecx; reg s1734 edx; reg t1446 ecx; reg s1736 edx; reg t1447 ecx; reg s1737 esi
Tuple *sub_101e81c0(tagFUNC *func, Tuple *loop)
{
    // Two variables serve twice, as the original's stack slots do: `badInstr` holds the loop's stride at the end, and
    // `schedule` first takes the leaf that the test for legality objects to. Nobody looks at either answer.
    Tuple *badInstr = 0;
    int schedule = 0;
    tagBV *written = BvAllocPbv(MEMPOOL_LOOP_BV);
    written->pool = MEMPOOL_LOOP_BV;
    SbvFreeList(written);
    unsigned unroll = 0;
    int reason = sub_101e7ce0(func, loop, written, &badInstr, (Tuple **)&schedule, &unroll);
    if (reason) {
        Diagnostics()->QueueParallelizationDiagnostic(loop, (LUR_ANALYSIS_RESULT)reason);
        return InfoOf(loop)->sibling;
    }
    schedule = 0;
    if (sub_101e8a90(loop))
        schedule = 3;
    tls.diagnostics->QueueParallelizationDiagnostic(loop, LUR_PARALLELIZED);
    tls.field_f5b6 = true;
    VNF_UnrollLoop(func, loop);

    // What stands in front of the loop moves out of its record.
    LoopInfo *info = loop->loop;
    if (NextOf(EntryOf(info)) != EntryEndOf(info)) {
        tagBLOCK *block = Tuple::FindBlock(loop);
        Tuple *first = NextOf(EntryOf(info));
        Tuple *last = PrevOf(EntryEndOf(info));
        Tuple::UnlinkList(first, last);
        Tuple::InsertListAfter(loop->prev, first, last);
        VNF_InsertStmtBlock(func, block, loop);
        info = loop->loop;
        if (info->field_38) {
            Tuple *test = Tuple::FindNextOpcode(loop, 0x591);
            Tuple *lower = info->field_80;
            Tuple *upper = GuardOf(info) ? Tuple::Copy(GuardOf(info), MEMPOOL_0) : 0;
            Tuple *stride = Tuple::Copy(loop->loop->field_90, MEMPOOL_0);
            VNF_InsertZeroTripTest(loop, test, lower, upper, stride, first);
            VNF_InsertStmtBlock(func, block, first);
        }
    }

    // The loop variable's value after the loop.
    tagBLOCK *before = Tuple::FindBlock(loop);
    tagBLOCK *after = loop->next->block;
    Tuple *lower = Tuple::Copy(loop->loop->lower, MEMPOOL_0);
    Tuple *stride = Tuple::Copy(loop->loop->stride, MEMPOOL_0);
    Tuple *iv = Tuple::Copy(loop->loop->iv, MEMPOOL_0);
    TupleType type = lower->type;
    Tuple *where = loop->next;
    Tuple *length = VNF_GenerateTripCount(loop, type, true, where);
    length = Tuple::MakeTmpBinary(OP_MUL, type, length, stride, Tuple::InsertBefore, where);
    Tuple::MakeBinary(OP_ADD, type, iv, lower, length->dst, Tuple::InsertBefore, where);

    Tuple *prev = loop->prev;
    Tuple *sibling = loop->loop->sibling;
    lower = Tuple::Copy(loop->loop->lower, MEMPOOL_0);
    Tuple *upper = Tuple::Copy(loop->loop->upper, MEMPOOL_0);
    badInstr = Tuple::Copy(loop->loop->stride, MEMPOOL_0);
    info = loop->loop;
    int inclusive = ConditionOf(info) == 5 || ConditionOf(info) == 6 ? 1 : 0;
    tagSYMBOL *parallel = libentry("C2VectParallel", 0, 0);
    Tuple *call = Tuple::MakeCall(OP_CALL, g_103f38a4, 0, Tuple::MakeUserAddr(parallel), 0, Tuple::InsertAfter, prev);
    loop->loop->field_44 = true;
    tls.written = written;
    tagSYMBOL *symbol = OtlRecordOutlineEntry(func->symbol, "par", 0);
    unsigned flags = symbol->flags;
    _ReadWriteBarrier();
    symbol->flags = flags | 0x2000;
    int profile = tls.profile;
    tls.profile = 0;
    ForgetOutlinedSymbols();
    tagFUNC *body = OtlMakeOutlineFunctionFromTuples(func, symbol, loop, loop, call, 0, 0);
    ForgetOutlinedSymbols();
    tls.profile = profile;

    // The arguments: the loop's bounds, its kind, the body, and what the body uses.
    Tuple *lowerArg = Tuple::MakeTmpUnary(OP_CONVERT, TypeOf(lower), lower, Tuple::InsertBefore, call);
    Tuple *upperArg = Tuple::MakeTmpUnary(OP_CONVERT, TypeOf(upper), upper, Tuple::InsertBefore, call);
    Tuple *strideArg = Tuple::MakeTmpUnary(OP_CONVERT, TypeOf(badInstr), badInstr, Tuple::InsertBefore, call);
    int flag = 0;
    if (inclusive)
        flag++;
    Tuple *inclusiveArg = Tuple::MakeTmpUnary(OP_CONVERT, upper->type, Tuple::MakeIntConst(g_103f38a0, flag),
                                              Tuple::InsertAfter, strideArg);
    Tuple *unrollArg = Tuple::MakeTmpUnary(OP_CONVERT, g_103f38a0, Tuple::MakeIntConst(g_103f38a8, unroll), Tuple::InsertBefore, call);
    Tuple *scheduleArg = Tuple::MakeTmpUnary(OP_CONVERT, g_103f38a0, Tuple::MakeIntConst(g_103f38a8, schedule), Tuple::InsertBefore, call);
    Tuple *address = Tuple::MakeCodeAddr(OP_CODE_ADDRESS, body->symbol);
    Tuple *bodyArg = Tuple::MakeTmpUnary(OP_CONVERT, address->type, address, Tuple::InsertBefore, call);
    int count = 2;
    bool isCallee = true;
    for (Tuple *leaf = call->src; leaf; leaf = leaf->next) {
        if (LeafMask(leaf) && leaf->operandFlags & 0x80)
            break;
        if (leaf->kind == 0xb || leaf->kind == 0xa)
            break;
        if (!isCallee) {
            count++;
            tagSYM *sym = leaf->sym->def->src->sym;
            if (sym->base->symbol != tls.field_b918) {
                if (!sym->base->next)
                    sym->flags |= 2;
                else
                    SymSetAddrTaken(sym);
                unsigned set = SSGetPASIndex(sym->base->symbol);
                if (set) {
                    BuildPASListForIndex(set, 6);
                    SbvSetBit(tls.field_ebfc, set);
                    Tuple::AppendSrcSymSet(call, set);
                    Tuple::AppendDstSymSet(call, set);
                }
            }
        }
        isCallee = false;
    }
    AddArgument(call, Tuple::MakeTmpUnary(OP_CONVERT, g_103f38a0, Tuple::MakeIntConst(g_103f38a0, count), Tuple::InsertBefore, call));
    AddArgument(call, bodyArg);
    AddArgument(call, scheduleArg);
    AddArgument(call, unrollArg);
    AddArgument(call, inclusiveArg);
    AddArgument(call, strideArg);
    AddArgument(call, upperArg);
    AddArgument(call, lowerArg);
    SbvSetBit(tls.field_ec00, tls.field_ec40);
    SbvSetBit(tls.field_ebf8, tls.field_ec40);
    BuildPASListForIndex(tls.field_ec40, 6);
    Tuple::AppendSrc(call, Tuple::MakeSymSet(tls.field_ec40));
    Tuple::AppendDst(call, Tuple::MakeSymSet(tls.field_ec40));
    if (tls.field_ebf4[tls.field_ec3c]) {
        SbvSetBit(tls.field_ec00, tls.field_ec3c);
        SbvSetBit(tls.field_ebf8, tls.field_ec3c);
        BuildPASListForIndex(tls.field_ec3c, 6);
        Tuple::AppendSrc(call, Tuple::MakeSymSet(tls.field_ec3c));
        Tuple::AppendDst(call, Tuple::MakeSymSet(tls.field_ec3c));
    }
    Link(before, after);
    return sibling;
}
