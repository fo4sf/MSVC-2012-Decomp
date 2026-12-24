// canon_OPPUSHSTATE (ehexcept.obj): expands an OPPUSHSTATE tuple. The tuples of the state's unwind action become a
// funclet of their own, and the state record that names it goes on the state stack.
#include "accessors.h"

class Tuple;
struct tagSYM;
struct tagSYMTAB;
struct tagFUNC;

class ValidateNoWorkerWrite;
class NoValidation;
template<class T, class V> class AccessControlled {
public:
    T value;
};

#pragma pack(push, 1)
struct SymbolInfo {
    char field_0[4];
    char *name;                 // 04
    char field_8[0x35 - 8];
    unsigned char storage;      // 35
    char field_36[0x47 - 0x36];
    unsigned short flags;       // 47
};
struct tagSYMBOL {
    char field_0[4];
    char *name;                 // 04
    int field_8;
    tagSYMBOL *parent;          // 0c
    char field_10[0x3b - 0x10];
    unsigned field_3b_0 : 15;   // 3b
    unsigned alwaysInline : 1;
    unsigned field_3b_16 : 16;
    char field_3f[0xae - 0x3f];
    unsigned field_ae;          // ae
};
#pragma pack(pop)
struct SymUses {
    char field_0[4];
    void *others;               // 04
};
struct tagSYM {
    char field_0[4];
    char *name;                 // 04
    char field_8[2];
    unsigned char field_a;
    unsigned char field_b;
    SymUses *uses;              // 0c
    char field_10[8];
    Tuple *def;                 // 18
};

enum tagMEMPOOL { POOL_FUNCTION = 0 };

class TupleType {
public:
    unsigned bits;
    TupleType() : bits(0) {}
    TupleType(const TupleType &other) : bits(other.bits) {}
};

struct ExceptData;

class Tuple {
public:
    void *vtable;
    Tuple *next;                // 04
    unsigned long opcode;       // 08
    unsigned char kind;         // 0c
    unsigned char flags;        // 0d
    unsigned char field_e;
    unsigned char condition;
    TupleType type;             // 10
    int field_14;
    union { Tuple *prev; Tuple *def; };     // 18
    int field_1c;
    unsigned short line;        // 20
    unsigned short field_22;
    tagSYM *sym;                // 24
    int field_28;
    SymbolInfo *label;          // 2c
    Tuple *src;                 // 30
    Tuple *dst;                 // 34
    int field_38;
    ExceptData *except;         // 3c

    typedef void (__fastcall *Insert)(Tuple *, Tuple *);
    static Tuple *CopyUniqueList(Tuple *, Tuple **);
    static Tuple *MakeExcept(unsigned long, TupleType);
    static void InsertListAfter(Tuple *, Tuple *, Tuple *);
    static Tuple *MakeLabel(tagSYMBOL *);
    static int QueryCallSideEffect(Tuple *);
    static tagSYMBOL *GetCallFeSym(Tuple *);
    static void Remove(Tuple *, int);
    static Tuple *MakeSym(unsigned long, TupleType, tagSYM *);
    static Tuple *MakeIntConst(TupleType, __int64);
    static Tuple *MakeTmpBinary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeUnary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static void InsertBefore(Tuple *, Tuple *);
    static void InsertAfter(Tuple *, Tuple *);
    static Tuple *MakeTmpCompare(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeBranch(unsigned long, unsigned char, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeBinary(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static void FreeList(Tuple *);
    static Tuple *Copy(Tuple *, tagMEMPOOL);
    static Tuple *MakeCodeAddr(unsigned long, tagSYMBOL *);
    static Tuple *ReplaceSrc(Tuple *, Tuple *, Tuple *);
    static Tuple *MakeTmpUnary(unsigned long, TupleType, Tuple *, Insert, Tuple *);
    static Tuple *InsertBeforeSrc(Tuple *, Tuple *, Tuple *);
    static Tuple *FindUse(Tuple *, Tuple **);
    static void RemoveDst(Tuple *, Tuple *);
};

struct tagBLOCK {
    char field_0[0x1c];
    Tuple *first;               // 1c
    Tuple *last;                // 20
};
struct BlockList {
    tagBLOCK *first, *last;
};
struct tagFUNC {
    tagSYMBOL *symbol;          // 00
    int field_4;
    BlockList *blocks;          // 08
    char field_c[0x18 - 0xc];
    tagSYMTAB *symtab;          // 18
    char field_1c[0x64 - 0x1c];
    unsigned refs;              // 64
};
struct _eh_info {
    _eh_info *hashNext, *next, *stackNext, *original;
    unsigned kindFlags;         // 10
    int state, previousState;
    Tuple *tuples;              // 1c
    SymbolInfo *label;          // 20
    unsigned flag;              // 24: the bit in flagSymbol that says the state is active
    tagSYM *flagSymbol;         // 28
    int field_2c, field_30;
    tagFUNC *handler;           // 34
};
struct ExceptData {
    Tuple *tuples;              // 00
    _eh_info *info;             // 04
    unsigned flags;             // 08
};
enum {
    EXCEPT_KIND = 7,
    EXCEPT_DISCARD = 0x10,
    EXCEPT_FLAG = 0x40,         // the state is entered conditionally
    EXCEPT_SEPARATOR = 0x100,
};

struct ThreadState {
    char field_0[0xdb34];
    _eh_info *shared;           // db34: the state of kind 4 that later ones share
    char field_db38[0xdb44 - 0xdb38];
    int dtorCount;              // db44
    int funcletCount;           // db48
    char field_db4c[0xdcbc - 0xdb4c];
    int line;                   // dcbc
    char field_dcc0[0xdccc - 0xdcc0];
    tagFUNC *func;              // dccc
    char field_dcd0[0xdcf4 - 0xdcd0];
    int optimizing;             // dcf4
    char field_dcf8[0x1073c - 0xdcf8];
    int probing;                // 1073c
    char field_10740[0x123f4 - 0x10740];
    int wvm;                    // 123f4
};
extern __declspec(thread) ThreadState tls_0;

extern AccessControlled<int, ValidateNoWorkerWrite> NoCodeGenPass;
extern AccessControlled<int, ValidateNoWorkerWrite> FWvmSafe;
extern AccessControlled<tagSYMBOL *, NoValidation> WvmSsrCallUnwindDtor;
extern AccessControlled<tagSYMBOL *, NoValidation> WvmSsrCallUnwindDelDtor;
extern AccessControlled<tagSYMBOL *, NoValidation> WvmSsrCallUnwindVecDtor;
extern TupleType g_103fa54c;

char *getmem(unsigned, unsigned);
tagSYMBOL *newlabel();
_eh_info *new_ehinfo(unsigned, unsigned, unsigned);
void ehstate_push(_eh_info *);
char *RgnMakeScopedName(const char *, const char *, int);
tagSYMBOL *RgnMakeFuncletEntry(char *, tagSYMBOL *, int);
tagSYMBOL *symadd(tagSYMBOL *, int);
tagFUNC *EhMakeFunclet(tagSYMBOL *, tagSYMTAB *);
void EhRemoveTuples(tagFUNC *, unsigned long);
bool SSSetEEAlwaysPartialInline(tagSYMBOL *, bool);
void SduRemoveTuple(Tuple *);
void SduHoistTuple(Tuple *);
unsigned long MapOpcode(unsigned long);
char *cxx_undname_aux(char *, int, int);

extern "C" {
int __cdecl memcmp(const void *, const void *, unsigned);
unsigned __cdecl strlen(const char *);
__declspec(dllimport) char *__cdecl strstr(const char *, const char *);
__declspec(dllimport) int __cdecl sprintf_s(char *, unsigned, const char *, ...);
}
#pragma intrinsic(strlen)
#pragma function(memcmp)

// The original loads these fields again for every use; reading them through volatile gives that.
#define FRESH_READ(field) \
    template<class T> static __forceinline auto Read_##field(T *p) -> decltype(p->field) \
    { \
        return *(const volatile decltype(p->field) *)&p->field; \
    }
FRESH_READ(next)
FRESH_READ(value)
FRESH_READ(func)
CHECKED_READ(flags)
FRESH_READ(sym)
FRESH_READ(def)

static __forceinline unsigned char KindOf(const Tuple *t)
{
    unsigned char kind = t->kind;
    __assume(kind < 32);
    return kind;
}

static __forceinline bool Is(const Tuple *t, unsigned char kind)
{
    unsigned char k = *(const volatile unsigned char *)&t->kind;
    return k == kind;
}

static __forceinline unsigned IsAlwaysInline(const tagSYMBOL *sym)
{
    unsigned value = sym->alwaysInline;
    __assume(value < 2);
    return value;
}

static __forceinline int IsSymbolOperand(const Tuple *t)
{
    int mask = (1 << t->kind) & 6;
    if (!mask)
        return 0;
    return mask;
}

static __forceinline _eh_info *SharedState()
{
    return *(_eh_info *const volatile *)&tls_0.shared;
}

// Makes the call in the unwind action `list` go through the runtime's helper for destructors, when it calls a
// destructor and nothing else.
static __forceinline void CallThroughHelper(Tuple *list)
{
    Tuple *next;
    for (Tuple *call = list; call; call = next) {
        next = call->next;
        if (call->kind != 0xe)
            continue;
        Tuple *callee = call->src;
        if (Read_next(callee)) {
            if (callee->next->flags & 0x80)
                return;
            if (callee->next && IsSymbolOperand(callee)) {
                tagSYM *sym = Read_sym(callee);
                if (Read_def(sym)) {
                    if (Read_def(sym)->flags & 0x80)
                        return;
                    if (Read_def(Read_sym(callee))->src->flags & 0x80)
                        return;
                }
            }
        }
        Tuple *target = Tuple::Copy(callee, POOL_FUNCTION);
        char *name = cxx_undname_aux(callee->sym->name, 0, 1);
        if (memcmp(name, "operator delete", 0x10) == 0)
            return;
        if (memcmp(name, "operator delete[]", 0x12) == 0)
            return;
        Tuple *object = call->src->next;
        Tuple *helper;
        if (Read_next(object)) {
            Tuple *first = Read_next(object);
            if (!Read_next(first))
                return;
            Tuple *second = Read_next(first);
            if (!Read_next(second) || Read_next(Read_next(second)))
                return;
            helper = Tuple::MakeCodeAddr(0x505, Read_value(&WvmSsrCallUnwindVecDtor));
        } else if (!strstr(name, "::operator delete")) {
            helper = Tuple::MakeCodeAddr(0x505, Read_value(&WvmSsrCallUnwindDtor));
        } else {
            helper = Tuple::MakeCodeAddr(0x505, Read_value(&WvmSsrCallUnwindDelDtor));
        }
        Tuple::ReplaceSrc(call, callee, helper);
        Tuple *address = Tuple::MakeTmpUnary(0x50d, target->type, target, Tuple::InsertBefore, call);
        Tuple::InsertBeforeSrc(call, call->src->next, address->dst);
        return;
    }
}

// @ 0x100bd110 open 86% layout: with frame align on, dead arguments (EhRemoveTuples and Tuple::Remove 1, RgnMakeFuncletEntry 2), nine reg lines, the constant 0 spilled and the block order forced, all 88 blocks match but for 12 instructions: a 0 kept in edx for three compares, a 1 pushed through ecx not eax, and the 0x505 of MakeCodeAddr loaded before the strstr test
int canon_OPPUSHSTATE(tagFUNC *func, Tuple *t, int unshared)
{
    Tuple *list = t->except->tuples;
    t->except->tuples = 0;
    unsigned kind = Read_flags(t->except) & EXCEPT_KIND;
    int conditional;
    if (list) {
        for (Tuple *p = list; p; p = p->next)
            p->line = 0;
        for (Tuple *p = list; p; p = p->next) {
            if (p->kind != 0xe)
                continue;
            if (NoCodeGenPass.value) {
                tagSYMBOL *callee = Tuple::GetCallFeSym(p);
                if (callee && IsAlwaysInline(callee))
                    SSSetEEAlwaysPartialInline(callee, false);
            }
            if (tls_0.optimizing && !FWvmSafe.value && !(NoCodeGenPass.value && tls_0.probing) && kind != 2 &&
                !Tuple::QueryCallSideEffect(p))
                t->except->flags |= EXCEPT_DISCARD;
        }
    }

    int discard = Read_flags(t->except) & EXCEPT_DISCARD;
    conditional = (kind == 4 && !discard) || (Read_flags(t->except) & EXCEPT_FLAG);

    if (Read_flags(t->except) & EXCEPT_SEPARATOR) {
        ehstate_push(new_ehinfo(7, 0, 0));
        Tuple::Remove(t, 0);
        return tls_0.wvm == 0;
    }

    _eh_info *info;
    if (discard) {
        switch (kind) {
        case 2:
        case 4:
            Tuple::FreeList(list);
            break;
        default:
            info = new_ehinfo(kind, conditional, 1);
            info->tuples = list;
            ehstate_push(info);
            if (conditional) {
                Tuple *flags = Tuple::MakeSym(0x4fc, g_103fa54c, info->flagSymbol);
                Tuple::MakeBinary(0x532, g_103fa54c, flags, flags, Tuple::MakeIntConst(g_103fa54c, info->flag),
                                  Tuple::InsertBefore, t);
            }
            break;
        }
        Tuple *result = t->dst;
        if (result && Is(result, 2) && !result->sym->uses->others && !Tuple::FindUse(t, 0))
            Tuple::RemoveDst(t, result);
        if (tls_0.probing && !(func->symbol->field_ae & 0x800))
            t->opcode = MapOpcode(0x4f6);
        else
            SduRemoveTuple(t);
        return 0;
    }

    if (kind == 4 && SharedState()) {
        info = SharedState();
        info->handler->refs++;
        t->except->tuples = 0;
    } else {
        if (kind != 4) {
            info = new_ehinfo(kind, conditional, discard);
            if (kind != 2) {
                ehstate_push(info);
                info->tuples = list;
            }
        }
        Tuple *copy = Tuple::CopyUniqueList(list, 0);
        Tuple *last = 0;
        for (Tuple *p = copy; p; p = p->next)
            last = p;
        if (tls_0.wvm)
            CallThroughHelper(copy);

        Tuple *end = Tuple::MakeExcept(0x580, g_103fa54c);
        Tuple::InsertListAfter(last, end, 0);
        Tuple *entry = Tuple::MakeLabel(newlabel());
        entry->label->storage = 0x54;
        entry->label->flags |= 1;
        Tuple::InsertListAfter(entry, copy, 0);

        unsigned size = strlen(tls_0.func->symbol->name) + 0x1d;
        char *name = getmem(4, size);
        sprintf_s(name, size, "__unwindfunclet$%s$%d", tls_0.func->symbol->name, tls_0.funcletCount++);
        entry->label->name = name;
        name = RgnMakeScopedName(tls_0.func->symbol->name, "dtor", tls_0.dtorCount++);
        tagSYMBOL *symbol = symadd(RgnMakeFuncletEntry(name, Read_func(&tls_0)->symbol->parent, 0), 0);
        tagFUNC *funclet = EhMakeFunclet(symbol, Read_func(&tls_0)->symtab);
        Tuple::InsertListAfter(funclet->blocks->first->first, entry, 0);
        EhRemoveTuples(funclet, 0);

        if (conditional) {
            tls_0.line = 0;
            if (kind == 4) {
                info = new_ehinfo(4, 1, 0);
                if (!unshared)
                    tls_0.shared = info;
            }
            // The funclet begins with: if (flags & bit) { flags &= ~bit; the action }
            Tuple *skip = Tuple::MakeLabel(newlabel());
            Tuple::InsertBefore(end, skip);
            Tuple *test = Tuple::MakeTmpBinary(0x531, g_103fa54c,
                                               Tuple::MakeSym(0x4fc, g_103fa54c, info->flagSymbol),
                                               Tuple::MakeIntConst(g_103fa54c, info->flag),
                                               Tuple::InsertBefore, copy);
            Tuple::MakeTmpCompare(0x53d, g_103fa54c, test->dst, Tuple::MakeIntConst(g_103fa54c, 0),
                                  Tuple::InsertAfter, test);
            Tuple *compare = test->next;
            Tuple *branch = Tuple::MakeBranch(0x546, 1, skip, compare->dst, compare, Tuple::InsertAfter, compare);
            Tuple::MakeBinary(0x531, g_103fa54c, Tuple::MakeSym(0x4fc, g_103fa54c, info->flagSymbol),
                              Tuple::MakeSym(0x4fc, g_103fa54c, info->flagSymbol),
                              Tuple::MakeIntConst(g_103fa54c, ~(__int64)info->flag), Tuple::InsertAfter, branch);
        }

        list = 0;
        info->label = entry->label;
        Tuple *stop = funclet->blocks->last->last;
        for (Tuple *p = funclet->blocks->first->first; p != stop; p = p->next)
            p->line = 0;
        info->handler = funclet;
        funclet->refs = 1;
    }

    if (conditional) {
        Tuple *flags = Tuple::MakeSym(0x4fc, g_103fa54c, info->flagSymbol);
        Tuple *set = Tuple::MakeTmpBinary(0x532, g_103fa54c, flags, Tuple::MakeIntConst(g_103fa54c, info->flag),
                                          Tuple::InsertAfter, t);
        Tuple::MakeUnary(0x510, g_103fa54c, flags, set->dst, Tuple::InsertAfter, set);
        if (kind == 4 && !unshared)
            flags->sym->field_a |= 4;
    }
    if (list)
        Tuple::FreeList(list);
    t->except->info = info;
    if (t->dst && IsSymbolOperand(t->dst) && t->dst->sym->def)
        SduHoistTuple(t);
    return 1;
}
