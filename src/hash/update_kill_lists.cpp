// HshUpdateKillLists (hash.obj): a symbol is put on the kill lists of everything its value depends on: the
// definitions on the list at +0x1c of the symbol, each a tuple whose symbol (for a register or constant leaf, for
// a leaf of kind 5 or 6) gets the symbol, and for a set of memory locations (kind 0xb) every symbol of its lists.
#include "tuple.h"

struct tagSYM;

// A set of memory locations: a list of lists of symbols.
struct tagPAS {
    tagPAS *next;
    tagSYM *first;
};

// A symbol keeps a list of definitions of its operands (+0x1c).
struct DepList {
    char pad_0[0xc];
    Tuple *first;
};

struct KillNode {
    KillNode *next;
    char pad_4[4];
    tagSYM *sym;
};

struct tagSYM {
    char pad_0[8];
    unsigned char kind;                             // 0x08: 0xc for one that stands for a set (children)
    char pad_9[0x10 - 9];
    tagSYM *next;                                   // 0x10
    char pad_14[0x1c - 0x14];
    DepList *field_1c;
    char pad_20[0x38 - 0x20];
    tagPAS *children;                               // 0x38
    KillNode *field_3c;
};

tagPAS *ItfGetPas(unsigned pas);
void HshInsertKill(tagSYM *sym, tagSYM *kill);
void HshAddToKillList(tagSYM *sym, tagSYM *kill);

// The bit of a kind in `kinds`, as a mask that is tested.
static __forceinline int kindMask(int kind, int kinds)
{
    int mask = (1 << kind) & kinds;
    if (!mask)
        return 0;
    return mask;
}

// @ 0x100cec40 forced 0,9,13,7,1,2,3,4,11,12,8,5,6,10/14,15,21,22,25,16,17,18,19,26,23,20,24; speed off; counts entry=1000 bi@1.0=0:0:0 bi@13.0=0:0:0 fill
void __fastcall HshUpdateKillLists(tagSYM *sym)
{
    for (Tuple *t = sym->field_1c->first; t; t = t->next) {
        if (kindMask(t->kind, 6)) {
            // HshAddToKillList's walk, inlined here as the original has it
            KillNode *node = t->sym->field_3c;
            while (node && node->sym != sym)
                node = node->next;
            if (!node)
                HshInsertKill(t->sym, sym);
        } else if (kindMask((signed char)t->kind, 0x60)) {
            // The cast keeps the second shift: with the same type both masks share one.
            HshAddToKillList(t->sym, sym);
        } else if (t->kind == KIND_PAS) {
            tagPAS *node = ItfGetPas((unsigned)t->sym);
            tagPAS *parent = 0;
            while (node) {
                tagSYM *leaf = node->first;
                if (leaf->kind == 0xc) {
                    parent = node;
                    node = leaf->children;
                    if (!node) {
                        node = parent->next;
                        continue;
                    }
                    leaf = node->first;
                }
                do {
                    HshAddToKillList(leaf, sym);
                    leaf = leaf->next;
                } while (leaf);
                node = node->next;
                if (!node) {
                    if (!parent)
                        break;
                    node = parent->next;
                    parent = 0;
                }
            }
        }
    }
}
