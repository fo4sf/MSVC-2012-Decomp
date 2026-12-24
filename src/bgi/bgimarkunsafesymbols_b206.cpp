// build: ltcg
// BGIMarkUnsafeSymbols (bgi.obj): the locals and parameters whose address an instruction takes are unsafe. The whole-program
// link knows that Contains leaves its two arguments alone; its body is below.
#include "bgi_b206.h"

struct tagMOD { char field_0[0x398]; unsigned flags; };
struct ThreadState {                // starts at 0x20 of the thread's block
    char field_20[0x850 - 0x20];
    tagMOD *module;                 // 0x850
    char field_854[0xb95c - 0x854];
    _tag_NSYMLIST unsafeLocals;     // 0xb95c
    _tag_NSYMLIST unsafeParams;     // 0xb96c
};
extern __declspec(thread) ThreadState tls_20;
CHECKED_READ(module)

void InsertSymbol(_tag_NSYMLIST *, tagSYMBOL *);
void CheckFunctionAddressTaken(Tuple *, Tuple *);

__declspec(noinline) int Contains(_tag_NSYMLIST *list, tagSYMBOL *sym)
{
    for (tagSYMLIST *p = list->head; p; p = p->next)
        if (p->sym == sym)
            return 1;
    return 0;
}

static __forceinline unsigned Level() { return Read_module(&tls_20)->flags & 0x78000000; }

static __forceinline tagSYM *LeafSym(Tuple *leaf)
{
    switch (leaf->kind) {
    case 1: case 2: case 3:
        return leaf->sym;
    case 5: case 6:
        return leaf->indirectSym;
    }
    return 0;
}

// @ 0x101c4960 forced frame align on
void BGIMarkUnsafeSymbols(tagFUNC *, Tuple *, Tuple *t)
{
    Tuple *next;
    for (Tuple *leaf = t->src; leaf; leaf = next) {
        next = leaf->next;
        tagSYM *sym = LeafSym(leaf);
        if (sym && Level() >= 0x8000000 && Level() <= 0x18000000) {
            tagSYM *owner = sym->owner;
            tagSYMBOL *symbol = owner->symbol;
            if (In(leaf->kind, 0x18) && !(owner->field_b & 0x80) && symbol) {
                owner->field_a |= 8;
                owner->field_3c = 1;
                if (owner->kind == 4) {
                    if (!Contains(&tls_20.unsafeLocals, symbol))
                        InsertSymbol(&tls_20.unsafeLocals, symbol);
                } else if (owner->kind == 5) {
                    if (!Contains(&tls_20.unsafeParams, symbol))
                        InsertSymbol(&tls_20.unsafeParams, symbol);
                }
            }
        }
        CheckFunctionAddressTaken(t, leaf);
    }
}
