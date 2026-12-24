// Combine member symbol lists and the dense bit sets of each aggregate.
enum tagMEMPOOL { PoolDefault, PoolTemporary };
struct tagSYM {
    char pad_0[8];
    unsigned char kind;
};
struct SymList {
    SymList *next;
    tagSYM *sym;
};
struct BitWord {
    unsigned low, high;
};
struct tagBV {
    BitWord *words;
    unsigned pool : 8;
    unsigned bitCount : 24;
};
struct Aggregate {
    Aggregate *next;
    unsigned index;
    tagBV *members;
};
struct ThreadState {
    char pad_0[0xebf0];
    SymList **symbols;
    tagBV **sets;
    char pad_ebf8[0xe0];
    Aggregate *aggregates;
};
extern __declspec(thread) ThreadState tls_0;
tagBV *__fastcall BvAllocPbv(tagMEMPOOL);
tagBV *__fastcall FbvInit(tagBV *, tagMEMPOOL, unsigned long);
unsigned long __fastcall SbvNext(tagBV *);
char *__fastcall getmem(unsigned, unsigned);

// The original loads the table's address again for each list.
static __forceinline SymList *SymbolsOf(unsigned i)
{
    SymList **table = *(SymList ** volatile *)&tls_0.symbols;
    SymList *list = table[i];
    __assume(list != (SymList *)1);
    return list;
}
static __forceinline tagBV *SetOf(unsigned i)
{
    tagBV **table = tls_0.sets;
    __assume(table != 0);
    return table[i];
}

// @ 0x100e1a00 forced 0,1,2,3,4,5,6,11,12,13,14,7,8,9,10~,15,16,17,18,19,20,21,22; counts entry=2838 fill @1=1573 @2=2777 @3=1265 @4=1573 L4=0/4350 @25=4350 @26=7484 @27=0 @28=4350 L8=11834/14345 L10#1=0/14345 L10#2=14345/0 @49=9277 @50=4993 @51=9995 @52=4350 L20=14270/5002 L25=0/11834 bi@37.0=0:0:0; speed off; prio _index$1 last; reg _table$1#1 eax; reg _table$1#2 ecx
void __fastcall ItfConstructAggregatePasSets(unsigned bits)
{
    for (Aggregate *p = tls_0.aggregates; p; p = p->next) {
        unsigned index = p->index;
        if (!tls_0.sets[index])
            tls_0.sets[index] = FbvInit(BvAllocPbv(PoolTemporary), PoolTemporary, bits);
        for (unsigned i = SbvNext(p->members); i != ~0u; i = SbvNext(0)) {
            SymList *head = SymbolsOf(index);
            for (SymList *s = SymbolsOf(i); s; s = s->next) {
                tagSYM *sym = s->sym;
                if (sym->kind == 10 || sym->kind == 11)
                    continue;
                for (SymList *q = head; ; q = q->next) {
                    if (!q) {
                        SymList *item = (SymList *)getmem(0, sizeof(SymList));
                        item->sym = sym;
                        item->next = head;
                        head = item;
                        break;
                    }
                    if (q->sym == sym)
                        break;
                }
            }
            tls_0.symbols[index] = head;
            if (SetOf(i)) {
                tagBV *src = SetOf(i);
                unsigned n = (src->bitCount + 63) >> 6;
                BitWord *dst = SetOf(index)->words;
                BitWord *in = src->words;
                do {
                    dst->low |= in->low;
                    dst->high |= in->high;
                    ++dst;
                    ++in;
                } while (--n);
            }
        }
    }
}
