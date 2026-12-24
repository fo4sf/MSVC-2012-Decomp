// The range checks for an address computed from a symbol: how many bytes of the symbol are left bounds the index.
#include "bgi_b206.h"

int InsertRangeCheck(tagFUNC *, Tuple *, Tuple *index, __int64 limit);

static __forceinline int StorageOf(tagSYMBOL *symbol)
{
    int storage = symbol->storage;
    __assume(symbol != 0);
    return storage;
}

// @ 0x101c59b0 forced conv ?InsertRangeCheck@@YIHPAUtagFUNC@@PAVTuple@@1_J@Z dead=0; reg _address$1 ecx; reg _address$1#2 eax; reg _address$1#3 eax
int CanInsertRangeCheckForFixupSym(tagFUNC *func, tagSYM *sym, Tuple *t, Tuple *address, __int64 bytes)
{
    __int64 displacement = address->displacement;
    tagSYM *owner = sym->owner;
    tagSYMBOL *symbol = owner->symbol;
    __int64 size = symbol->size;
    __int64 delta = sym->offset - owner->offset;
    if (delta > 0)
        return 0;
    if (!(StorageOf(symbol) == 1 && (symbol->flags & 0x1000)) && size != 0) {
        Tuple *index = address->dst;
        if (index) {
            __int64 scale = 1 << (address->operandFlags & 0xf);
            if (address->src)
                return 0;
            if (1 << index->kind & 6) {
                Tuple *def = index->sym->def;
                if (def)
                    Tuple::ChangeSDSUtoSDMU(def);
            }
            return InsertRangeCheck(func, t, address->dst, (size - delta - displacement - bytes) / scale);
        } else {
            Tuple *base = address->src;
            if (base) {
                if (1 << base->kind & 6) {
                    Tuple *def = base->sym->def;
                    if (def)
                        Tuple::ChangeSDSUtoSDMU(def);
                }
                return InsertRangeCheck(func, t, address->src, size - delta - displacement - bytes);
            }
        }
    }
    return 0;
}
