// build: /O2
// The end of a block: its definitions get their places in the dominance frontier.
#include "decls.h"

// Whether the leaf is the flags register, which is not renamed over the end of a block.
static __forceinline bool IsFlagsReg(Tuple *t)
{
    if (Read_kind(t) != 1)
        return false;
    tagSYM *reg = t->reg;
    return reg && Read_kind(reg) == 1 && reg->base == (tagSYM *)(tls_113f4 + 0x89e4);
}

// @ 0x10169a70 open 91% regalloc: node in ebx and the low half in edi, the high half, block and the thread block spilled; a register search with and without a guessed profile did not settle it
void SsaOptEnd(tagBLOCK *block, int arg, int, SSACLASS cls)
{
    if (!arg)
        return;
    tagSBVNEXTPOS pos;
    if (cls == SSACLASS_ONE) {
        for (unsigned long i = SbvNextEx(tls_11478, &pos); i != ~0UL; i = SbvNextEx(0, &pos)) {
            tagOPTRENAME *ren = tls_11460[i];
            if (ren) {
                if (ren->block == block) {
                    Tuple *def = ren->def;
                    if (!IsFlagsReg(def)) {
                        if (!((1 << def->kind) & 6) || !def->sym->def || (def->kind == 1 && def->reg->kind == 1)) {
                            if (def->kind == 6)
                                SsaInsertVirtualDominanceFrontier(ren, block, 1);
                            else
                                SsaInsertVirtualDominanceFrontier(ren, block, 2);
                        }
                    }
                }
                ren->state = 3;
            }
        }
    } else if (cls == SSACLASS_THREE) {
        tagSBV *node = pos.node;                        // only set here when there is no vector
        BitWord bits = pos.bits;
        for (unsigned long i = NextBit(tls_11474, node, bits); i != ~0UL; i = NextBit(0, node, bits)) {
            tagOPTRENAME *ren = tls_11464[i];
            Tuple *def = ren->def;
            if (def && def->ssaKind != 1 && ren->block == block) {
                if (!IsFlagsReg(def)) {
                    if (!IsKind(def, 6) || !def->sym->def || (Read_kind(def) == 1 && Read_kind(def->reg) == 1))
                        SsaInsertVirtualDominanceFrontier(ren, block, 4);
                }
            }
            ren->state = 3;
        }
    } else {
        for (unsigned long i = SbvNextEx(tls_1147c, &pos); i != ~0UL; i = SbvNextEx(0, &pos)) {
            tagOPTRENAME *ren = tls_11468[i];
            if (ren) {
                if (ren->block == block) {
                    Tuple *def = ren->def;
                    if (!IsFlagsReg(def)) {
                        if (!((1 << def->kind) & 6) || !def->sym->def || (def->kind == 1 && def->reg->kind == 1))
                            SsaInsertVirtualDominanceFrontier(ren, block, 3);
                    }
                }
                ren->state = 3;
            }
        }
    }
}
