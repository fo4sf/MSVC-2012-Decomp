// Whether two expressions compute the same value.
#include "decls.h"

CHECKED_READ(opcode)
CHECKED_READ(def)

// @ 0x1017be00 open 94% regalloc: the shifted kind mask is shared where the original shifts twice, and b->type stays in edx over IsOpcodeSignSensitive; a register search and a guessed profile did not settle it
int SsaCmpTupleTrees(Tuple *a, Tuple *b)
{
    if (a == b)
        return 1;
    if (!a || !b)
        return 0;
    if (a->opcode != b->opcode)
        return 0;
    if (IsKind(a, 0xffe)) {
        if (!IsKind(b, 0xffe))
            return 0;
        if (a->kind != b->kind)
            return 0;
        if (IsKind(a, 6) && Read_def(a->sym) && IsKind(b, 6) && Read_def(b->sym))
            return SsaCmpTupleTrees(Read_def(a->sym), Read_def(b->sym));
        if (!IsKind(a, 0x60))
            return SsaCmpOpLeafs(a, b);
        if (!a->type.IsCompatibleWith(b->type))
            return 0;
        if (Tuple::CmpMemRefFields(a, b))
            return 0;
        Tuple *baseA = a->src, *baseB = b->src;
        Tuple *indexA = a->dst, *indexB = b->dst;
        if ((baseA != 0) ^ (baseB != 0))
            return 0;
        if ((indexA != 0) ^ (indexB != 0))
            return 0;
        if (baseA && !SsaCmpTupleTrees(baseA, baseB))
            return 0;
        if (indexA && !SsaCmpTupleTrees(indexA, indexB))
            return 0;
        return 1;
    }
    if (IsKind(b, 0xffe))
        return 0;
    if (a->opcode != 0x514 && a->opcode != 0x510 && (a->opcode <= 0x52b || a->opcode > 0x52e))
        return 0;
    TupleType type = b->type;
    if (a->type.bits != type.bits) {
        if (Tuple::IsOpcodeSignSensitive(a->opcode))
            return 0;
        if (!a->type.IsCompatibleWith(type))
            return 0;
    }
    if (Read_opcode(a) == 0x514) {
        if (((unsigned short)a->type.bits & 0xfff) > ((unsigned short)a->src->type.bits & 0xfff) &&
            a->src->type.bits != b->src->type.bits)
            return 0;
    }
    Tuple *dstA = a->dst, *dstB = b->dst;
    while (dstA && dstB) {
        if (((1 << dstA->kind) & 6) && dstA->sym->def && ((1 << dstB->kind) & 6) && dstB->sym->def) {
            if (dstA->kind != dstB->kind)
                return 0;
            if (!dstA->type.IsCompatibleWith(dstB->type))
                return 0;
        } else if (!SsaCmpOpLeafs(dstA, dstB)) {
            return 0;
        }
        dstA = dstA->next;
        dstB = dstB->next;
    }
    if (dstA || dstB)
        return 0;
    Tuple *srcA = a->src, *srcB = b->src;
    while (srcA && srcB) {
        if (!SsaCmpTupleTrees(srcA, srcB))
            return 0;
        srcA = srcA->next;
        srcB = srcB->next;
    }
    if (srcA || srcB)
        return 0;
    return 1;
}
