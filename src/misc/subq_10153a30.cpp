// MscCheckForLargeTypeCoverage from misc.obj: whether the 8-byte parts of a large symbol cover all of it.
// The 2005 compiler has it as CgiCheckForLargeTypeCoverage.
struct tagSYMBOL {
    char field_0[0x3f];
    unsigned char flags3f;                          // 0x3f, bit 0x40 tested
};
struct tagSYM {
    unsigned type;                                  // 0x00: bits 0..11 the size, 12..16 the base type
    tagSYMBOL *symbol;                              // 0x04
    char field_8[4];
    tagSYM *base;                                   // 0x0c
    tagSYM *equivNext;                              // 0x10
    char field_14[0x10];
    int size;                                       // 0x24
    int offset;                                     // 0x28
    char field_2c[4];
    unsigned char alignCode;                        // 0x30
};
struct tagMOD {
    char field_0[0x363];
    unsigned char field_363;
};
struct ThreadState { char field_0[0x848]; tagMOD *module; };
extern __declspec(thread) ThreadState tls_8;

struct tagBV;
enum tagMEMPOOL {};
tagBV *FbvCreate(tagMEMPOOL pool, unsigned long bits);
void FbvSetBit(tagBV *bv, unsigned long bit);
unsigned char FbvTestBit(tagBV *bv, unsigned long bit);
void BvFreePbv(tagBV *bv);

static __forceinline unsigned BaseType(tagSYM *s) { return (s->type >> 12) & 0x1f; }
static __forceinline unsigned short TypeSize(tagSYM *s) { return (unsigned short)s->type & 0xfff; }

// @ 0x10153a30 open 90% regalloc: with counts, frame align pad, spill of the constants 0xfff and 0x10 and bit in ebx forced, base->size still stays in eax over the loop body, where the original has it in ecx and loads it again
// Returns 8 when the parts cover it, the whole size when one part is a vector of that size, 16 when the module
// says so, else 0. *allFloat: every part is a floating value (base type 5).
int __fastcall MscCheckForLargeTypeCoverage(tagSYM *base, int *allFloat)
{
    tagBV *covered = FbvCreate((tagMEMPOOL)9, base->size);
    int parts = 0;
    int align = 2 << (base->alignCode - 1);
    int isFloat = 1;

    if (base->base != base)
        return 0;
    ThreadState *state = &tls_8;
    __assume(state != 0);
    if (state->module->field_363)
        return 0x10;
    if (base->base->symbol)
        if (base->base->symbol->flags3f & 0x40)
            isFloat = 0;
    tagSYM *s = base;
    do {
        if (s->size == base->size) {
            if ((BaseType(s) == 0xc && TypeSize(s) <= 0x10) ||
                BaseType(s) == 0xf) {
                if (allFloat)
                    *allFloat = 0;
                BvFreePbv(covered);
                return s->size;
            }
        }
        if (base->offset <= s->offset &&
            base->offset + base->size >= s->offset + s->size &&
            s->size == 8) {
            if (BaseType(s) != 6 &&
                BaseType(s) != 7 &&
                ((align + s->offset) & 7) == 0) {
                if (BaseType(s) != 5)
                    isFloat = 0;
                parts++;
                for (int bit = s->offset; bit < s->offset + s->size; bit++)
                    FbvSetBit(covered, bit);
            }
        }
        s = s->equivNext;
    } while (s);
    if (parts > 0) {
        for (int bit = 0; bit < base->size; bit++) {
            if (!FbvTestBit(covered, bit)) {
                parts = 0;
                break;
            }
        }
    }
    if (allFloat)
        *allFloat = isFloat;
    BvFreePbv(covered);
    return parts ? 8 : 0;
}
