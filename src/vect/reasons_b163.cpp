// build: ltcg
// Is there anything in a loop that cannot be vectorised? The answer is 0, or the number of the reason for the diagnostic.
#include "statements_b163.h"

struct tagINTR_INFO { unsigned __int64 attrs; char field_8[0x10]; };
extern const tagINTR_INFO Intrin_attrs[];

// The state starts 8 bytes into the thread-local block. The link of this file gives the names it does not define their
// places in alphabetical order, so this one has to come first to stand at 0.
struct VectState { char field_0[0xf5cc]; bool failed; };
struct ThreadBlock { char header[8]; VectState state; };
extern __declspec(thread) ThreadBlock AllThreadData;
bool __fastcall sub_101a3ef0(Tuple *t, Tuple *loop, bool backwardOnly);

// Two bodies from vect/address.cpp and tupleGetSet/operands.cpp: the caller relies on the registers they leave alone.
__declspec(noinline) unsigned short Tuple::get_intrinNum() { return intrinNum; }

__declspec(noinline) bool VECT_IsMemoryOperation(Tuple *t)
{
    if (t->opcode == 0x512)
        return true;
    if (t->opcode == 0x510 && t->dst->kind == 6)
        return true;
    return false;
}


// @ 0x101e7ef0 exact
int __fastcall sub_101e7ef0(tagFUNC *func, Tuple *loop)
{
    VectState *state = &AllThreadData.state;
    __assume(state != 0);
    if (state->failed)
        return 0x2a;
    DoLoop *info = (DoLoop *)loop->field_3c;
    if (info->field_b3)
        return 0x29;
    if (info->field_c2)
        return 0x2a;
    if (info->field_c1)
        return 0x2a;
    if (info->field_b1)
        return 0;
    tagBLOCK *end = BlockOf(loop->next);
    for (tagBLOCK *stmt = BlockOf(info->body); stmt && stmt != end; stmt = stmt->next) {
        for (Tuple *t = stmt->first->next; t != stmt->last; t = t->next) {
            if (!(t->flags & TUPLE_IS_INSTR) || t->opcode == 0x529)
                continue;
            if (t->kind == 0xe)
                return 0x2c;
            if (t->kind == 0x12) {
                unsigned short number = t->intrinNum;
                __assume(t != 0);
                if ((Intrin_attrs[t->get_intrinNum()].attrs & 0x700) | (Intrin_attrs[number].attrs & 0x20000000))
                    return 0x2f;
                if ((Intrin_attrs[t->get_intrinNum()].attrs & 0x40008800) | (Intrin_attrs[t->intrinNum].attrs & 0x4000))
                    return 0x2f;
            }
            if (VECT_IsMemoryOperation(t)) {
                struct MemRef { char field_0[0xc]; Tuple *base; } *ref = (MemRef *)t->field_14;
                if (!ref)
                    return 0x28;
                if (ref->base->kind != 3)
                    return 0x2a;
                if (sub_101a3ef0(t, loop, false))
                    return 0x2a;
            }
        }
    }
    return 0;
}
