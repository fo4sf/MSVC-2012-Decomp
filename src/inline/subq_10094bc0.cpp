// ShouldInlineInlinee (inline.obj): whether a function that is ready to be put in place of a call may be.
#include "tuple.h"
#include "accessors.h"

struct tagMOD {
    char field_0[0x364];
    unsigned char field_364;        // 0x364
};

#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[8];
    tagMOD *module;                 // 0x08
    char field_c[0x20 - 0xc];
    unsigned flags;                 // 0x20
    char field_24[4];
    unsigned hash;                  // 0x28
    char field_2c[0x58 - 0x2c];
    void *summary;                  // 0x58
    unsigned inlineFlags;           // 0x5c: 0x2000 for a function that must be inlined
};
#pragma pack(pop)

struct tagSYM {
    char field_0[0x18];
    Tuple *definition;              // 0x18
};
CHECKED_READ(definition)

struct tagFUNC {
    tagSYMBOL *symbol;              // 0x00
    void *returnAddress;            // 0x04: set when the first argument points to the place for the result
    char field_8[0x20 - 8];
    unsigned pragmaState;           // 0x20: 0x200000 for global optimisation
    char field_24[0xe4 - 0x24];
    unsigned flags;                 // 0xe4
};

// The front end's symbols by hash.
struct SymbolMap {
    struct Entry {
        Entry *next;                // 0x00
        tagSYMBOL *symbol;          // 0x04
        char field_8[4];
        unsigned char isExpanding : 1;      // 0x0c
    };
    Entry *buckets[0x400];

    __forceinline int IsExpanding(tagSYMBOL *symbol)
    {
        Entry *entry = buckets[symbol->hash & 0x3ff];
        while (entry) {
            if (entry->symbol == symbol)
                break;
            entry = entry->next;
        }
        return entry ? entry->isExpanding : 0;
    }
};

// A warning named by a pragma or an option.
struct WarningList {
    WarningList *next;              // 0x00
    int field_4;
    int number;                     // 0x08: without the 4000
};

struct ThreadBlock {
    char field_0[0x848];
    tagMOD *module;                 // 0x848
};

extern __declspec(thread) ThreadBlock tls_8;
extern __declspec(thread) SymbolMap tls_858;
extern __declspec(thread) int tls_dcf4;             // whether global optimisation is on
extern __declspec(thread) int tls_ead8;             // the instructions of the function to be inlined
extern __declspec(thread) int tls_eadc;             // the instructions of the caller
extern __declspec(thread) WarningList *tls_eba8;    // the warnings asked for
extern __declspec(thread) int tls_1073c;            // 2 while the program is linked with a profile
class ValidateNoWorkerWrite;
template<class T, class V> class AccessControlled { public: T value; };
extern AccessControlled<int, ValidateNoWorkerWrite> NoCodeGenPass;

class BottomUpInformation {
public:
    static bool IsReadDeterministic(tagSYMBOL *symbol);
};

int InDPStubProcessing();
tagSYMBOL *GetCandidateEntry(Tuple *call);
bool SSGetEEAlwaysPartialInline(tagSYMBOL *symbol);
int InlAllocaRelatedChecks(tagFUNC *inlinee, tagSYMBOL *symbol, int hasAlloca, int inLoop, int flags);
int InlArgumentsTypeMatch(Tuple *actual, Tuple *formal);
int InlineeIsTooBig(tagFUNC *inlinee, Tuple *call, Tuple *entry);
int PogoShouldAbortInline(tagFUNC *inlinee);
void PogoInlineWarn(tagFUNC *func, Tuple *call, char *reason);
unsigned char FPMPrecisionsMatch(tagFUNC *func, tagFUNC *inlinee, Tuple *call);

enum { OP_ENTRY = 0x50d, OP_PARAMETER = 0x524 };

static __forceinline ThreadBlock *CurrentThread()
{
    ThreadBlock *thread = &tls_8;
    __assume(thread != 0);
    return thread;
}
static __forceinline unsigned short SizeOf(Tuple *t) { return (unsigned short)(t->type.bits & 0xfff); }
static __forceinline bool HasSize(Tuple *t, unsigned short size)
{
    __assume(t != 0);
    return size == SizeOf(t);
}
static __forceinline int IsSymbolReference(Tuple *t)
{
    int result = (1 << t->kind) & 6;
    __assume(t != 0);
    return result;
}
static __forceinline int OptimizesGlobally()
{
    int *flag = &tls_dcf4;
    __assume(flag != 0);
    return *flag;
}
static __forceinline bool IsParameter(Tuple *definition)
{
    return definition->opcode == OP_ENTRY || definition->opcode == OP_PARAMETER;
}
static __forceinline unsigned char Field364(tagMOD *module)
{
    unsigned char result = module->field_364;
    __assume(module != 0);
    return result;
}


static __forceinline unsigned char FloatingPointModelsMatch(tagFUNC *func, tagFUNC *inlinee, Tuple *call)
{
    if ((func->flags & 0x80) && (!inlinee->symbol || (inlinee->flags & 0x80)))
        return FPMPrecisionsMatch(func, inlinee, call);
    return 1;
}

// @ 0x10094bc0 forced 0,2,3,4,17,9,10,11,13,14,15,8,16,18,19,22,23,24,25,27,28,30,31,33,37,38,39,44,48,52,53,54,56,57,60,61,66,69,70,71,58,59,29,49,50,51,12~,26,34,35,68,5,6,7~,1,32,36/20,21,40,41,42,43,45,46,47,55,62,63,64,65,67; conv ?InlAllocaRelatedChecks@@YIHPAUtagFUNC@@PAUtagSYMBOL@@HHH@Z dead=0
int ShouldInlineInlinee(tagFUNC *inlinee, tagFUNC *func, Tuple *entry, Tuple *call, long *budget, int inLoop, int flags)
{
    if (InDPStubProcessing())
        return 1;
    tagSYMBOL *symbol = GetCandidateEntry(call);
    if (SSGetEEAlwaysPartialInline(inlinee->symbol))
        return 1;
    if (!InlAllocaRelatedChecks(inlinee, symbol, (inlinee->flags >> 12) & 1, inLoop, flags))
        return 0;

    Tuple *actual = call->src->next;
    Tuple *formal = entry->parameters;
    if (inlinee->returnAddress) {
        if (!actual || actual->type.BaseType() == 5 || !HasSize(actual, 8))
            return 0;
        actual = actual->next;
    }
    for (; actual; actual = actual->next) {
        if (IsSymbolReference(actual) && Read_definition(actual->sym) && IsParameter(Read_definition(actual->sym))) {
            if (!formal)
                return 0;
            if (!InlArgumentsTypeMatch(actual, formal))
                return 0;
            formal = formal->next;
        }
    }

    if (!(symbol->inlineFlags & 0x2000)) {
        if (func->symbol->flags & 0x10000000) {
            if (!(inlinee->symbol->flags & 0x10000000) && (inlinee->flags & 2))
                return 0;
        }
        if (tls_1073c != 2) {
            if (!tls_dcf4 || !symbol->summary ||
                (!BottomUpInformation::IsReadDeterministic(symbol) && !NoCodeGenPass.value) || tls_858.IsExpanding(symbol)) {
                if (InlineeIsTooBig(inlinee, call, entry)) {
                    *budget += tls_ead8;
                    tls_eadc -= tls_ead8;
                    return 0;
                }
            }
        }
        if (!OptimizesGlobally() && (inlinee->pragmaState & 0x200000)) {
            if (tls_1073c == 2)
                PogoInlineWarn(func, call, "Global opts on");
            return 0;
        }
        if (OptimizesGlobally() && !(inlinee->pragmaState & 0x200000)) {
            if (tls_1073c == 2)
                PogoInlineWarn(func, call, "Global opts off");
            return 0;
        }
        if (!FloatingPointModelsMatch(func, inlinee, call))
            return 0;
        if (tls_1073c && PogoShouldAbortInline(inlinee))
            return 0;
    }
    if (!(symbol->inlineFlags & 0x2000)) {
        for (WarningList *warning = tls_eba8; warning; warning = warning->next) {
            if (warning->number == 714) {
                if (tls_1073c == 2)
                    PogoInlineWarn(func, call, "will cause C4714");
                return 0;
            }
        }
    }
    if (Field364(symbol->module) && !CurrentThread()->module->field_364)
        return 0;
    return 1;
}
