// build: ltcg
// Follow definitions to user variables, collecting the union of reaching
// definitions even if another operand has already made the count unknown.
struct tagBV;
struct tagSYM;
class Tuple {
public:
    char pad_0[4];
    Tuple *next;
    int opcode;
    unsigned char kind;
    char pad_d[0xf];
    unsigned char flags;
    char pad_1d[7];
    tagSYM *sym;
    char pad_28[8];
    Tuple *src;
    char pad_34[0x14];
    unsigned short intrinsic;
};
struct tagSYM {
    char pad_0[9];
    unsigned char flags;
    char pad_a;
    unsigned char flags_b;
    char pad_c[0xc];
    Tuple *def;
};
// This file's own link puts the thread's state at offset 0x30; the members have to stand at the original's offsets.
struct ThreadState {
    char field_30[0x123f4 - 0x30];
    int field_123f4;
};
extern __declspec(thread) ThreadState tls_30;
// Stands here because the caller relies on edx, which it leaves alone.
__declspec(noinline) int __fastcall MscCorManagedMemAccessIntrin(unsigned short op)
{
    switch (op) {
    case 0x21a: case 0x21b: case 0x21c: case 0x21d: case 0x21e:
    case 0x608:
    case 0xba5: case 0xba6: case 0xba7:
    case 0xbad:
        return 1;
    default:
        return 0;
    }
}

tagBV *__fastcall SymReachingDefs(tagSYM *, tagBV *);
void __fastcall SbvOr(tagBV *, tagBV *);
void __fastcall SbvFree(tagBV *);

// @ 0x100d1a70 forced 0,2,3,6,7,8,9,10,28,29,31,12,13,14,19,20,22,23,24,25,26,15,17,18,27,11,16,21,4,30,1/5; frame align pad; reg _count$1 edi; reg _def$1 esi; reg _t$1 esi
int __fastcall GetUserVarsAux(tagSYM *sym, tagBV *defs, tagSYM **last, tagBV **result, int *flagged)
{
    Tuple *def = sym->def;
    int count = 0;
    if (def->opcode == 0x53d)
        return 0;
    if (def->kind == 14 || (def->kind == 18 &&
            (!tls_30.field_123f4 || !MscCorManagedMemAccessIntrin(def->intrinsic))))
        return -1;
    for (Tuple *t = def->src; t; t = t->next) {
        switch (t->kind) {
        case 1:
        case 2:
            if (t->flags & 0x80)
                break;
            if (((1u << t->kind) & 6) && t->sym->def) {
                int n = GetUserVarsAux(t->sym, defs, last, result, flagged);
                if (n == -1)
                    count = -1;
                else if (count != -1)
                    count += n;
            } else if (t->sym->flags & 8) {
                tagBV *v = SymReachingDefs(t->sym, defs);
                if (*result) {
                    SbvOr(*result, v);
                    SbvFree(v);
                } else {
                    *result = v;
                }
                if (count != -1)
                    ++count;
                tagSYM *var = t->sym;
                *last = var;
                if (var->flags_b & 0x20)
                    ++*flagged;
            } else {
                count = -1;
            }
            break;
        case 6:
            count = -1;
            break;
        }
    }
    return count;
}
