// build: ltcg
// BreakCallSDSU (bgi.obj): moves the definitions of a call's arguments in front of it, one after the other, and gives those
// that load from memory a temporary of their own. A call is done once; the list of those done is thread-local.
#include "bgi_b206.h"

struct tagFUNCINFO { char field_0[0xe8]; unsigned flags; };
struct ThreadState {                // starts at 0x130 of the thread's block
    char field_130[0xb918 - 0x130];
    tagSYMBOL *returnSymbol;        // 0xb918
    char field_b91c[0xb958 - 0xb91c];
    tagTUPLIST *brokenCalls;        // 0xb958
    char field_b95c[0xdccc - 0xb95c];
    tagFUNCINFO *func;              // 0xdccc
};
extern __declspec(thread) ThreadState tls_130;
CHECKED_READ(returnSymbol)
extern TupleType g_103e79a0;

char *getmem(unsigned pool, unsigned size);
int HasMballocArg(Tuple *);
Tuple *MoveLgMbargIntrinsic(Tuple *, Tuple *);
unsigned long MapOpcode(unsigned long);
void RemoveArgTuple(Tuple *);

__declspec(noinline) int IsInList(tagTUPLIST *list, Tuple *t)
{
    for (; list; list = list->next)
        if (list->tuple == t)
            return 1;
    return 0;
}

static __forceinline unsigned short IntrinsicOf(Tuple *t)
{
    unsigned short number = t->intrinNum;
    __assume(t != 0);
    return number;
}

static __forceinline unsigned char KindOf(Tuple *t)
{
    unsigned char kind = t->kind;
    __assume(t != 0);
    return kind;
}

static __forceinline void BreakLeaf(Tuple *leaf)
{
    if (leaf && In(leaf->kind, 6) && Read_def(leaf->sym))
        Tuple::ChangeSDSUtoSDMU(Read_def(leaf->sym));
}

// @ 0x101c5150 open 90%
Tuple *BreakCallSDSU(Tuple *t)
{
    Tuple *last = t;
    Tuple *next;
    if (IsInList(tls_130.brokenCalls, t)) {
        for (Tuple *arg = t->src; arg; arg = next) {
            next = arg->next;
            if (1 << arg->kind & 6) {
                Tuple *def = arg->sym->def;
                if (def) {
                    if (def->opcode == 0x50d || def->opcode == 0x524 || def->opcode == 0x57a)
                        last = def;
                }
            }
        }
        return last;
    }
    int hasMballoc = HasMballocArg(t);
    Tuple *target = t->src;
    unsigned char targetKind = target->kind;
    if (In(targetKind, 6) && Read_def(target->sym))
        Tuple::ChangeSDSUtoSDMU(Read_def(target->sym));
    else if (targetKind == 6) {
        BreakLeaf(target->src);
        BreakLeaf(target->dst);
    }
    for (Tuple *arg = t->src; arg; arg = next) {
        next = arg->next;
        if (!In(arg->kind, 6) || !Read_def(arg->sym))
            continue;
        Tuple *def = Read_def(arg->sym);
        if (def->opcode != 0x50d && def->opcode != 0x524) {
            Tuple::Unlink(def);
            Tuple::InsertBefore(last, def);
            last = def;
            continue;
        }
        Tuple *src = def->src;
        int isBlock = def->opcode == 0x524;
        int isReturn;
        if (Read_returnSymbol(&tls_130) && In(src->kind, 6)
            && src->sym->owner->symbol == Read_returnSymbol(&tls_130))
            isReturn = 1;
        else
            isReturn = 0;
        unsigned char kind = src->kind;
        if (In(kind, 6) && Read_def(src->sym) && KindOf(Read_def(src->sym)) == 0x12
            && IntrinsicOf(Read_def(src->sym)) == 0xba0) {
            Tuple::Unlink(def);
            Tuple::InsertBefore(last, def);
            last = MoveLgMbargIntrinsic(src->sym->def, def);
            continue;
        }
        Tuple *value;
        Tuple *except;
        if (In(kind, 0xffe) && In(kind, 6) && (except = Tuple::FindDefSym(def, src->sym, 0)) != 0
            && except->opcode == 0x583) {
            Tuple::Unlink(def);
            value = Tuple::Copy(except->dst, POOL_0);
        } else if (!isReturn) {
            if (!hasMballoc) {
                def->opcode = MapOpcode(isBlock ? 0x525 : 0x510);
                Tuple::ChangeSDSUtoSDMU(def);
                value = Tuple::Copy(def->dst, POOL_0);
            } else {
                except = Tuple::MakeExcept(0x583, def->type);
                Tuple::AppendSrc(except, def->src);
                Tuple *tmp = Tuple::MakeTmpVar(def->type);
                tmp->sym->field_b |= 0xc;
                Tuple::AppendDst(except, tmp);
                Tuple::InsertBefore(def, except);
                value = Tuple::Copy(except->dst, POOL_0);
                tls_130.func->flags |= 0x20000;
                RemoveArgTuple(def);
            }
        } else {
            value = Tuple::Copy(def->src, POOL_0);
            Tuple::Unlink(def);
        }
        if (isBlock)
            last = Tuple::MakeTmpMbUnary(0x524, arg->type, value,
                                         Tuple::MakeIntConst(g_103e79a0, (unsigned short)arg->type.bits & 0xfff),
                                         Tuple::InsertBefore, last);
        else
            last = Tuple::MakeTmpUnary(0x50d, arg->type, value, Tuple::InsertBefore, last);
        Tuple::ReplaceSrc(t, arg, Tuple::Copy(last->dst, POOL_0));
    }
    tagTUPLIST *list = tls_130.brokenCalls;
    tagTUPLIST *node = (tagTUPLIST *)getmem(0, sizeof(tagTUPLIST));
    node->tuple = t;
    node->next = list;
    tls_130.brokenCalls = node;
    return last;
}
