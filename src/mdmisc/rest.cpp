// Loading an immediate as a short offset from another register that already holds a value near it.
#include "tuple.h"

struct tagSYM {
    char field_0[0xc];
    tagSYM *full;           // the full register this one is a part of
    char field_10[0x10];
    unsigned number;
    int bits;
};

static __forceinline unsigned Number(tagSYM *s) { __assume(s != 0); return s->number; }
// r8 to r15: the instruction needs a REX prefix.
static __forceinline int IsExt(tagSYM *s) { return Number(s) >= 9 && Number(s) <= 16; }
static __forceinline __int64 ValueOf(Tuple *t) { return *(__int64 *)&t->field_28; }
static __forceinline unsigned short SizeOf(Tuple *t) { return (unsigned short)t->type.bits & 0xfff; }

// @ 0x10141850 forced 0,1,2,3,9,12,13,16,17,18,19,20,22,21,14,15,10,11,4,5,6,7,8~; reg _rex$1 ecx; reg _same$1 edx
int MdmCanShortenLoadImmedWithReg(Tuple *t, Tuple *other, tagSYM *reg)
{
    __int64 value = ValueOf(t->src);
    __int64 diff = value - ValueOf(other);
    // Nested, not an early return: this form keeps the original's three-way test of the high half.
    if ((unsigned __int64)(diff + 0x80) <= 0xff) {
        Tuple *dst = t->dst;
        int size = reg->bits >> 3;
        if (SizeOf(dst) > size) {
            unsigned short eight = 8;       // in a variable: the original compares two registers
            __assume(size > 0);
            if (eight != SizeOf(dst) || size != 4 || value < 0)
                return 0;
        }
        int rex = IsExt(reg->full);
        rex |= IsExt(dst->reg->full);
        int same = 1;
        if ((int)diff != 0 || (unsigned)((unsigned __int64)diff >> 32) != 0)
            same = 0;
        return same * 2 + 2 - rex;
    }
    return 0;
}
