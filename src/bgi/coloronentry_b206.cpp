// build: ltcg
// ColorOnEntry (bgi.obj): colours the unsafe locals at the start of a function; neighbouring small ones share one mask. The
// whole-program link knows which registers the small helpers leave alone; their bodies are below.
#include "bgi_b206.h"

enum MemoryType { MT_BITS, MT_ONE, MT_TWO };
struct tagMOD { char field_0[0x398]; unsigned flags; };
struct BeSymEntry { BeSymEntry *next; tagSYMBOL *sym; tagSYM *beSym; };
struct ThreadState {                // starts at 0x50 of the thread's block
    char field_50[0x850 - 0x50];
    tagMOD *module;                 // 0x850
    int field_854;
    BeSymEntry *buckets[0x400];     // 0x858
    char field_1858[0xdcb0 - 0x1858];
    int absoluteLine;               // 0xdcb0
    int field_dcb4[2];
    int line;                       // 0xdcbc
};
extern __declspec(thread) ThreadState tls_50;
CHECKED_READ(module)

Tuple *FirstInstruction(tagFUNC *);
void ColorLocals(tagFUNC *, _tag_NSYMLIST *, Tuple *);
void ColorLocal(tagFUNC *, tagSYMBOL *, int, unsigned __int64, Tuple *);
int NextMaskFits(tagFUNC *, tagSYMBOL *, tagSYMBOL *, unsigned);
unsigned __int64 BitPattern(__int64, MemoryType, int);

__declspec(noinline) Tuple *Tuple::FindNext(Tuple *t, unsigned char kind)
{
    t = t->next;
    while (t && t->kind != kind)
        t = t->next;
    return t;
}
// Keeps the kind a parameter of FindNext.
Tuple *NextOfKind(Tuple *t, unsigned char kind) { return Tuple::FindNext(t, kind); }
__declspec(noinline) tagSYM *SSGetBESym(tagSYMBOL *sym)
{
    ThreadState *state = &tls_50;
    __assume(state != 0);
    BeSymEntry *entry = state->buckets[sym->key & 0x3ff];
    while (entry && entry->sym != sym)
        entry = entry->next;
    return entry ? entry->beSym : 0;
}
__declspec(noinline) unsigned CeilDiv(unsigned value, unsigned divisor)
{
    unsigned quotient = value / divisor;
    if (value % divisor)
        ++quotient;
    return quotient;
}
__declspec(noinline) unsigned NumZeroBits(tagSYMBOL *a, tagSYMBOL *b)
{
    tagSYM *sym = SSGetBESym(a);
    unsigned end = (a->offset + 7 + sym->size) & ~7u;
    return (b->offset - end) >> 3;
}

static __forceinline unsigned Level() { return Read_module(&tls_50)->flags & 0x78000000; }

static __forceinline Tuple *EntryOf(tagFUNC *func) { return Tuple::FindNext(func->body->first->first, 0x17); }

// @ 0x101c64c0 forced conv ?ColorLocal@@YIXPAUtagFUNC@@PAUtagSYMBOL@@H_KPAVTuple@@@Z dead=0,2; conv ?ColorLocals@@YIXPAUtagFUNC@@PAU_tag_NSYMLIST@@PAVTuple@@@Z dead=0; conv ?NextMaskFits@@YIHPAUtagFUNC@@PAUtagSYMBOL@@1I@Z dead=0; frame align pad; reg t284 eax; reg t285 eax; reg t283 eax
void ColorOnEntry(tagFUNC *func, _tag_NSYMLIST *big, _tag_NSYMLIST *small, _tag_NSYMLIST *params)
{
    int joinSmall = Level() != 0x10000000 && Level() != 0x20000000;
    Tuple *first = FirstInstruction(func);
    tls_50.line = EntryOf(func)->line;
    Tuple *entry = EntryOf(func);
    unsigned short line = entry->line;
    if (line)               // volatile: the line is read once more after the test
        tls_50.absoluteLine = *(volatile unsigned short *)&entry->line + func->firstLine;
    ColorLocals(func, big, first);
    ColorLocals(func, params, first);
    if (!joinSmall) {
        ColorLocals(func, small, first);
        return;
    }
    tagSYMLIST *node = small->head;
    while (node) {
        tagSYMBOL *sym = node->sym;
        tagSYMBOL *last = sym;
        unsigned size = SSGetBESym(sym)->size;
        unsigned bits = CeilDiv(size, 8);
        unsigned __int64 mask = BitPattern(size, MT_BITS, 2);
        for (node = node->next; node; node = node->next) {
            if (!NextMaskFits(func, last, node->sym, bits))
                break;
            unsigned __int64 pattern = BitPattern(SSGetBESym(node->sym)->size, MT_BITS, 2);
            unsigned count = CeilDiv(SSGetBESym(node->sym)->size, 8);
            __assume(count != ~0u);         // keeps the call here
            unsigned gap = NumZeroBits(last, node->sym);
            mask |= pattern << (gap + bits);
            bits += gap + count;
            last = node->sym;
        }
        ColorLocal(func, sym, bits, mask, first);
    }
}
