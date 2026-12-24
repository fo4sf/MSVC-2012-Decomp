// The vectors of forward edges, and the end of the partial definitions in a block.
#include "decls.h"

struct SsaForwardVect {
    int field_0;                                        // 0x0
    unsigned count;                                     // 0x4, forward edges of this definition
    char *vect;                                         // 0x8
};
extern __declspec(thread) SsaForwardVect *tls_114cc;    // by definition number

// @ 0x10169170 open 86% regalloc: with frame align on and seven registers forced, left are base and index swapped in two addresses, 0xff8 kept in ebx before its cmp, and two scheduling choices; 15 spellings of the sums tried
void SsaAllocateForwardVects()
{
    for (unsigned i = 0; i <= tls_114dc; ++i) {
        unsigned n = tls_114cc[i].count;
        if (n) {
            ++n;
            tls_114cc[i].count = n;
            n = n * 8;
            tls_114cc[i].vect = PoolAlloc(0x1a, n);
        }
    }
}

static __forceinline unsigned long NextSetPos(BitWord bits)
{
    unsigned long low = (unsigned long)bits;
    unsigned long word, base;
    if (low) {
        base = 0;
        word = low;
    } else {
        base = 32;
        word = (unsigned long)(bits >> 32);
    }
    unsigned long offset;
    if (_BitScanForward(&offset, word))
        return offset + base;
    return ~0UL;
}

// NextBit of decls.h, with the test for no bit where this function has it.
static __forceinline unsigned long NextBit2(tagSBV *&node, BitWord &bits)
{
    if (!bits) {
        if (!node)
            return ~0UL;
        node = node->next;
        if (!node)
            return ~0UL;
        bits = node->bits;
    }
    unsigned long bit = NextSetPos(bits);
    if (bit != ~0UL) {
        bit += node->firstBit;
        bits &= BIT_clear_masks[bit & 63];
    }
    return bit;
}

static __forceinline unsigned long NextBit3(tagSBV *&node, BitWord &bits)
{
    unsigned long bit = NextBit2(node, bits);
    __assume(bit == ~0UL || node != 0);
    return bit;
}

// @ 0x1008eeb0 forced 0,1,2,3,4,5,6,8,10,23,28,29,31,32,34,35,36,37,38,24,26,25,11,12,13,14,15,16,21,30,9,17,19,22,27,20~,18,33/7; frame align pad; reg _i$1 ecx; reg t417 ecx; order 1 5 < 6 < 3
void SsaLoptTerminatePartials(tagBLOCK *block)
{
    tagSBVNEXTPOS pos;
    unsigned long i = SbvNextEx(tls_11474, &pos);
    if (i == ~0UL)
        return;
    BitWord bits = pos.bits;
    tagSBV *node = pos.node;
    for (; i != ~0UL; i = NextBit3(node, bits)) {
        tagOPTRENAME *ren = tls_11464[i];
        Tuple *def = ren->def;
        if (def->ssaKind != 1) {
            tagSYM *sym = UnaliasedScalarSym(def);
            if (sym->base != sym && !IsWholeReg(sym))
                SsaOptInsertRho(def, block->last, ren, block);
        }
    }
}
