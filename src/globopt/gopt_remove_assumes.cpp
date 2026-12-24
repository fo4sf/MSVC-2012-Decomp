// build: ltcg
// Removing assume tuples from the instruction stream during global optimisation.
// Walks every tuple of the function and drops the ones that are assumptions.
// @ 0x10155fc0 forced 0,1,2,3,4,24,25,5,23,6,19,20,22,21/7,8,9,10,11,12,13,14,15,16,17,18; speed off; frame align pad; conv ?Remove@Tuple@@SIXPAV1@H@Z dead=1; cse L35#2 off; cse L37#2 off; slot _next$1 -8; slot _found -12; reg t382 ecx; reg t391 ecx
#include "flowblocks.h"
#include "accessors.h"

CHECKED_READ(sym)

extern "C" unsigned long __readfsdword(unsigned long offset);
extern "C" int _tls_index;             // the CRT's __tls_index

void GoptRemove(Tuple *t);             // 0x10156ee0, void __fastcall
void SymSetSyDef(tagSYM *sym, Tuple *unused); // 0x101137a0, void __fastcall
tagSYM *HshEnterAssign(Tuple *t, unsigned char flag); // 0x100d8d20, __fastcall

struct tagSYM {
    char pad_0[0xc];
    void *field_0c;                    // 0xc
    char pad_10[8];                    // 0x10-0x17
    void *field_18;                    // 0x18
};

struct tagSymInner {
    char pad_0[0x10];
    void *field_10;                    // 0x10
};

// Keeps the mask in a local so c2 emits `and eax, 6` instead of `test al, 6`
// (docs/codegen.md, "A kind test").
static __forceinline int KindMask(Tuple *t)
{
    int mask = (1 << t->kind) & 6;
    if (!mask)
        return 0;
    return mask;
}

__declspec(noinline) Tuple *Tuple::FindPrevInstrBB(Tuple *t)
{
    for (t = t->prev; t; t = t->prev) {
        if (t->flags & TUPLE_IS_INSTR)
            return t;
        if (t->kind == KIND_BLOCK)
            break;
    }
    return 0;
}

void GoptRemoveAssumes(tagFUNC *func)
{
    tagFLOWGRAPH *graph = func->graph;
    Tuple *end = graph->last->last;            // last block's last tuple
    Tuple *t = graph->first->marker->next;     // first block's first instruction
    Tuple *next, *dst;
    if (t == end)
        return;
    int tls_slot = _tls_index;           // the original keeps the TLS slot in ebx across the flags
    for (;;) {
        next = t->next;
        if (t->opcode == 0x58d || t->opcode == 0x58e) {
            dst = t->dst;
            if (dst) {
                Tuple *found;            // the use, then the assignment made for it
                if (KindMask(dst)) {
                    tagSYM *sym = dst->sym;
                    if (sym->field_18) {
                        Tuple *use = Tuple::FindUse(t, &found);
                        if (use && use->opcode == 0x577) {
                            Tuple::Remove(use, 0);
                            next = t->next;
                            Tuple::RemoveDst(t, dst);
                            dst = 0;
                        }
                    }
                }
                if (dst) {
                    Tuple *copy = Tuple::MakeUnary(
                        0x510, t->type, t->dst, t->src,
                        Tuple::InsertBefore, t);
                    dst = copy->dst;
                    found = copy;            // after the load of dst, as in the original
                    if (KindMask(dst) && Read_sym(dst)->field_18) {
                        if (((tagSymInner *)Read_sym(dst)->field_0c)->field_10 == 0)
                            Read_sym(dst)->field_18 = 0;
                        else
                            SymSetSyDef(Read_sym(dst), 0);
                    }
                    HshEnterAssign(found, 1);
                }
            }
            {
                Tuple *prev = Tuple::FindPrevInstrBB(t);
                Tuple *nxt = 0;
                if (!prev)
                    nxt = Tuple::FindNextInstrBB(t);
                if (!prev && !nxt)
                    *(unsigned char *)((char *)((void **)__readfsdword(0x2c))[tls_slot] + 0xde50) = 1;
                GoptRemove(t);
                *(unsigned char *)((char *)((void **)__readfsdword(0x2c))[tls_slot] + 0xde65) = 1;
            }
        } else if (((unsigned char *)(&t->field_24))[1] == 0x12) {
            GoptRemove(t);
            *(unsigned char *)((char *)((void **)__readfsdword(0x2c))[tls_slot] + 0xde65) = 1;
        }
        t = next;
        if (next == end)
            return;
    }
}
