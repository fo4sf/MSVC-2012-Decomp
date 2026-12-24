// build: ltcg /Ob1
// Puts a no-op after every call that would otherwise be the last instruction before a 0x54e (the end of a segment).
#include "tuple.h"
struct tagBLOCK {
    char field_0[0x1c];
    Tuple *first;
    Tuple *last;
};
struct BLOCKLIST {
    tagBLOCK *head;
    tagBLOCK *tail;
};
struct tagFUNC {
    char field_0[8];
    BLOCKLIST *blocks;
    char field_c[0xe4 - 0xc];
    unsigned flags;
};
struct ThreadState { char field_0[8]; char state[0x12000]; };
__declspec(thread) ThreadState tls_0;
// The real body: the caller relies on it leaving ecx alone.
__declspec(noinline) Tuple *Tuple::FindPrevOpcode(Tuple *t, unsigned long opcode)
{
    for (t = t->prev; t; t = t->prev)
        if (t->opcode == opcode)
            return t;
    return 0;
}
// A second opcode, or the link would build the constant into the search.
Tuple *OtherSearch(Tuple *t) { return Tuple::FindPrevOpcode(t, 0x54e); }
extern TupleType g_103fa80c;
extern TupleType g_103fa814;
static __forceinline unsigned char KindOf(Tuple *t) { unsigned char kind = t->kind; __assume(t != 0); return kind; }
void MdmEnsureSegNotIllegalEnd(tagFUNC *func, Tuple *t, Tuple *last);

// @ 0x101046e0 forced 0,5,6,12,1,2,3,4/7,8,9,10,11; frame align on; reg t275 ecx
void MdmEnsureNotIllegalEnd(tagFUNC *func)
{
    Tuple *t = func->blocks->head->first;
    while ((t = Tuple::FindNextOpcode(t, 0x54e)) != 0) {
        Tuple *instr = Tuple::FindPrevInstrBB(t);
        if (instr && KindOf(instr) == 0xe) {
            Tuple *nop = Tuple::MakeUnaryNoDst(0xfb, g_103fa814, Tuple::MakeIntConst(g_103fa80c, 3), Tuple::InsertBefore, t);
            nop->set_region(instr->region);
            nop->field_2c = instr->field_2c;
        }
    }
    MdmEnsureSegNotIllegalEnd(func, func->blocks->tail->last, func->blocks->tail->last->prev);
    char *state = tls_0.state;
    __assume(state != 0);
    if (*(int *)(state + 0x107f4) != 0 && !(func->flags & 0x80000)) {
        Tuple *end = func->blocks->tail->last->prev;
        while (end) {
            Tuple *split = Tuple::FindPrevOpcode(end, 0x59f);
            if (split)
                MdmEnsureSegNotIllegalEnd(func, split, end);
            end = split;
        }
    }
}
