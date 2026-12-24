// build: ltcg /Ob1
// ip-solver.obj: CallGraphPass::Run - runs the solvers over the work lists.

struct tagBV {
    unsigned __int64 *words;
};

extern const unsigned __int64 BIT_masks[];

// The list iterator's comparison shares its code with that of std::string's iterator, whose name the linker kept.
namespace std {
template <class T> struct _Simple_types {};
template <class T> class _String_val {};
template <class Val> class _String_const_iterator {
public:
    void *position;
    __declspec(noinline) bool operator!=(const _String_const_iterator &other) const { return position != other.position; }
};
}

struct tagCALLGRAPHNODE {
    tagCALLGRAPHNODE *next;
    char field_4[0x8c];
    unsigned index : 31;
    unsigned : 1;
    char field_90[0x23];
    unsigned char flags;
};

namespace InterProceduralSolver {
class CallGraphPass;
class CallGraphSolver {
public:
    const char *name;
    CallGraphPass *pass;
    char field_c[4];
    unsigned passLimit;
    virtual bool IsEnabled();
};

class UniqueCallGraphNodeList {
public:
    tagBV *members;
    unsigned limit;
    struct iterator {
        UniqueCallGraphNodeList *list;
        unsigned index;
        __forceinline iterator(UniqueCallGraphNodeList *owner, unsigned position)
            : list(owner), index(position) {}
        __declspec(noinline) bool operator!=(const iterator &other) const { return index != other.index || list != other.list; }
        __declspec(noinline) void operator++(int)
        {
            for (++index; index < list->limit; ++index) {
                if (list->members->words[index >> 6] & BIT_masks[index & 63])
                    break;
            }
        }
        __declspec(noinline) void operator--(int)
        {
            for (--index; index; --index) {
                if (list->members->words[index >> 6] & BIT_masks[index & 63])
                    break;
            }
        }
        tagCALLGRAPHNODE *pop();
    };
    iterator begin();
    iterator rbegin();
    __forceinline iterator end() { return iterator(this, limit); }
    __forceinline iterator rend() { return iterator(this, 0); }
    bool IsEmpty();
};

struct SolverLink {
    SolverLink *next, *prev;
    CallGraphSolver *value;
};
struct SolverIterator : std::_String_const_iterator<std::_String_val<std::_Simple_types<char> > > {
    __forceinline SolverIterator(SolverLink *link) { position = link; }
    __forceinline SolverIterator &operator++() { position = ((SolverLink *)position)->next; return *this; }
    __forceinline CallGraphSolver *operator*() const { return ((SolverLink *)position)->value; }
};
struct SolverList {
    SolverLink *head;
    unsigned size;
    __forceinline SolverIterator begin() { return SolverIterator(head->next); }
    __forceinline SolverIterator end() { return SolverIterator(head); }
};

class CallGraphPass {
    void *graph;
    UniqueCallGraphNodeList bottomUp, topDown;
    SolverList solvers;
    unsigned calleePasses, callerPasses;
public:
    void Run();
    void PropagateToAllCallees(tagCALLGRAPHNODE *);
    void PropagateToAllCallers(tagCALLGRAPHNODE *);
};

// The bodies of the iterators' operators stand in this file because the caller relies on what they leave alone: no int
// argument is passed to ++ and --, and != does not write to its operands.
// @ 0x10137dd0 forced 0,1,2,3,4,11,5,6,12,7,8,9,10,13; frame align pad; counts entry=1000 bi@5.0=0:0:0 bi@33.0=0:0:0 bi@61.0=0:0:0 bi@89.0=0:0:0 fill; speed off
void CallGraphPass::Run()
{
    while (!bottomUp.IsEmpty() || !topDown.IsEmpty()) {
        for (UniqueCallGraphNodeList::iterator i = bottomUp.rbegin(); i != bottomUp.rend(); i--)
            PropagateToAllCallees(i.pop());
        calleePasses++;
        for (UniqueCallGraphNodeList::iterator i = topDown.begin(); i != topDown.end(); i++)
            PropagateToAllCallers(i.pop());
        callerPasses++;
        for (SolverIterator i = solvers.begin(); i != solvers.end(); ++i)
            if (calleePasses < (*i)->passLimit)
                break;
    }
}
}
