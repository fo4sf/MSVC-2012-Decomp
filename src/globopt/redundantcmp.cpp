// Removing a comparison whose result is known, together with the branch or the setter that reads it.
#include "flowblocks.h"
#include "accessors.h"

CHECKED_READ(sym)
CHECKED_READ(label)

extern __declspec(thread) int tls_1073c;        // nonzero while a profile is being applied
extern __declspec(thread) Tuple *tls_de40;      // where the pass goes on

void GoptRemove(Tuple *t);
void GoptDeleteFlowArc(tagBLOCK *from, tagBLOCK *to, tagFUNC *func, int flag);
unsigned long MapOpcode(unsigned long op);
tagSYM *HshEnterAssign(Tuple *t, unsigned char flag);
void PogoTupCondToUncondBranch(Tuple *t, int taken);
void SymSetSyDef(tagSYM *sym, Tuple *def);

struct SymInfo {
    char pad_0[0x10];
    int field_10;
};

#pragma pack(push, 1)
struct tagSYM {
    char pad_0[0xc];
    SymInfo *info;                      // 0x0c
    char pad_10[8];
    Tuple *def;                         // 0x18
    char pad_1c[0x1b];
    Tuple *label;                       // 0x37, for a label's symbol
};
#pragma pack(pop)

// Keeps the mask in a local so c2 emits `and ebx, 6` (docs/codegen.md, "A kind test").
static __forceinline int KindMask(Tuple *t)
{
    int mask = (1 << t->kind) & 6;
    if (!mask)
        return 0;
    return mask;
}

static __forceinline tagBLOCK *LabelBlock(Tuple *t)
{
    tagBLOCK *block = (tagBLOCK *)Read_label(Read_sym(t->src))->field_28;
    if (!block)
        block = (tagBLOCK *)Tuple::FindPrev(Read_label(Read_sym(t->src)), 0x19)->field_28;
    return block;
}

// @ 0x10156da0 forced 0,1,3,4,6,7,8,10,19,9,11,12,13,14,18/2,5,15,16,17; reg _dst$1 edx; cse L30#2 off
Tuple *GoptRemoveRedundantCmp(Tuple *cmp, Tuple *user, Tuple *setter, tagBLOCK *block, tagFUNC *func, int taken)
{
    if (user->kind == 0x11) {
        if (tls_1073c)
            PogoTupCondToUncondBranch(user, taken);
        Tuple::RemoveFromCondSetterList(user, cmp);
        GoptRemove(cmp);
        tagBLOCK *dead;
        if (!taken) {
            dead = LabelBlock(user);
            if (tls_de40 == user)
                tls_de40 = user->next;
            GoptRemove(user);
        } else {
            dead = block->next;
            user->opcode = MapOpcode(0x547);
            Tuple::RemoveSrc(user, setter);
            user->condition &= 0xe0;
        }
        GoptDeleteFlowArc(block, dead, func, 0);
        return 0;
    }
    Tuple *value = user->src->next;
    if (!taken)
        value = value->next;
    Tuple *copy = Tuple::MakeUnary(0x510, user->type, user->dst, value, Tuple::InsertAfter, user);
    HshEnterAssign(copy, 1);
    Tuple *dst = copy->dst;
    if (KindMask(dst)) {
        if (Read_sym(dst)->def) {
            tagSYM *sym = Read_sym(dst);
            if (sym->info->field_10 == 0)
                sym->def = copy;
            else
                SymSetSyDef(sym, copy);
        }
    }
    GoptRemove(cmp);
    GoptRemove(user);
    tls_de40 = copy->next;
    return copy;
}
