// build: /O2
// globdf.obj: the live-out set at the bottom of a loop. A user variable that
// is live out of the loop-bottom block only because it is live at the loop
// head, is not aliased, is not live out of the loop and is touched in the loop
// only by plain copies of itself, is really dead at the bottom: it leaves the
// block's live-out and joins its dead-out.
// Ported from the 2005 compiler's globdf.c (globdf.obj), with the helpers the
// 2012 build inlines written out as statics.
#include <intrin.h>
#pragma intrinsic(_BitScanForward)

struct tagBV;
struct tagSBV;
struct tagSYM;
class Tuple;
struct tagBLOCK;
struct tagLOOP;
struct tagSYMTAB;

#pragma pack(push, 4)
struct tagSBV {
    unsigned long firstBit;
    unsigned __int64 bits;
    tagSBV *next;
};

struct tagBV {
    tagSBV *head;
    signed char pool;
    char pad[3];
};

// SbvNextEx's cursor: one node and the bits left in it.
struct tagSBVNEXTPOS {
    tagSBV *node;
    unsigned __int64 remaining;
};
#pragma pack(pop)

struct tagSYM {
    char field_0[4];
    void *ssr;                      // +4
    char field_8[4];
    tagSYM *base;                   // +0xc equivalence class
    tagSYM *equivNext;              // +0x10
    char field_14[0xc];
    unsigned key;                   // +0x20
    int size;                       // +0x24
    int offset;                     // +0x28
    char field_2c[0xe];
    unsigned short gflags;          // +0x3a
    char field_3c[0x28];
};

struct GdfEdge {
    GdfEdge *next;
    GdfEdge *nextPred;
    tagBLOCK *src;
};

struct tagBLOCK {
    tagBLOCK *next;                 // +0
    tagBLOCK *prev;                 // +4
    GdfEdge *preds;                 // +8
    GdfEdge *succs;                 // +0xc
    char field_10[0xc];
    Tuple *first;                   // +0x1c
    Tuple *end;                     // +0x20
    tagBV *liveGen;                 // +0x24
    tagBV *liveKill;                // +0x28
    tagBV *liveIn;                  // +0x2c
    tagBV *liveOut;                 // +0x30
    tagBV *deadGen;                 // +0x34
    tagBV *deadKill;                // +0x38
    tagBV *deadIn;                  // +0x3c
    tagBV *deadOut;                 // +0x40
    char field_44[0x68];
    tagLOOP *loop;                  // +0xac
};

struct tagLOOP {
    char field_0[0x18];
    tagBLOCK *tail;                 // +0x18
    char field_1c[8];
    void *blocks;                   // +0x24
    char field_28[0x24];
    int flags;                      // +0x4c
};

// A SYM is embedded in the key map: 32 slots per chunk, 0x64 bytes each.
struct SYMKEYCHUNK {
    char field_0[0xc];
    tagSYM slots[32];
};

struct tagSYMTAB {
    void *field_0;
    SYMKEYCHUNK **keyMap;           // +4
    char field_8[0x38];
    tagBV *frameKeys;               // +0x40
};

class Tuple {
public:
    void *vtable;                   // 0
    Tuple *next;                    // 4
    unsigned opcode;                // 8
    unsigned char kind;             // 0xc
    unsigned char iflags;           // 0xd
    char field_e[0x12];
    unsigned field_20;
    char field_24[0xc];
    Tuple *src;                     // 0x30
    Tuple *dst;                     // 0x34
    static int __fastcall CmpLeafs(Tuple *, Tuple *);
};

// A leaf operand: kind at +0xc, next at +4, the symbol at +0x24.
struct Leaf {
    char field_0[4];
    Leaf *next;                     // +4
    char field_8[4];
    unsigned char kind;             // +0xc
    char field_d[0x17];
    tagSYM *sym;                    // +0x24
};

enum tagMEMPOOL { GdfPool = 9 };

extern __declspec(thread) unsigned char tls_0[0x13000];
#define tls_pasAliasedSyms (*(tagBV **)(tls_0 + 0xec14))
#define tls_symTab        (*(tagSYMTAB **)(tls_0 + 0x11534))

extern const unsigned __int64 BIT_masks[];
extern const unsigned __int64 BIT_clear_masks[];

tagBV *__fastcall BvAllocPbv(tagMEMPOOL);
void __fastcall SbvCopy(tagBV *, tagBV *);
void __fastcall SbvAnd(tagBV *, tagBV *);
void __fastcall SbvMinus(tagBV *, tagBV *);
void __fastcall SbvOr(tagBV *, tagBV *);
void __fastcall SbvFree(tagBV *);
void __fastcall SbvFreeNode(tagBV *, tagSBV *);
__declspec(noinline) void __fastcall SbvClrBit(tagBV *, unsigned long);
void __fastcall SbvSetBit(tagBV *, unsigned long);
tagSBV *__fastcall SbvGetOrAddNode(tagBV *, unsigned long);
unsigned long __fastcall SbvNextEx(tagBV *, tagSBVNEXTPOS *);
void __fastcall GoptCalcLoopLiveOut(tagLOOP *, tagBV *);
tagBLOCK *__fastcall FgFindBackArcDest(tagBLOCK *);
tagSYM *__fastcall SymKeyToSym(unsigned long);
Tuple *__fastcall GoptFindTreeTop(Tuple *);
unsigned char __fastcall GoptCoveredBySideEffect(Tuple *, Tuple *);

// A fresh kind-9 bit vector.
static __forceinline tagBV *GdfAllocBitVector()
{
    tagBV *bv = BvAllocPbv(GdfPool);
    bv->pool = GdfPool;
    return bv;
}

// SbvNextEx(0, ...) in line: the next key, from the bits left in the node; all ones at the end. A macro, because a
// forced profile can count only the branches of the function itself, not those of an inlined one. The key goes through
// `next`: without it c2 jumps out of the loop from the bsf that found nothing, where the original tests the key.
#define GDF_SBV_NEXT(key, node, left) \
    do { \
        unsigned long index; \
        unsigned word, add, next; \
        if ((left) == 0) { \
            if (!(node)) { \
                (key) = (unsigned)-1; \
                break; \
            } \
            (node) = (node)->next; \
            if (!(node)) { \
                (key) = (unsigned)-1; \
                break; \
            } \
            (left) = (node)->bits; \
        } \
        if ((unsigned)(left) != 0) { \
            add = 0; \
            word = (unsigned)(left); \
        } else { \
            add = 32; \
            word = (unsigned)((left) >> 32); \
        } \
        if (!_BitScanForward(&index, word)) { \
            next = (unsigned)-1; \
        } else { \
            index += add; \
            next = (node)->firstBit + index; \
            (left) &= BIT_clear_masks[next & 63]; \
        } \
        (key) = next; \
    } while (0)

// The step is a call here; the two hot loops, which have it in line, are written out.
#define GDF_SBV_FOREACH(v, k, it) \
    for ((k) = SbvNextEx((v), &(it)); (k) != (unsigned)-1; (k) = SbvNextEx(0, &(it)))

// The SYM a key names, from the key map. The two __assume keep the address in steps: chunk, + 0xc, + index.
static __forceinline tagSYM *GdfSymKeyToSymInl(unsigned key)
{
    tagSYM *slots = tls_symTab->keyMap[key >> 5]->slots;
    __assume(slots != 0);
    slots = slots + (key & 31);
    __assume(slots != 0);
    return slots;
}

// The mask is kept in a local: that is what keeps the "and" the original has (docs/codegen.md).
static __forceinline int LEAF_IS_SYM(Leaf *l) { int mask = (1 << l->kind) & 6; if (!mask) return 0; return mask; }
#define LEAF_SYM(l) ((l)->sym)
#define SYM_BASE_OVL(m, s) ((m)->offset < (s)->size + (s)->offset && (s)->offset < (m)->size + (m)->offset)

// SbvClrBit in line; a macro for the same reason as GDF_SBV_NEXT.
#define GDF_SBV_CLR_BIT(bv, bit) \
    do { \
        unsigned long number = (bit); \
        unsigned long first = number & ~63UL; \
        tagSBV *node = (bv)->head; \
        for (; node; node = node->next) \
            if (node->firstBit >= first) { \
                if (node->firstBit != first) \
                    break; \
                node->bits &= BIT_clear_masks[number & 63]; \
                if (!node->bits) \
                    SbvFreeNode((bv), node); \
                break; \
            } \
    } while (0)

// SbvSetBit, inlined down to the node lookup.
static __forceinline void SbvSetBitInl(tagBV *bv, unsigned long bit)
{
    tagSBV *node = SbvGetOrAddNode(bv, bit);
    node->bits |= BIT_masks[bit & 63];
}

// Clear every member of s's equivalence class that overlaps s from cand, and mark s seen (0x40). The
// callers then set s in newLive; the original has that SbvSetBit in line at one of the four places.
static __forceinline void GdfDropCandidates(tagSYM *s, tagBV *cand)
{
    for (tagSYM *m = s->base; m; m = m->equivNext)
        if (m == s || SYM_BASE_OVL(m, s)) {
            m->gflags &= ~0x20;
            SbvClrBit(cand, m->key);
        }
    s->gflags |= 0x40;
}

// @ 0x1009cd10 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,105,106,107,108,109,84,85,86,87,88,89,90,139,91,92,80,81,82,83,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,31,32,24,25,26,27,28,29,30,51,52,55,56,57,62,53,54,58,59,60,61,93,94,110,111,122,123,133,134,140,141,124,125,126,95,96,97,127,128,129,130,131,132,135,136,137,98,99,100,101,102,114,115,121,116,117,118,112,113,142,103,104,138~,119,120~,143,144,145,146,148,147/149,150,151,152,153,154,155,156,157; lines docs/forced/1009cd10.txt
void __fastcall GdfModifyLoopBottomLiveOut(tagBLOCK *b)
{
    tagBV *cand, *loopLive, *newLive = 0;
    tagBLOCK *hdr = FgFindBackArcDest(b);
    tagLOOP *lp = b->loop;
    tagSBVNEXTPOS it;
    tagSBV *at;
    unsigned __int64 left;
    unsigned k;
    tagSYM *s, *m;

    if (!(hdr->loop == lp && lp && lp->tail == b && !(lp->flags & 1)))
        return;
    cand = GdfAllocBitVector();
    SbvCopy(cand, b->liveOut);
    SbvAnd(cand, tls_symTab->frameKeys);
    k = SbvNextEx(tls_pasAliasedSyms, &it);         // aliased syms cannot be proven dead
    if (k != (unsigned)-1) {
        left = it.remaining;
        at = it.node;
        do {
            s = GdfSymKeyToSymInl(k);
            for (m = s->base; m; m = m->equivNext)
                if (m == s || SYM_BASE_OVL(m, s))
                    GDF_SBV_CLR_BIT(cand, m->key);
            GDF_SBV_NEXT(k, at, left);
        } while (k != (unsigned)-1);
    }
    loopLive = 0;
    if (cand->head) {
        loopLive = GdfAllocBitVector();
        GoptCalcLoopLiveOut(lp, loopLive);
        k = SbvNextEx(loopLive, &it);               // live out of the loop
        if (k != (unsigned)-1) {
            left = it.remaining;
            at = it.node;
            do {
                s = GdfSymKeyToSymInl(k);
                for (m = s->base; m; m = m->equivNext)
                    if (m == s || SYM_BASE_OVL(m, s))
                        GDF_SBV_CLR_BIT(cand, m->key);
                GDF_SBV_NEXT(k, at, left);
            } while (k != (unsigned)-1);
        }
        if (cand->head) {
            tagBLOCK *blk, *end;
            GDF_SBV_FOREACH(cand, k, it)
                SymKeyToSym(k)->gflags |= 0x20;
            newLive = GdfAllocBitVector();
            end = b->next;
            for (blk = hdr; blk != end; blk = blk->next) {
                Tuple *t;
                for (t = blk->first->next; t != blk->end; t = t->next) {
                    Leaf *l;
                    if (!(t->iflags & 1))
                        continue;
                    for (l = (Leaf *)t->src; l; l = l->next) {
                        if (!LEAF_IS_SYM(l))
                            continue;
                        s = LEAF_SYM(l);
                        if (!(s->gflags & 0x20)) {
                            if (s->base->ssr && !(s->gflags & 0x40)) {
                                GdfDropCandidates(s, cand);
                                SbvSetBit(newLive, s->key);
                            }
                        } else {
                            Tuple *tree = GoptFindTreeTop(t);
                            if (tree && tree->opcode == 0x510 && Tuple::CmpLeafs(tree->dst, (Tuple *)l) == 0 &&
                                !GoptCoveredBySideEffect(t, (Tuple *)l))
                                continue;
                            GdfDropCandidates(s, cand);
                            SbvSetBit(newLive, s->key);
                        }
                    }
                    for (l = (Leaf *)t->dst; l; l = l->next) {
                        if (!LEAF_IS_SYM(l))
                            continue;
                        s = LEAF_SYM(l);
                        if (!(s->gflags & 0x20)) {
                            if (s->base->ssr && !(s->gflags & 0x40)) {
                                GdfDropCandidates(s, cand);
                                SbvSetBitInl(newLive, s->key);
                            }
                        } else if (t->opcode != 0x510) {
                            GdfDropCandidates(s, cand);
                            SbvSetBit(newLive, s->key);
                        }
                    }
                }
            }
            GDF_SBV_FOREACH(newLive, k, it)
                GdfSymKeyToSymInl(k)->gflags &= ~0x40;
            GDF_SBV_FOREACH(cand, k, it)
                SymKeyToSym(k)->gflags &= ~0x20;
            if (cand->head) {
                SbvMinus(b->liveOut, cand);
                SbvOr(b->deadOut, cand);
            }
        }
        SbvFree(loopLive);
    }
    SbvFree(cand);
    if (newLive)
        SbvFree(newLive);
}
