// build: ltcg
// Tracking the 32-bit parts of the XMM registers that are zero at the end of each block, to a fixed point over the
// flow graph. LgoEvaluateZero does one block.
#include "accessors.h"

class Tuple;
struct tagBLOCK;

struct tagBV {
    unsigned __int64 *words;                 // +0
    int pool : 8;                            // +4
    unsigned size : 24;
};

struct Node {
    Node *next;                              // +0
    Tuple *tup;                              // +4
};

struct EdgeList {
    char pad_0[4];
    EdgeList *next;                          // +4
    tagBLOCK *block;                         // +8
};

struct tagBLOCK {
    tagBLOCK *next;                          // +0
    char pad_4[4];
    EdgeList *preds;                         // +8
    char pad_c[0xb8 - 0xc];
    int index;                               // +0xb8
};

struct tagFUNC {
    char pad_0[8];
    tagBLOCK *blocks;                        // +8
};

struct tagBlkInfo {
    tagBV *in;                               // +0
    tagBV *out;                              // +4
    int visited;                             // +8
    int reevaluate;                          // +0xc
    Node *tuples;                            // +0x10
    int upperIn;                             // +0x14
    int upperOut;                            // +0x18
};

struct GlobalState {
    char field_0[0x364];
    unsigned char field_364;
};

enum tagMEMPOOL : int;

struct ThreadState {                         // named after the offset at which this file's link puts it
    char field_90[0x850 - 0x90];
    GlobalState *field_850;
    char field_854[0xed28 - 0x854];
    Node *field_ed28;                        // free list of Node
};
extern __declspec(thread) ThreadState tls_90;

char *getmem(unsigned pool, unsigned size);
tagBV *BvAllocPbv(tagMEMPOOL pool);
tagBV *FbvCreate(tagMEMPOOL pool, unsigned long bits);
void FbvSetAll(tagBV *bv, unsigned long bits);
void FbvZeroAll(tagBV *bv);
unsigned char FbvCmp(tagBV *a, tagBV *b);
void BvFreePbv(tagBV *bv);
int LgoEvaluateUpperBits(tagBLOCK *block, tagBlkInfo *info, int upper);
void LgoEvaluateZero(tagBLOCK *block, tagBlkInfo *info, tagBV *zero);
void LgoPostProcess(Tuple *t);

static __forceinline unsigned char Flag364(GlobalState *g)
{
    unsigned char flag = g->field_364;
    __assume(g != 0);
    return flag;
}

// The original link knows that this callee leaves edx alone: the caller keeps a value there over the call.
__declspec(noinline) void FbvZeroAll(tagBV *bv)
{
    unsigned count = (bv->size + 63) >> 6;
    unsigned __int64 *word = bv->words;
    while (count--)
        *word++ = 0;
}

static __forceinline tagBV *NewFbv()
{
    tagBV *bv = BvAllocPbv((tagMEMPOOL)9);
    bv->size = 0x40;
    bv->words = (unsigned __int64 *)getmem(9, 8);
    bv->pool = 9;
    return bv;
}

static __forceinline void AndInto(tagBV *dst, tagBV *src)
{
    unsigned __int64 *out = dst->words;
    unsigned count = (src->size + 63) >> 6;
    unsigned __int64 *in = src->words;
    do {
        *out &= *in;
        ++out;
        ++in;
    } while (--count);
}

static __forceinline void CopyInto(tagBV *dst, tagBV *src)
{
    unsigned __int64 *out = dst->words;
    unsigned count = (src->size + 63) >> 6;
    unsigned __int64 *in = src->words;
    do {
        *out++ = *in++;
    } while (--count);
}

// @ 0x1006ef20 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,15,24,26,27,28,30,32,34,35,36,37,38,39,40,41,42,43,46,47,31,25,14,33,29~,44,45/16,17,18,19,20,21,22,23; conv ?LgoEvaluateUpperBits@@YIHPAUtagBLOCK@@PAUtagBlkInfo@@H@Z dead=1; reg t638 edx
void LgoTrackZero(tagFUNC *func)
{
    int reevaluate = 0;
    int count = 0;
    for (tagBLOCK *block = func->blocks->next; block; block = block->next)
        block->index = count++;

    tagBlkInfo **infos = (tagBlkInfo **)getmem(8, count * 4);
    for (int i = 0; i < count; ++i) {
        tagBlkInfo *info = (tagBlkInfo *)getmem(8, 0x1c);
        infos[i] = info;
        info->in = NewFbv();
        info->out = NewFbv();
        info->visited = 0;
        info->reevaluate = 0;
        info->tuples = 0;
        info->upperIn = 0;
        info->upperOut = 0;
    }

    tls_90.field_ed28 = 0;
    tagBV *zero = FbvCreate((tagMEMPOOL)9, 0x40);
    int changed;
    do {
        changed = 0;
        for (tagBLOCK *block = func->blocks->next; block; block = block->next) {
            tagBlkInfo *info = infos[block->index];
            FbvSetAll(zero, 0x40);
            int upper = 0;
            if (block->preds)
                for (EdgeList *pred = block->preds; pred; pred = pred->next) {
                    tagBlkInfo *from = infos[pred->block->index];
                    AndInto(zero, from->out);
                    upper |= from->upperOut;
                }
            else
                FbvZeroAll(zero);
            if (Flag364(tls_90.field_850)) {
                if (!info->visited || upper != info->upperIn) {
                    info->upperIn = upper;
                    if (!info->visited || upper)
                        upper = LgoEvaluateUpperBits(block, info, upper);
                    if (upper != info->upperOut)
                        changed = 1;
                    info->upperOut = upper;
                }
            }
            if (info->visited && FbvCmp(zero, info->in))
                continue;
            CopyInto(info->in, zero);
            if (!info->visited || info->reevaluate) {
                LgoEvaluateZero(block, info, zero);
                if (info->reevaluate)
                    reevaluate = 1;
            }
            if (!FbvCmp(zero, info->out))
                changed = 1;
            CopyInto(info->out, zero);
            info->visited = 1;
        }
    } while (reevaluate && changed);

    for (tagBLOCK *block = func->blocks->next; block; block = block->next)
        for (Node *node = infos[block->index]->tuples; node; node = node->next)
            LgoPostProcess(node->tup);
    BvFreePbv(zero);
}
