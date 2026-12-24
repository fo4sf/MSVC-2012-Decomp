// build: /O2 /Oy-
// Test whether two points-at sets might alias, including stack overlays.
#include "accessors.h"

extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

CHECKED_READ(sym)

struct tagSYM;
struct tagPAS {
    tagPAS *next;
    tagSYM *sym;
};
struct tagSYMLIST {
    tagSYMLIST *next;
    tagSYM *sym;
};
struct tagSYM {
    char pad_0[8];
    unsigned char kind, flags;
    char pad_a[0x2e];
    tagPAS *members;
};
struct tagBV {
    unsigned __int64 *bits;
    unsigned pool : 8;
    unsigned bitCount : 24;
};
struct Field {
    unsigned base, object;
    int size, offset;
};
struct ThreadState {
    char pad_0[0xebdc];
    int stacked;
    char pad_ebe0[0x10];
    tagPAS **lists;
    tagBV **sets;
    char pad_ebf8[0x14];
    unsigned char *types;
    char pad_ec10[0xc];
    Field *fields;
    char pad_ec20[0x10];
    tagSYM *globals, *safeGlobals;
    char pad_ec38[0x10];
    unsigned count;
    char pad_ec4c[0x30];
    unsigned char compareFields;
};
extern __declspec(thread) ThreadState tls_0;
tagSYMLIST *__fastcall StkGetOverlayedSyms(tagSYM *);
int __fastcall ItfIsMemberOfPas(tagSYM *, unsigned);
unsigned char __fastcall ItfIndirPasIsPtr(unsigned);

static __forceinline unsigned char CommonBits(tagBV *left, tagBV *right)
{
    unsigned __int64 *y = right->bits;
    unsigned words = (left->bitCount + 63) >> 6;
    unsigned __int64 *x = left->bits;
    for (unsigned i = 0; i < words; ++i) {
        if (y[i] & x[i])
            return 1;
    }
    return 0;
}

// The sets from tls_0.count on are fields of a lower one.
static __forceinline unsigned FieldOf(unsigned pas)
{
    _ReadWriteBarrier();                    // the count is read again
    return pas - tls_0.count;
}

static __forceinline unsigned BaseSet(unsigned pas)
{
    if (pas >= tls_0.count)
        pas = tls_0.fields[FieldOf(pas)].base;
    return pas;
}

static __forceinline bool IsSpecial(unsigned pas)
{
    return tls_0.types[BaseSet(pas)] == 1;
}

// @ 0x100de4f0 open 84% layout: field comparison and field lookups moved away; a is in ebx in the original, in edi in ours, and the loop over the bits differs
int __fastcall ItfPasInterf(unsigned a, unsigned b)
{
    if (a == 2 || b == 2)
        return 0;
    if (a == 3) {
        if (b == 3)
            return 1;
        return 0;
    }
    if (b == 3)
        return 0;
    if (a == b || a == 1 || b == 1)
        return 1;
    if (a >= tls_0.count) {
        a = FieldOf(a);
        _ReadWriteBarrier();
        if (b >= tls_0.count && tls_0.compareFields) {
            unsigned other = FieldOf(b);
            if (tls_0.fields[a].object == tls_0.fields[other].object)
                return tls_0.fields[a].size + tls_0.fields[a].offset > tls_0.fields[other].offset
                    && tls_0.fields[other].size + tls_0.fields[other].offset > tls_0.fields[a].offset;
        }
        a = tls_0.fields[a].base;
    }
    b = BaseSet(b);
    int any = CommonBits(tls_0.sets[a], tls_0.sets[b]);
    if (any) {
        if (IsSpecial(a) && ItfIndirPasIsPtr(b))
            return 0;
        if (IsSpecial(b) && ItfIndirPasIsPtr(a))
            return 0;
        return 1;
    }
    if (!tls_0.stacked)
        return 0;
    tagPAS *p = tls_0.lists[a];
    tagPAS *saved = 0;
    while (p) {
        tagSYM *sym = Read_sym(p);
        if (sym->kind == 12 && sym != tls_0.globals && sym != tls_0.safeGlobals) {
            saved = p;
            p = sym->members;
            if (!p) {
                p = saved->next;
                continue;
            }
            sym = Read_sym(p);
        }
        if (sym->kind == 4 || sym->kind == 5 || sym->kind == 3 || sym->kind == 6) {
            for (tagSYMLIST *s = StkGetOverlayedSyms(sym); s; s = s->next)
                if ((Read_sym(s)->flags & 2) && ItfIsMemberOfPas(Read_sym(s), b))
                    return 1;
        }
        p = p->next;
        if (!p && saved) {
            p = saved->next;
            saved = 0;
        }
    }
    return 0;
}
