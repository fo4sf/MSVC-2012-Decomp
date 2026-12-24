// build: ltcg
// Divisions become multiplications by a reciprocal, 1/sqrt(x) a reciprocal square root.
#include "statements_b163.h"
// Reads the symbol again at each use, as the original does.
static __forceinline tagSYM *SymV(Tuple *t) { return *(tagSYM *volatile *)&t->sym; }

struct s_realt { double value; short field_8, precision; };
extern s_realt Flone, Flnegone;

// Its body stands in fmath/real.cpp. It is here because the caller relies on the mask staying in ecx.
extern "C" __declspec(noinline) int __cdecl _FMcompare(unsigned short mask, const s_realt *a, const s_realt *b)
{
    volatile double x = a->value, y = b->value;
    double left = x, right = y;
    unsigned short relation = left == right ? 1 : left > right ? 2 : 4;
    if (mask & relation)
        return 1;
    return 0;
}

// A stand-in for the callers with other masks: with it the link keeps the argument.
int CompareWithMask(unsigned short mask, const s_realt *a, const s_realt *b)
{
    return _FMcompare(mask, a, b);
}

bool VECT_IsAddressInstruction(Tuple *);
bool VECT_CgMdUseReciprocal(Tuple *);
unsigned long MapOpcode(unsigned long);

static __forceinline unsigned short IntrinsicOf(Tuple *leaf) { return DefOf(SymV(leaf))->intrinNum; }

// @ 0x10175a20 open 95% layout: with counts entry=1000 bi@21.0=0:0:0 fill, speed off, cse L16#3 off, cse L13#1 off and reg s850 eax only the block order differs; no forced order tried gives the original's cold piece (557 bytes, ours 544: the link starts it at another block)
void __fastcall sub_10175a20(Tuple *loop)
{
    tagBLOCK *end = BlockOf(LoopOf(loop)->exit);
    for (tagBLOCK *stmt = BlockOf(LoopOf(loop)->body); stmt != end; stmt = NextStatement(stmt)) {
        Tuple *last = stmt->last;
        Tuple *next;
        for (Tuple *t = stmt->first->next; t != last; t = next) {
            next = t->next;
            if (!(t->flags & TUPLE_IS_INSTR) || VECT_IsAddressInstruction(t) || t->opcode != 0x534 || !VECT_CgMdUseReciprocal(t))
                continue;
            Tuple *a = t->src;
            bool negate = false;
            if (a->kind == 8 && (_FMcompare(1, (s_realt *)&a->sym, &Flone) ||
                                 (_FMcompare(1, (s_realt *)&a->sym, &Flnegone) && (negate = true)))) {
                Tuple *b = a->next;
                tagSYM *sym;
                if (SymMask(b) && DefOf(sym = b->sym) && KindOf(DefOf(sym)) == 0x12 && (IntrinsicOf(b) == 0x5c || IntrinsicOf(b) == 0xe6)) {
                    Tuple *dst = Tuple::UnlinkDst(t, t->dst);
                    Tuple *copy = DefOf(t->src->next->sym);
                    Tuple *root = DefOf(SymOf(copy->src));
                    Tuple *arg = Tuple::UnlinkSrc(root, root->src);
                    Tuple *recip = Tuple::MakeUnary(0x55a, t->type, dst, arg, Tuple::InsertAfter, t);
                    SetLeafDef(dst, recip);
                    Tuple::RemoveEx(root);
                    Tuple::RemoveEx(copy);
                    Tuple::RemoveEx(t);
                    t = recip;
                } else {
                    t->opcode = MapOpcode(0x55b);
                    Tuple::RemoveSrc(t, a);
                }
                if (negate) {
                    Tuple *dst = Tuple::UnlinkDst(t, t->dst);
                    Tuple *tmp = Tuple::MakeTmpReg(dst->type);
                    Tuple::AppendDst(t, tmp);
                    SetDef(tmp->sym, t);
                    Tuple *neg = Tuple::MakeUnary(0x516, t->type, dst, tmp, Tuple::InsertAfter, t);
                    SetLeafDef(dst, neg);
                }
            } else {
                Tuple *b = Tuple::UnlinkSrc(t, a->next);
                Tuple *recip = Tuple::MakeTmpUnary(0x55b, t->type, b, Tuple::InsertBefore, t);
                t->opcode = MapOpcode(0x52e);
                Tuple::AppendSrc(t, recip->dst);
            }
        }
    }
}
