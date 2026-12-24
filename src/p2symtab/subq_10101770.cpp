// build: /EHs-c-
// symadd from p2symtab.obj: enters s in Symtab0 (module level, or through the LTCG table) or,
// when local != 0, in the current function's table. The 2005 compiler has the same function by
// name (MSVC-2005-Decomp/c2/p2symtab.c).
#include "symtab.h"

extern tagSYMTAB Symtab0;
extern int Ltcg;

extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();
extern "C" __declspec(dllimport) void __stdcall AcquireSRWLockExclusive(void **);

class rwlock {
    void *lock;
    int count;
    unsigned long owner;
public:
    __forceinline void AcquireExclusive()
    {
        unsigned long thread = GetCurrentThreadId();
        if (owner != thread) {
            AcquireSRWLockExclusive(&lock);
            owner = thread;
        }
        --count;
    }
    void Release();
};
extern rwlock *global_symtab_lock;

tagSYMBOL *ModPutSsr(tagSYMBOL *);
void SsrFixAaAddressed(tagSYMBOL *);
void SsrTryAddEntryPredefinedInfo(tagSYMBOL *);
void addsegment(tagSYMBOL *);

static __forceinline tagSYMTAB *LocalTable()
{
    char *state = (char *)&tls_8;
    __assume(state != 0);
    return *(tagSYMTAB **)(state + 0xf6fc);
}

// @ 0x10101770 open 75% other: with frame:align=on what is left is `mov al, bl / test al, al` for `held` (ours masks it; without the mask c2 keeps held and global in one register, whatever type, __assume, escape or later reassignment was tried, and no copyprop site undoes it) and the block order
tagSYMBOL *__fastcall symadd(tagSYMBOL *s, int local)
{
    tagSYMBOL *orig = s;
    tagSYMTAB *table;
    int global = 0;
    if (local == 0) {
        global = 1;
        table = &Symtab0;
    } else
        table = LocalTable();
    rwlock *lock = global_symtab_lock;
    unsigned char held = (unsigned char)global & 1;
    if (held)
        lock->AcquireExclusive();
    unsigned bucket = s->hash & 0x3ff;
    if (global && Ltcg)
        s = ModPutSsr(s);
    else {
        s->next = table->buckets[bucket];
        table->buckets[bucket] = s;
    }
    SsrFixAaAddressed(s);
    if (s->field_34 == 4)
        SsrTryAddEntryPredefinedInfo(s);
    if (s->field_34 == 9 && orig == s)
        addsegment(s);
    if (held)
        lock->Release();
    return s;
}
