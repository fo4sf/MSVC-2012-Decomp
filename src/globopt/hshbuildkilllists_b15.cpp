// Builds the kill lists of every hashed symbol: for each symbol an expression reads, the expressions it kills.
#include <intrin.h>
struct tagSYM;
struct tagPASBVPAIR;

enum tagMEMPOOL { MEMPOOL_12 = 12 };

#pragma pack(push, 4)
struct tagSBV {
    unsigned long firstBit;       // 0x00
    unsigned __int64 bits;        // 0x04
    tagSBV *next;                  // 0x0c
};
#pragma pack(pop)

struct tagBV {
    tagSBV *head;                  // 0x00
    char pool;                    // 0x04
};

struct tagPAS;

// One alias, or (kind 12) a list of them.
struct Alias {
    char field_0[8];
    unsigned char kind;           // 0x08
    char field_9[7];
    Alias *next;                  // 0x10
    char field_14[0x24];
    tagPAS *list;                 // 0x38
};

struct tagPAS {
    tagPAS *next;                 // 0x00
    Alias *alias;                 // 0x04
};

// A symbol and one expression that its definition kills, in the lists of both.
struct Kill {
    Kill *next;                   // 0x00: the next one of the symbol
    Kill *nextOfExpr;             // 0x04
    tagSYM *expr;                 // 0x08
    tagSYM *sym;                  // 0x0c
};

class Tuple {
public:
    int field_0;
    Tuple *next;                  // 0x04
    unsigned long opcode;         // 0x08
    unsigned char kind;           // 0x0c
    char field_d[0x17];
    union {
        tagSYM *sym;              // 0x24
        unsigned long pas;        // 0x24: of an indirection
    };
};

struct Expr {
    char field_0[0xc];
    Tuple *src;                   // 0x0c
};

struct tagSYM {
    char field_0[0x1c];
    Expr *def;                    // 0x1c
    unsigned long key;            // 0x20
    char field_24[0x18];
    Kill *kills;                  // 0x3c
    Kill *killers;                // 0x40
    int field_44;
    tagBV *killVector;            // 0x48
};

struct HashEntry {
    HashEntry *next;              // 0x00
    char field_4[0xc];
    tagSYM *sym;                  // 0x10
};

struct HashTable {
    int field_0[2];
    HashEntry *buckets[101];      // 0x08
};

struct ThreadState {
    char field_0[0xe0e8 - 8];
    HashTable table;              // 0xe0e8
    char field_e284[0xeab4 - 0xe284];
    tagPASBVPAIR *pairs;          // 0xeab4
    int building;                 // 0xeab8
};
extern __declspec(thread) ThreadState tls_8;

extern const unsigned __int64 BIT_masks[];

char *getmem(int pool, unsigned int size);
tagBV *BvAllocPbv(tagMEMPOOL pool);
tagSBV *SbvAlloc(tagBV *bv);
tagSBV *SbvGetOrAddNode(tagBV *bv, unsigned long bit);
tagPAS *ItfGetPas(unsigned long pas);
void HshInsertKill(tagSYM *sym, tagSYM *expr);
void HshAddToKillList(tagSYM *sym, tagSYM *expr);
void HshUpdateKillVectors(tagSYM *sym);
void HshInjectMassiveData(tagPASBVPAIR *pairs);
void ItfFreePasBvPairs(tagPASBVPAIR **pairs);
void HshRebuildAllAliasIndirKillVector();

static __forceinline ThreadState *State()
{
    ThreadState *state = &tls_8;
    __assume(state != 0);
    return state;
}

// SbvGetOrAddNode, inlined.
static __forceinline void SetBit(tagBV *bv, unsigned long bit);

static __forceinline tagSBV *GetOrAddNode(tagBV *bv, unsigned long bit)
{
    unsigned long first = bit & ~63UL;
    tagSBV **link = &bv->head;
    tagSBV *node = *link;
    while (node) {
        if (node->firstBit >= first) {
            if (node->firstBit == first)
                return node;
            break;
        }
        link = &node->next;
        node = *link;
    }
    node = SbvAlloc(bv);
    node->firstBit = first;
    node->next = *link;
    *link = node;
    return node;
}

// Whether the operand is one of the kinds in `kinds`.
template <class Bits>
static __forceinline int IsKind(unsigned char kind, Bits kinds)
{
    Bits found = (Bits)1 << kind & kinds;
    if (!found)
        return 0;
    return found;
}

static __forceinline void SetBit(tagBV *bv, unsigned long bit)
{
    tagSBV *node = GetOrAddNode(bv, bit);
    node->bits |= BIT_masks[bit & 63];
}

static __forceinline tagBV *NewVector()
{
    tagBV *bv = BvAllocPbv(MEMPOOL_12);
    bv->pool = 12;
    return bv;
}

static __forceinline int IsKilledBy(tagSYM *sym, tagSYM *expr)
{
    for (Kill *kill = sym->kills; kill; kill = kill->next) {
        if (kill->expr == expr)
            return 1;
    }
    return 0;
}

// HshInsertKill, inlined.
static __forceinline void InsertKill(tagSYM *sym, tagSYM *expr)
{
    Kill *kill = (Kill *)getmem(12, sizeof(Kill));
    kill->expr = expr;
    kill->next = sym->kills;
    sym->kills = kill;
    kill->sym = sym;
    kill->nextOfExpr = expr->killers;
    expr->killers = kill;
    if (!expr->killVector) {
        expr->killVector = NewVector();
        SetBit(expr->killVector, expr->key);
    }
    if (!sym->killVector) {
        tagBV *bv = NewVector();
        unsigned long key = sym->key;
        sym->killVector = bv;
        tagSBV *node = SbvGetOrAddNode(bv, key);
        node->bits |= BIT_masks[key & 63];
    }
    HshUpdateKillVectors(expr);
    if (!State()->building)
        HshRebuildAllAliasIndirKillVector();
}

// Every symbol of a list of alias sets. A set of kind 12 stands for the sets of a list of its own.
static __forceinline void AddAliasesToKillList(tagPAS *pas, tagSYM *expr)
{
    tagPAS *outer = 0;
    for (;;) {
        if (pas) {
            do {
                Alias *alias = pas->alias;
                if (alias->kind == 12) {
                    outer = pas;
                    pas = alias->list;
                    if (!pas) {
                        pas = outer->next;
                        break;
                    }
                    alias = pas->alias;
                }
                do {
                    HshAddToKillList((tagSYM *)alias, expr);
                    alias = alias->next;
                } while (alias);
                pas = pas->next;
            } while (pas);
            if (pas)
                continue;
        }
        pas = outer;
        if (!pas)
            break;
        pas = pas->next;
        outer = 0;
        _ReadWriteBarrier();
    }
}

// @ 0x10138c60 open 91% regalloc: with a guessed profile (speed off, zero-trip loops counted 0), the padding, cse L13#1 and L13#2 off, _sym$1#1 in edi, the bucket offset in ecx, _outer$1 in esi and two stack slot orders forced, what still shows is the block order and one pair: the second `outer = 0` is `and [outer], 0` in the original, `xor eax, eax; mov [outer], eax` here
void HshBuildKillLists()
{
    State()->building = 1;
    State()->pairs = 0;
    for (unsigned int i = 0; i < 101; i++) {
        for (HashEntry *entry = State()->table.buckets[i]; entry; entry = entry->next) {
            tagSYM *expr = entry->sym;
            for (Tuple *leaf = expr->def->src; leaf; leaf = leaf->next) {
                unsigned char kind = leaf->kind;
                if (IsKind(kind, 6)) {
                    tagSYM *sym = leaf->sym;
                    if (!IsKilledBy(sym, expr))
                        InsertKill(sym, expr);
                } else if (IsKind(kind, 0x60u)) {
                    tagSYM *sym = leaf->sym;
                    if (!IsKilledBy(sym, expr))
                        HshInsertKill(sym, expr);
                } else if (kind == 11) {
                    AddAliasesToKillList(ItfGetPas(leaf->pas), expr);
                }
            }
        }
    }
    State()->building = 0;
    tagPASBVPAIR **pairs = &State()->pairs;
    HshInjectMassiveData(*pairs);
    ItfFreePasBvPairs(pairs);
    HshRebuildAllAliasIndirKillVector();
}
