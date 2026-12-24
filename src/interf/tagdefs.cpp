// Propagate a symbol tag through assignments and their reaching definitions.
struct tagBV;
struct tagSBV;
struct tagSBVNEXTPOS {
    tagSBV *node;
    unsigned low, high;
};
struct tagSYM;
class Tuple {
public:
    void *vtable;
    Tuple *next;
    int opcode;
    unsigned char kind;
    char pad_d[0x15];
    unsigned short tag;
    tagSYM *sym;
    char pad_28[8];
    Tuple *src;
    static void __fastcall SetSymbolTag(Tuple *, tagSYM *);
};
#pragma pack(push, 1)
struct tagSYMBOL {
    char pad_0[4];
    void *owner;
    char pad_8[0x2c];
    unsigned char kind;
    char pad_35;
    unsigned char flags;
    tagSYM *tag;
    char pad_3b[4];
    unsigned char mode;
};
#pragma pack(pop)
struct SymInfo {
    char pad_0[4];
    tagSYMBOL *symbol;
    char pad_8[8];
    void *next;
};
struct tagSYM {
    char pad_0[4];
    tagSYMBOL *symbol;
    unsigned char kind, flags;
    char pad_a[2];
    SymInfo *info;
    char pad_10[8];
    Tuple *def;
    char pad_1c[4];
    int number;
};
struct Definition {
    char pad_0[0x10];
    Tuple *tuple;
    char pad_14[4];
};
extern __declspec(thread) Definition *tls_ec28;
tagBV *__fastcall SymReachingDefs(tagSYM *, tagBV *);
unsigned long __fastcall SbvNextEx(tagBV *, tagSBVNEXTPOS *);

// The fields are read again for every test: an assertion on the pointer keeps the reads apart.
static __forceinline unsigned char KindOf(tagSYMBOL *s) { __assume(s != 0); return s->kind; }
static __forceinline unsigned char ModeOf(tagSYMBOL *s) { __assume(s != 0); return s->mode; }
static __forceinline void *OwnerOf(tagSYMBOL *s) { __assume(s != 0); return s->owner; }
static __forceinline bool CanTag(tagSYMBOL *s)
{
    return s && KindOf(s) == 1 && (ModeOf(s) & 0xe) == 2 && !OwnerOf(s);
}

// @ 0x10189880 forced 0,1,2,4,6,7,16,17,29,30,31,24,25,26,27,28,35,36,8,9,10,11,12,13,18,19,20,23,5,14,15,21,22,32,33,34,3; frame align pad; counts entry=1000 bi@1.0=0:0:0 bi@61.0=0:0:0 fill; speed off; reg _tag$1 esi; reg _sym$1 edi
void __fastcall TagDefinitions(Tuple *t, tagSYM *tag, tagBV *defs)
{
    while (tag->info->symbol->owner) {
        t->tag = (unsigned short)(tag->number > 0xffff ? 0xffff : tag->number);
        Tuple *src = t->src;
        if (!((1u << src->kind) & 6))
            return;
        tagSYM *sym = src->sym;
        if (sym->info->next)
            return;
        tagSYMBOL *s = sym->info->symbol;
        if (s && !CanTag(s) && (sym->symbol->flags & 8))
            return;
        if (CanTag(sym->info->symbol) && !sym->symbol->tag)
            sym->symbol->tag = tag;
        if (sym->flags & 8) {
            tagBV *reaching = SymReachingDefs(sym, defs);
            Definition *table = tls_ec28;
            tagSBVNEXTPOS pos;
            for (unsigned i = SbvNextEx(reaching, &pos); i != ~0u; i = SbvNextEx(0, &pos)) {
                Tuple *d = table[i].tuple;
                if (!d || (d->tag && d->tag <= (unsigned)tag->number))
                    continue;
                if (d->opcode == 0x510)
                    TagDefinitions(d, tag, defs);
                else
                    Tuple::SetSymbolTag(d, tag);
            }
            return;
        }
        if (!sym->def)
            return;
        if (sym->def->opcode != 0x510) {
            Tuple::SetSymbolTag(sym->def, tag);
            return;
        }
        t = sym->def;
    }
}
