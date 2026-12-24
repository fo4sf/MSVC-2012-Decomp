// build: /O2
// Whether a definition covers an operand, or a rho is needed.
#include "decls.h"

// Where the symbol ends in its base.
static __forceinline int EndOf(tagSYM *sym)
{
    int end = sym->offset + sym->size;
    int baseEnd = sym->base->size;
    return end < baseEnd ? end : baseEnd;
}

static __forceinline bool Covers(tagSYM *whole, tagSYM *part)
{
    if (whole->offset <= part->offset && EndOf(whole) >= EndOf(part))
        return true;
    return whole->number <= 0x20 && whole->number >= 0x11 && whole->base == part;
}

static __forceinline bool Overlaps(tagSYM *a, tagSYM *b)
{
    return a == b || (a->offset < b->offset + b->size && b->offset < a->offset + a->size);
}

// @ 0x1005e290 open 85% regalloc: same blocks; 0xfff is spilled, the offsets and ends of the two symbols sit in other registers and are added in the other order; register search with and without a guessed profile
tagOPTRENAME *SsaOptCheckAssociateDef(tagOPTRENAME *ren, Tuple *leaf, Tuple *t, tagBLOCK *block, int hash)
{
    tagSYM *sym = UnaliasedScalarSym(leaf);
    tagOPTRENAME *top = ren;
    if (top) {
        do {
            tagSYM *defSym = UnaliasedScalarSym(top->def);
            if (Covers(defSym, sym))
                break;
            if (IsWholeReg(defSym))
                break;
            if (Overlaps(defSym, sym)) {
                if (t->opcode != 0x52a) {
                    SsaOptInsertRho(leaf, t, ren, block);
                    top = SsaOptTos(hash, leaf);
                    break;
                }
                tagOPTRENAME *part = top->parts;
                if (part) {
                    Tuple *def = part->def;
                    do {
                        if (Covers(SsaOptUnaliasedScalarSym(def), sym))
                            return top->parts;
                        part = part->parts;
                    } while (part);
                }
            }
            top = top->covering;
        } while (top);
        _ReadWriteBarrier();                            // keeps the breaks from skipping the next test
        if (!top && t->opcode != 0x52a) {
            SsaOptInsertRho(leaf, t, ren, ren->block);
            top = SsaOptTos(hash, leaf);
        }
    }
    return top;
}
