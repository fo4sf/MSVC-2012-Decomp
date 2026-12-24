// build: /O2
struct tagMOD;
#pragma pack(push, 1)
struct initil {
    char field_0[0x10];
    unsigned long owner;            // 0x10
};
struct tagSYMBOL {
    tagSYMBOL *link;                // 0x00
    char *name;                     // 0x04
    tagMOD *mod;                    // 0x08
    char field_c[0x14];
    unsigned flags;                 // 0x20
    int field_24;
    unsigned long key;              // 0x28
    int field_2c[2];
    unsigned char storage;          // 0x34
    unsigned char field_35;
    unsigned char field_36;
    initil *init;                   // 0x37
    int field_3b;
    unsigned char field_3f_0 : 1;   // 0x3f
    unsigned char scope : 3;
    unsigned char field_3f_4 : 4;
    char field_40[0x23];
    unsigned char copies;           // 0x63
};
#pragma pack(pop)
struct tagSYMTAB { tagSYMBOL *buckets[0x400]; };

template<class T> class InterlockedCounter { public: volatile T value; };
class ValidateNoWorkerWrite;
template<class T, class V> class AccessControlled { public: T value; };
extern InterlockedCounter<unsigned long> Key;
extern InterlockedCounter<unsigned long> L2Key;
extern AccessControlled<int, ValidateNoWorkerWrite> Ltcg;
extern "C" long _InterlockedIncrement(volatile long *);
#pragma intrinsic(_InterlockedIncrement)
__declspec(noreturn) void __cdecl fatal(int, ...);

// The front end's symbols by key.
class FESYMMAP {
public:
    struct MapEntry {
        MapEntry *next;             // 0x00
        tagSYMBOL *symbol;          // 0x04
    };
    MapEntry *buckets[0x400];
    __forceinline MapEntry *GetEntry(tagSYMBOL *symbol, unsigned long key, bool remove)
    {
        MapEntry **bucket = &buckets[key & 0x3ff];
        MapEntry *last = 0;
        MapEntry *entry;
        for (entry = *bucket; entry; entry = entry->next) {
            if (entry->symbol == symbol) {
                if (remove) {
                    if (last)
                        last->next = entry->next;
                    else
                        *bucket = entry->next;
                }
                break;
            }
            last = entry;
        }
        return entry;
    }
    __forceinline int TransferEntry(tagSYMBOL *symbol, unsigned long old, unsigned long key)
    {
        unsigned from = old & 0x3ff;
        unsigned to = key & 0x3ff;
        bool moves;
        if (from == to)
            moves = false;
        else
            moves = true;
        MapEntry *entry = GetEntry(symbol, old, moves);
        if (entry && moves) {
            entry->next = buckets[to];
            buckets[to] = entry;
        }
        return entry != 0;
    }
};
extern __declspec(thread) tagMOD *tls_850;          // the current module
extern __declspec(thread) FESYMMAP tls_858;
extern __declspec(thread) char tls_5924[0x70];      // a symbol that is in no map

enum PutSymFlags { PUTSYM_NONE };
tagSYMBOL *putsym(tagSYMTAB *, tagSYMBOL *, PutSymFlags);

static __forceinline unsigned long NewKey()
{
    unsigned long key;
    if (Key.value == 0 || (key = _InterlockedIncrement((volatile long *)&Key.value)) == 0)
        fatal(0x37);
    return key - 1;
}

static __forceinline void SetKey(tagSYMBOL *sym, unsigned long key)
{
    unsigned long old = sym->key;
    if (old != key) {
        if (old && key && sym != (tagSYMBOL *)&tls_5924) {
            tls_858.TransferEntry(sym, old, key);
            if ((sym->flags & 0x480) && sym->init)
                sym->init->owner = key;
            if (!Ltcg.value || key < L2Key.value)
                sym->field_36 &= ~0x10;
        }
        sym->key = key;
    }
}

// @ 0x100ba1a0 open 74% regalloc: the original keeps the bucket pointer in esi, sym in ebx and spills the new key; it loads the TLS block and masks the old key twice, and branches for the bool moves where ours uses setne
// Moves an inlinee's symbols into the caller's table under fresh keys. Those of scope 3 stay where they are.
void MergeSymTab(tagSYMTAB *to, tagSYMTAB *from)
{
    for (int i = 0; i < 0x400; i++) {
        tagSYMBOL *last = 0;
        tagSYMBOL *next;
        for (tagSYMBOL *sym = from->buckets[i]; sym; sym = next) {
            next = sym->link;
            if (sym->storage == 1 && sym->scope == 3) {
                if (last)
                    last->link = sym;
                else
                    from->buckets[i] = sym;
                last = sym;
                continue;
            }
            SetKey(sym, NewKey());
            if (sym->storage == 1 && sym->scope == 1)
                sym->copies++;
            if (!(sym->flags & 0x2000000))
                sym->mod = tls_850;
            putsym(to, sym, PUTSYM_NONE);
            if (sym->storage == 1 && !(sym->field_36 & 0x20))
                sym->field_3f_0 = 0;
        }
        if (last)
            last->link = 0;
        else
            from->buckets[i] = 0;
    }
}
