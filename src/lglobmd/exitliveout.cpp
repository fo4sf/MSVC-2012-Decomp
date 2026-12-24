// Exit liveness for scalar and vector register banks.
#include "tuple.h"

struct tagSYM {
    TupleType type;
    int field_4;
    unsigned char field_8;
    unsigned char flags;
    char field_a[2];
    tagSYM *alias;
    char field_10[0x10];
    unsigned reg;
    char field_24[0x40];
};
struct ExitState {
    char field_0[0x113f4];
    tagSYM *slots;
    char field_113f8[0x2bc];
    unsigned resultReg;
};
extern __declspec(thread) ExitState tls_0;
extern const unsigned long RegAttrib[];
tagSYM *MscGetCorrespondingXMMRegister(tagSYM *, int);

// @ 0x10079cd0 forced 0,1,3,4,5,9,10,12,13,14,18,19,20,22,6,8,7,11,2,15,17,16,21; reg t600 ecx; prio t594 first; reg t594 ecx; reg t593 eax
void LmdInsertExitLiveOut(Tuple *exit)
{
    unsigned result = tls_0.resultReg;
    if (result) {
        Tuple *t = Tuple::MakeExcept(0x577, tls_0.slots[result].type);
        Tuple::AppendSrc(t, Tuple::MakePhysReg(result, tls_0.slots[result].type));
        Tuple::InsertAfter(exit, t);
    }
    Tuple *stack = Tuple::MakeExcept(0x577, tls_0.slots[5].type);
    Tuple::AppendSrc(stack, Tuple::MakePhysReg(5, tls_0.slots[5].type));
    Tuple::InsertAfter(exit, stack);

    Tuple *scalar = 0;
    for (unsigned i = 1; i <= 16; ++i) {
        if ((RegAttrib[i] & 3) == 1) {
            unsigned reg = tls_0.slots[i].alias->reg;
            if (tls_0.slots[reg].flags & 0x10) {
                Tuple *src = Tuple::MakePhysReg(reg, tls_0.slots[reg].type);
                if (!scalar)
                    scalar = Tuple::MakeExcept(0x577, tls_0.slots[1].type);
                Tuple::AppendSrc(scalar, src);
            }
        }
    }
    if (scalar)
        Tuple::InsertAfter(exit, scalar);

    Tuple *vector = 0;
    for (unsigned i = 0x140; i <= 0x14f; ++i) {
        if ((RegAttrib[i] & 3) == 1) {
            unsigned reg = MscGetCorrespondingXMMRegister(tls_0.slots + i, 0)->reg;
            if (tls_0.slots[reg].flags & 0x10) {
                Tuple *src = Tuple::MakePhysReg(reg, tls_0.slots[reg].type);
                if (!vector)
                    vector = Tuple::MakeExcept(0x577, tls_0.slots[0x90].type);
                Tuple::AppendSrc(vector, src);
            }
        }
    }
    if (vector)
        Tuple::InsertAfter(exit, vector);
}
