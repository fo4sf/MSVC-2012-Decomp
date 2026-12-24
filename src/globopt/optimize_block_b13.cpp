// GoptOptimizeBlock: one block of the global optimiser's first and third pass (globopt.obj).
// The block's availability list is folded into its bit vectors (expressions intersected, aliases joined), the
// working sets of the pass are seeded from them, and every instruction of the block is optimised.  Afterwards
// compares and returns are folded and, when the block had instructions and has none left, the flow graph is marked
// for rebuilding.

// build: /O2

#include "tuple.h"

#pragma pack(push, 4)
struct tagSBV {
    unsigned long firstBit;     // +0
    unsigned __int64 bits;      // +4
    tagSBV *next;               // +0xc
};
#pragma pack(pop)

struct tagBV {
    tagSBV *head;               // +0
    signed char pool;           // +4
};

struct VectorPools {
    tagSBV *first[47];
    tagSBV *last[47];
};

struct tagFUNC {
    char field_0[0x48];
    int field_48;               // added to the line of an instruction
};

// What is available at the end of a block.
struct AvailInfo {
    char field_0[0x54];
    tagBV *field_54;            // 0x54: expressions
    char field_58[0x10];
    tagBV *field_68;            // 0x68: aliases
};

// One predecessor in the block's list.
struct AvailNode {
    int field_0;
    AvailNode *next;            // +4
    AvailInfo *info;            // +8
};

struct tagBLOCK {
    char field_0[8];
    AvailNode *preds;           // 0x08
    char field_c[0xc];
    unsigned flags;             // 0x18
    Tuple *first;               // 0x1c
    Tuple *last;                // 0x20
    char field_24[0x28];
    tagBV *field_4c;            // 0x4c
    tagBV *field_50;            // 0x50
    tagBV *field_54;            // 0x54
    char field_58[0xc];
    tagBV *field_64;            // 0x64
    tagBV *field_68;            // 0x68
};

char *getmem(unsigned pool, unsigned size);
void SbvAnd(tagBV *, tagBV *);
void SbvOr(tagBV *, tagBV *);
void SbvFreeNode(tagBV *, tagSBV *);
void GoptOptimizeInstr(Tuple *t, tagBLOCK *blk, tagFUNC *func);
void GoptConstantFoldCompareBlk(tagBLOCK *blk, tagFUNC *func, int a);
void GoptConstantReturnBlk(tagBLOCK *blk, tagFUNC *func);

static __forceinline unsigned short ReadLine(Tuple *t) { __assume(t != 0); return t->line; }
// The thread's block from 0x8 on; the comments give the offsets in the block itself.
struct ThreadState {
    char field_8[0x448];
    VectorPools pools;          // 0x450
    char field_5c8[0xdcb0 - 0x5c8];
    int sourceLine;             // 0xdcb0
    char field_dcb4[8];
    int line;                   // 0xdcbc
    char field_dcc0[0x148];
    tagBV *expressions;         // 0xde08: the working sets of the pass
    tagBV *field_de0c;          // 0xde0c
    tagBV *aliases;             // 0xde10
    char field_de14[0x2c];
    Tuple *next;                // 0xde40: the instruction after the one being optimised
    char field_de44[0xc];
    unsigned char rebuildFlowGraph;     // 0xde50
    char field_de51[12];
    unsigned char foldCompares;         // 0xde5d
    unsigned char foldReturns;          // 0xde5e
};
extern __declspec(thread) ThreadState tls_8;

// The template number of the helpers below only tells the copies apart: each has a profile of its own.

// SbvAlloc's body: a refill reserves ten nodes and returns the first.
template <int N> static __forceinline tagSBV *allocateNode(tagBV *bv)
{
    int pool = bv->pool;
    ThreadState *state = &tls_8;
    tagSBV *node = tls_8.pools.first[pool];
    if (node) {
        state->pools.first[pool] = node->next;
    } else {
        node = (tagSBV *)getmem(pool, 10 * sizeof(tagSBV));
        tagSBV *item = node + 1;
        tagSBV *end = node + 9;
        state->pools.first[pool] = item;
        while (item < end) {
            item->next = item + 1;
            ++item;
        }
        state->pools.last[pool] = end;
        end->next = 0;
    }
    node->firstBit = 0;
    node->next = 0;
    node->bits = 0;
    return node;
}

template <int N> static __forceinline tagSBV *insertAfter(tagBV *bv, tagSBV *prev, tagSBV *node)
{
    if (prev) {
        node->next = prev->next;
        prev->next = node;
    } else {
        node->next = bv->head;
        bv->head = node;
    }
    return node;
}

// SbvCopy's body: the old nodes are used again before the result grows.
template <int N> static __forceinline void copyVector(tagBV *dst, tagBV *src)
{
    tagSBV *s = src->head;
    tagSBV *p = dst->head;
    tagSBV *prev = p;
    while (s) {
        if (p) {
            prev = p;
            p = p->next;
        } else {
            prev = insertAfter<N>(dst, prev, allocateNode<N>(dst));
        }
        prev->firstBit = s->firstBit;
        prev->bits = s->bits;
        s = s->next;
    }
    while (p) {
        tagSBV *next = p->next;
        SbvFreeNode(dst, p);
        p = next;
    }
}

// The first ordinary instruction (kind 0xc) of a block, or null.
static __forceinline Tuple *FindInstruction(Tuple *t)
{
    for (t = t->next; t; t = t->next) {
        if (t->kind == 0xc)
            return t;
        if (t->kind == KIND_BLOCK)
            break;
    }
    return 0;
}

// @ 0x1005a0d0 open 86% regalloc: the source looks complete. With block counts measured in the original, the stack padding, GoptConstantReturnBlk's second argument dropped and registers forced, the best build has 495 instructions against 504 and differs in about 60 lines, mostly in how the two copies into the working sets share edi between the vector, the thread block and the refill loop
void GoptOptimizeBlock(tagBLOCK *blk, tagFUNC *func)
{
    if (blk->flags & 0x2000000)
        return;

    AvailNode *p = blk->preds;
    if (p && !(blk->flags & 0x100000)) {
        AvailInfo *info = p->info;
        copyVector<1>(blk->field_50, info->field_54);
        copyVector<2>(blk->field_64, info->field_68);
        for (p = p->next; p; p = p->next) {
            AvailInfo *info = p->info;
            SbvAnd(blk->field_50, info->field_54);
            SbvOr(blk->field_64, info->field_68);
        }
    }

    tls_8.expressions = blk->field_54;
    copyVector<3>(tls_8.expressions, blk->field_50);
    tls_8.aliases = blk->field_68;
    copyVector<4>(tls_8.aliases, blk->field_64);
    tls_8.field_de0c = blk->field_4c;

    bool hadInstructions = false;
    Tuple *last = blk->last;
    for (Tuple *t = blk->first->next; t != last; t = tls_8.next) {
        tls_8.next = t->next;
        if (t->flags & TUPLE_IS_INSTR) {
            tls_8.line = ReadLine(t);
            unsigned short line = ReadLine(t);
            if (line)
                tls_8.sourceLine = line + func->field_48;
            if (t->kind == 0xc)
                hadInstructions = true;
            GoptOptimizeInstr(t, blk, func);
            if (blk->flags & 0x2000000) {
                tls_8.rebuildFlowGraph = 1;
                return;
            }
        }
    }

    if (tls_8.foldCompares)
        GoptConstantFoldCompareBlk(blk, func, 1);
    if (tls_8.foldReturns)
        GoptConstantReturnBlk(blk, func);
    if (hadInstructions && !FindInstruction(blk->first))
        tls_8.rebuildFlowGraph = 1;
    tls_8.field_de0c = 0;
}
