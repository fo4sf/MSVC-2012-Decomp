// build: /O2
// The hash value of an operand.
#include "decls.h"

// The same with the class of the symbol read again for every test, and the symbol once.
static __forceinline bool IsUnaliasedKind(unsigned char kind, Tuple *t)
{
    if (!NoCodeGenPass) {
        if (kind == 1)
            return true;
        if (kind == 2) {
            tagSYM *sym = t->sym;
            if (!sym->base->field_10 &&
                (Read_kind(sym) == 4 || Read_kind(sym) == 3 || Read_kind(sym) == 5 || Read_kind(sym) == 6) &&
                (!(sym->field_9 & 2) || !(sym->field_a & 0x80)))
                return true;
        }
    } else {
        if (kind == 1)
            return true;
        if (kind == 2 && (t->sym->field_44 & 4))
            return true;
    }
    return false;
}

// SsaOptHshRegOrUnaliasedSym (0x101e5ce0), inlined.
static __forceinline int HshRegOrUnaliasedSym(tagSYM *sym)
{
    unsigned bucket = sym->base->number % 0xd3;
    for (SymHshEntry *e = tls_11490[bucket]; e; e = e->next) {
        if (tls_114b8) {
            if (sym->base->number == e->sym->number && sym->base->kind == e->sym->kind)
                return e->value;
        } else {
            if (sym->number == e->sym->number && sym->kind == e->sym->kind)
                return e->value;
        }
    }
    SymHshEntry *e = (SymHshEntry *)PoolAlloc(MEMPOOL_17, sizeof(SymHshEntry));
    ++tls_114a0;
    e->value = tls_114a0;
    e->sym = tls_114b8 ? sym->base : sym;
    e->next = tls_11490[bucket];
    tls_11490[bucket] = e;
    return tls_114a0;
}

static __forceinline int HshAliasedSym(Tuple *t)
{
    unsigned bucket = (*(tagSYM *volatile *)&t->sym)->base->number % 0xd3;     // volatile: the loop reads it again
    for (HshEntry *e = tls_1148c[bucket]; e; e = e->next) {
        tagSYM *sym = t->sym;
        if (e->tuple->kind == 2 && sym->number == e->tuple->sym->number && sym->kind == e->tuple->sym->kind)
            return e->value;
    }
    HshEntry *e = (HshEntry *)getmem(MEMPOOL_17, sizeof(HshEntry));
    ++tls_1149c;
    e->value = tls_1149c;
    e->tuple = t;
    e->next = tls_1148c[bucket];
    tls_1148c[bucket] = e;
    return tls_1149c;
}

// UnaliasedScalarSym with the kind the caller has read.
static __forceinline tagSYM *UnaliasedScalarSymOfKind(unsigned char kind, Tuple *t)
{
    if (kind == 2)
        return t->sym;
    if (kind == 1 && t->reg && t->reg->kind == 2 && GrgIsDummyGlobreg(t->reg))
        return t->sym;
    return t->reg ? t->reg : t->sym;
}

// @ 0x1005d820 open 82% regalloc: same blocks and calls; with registers forced two choices are left: the scaled bucket in ecx (ours adds edx*4 at the first use) and the thread block spilled in the second loop so that ebx holds the symbol
int SsaOptHshLeaf(Tuple *t)
{
    int value;
    unsigned char kind = t->kind;
    if (IsUnaliasedKind(t->kind, t))
        value = HshRegOrUnaliasedSym(UnaliasedScalarSymOfKind(kind, t));
    else if (kind == 2)
        value = HshAliasedSym(t);
    else if ((1 << kind) & 0x18)
        value = SsaOptHshSymAddr(t);
    else if (kind == 6)
        value = SsaOptHshIndir(t);
    else if (kind == 5)
        value = SsaOptHshEa(t);
    else
        value = SsaOptHshConst(t);
    if (value >= tls_11498)
        SsaIncreaseCurrentVarLimit();
    return value;
}
