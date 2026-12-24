// build: /EHs-c-
// DataDependence::DD_RuntimeChecks (vect_dd.obj): plans the checks a vectorised loop makes at run time. For each
// group of references with a subscript it notes the base and the range of offsets, and it lists the pairs of
// groups that must not overlap. False (with a diagnostic) when a group cannot be checked.
#include "pool.h"
#include <list>
#include <map>
#include <utility>

struct tagBV;
struct Subscript;
enum tagMEMPOOL { DependencePool = 8 };
enum LUR_ANALYSIS_RESULT { LUR_OK = 0 };

struct tagSYM {
    char field_0[0x20];
    int number;                     // 0x20
};
struct tagDDSortedReferences;
struct LoopInfo {
    char field_0[0x70];
    LoopInfo *original;             // 0x70
    char field_74[0x30];
    tagDDSortedReferences *references;  // 0xa4
};
class Tuple {
public:
    char field_0[0xc];
    unsigned char kind;             // 0x0c
    char field_d[0x17];
    tagSYM *sym;                    // 0x24
    char field_28[0x14];
    LoopInfo *loop;                 // 0x3c
};
struct tagBV {
    char field_0[4];
    unsigned char pool;             // 0x04
};
struct Coefficient {
    char field_0[0xc];
    Tuple *base;                    // 0x0c
    char field_10[9];
    char level;                     // 0x19
    char field_1a[2];
};
struct SubscriptList {
    Subscript *first;               // 0x00
    char field_4[0x2c];
    unsigned char field_30;         // 0x30
};
struct DependenceInfo {
    char field_0[0x14];
    SubscriptList *subscripts;      // 0x14
};
struct tagDDReference {
    tagDDReference *next;           // 0x00
    int field_4;
    DependenceInfo *info;           // 0x08
    char field_c[0xc];
    int dimensions;                 // 0x18
};
struct tagDDSortedReferences {      // 0x20 bytes; the first two are not used
    tagDDReference *list;           // 0x00
    Tuple *base;                    // 0x04
    tagBV *reads;                   // 0x08
    tagBV *writes;                  // 0x0c
    int field_10;
    int field_14;
    bool written;                   // 0x18
    int field_1c;
};

typedef std::pair<int, int> OffsetRange;
typedef std::pair<tagDDSortedReferences *, tagDDSortedReferences *> ReferencePair;
typedef std::list<ReferencePair, UTCPoolAllocator<33, ReferencePair> > PairList;
typedef std::map<tagDDSortedReferences *, OffsetRange, std::less<tagDDSortedReferences *>,
                 UTCPoolAllocator<33, std::pair<tagDDSortedReferences *, OffsetRange> > > RangeMap;
typedef std::map<tagDDSortedReferences *, Coefficient *, std::less<tagDDSortedReferences *>,
                 UTCPoolAllocator<33, std::pair<tagDDSortedReferences *, Coefficient *> > > CoefficientMap;
typedef std::_Tree<std::_Tmap_traits<tagDDSortedReferences *, OffsetRange, std::less<tagDDSortedReferences *>,
                 UTCPoolAllocator<33, std::pair<tagDDSortedReferences *, OffsetRange> >, false> > RangeTree;
typedef std::_Tree<std::_Tmap_traits<tagDDSortedReferences *, Coefficient *, std::less<tagDDSortedReferences *>,
                 UTCPoolAllocator<33, std::pair<tagDDSortedReferences *, Coefficient *> >, false> > CoefficientTree;

// Calls in the original.
namespace std {
template <> RangeTree::iterator RangeTree::find(tagDDSortedReferences *const &);
template <> CoefficientTree::iterator CoefficientTree::find(tagDDSortedReferences *const &);
template <> template <> RangeTree::_Pairib RangeTree::insert(pair<tagDDSortedReferences *, OffsetRange> &&);
template <> template <> CoefficientTree::_Pairib CoefficientTree::insert(pair<tagDDSortedReferences *, Coefficient *> &&);
template <> template <> void PairList::_Insert(PairList::_Unchecked_const_iterator, ReferencePair &&);
template <> bool _Tree_const_iterator<_Tree_val<_Tree_simple_types<pair<tagDDSortedReferences *const, OffsetRange> > > >::
    operator==(const _Tree_const_iterator &) const;
template <> bool _Tree_const_iterator<_Tree_val<_Tree_simple_types<pair<tagDDSortedReferences *const, Coefficient *> > > >::
    operator==(const _Tree_const_iterator &) const;
}

struct DDRuntimeChecks {
    PairList *pairs;                // 0x00
    RangeMap *ranges;               // 0x04
    CoefficientMap *coefficients;   // 0x08
};

class VectorizerDiagnosticManager {
public:
    void QueueVectorizationDiagnostic(Tuple *, LUR_ANALYSIS_RESULT);
};
extern __declspec(thread) VectorizerDiagnosticManager *tls_f5b0;

class DataDependence {
    static bool DD_RuntimeChecksParseSubscript(Tuple *, Subscript *, int *, Tuple **, char *);
    static bool addSubscript(Tuple *, tagDDSortedReferences *, Subscript *, DDRuntimeChecks *);
public:
    static bool DD_RuntimeChecks(Tuple *, DDRuntimeChecks *);
};

tagBV *BvAllocPbv(tagMEMPOOL);
void SbvSetBit(tagBV *, unsigned long);
unsigned long SbvCount(tagBV *);
bool DD_SomeReferenceAppearsInLoop(Tuple *, tagDDSortedReferences &);
bool DD_ReferenceInLoop(Tuple *, tagDDReference *);
bool VECT_ScalarIsInvariantUserVar(Tuple *, Tuple *);

// Volatile: the original loads the member at this place, and again at the next use.
template <class T> static __forceinline T readOnce(const T &member) { return *(const T volatile *)&member; }

// Volatile: the original loads it for the test and for the result.
static __forceinline LoopInfo *originalOf(LoopInfo *loop) { return *(LoopInfo *volatile *)&loop->original; }

static __forceinline LoopInfo *originalLoop(Tuple *t)
{
    LoopInfo *loop = t->loop;
    return originalOf(loop) ? originalOf(loop) : loop;
}

static __forceinline bool refuse(Tuple *t, int reason)
{
    tls_f5b0->QueueVectorizationDiagnostic(t, (LUR_ANALYSIS_RESULT)reason);
    return false;
}

// One variable holds the key of a search and then the end of the map: they have one stack slot in the original.
template <class Map> static __forceinline typename Map::iterator findIn(Map *map, void *&slot)
{
    return map->find((tagDDSortedReferences *const &)slot);
}
template <class Map> static __forceinline bool isEnd(Map *map, void *&slot, const typename Map::iterator &position)
{
    slot = map->end()._Ptr;
    return position == (const typename Map::iterator &)slot;
}

// A function of its own: the variables whose address is taken share their stack slots with those of the caller.
__forceinline bool DataDependence::addSubscript(Tuple *t, tagDDSortedReferences *group, Subscript *first,
                                                DDRuntimeChecks *checks)
{
    int offset = 0;
    Tuple *base = 0;
    char level = 0;
    if (!DD_RuntimeChecksParseSubscript(t, first, &offset, &base, &level))
        return false;
    void *slot = group;
    CoefficientMap *coefficients = checks->coefficients;
    CoefficientMap::iterator known = findIn(coefficients, slot);
    if (isEnd(coefficients, slot, known)) {
        Tuple *variable = base;
        if (variable && !VECT_ScalarIsInvariantUserVar(variable, t))
            return refuse(t, 0x5f);
        Coefficient *coefficient = (Coefficient *)getmem(33, sizeof(Coefficient));
        char depth = readOnce(level);
        coefficient->base = variable;
        coefficient->level = depth;
        checks->coefficients->insert(std::make_pair(group, coefficient));
    } else {
        Coefficient *coefficient = known->second;
        if (coefficient->base || base) {
            if (!coefficient->base || !base)
                return refuse(t, 0x64);
            if (coefficient->base->sym->number != base->sym->number || coefficient->level != level)
                return refuse(t, 0x63);
        }
    }
    RangeMap *ranges = readOnce(checks->ranges);
    slot = group;
    RangeMap::iterator range = findIn(ranges, slot);
    if (isEnd(checks->ranges, slot, range)) {
        int value = offset;
        checks->ranges->insert(std::make_pair(group, std::make_pair(value, -value)));
    } else {
        std::pair<int, int> &limits = readOnce(range._Ptr)->_Myval.second;
        int value = offset;
        if (value > limits.first)
            limits.first = value;
        if (-value > limits.second)
            limits.second = -value;
    }
    return true;
}

// @ 0x10167aa0 open 91% regalloc: whole body. With the parse call's dead argument, block order, reference first in ebx, j eax, written spilled, ranges eax, padding and frame order forced, the block order and the 0x5c frame agree and the build is 890 bytes long against 894. Left: the first loop's i shares its slot with the range iterator in the original (cjoin refused, the iterator is live there), written is reloaded into al, mov eax, edi before the loop test, the place of the stores to the flags, and registers around the second end() and insert
bool DataDependence::DD_RuntimeChecks(Tuple *t, DDRuntimeChecks *checks)
{
    tagDDSortedReferences *references = originalLoop(t)->references;
    if (!references)
        return true;
    // Worth checking only when something is written and there are two different bases.
    bool written = false;
    bool indirect = false;
    tagBV *bases = BvAllocPbv(DependencePool);
    bases->pool = DependencePool;
    for (int i = 2; references[i].base; i++) {
        if (DD_SomeReferenceAppearsInLoop(t, references[i])) {
            if (references[i].written) {
                written = true;
            } else if (references[i].base->kind == 2) {
                indirect = true;
                SbvSetBit(bases, references[i].base->sym->number);
            }
        }
    }
    if (!written || !indirect || SbvCount(bases) <= 1)
        return true;
    int count = 0;
    for (int index = 2; references[index].base; index++) {
        tagDDSortedReferences *group = &references[index];
        if (DD_SomeReferenceAppearsInLoop(t, *group)) {
            for (tagDDReference *reference = group->list; reference; reference = reference->next) {
                if (!DD_ReferenceInLoop(t, reference))
                    continue;
                if (reference->dimensions > 1)
                    return refuse(t, 0x5d);
                SubscriptList *subscripts = reference->info->subscripts;
                if (subscripts->field_30)
                    return refuse(t, 0x5e);
                if (!addSubscript(t, group, subscripts->first, checks))
                    return false;
            }
            if (group->written) {
                for (int j = 2; references[j].base; j++) {
                    if (index == j || (j < index && references[j].written))
                        continue;
                    if (DD_SomeReferenceAppearsInLoop(t, references[j]) &&
                        (group->base->kind == 2 || references[j].base->kind == 2)) {
                        checks->pairs->push_back(ReferencePair(group, &references[j]));
                        if (++count > 0x55)
                            return refuse(t, 0x65);
                    }
                }
            }
        }
    }
    return true;
}
