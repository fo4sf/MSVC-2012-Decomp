// build: ltcg /O2 /Oy-
// Value numbering of an assignment: find the hash entry of (ASSIGN, type, destination, source), or make one with a new
// hash symbol, and record what invalidates it: the symbols' kill lists and the sparse bit vectors built from them.
#include <intrin.h>
#pragma intrinsic(_BitScanForward)

#include "valuehash.h"

typedef unsigned __int64 BitWord;
extern const BitWord BIT_clear_masks[];

#pragma pack(push, 4)
struct tagSBVNEXTPOS {
    tagSBV *node;
    BitWord remaining;
};
#pragma pack(pop)

tagBV *BvAllocPbv(tagMEMPOOL pool);

// Stand-in with the body of SbvNextEx (bitvect.obj): the whole program's build sees that it does not keep `pos`.
__declspec(noinline) unsigned long SbvNextEx(tagBV *bv, tagSBVNEXTPOS *pos)
{
    if (bv) {
        pos->node = bv->head;
        if (pos->node)
            pos->remaining = pos->node->bits;
        else
            pos->remaining = 0;
    } else if (!pos->remaining) {
        if (!pos->node)
            return ~0UL;
        pos->node = pos->node->next;
        if (!pos->node)
            return ~0UL;
        pos->remaining = pos->node->bits;
    }
    unsigned long low = (unsigned long)pos->remaining;
    unsigned long base, word, bit;
    if (low) {
        base = 0;
        word = low;
    } else {
        base = 32;
        word = (unsigned long)(pos->remaining >> 32);
    }
    if (!_BitScanForward(&bit, word))
        return ~0UL;
    unsigned long index = pos->node->firstBit + bit + base;
    pos->remaining &= BIT_clear_masks[index & 63];
    return index;
}

// SbvAlloc as inlined: a refill reserves ten nodes and returns the first. FindsEmpty is no part of the source: it gives
// the copies two sets of counts in the profile that is forced here (chosen, not recorded): refills are common or rare.
template <bool FindsEmpty> __forceinline tagSBV *allocateNode(tagBV *bv)
{
    int pool = bv->pool;
    tagSBV *node = State()->pools.first[pool];
    if (node) {
        State()->pools.first[pool] = node->next;
    } else {
        node = (tagSBV *)getmem(pool, 10 * sizeof(tagSBV));
        tagSBV *end = node + 9;
        tagSBV *item = node + 1;
        State()->pools.first[pool] = item;
        while (item < end) {
            item->next = item + 1;
            ++item;
        }
        State()->pools.last[pool] = end;
        end->next = 0;
    }
    node->firstBit = 0;
    node->next = 0;
    node->bits = 0;
    return node;
}

// The original inlines the allocator at some of these places and calls it at others.
template <bool Inline, bool FindsEmpty> __forceinline tagSBV *NewNode(tagBV *bv)
{
    return Inline ? allocateNode<FindsEmpty>(bv) : SbvAlloc(bv);
}

// Where a bit is set: the profile differs from place to place, and with it whether the allocator is inlined there.
enum BitPlace {
    InHashSymbols,
    InFirstKillVector,
    InNewVector,
    InTargetDependents,
    InSourceDependents,
    InAssignments
};

template <BitPlace Place> __forceinline tagSBV *GetOrAddNode(tagBV *bv, unsigned long bit)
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
    node = NewNode<Place == InFirstKillVector || Place == InTargetDependents, true>(bv);
    node->firstBit = first;
    node->next = *link;
    *link = node;
    return node;
}

template <BitPlace Place> __forceinline void SetBit(tagBV *bv, unsigned long bit)
{
    GetOrAddNode<Place>(bv, bit)->bits |= BIT_masks[bit & 63];
}

template <bool Inline> __forceinline tagSBV *AppendNode(tagBV *bv, tagSBV *prev)
{
    if (!Inline)
        return SbvAddNode(bv, prev);
    tagSBV *node = allocateNode<false>(bv);
    if (prev) {
        node->next = prev->next;
        prev->next = node;
    } else {
        node->next = bv->head;
        bv->head = node;
    }
    return node;
}

// SbvCopy: reuse the old nodes, then grow; what is left over goes back to the pool.
template <bool Inline> __forceinline void CopyVector(tagBV *dst, tagBV *src)
{
    tagSBV *s = src->head;
    tagSBV *p = dst->head;
    tagSBV *prev = p;
    while (s) {
        if (p) {
            prev = p;
            p = p->next;
        } else {
            prev = AppendNode<Inline>(dst, prev);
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

// SbvOr: merge the sorted words.
template <bool Inline> __forceinline void OrVector(tagBV *dst, tagBV *src)
{
    if (!dst->head) {
        CopyVector<Inline>(dst, src);
        return;
    }
    tagSBV **link = &dst->head;
    tagSBV *s = src->head;
    tagSBV *p = *link;
    do {
        if (!s)
            return;
        unsigned long base = s->firstBit;
        unsigned long current = p->firstBit;
        if (current >= base) {
            if (current > base) {
                tagSBV *node = NewNode<Inline, false>(dst);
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
        tagSBV *node = NewNode<Inline, false>(dst);
        node->firstBit = s->firstBit;
        node->bits = s->bits;
        *link = node;
        s = s->next;
        link = &node->next;
    }
}

// SbvFreeList: splice the whole chain into the pool's free list.
__forceinline void ClearVector(tagBV *bv)
{
    if (bv->head) {
        int pool = bv->pool;
        if (State()->pools.first[pool])
            State()->pools.last[pool]->next = bv->head;
        else
            State()->pools.first[pool] = bv->head;
        for (tagSBV *node = bv->head; node; node = node->next) {
            if (!node->next) {
                State()->pools.last[pool] = node;
                break;
            }
        }
        bv->head = 0;
    }
}

// SbvNextEx(0, pos), inlined. First tells the two loops of the caller apart, whose profiles differ.
template <bool First> __forceinline unsigned long ScanNext(tagSBVNEXTPOS *pos)
{
    if (!pos->remaining) {
        if (!pos->node)
            return ~0UL;
        pos->node = pos->node->next;
        if (!pos->node)
            return ~0UL;
        pos->remaining = pos->node->bits;
    }
    unsigned long low = (unsigned long)pos->remaining;
    unsigned long base, word;
    if (low) {
        base = 0;
        word = low;
    } else {
        base = 32;
        word = (unsigned long)(pos->remaining >> 32);
    }
    unsigned long bit, index;
    if (_BitScanForward(&bit, word)) {
        bit += base;
        index = pos->node->firstBit + bit;
        pos->remaining &= BIT_clear_masks[index & 63];
    } else {
        index = ~0UL;
    }
    return index;
}

// HshRebuildAllAliasIndirKillVector (0x10139940), inlined.
__forceinline void RebuildIndirKillVector()
{
    if (State()->indirKills) {
        ClearVector(State()->indirKills);
        tagSBVNEXTPOS pos;
        for (unsigned long i = SbvNextEx(State()->indirSymbols[0], &pos); i != ~0UL; i = ScanNext<true>(&pos))
            OrVector<true>(State()->indirKills, State()->killVectors[i]);
        tagSBVNEXTPOS other;
        for (unsigned long j = SbvNextEx(State()->indirSymbols[1], &other); j != ~0UL; j = ScanNext<false>(&other))
            OrVector<false>(State()->indirKills, State()->killVectors[j]);
    }
}

__forceinline tagBV *NewVector()
{
    tagBV *bv = BvAllocPbv((tagMEMPOOL)12);
    bv->pool = 12;
    return bv;
}

// HshAddToKillList with HshInsertKill inlined: writing sym kills kill's entry. First says which of the two places
// this is: the original inlines the bit setting differently in each.
template <bool First> __forceinline void AddToKillList(tagSYM *sym, tagSYM *kill)
{
    for (KillNode *n = sym->kills; n; n = n->next)
        if (n->sym == kill)
            return;

    KillNode *node = (KillNode *)getmem(12, sizeof(KillNode));
    node->sym = kill;
    node->next = sym->kills;
    sym->kills = node;
    node->owner = sym;
    node->nextKiller = kill->killedBy;
    kill->killedBy = node;

    if (!kill->killVector) {
        tagBV *bv = NewVector();
        kill->killVector = bv;
        SetBit<First ? InFirstKillVector : InNewVector>(bv, kill->id);
    }
    if (!sym->killVector) {
        tagBV *bv = NewVector();
        sym->killVector = bv;
        if (First)
            SbvSetBit(bv, sym->id);
        else
            SetBit<InNewVector>(bv, sym->id);
    }
    HshUpdateKillVectors(kill);
    if (!State()->field_eab0)
        RebuildIndirKillVector();
}

template <BitPlace Place> __forceinline void AddDependent(tagSYM *sym, tagSYM *entry)
{
    if (!sym->dependents)
        sym->dependents = NewVector();
    SetBit<Place>(sym->dependents, entry->id);
}

// A constant of any type; its first byte takes part in the key.
union ConstantValue {
    __int64 integer;
    unsigned char bytes[8];
};

// What an operand adds to the key of its entry (HshGetLeafVal, inlined).
__forceinline unsigned LeafValue(Tuple *t)
{
    if (!t)
        return 0;
    switch (t->kind) {
    case 1:
    case 2:
    case 3:
        return t->sym->id;
    case 4:
        return t->sym->offset;
    case 5:
    case 6:
        return t->sym->id;
    case 7:
    {
        ConstantValue value;
        value.integer = t->value;
        return value.bytes[0];
    }
    // Kinds 8 and 11 have no symbol: the word that is there itself, a case for each as in the original's jump table.
    case 8:
        return (unsigned)t->sym;
    case 11:
        return (unsigned)t->sym;
    default:
        __assume(0);
    }
}

// HshGetKey, inlined.
__forceinline unsigned KeySlot(unsigned long opcode, TupleType type)
{
    unsigned sum = opcode + (type.bits & 0xfff);
    for (int i = 0; State()->sources[i]; ++i)
        sum += LeafValue(State()->sources[i]);
    return sum % 101;
}

// Alignment is one plus the exponent.
__forceinline unsigned char EncodeAlignment(unsigned bytes)
{
    unsigned bits = 0;
    while (bytes >>= 1)
        ++bits;
    unsigned char result = (unsigned char)bits;
    return ++result;
}

// A floating-point value is aligned to eight bytes at most.
__forceinline unsigned char RestrictAlignment(unsigned char alignment, TupleType type)
{
    if ((type.BaseType() == 6 || type.BaseType() == 7) &&
        (1i64 << (unsigned char)(alignment - 1)) > 8)
        return EncodeAlignment(8);
    return alignment;
}

__forceinline tagSYM *MakeTemporary(TupleType &type, unsigned char pool)
{
    tagSYM *sym = SymAlloc(pool);
    sym->type = type;
    sym->size = type.bits & 0xfff;
    sym->kind = 3;
    sym->base = sym;
    unsigned char alignment = ((unsigned short)type.bits & 0xfff)
        ? EncodeAlignment((type.bits & 0xfff) * 2 - 1) : EncodeAlignment(8);
    sym->sizeBits = RestrictAlignment(alignment, type);
    return sym;
}

// SymMakeHashVar (0x100a7410), inlined.
__forceinline tagSYM *MakeHashVar(TupleType type)
{
    return MakeTemporary(type, 15);
}

// Whether the kind of t is in the set: the mask that is left of it. The early return is kept because the original
// tests the mask and then uses it as the answer.
__forceinline unsigned KindIn(Tuple *t, unsigned kinds)
{
    unsigned char kind = t->kind;
    unsigned mask = (1 << kind) & kinds;
    if (!mask)
        return 0;
    return mask;
}

// A leaf that an entry holds already must not be shared: a copy of it, or the leaf itself.
__forceinline Tuple *UnsharedLeaf(Tuple *t)
{
    if (t->operandFlags & 0x40)
        return Tuple::Copy(t, (tagMEMPOOL)0);
    return t;
}

// An operand kept in a hash entry; a leaf is marked as held.
__forceinline Tuple *KeepOperand(Tuple *t)
{
    Tuple *kept = t;
    if (KindIn(t, 0xffe)) {
        kept = UnsharedLeaf(t);
        kept->operandFlags |= 0x40;
    }
    return kept;
}

// The symbol that is read, if there is one.
__forceinline tagSYM *SourceSym(Tuple *t)
{
    if (KindIn(t, 6))
        return t->sym;
    if (KindIn(t, 0x60))                            // in memory: its symbol is in the same field
        return t->sym;
    return 0;
}

// The symbol that is written: a register or symbol, or the one of a memory operand (the same field; the original has
// the test of the kind).
__forceinline tagSYM *SymOf(Tuple *t)
{
    if (KindIn(t, 6))
        return t->sym;
    return t->sym;
}

extern TupleType g_103e79d4;                       // the type of the hash symbol of operation 0x53d

// HshInsertEntry (0x101842e0), inlined: a new entry for the operation on the source operands, with a hash symbol of its own.
__forceinline tagHASHENTRY *InsertEntry(unsigned slot, unsigned long opcode, TupleType type)
{
    tagHASHENTRY *entry = (tagHASHENTRY *)getmem(13, sizeof(tagHASHENTRY));
    tagSYM *sym = MakeHashVar(opcode == 0x53d ? g_103e79d4 : type);
    SetBit<InHashSymbols>(State()->hashSymbols, sym->id);
    entry->sym = sym;
    sym->entry = entry;
    entry->opcode = opcode;
    entry->type = type;

    Tuple *operands = KeepOperand(State()->sources[0]);
    Tuple *last = operands;
    for (int i = 1; State()->sources[i]; ++i) {
        Tuple *operand = KeepOperand(State()->sources[i]);
        last->next = operand;
        last = operand;
    }
    entry->src = operands;

    entry->next = State()->buckets[slot];
    State()->buckets[slot] = entry;
    ++State()->entries;
    return entry;
}

// @ 0x100d8d20 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,43,44,45,46,47,48,49,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,203,189,190,191,192,193,194,195,196,197,198,199,200,206,207,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,73,70,71,72,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,108,109,110,111,112,113,114,115,116,117,118,255,105,106,107,257,119,120,209,210,211,121,122,123,124,125,126,127,128,129,130,131,74,75,76,77,78,79,80,81,82,83,321,132,133,134,135,136,137,138,139,140,141,142,143,144,145,146,147,148,149,150,151,155,152,153,154,166,167,168,169,170,171,172,173,174,175,176,177,178,179,180,181,182,183,184,104,185,186,187,188,244,156,157,158,159,160,161,162,163,164,165,325,208,212,201,202,291,292,293,294,295,296,261,204,205,297,298,299,300,301,302,213,214,215,238,235,236,237~,262,248,245,246,247~,216,217,218,221,219,220~,230,259,232,233,234,222,223,224,228,229,226,227,225,249,239,240,241,242,243,250,251,252,253,254,258,256,260,283,357,284,285,286,287,288,289,290,341,231,273,274,275,276,277,315,314~,317,316~,313,263,264,265,266,267,268,269,270,271,272,278,279,280,281,282,303,304,305,306,307,308,309,310,311,312,318,319,320,322,323,324,326,327,328/329,330,331,332,333,334,335,336,337,338,339,340,342,343,344,345,346,347,348,349,350,351,352,353,354,355,356; lines docs/forced/100d8d20.txt
tagSYM *HshEnterAssign(Tuple *t, unsigned char recordCopy)
{
    Tuple *target = t->dst;
    TupleType type = t->type;
    Tuple *source = t->src;
    HshMakeSrcList(2, t->dst, t->src);
    unsigned slot = KeySlot(0x510, type);
    tagSYM *result;
    tagHASHENTRY *entry = HshFindEntry(slot, 0x510, type);
    if (entry) {
        result = entry->sym;
    } else {
        entry = InsertEntry(slot, 0x510, type);
        entry->src->operandFlags &= ~0x2000;
        entry->src->operandFlags &= ~0x100;

        tagSYM *entrySym = entry->sym;
        tagSYM *sourceSym = SourceSym(source);
        tagSYM *targetSym = SymOf(target);
        if (sourceSym) {
            AddToKillList<true>(sourceSym, entrySym);
            AddDependent<InSourceDependents>(sourceSym, entrySym);
            if (sourceSym->kind == 3)
                SbvSetBit(State()->hashCopies, entrySym->id);
        }
        SetBit<InAssignments>(State()->assignments, entrySym->id);
        AddToKillList<false>(targetSym, entrySym);
        AddDependent<InTargetDependents>(targetSym, entrySym);
        if (recordCopy && sourceSym != targetSym) {
            AssignNode *node = (AssignNode *)getmem(12, sizeof(AssignNode));
            node->sym = entrySym;
            node->next = targetSym->assigns;
            targetSym->assigns = node;
        }
        result = entrySym;
    }
    t->valueSym = result;
    if (t->flags & 0x20)
        result->flags |= 0x100;
    return result;
}
