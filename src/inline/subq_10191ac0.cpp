// @ 0x10191ac0 open 92% regalloc: from is in esi and value in ebx in the original; ours has from in ebx and spills value
// Puts the callee's return value where the call used its result (inline.obj).
#include "rewrite_b177.h"

extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

Tuple *SubstituteReturnExpr(Tuple *instr, Tuple *&value)
{
    Tuple *use;
    Tuple *owner = Tuple::FindUseSym(instr, instr->dst->sym, &use);
    Tuple *from = value;
    switch (from->kind) {
    case KIND_REG:
        _ReadWriteBarrier();                        // two cases, not one: the original tests each kind
    case KIND_SYM: {
        Tuple *result;
        if (from->type.bits == use->type.bits) {
            result = Tuple::ReplaceAndUnlinkSrc(owner, use, from);
            Tuple::Free(use);
        } else {
            tagSYM *sym = SymMakeEquiv(from->sym, use->type, use->type.Size(), 0);
            Tuple *current = value;
            TupleType type = use->type;
            Tuple *leaf;
            if (current->kind == KIND_SYM)
                leaf = Tuple::MakeSym(current->opcode, type, sym);
            else
                leaf = Tuple::MakeReg(OP_REG, type, sym, sym->base);
            result = Tuple::ReplaceSrc(owner, use, leaf);
            Tuple::Free(value);
            value = leaf;
        }
        if (IsRegOrSym(result)) {
            Tuple *def = result->sym->def;
            if (def) {
                Tuple::Unlink(def);
                def->rangeNumber += owner->rangeNumber;
                Tuple::InsertBefore(owner, def);
                MoveExpr(def, owner->rangeNumber);
            }
        }
        return owner;
    }
    case KIND_DATA_ADDR:
        if (use->operandFlags & 0x80) {
            Tuple *found;
            use = Tuple::FindMemRef(owner, use, &found);
            unsigned long op = SymOpcode(from->sym);
            Tuple *leaf = Tuple::MakeSym(op, use->type,
                                         SymMakeEquiv(from->sym, use->type, use->type.Size(), 0));
            leaf->isVolatile = Tuple::HasVolatile(use);
            (found == owner->dst ? Tuple::ReplaceDst : Tuple::ReplaceSrc)(owner, use, leaf);
            Tuple::Free(value);
            value = leaf;
            return owner;
        }
        break;
    case KIND_CODE_ADDR:
        break;
    case KIND_INT_CONST: {
        TupleType &type = use->type;
        if (!TupleType::EquivType(from->type, type)) {
            Tuple *leaf = Tuple::MakeIntConst(type, from->value);
            if (value->isGcPtrRef & 0x80)
                leaf->set_isGcPtrRef(1);
            Tuple::ReplaceSrc(owner, use, leaf);
            Tuple::Free(value);
            value = leaf;
            return owner;
        }
        break;
    }
    default:
        assert(g_10028228, 0x1f1b);
    case KIND_FLOAT_CONST: {
        TupleType &type = use->type;
        if (!TupleType::EquivType(from->type, type)) {
            Tuple *leaf = Tuple::MakeFloatConst(type, (s_realt *)&from->real);
            Tuple::ReplaceSrc(owner, use, leaf);
            Tuple::Free(value);
            value = leaf;
            return owner;
        }
        break;
    }
    }
    Tuple::ReplaceSrc(owner, use, from);
    return owner;
}
