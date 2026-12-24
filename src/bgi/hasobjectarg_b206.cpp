// HasObjectArg (bgi.obj): whether an argument of a call is an object that was built in memory of its own.
#include "bgi_b206.h"
static __forceinline tagSYMBOL *Read_symbol(tagSYM *sym)
{
    return *(tagSYMBOL *volatile *)&sym->symbol;
}

static __forceinline unsigned short IntrinsicOf(Tuple *t)
{
    unsigned short number = t->intrinNum;
    __assume(t != 0);
    return number;
}

// @ 0x101c6ea0 forced reg s451 eax
int HasObjectArg(Tuple *t)
{
    for (Tuple *arg = t->src; arg; arg = arg->next) {
        if (!In(arg->kind, 6) || !Read_def(arg->sym))
            continue;
        Tuple *def = Read_def(arg->sym);
        if (def->opcode == 0x524) {
            Tuple *src = def->src;
            if (!In(src->kind, 6))
                continue;
            tagSYM *sym = src->sym;
            if (sym && Read_symbol(sym) && !(Read_symbol(sym)->flags & 0x40000000))
                return 1;
            def = Tuple::FindDefSym(def, sym, 0);
            if (def && def->opcode == 0x583) {
                src = def->src;
                if (In(src->kind, 6))
                    def = Tuple::FindDefSym(def, src->sym, 0);
            }
            if (def && def->kind == 0x12 && def->intrinNum == 0xdf)
                return 1;
        } else if (def->opcode == 0x50d) {
            Tuple *src = def->src;
            if (!In(src->kind, 6) || !Read_def(src->sym))
                continue;
            Tuple *call = Read_def(src->sym);
            if (call->kind == 0x12 && IntrinsicOf(call) == 0xba0) {
                Tuple *object = call->src->sym->def->src;
                if (object->kind == 3) {
                    tagSYMBOL *symbol = object->sym->symbol;
                    if (symbol && !(symbol->flags & 0x40000000))
                        return 1;
                }
            }
        }
    }
    return 0;
}
