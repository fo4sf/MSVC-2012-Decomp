// The PAS index for dereferencing a symbol, keyed by its reaching definitions.
struct tagSYMBOL;
struct tagBLOCK;
struct tagBV {
    tagBV *next;            // 0x00: of a free list
    char pool;              // 0x04
};
struct tagBVNODE {
    tagBVNODE *next;        // 0x00
    unsigned field_4;       // 0x04
    unsigned field_8;       // 0x08
};
struct tagSBVNEXTPOS { int field_0[3]; };
struct tagPASRDLIST {
    tagPASRDLIST *next;     // 0x00
    unsigned pas;           // 0x04
    tagBV *defs;            // 0x08
    tagBLOCK *blk;          // 0x0c
    char pad_10[4];
    unsigned flags;         // 0x14
};
struct tagPASINFO {
    tagBV *defs;            // 0x00
    char pad_4[4];
    tagPASRDLIST *pairs;    // 0x08
};
struct tagSYM {
    unsigned field_0;       // 0x00
    tagSYMBOL *fe;          // 0x04
    unsigned char kind;     // 0x08
    unsigned char flags;    // 0x09
    char pad_a[2];
    tagSYM *base;           // 0x0c
    tagSYM *sibling;        // 0x10
    char pad_14[0x10];
    int size;               // 0x24
    int offset;             // 0x28
    char pad_2c[8];
    tagSYM *next;    // 0x34
    tagPASINFO *info;       // 0x38
};
struct InterfState {
    char pad_0[0xebd8];
    unsigned worstPasIndex;        // 0xebd8
    char pad_ebdc[0xec40 - 0xebdc];
    unsigned nextPasIndex;         // 0xec40
    char pad_ec44[0x10];
    tagSYM *genericTmpSym;         // 0xec54
    char pad_ec58[0x98];
    tagBV *pasNodes;               // 0xecf0
};
extern __declspec(thread) InterfState tls_8;
extern __declspec(thread) tagBV *tls_5c8[16];       // free bit vectors by pool

tagBV *__fastcall BvAllocPbv(int);
void __fastcall SbvCopy(tagBV *, tagBV *);
void __fastcall SbvAnd(tagBV *, tagBV *);
void __fastcall SbvOr(tagBV *, tagBV *);
unsigned long __fastcall SbvNextEx(tagBV *, tagSBVNEXTPOS *);
void __fastcall SbvFreeList(tagBV *);
tagBV *__fastcall SbvCreateFrom(tagBV *);
tagBVNODE *__fastcall SbvGetOrAddNode(tagBV *, unsigned long);
int __fastcall ItfSameValue(tagPASRDLIST *, tagBLOCK *, tagBV *, int);
tagBV *__fastcall GetCopy(tagSYM **, int);
unsigned __fastcall WpaSymIsUserRestrict(tagSYM *);
unsigned __fastcall WpaSymCanBeRestrict(tagSYM *);
unsigned __fastcall SSGetIsWpaNoRestrict(tagSYMBOL *);
char *__fastcall getmem(unsigned pool, unsigned size);
extern unsigned BIT_masks[];
extern unsigned g_100013b4[];

tagPASRDLIST *__fastcall NewIndexDefsPair(unsigned, tagBV *, tagBLOCK *, tagPASRDLIST *, int);

static __forceinline tagBV *SbvCreate(int pool)
{
    tagBV *bv = BvAllocPbv(pool);
    bv->pool = pool;
    return bv;
}

static __forceinline void SbvFree(tagBV *bv)
{
    SbvFreeList(bv);
    int pool = bv->pool;
    bv->next = tls_5c8[pool];
    tls_5c8[pool] = bv;
}

static __forceinline tagBV *SbvClone(tagBV *from)
{
    tagBV *bv = SbvCreate(from->pool);
    SbvCopy(bv, from);
    return bv;
}

static __forceinline int SymOverlaps(tagSYM *a, tagSYM *b)
{
    return a == b || a->offset < b->size + b->offset && b->offset < a->size + a->offset;
}

// The definitions of a symbol, and of those that overlap it, that are in reaching.
static __forceinline tagBV *SymReachingDefs(tagSYM *s, tagBV *reaching)
{
    tagBV *all = SbvCreate(9);
    for (tagSYM *other = s->base; other; other = other->sibling) {
        if (SymOverlaps(s, other)) {
            tagBV *defs = SbvClone(other->info->defs);
            SbvAnd(defs, reaching);
            SbvOr(all, defs);
            SbvFree(defs);
        }
    }
    return all;
}

static __forceinline tagPASRDLIST *FindIndexDefsPair(tagSYM *s, tagBLOCK *blk, tagBV *defs, int multiple)
{
    tagPASRDLIST *p;
    for (p = s->info->pairs; p; p = p->next)
        if (ItfSameValue(p, blk, defs, multiple))
            break;
    return p;
}

static __forceinline tagPASRDLIST *MakeIndexDefsPair(unsigned pas, tagBV *defs, tagBLOCK *blk, tagPASRDLIST *next,
                                                     int flag)
{
    tagPASRDLIST *p = (tagPASRDLIST *)getmem(8, sizeof(tagPASRDLIST));
    p->next = next;
    p->pas = pas;
    p->defs = defs;
    p->blk = blk;
    if (flag)
        p->flags |= 1;
    return p;
}

// A pointer parameter marked restrict by the user or the whole-program pass.
static __forceinline int ItfIsRestrict(tagSYM *s)
{
    if (WpaSymIsUserRestrict(s))
        return 1;
    if (!WpaSymCanBeRestrict(s))
        return 0;
    if (SSGetIsWpaNoRestrict(s->base->fe))
        return 0;
    return 1;
}

// @ 0x100d3340 open 88% frame: from shares the home of bv with many in the original, and the address of the thread state is computed once and kept in [ebp-0x10]; with frame align pad the other slots agree; then block order
unsigned __fastcall GetDerefIndex(tagSYM *s, tagBV *rd, tagBV *bv, tagBLOCK *blk, int flag, int *isNew)
{
    unsigned def = -1;
    int manyCopied = 0;
    tagSBVNEXTPOS it;
    unsigned n;
    if (isNew)
        *isNew = 0;
    if (!rd)
        rd = SymReachingDefs(s, bv);
    int many = 0;
    for (n = SbvNextEx(rd, &it); n != -1; n = SbvNextEx(0, &it)) {
        if (def != -1) {
            many = 1;
            break;
        }
        def = n;
    }
    if (def == -1)
        return 6;
    tagPASRDLIST *p = FindIndexDefsPair(s, blk, rd, many);
    if (p) {
        if (rd)
            SbvFree(rd);
        return p->pas;
    }
    unsigned pas;
    tagSYM *from;
    tagBV *copy;
    if (many || s == tls_8.genericTmpSym || ItfIsRestrict(s) || (copy = GetCopy(&from, def)) == 0) {
        if (tls_8.nextPasIndex < 0x17b8) {
            if (isNew)
                *isNew = 1;
            pas = tls_8.nextPasIndex++;
        } else {
            pas = tls_8.worstPasIndex = 1;
        }
    } else {
        unsigned copied = -1;
        for (n = SbvNextEx(copy, &it); n != -1; n = SbvNextEx(0, &it)) {
            if (copied != -1) {
                manyCopied = 1;
                break;
            }
            copied = n;
        }
        if (copied == -1)
            return 6;
        p = FindIndexDefsPair(from, blk, copy, manyCopied);
        if (p) {
            pas = p->pas;
        } else {
            if (isNew)
                *isNew = 1;
            pas = tls_8.nextPasIndex++;
            from->info->pairs = NewIndexDefsPair(pas, SbvCreateFrom(copy), blk, from->info->pairs, flag);
        }
    }
    s->info->pairs = MakeIndexDefsPair(pas, rd, blk, s->info->pairs, flag);
    tagBVNODE *node = SbvGetOrAddNode(tls_8.pasNodes, pas);
    unsigned bit = pas & 0x3f;
    node->field_4 |= BIT_masks[bit * 2];
    node->field_8 |= g_100013b4[bit * 2];
    return pas;
}
