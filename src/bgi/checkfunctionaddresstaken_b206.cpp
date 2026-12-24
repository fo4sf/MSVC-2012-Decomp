// build: ltcg /EHs-c-
// CheckFunctionAddressTaken (bgi.obj): notes a function whose address an operand takes, and puts its wrapper or the
// function behind its import in its place. The bodies of what leaves its arguments in their registers are below.
#include "bgi_b206.h"
#include <intrin.h>

class rwlock {
public:
    void Release();
};
extern rwlock *global_symtab_lock;
class AutoWriteLock {
    rwlock *lock;
    bool held;
public:
    AutoWriteLock(rwlock *, char *, int);
    ~AutoWriteLock() { if (held) lock->Release(); }
};
extern _tag_NSYMLIST g_103e7964;    // the functions whose address is taken
tagSYMBOL *get_nonimport(tagSYMBOL *);
const char *_GetWrapperName(char *, const char *);
tagSYMBOL *GetWrapper(const char *);
void InsertSymbol(_tag_NSYMLIST *, tagSYMBOL *);

__declspec(noinline) unsigned long SSMarkWasUsed(tagSYMBOL *sym)
{
    return !_interlockedbittestandset((long *)&sym->field_36, 0);
}
__declspec(noinline) int Contains(_tag_NSYMLIST *list, tagSYMBOL *sym)
{
    for (tagSYMLIST *p = list->head; p; p = p->next)
        if (p->sym == sym)
            return 1;
    return 0;
}
// Keeps the list a parameter of Contains.
int ListContainsSymbol(_tag_NSYMLIST *list, tagSYMBOL *sym) { return Contains(list, sym); }

static __forceinline unsigned IsImport(tagSYMBOL *sym)
{
    unsigned isImport = sym->isImport;
    __assume(sym != 0);
    return isImport;
}

// @ 0x101c5d20 forced conv ??0AutoWriteLock@@QAE@PAVrwlock@@PADH@Z dead=2,3; shrinkwrap off; reg _leaf$1 ebx; reg _isImport$1 edi; reg _t$1 ecx; reg t269 cl
void CheckFunctionAddressTaken(Tuple *t, Tuple *leaf)
{
    if (t->kind == 0xe && t->src == leaf)
        return;
    tagSYMBOL *sym;
    if (leaf->kind == 4 && (sym = leaf->symbol) != 0 && sym->storage != 3)
        ;
    else if (leaf->kind == 2 && leaf->sym->kind == 10)
        sym = leaf->sym->owner->symbol;
    else
        return;
    if (!sym)
        return;
    {
        unsigned isImport = IsImport(sym);
        tagSYMBOL *real = isImport ? get_nonimport(sym) : sym;
        if (real->flags & 0x40000000) {
            Tuple *wrapper = Tuple::MakeCodeAddr(0x505, GetWrapper(_GetWrapperName(real->name, "_guard_")));
            Tuple::ReplaceSrc(t, leaf, wrapper);
            sym = wrapper->symbol;
        } else if (isImport && !sym->field_3b_11) {
            SSMarkWasUsed(real);
            Tuple::ReplaceSrc(t, leaf, Tuple::MakeCodeAddr(0x505, real));
            sym = real;
        }
    }
    {
        AutoWriteLock guard(global_symtab_lock, 0, 0);
        if (!Contains(&g_103e7964, sym))
            InsertSymbol(&g_103e7964, sym);
    }
}
