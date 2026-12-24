// build: /O2
// A new definition on a rename stack.
#include "decls.h"

static __forceinline tagSBV *AllocateNode(tagBV *bv)
{
    int pool = bv->pool;
    tagSBV *node = tls_450.first[pool];
    if (node) {
        tls_450.first[pool] = node->next;
    } else {
        node = (tagSBV *)getmem(pool, 10 * sizeof(tagSBV));
        tagSBV *item = node + 1;
        tagSBV *end = node + 9;
        tls_450.first[pool] = item;
        while (item < end) {
            item->next = item + 1;
            ++item;
        }
        tls_450.last[pool] = end;
        end->next = 0;
    }
    node->firstBit = 0;
    node->next = 0;
    node->bits = 0;
    return node;
}

static __forceinline tagSBV *GetOrAddNode(tagBV *bv, unsigned long bit)
{
    unsigned long first = bit & ~63UL;
    tagSBV **link = &bv->head;
    tagSBV *node = *link;
    while (node) {
        if (node->firstBit >= first) {
            if (node->firstBit == first)
                return node;
            break;
        }
        link = &node->next;
        node = *link;
    }
    node = AllocateNode(bv);
    node->firstBit = first;
    node->next = *link;
    *link = node;
    return node;
}

static __forceinline unsigned Capacity()
{
    unsigned *capacity = &tls_114a8;
    __assume(capacity != 0);
    return *capacity;
}

// SsaOptPushDef (0x10158480), inlined.
static __forceinline void PushDef(Tuple *t, SSA_CONTEXT context, Tuple *leaf, int hash)
{
    if (context == SSA_CONTEXT_ONE && !(leaf->flags & 1) && t->kind != 0x17) {
        Tuple *def = leaf->ud_link;
        if (def && (def->ssaKind != 2 || def->ud_link->opcode != 0x529))
            leaf->ud_link = 0;
    }
    if (!leaf->ssaKind) {
        ++tls_114dc;
        leaf->set_ssa_DefNo(tls_114dc);
        leaf->ssaKind = context;
        if (context == SSA_CONTEXT_TWO)
            leaf->ud_link = t;
        if (tls_114dc >= tls_114a8)
            SsaRealloc(Capacity(), 1);
    }
    tls_11488[leaf->defNo] = hash;
}

inline void Tuple::set_ssa_DefNo(unsigned value)
{
    defNo = value;
}

// @ 0x1005dbf0 open 81% regalloc: needs frame align on; the pool size is compared and changed in memory and the thread block loaded again; register search with and without a guessed profile stays far off
tagOPTRENAME *SsaOptPushDefRename(Tuple *t, SSA_CONTEXT context, Tuple *leaf, int hash, tagBLOCK *block)
{
    PushDef(t, context, leaf, hash);
    tagBV *inUse;
    tagOPTRENAME **stack = &SsaObtainStackAndBv(t, leaf, &inUse)[hash];
    tagOPTRENAME *old = *stack;
    tagOPTRENAME *ren = (tagOPTRENAME *)PoolAlloc(MEMPOOL_18, sizeof(tagOPTRENAME));
    ren->def = leaf;
    ren->prev = old;
    ren->state = 1;
    ren->hash = hash;
    ren->block = block;
    ren->uses = 0;
    if (tls_114b8)
        ren = SsaOptMaintainAssociateSet(leaf, t, hash, ren, old, block);
    tagOPTRENAME *below = *stack;
    ren->prev = below;
    *stack = ren;
    GetOrAddNode(inUse, hash)->bits |= BIT_masks[hash & 63];
    if (t->opcode == 0x529)
        ren->killActions = below->killActions;
    tls_11484[leaf->defNo] = ren;
    return ren;
}
