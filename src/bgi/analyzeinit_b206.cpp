// build: ltcg /EHs-c-
// AnalyzeInit (bgi.obj): the functions whose address an initialiser takes. The whole-program link knows that Contains leaves
// its two arguments alone, and what the constructor of the lock does not read; the bodies are below.
#include "bgi_b206.h"
extern "C" __declspec(dllimport) int __cdecl strncmp(const char *, const char *, unsigned);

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
tagSYMBOL *symlook(unsigned long, tagMOD *);
tagSYMBOL *get_nonimport(tagSYMBOL *);
const char *_GetWrapperName(char *, const char *);
tagSYMBOL *GetWrapper(const char *);
void InsertSymbol(_tag_NSYMLIST *, tagSYMBOL *);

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

// @ 0x101c3c20 forced 0,1,2,3,4,6,7,8,9,10,11,12,13,14,15,16,17,18,5,19; conv ??0AutoWriteLock@@QAE@PAVrwlock@@PADH@Z dead=2,3; shrinkwrap off
void AnalyzeInit(tagSYMBOL *sym)
{
    if (sym->segment == 0x26 && sym->name && !strncmp(sym->name, "__guard", 7))
        return;
    if (!(sym->flags & 0x80))
        return;
    initil *init = sym->init;
    tagMOD *mod = sym->mod;
    while (init && (init = init->next) != 0) {
        if (init->kind != 2 && init->kind != 0x14)
            continue;
        tagSYMBOL *target = symlook(init->key, mod);
        if (!target || target->storage != 4)
            continue;
        tagSYMBOL *real = IsImport(target) ? get_nonimport(target) : target;
        if (real->flags & 0x40000000) {
            target = GetWrapper(_GetWrapperName(real->name, "_guard_"));
            init->key = target->key;
        }
        AutoWriteLock guard(global_symtab_lock, 0, 0);
        if (!Contains(&g_103e7964, target))
            InsertSymbol(&g_103e7964, target);
    }
}
