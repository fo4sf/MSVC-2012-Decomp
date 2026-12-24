// GoptUpdateAvail (globopt.obj). The structures below are the offsets c2.dll 17.00.61030 reads.

// build: ltcg /O2

#include "tuple.h"

// ---------------------------------------------------------------------------
// bit vectors (sparse)
// ---------------------------------------------------------------------------
struct tagBV;
struct tagSBV {
    unsigned firstBit;      // +0
    unsigned lo;            // +4
    unsigned hi;            // +8
    tagSBV *next;           // +0xc
};
struct tagBV {
    tagSBV *head;           // +0
    signed char pool;       // +4
    unsigned char pad[3];
};

extern const unsigned __int64 BIT_masks[];
extern __declspec(thread) unsigned char tls_0[0x13000];
#define TLS_450_FIRST (*(tagSBV ***)(tls_0 + 0x450))
#define TLS_50C_LAST (*(tagSBV ***)(tls_0 + 0x50c))

void __fastcall SbvAnd(tagBV *, tagBV *);
void __fastcall SbvOr(tagBV *, tagBV *);
void __fastcall SbvFreeNode(tagBV *, tagSBV *);
char *__fastcall getmem(unsigned pool, unsigned size);

// ---------------------------------------------------------------------------
// the block, the function
// ---------------------------------------------------------------------------
struct tagFUNC {
    char field_0[0x48];
    int field_48;
};

struct AvailInfo {
    char field_0[0x54];
    tagBV *field_54;        // 0x54
    char field_58[0x10];
    tagBV *field_68;        // 0x68
};

// One predecessor in the block's availability list.
struct AvailNode {
    int field_0;
    AvailNode *next;        // +4
    AvailInfo *info;        // +8
};

struct tagBLOCK {
    tagBLOCK *next;         // 0x00
    void *field_4;          // 0x04
    AvailNode *availNodes;  // 0x08
    void *field_c;          // 0x0c
    void *field_10;         // 0x10
    void *field_14;         // 0x14
    unsigned flags;         // 0x18
    Tuple *first;           // 0x1c
    Tuple *last;            // 0x20
    char field_24[0x28];    // 0x24..0x4b
    tagBV *field_4c;        // 0x4c
    tagBV *field_50;        // 0x50
    tagBV *field_54;        // 0x54
    tagBV *field_58;        // 0x58
    tagBV *field_5c;        // 0x5c
    tagBV *field_60;        // 0x60
    tagBV *field_64;        // 0x64
    tagBV *field_68;        // 0x68
};

extern __declspec(thread) tagBV *tls_de08;
extern __declspec(thread) tagBV *tls_de0c;
extern __declspec(thread) tagBV *tls_de10;
extern __declspec(thread) Tuple *tls_de40;
extern __declspec(thread) unsigned char tls_de50;
extern __declspec(thread) unsigned char tls_de5d;
extern __declspec(thread) unsigned char tls_de5e;
extern __declspec(thread) int tls_dcb0;
extern __declspec(thread) int tls_dcbc;

void __fastcall GoptOptimizeInstr(Tuple *t, tagBLOCK *blk, tagFUNC *func);
void __fastcall GoptConstantFoldCompareBlk(tagBLOCK *blk, tagFUNC *func, int a);
void __fastcall GoptConstantReturnBlk(tagBLOCK *blk, tagFUNC *func);

// ---------------------------------------------------------------------------
// the inlined bit-vector helpers
// ---------------------------------------------------------------------------

// Inlined SbvAlloc: a refill reserves ten nodes and returns the first.
static __forceinline tagSBV *allocateNode(tagBV *bv)
{
    int pool = bv->pool;
    tagSBV *node = TLS_450_FIRST[pool];
    if (node) {
        TLS_450_FIRST[pool] = node->next;
    } else {
        node = (tagSBV *)getmem(pool, 10 * sizeof(tagSBV));
        tagSBV *item = node + 1;
        tagSBV *end = node + 9;
        TLS_450_FIRST[pool] = item;
        while (item < end) {
            item->next = item + 1;
            ++item;
        }
        TLS_50C_LAST[pool] = end;
        end->next = 0;
    }
    node->firstBit = 0;
    node->next = 0;
    node->lo = 0;
    node->hi = 0;
    return node;
}

static __forceinline tagSBV *insertAfter(tagBV *bv, tagSBV *prev, tagSBV *node)
{
    if (prev) {
        node->next = prev->next;
        prev->next = node;
    } else {
        node->next = bv->head;
        bv->head = node;
    }
    return node;
}

// Reuse the old nodes before growing the result.
static __forceinline void SbvCopy(tagBV *dst, tagBV *src)
{
    tagSBV *s = src->head;
    tagSBV *p = dst->head;
    tagSBV *prev = p;
    while (s) {
        if (p) {
            prev = p;
            p = p->next;
        } else {
            prev = insertAfter(dst, prev, allocateNode(dst));
        }
        prev->firstBit = s->firstBit;
        prev->lo = s->lo;
        prev->hi = s->hi;
        s = s->next;
    }
    while (p) {
        tagSBV *next = p->next;
        SbvFreeNode(dst, p);
        p = next;
    }
}

// The next instruction that is a real one, before the end of the block.
static __forceinline Tuple *FindNextOp(Tuple *t)
{
    for (t = t->next; t; t = t->next) {
        if (t->kind == 0xc)
            return t;
        if (t->kind == KIND_BLOCK)
            break;
    }
    return 0;
}

// GoptUpdateAvail: what one instruction makes available, and what it kills, in
// the global optimiser's value-numbering sets (globopt.obj).
// The layouts and the helper bodies are read off c2.dll 17.00.61030.

struct tagSYM;
struct tagBV;
struct tagSBV;
struct tagHSHENTRY;

// ---------------------------------------------------------------------------
// layouts
// ---------------------------------------------------------------------------



#include "tuple.h"

struct tagHSHENTRY {
    void *field_0;                      // +0
    unsigned opcode;                    // +4
    void *field_8;                      // +8
    Tuple *target;                      // +0xc
};

struct tagSYM {
    unsigned type;                      // 0x00
    char field_4[4];
    unsigned char storage;              // 0x08
    char field_9[3];
    tagSYM *base;                       // 0x0c: first of the symbols sharing this storage
    tagSYM *next;                       // 0x10: next of them
    char field_14[4];
    Tuple *definition;                  // 0x18
    tagHSHENTRY *value;                 // 0x1c: the expression this symbol stands for
    unsigned number;                    // 0x20: its bit in the symbol vectors
    int size;                           // 0x24
    int offset;                         // 0x28
    char field_2c[0xe];
    unsigned short field_3a;            // 0x3a
    char field_3c[8];
    void *field_44;                     // 0x44: list of symbols that share this one's bit
    tagBV *expressions;                 // 0x48
    tagBV *field_4c;                    // 0x4c
    unsigned generation;                // 0x50
};

struct KillEntry {
    KillEntry *next;                    // +0
    tagSYM *sym;                        // +4
};



struct tagDCCC {
    char pad_0[0xe8];
    unsigned char flags;                // 0xe8
};

struct tagDD24 {
    char pad_0[0x5c];
    unsigned flags;                     // 0x5c
};

// ---------------------------------------------------------------------------
// data and callees
// ---------------------------------------------------------------------------

extern const unsigned __int64 BIT_masks[];
extern const unsigned __int64 BIT_clear_masks[];
extern const unsigned g_100013b4[];                  // high halves of BIT_masks
extern const unsigned g_100011b4[];                  // high halves of BIT_clear_masks
extern const unsigned short g_10027cc0[];
extern int tls_index;
extern "C" unsigned long __readfsdword(unsigned long);
extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

tagSBV *__fastcall SbvAlloc(tagBV *bv);
tagSBV *__fastcall SbvGetOrAddNode(tagBV *bv, unsigned long bit);
unsigned char __fastcall SbvTestBit(tagBV *bv, unsigned long bit);
void __fastcall SbvClrBit(tagBV *bv, unsigned long bit);
void __fastcall SbvFreeNode(tagBV *bv, tagSBV *node);
void __fastcall SbvFreeList(tagBV *bv);
void __fastcall SbvMinus(tagBV *dst, tagBV *src);
void __fastcall SbvOr(tagBV *dst, tagBV *src);
void __fastcall SbvCopy(tagBV *dst, tagBV *src);

void __fastcall GoptKillExpr(tagSYM *sym, tagSYM *parent);
void __fastcall GoptKillExprSym(tagSYM *sym);
void __fastcall GoptGenSym(tagSYM *sym);
unsigned char __fastcall GoptIsSymAvail(tagSYM *sym);
void __fastcall GoptKillAliasesSym(tagSYM *sym);
void __fastcall GoptKillAssigns(tagSYM *sym, tagSYM *parent);
bool __fastcall GoptIsCompromisedExpression(Tuple *t);
unsigned __fastcall LoSpecialDivRem(Tuple *t);
__declspec(noreturn) void __fastcall assert(const unsigned short *file, int line);

void __fastcall GoptUpdateAvail(Tuple *t, int kind);


// The byte at +0x25 and the symbol at +0x2c, which tuple.h does not name.
static __forceinline unsigned char UseKind(Tuple *t) { return *(unsigned char *)((char *)t + 0x25); }
static __forceinline tagSYM *ConditionSym(Tuple *t) { return (tagSYM *)t->field_2c; }

// ---------------------------------------------------------------------------
// the inlined bit-vector operations
// ---------------------------------------------------------------------------

// SbvSetBit's body with the node grown by hand.
static __forceinline void SetBitInline(tagBV *bv, unsigned long bit)
{
    unsigned long base = bit & ~63UL;
    tagSBV **link = &bv->head;
    tagSBV *node = bv->head;
    while (node && node->firstBit < base) {
        link = &node->next;
        node = node->next;
    }
    if (!node || node->firstBit != base) {
        node = SbvAlloc(bv);
        node->firstBit = base;
        node->next = *link;
        *link = node;
    }
    unsigned long i = bit & 0x3f;
    node->lo |= (unsigned)BIT_masks[i];
    node->hi |= g_100013b4[i];
}

// SbvClrBit's body; an emptied node goes back to the pool.
static __forceinline void ClrBitInline(tagBV *bv, unsigned long bit)
{
    unsigned long base = bit & ~63UL;
    for (tagSBV *node = bv->head; node; node = node->next) {
        if (node->firstBit >= base) {
            if (node->firstBit == base) {
                unsigned long i = bit & 0x3f;
                node->lo &= (unsigned)BIT_clear_masks[i];
                node->hi &= g_100011b4[i];
                if (!(node->lo | node->hi))
                    SbvFreeNode(bv, node);
            }
            break;
        }
    }
}

// SbvMinus's body.
static __forceinline void MinusInline(tagBV *dst, tagBV *src)
{
    tagSBV *s = src->head;
    tagSBV *p = dst->head;
    while (p) {
        if (!s)
            break;
        if (p->firstBit < s->firstBit) {
            p = p->next;
            continue;
        }
        if (p->firstBit > s->firstBit) {
            s = s->next;
            continue;
        }
        p->lo &= ~s->lo;
        p->hi &= ~s->hi;
        tagSBV *next = p->next;
        if (!(p->lo | p->hi))
            SbvFreeNode(dst, p);
        p = next;
        s = s->next;
    }
}

// SbvOr's body.
static __forceinline void OrInline(tagBV *dst, tagBV *src)
{
    tagSBV *s = src->head;
    tagSBV *p = dst->head;
    if (!p) {
        SbvCopy(dst, src);
        return;
    }
    tagSBV **link = &dst->head;
    while (s) {
        if (!p) {
            for (; s; s = s->next) {
                tagSBV *n = SbvAlloc(dst);
                n->firstBit = s->firstBit;
                n->lo = s->lo;
                n->hi = s->hi;
                *link = n;
                link = &n->next;
            }
            return;
        }
        if (p->firstBit < s->firstBit) {
            link = &p->next;
            p = p->next;
            continue;
        }
        if (p->firstBit > s->firstBit) {
            tagSBV *n = SbvAlloc(dst);
            n->firstBit = s->firstBit;
            n->next = p;
            *link = n;
            link = &n->next;
            p = n;
        }
        p->lo |= s->lo;
        p->hi |= s->hi;
        s = s->next;
        link = &p->next;
        p = p->next;
    }
}

// GoptKillExpr's body, which the original has in line here (the recursive call
// stays a call).
static __forceinline void KillExpr(char *tls, tagSYM *sym, tagSYM *parent)
{
    if (sym->generation == *(unsigned *)(tls + 0xde4c))
        return;
    if (sym->expressions) {
        MinusInline(*(tagBV **)(tls + 0xde08), sym->expressions);
        tagBV *killed = *(tagBV **)(tls + 0xde0c);
        if (killed)
            OrInline(killed, sym->expressions);
        sym->generation = *(unsigned *)(tls + 0xde4c);
        _ReadWriteBarrier();    // finish the generation update before the alias chain is loaded
    }
    tagSYM *base = sym->base;
    if (base == parent)
        return;
    for (tagSYM *s = base; s; s = s->next) {
        if (s == sym)
            continue;
        if (s->offset >= sym->size + sym->offset)
            continue;
        if (sym->offset >= s->size + s->offset)
            continue;
        GoptKillExpr(s, base);
    }
}

// ---------------------------------------------------------------------------
// GoptUpdateAvail
// ---------------------------------------------------------------------------

// @ 0x10059380 open 88% frame: the original has the double-aligned frame (and esp,-8) and more spills; the body follows its bit-vector walk. Not in this source: the profile makes the original test kind 2 (cmp eax, 2 / jne) before the switch's jump table
void __fastcall GoptUpdateAvail(Tuple *t, int kind)
{
    char *tls = (char *)((unsigned *)__readfsdword(0x2c))[tls_index];
    unsigned char f11 = 1, f12 = 1, f13 = 1;
    tagSYM *savedDst = 0;
    tagSYM *savedSrc = 0;

    (*(unsigned *)(tls + 0xde4c))++;
    if (UseKind(t) == 0x12)
        return;

    int f12done = 0;
    if (t->opcode == 0x510) {
        if (UseKind(t) == 1) {
            f11 = f13;
        } else {
            Tuple *d = t->dst;
            if (d->kind == 6) {
                Tuple *u = d->src;
                if (!(((1 << u->kind) & 6) && u->sym->value)) {
                    tagSYM *sym = u->sym;
                    savedDst = sym;
                    f11 = (!sym->value && SbvTestBit(*(tagBV **)(tls + 0xde08), sym->number)) ? 1 : 0;
                    if (!kind && !*(unsigned char *)(tls + 0xde5a)) {
                        tagSBV *node = SbvGetOrAddNode(*(tagBV **)(tls + 0xde08), sym->number);
                        node->lo |= (unsigned)BIT_masks[sym->number & 0x3f];
                        node->hi |= g_100013b4[sym->number & 0x3f];
                    }
                } else {
                    f11 = f13;
                }
            } else {
                f11 = f13;
            }
            Tuple *s = t->src;
            if (s->kind == 6) {
                Tuple *u = s->src;
                if (!(((1 << u->kind) & 6) && u->sym->value)) {
                    tagSYM *sym = u->sym;
                    savedSrc = sym;
                    f12 = GoptIsSymAvail(sym);
                    if (!kind)
                        GoptGenSym(sym);
                    f12done = 1;
                }
            }
        }
    } else {
        f11 = f13;
    }
    if (!f12done)
        f12 = f13;

    // The operands of the instruction: destinations first, then the sources.
    for (Tuple *s = t->dst; s; s = s->next) {
        switch (s->kind) {
        case 2: {
            if (UseKind(t) == 1)
                break;
            tagSYM *sym = s->sym;
            if (!sym->value || (sym->field_3a & 1) || UseKind(t) == 0xe
                || GoptIsCompromisedExpression(t)) {
                KillExpr(tls, sym, 0);
            } else {
                tagBV *bv = sym->field_4c;
                if (bv) {
                    MinusInline(*(tagBV **)(tls + 0xde08), bv);
                    if (*(tagBV **)(tls + 0xde0c))
                        OrInline(*(tagBV **)(tls + 0xde0c), bv);
                }
                tagSYM *base = sym->base;
                for (tagSYM *p = base; p; p = p->next) {
                    if (p == sym)
                        continue;
                    if (p->offset >= sym->size + sym->offset)
                        continue;
                    if (sym->offset >= p->size + p->offset)
                        continue;
                    GoptKillAssigns(p, base);
                }
            }
            if (sym->value && (sym->value->opcode == 7 || sym->value->opcode == 8
                               || (sym->field_9[1] & 2)))
                GoptKillAliasesSym(sym);
            if (*(unsigned char *)(tls + 0xde58)) {
                if (sym->value) {
                    tagSYM *dstSym = t->dst->sym;
                    for (KillEntry *n = (KillEntry *)dstSym->field_44; n; n = n->next)
                        SbvClrBit(*(tagBV **)(tls + 0xde10), n->sym->number);
                    ClrBitInline(*(tagBV **)(tls + 0xde10), dstSym->number);
                    tagSYM *mark = ConditionSym(t);
                    if (!mark)
                        mark = dstSym;
                    SetBitInline(*(tagBV **)(tls + 0xde10), mark->number);
                }
            }
            break;
        }
        case 6: {
            if (UseKind(t) != 1) {
                tagBV *bv = (*(tagBV ***)(tls + 0xe298))[s->field_28];
                SbvMinus(*(tagBV **)(tls + 0xde08), bv);
                if (*(tagBV **)(tls + 0xde0c))
                    SbvOr(*(tagBV **)(tls + 0xde0c), bv);
                GoptKillExpr(s->sym, 0);
            }
            if (!kind && !*(unsigned char *)(tls + 0xde5a)) {
                tagSBV *node = SbvGetOrAddNode(*(tagBV **)(tls + 0xde08), s->sym->number);
                node->lo |= (unsigned)BIT_masks[s->sym->number & 0x3f];
                node->hi |= g_100013b4[s->sym->number & 0x3f];
            }
            break;
        }
        case 0xb: {                     // a PAS: the live set of its alias
            tagBV *bv = (*(tagBV ***)(tls + 0xe298))[s->field_24];
            SbvMinus(*(tagBV **)(tls + 0xde08), bv);
            if (*(tagBV **)(tls + 0xde0c))
                SbvOr(*(tagBV **)(tls + 0xde0c), bv);
            break;
        }
        default:
            assert(g_10027cc0, 0x333a);
        }
    }

    if (!kind && t->src) {
        for (Tuple *s = t->src; s; s = s->next) {
            if (s->kind == 6 && s->sym && !*(unsigned char *)(tls + 0xde5a))
                SetBitInline(*(tagBV **)(tls + 0xde08), s->sym->number);
        }
    }

    f13 = 1;
    Tuple *d = t->dst;
    if (d) {
        if (((1 << d->kind) & 6) && d->sym->value) {
            if (UseKind(t) == 1) {
                Tuple *s = t->src;
                if (!(d->sym->field_3a & 1) && ((1 << s->kind) & 6) && s->sym->value
                    && GoptIsSymAvail(s->sym) && !kind && !*(unsigned char *)(tls + 0xde5a)) {
                    tagSBV *node = SbvGetOrAddNode(*(tagBV **)(tls + 0xde08), d->sym->number);
                    node->lo |= (unsigned)BIT_masks[d->sym->number & 0x3f];
                    node->hi |= g_100013b4[d->sym->number & 0x3f];
                }
            } else if (!(d->sym->field_3a & 1) && !kind && !*(unsigned char *)(tls + 0xde5a)) {
                SetBitInline(*(tagBV **)(tls + 0xde08), d->sym->number);
            }
        } else if (savedDst) {
            int avail = 0;
            if (!savedDst->definition
                && SbvTestBit(*(tagBV **)(tls + 0xde08), savedDst->number))
                avail = 1;
            if (!avail)
                f13 = 0;
            if (avail && !f11)
                GoptKillExprSym(savedDst);
        }
    }

    if (t->src && savedSrc) {
        unsigned char avail = GoptIsSymAvail(savedSrc);
        if (!avail)
            f13 = 0;
        if (!f12 && avail)
            GoptKillExprSym(savedSrc);
    }

    if (t->opcode == 0x510) {
        if (f13 && ConditionSym(t) && !kind && !*(unsigned char *)(tls + 0xde5a))
            SetBitInline(*(tagBV **)(tls + 0xde08), ConditionSym(t)->number);
    }

    if (t->kind == 0x14 || t->opcode == 0x548) {
        switch (t->opcode) {
        case 0x548: case 0x587: case 0x589:
            if ((*(tagDCCC **)(tls + 0xdccc))->flags & 2)
                SbvFreeList(*(tagBV **)(tls + 0xde08));
            if (*(unsigned char *)(tls + 0xde58))
                SbvFreeList(*(tagBV **)(tls + 0xde08));
            else
                SbvMinus(*(tagBV **)(tls + 0xde08), *(tagBV **)(tls + 0xe2ac));
            break;
        case 0x56f: case 0x570: case 0x571: case 0x573: case 0x575: case 0x576:
        case 0x57e: case 0x586:
            if (*(unsigned char *)(tls + 0xde58))
                SbvFreeList(*(tagBV **)(tls + 0xde08));
            else
                SbvMinus(*(tagBV **)(tls + 0xde08), *(tagBV **)(tls + 0xe2ac));
            break;
        }
    }

    if (*(unsigned *)(tls + 0x123f4))
        return;
    tagDD24 *dd24 = *(tagDD24 **)(tls + 0xdd24);
    if (dd24 && (dd24->flags & 0x8000000))
        return;

    if (!*(unsigned char *)(tls + 0xde58))
        return;

    unsigned op = t->opcode;
    if (op != 0x534 && op != 0x535)
        return;
    Tuple *dst = t->dst;
    if (!((1 << dst->kind) & 6) || !dst->sym->value)
        return;
    unsigned tt = t->type.bits;
    unsigned isType = (1 << ((tt >> 12) & 0x1f)) & 0x1e;
    if (!isType)
        return;
    unsigned char u = UseKind(t);
    if (u == 3 || u == 0x12)
        return;
    if (LoSpecialDivRem(t))
        return;
    Tuple *a = t->src;
    for (Tuple *p = a; p; p = p->next) {
        if (!((1 << p->kind) & 6))
            continue;
        if (p->sym->definition)
            return;
    }
    TupleType type = t->type;
    unsigned isDiv = (op == 0x534);
    unsigned newOp = isDiv + 0x534;
    Tuple *r = Tuple::MakeHshBinary(newOp, type, a, a->next, Tuple::InsertAfter, t);
    if (kind)
        return;
    GoptGenSym(r->dst->sym);
}
