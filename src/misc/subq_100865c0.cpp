// MscExpandSaveLoc: takes the common dominators of the save places of a register, marks the first of them in postorder
// that does not have the register live on entry yet, and moves the save there. From misc.obj; the shape is the 2005
// source's.
struct tagBV;
struct tagBLOCK;
struct Edge { char field_0[8]; tagBLOCK *src; };
struct tagBLOCK {
    char field_0[0x10];
    tagBLOCK *post_next;        // 0x10
    char field_14[0x10];
    unsigned long spIn;         // 0x24
    char field_28[0x74];
    tagBV *dominators;          // 0x9c
    char field_a0[0x18];
    unsigned long number;       // 0xb8
};
struct tagFLOWGRAPH { char field_0[8]; tagBLOCK *post_first; };
struct tagFUNC { char field_0[8]; tagFLOWGRAPH *graph; };
struct tagSHRINKLOC { tagSHRINKLOC *next; tagBLOCK *block; int field_8; Edge *edge; };
struct tagSYM { char field_0[0x2c]; int field_2c; char field_30[0x34]; };
extern __declspec(thread) unsigned tls_dc50;        // number of blocks
extern __declspec(thread) tagSYM *tls_113f4;        // the registers
unsigned char FbvTestBit(tagBV *, unsigned long);
void FbvSetAll(tagBV *, unsigned long);
void FbvAnd(tagBV *, tagBV *);

// The register's bit in tagBLOCK::spIn. The __assumes keep the compiler from sharing the two calls' results
// (docs/codegen.md, "Reading fields").
static __forceinline unsigned long BitOf(unsigned long reg)
{
    __assume(reg < 0x1000);
    unsigned long hi = reg > 16 ? 16 : 0;
    int n = tls_113f4[reg].field_2c;
    __assume(n < 32);
    n += hi;
    return 1u << n;
}

// @ 0x100865c0 forced 0,4,1,3,5,6,8,9,10,7,11,12,2
int MscExpandSaveLoc(tagFUNC *func, tagBV *tmp, tagSHRINKLOC **saves, tagSHRINKLOC **restores, unsigned long reg)
{
    FbvSetAll(tmp, tls_dc50);
    tagSHRINKLOC **slot = &saves[reg];
    for (tagSHRINKLOC *p = *slot; p; p = p->next)
        FbvAnd(tmp, (p->block ? p->block : p->edge->src)->dominators);
    for (tagBLOCK *b = func->graph->post_first; b; b = b->post_next) {
        if (FbvTestBit(tmp, b->number) && !(b->spIn & BitOf(reg))) {
            unsigned long bit = BitOf(reg);
            tagSHRINKLOC *loc = *slot;
            __assume(loc != 0);
            b->spIn |= bit;
            loc->block = b;
            break;
        }
    }
    return 1;
}
