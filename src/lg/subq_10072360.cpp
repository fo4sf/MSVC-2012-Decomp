// LgFindLoops (lg.obj): builds the loop tree of a function from its blocks and arcs.
#include "tuple.h"

struct tagBV {
    unsigned __int64 *bits;
};
#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[0x47];
    unsigned short references;           // 0x47: how a label is used
};
#pragma pack(pop)
struct tagLOOP;
struct tagARC {
    tagARC *nextOutgoing, *nextIncoming; // 0x00, 0x04
    tagBLOCK *source, *sink;             // 0x08, 0x0c
    char field_10[8];
    __int64 count;                       // 0x18: from the profile
    unsigned char hasCount;              // 0x20
};
struct tagBLOCK {
    tagBLOCK *next, *prev;               // 0x00, 0x04
    tagARC *incoming;                    // 0x08
    char field_c[0x10];
    Tuple *first, *last;                 // 0x1c, 0x20
    char field_24[0x78];
    tagBV *dominators;                   // 0x9c
    char field_a0[0xc];
    tagLOOP *loop;                       // 0xac
    char field_b0[8];
    int number;                          // 0xb8
    char field_bc[0x14];
    __int64 count;                       // 0xd0: from the profile
};
struct tagLOOP {
    tagLOOP *next;                       // 0x00
    tagLOOP *child;                      // 0x04
    tagLOOP *parent;                     // 0x08
    tagBLOCK *header;                    // 0x0c: of a loop with several entries
    int field_10;
    tagBLOCK *first, *last;              // 0x14, 0x18
    char field_1c[0x30];
    unsigned flags;                      // 0x4c
};
struct tagFUNC {
    char field_0[8];
    tagBLOCK *blocks;                    // 0x08: the list's head, not a block of the code
    tagLOOP *loops;                      // 0x0c
    char field_10[0xd4];
    unsigned flags;                      // 0xe4
};

enum { LOOP_IRREDUCIBLE = 1, LOOP_HAS_TRY = 4 };
enum { FUNC_HAS_TRY = 0x4800000 };

extern unsigned __int64 BIT_masks[];
extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)
extern __declspec(thread) int tls_1073c;     // 2: compiling with a profile
extern __declspec(thread) int tls_10744;
extern __declspec(thread) int tls_1074c;

char *getmem(unsigned pool, unsigned size);
unsigned char FbvTestBit(tagBV *, unsigned long);
tagSYMBOL *newlabel();
Tuple *FgIsTransferTarget(Tuple *, Tuple *);
tagBLOCK *FgSplitBlock(tagFUNC *, tagBLOCK *, Tuple *);
void FgChangeSink(tagARC *, tagBLOCK *, tagFUNC *);
tagARC *FgAddArc(tagFUNC *, tagBLOCK *, tagBLOCK *);
int LgTransferDest(tagARC *, Tuple *, Tuple *, tagFUNC *);
int LgB1ReachesB2(tagFUNC *, tagBLOCK *, tagBLOCK *);
void LgFindTryInLoop(tagLOOP *);
void LgMarkLoopBody(tagLOOP *, tagBLOCK *);
void LgMarkNRFLoopBody(tagLOOP *, tagBLOCK *, tagBLOCK *, tagBLOCK *);

static __forceinline tagLOOP *NewLoop() { return (tagLOOP *)getmem(3, sizeof(tagLOOP)); }

static __forceinline bool TestBit(tagBV *v, unsigned long n)
{
    return (v->bits[n >> 6] & BIT_masks[n & 63]) != 0;
}

static __forceinline bool IsBackArc(tagARC *arc, tagBLOCK *header)
{
    return FbvTestBit(arc->source->dominators, header->number) && header->number <= arc->source->number;
}

static __forceinline int ProfileHasCounts()
{
    if (tls_1073c == 2 && !tls_1074c && tls_10744)
        return 1;
    return 0;
}

static __forceinline int IsSwitchOrTable(Tuple *t)
{
    int mask = (1 << t->kind) & 0xa0000;
    if (!mask)
        return 0;
    return mask;
}

// Whether an arc from outside the loop comes from a jump that must be moved to a label of its own.
static __forceinline bool NeedsPreheader(tagBLOCK *header, tagARC *arc)
{
    if (arc) {
        Tuple *label = header->first->next;
        do {
            Tuple *jump = arc->source->last->prev;
            if (IsSwitchOrTable(jump) && label->kind == KIND_LABEL && FgIsTransferTarget(jump, label)
                && !IsBackArc(arc, header))
                return true;
            arc = arc->nextIncoming;
        } while (arc);
    }
    return false;
}

// Puts an empty block before the header, and makes the arcs from outside the loop go there.
static __forceinline tagBLOCK *MakePreheader(tagFUNC *func, tagBLOCK *header)
{
    int counts = ProfileHasCounts();
    Tuple *label = Tuple::MakeLabel(newlabel());
    Tuple *old = header->first->next;
    ((tagSYMBOL *)old->indirectSym)->references |= 4;
    Tuple::InsertBefore(header->first, label);
    tagBLOCK *block = FgSplitBlock(func, header->prev, label);
    block->count = 0;
    tagARC *next;
    for (tagARC *arc = header->incoming; arc; arc = next) {
        next = arc->nextIncoming;
        if (FbvTestBit(arc->source->dominators, header->number) && arc->source->number >= header->number)
            continue;
        if (!LgTransferDest(arc, label, old, func))
            FgChangeSink(arc, block, func);
        if (counts)
            block->count += arc->count;
    }
    tagARC *entry = FgAddArc(func, block, header);
    if (counts) {
        entry->count = block->count;
        entry->hasCount = 1;
    }
    return block;
}

// @ 0x10072360 open 91% regalloc: with frame align pad and block in edi, loop in esi, before in ebx and the incoming list spilled, about the back-arc search (block->number in ecx, not ebx) and the search for the last child still differ; then slots and block order
int LgFindLoops(tagFUNC *func, int split)
{
    tagLOOP *tail = NewLoop();
    func->loops = tail;
    tagBLOCK *block;
    for (block = func->blocks->next; block; block = block->next)
        block->loop = 0;
    for (block = func->blocks->next; block; block = block->next) {
        tagLOOP *loop;
        tagBLOCK *before;
        tagARC *arc;
        tagBLOCK *last = block;
        for (arc = block->incoming; arc; arc = arc->nextIncoming) {
            tagBLOCK *source = arc->source;
            if (last->number < source->number && (last != block || !FbvTestBit(source->dominators, block->number))
                && LgB1ReachesB2(func, block, source))
                last = source;
        }
        if (last != block) {
            loop = NewLoop();
            loop->flags |= LOOP_IRREDUCIBLE;
            loop->header = block;
            before = block;
            loop->first = block;
            loop->last = last;
        } else {
            tagARC *incoming = block->incoming;
            for (arc = incoming; arc; arc = arc->nextIncoming) {
                tagBLOCK *source = arc->source;
                if (TestBit(source->dominators, block->number)) {
                    _ReadWriteBarrier();    // the number is read again
                    if (source->number >= block->number)
                        break;
                }
            }
            if (!arc)
                continue;
            if (!split) {
                before = block->prev;
                if (before->loop != block->loop || NeedsPreheader(block, incoming))
                    split = 1;
            }
            if (split)
                before = MakePreheader(func, block);
            loop = NewLoop();
            loop->first = block;
            loop->last = arc->source;
            for (arc = block->incoming; arc; arc = arc->nextIncoming)
                if (arc->source->number > loop->last->number)
                    loop->last = arc->source;
        }
        if (!block->loop) {
            tail->next = loop;
            tail = loop;
        } else {
            tagLOOP **link = &block->loop->child;
            tagLOOP *child;
            while ((child = *link) != 0)
                link = &child->next;
            *link = loop;
            loop->parent = block->loop;
            if (split)
                before->loop = block->loop;
        }
        if (func->flags & FUNC_HAS_TRY)
            LgFindTryInLoop(loop);
        if (loop->flags & LOOP_IRREDUCIBLE)
            LgMarkNRFLoopBody(loop, block, loop->last, loop->last);
        else
            LgMarkLoopBody(loop, loop->last);
        if (loop->flags & LOOP_HAS_TRY)
            loop->flags |= LOOP_IRREDUCIBLE;
        if (loop->flags & LOOP_IRREDUCIBLE)
            for (tagLOOP *outer = loop->parent; outer; outer = outer->parent)
                outer->flags |= LOOP_IRREDUCIBLE;
    }
    func->loops = func->loops->next;
    return split;
}
