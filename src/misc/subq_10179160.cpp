// MscWrnAvxSseMixing from misc.obj: warn when AVX and SSE instructions are mixed.
#include "tuple.h"

struct tagBLOCK {
    char pad_0[0x1c];
    Tuple *first;                                  // 0x1c
};

struct tagGRAPH {
    tagBLOCK *first;                               // 0x00
};

struct tagFUNC {
    char pad_0[8];
    tagGRAPH *graph;                               // 0x08
};

struct tagMOD {
    char field_0[0x364];
    unsigned char field_364;
};
struct ThreadState { char field_0[0x848]; tagMOD *module; };
extern __declspec(thread) ThreadState tls_8;

extern const __int64 Opcode_dope[];
extern const int Vex_Opcodes[];
extern TupleType g_103e8184, g_103e8188, g_103e818c;
void __fastcall MscEmitWarning(tagFUNC *f, Tuple *t, unsigned long code);

// Whether a type is one of the three 256-bit types.
static __forceinline bool Is256(const TupleType &type)
{
    return TupleType::EquivType(type, g_103e8184) || TupleType::EquivType(type, g_103e8188) ||
           TupleType::EquivType(type, g_103e818c);
}

static __forceinline bool Uses256(Tuple *t)
{
    int pass = 0;
    Tuple *leaf = t->dst;
    for (;;) {
        if (!leaf) {
            if (pass++)
                return false;
            leaf = t->src;
            if (!leaf)
                return false;
        }
        if (Is256(leaf->type))
            return true;
        leaf = leaf->next;
    }
}

// @ 0x10179160 forced 0,1,2,3,4,6,7,8,9,14,5/16,17,18,19,20,21,22,23,24,25,26,10,11,12,13,27,15; counts entry=1000 fill L5=100/10000 L7#1=10/10000 L7#2=10/10000 L8=1000/0; conv ?MscEmitWarning@@YIXPAUtagFUNC@@PAVTuple@@K@Z dead=1; frame align pad; reg usesSse$1 ebx; reg op$1 ecx; reg t259 esi
// Returns 1 when it warned, or when the function uses 256-bit AVX operands.
int __fastcall MscWrnAvxSseMixing(tagFUNC *f)
{
    int found256 = 0;
    int usesSse = 0;

    for (Tuple *t = f->graph->first->first; t; t = t->next) {
        int op = t->opcode;
        if (op != 0 && (unsigned)op < 0x4f5) {
            if (Opcode_dope[op] & 0x4000000) {
                if (op == 0x3ea || op == 0x3eb)
                    return 0;
                if (Uses256(t))
                    found256 = 1;
            } else {
                int sse = 0;
                if (op != Vex_Opcodes[op])
                    sse = 1;
                usesSse |= sse;
            }
        }
        if (found256 && usesSse) {
            ThreadState *state = &tls_8;
            __assume(state != 0);
            if (state->module->field_364)
                MscEmitWarning(f, t, 0x2ef);
            else
                MscEmitWarning(f, t, 0x2f0);
            return 1;
        }
    }
    return found256;
}
