// Removes the reference-count instructions (opcodes 0x520..0x522) that the lifetime of their operand makes redundant.

#include <intrin.h>
#include <map>
#include "pool.h"

class Tuple;
class TupleType {
public:
    unsigned bits;
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};
struct tagSYM {
    char field_0[8];
    unsigned char kind;
    char field_9[0xb];
    int lifetime;                                   // 0x14
};
struct tagBLOCK {
    char field_0[0x1c];
    Tuple *marker, *last;
};
struct tagFLOWGRAPH { tagBLOCK *first, *last; };
struct tagFUNC {
    char field_0[8];
    tagFLOWGRAPH *graph;
    char field_c[0x48 - 0xc];
    unsigned firstLine;                             // 0x48
};
enum tagMEMPOOL { MEMPOOL_DEFAULT = 0 };
typedef void (__fastcall *InsertFn)(Tuple *, Tuple *);

class Tuple {
public:
    Tuple *leaf;                                    // 0x00: of a use in the def-use lists
    Tuple *next;
    int opcode;
    unsigned char kind, flags;
    char field_e[2];
    TupleType type;                                 // 0x10
    unsigned field_14;                              // the SSA number, above two flag bits
    Tuple *prev;                                    // 0x18
    int field_1c;
    unsigned short line;                            // 0x20
    char field_22[2];
    tagSYM *sym;                                    // 0x24; an instruction's flags are at 0x26
    int field_28, field_2c;
    Tuple *src, *dst;                               // 0x30
    int field_38;
    Tuple *inlineList;                              // 0x3c

    __forceinline unsigned char &instrFlags() { return ((unsigned char *)&sym)[2]; }

    void set_ssa_DefNo(unsigned value);
    static Tuple *Copy(Tuple *, tagMEMPOOL);
    static Tuple *MakeIntConst(TupleType, __int64);
    static Tuple *MakeTmpVar(TupleType);
    static Tuple *MakeUnary(unsigned long, TupleType, Tuple *, Tuple *, InsertFn, Tuple *);
    static Tuple *ReplaceSrc(Tuple *, Tuple *, Tuple *);
    static Tuple *ReplaceRefInstrLeaf(Tuple *, Tuple *, Tuple *);
    static Tuple *ChangeLeafType(Tuple *, TupleType);
    static void SetManagedInfoFromTuple(Tuple *, Tuple *);
    static void SetLinenumbers(Tuple *, Tuple *);
    static void InsertAfter(Tuple *, Tuple *);
    static void InsertBefore(Tuple *, Tuple *);
    static void Remove(Tuple *, int);
};

struct TupleList {
    TupleList *next;
    Tuple *instr;
};
struct RefLifetimeInfo {
    char field_0[0xc];
    TupleList *releases;                            // 0x0c
    int field_10;
    TupleList *states;                              // 0x14
    bool field_18, merged;                          // 0x18
};
struct SsaUse {
    Tuple *def;
    Tuple *use;
};
struct SsaDefUses {
    unsigned count;
    unsigned capacity;
    SsaUse *list;
};

typedef UTCPoolAllocator<8, std::pair<int, RefLifetimeInfo *> > LifetimeAllocator;
typedef std::map<int, RefLifetimeInfo *, std::less<int>, LifetimeAllocator> LifetimeMap;
template<> RefLifetimeInfo *&LifetimeMap::operator[](const int &);

class RefCounting {
public:
    LifetimeMap lifetimes;
    Tuple *RemoveRefInstr(tagFUNC *, Tuple *);
    static void SummarizeAndCleanupRefInstr(Tuple *);
};
class RefCountingOpt : public RefCounting {
    Tuple *DefinedBySingleLifetime(Tuple *, RefLifetimeInfo *);
    Tuple *ChangeRefToAssign(tagFUNC *, Tuple *);
    void RemoveRedundent(tagFUNC *func);
};

void SsaRemoveAllUses(Tuple *);
void SsaAddAllUses(Tuple *);
unsigned SsaAddForwardEdge();
extern __declspec(thread) unsigned tls_dcbc;        // the line in the function
extern __declspec(thread) unsigned tls_dcb0;        // the line in the source file
extern __declspec(thread) SsaDefUses *tls_114cc;    // the uses of each SSA definition

// Kinds 1 to 3 name a symbol, which has a lifetime number if it holds a counted reference.
static __forceinline bool HasLifetime(Tuple *t)
{
    unsigned mask = (1u << t->kind) & 0xe;
    __assume(mask <= 0xe);
    return mask && t->sym->kind != 2 && t->sym->lifetime;
}

static __forceinline int LifetimeOf(Tuple *t)
{
    signed char kind = (signed char)t->kind;
    unsigned mask = (1u << kind) & 0xe;
    __assume(mask <= 0xe);
    if (!mask)
        return 0;
    return t->sym->lifetime;
}
static __forceinline bool IsRefInstr(Tuple *t)
{
    return t->opcode == 0x522 || t->opcode == 0x520 || t->opcode == 0x523 || t->opcode == 0x521;
}

static __forceinline SsaDefUses &UsesOf(unsigned number)
{
    SsaDefUses &uses = tls_114cc[number];
    __assume(&uses != 0);
    return uses;
}

static __forceinline RefLifetimeInfo *InfoOf(LifetimeMap &lifetimes, int number)
{
    return lifetimes[number];
}

// @ 0x1008e210 open 91% other: with conv dead args, speed off, counts (loops at @125 and @201 not rotated), cse off for the second kind masks, reg lines and a hand-made order, three places differ: the first read of the use list is [ecx+eax+8] for [eax+ecx+8] (a second barrier before it gives the order but reads the list pointer again), a spill store stands before a load (a volatile read moves it), and the counts split off a second cold piece at the opcode tests after ChangeLeafType
void RefCountingOpt::RemoveRedundent(tagFUNC *func)
{
    Tuple *end = func->graph->last->last;
    Tuple *next;
    for (Tuple *t = func->graph->first->marker->next; t != end; t = next) {
        next = t->next;
        if (!(t->flags & 1))
            continue;
        tls_dcbc = t->line;
        unsigned short line = t->line;
        if (line)
            tls_dcb0 = line + func->firstLine;
        unsigned opcode = t->opcode;
        if (opcode < 0x520 || opcode > 0x522)
            continue;
        Tuple *leaf = opcode == 0x521 ? t->src : t->dst;
        if (leaf->kind == 6 || !HasLifetime(leaf))
            continue;
        RefLifetimeInfo *info = InfoOf(lifetimes, LifetimeOf(leaf));
        if (info->merged) {
            for (TupleList *state = info->states; state; state = state->next)
                Tuple::Remove(state->instr, 0);
            info->states = 0;
            if (t->opcode == 0x520 || t->opcode == 0x522) {
                next = ChangeRefToAssign(func, t)->next;
            } else {
                if (t->opcode == 0x521 && t->prev->opcode == 0x581)
                    Tuple::Remove(t->prev, 0);
                SsaRemoveAllUses(t);
                next = RemoveRefInstr(func, t);
            }
        } else if (t->instrFlags() & 2) {
            Tuple *src = t->src;
            RefLifetimeInfo *srcInfo = InfoOf(lifetimes, LifetimeOf(src));
            Tuple *def = DefinedBySingleLifetime(src, srcInfo);
            if (srcInfo->merged) {
                t->instrFlags() &= ~2;
                continue;
            }
            Tuple *assign;
            if (t->opcode == 0x520) {
                assign = ChangeRefToAssign(func, t);
            } else {
                // Release the old value with a copy of the lifetime's release.
                TupleList *p = info->releases;
                while (p->instr->opcode != 0x521)
                    p = p->next;
                Tuple *release = Tuple::Copy(p->instr, MEMPOOL_DEFAULT);
                Tuple::ReplaceRefInstrLeaf(release, release->src, t->src->next);
                Tuple::InsertBefore(t, release);
                Tuple::SetLinenumbers(release, release->next);
                Tuple::SetLinenumbers(release->inlineList, 0);
                SummarizeAndCleanupRefInstr(release);
                assign = ChangeRefToAssign(func, t);
            }
            Tuple::MakeUnary(0x510, def->type, def, Tuple::MakeIntConst(def->type, 0), Tuple::InsertAfter, assign);
            Tuple *instr = def->prev;
            Tuple *tmp = Tuple::MakeTmpVar(def->type);
            Tuple::SetManagedInfoFromTuple(tmp, def);
            Tuple *copy = Tuple::MakeUnary(0x510, def->type, tmp, def, Tuple::InsertAfter, instr->prev);
            tmp->field_14 = (tmp->field_14 & ~1) | 2;
            tmp->set_ssa_DefNo(SsaAddForwardEdge());
            tmp->prev = copy;
            for (unsigned i = 0;;) {
                unsigned number = instr->field_14 >> 2;
                if (i >= tls_114cc[number].count)
                    break;
                Tuple *use = UsesOf(number).list[i].def;
                _ReadWriteBarrier();
                Tuple *user = UsesOf(number).list[i].use;
                if (user->opcode != 0x521) {
                    Tuple *old = use->leaf;
                    SsaRemoveAllUses(user);
                    Tuple *value = Tuple::Copy(tmp, MEMPOOL_DEFAULT);
                    value->field_14 &= ~3;
                    value->set_ssa_DefNo(0);
                    value->prev = tmp;
                    Tuple::ChangeLeafType(value, old->type);
                    if (IsRefInstr(user))
                        Tuple::ReplaceRefInstrLeaf(user, old, value);
                    else
                        Tuple::ReplaceSrc(user, old, value);
                    SsaAddAllUses(user);
                }
                // The use is gone from the list when it was replaced.
                if (tls_114cc[instr->field_14 >> 2].list[i].def == use)
                    i++;
            }
            next = assign->next;
        }
    }
}
