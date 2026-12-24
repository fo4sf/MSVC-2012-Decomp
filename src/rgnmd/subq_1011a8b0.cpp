// build: ltcg
// Completes the funclets of a function: pads and encodes each one, then turns the EH marker tuples of the function
// and of its funclets into their final form and drops the rest.
#include <intrin.h>
#include "regions.h"

// What this pass reads in a function besides regions.h's fields.
struct FuncletCode {
    char field_0[0x74];
    int field_74, field_78, field_7c, field_80, field_84;
};
struct BlockMarker {
    int field_0, field_4;
    Tuple *field_8;
};
struct ThreadState {
    int field_0[2];
    char field_8[0xdccc - 8];
    tagFUNC *func;                                  // 0xdccc
    char field_dcd0[0xdcf4 - 0xdcd0];
    int field_dcf4;                                 // 0xdcf4
    char field_dcf8[0xdd00 - 0xdcf8];
    int field_dd00;                                 // 0xdd00
    char field_dd04[0x123f4 - 0xdd04];
    int managed;                                    // 0x123f4
};
__declspec(thread) ThreadState tls_0;

extern int FWvmSafe;
extern TupleType g_103fa844;

unsigned long __fastcall MapOpcode(unsigned long);
void __fastcall RgnMdPadEh(tagFUNC *);
void __fastcall dop2_EncodeAndRelated(tagFUNC *);
void __fastcall MdmEnsureNotIllegalEnd(tagFUNC *);
int __fastcall SehShouldMaterializeTuple(Tuple *);

static __forceinline bool IsHandler(tagREGION *region)
{
    return region->kind == 7 || region->kind == 8 || region->kind == 6 || region->kind == 5;
}

static __forceinline FuncletCode *CurrentCode() { return (FuncletCode *)tls_0.func; }

// @ 0x1011a8b0 open 81% regalloc: frame align on and four reg lines help; left are the function pointer that the original copies (mov ecx, eax) before each save and restore, the registers of the unlinking, and the block order; accessors, volatile, casts, barriers and cse/copyprop off do not give the copy
void __fastcall RgnMdCompleteFunclets(tagFUNC *func)
{
    tagFUNC *saved = tls_0.func;
    if (tls_0.managed)
        return;
    for (RegionList *r = func->regions; r; r = r->next) {
        tagREGION *region = r->region;
        if (IsHandler(region)) {
            int state = tls_0.field_dcf4 && !FWvmSafe;
            tls_0.func = region->funclet;
            CurrentCode()->field_74 = CurrentCode()->field_80;
            _ReadWriteBarrier();
            CurrentCode()->field_7c = CurrentCode()->field_84;
            _ReadWriteBarrier();
            CurrentCode()->field_78 = CurrentCode()->field_84;
            if (region->kind == 7) {
                tls_0.field_dd00 = 1;
                tls_0.field_dcf4 = 0;
            }
            RgnMdPadEh(region->funclet);
            if (tls_0.field_dcf4 && !FWvmSafe)
                MdmEnsureNotIllegalEnd(region->funclet);
            dop2_EncodeAndRelated(region->funclet);
            tls_0.field_dd00 = state == 0;
            tls_0.field_dcf4 = state;
        }
    }
    tls_0.func = saved;

    // Walks the function and then its funclets, each made current in turn.
    RegionList *p = func->regions;
    tagFUNC *outer = tls_0.func;
    tagFUNC *current = func;
    do {
        tls_0.func = current;
        Tuple *last = current->graph->last->last;
        Tuple *next;
        for (Tuple *t = current->graph->first->marker->next; t != last; t = next) {
            next = t->next;
            if (t->kind == 0x14 || t->opcode == 0x54d) {
                if (t->opcode == 0x579 || t->opcode == 0x57d)
                    t->opcode = MapOpcode(0x4f6);
                if (t->opcode == 0x571)
                    ((BlockMarker *)t->block)->field_8 = Tuple::FindPrevLabelOrInstr(t);
                if (t->opcode == 0x56d && SehShouldMaterializeTuple(t))
                    Tuple::MakeInstr(0x16a, g_103fa844, Tuple::InsertBefore, t);
                t->prev->next = t->next;
                t->next->prev = t->prev;
                Tuple::Free(t);
            }
        }
        int managed = tls_0.managed;
        do {
            if (current == func)
                current = 0;
            else
                p = p->next;
        } while (!managed && p && !IsHandler(p->region));
        current = p && !managed ? p->region->funclet : 0;
    } while (current);
    tls_0.func = outer;
}
