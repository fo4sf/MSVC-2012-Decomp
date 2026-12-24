// EhStateNumbering (ehexcept.obj): walks a function's tuples once, gives the exception-handling states their numbers,
// and adds the branches that keep the handlers reachable from the calls, returns and jumps that can leave a try block.
// build: /O2
#include "accessors.h"

CHECKED_READ(kind)
CHECKED_READ(shared)
CHECKED_READ(mark)

// The original loads these fields again for every use; reading them through volatile gives that.
#define FRESH_READ(type, field) type get_##field() const { return *(const volatile type *)&field; }

class Tuple;
struct tagFUNC;
struct tagCALLGRAPHNODE;
struct _eh_info;
struct tagSYMBOL;
typedef Tuple *TuplePointer;
typedef tagSYMBOL *SymbolPointer;
typedef _eh_info *StatePointer;

class ValidateNoWorkerWrite;
template<class T, class V> class AccessControlled {
public:
    T value;
};

class BottomUpInformation {
public:
    char field_0[0x3a];
    unsigned char field_3a_0 : 4;
    unsigned char deterministic : 1;
    unsigned char field_3a_5 : 3;
    static bool IsReadDeterministic(struct tagSYMBOL *);
    bool get_ipIsNoThrow();
};
struct FunctionInfo {
    char field_0[4];
    tagSYMBOL *symbol;          // 04
    char field_8[0x50 - 8];
    BottomUpInformation bottomUp;   // 50
};

enum { SYMBOL_NOTHROW = 0x800 };

#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[0x20];
    unsigned flags;             // 20
    unsigned char labelState;   // 24
    char field_25[0x34 - 0x25];
    unsigned char storage;      // 34
    char field_35[2];
    Tuple *label;               // 37
    union {
        int state;              // 3b: of a label
        struct {
            unsigned field_3b_0 : 10;
            unsigned isFunctionPointer : 1;
            unsigned field_3b_11 : 4;
            unsigned hasInfo : 1;
            unsigned field_3b_16 : 16;
        };
    };
    char field_3f[0x58 - 0x3f];
    FunctionInfo *info;         // 58
};
#pragma pack(pop)

struct SymbolValue {
    char field_0[4];
    tagSYMBOL *function;        // 04
};
struct tagSYM {
    char field_0[8];
    unsigned char kind;         // 08
    char field_9[3];
    SymbolValue *value;         // 0c
    char field_10[8];
    Tuple *def;                 // 18
    FRESH_READ(TuplePointer, def)
};

struct _catch_info {
    _catch_info *next;
    int field_4;
    unsigned char field_8;
    unsigned char field_9;
    char field_a[6];
    tagSYMBOL *label;           // 10
};
struct FinallyInfo {
    int field_0;
    tagSYMBOL *label;           // 04
};
struct _eh_try_info {
    int field_0;
    _eh_try_info *outer;        // 04
    int field_8;
    int number;                 // 0c
    int field_10;
    int catchState;             // 14
    Tuple *field_18;            // 18
    int field_1c;
    _catch_info *first;         // 20
    char field_24[0x38 - 0x24];
    Tuple *end;                 // 38
    int field_3c;
    FinallyInfo *finally;       // 40
    int field_44;
    Tuple *start;               // 48
};
struct CallList {
    CallList *next;
    Tuple *call;
};
struct _eh_info {
    _eh_info *hashNext, *next, *outer, *original;
    union {
        unsigned flags;         // 10
        unsigned kind : 8;
    };
    int state, previousState;
    int field_1c, field_20;
    unsigned flag;
    int field_28, field_2c, field_30;
    tagFUNC *handler;           // 34
    CallList *calls;            // 38
};
struct LeaveData {
    char field_0[8];
    Tuple *target;              // 08
};
struct ExceptData {
    union { _catch_info *handler; _eh_try_info *handlerTry; };    // 00
    _eh_info *info;             // 04
    LeaveData *leave;           // 08
    int field_c;
    union { _eh_try_info *tryInfo; _eh_info *state; };            // 10
};

class Tuple {
public:
    void *vtable;
    Tuple *next;                // 04
    FRESH_READ(TuplePointer, next)
    unsigned long opcode;       // 08
    unsigned char kind;         // 0c
    unsigned char flags;        // 0d
    unsigned char field_e;
    unsigned char condition;
    int type;                   // 10
    int field_14;
    Tuple *prev;                // 18
    unsigned operandFlags;      // 1c
    unsigned short line;        // 20
    unsigned short field_22;
    union { tagSYM *sym; tagSYMBOL *symbol; unsigned char mark; };   // 24
    FRESH_READ(SymbolPointer, symbol)
    tagSYMBOL *function;        // 28
    tagSYMBOL *label;           // 2c
    Tuple *src;                 // 30
    Tuple *dst;                 // 34
    int field_38;
    ExceptData *except;         // 3c

    typedef void (__fastcall *Insert)(Tuple *, Tuple *);
    static int QueryCallSideEffect(Tuple *);
    static Tuple *MakeBranch(unsigned long, unsigned char, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static void InsertAfter(Tuple *, Tuple *);
    static void InsertBefore(Tuple *, Tuple *);
    static void Remove(Tuple *, int);
    static void Unlink(Tuple *);
    static Tuple *FindNextOpcode(Tuple *, unsigned long);
    static Tuple *FindPrevInstr(Tuple *);
};

struct tagBLOCK {
    char field_0[0x1c];
    Tuple *first;               // 1c
    Tuple *last;                // 20
};
struct BlockList {
    tagBLOCK *first, *last;
};
enum {
    FUNC_NOTHROW_CALLS = 0x20,  // e4: calls need no handlers
    FUNC_ASYNC = 0x200000,      // e4
    FUNC_CXX_EH = 0x800000,     // e4
};
struct tagFUNC {
    char field_0[8];
    BlockList *blocks;          // 08
    char field_c[0x48 - 0xc];
    int firstLine;              // 48
    char field_4c[0xe4 - 0x4c];
    unsigned flags;             // e4
    unsigned flags2;            // e8
};

struct CompilandInfo {
    char field_0[0x388];
    unsigned char flags;        // 388
};
// The thread's compiler state from offset 8 of its block on; the comments give the offsets in the block.
struct ThreadState {
    char field_8[0x850 - 8];
    CompilandInfo *compiland;   // 850
    char field_854[0xdb10 - 0x854];
    CallList *calls;            // db10
    char field_db14[0xdb24 - 0xdb14];
    _eh_try_info *currentTry;   // db24
    char field_db28[4];
    int stateCount;             // db2c
    char field_db30[4];
    _eh_info *shared;           // db34
    FRESH_READ(StatePointer, shared)
    char field_db38[4];
    _eh_info *states;           // db3c
    _eh_info *current;          // db40
    char field_db44[0xdcb0 - 0xdb44];
    int sourceLine;             // dcb0
    char field_dcb4[0xdcbc - 0xdcb4];
    int line;                   // dcbc
    char field_dcc0[0xdcf4 - 0xdcc0];
    int optimizing;             // dcf4
    char field_dcf8[0xdd00 - 0xdcf8];
    int field_dd00;             // dd00
    char field_dd04[0x123f4 - 0xdd04];
    int wvm;                    // 123f4
};
extern __declspec(thread) ThreadState tls_8;
extern __declspec(thread) int tls_123f4;    // the same as ThreadState::wvm

static __forceinline ThreadState *GetThreadState()
{
    ThreadState *state = &tls_8;
    __assume(state != 0);
    return state;
}

extern AccessControlled<int, ValidateNoWorkerWrite> FWvmSafe;
extern AccessControlled<tagCALLGRAPHNODE *, ValidateNoWorkerWrite> CGnodes;

char *getmem(unsigned, unsigned);
void EhInitEhCodegen(tagFUNC *);
void SduHoistTuple(Tuple *);
Tuple *SduMoveExpr(Tuple *);
int NumOPPUSHSTATE(Tuple *, int, int);
int NumOPPOPSTATE(Tuple *, int, int);
int NumOPDTORACTION(Tuple *, int, int);
void NumOPCATCH(Tuple *);
void NumOPEHTRY(Tuple *, tagFUNC *);
void NumOPEHENDTRY(Tuple *, tagFUNC *);
Tuple *EhgUpdateEhState(int, int, _eh_info *, Tuple *);
void MscSetSkipLinenumber(tagFUNC *);
void EhInsertCatchRetState(Tuple *);
_eh_try_info *ehtry_pop();
_eh_info *ehstate_pop();
_eh_info *new_ehinfo(unsigned, unsigned, unsigned);
void ehstate_push(_eh_info *);
void ComEhPostprocess(tagFUNC *);

static __forceinline int KindMask(const Tuple *t, int kinds)
{
    int mask = (1 << t->kind) & kinds;
    if (!mask)
        return 0;
    return mask;
}

static __forceinline unsigned HasInfo(const tagSYMBOL *symbol)
{
    unsigned value = symbol->hasInfo;
    __assume(value < 2);
    return value;
}

static __forceinline unsigned IsFunctionPointer(const tagSYMBOL *symbol)
{
    unsigned value = symbol->isFunctionPointer;
    __assume(value < 2);
    return value;
}

static __forceinline unsigned char IsDeterministic(const BottomUpInformation *info)
{
    unsigned char value = info->deterministic;
    __assume(value < 2);
    return value;
}

static __forceinline Tuple *MakeHandlerBranch(Tuple *label, Tuple::Insert insert, Tuple *where)
{
    return Tuple::MakeBranch(0x54d, 0, label, 0, 0, insert, where);
}

// Can the function that `callee` names be told not to throw?
static __forceinline bool CannotThrow(const tagSYMBOL *callee, const ThreadState *state)
{
    if (callee->flags & SYMBOL_NOTHROW)
        return true;
    if (callee->storage != 4 || !HasInfo(callee))
        return false;
    FunctionInfo *info = callee->info;
    if (!CGnodes.value || state->field_dd00)
        return false;
    return BottomUpInformation::IsReadDeterministic(info->symbol) && IsDeterministic(&info->bottomUp);
}

static __forceinline tagSYMBOL *CalledFunction(const Tuple *callee)
{
    if (callee->kind == 4)
        return callee->symbol;
    if (!KindMask(callee, 0x1e))
        return 0;
    tagSYMBOL *function = callee->sym->value->function;
    if (!function || !IsFunctionPointer(function))
        return 0;
    return function;
}

static __forceinline bool IsNoThrow(const Tuple *t)
{
    tagSYMBOL *function = t->function;
    if (function->flags & SYMBOL_NOTHROW)
        return true;
    if (function->storage != 4 || !HasInfo(function))
        return false;
    BottomUpInformation *info = &function->info->bottomUp;
    __assume(info != 0);
    return info->get_ipIsNoThrow();
}

static __forceinline bool HasUsedResult(const Tuple *t)
{
    return t->dst && KindMask(t->dst, 6) && t->dst->sym->def;
}

// A function of its own keeps the test at the top of the loops that use it.
static __forceinline bool IsBefore(const Tuple *t, const Tuple *label)
{
    if (t == label->next)
        return false;
    return true;
}

// Marks the results between `t` and `label` as live on the exceptional path.
static __forceinline void MarkResults(Tuple *t, Tuple *label)
{
    while (IsBefore(t, label)) {
        if (t->flags & 1) {
            for (Tuple *dst = t->dst; dst; dst = dst->next)
                if (!KindMask(dst, 6) || dst->sym->kind != 3)
                    dst->operandFlags |= 0x2000;
        }
        t = t->next;
    }
}

// Puts a call into the list of the innermost state that has a handler, or into the function's own list.
static __forceinline void RecordCall(Tuple *t, ThreadState *state, int pushes)
{
    _eh_info *info;
    for (info = state->current; info; info = info->outer)
        if (info->handler)
            break;
    if (!info && pushes)
        info = state->shared;
    CallList *entry = (CallList *)getmem(0, sizeof(CallList));
    entry->call = t;
    if (info) {
        entry->next = info->calls;
        info->calls = entry;
    } else {
        entry->next = state->calls;
        state->calls = entry;
    }
}

static __forceinline bool IsWvmCompiland(const ThreadState *state)
{
    return state->wvm && !(state->compiland->flags & 4);
}

// @ 0x1010a020 open 88% regalloc: with shrinkwrap off, dead arguments (Tuple::Remove 1, NumOPPUSHSTATE 2) and the block order forced, all 191 blocks stand in the original's order, the cold ones too; the original keeps t in edi, next in esi and the thread state in ebx, ours in ebx, memory and edi; single reg, spill and prio lines on the named variables gave little
void EhStateNumbering(tagFUNC *func)
{
    ThreadState *state;
    int pushes = 0;
    volatile int tries = 0;     // only counted, never read
    int catches = 0;
    int unwinds = 0;
    int moveCalls = 0;
    int stateChanges = 0;
    int noThrowDepth = 0;
    _eh_try_info *current;

    EhInitEhCodegen(func);
    if (!(func->flags & (FUNC_CXX_EH | FUNC_ASYNC)))
        return;
    for (Tuple *p = func->blocks->first->first; p; p = p->next)
        if (p->opcode == 0x590)
            p->mark = 0;

    state = GetThreadState();
    state->currentTry = 0;
    state->calls = 0;
    Tuple *end = func->blocks->last->last;
    Tuple *next;
    for (Tuple *t = func->blocks->first->first->next; t != end; t = next) {
        // Set again here, or c2 folds the pointer into every address.
        state = GetThreadState();
        state->line = t->line;
        next = t->next;
        if (t->line)
            state->sourceLine = t->line + func->firstLine;
        switch (t->opcode) {
        case 0x590:
            t->mark = 1;
            t->label->state = state->current ? state->current->state : -1;
            break;

        case 0x547: {
            Tuple *target = t->src;
            unsigned char mark = Read_mark(target->symbol->label);
            if (mark) {
                if (!state->currentTry)
                    break;
                if ((catches || unwinds) && IsWvmCompiland(state)) {
                    Tuple *leave;
                    for (leave = t; leave; leave = leave->prev)
                        if (leave->opcode == 0x57e || leave->opcode == 0x586 || leave->opcode == 0x58b)
                            break;
                    Tuple *handler;
                    if (leave->opcode == 0x57e)
                        handler = leave->except->handlerTry->field_18;
                    else
                        handler = leave->except->leave->target;
                    MakeHandlerBranch(handler, Tuple::InsertAfter, leave);
                }
            } else {
                current = state->currentTry;
                if ((func->flags & FUNC_NOTHROW_CALLS) || !current || target->get_symbol()->state == current->number)
                    break;
            }
        }
            // fall through
        case 0x54e: {
            bool record;
            current = state->currentTry;
            if (!(func->flags & FUNC_NOTHROW_CALLS) && current) {
                for (_catch_info *c = current->first; c; c = c->next)
                    MakeHandlerBranch(c->label->label, Tuple::InsertBefore, t);
                if (current->finally)
                    MakeHandlerBranch(current->finally->label->label, Tuple::InsertBefore, t);
            }
            if ((func->flags & FUNC_NOTHROW_CALLS) || !state->optimizing || FWvmSafe.value || t->opcode != 0x54e)
                break;
            for (_eh_info *info = state->current; info; info = info->outer)
                info->flags |= 0x1000;
            record = true;
            // The original goes on in the middle of the next case.
            if (false) {
        case 0x545:
                if (!(func->flags & FUNC_NOTHROW_CALLS))
                    break;
                tagSYMBOL *function = CalledFunction(t->src);
                if (function && CannotThrow(function, state))
                    break;
                if (!Tuple::QueryCallSideEffect(t))
                    break;
                record = state->optimizing && !FWvmSafe.value;
            }
            if (record)
                RecordCall(t, state, pushes);
            if (Read_kind(t) != 0xe)
                break;
            current = state->currentTry;
            if (!current)
                break;
            if (Read_kind(t) != 0x11 && HasUsedResult(t))
                SduHoistTuple(t);
            for (_eh_try_info *e = current; e; e = e->outer) {
                if (noThrowDepth > 0)
                    break;
                for (_catch_info *c = e->first; c; c = c->next) {
                    if (c->field_9)
                        continue;
                    MakeHandlerBranch(c->label->label, Tuple::InsertAfter, t);
                    moveCalls = 1;
                }
            }
            break;
        }

        case 0x579:
            if (t->src && NumOPPUSHSTATE(t, 1, 0))
                pushes++;
            break;
        case 0x528:
            pushes--;
            break;
        case 0x57a:
            NumOPPOPSTATE(t, 1, 0);
            break;
        case 0x57b: {
            Tuple *before = t->prev;
            NumOPDTORACTION(t, 1, 0);
            next = before->next;
            break;
        }
        case 0x57c:
            state->current = t->except->info;
            Tuple::Remove(t, 0);
            break;
        case 0x581:
            if (t->except->handler)
                state->current = t->except->state;
            break;
        case 0x582:
            stateChanges = 1;
            break;
        case 0x592:
            if (state->get_shared() && (func->flags2 & 0x200000)) {
                EhgUpdateEhState(Read_shared(state)->state, Read_shared(state)->previousState, state->shared, t);
            }
            break;
        case 0x5a3:
            if (IsNoThrow(t))
                noThrowDepth++;
            break;
        case 0x5a4:
            if (IsNoThrow(t))
                noThrowDepth--;
            break;

        case 0x57d:
            tries++;
            current = t->except->tryInfo;
            current->outer = state->currentTry;
            state->currentTry = current;
            NumOPEHTRY(t, func);
            if (func->flags & FUNC_NOTHROW_CALLS)
                break;
            for (_catch_info *c = current->first; c; c = c->next)
                MakeHandlerBranch(c->label->label, Tuple::InsertAfter, t);
            if (IsWvmCompiland(state))
                MakeHandlerBranch(current->end, Tuple::InsertAfter, Tuple::FindNextOpcode(t, 0x581));
            if (current->finally) {
                MakeHandlerBranch(current->finally->label->label, Tuple::InsertAfter, t);
                MarkResults(t, current->finally->label->label);
            }
            if ((func->flags2 & 2) || ((func->flags & FUNC_CXX_EH) && state->wvm)) {
                tagSYMBOL *label = current->first ? current->first->label : current->finally->label;
                MarkResults(t, label->label);
            } else {
                MarkResults(t, current->first->label->label);
            }
            break;

        case 0x57e:
            if (state->wvm)
                catches++;
            if (!(func->flags & FUNC_NOTHROW_CALLS) && t->except->handler == t->except->tryInfo->first) {
                Tuple *before = Tuple::FindPrevInstr(t);
                for (_catch_info *c = current->first; c; c = c->next)
                    MakeHandlerBranch(c->label->label, Tuple::InsertBefore, before);
            }
            if (current == t->except->tryInfo) {
                ehtry_pop();
                current = state->currentTry;
            }
            NumOPCATCH(t);
            break;
        case 0x589:
            catches--;
            break;
        case 0x57f:
            tries--;
            NumOPEHENDTRY(t, func);
            if (state->wvm) {
                Tuple::Unlink(t);
                Tuple::InsertBefore(t->except->tryInfo->start, t);
            }
            break;
        case 0x548:
            if (state->wvm)
                break;
            MscSetSkipLinenumber(func);
            EhInsertCatchRetState(t);
            break;

        case 0x586:
        case 0x58b:
            unwinds++;
            ehtry_pop();
            current = state->currentTry;
            ehstate_pop();
            t->except->tryInfo->catchState = state->stateCount - 1;
            ehstate_push(new_ehinfo(6, 0, 0));
            t->except->info = state->current;
            break;
        case 0x587:
        case 0x58c:
            unwinds--;
            break;
        }
    }

    if (stateChanges) {
        end = func->blocks->last->last;
        for (Tuple *t = func->blocks->first->first->next; t != end; t = next) {
            next = t->next;
            if (t->opcode == 0x582) {
                EhgUpdateEhState(t->src->symbol->state, t->except->info->state, 0, t);
                Tuple::Remove(t, 0);
            }
        }
    }
    for (_eh_info *info = state->states; info; info = info->next)
        if (info->kind != 6 && info->kind != 7 && info->handler)
            info->handler->flags &= ~0x100000;

    if (moveCalls) {
        for (Tuple *t = func->blocks->first->first; t; t = t->next) {
            if (!(t->flags & 1) || HasUsedResult(t))
                continue;
            switch (t->opcode) {
            case 0x528:
                if (KindMask(t->src, 6)) {
                    tagSYM *sym = t->src->sym;
                    if (sym->get_def())
                        SduMoveExpr(sym->get_def());
                }
                break;
            case 0x546:
                SduMoveExpr(t->src->next->sym->def);
                break;
            default:
                SduMoveExpr(t);
                break;
            }
        }
    }
    if ((func->flags2 & 2) || ((func->flags & FUNC_CXX_EH) && tls_123f4))
        ComEhPostprocess(func);
}
