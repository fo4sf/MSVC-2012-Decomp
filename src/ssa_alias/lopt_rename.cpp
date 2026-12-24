// build: /O2
// The renaming walk over a function.
#include "decls.h"

static __forceinline void ReturnList(tagBV *bv)
{
    if (bv->head) {
        int pool = bv->pool;
        if (tls_450.first[pool])
            tls_450.last[pool]->next = bv->head;
        else
            tls_450.first[pool] = bv->head;
        for (tagSBV *node = bv->head; node; node = node->next) {
            if (!node->next) {
                tls_450.last[pool] = node;
                break;
            }
        }
        bv->head = 0;
    }
}

// Whether the instruction is one whose operands are renamed.
static __forceinline int IsRenamedInstr(Tuple *t)
{
    if (!(t->flags & 1))
        return 0;
    if (t->kind == 0x15 && t->opcode == 0x555)
        return 0;
    if (t->opcode != 0x577) {
        if (t->opcode == 0x547 || t->opcode == 0x54e || t->opcode == 0x54d || t->opcode == 0x54c)
            return 0;
        if (t->kind == 0x14 && t->opcode != 0x574 && t->opcode != 0x58f && t->opcode != 0x583 &&
            t->opcode != 0x571 && t->opcode != 0x56f && t->opcode != 0x573)
            return 0;
    }
    if (tls_114c8 && t->state == 0x12)
        return 0;
    return 1;
}

// The same with the tests in the order the second call has them.
static __forceinline int IsRenamedInstr2(Tuple *t)
{
    if (!(t->flags & 1))
        return 0;
    if (t->kind == 0x15 && t->opcode == 0x555)
        return 0;
    if (t->opcode != 0x577) {
        if (t->opcode == 0x54e || t->opcode == 0x54c || t->opcode == 0x547 || t->opcode == 0x54d)
            return 0;
        if (t->kind == 0x14 && t->opcode != 0x574 && t->opcode != 0x58f && t->opcode != 0x583 &&
            t->opcode != 0x571 && t->opcode != 0x56f && t->opcode != 0x573)
            return 0;
    }
    if (tls_114c8 && t->state == 0x12)
        return 0;
    return 1;
}

// Renames the operands of one instruction that other names can touch.
static __forceinline void RenameInstrAliased(Tuple *t, tagBLOCK *block, int isInstr)
{
    if (isInstr && t->opcode != 0x529) {
        for (Tuple *leaf = t->src; leaf; leaf = leaf->next) {
            if (SsaOptIsAliasedRenameCandidate(leaf))
                SsaLoptRenameRval(leaf, t, block, SSACLASS_ONE);
        }
        if (t->kind == 0xc || t->kind == 0xe)
            SsaOptKillReaching(t, block, SSACLASS_ONE);
    }
    for (Tuple *leaf = t->dst; leaf; leaf = leaf->next) {
        if (SsaOptIsAliasedRenameCandidate(leaf) || (t->opcode == 0x529 && leaf->kind == 7))
            SsaLoptRenameLval(leaf, t, block, isInstr);
    }
}

// @ 0x1005bb60 open 86% regalloc: with a guessed profile, the dead arguments of three callees, the padding and ten registers forced, one instruction is left: tls_114c8's base is reloaded before the 0x15/0x555 test, the original does it after
void SsaLoptRename(tagFUNC *func, int arg, SSACLASS cls)
{
    for (tagBLOCK *block = func->blocks->first; block; block = block->next) {
        for (Tuple *t = block->first->next; t != block->last; t = t->next) {
            if (t->kind == 0x17)
                SsaLoptPushEntryTup(t, block, cls);
            if (IsRenamedInstr(t) || (t->kind == 0x15 && t->opcode == 0x555)) {
                int isInstr = IsRenamedInstr2(t);
                if (cls == SSACLASS_ONE)
                    RenameInstrAliased(t, block, isInstr);
                else if (cls == SSACLASS_THREE)
                    SsaLoptRenameInstrUnaliased(t, block, isInstr);
                else
                    SsaLoptRenameInstrOperation(t, block, isInstr);
            }
        }
        if (tls_114b8 && cls == SSACLASS_THREE)
            SsaLoptTerminatePartials(block);
        SsaOptEnd(block, arg, 0, cls);
        if (cls == SSACLASS_THREE) {
            ReturnList(tls_11474);
        } else if (cls == SSACLASS_ONE) {
            ReturnList(tls_11478);
        } else {
            SbvFreeList(tls_11474);
            SbvFreeList(tls_11478);
            SbvFreeList(tls_1147c);
        }
    }
    if (cls == SSACLASS_THREE && tls_1146c) {
        tagSBVNEXTPOS pos;
        for (unsigned long i = SbvNextEx(tls_1146c, &pos); i != ~0UL; i = SbvNextEx(0, &pos)) {
            tagSYM *sym = SymKeyToSym(i);
            sym->field_9 |= 2;
            sym->field_a |= 0x80;
        }
    }
    freemem(MEMPOOL_19);
}
