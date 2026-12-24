// Branches of managed code: jumps, compare-and-branch, and jumps to a function (lowerw.obj).
// build: ltcg /Zc:wchar_t-
#include "managed.h"

// The state of the thread that this file reads. One struct, because the link gives each variable of its own another
// place than it has in the original.
struct ThreadState {
    char field_0[0x12438];
    Tuple *position;                        // 0x12438: where new instructions go
};
__declspec(thread) ThreadState tls_0;

// Unsigned, or floating point where an unordered pair counts as true.
static __forceinline bool TakesUnsigned(Tuple *t, TupleType &type)
{
    return type.BaseType() == 2 || (type.BaseType() == 5 && !(t->condition & 0x20));
}

// @ 0x101b1fe0 forced 0,2,3,4,5,6,7,8,9,11,30,12,28,18,22,23,27,29,1,10/13,14,15,16,17,19,20,21,24,25,26
unsigned long WvmMapCondcodeToOpcode(Tuple *t, TupleType type)
{
    unsigned char relation;
    if (t->opcode == 0x552)
        relation = t->relation;
    else
        relation = t->condition & 0x1f;
    switch (relation) {
    case 1:
        return 0x62a;
    case 2:
        return 0x633;
    case 3:
        if (TakesUnsigned(t, type))
            return 0x632;
        return 0x62e;
    case 4:
        if (TakesUnsigned(t, type))
            return 0x630;
        return 0x62c;
    case 5:
        if (TakesUnsigned(t, type))
            return 0x631;
        return 0x62d;
    default:
        if (TakesUnsigned(t, type))
            return 0x62f;
        return 0x62b;
    }
}

// @ 0x100eb110 open 91% other: only the call of EnterCallSignature differs, apart from the frame (frame align on), one register (s338 ecx) and the block order: the original pushes its last argument after the by-value one, nearest to the return address, and EnterCallSignature (0x100edc10) reads them that way. The link puts stack arguments in that order when all callers have an aligned frame (docs/codegen.md, _FMput), which a frame line does not bring about; no declaration gives it
void WvmLoBranch(tagFUNC *func, Tuple *t)
{
    switch (t->opcode) {
    case 0x546: {
        tagSYMBOL *target = t->src->symbol;
        if (target->labelKind == 3) {
            WvmMakeBranch(0x627, g_103fa134, 0, target->label);
        } else {                            // the jump leaves the function: a tail call
            unsigned char known = target->function && target->function->state >= 0 && target->function->state <= 5;
            tagCALLSIGNATURE *signature = Tuple::EnterCallSignature(0, 0, g_103f99c4, 0);
            if (!known)
                to_be_emitted(t->src->symbol, t->src->symbol->field_36 >> 5 & 1);
            tagCALLDESCR *descr = (tagCALLDESCR *)getmem(0, sizeof(tagCALLDESCR));
            descr->field_0 = 0;
            descr->signature = signature;
            descr->callee = t->src->symbol;
            WvmMakeCall(0x61f, g_103fa118, t->src, 0, descr);
        }
        break;
    }
    case 0x547: {
        Tuple *compare = Read_next(t->src)->sym->definition;
        unsigned char relation = t->condition & 0x1f;
        if ((relation == 1 || relation == 2) && compare->opcode == 0x53d && Read_kind(Read_next(compare->src)) == 7
                && Read_next(compare->src)->constant == 0 && SizeOf(Read_next(compare->src)->type) <= 8) {
            // Equal or not equal to zero.
            WvmLoOperand(func, compare->src);
            relation = t->condition & 0x1f;
            unsigned long opcode = 0x628 + (relation != 1);
            WvmMakeBranch(opcode, g_103fa10c, relation, t->src->symbol->label);
        } else {
            WvmLoOperand(func, Read_next(t->src));
            TupleType type = compare->type;
            relation = t->condition & 0x1f;
            WvmMakeBranch(WvmMapCondcodeToOpcode(t, type), type, relation,
                          t->src->symbol->label);
        }
        break;
    }
    default:
        if (func->flags & 0x4e00000)
            Tuple::InsertBefore(tls_0.position, Tuple::Copy(t, FunctionPool));
        break;
    }
}
