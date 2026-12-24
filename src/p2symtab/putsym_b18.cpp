// putsym (p2symtab.obj): puts a symbol into a symbol table.
extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();
extern "C" __declspec(dllimport) void __stdcall AcquireSRWLockExclusive(void *);
extern "C" __declspec(dllimport) void __stdcall ReleaseSRWLockExclusive(void *);
extern "C" __declspec(dllimport) void __stdcall ReleaseSRWLockShared(void *);
extern "C" long _InterlockedDecrement(volatile long *);
#pragma intrinsic(_InterlockedDecrement)

// A reader-writer lock: a positive count is shared holders, a negative one an
// exclusive holder, whose thread is in owner.
class rwlock {
    void *lock;                 // 0x00
    long count;                 // 0x04
    unsigned long owner;        // 0x08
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
    __forceinline void Release()
    {
        if (count > 0) {
            _InterlockedDecrement(&count);
            ReleaseSRWLockShared(&lock);
        } else if (++count == 0) {
            owner = 0;
            ReleaseSRWLockExclusive(&lock);
        }
    }
};

struct tagMOD {
    char field_0[0x388];
    unsigned char flags_388;    // 0x388
};

#pragma pack(push, 1)
struct tagSYMBOL {
    tagSYMBOL *next;            // 0x00
    char field_4[0x28 - 4];
    unsigned long hash;         // 0x28
    char field_2c[8];
    unsigned char kind;         // 0x34
    char field_35[6];
    unsigned long : 5;          // 0x3b: not aligned
    unsigned long ssrKind : 4;
    unsigned long : 6;
    unsigned long ssrFlag : 1;  // bit 15
    unsigned long : 16;

    // With the assertion after the read, the field is taken out before it is compared.
    __forceinline unsigned getSsrKind()
    {
        unsigned value = ssrKind;
        __assume(this != 0);
        return value;
    }
    __forceinline unsigned getSsrFlag()
    {
        unsigned value = ssrFlag;
        __assume(this != 0);
        return value;
    }
};
#pragma pack(pop)

struct tagSYMTAB {
    tagSYMBOL *buckets[0x400];
};

struct TlsBlock8 {
    char field_0[0x848];
    tagMOD *module;             // 0x848: the module of the file being compiled (TLS 0x850)
};
extern __declspec(thread) TlsBlock8 tls_8;

static __forceinline TlsBlock8 *State()
{
    TlsBlock8 *state = &tls_8;
    __assume(state != 0);
    return state;
}

class ValidateNoWorkerWrite;
template <class T, class Policy> class AccessControlled {
public:
    T value;
};

extern AccessControlled<int, ValidateNoWorkerWrite> Ltcg;
extern AccessControlled<tagSYMBOL *, ValidateNoWorkerWrite> GlobTypedefList;
extern tagSYMTAB Symtab0;
extern rwlock *global_symtab_lock;

enum PutSymFlags { PUT_NO_FIX = 1 };
enum tagSSR_TYPE { SSR_21 = 0x21 };
enum tagMEMPOOL { POOL_0 };

tagSYMBOL *ModPutSsr(tagSYMBOL *);
tagSYMBOL *symtablook(tagSYMTAB *, unsigned long);
int SsrFree(tagSYMBOL *);
tagSYMBOL *ModCheckLocalGlobalSsr(tagSYMBOL *);
tagSYMBOL *newsym(tagSSR_TYPE, tagMEMPOOL);
unsigned long SSSetKey(tagSYMBOL *, unsigned long);
void SsrFixAaAddressed(tagSYMBOL *);
void SsrTryAddEntryPredefinedInfo(tagSYMBOL *);
void addsegment(tagSYMBOL *);

// @ 0x10123080 forced 0,1,2,3,4,7,8,10,18,25,26,27,28,30,33,34,36,37,38,5,6,9,19,20,21,29,31,32/11,12,13,14,15,16,17,22,23,24,35; frame align on
tagSYMBOL *putsym(tagSYMTAB *table, tagSYMBOL *sym, PutSymFlags flags)
{
    tagSYMBOL *given = sym;
    bool global = table == &Symtab0;
    rwlock *lock = global_symtab_lock;
    if (global)
        lock->AcquireExclusive();

    do {
        if (Ltcg.value && table == &Symtab0) {
            sym = ModPutSsr(sym);
        } else {
            if (!Ltcg.value && table == &Symtab0 && sym->kind == 0xb) {
                sym->next = GlobTypedefList.value;
                GlobTypedefList.value = sym;
                break;
            }

            if (State()->module->flags_388 & 1) {
                unsigned kind = sym->kind;
                if ((kind == 1 && sym->getSsrKind() == 2) || (kind == 4 && sym->getSsrFlag() == 0)) {
                    tagSYMBOL *found = symtablook(table, sym->hash);
                    if (found) {
                        SsrFree(sym);
                        sym = found;
                        break;
                    }
                }
            }

            if (Ltcg.value) {
                unsigned kind = sym->kind;
                if ((kind == 1 && sym->getSsrKind() == 2) || (kind == 4 && sym->getSsrKind() == 4)) {
                    unsigned long key = sym->hash;
                    if (ModCheckLocalGlobalSsr(sym) != sym) {
                        sym = newsym(SSR_21, POOL_0);
                        SSSetKey(sym, key);
                    }
                }
            }

            unsigned index = sym->hash & 0x3ff;
            sym->next = table->buckets[index];
            table->buckets[index] = sym;
        }

        if (!(flags & PUT_NO_FIX))
            SsrFixAaAddressed(sym);
        if (sym->kind == 4)
            SsrTryAddEntryPredefinedInfo(sym);
    } while (0);

    if (sym->kind == 9 && given == sym)
        addsegment(sym);
    if (global)
        lock->Release();
    return sym;
}
