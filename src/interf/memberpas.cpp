// build: /O2 /Oy-
// Resolve extended indices before checking membership in a points-at set.
struct tagSYM;
struct tagPAS {
    tagPAS *next;
    tagSYM *sym;
};
struct Symbol {
    char pad_0[0x20];
    unsigned flags;
};
struct tagSYM {
    char pad_0[4];
    Symbol *symbol;
    unsigned char kind;
    unsigned char flags;
    char pad_a[2];
    tagSYM *base;
    char pad_10[0x28];
    tagPAS *members;
};
struct Extended {
    unsigned index;
    char pad_4[0xc];
};
struct ThreadState {
    char pad_0[0xebf0];
    tagPAS **symbols;
    char pad_ebf4[0x28];
    Extended *extended;
    char pad_ec20[0x10];
    tagSYM *first;
    tagSYM *second;
    char pad_ec38[0x10];
    unsigned count;
    char pad_ec4c[0x14];
    unsigned lower;
};
extern __declspec(thread) ThreadState tls_0;

// @ 0x100de090 open 92% layout: with a measured profile, 2 registers and the block order forced only the padding differs: ours aligns the walk that tests tls_0.first and not the one over case 4
int __fastcall ItfIsMemberOfPas(tagSYM *sym, unsigned index)
{
    if (index == 1)
        return 1;
    tagSYM *s = sym->base;
    if (index >= *(volatile unsigned *)&tls_0.count)
        // read again below: the original has the count in memory twice
        index = tls_0.extended[index - tls_0.count].index;
    switch (s->kind) {
    case 4:
    case 5:
        if (!(s->flags & 2))
            return 0;
        if (s->flags & 4) {
            for (tagPAS *p = tls_0.symbols[index]; p; p = p->next) {
                if (p->sym->kind == 12) {
                    for (tagPAS *m = p->sym->members; m; m = m->next)
                        if (m->sym == s)
                            return 1;
                } else if (p->sym == s) {
                    return 1;
                }
            }
        } else if (index >= tls_0.lower) {
            for (tagPAS *p = tls_0.symbols[index]; p; p = p->next)
                if (p->sym == s)
                    return 1;
        }
        break;
    case 7:
    case 8:
        if ((s->flags & 4) && !(s->flags & 2))
            return 0;
        if (!s->symbol || (s->symbol->flags & 0x2000)) {
            for (tagPAS *p = tls_0.symbols[index]; p; p = p->next)
                if (p->sym == s || p->sym == tls_0.first)
                    return 1;
        } else {
            for (tagPAS *p = tls_0.symbols[index]; p; p = p->next)
                if (p->sym == s || p->sym == tls_0.second)
                    return 1;
        }
        break;
    }
    return 0;
}
