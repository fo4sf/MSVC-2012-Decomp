// build: /O2
// GdfCalcAvail (globdf.obj): solve available expressions forwards over [first, last]. Blocks that are
// the target of a back arc inside a reducible loop start from "everything" on the source side first;
// then the sets are iterated until nothing changes. The 2012 build inlines the updater and the
// data-flow equation, and parts of the sparse bit-vector library with them.

typedef unsigned __int64 BitWord;
enum tagMEMPOOL : int;

#pragma pack(push, 4)
struct tagSBV {
    unsigned long firstBit;
    BitWord bits;
    tagSBV *next;
};
#pragma pack(pop)
struct tagBV {
    union {
        tagSBV *head;
        tagBV *nextFree;
    };
    int pool : 8;
    unsigned bitCount : 24;
};
struct VectorPools {
    tagSBV *first[47];
    tagSBV *last[47];
    tagBV *vectors[47];
};
struct ThreadState {
    char pad_8[0x450 - 8];
    VectorPools pools;
};
// The thread block's first 8 bytes belong to another module: this keeps tls_8 at offset 8.
__declspec(thread) char tls_pad_0[8];
extern __declspec(thread) ThreadState tls_8;

struct tagBESYMTAB {
    unsigned long nextKey;                  // +0
    char pad_4[0x40];
};
struct CContext {
    char field_0[0x1152c];
    tagBESYMTAB *symtab;                    // +0x1152c
};
extern __declspec(thread) CContext tlsContext;

char *__fastcall getmem(unsigned pool, unsigned size);

struct tagEDGE {
    tagEDGE *next_succ;                    // 0x00
    tagEDGE *next_pred;                    // 0x04
    struct tagBLOCK *src;                  // 0x08
    struct tagBLOCK *dst;                  // 0x0c
};

struct tagGDFBLK {
    tagBV *liveIn;                         // 0x00
    tagBV *liveGen;                        // 0x04
    tagBV *liveKill;                       // 0x08
    tagBV *liveOut;                        // 0x0c
    tagBV *deadIn;                         // 0x10
    tagBV *deadGen;                        // 0x14
    tagBV *deadKill;                       // 0x18
    tagBV *deadOut;                        // 0x1c
    tagBV *availGen;                       // 0x20
    tagBV *availKill;                      // 0x24
    tagBV *availAltered;                   // 0x28
    tagBV *availIn;                        // 0x2c
    tagBV *availOut;                       // 0x30
    tagBV *field_58;                       // 0x34
    tagBV *loopAvailIn;                    // 0x38
    tagBV *loopAvailOut;                   // 0x3c
    tagBV *field_64;                       // 0x40
    tagBV *field_68;                       // 0x44
};

struct tagLOOP {
    char pad_0[0x4c];
    unsigned flags;                        // 0x4c
};

struct tagBLOCK {
    tagBLOCK *next;                        // 0x00
    tagBLOCK *prev;                        // 0x04
    tagEDGE *preds;                        // 0x08
    tagEDGE *succs;                        // 0x0c
    char field_10[8];                      // 0x10
    unsigned flags;                        // 0x18
    char field_1c[8];                      // 0x1c
    tagGDFBLK g;                           // 0x24
    char pad_6c[0xac - 0x6c];               // 0x6c
    tagLOOP *loop;                         // 0xac
    char pad_b0[0xb8 - 0xb0];               // 0xb0
    int number;                            // 0xb8
};

#define GB(b) (&(b)->g)
#define GNF_SHARE_IN 0x100000

extern const BitWord BIT_masks[];

// ---- sparse bit vectors (src/bitvect) ----

__declspec(noinline) tagSBV *__fastcall SbvAlloc(tagBV *bv)
{
    int pool = bv->pool;
    tagSBV *node = tls_8.pools.first[pool];
    if (node) {
        tls_8.pools.first[pool] = node->next;
    } else {
        node = (tagSBV *)getmem(pool, 10 * sizeof(tagSBV));
        tagSBV *item = node + 1;
        tagSBV *end = node + 9;
        tls_8.pools.first[pool] = item;
        while (item < end) {
            item->next = item + 1;
            ++item;
        }
        tls_8.pools.last[pool] = end;
        end->next = 0;
    }
    node->firstBit = 0;
    node->next = 0;
    node->bits = 0;
    return node;
}

static __forceinline tagSBV *insertAfter(tagBV *bv, tagSBV *prev, tagSBV *node)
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

static __forceinline tagSBV *AllocNodeInl(ThreadState *state, tagBV *bv)
{
    int pool = bv->pool;
    tagSBV *node = state->pools.first[pool];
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

__declspec(noinline) tagSBV *__fastcall SbvAddNode(tagBV *bv, tagSBV *prev)
{
    return insertAfter(bv, prev, SbvAlloc(bv));
}

__declspec(noinline) void __fastcall SbvFreeNode(tagBV *bv, tagSBV *node)
{
    int pool = bv->pool;
    tagSBV *prev = bv->head;
    while (prev && prev->next != node)
        prev = prev->next;
    if (prev)
        prev->next = node->next;
    else
        bv->head = node->next;

    node->next = 0;
    if (tls_8.pools.first[pool])
        tls_8.pools.last[pool]->next = node;
    else
        tls_8.pools.first[pool] = node;
    tls_8.pools.last[pool] = node;
}

__declspec(noinline) void __fastcall SbvFreeList(tagBV *bv)
{
    if (bv->head) {
        int pool = bv->pool;
        if (tls_8.pools.first[pool])
            tls_8.pools.last[pool]->next = bv->head;
        else
            tls_8.pools.first[pool] = bv->head;
        for (tagSBV *node = bv->head; node; node = node->next) {
            if (!node->next) {
                tls_8.pools.last[pool] = node;
                break;
            }
        }
        bv->head = 0;
    }
}

__declspec(noinline) void __fastcall SbvCopy(tagBV *dst, tagBV *src)
{
    tagSBV *s = src->head;
    tagSBV *p = dst->head;
    tagSBV *prev = p;
    while (s) {
        if (p) {
            prev = p;
            p = p->next;
        } else {
            prev = insertAfter(dst, prev, AllocNodeInl(&tls_8, dst));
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

__declspec(noinline) void __fastcall SbvMinus(tagBV *dst, tagBV *src)
{
    tagSBV *a = dst->head;
    tagSBV *b = src->head;
    while (a && b) {
        unsigned long right = b->firstBit;
        unsigned long left = a->firstBit;
        if (left < right) {
            a = a->next;
        } else if (left > right) {
            b = b->next;
        } else {
            a->bits &= ~b->bits;
            b = b->next;
            if (!a->bits) {
                tagSBV *node = a;
                a = a->next;
                SbvFreeNode(dst, node);
            } else {
                a = a->next;
            }
        }
    }
}

__declspec(noinline) void __fastcall SbvAnd(tagBV *dst, tagBV *src)
{
    tagSBV *b = src->head;
    tagSBV *a = dst->head;
    if (!b) {
        SbvFreeList(dst);
        return;
    }
    while (a) {
        if (!b) {
            while (a) {
                tagSBV *next = a->next;
                SbvFreeNode(dst, a);
                a = next;
            }
            return;
        }
        unsigned long right = b->firstBit;
        unsigned long left = a->firstBit;
        tagSBV *next;
        if (left == right) {
            a->bits &= b->bits;
            next = a->next;
            if (!a->bits)
                SbvFreeNode(dst, a);
            b = b->next;
        } else if (left < right) {
            next = a->next;
            SbvFreeNode(dst, a);
        } else {
            next = a;
            b = b->next;
        }
        a = next;
    }
}

__declspec(noinline) void __fastcall SbvOr(tagBV *dst, tagBV *src)
{
    if (!dst->head) {
        SbvCopy(dst, src);
        return;
    }
    tagSBV **link = &dst->head;
    tagSBV *p = *link;
    tagSBV *s = src->head;
    do {
        if (!s)
            return;
        unsigned long base = s->firstBit;
        unsigned long current = p->firstBit;
        if (current >= base) {
            if (current > base) {
                tagSBV *node = SbvAlloc(dst);
                node->next = p;
                node->firstBit = base;
                *link = node;
                p = node;
            }
            p->bits |= s->bits;
            s = s->next;
        }
        link = &p->next;
        p = *link;
    } while (p);
    while (s) {
        tagSBV *node = SbvAlloc(dst);
        node->firstBit = s->firstBit;
        node->bits = s->bits;
        *link = node;
        s = s->next;
        link = &node->next;
    }
}

__declspec(noinline) unsigned char __fastcall SbvCmp(tagBV *a, tagBV *b)
{
    tagSBV *right = b->head;
    for (tagSBV *left = a->head; left; left = left->next) {
        if (!right || left->firstBit != right->firstBit || left->bits != right->bits)
            return 0;
        right = right->next;
    }
    return right == 0;
}

__declspec(noinline) void __fastcall SbvSetAll(tagBV *bv, unsigned long count)
{
    unsigned long words = (count + 63) >> 6;
    tagSBV *node = bv->head;
    tagSBV *prev = 0;
    unsigned long first = 0;
    if (words > 1) {
        --words;
        do {
            if (!node)
                node = insertAfter(bv, prev, SbvAlloc(bv));
            node->bits = ~BitWord(0);
            node->firstBit = first;
            first += 64;
            prev = node;
            node = node->next;
        } while (--words);
    }
    if (first < count) {
        if (!node)
            node = insertAfter(bv, prev, SbvAlloc(bv));
        node->firstBit = first;
        do {
            node->bits |= BIT_masks[first & 63];
        } while (++first < count);
    }
}

tagBV *__fastcall BvAllocPbv(tagMEMPOOL pool)
{
    tagBV *bv = tls_8.pools.vectors[pool];
    if (!bv)
        return (tagBV *)getmem(pool, sizeof(tagBV));
    tls_8.pools.vectors[pool] = bv->nextFree;
    bv->head = 0;
    return bv;
}

__declspec(noinline) void __fastcall SbvFree(tagBV *bv)
{
    if (bv) {
        SbvFreeList(bv);
        int pool = bv->pool;
        bv->nextFree = tls_8.pools.vectors[pool];
        tls_8.pools.vectors[pool] = bv;
    }
}

// ---- inline copies for the sites the original's profile inlined ----
// They take the thread state from the caller, which looks it up once.

static __forceinline tagBV *BvAllocPbvInl(ThreadState *state, tagMEMPOOL pool)
{
    tagBV *bv = state->pools.vectors[pool];
    if (!bv)
        return (tagBV *)getmem(pool, sizeof(tagBV));
    state->pools.vectors[pool] = bv->nextFree;
    bv->head = 0;
    return bv;
}

static __forceinline void SbvMinusInl(tagBV *dst, tagBV *src)
{
    tagSBV *a = dst->head;
    tagSBV *b = src->head;
    while (a && b) {
        unsigned long right = b->firstBit;
        unsigned long left = a->firstBit;
        if (left < right) {
            a = a->next;
        } else if (left > right) {
            b = b->next;
        } else {
            a->bits &= ~b->bits;
            b = b->next;
            if (!a->bits) {
                tagSBV *node = a;
                a = a->next;
                SbvFreeNode(dst, node);
            } else {
                a = a->next;
            }
        }
    }
}

static __forceinline void SbvFreeNodeInl(ThreadState *state, tagBV *bv, tagSBV *node)
{
    int pool = bv->pool;
    tagSBV *prev = bv->head;
    while (prev && prev->next != node)
        prev = prev->next;
    if (prev)
        prev->next = node->next;
    else
        bv->head = node->next;

    node->next = 0;
    if (state->pools.first[pool])
        state->pools.last[pool]->next = node;
    else
        state->pools.first[pool] = node;
    state->pools.last[pool] = node;
}

// `alloc`: the new node's allocation is in line, else SbvAddNode is called. `release`: the same for SbvFreeNode.
template <bool alloc, bool release>
static __forceinline void SbvCopyInl(ThreadState *state, tagBV *dst, tagBV *src)
{
    tagSBV *s = src->head;
    tagSBV *p = dst->head;
    tagSBV *prev = p;
    while (s) {
        if (p) {
            prev = p;
            p = p->next;
        } else if (alloc) {
            prev = insertAfter(dst, prev, AllocNodeInl(state, dst));
        } else {
            prev = SbvAddNode(dst, prev);
        }
        prev->firstBit = s->firstBit;
        prev->bits = s->bits;
        s = s->next;
    }
    while (p) {
        tagSBV *next = p->next;
        if (release)
            SbvFreeNodeInl(state, dst, p);
        else
            SbvFreeNode(dst, p);
        p = next;
    }
}

static __forceinline void SbvOrInl(tagBV *dst, tagBV *src)
{
    if (!dst->head) {
        SbvCopy(dst, src);
        return;
    }
    tagSBV **link = &dst->head;
    tagSBV *p = *link;
    tagSBV *s = src->head;
    do {
        if (!s)
            return;
        unsigned long base = s->firstBit;
        unsigned long current = p->firstBit;
        if (current >= base) {
            if (current > base) {
                tagSBV *node = SbvAlloc(dst);
                node->next = p;
                node->firstBit = base;
                *link = node;
                p = node;
                p->bits |= s->bits;
                s = s->next;
            } else {
                p->bits |= s->bits;
                s = s->next;
            }
        }
        link = &p->next;
        p = *link;
    } while (p);
    while (s) {
        tagSBV *node = SbvAlloc(dst);
        node->firstBit = s->firstBit;
        node->bits = s->bits;
        *link = node;
        s = s->next;
        link = &node->next;
    }
}

static __forceinline unsigned char SbvCmpInl(tagBV *a, tagBV *b)
{
    tagSBV *right = b->head;
    for (tagSBV *left = a->head; left; left = left->next) {
        if (!right || left->firstBit != right->firstBit || left->bits != right->bits)
            return 0;
        right = right->next;
    }
    if (right)
        return 0;
    return 1;
}

static __forceinline void SbvFreeListInl(ThreadState *state, tagBV *bv)
{
    if (bv->head) {
        int pool = bv->pool;
        if (state->pools.first[pool])
            state->pools.last[pool]->next = bv->head;
        else
            state->pools.first[pool] = bv->head;
        for (tagSBV *node = bv->head; node; node = node->next) {
            if (!node->next) {
                state->pools.last[pool] = node;
                break;
            }
        }
        bv->head = 0;
    }
}

// The data-flow equation: once an earlier block has changed, the caller no longer needs a copy of
// the old set for comparison.
static __forceinline void SbvCalcDataFlow(tagBV *out, tagBV *gen, tagBV *in, tagBV *kill,
                                          unsigned char *changed)
{
    if (!*changed) {
        ThreadState *state = &tls_8;
        int pool = out->pool;
        tagBV *old = BvAllocPbvInl(state, (tagMEMPOOL)pool);
        old->pool = pool;
        SbvCopyInl<true, false>(state, old, out);
        SbvCopyInl<false, true>(state, out, in);
        SbvMinusInl(out, kill);
        SbvOrInl(out, gen);
        if (SbvCmpInl(out, old))
            *changed = 0;
        else
            *changed = 1;
        SbvFreeListInl(state, old);
        pool = old->pool;
        old->nextFree = state->pools.vectors[pool];
        state->pools.vectors[pool] = old;
    } else {
        ThreadState *state = &tls_8;
        SbvCopyInl<true, true>(state, out, in);
        SbvMinusInl(out, kill);
        SbvOrInl(out, gen);
    }
}

// in = intersection of the predecessors' out sets (the first one copied), out = gen | (in - kill).
static __forceinline void GdfUpdateAvail(tagBLOCK *block, unsigned char *changed)
{
    tagGDFBLK *g = GB(block);
    tagEDGE *e = block->preds;

    if (e && !(block->flags & GNF_SHARE_IN)) {
        SbvCopy(g->availIn, GB(e->src)->availOut);
        for (e = e->next_pred; e; e = e->next_pred)
            SbvAnd(g->availIn, GB(e->src)->availOut);
    }
    SbvCalcDataFlow(g->availOut, g->availGen, g->availIn, g->availKill, changed);
}

// @ 0x100d5210 open 93% regalloc: calls and inlined helpers are those of the original; left are registers, stack slots and block order. The original looks up the thread block once in the branch with the copy of the old set and at each use (SbvAlloc, SbvFreeNode) in the other; guessed profiles for the function and its helpers (c2force counts, about 5000 tried by search) bring the hot path close but give neither its registers nor its slots
void __fastcall GdfCalcAvail(tagBLOCK *first, tagBLOCK *last)
{
    tagBLOCK *b;
    tagEDGE *e;
    unsigned char changed;

    tagBLOCK *end = last->next;
    for (b = first; b != end; b = b->next) {
        if (b->loop && !(b->loop->flags & 1)) {
            for (e = b->succs; e; e = e->next_succ) {
                if (b->number >= e->dst->number) {
                    SbvSetAll(GB(b)->availOut, tlsContext.symtab->nextKey);
                    break;
                }
            }
        }
    }
    do {
        tagBLOCK *stop = last->next;            // read again in every round, as the original does
        changed = 0;
        for (b = first; b != stop; b = b->next)
            GdfUpdateAvail(b, &changed);
    } while (changed);
}
