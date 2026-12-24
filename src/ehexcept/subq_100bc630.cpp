// canon_OPDTORACTION (ehexcept.obj): turns one "destroy" tuple into what it stands for. It walks the stack of exception
// states, copies the destructor calls of each state behind the tuple, tests the flag of the states that have one, and
// puts a pair of markers around each group of states that can be destroyed together.
// build: ltcg
// (ltcg: the original knows which registers InsertListAfter and SetLinenumbers leave alone.)
#include <intrin.h>

class Tuple;
struct tagSYM;
struct tagSYMBOL;

struct _eh_info {
    int field_0;
    _eh_info *next_all;
    _eh_info *next;                 // +8: the state below it on the stack
    _eh_info *canonical;
    unsigned kind : 8;              // +0x10
    unsigned hasFlag : 1;           // destroyed only when a bit of its flag variable is set
    unsigned cleaned : 1;
    unsigned field_10_10 : 22;
    int outer;
    int state;
    Tuple *tuples;                  // +0x1c: the destructor calls
    int field_20;
    unsigned long flag;             // +0x24
    tagSYM *flagSymbol;             // +0x28
    int uses;                       // +0x2c
};
struct _eh_list;
struct StateNode {                  // the "new state" tuples of a group
    StateNode *next;
    Tuple *tuple;
};
struct EHAUX {
    union { int count; Tuple *start; };             // of an end marker: the tuple that starts the group
    union { _eh_info *info; EHAUX *field_4; Tuple *nextGroup; _eh_list *states; };
    unsigned how : 3;                               // +8
    unsigned field_8_3 : 2;
    unsigned pops : 1;
    unsigned field_8_6 : 26;
    int field_c;
    StateNode *nodes;                               // +0x10
    int field_14;
    unsigned char field_18;
};

class TupleType {
public:
    unsigned bits;
    TupleType() {}
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};

class Tuple {
public:
    void *field_0;
    Tuple *next;
    unsigned long opcode;           // +8
    unsigned char kind;
    unsigned char flags;
    unsigned char field_e;
    unsigned char condition;
    TupleType type;                 // +0x10
    int field_14;
    Tuple *prev;                    // +0x18
    int field_1c;
    unsigned short line;            // +0x20
    unsigned short field_22;
    int field_24;
    Tuple *funclet;                 // +0x28
    int field_2c;
    Tuple *src;
    Tuple *dst;                     // +0x34
    int field_38;
    EHAUX *aux;                     // +0x3c
    int field_40;

    typedef void (__fastcall *Insert)(Tuple *, Tuple *);
    static Tuple *MakeExcept(unsigned long, TupleType);
    static void InsertListAfter(Tuple *, Tuple *);
    static __declspec(noinline) void InsertListAfter(Tuple *, Tuple *, Tuple *);
    static void InsertBefore(Tuple *, Tuple *);
    static void InsertAfter(Tuple *, Tuple *);
    static void Remove(Tuple *, int);
    static void Unlink(Tuple *);
    static Tuple *MakeLabel(tagSYMBOL *);
    static Tuple *MakePragma(unsigned long);
    static Tuple *MakeTmpReg(TupleType);
    static Tuple *MakeBranch(unsigned long, unsigned char, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeIntConst(TupleType, __int64);
    static Tuple *MakeSym(unsigned long, TupleType, tagSYM *);
    static Tuple *MakeTmpBinary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeTmpCompare(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeBinary(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *CopyUniqueList(Tuple *, Tuple **);
    static __declspec(noinline) void SetLinenumbers(Tuple *, Tuple *);
    static Tuple *GetListTail(Tuple *);
    static Tuple *GetListHead(Tuple *);
};

extern __declspec(thread) _eh_info *tls_db40;       // the top of the stack of states
extern __declspec(thread) unsigned tls_dca0;        // the type of a tuple without a value
extern __declspec(thread) unsigned short tls_dcbc;  // the line being compiled
extern TupleType g_103fa54c;                        // the type of an int

_eh_info *ehstate_pop();
void ehstate_push(_eh_info *);
_eh_list *ehlist_add(_eh_list *, _eh_info *);
char *getmem(unsigned, unsigned);
tagSYMBOL *newlabel();
__declspec(noreturn) void assert(const char *, int);
extern const char g_1003d878[];

// Two callees with their bodies, for the registers they leave alone.
void Tuple::InsertListAfter(Tuple *where, Tuple *list, Tuple *tail)
{
    Tuple *after = where->next;
    where->next = list;
    list->prev = where;
    if (!after)
        return;
    if (!tail) {
        tail = list;
        while (Tuple *next = tail->next)
            tail = next;
    }
    tail->next = after;
    after->prev = tail;
}
void Tuple::SetLinenumbers(Tuple *first, Tuple *end)
{
    for (Tuple *t = first; t != end; t = t->next)
        t->line = tls_dcbc;
}

// Other callers pass a last tuple. Without one in this file c2 would find that both take 0 only and drop the argument.
void SpliceForOthers(Tuple *where, Tuple *first, Tuple *last)
{
    Tuple::SetLinenumbers(first, last);
    Tuple::InsertListAfter(where, first, last);
}

// Read again at each use in the original.
static __forceinline _eh_info *TopState() { return *(_eh_info *volatile *)&tls_db40; }
static __forceinline int CurrentLine()
{
    int line = *(volatile unsigned short *)&tls_dcbc;
    __assume(line >= 0);
    return line;
}

static __forceinline Tuple *HeadOf(Tuple *list)
{
    Tuple *head;
    do {
        head = list;
        list = list->prev;
    } while (list);
    return head;
}
// Tells every group marker of a chain which states are left after it.
static __forceinline void SetStates(Tuple *group, _eh_list *states)
{
    while (group) {
        EHAUX *aux = group->aux;
        group = aux->nextGroup;
        aux->states = states;
    }
}

// @ 0x100bc630 open 91% regalloc: with frame align on, Remove's dead=1, the block order and about eight registers forced (tls block in esi in the line loop) five places are left: states is reloaded into esi later than in the original, states = 0 goes to memory and not through esi, the new node is copied to ecx before the test of nodes and not in its branches, one mov ecx, esp is edx, and the zero of the flag test is not kept in edi
Tuple *canon_OPDTORACTION(Tuple *t)
{
    int left = t->aux->count;
    unsigned flags = *(unsigned *)((char *)t->aux + 8);
    unsigned kind = flags & 7;
    int pops = flags & 0x20;
    Tuple *first = 0;               // of the group being collected
    _eh_info *catchState = 0;
    Tuple *tail = 0;
    int groupCount = 0;
    _eh_list *states = 0;
    Tuple *groups = 0;
    StateNode *nodes = 0;
    StateNode *lastNode;
    Tuple *leave = 0;

    if (!tls_db40)
        assert(g_1003d878, 0x5d0);
    Tuple *result = t->next;
    _eh_info *info = pops ? ehstate_pop() : TopState();
    for (;;) {
        if (!info)
            assert(g_1003d878, 0x5d8);
        if (info->kind == kind) {
            if (groupCount && info->cleaned) {
                Tuple *start = Tuple::MakeExcept(0x57b, *(TupleType *)&tls_dca0);
                if (first->prev) {
                    Tuple::InsertBefore(first, start);
                } else {
                    start->next = first;
                    first->prev = start;
                }
                start->aux = (EHAUX *)getmem(0, sizeof(EHAUX));
                start->aux->nextGroup = groups;
                *(unsigned *)((char *)start->aux + 8) = flags;
                start->aux->count = groupCount;
                groupCount = 0;
                start->aux->nodes = nodes;
                nodes = 0;
                first = 0;
                Tuple *end = Tuple::MakeExcept(0x57c, g_103fa54c);
                Tuple::InsertListAfter(tail, end, 0);
                tail = end;
                end->aux = (EHAUX *)getmem(0, sizeof(EHAUX));
                end->aux->start = start;
                SetStates(start, states);
                groups = 0;
                states = 0;
            } else if (!info->cleaned) {
                states = ehlist_add(states, info);
                info->uses++;
                groupCount++;
                Tuple *mark = Tuple::MakeExcept(0x581, g_103fa54c);
                mark->aux = (EHAUX *)getmem(0, sizeof(EHAUX));
                mark->aux->info = info;
                if (tail)
                    Tuple::InsertListAfter(tail, mark, 0);
                if (!first)
                    first = mark;
                tail = mark;
                StateNode *node = (StateNode *)getmem(0, sizeof(StateNode));
                if (nodes) {
                    StateNode *before = lastNode;
                    lastNode = node;
                    before->next = node;
                } else {
                    lastNode = node;
                    _ReadWriteBarrier();        // keeps the two stores apart from those of the other branch
                    nodes = node;
                }
                lastNode->tuple = mark;
            }
            if (!info->hasFlag) {
                Tuple *list;
                if (pops) {
                    list = info->tuples;
                    info->tuples = 0;
                } else {
                    list = Tuple::CopyUniqueList(info->tuples, 0);
                }
                Tuple *item = list;
                do {
                    item->line = CurrentLine();
                    item = item->next;
                } while (item);
                if (tail)
                    Tuple::InsertListAfter(tail, list, 0);
                do {
                    tail = list;
                    list = list->next;
                } while (list);
            } else {
                Tuple *label = Tuple::MakeLabel(newlabel());
                Tuple::Insert insert = tail ? (Tuple::Insert)Tuple::InsertListAfter : 0;
                Tuple *test = Tuple::MakeTmpBinary(0x531, g_103fa54c, Tuple::MakeSym(0x4fc, g_103fa54c, info->flagSymbol),
                    Tuple::MakeIntConst(g_103fa54c, info->flag), insert, tail);
                Tuple *compare = Tuple::MakeTmpCompare(0x53d, g_103fa54c, test->dst,
                    Tuple::MakeIntConst(g_103fa54c, 0), Tuple::InsertListAfter, test);
                Tuple *branch = Tuple::MakeBranch(0x546, 1, label, compare->dst, compare, Tuple::InsertListAfter, compare);
                Tuple *variable = Tuple::MakeSym(0x4fc, g_103fa54c, info->flagSymbol);
                tail = Tuple::MakeBinary(0x531, g_103fa54c, variable, variable,
                    Tuple::MakeIntConst(g_103fa54c, ~(__int64)info->flag), Tuple::InsertListAfter, branch);
                Tuple *list;
                if (pops) {
                    list = info->tuples;
                    info->tuples = 0;
                } else {
                    list = Tuple::CopyUniqueList(info->tuples, 0);
                }
                Tuple::SetLinenumbers(list, 0);
                Tuple::InsertListAfter(tail, list, 0);
                Tuple *last = Tuple::GetListTail(list);
                Tuple::InsertListAfter(last, label, 0);
                tail = label;
            }
        } else {
            switch (info->kind) {
            case 1:
                catchState = info;
                left++;
                break;
            case 6:
                left++;
                if (info->tuples->field_40 == 0 || (info->tuples->funclet->aux->field_18 & 1)
                    || (tail && tail->opcode == 0x548))
                    break;
            default:
                if (groupCount) {
                    Tuple *start = Tuple::MakeExcept(0x57b, g_103fa54c);
                    if (first && first->prev) {
                        Tuple::InsertBefore(first, start);
                    } else {
                        start->next = first;
                        first->prev = start;
                    }
                    if (!tail)
                        tail = start;
                    start->aux = (EHAUX *)getmem(0, sizeof(EHAUX));
                    start->aux->nextGroup = groups;
                    *(unsigned *)((char *)start->aux + 8) = flags;
                    start->aux->count = groupCount;
                    groupCount = 0;
                    start->aux->nodes = nodes;
                    nodes = 0;
                    first = 0;
                    groups = start;
                    Tuple *end = Tuple::MakeExcept(0x57c, g_103fa54c);
                    Tuple::InsertListAfter(tail, end, 0);
                    tail = end;
                    end->aux = (EHAUX *)getmem(0, sizeof(EHAUX));
                    end->aux->start = start;
                }
                while (groups) {
                    EHAUX *aux = groups->aux;
                    groups = aux->nextGroup;
                    aux->states = states;
                }
                states = 0;
                if (info->kind == 6) {
                    Tuple::Insert insert = tail ? (Tuple::Insert)Tuple::InsertListAfter : 0;
                    tail = Tuple::MakeBranch(0x54f, 0, Tuple::MakeTmpReg(g_103fa54c), 0, 0, insert, tail);
                } else {
                    Tuple::Insert insert = tail ? (Tuple::Insert)Tuple::InsertListAfter : 0;
                    tail = Tuple::MakeBranch(0x548, 0, Tuple::MakeTmpReg(g_103fa54c), 0, 0, insert, tail);
                }
                leave = tail;
                break;
            }
        }
        if (--left <= 0)
            break;
        info = pops ? ehstate_pop() : info->next;
    }
    if (catchState)
        ehstate_push(catchState);
    if (!tail) {
        t->aux->states = states;
        return result;
    }
    if (groupCount) {
        Tuple *start = Tuple::MakeExcept(0x57b, g_103fa54c);
        if (first->prev) {
            Tuple::InsertBefore(first, start);
        } else {
            start->next = first;
            first->prev = start;
        }
        start->aux = (EHAUX *)getmem(0, sizeof(EHAUX));
        start->aux->nextGroup = groups;
        *(unsigned *)((char *)start->aux + 8) = flags;
        start->aux->count = groupCount;
        start->aux->nodes = nodes;
        groups = start;
        Tuple *end = Tuple::MakeExcept(0x57c, g_103fa54c);
        Tuple::InsertListAfter(tail, end, 0);
        tail = end;
        end->aux = (EHAUX *)getmem(0, sizeof(EHAUX));
        end->aux->start = start;
    }
    SetStates(groups, states);
    if (leave && t->next->opcode == 0x599) {
        Tuple *after = t->next;
        result = after->next;
        Tuple::Unlink(after);
        Tuple::InsertListAfter(t, Tuple::GetListHead(tail), 0);
        Tuple::InsertBefore(leave, after);
    } else {
        Tuple::InsertListAfter(t, HeadOf(tail), 0);
    }
    Tuple::InsertAfter(t, Tuple::MakePragma(0x5a7));
    Tuple::InsertAfter(tail, Tuple::MakePragma(0x5a8));
    Tuple::Remove(t, 0);
    return result;
}
