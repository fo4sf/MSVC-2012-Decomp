// Whether an instruction kills or uses an operand (inline.obj).
#include "tuple.h"

// A symbol, as far as this file reads it.
struct tagSYM {
    TupleType type;
    char field_4[4];
    unsigned char storage;                          // 3, 4, 5, 6: not reachable through a pointer or by a call, unless flags says so
    unsigned char flags;                            // 2: its address is taken
    char field_a[2];
    tagSYM *base;                                   // the symbol that this one is a part of
    char field_10[0x14];
    int size;                                       // 0x24
    int offset;                                     // 0x28, in the base symbol
};

enum { KIND_SYM = 2, KIND_INDIR = 6, KIND_CALL = 0xe, KIND_ASM = 0x12 };

// The kind of a tuple. The __assume, an assertion of the original in a release build, comes after the read: it keeps the
// value in a register before the comparison.
static __forceinline unsigned char KindOf(Tuple *t)
{
    unsigned char kind = t->kind;
    __assume(t != 0);
    return kind;
}

// Whether an indirect reference or a call may touch the symbol.
static __forceinline bool MayBeAliased(tagSYM *sym)
{
    if (sym->flags & 2)
        return true;
    unsigned char storage = sym->storage;
    return !(storage == 3 || storage == 4 || storage == 5 || storage == 6);
}

static __forceinline bool Overlap(tagSYM *a, tagSYM *b)
{
    if (a->base != b->base)
        return false;
    if (a == b)
        return true;
    return a->offset < b->size + b->offset && b->offset < a->size + a->offset;
}

// @ 0x10197df0 forced 0,1,2,8,9,10,25,12,18,24,26,27,45,47,11,13,14,19,46,3,4,5,6,7,20,21,22,23/15,16,17,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44
int __fastcall InstrKillsOrRefs(Tuple *instr, Tuple *operand)
{
    if (KindOf(operand) == KIND_SYM) {
        tagSYM *sym = operand->sym;
        if ((instr->kind == KIND_CALL || instr->kind == KIND_ASM) && MayBeAliased(sym))
            return 1;
        for (int i = 0; i < 2; i++) {
            for (Tuple *t = i == 0 ? instr->dst : instr->src; t; t = t->next) {
                if (t->kind == KIND_SYM) {
                    if (Overlap(t->sym, sym))
                        return 1;
                } else if (t->kind == KIND_INDIR) {
                    if (MayBeAliased(sym))
                        return 1;
                }
            }
        }
    } else {
        if (instr->kind == KIND_CALL || instr->kind == KIND_ASM)
            return 1;
        for (int i = 0; i < 2; i++) {
            for (Tuple *t = i == 0 ? instr->dst : instr->src; t; t = t->next) {
                if (t->kind == KIND_SYM) {
                    if (MayBeAliased(t->sym))
                        return 1;
                } else if (t->kind == KIND_INDIR) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
