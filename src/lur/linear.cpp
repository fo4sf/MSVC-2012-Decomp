// LurIsLinearAddress: decide whether a tuple's address is a linear expression of the loop.

#include "lur.h"

class ValidateNoWorkerWrite {};
template <class T, class V> class AccessControlled {
    T value;
public:
    operator T() const { return value; }
};
extern AccessControlled<int, ValidateNoWorkerWrite> NoCodeGenPass;

struct LIIndirSym {
    char pad_0[8];
    unsigned char byte_8;
    unsigned char flags_9;
    unsigned char flags_a;
    char pad_b;
    struct LIIndirInfo *info_c;
    char pad_10[0x44 - 0x10];
    unsigned char flags_44;
};
struct LIIndirInfo { char pad_0[0x10]; int field_10; };
struct LILoop { char pad_0[0x40]; int field_40; };

extern __declspec(thread) int tls_efc8;

int __fastcall LurAddressExpressionIsLinear(tagLOOP *loop, Tuple *t, __int64 *step);

// A symbol in memory whose address is known here.
static __forceinline bool IsMemorySym(LIIndirSym *s)
{
    return s->info_c->field_10 == 0
        && (s->byte_8 == 4 || s->byte_8 == 3 || s->byte_8 == 5 || s->byte_8 == 6)
        && !((s->flags_9 & 2) && (s->flags_a & 0x80));
}

// @ 0x100889c0 forced 0,2,7,16,17,18~,6,22,23,24,8,9,10,14,15~,19,20,21,11,12,13,1/3,4,5; reg _loop$1 edi
int __fastcall LurIsLinearAddress(tagLOOP *loop, Tuple *t)
{
    __int64 step;
    if (((LILoop *)loop)->field_40 == 0)
        return 0;
    tls_efc8 = 0;
    Tuple *base = t->src;
    if ((NoCodeGenPass
         ? base->kind == 1 || base->kind == 2 && (((LIIndirSym *)base->sym)->flags_44 & 4)
         : base->kind == 1 || base->kind == 2 && IsMemorySym((LIIndirSym *)base->sym))
        && base->prev && LurAddressExpressionIsLinear(loop, base->prev->prev, &step)
        && tls_efc8 && step == ((unsigned short)t->type.bits & 0xfff))
        return 1;
    return 0;
}
