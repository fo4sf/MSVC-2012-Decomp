// GSOptCheckCallUseIsSafe (gs.obj): whether one use of a call argument is a safe address expression.
#include "tuple.h"
#include "accessors.h"

CHECKED_READ(sym)
CHECKED_READ(definition)
CHECKED_READ(src)
CHECKED_READ(info)

struct tagBV;
struct tagPARAMPTRGSINFO {
    unsigned short index : 5;       // 0x00
    unsigned short countArg : 5;    //       which argument counts the elements, 0 for none
    unsigned short scale : 6;
    unsigned short offset;          // 0x02
};
class BottomUpInformation {
public:
    tagPARAMPTRGSINFO *get_ipParamPtrGSInfo();
    tagBV *get_ipReturnedParamsBv();
};
struct FunctionInfo {
    char field_0[0x50];
    BottomUpInformation bottomUp;
};
#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[0x3b];
    unsigned field_3b_0 : 10;       // 0x3b
    unsigned field_3b_10 : 1;
    unsigned field_3b_11 : 4;
    unsigned field_3b_15 : 1;
    unsigned field_3b_16 : 16;
    char field_3f[0x19];
    FunctionInfo *info;             // 0x58
};
#pragma pack(pop)
struct tagSYM {
    char field_0[0x18];
    Tuple *definition;              // 0x18
};

struct tagCALLGRAPHNODE;
class ValidateNoWorkerWrite {};
template <class T, class Policy> class AccessControlled {
public:
    T value;
};
extern AccessControlled<tagCALLGRAPHNODE *, ValidateNoWorkerWrite> CGnodes;
extern __declspec(thread) char tls_8[];

// The thread's state, reached through its address so the base stays in a register of its own
// (docs/codegen.md, "Thread-local state").
static __forceinline int &ThreadState_dd00()
{
    char *state = tls_8;
    __assume(state != 0);
    return *(int *)(state + 0xdcf8);
}

tagPARAMPTRGSINFO *__fastcall GSOptGetCallArgumentInfo(tagSYMBOL *sym, int index);
int __fastcall GSOptCheckUseIsSafe(Tuple *t, Tuple *use, tagSYM **pbase, unsigned __int64 *poffset,
                                   unsigned __int64 *pscale, int *pflag);
int __fastcall GSOptCheckOffsetAndScale(Tuple *t, tagSYM **pbase, unsigned __int64 *poffset,
                                        unsigned __int64 *pscale);
unsigned char __fastcall SbvTestBit(tagBV *bv, unsigned long bit);

// The assertion after the read keeps the shift and the mask (docs/codegen.md, "Reading fields").
static __forceinline unsigned Bit10(tagSYMBOL *s) { unsigned v = s->field_3b_10; __assume(s != 0); return v; }
static __forceinline unsigned Bit15(tagSYMBOL *s) { unsigned v = s->field_3b_15; __assume(s != 0); return v; }

static __forceinline int IsSymLeaf(Tuple *t)
{
    int mask = (1 << t->kind) & 6;
    if (!mask)
        return 0;
    return mask;
}

// An argument whose definition is an OPARG or an OPSTARG (0x50d, 0x524).
static __forceinline int IsArgument(Tuple *t)
{
    if (!IsSymLeaf(t))
        return 0;
    if (!Read_definition(Read_sym(t)))
        return 0;
    Tuple *def = Read_definition(Read_sym(t));
    if (def->opcode == 0x50d)
        return 1;
    if (def->opcode == 0x524)
        return 1;
    return 0;
}

// @ 0x1009a610 forced 0,1,2,3,4,5,6,7,8,9,14,15,16,17,18,19,26,27,28,45,48,49,50,52,53,54,56,58,57,10,11,13,20,21,22,23,24,25,55,12~,29,30,31,32,33,35,36,37,38,39,40,41,42,44,43,51/34,46,47
int __fastcall GSOptCheckCallUseIsSafe(Tuple *call, Tuple *use, tagSYM **pbase,
                                       unsigned __int64 *poffsetArg,
                                       unsigned __int64 *pscaleArg, int *pflag)
{
    // The two results never overlap: the original drops a store that only holds then.
    unsigned __int64 *__restrict poffset = poffsetArg;
    unsigned __int64 *__restrict pscale = pscaleArg;
    tagSYMBOL *sym = Tuple::GetCallFeSym(call);
    tagSYM *base = 0;
    unsigned __int64 offset = 0;
    unsigned __int64 scale = 1;

    if (!CGnodes.value || ThreadState_dd00())
        return 0;
    if (!sym)
        return 0;
    if (Bit10(sym))
        return 0;
    if (!Bit15(sym))
        return 0;
    if (!Read_info(sym)->bottomUp.get_ipParamPtrGSInfo())
        return 0;

    int index = 1;
    for (Tuple *t = call->src; t; t = t->next) {
        if (t == use)
            break;
        if (IsArgument(t))
            ++index;
    }

    tagPARAMPTRGSINFO *info = GSOptGetCallArgumentInfo(sym, index);
    if (!info)
        return 0;
    if (call->dst) {
        if (!Read_info(sym)->bottomUp.get_ipReturnedParamsBv() ||
            SbvTestBit(Read_info(sym)->bottomUp.get_ipReturnedParamsBv(), index - 1)) {
            tagPARAMPTRGSINFO *returned = GSOptGetCallArgumentInfo(sym, 0);
            if (!returned)
                return 0;
            if (returned->countArg)
                return 0;
            if (!IsSymLeaf(call->dst))
                return 0;
            if (!Read_definition(call->dst->sym))
                return 0;
            {
                // The block of its own lets resultUse share its stack slot.
                Tuple *resultUse;
                Tuple *user = Tuple::FindUse(call, &resultUse);
                if (!GSOptCheckUseIsSafe(user, resultUse, &base, &offset, &scale, pflag))
                    return 0;
            }
            offset += returned->offset;
        }
    }

    if (info->countArg) {
        Tuple *arg = call->src;
        int count;
        for (count = 0; count < info->countArg; ++count) {
            do {
                arg = arg->next;
            } while (!IsArgument(arg));
        }
        if (!GSOptCheckOffsetAndScale(Read_src(Read_definition(Read_sym(arg))), pbase, poffset, pscale))
            return 0;
        if (*pbase == 0 && base == 0) {
            *pscale *= info->scale;
            *poffset *= *pscale;
            *poffset += info->offset;
            *pscale = 1;
            unsigned __int64 size = offset * scale;
            if (size > *poffset)
                *poffset = size;
            return 1;
        }
    }

    if (base) {
        if (*pbase)
            return 0;
        *pbase = base;
    }
    *poffset += info->offset;
    *pscale *= info->scale;
    if (scale > *pscale)
        *pscale = scale;
    if (offset > *poffset)
        *poffset = offset;
    return 1;
}
