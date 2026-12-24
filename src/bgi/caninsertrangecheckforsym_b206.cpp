// The range checks for an address computed from a symbol: how many bytes of the symbol are left bounds the index.
#include "bgi_b206.h"

extern TupleType g_103e79a4;        // the type of an address
int InsertRangeCheck(tagFUNC *, Tuple *, Tuple *index, __int64 limit);
void ChangeToAddress(Tuple *);

// Reads the source again where the compiler would keep the first read.
static __forceinline Tuple *ReadAgain(Tuple *const volatile &leaf) { return leaf; }
static __forceinline int StorageOf(tagSYMBOL *symbol)
{
    int storage = symbol->storage;
    __assume(symbol != 0);
    return storage;
}

// @ 0x101c5ae0 forced conv ?InsertRangeCheck@@YIHPAUtagFUNC@@PAVTuple@@1_J@Z dead=0; reg t351 ebx; reg _symbol$1 ebx; reg _other$1 eax; prio _symbol$1 after:t351; prio _sym$1 last
int CanInsertRangeCheckForSym(tagFUNC *func, tagSYM *sym, Tuple *t, Tuple *address, __int64 bytes)
{
    Tuple *base = address->src;
    __int64 displacement = address->displacement;
    tagSYM *owner = sym->owner;
    tagSYMBOL *symbol = owner->symbol;
    __int64 size = symbol->size;
    __int64 delta = sym->offset - owner->offset;
    if (StorageOf(symbol) == 1 && (symbol->flags & 0x1000))
        return 0;
    if (In(base->kind, 6) && Read_def(base->sym)) {
        Tuple *def = Read_def(base->sym);
        if (def && def->opcode == 0x52c) {
            Tuple *other = ReadAgain(def->src)->next;
            unsigned char kind = other->kind;
            __assume(kind < 0x20);
            if (In(kind, 0xe) && other->sym == sym)
                return InsertRangeCheck(func, def, def->src, size - delta - displacement - bytes);
        }
    }
    Tuple *start = Tuple::MakeSymSimple(sym);
    if (!start->indirectSym)
        return 0;
    ChangeToAddress(start);
    if (In(base->kind, 6) && Read_def(base->sym))
        Tuple::ChangeSDSUtoSDMU(Read_def(base->sym));
    Tuple *index = Tuple::MakeTmpBinary(0x52d, g_103e79a4, Tuple::Copy(base, POOL_0), start, Tuple::InsertBefore, t);
    return InsertRangeCheck(func, t, index->dst, size - delta - displacement - bytes);
}
