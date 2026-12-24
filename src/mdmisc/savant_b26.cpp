// build: /O2
// Whether anything still reads or writes the home location of a register parameter.
#include "tuple.h"

struct tagFUNC;
struct MdmBlock {
    char field_0[0x1c];
    Tuple *first;
};
struct MdmBlockList {
    MdmBlock *head;
};
// An entry of the list at tagFUNC::regions.
struct MdmRegion {
    int field_0;
    int kind;
    char field_8[0x48 - 8];
    tagFUNC *func;               // the function of its own that some kinds have
};
struct MdmRegionList {
    MdmRegion *region;
    MdmRegionList *next;
};
struct tagFUNC {
    char field_0[8];
    MdmBlockList *blocks;
    char field_c[0x30 - 0xc];
    MdmRegionList *regions;
    char field_34[0x8c - 0x34];
    int homeCount;               // the number of parameters with a home location
};
struct tagSYM {
    char field_0[0xc];
    tagSYM *full;
    char field_10[0x10];
    int number;
};
struct tagSYMLIST {
    tagSYMLIST *next;
    tagSYM *sym;
};
extern __declspec(thread) char tls_8[];

tagSYMLIST *StkGetOverlayedSyms(tagSYM *sym);
unsigned long LoMoveOpcode(TupleType type);

static __forceinline int IsIndirect(unsigned char kind) { int mask = (1 << kind) & 0x60; if (!mask) return 0; return mask; }
static __forceinline unsigned char KindOf(Tuple *t) { unsigned char kind = t->kind; __assume(t != 0); return kind; }
static __forceinline Tuple *FirstTuple(tagFUNC *func) { return func->blocks->head->first; }
static __forceinline tagFUNC *FuncOf(MdmRegion *region, tagFUNC *func)
{
    int type = region->kind;
    if (type == 2)
        return func;
    if (type == 7 || type == 8 || type == 5 || type == 6)
        return region->func;
    return 0;
}
static __forceinline bool FullOf(Tuple *leaf, tagSYM **full)
{
    unsigned char kind = KindOf(leaf);
    if (kind != 3) {
        if (IsIndirect(kind)) {
            tagSYM *base = leaf->indirectSym;
            if (!base)
                return false;
            *full = base->full;
            return true;
        }
        if (kind != 2)
            return false;
    }
    *full = leaf->sym->full;
    return true;
}

static __forceinline unsigned long OpOf(Tuple *t) { __assume(t != 0); return t->opcode; }

// @ 0x1008fc00 open 90% regalloc: forcing the registers and stack slots (leaf eax, t esi, pass edi, func esi, instr edi, overlayed edx) leaves n reloaded into eax for n * 8 + 8, the test of overlayed in memory, and the block order with five separate returns
int MdmUsesOneParamHomeLocation(tagFUNC *func, tagSYM *sym, int n)
{
    char *state = tls_8;
    __assume(state != 0);
    if (*(int *)(state + 0x116b0) && n < func->homeCount)
        return 1;
    tagSYMLIST *overlayed = StkGetOverlayedSyms(sym);
    if (!overlayed && n >= func->homeCount)
        return 0;

    tagSYM *full = sym->full;
    for (MdmRegionList *entry = func->regions; entry; entry = entry->next) {
        tagFUNC *owner = FuncOf(entry->region, func);
        if (!owner)
            continue;
        for (Tuple *t = FirstTuple(owner); t; t = t->next) {
            if (!(t->flags & TUPLE_IS_INSTR))
                continue;
            Tuple *leaf = t->src;
            int pass = 0;
            for (;;) {
                if (!leaf) {
                    if (pass++)
                        break;
                    leaf = t->dst;
                    if (!leaf)
                        break;
                }
                tagSYM *usedFull;
                if (FullOf(leaf, &usedFull)) {
                    if (usedFull == full)
                        return 1;
                    if (overlayed) {
                        tagSYMLIST *l = overlayed;
                        do {
                            if (l->sym->full == usedFull)
                                return 1;
                            l = l->next;
                        } while (l);
                    }
                }
                leaf = leaf->next;
            }
        }
    }

    Tuple *first = FirstTuple(func);
    for (Tuple *instr = first; instr && instr->opcode != 0x595; instr = instr->next) {
        if (!(instr->flags & TUPLE_IS_INSTR))
            continue;
        for (Tuple *dst = instr->dst; dst; dst = dst->next) {
            if (dst->kind == 6 && dst->src && dst->src->kind == KIND_REG && dst->src->reg->number == 5
                && !dst->dst && !dst->field_2c && n * 8 + 8 == dst->field_38) {
                Tuple *stop = Tuple::FindNext(first, 0x16);
                if (stop && (stop->opcode == 0x595 || stop->opcode == 0x596) && OpOf(instr) == LoMoveOpcode(dst->type)) {
                    Tuple::Remove(instr, 0);
                    return 0;
                }
                return 1;
            }
        }
    }
    return 0;
}
