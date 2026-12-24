// Batch 48: functions of mdmisc.obj.
#include "tuple.h"

// A symbol. Only the fields these functions read are named.
struct tagSYM {
    char field_0[4];
    tagSYM *symbol;                                 // 4  the next symbol of the class
    int field_8;                                    // 8
    tagSYM *root;                                   // 0xc
    int field_10;                                   // 0x10
    int field_14;                                   // 0x14
    Tuple *field_18;                                // 0x18
    int field_1c;                                   // 0x1c
    int field_20;                                   // 0x20
    int field_24;                                   // 0x24
    int field_28;                                   // 0x28
};

// The compiler's thread state, as far as these functions reach into it.
struct TlsBlock {
    char pad_0[0x11968];
    int field_11968;                                // 0x11968
};
extern __declspec(thread) TlsBlock tls_0;

// The two words of a tuple's 64-bit field (field_28, field_2c) as one value.
static __forceinline __int64 TupValue(Tuple *t)
{
    return *(__int64 *)&t->field_28;
}

// A symbol whose value is known: its class byte is 13 and value points to the constant.
struct ValueSymbol {
    char field_0[8];
    unsigned char symbolClass;                      // 8
    char field_9[0x2c - 9];
    Tuple *value;                                   // 0x2c
};

// Checked reads, as the original's accessors do them: the assertion keeps two reads of one field apart.
static __forceinline Tuple *SrcOf(Tuple *t) { __assume(t != 0); return t->src; }
static __forceinline Tuple *DstOf(Tuple *t) { __assume(t != 0); return t->dst; }
static __forceinline Tuple *NextOf(Tuple *t) { __assume(t != 0); return t->next; }
static __forceinline unsigned char KindOf(Tuple *t) { __assume(t != 0); return t->kind; }
static __forceinline tagSYM *RegOf(Tuple *t) { __assume(t != 0); return (tagSYM *)t->field_28; }
static __forceinline ValueSymbol *ValueSymOf(Tuple *t) { __assume(t != 0); return (ValueSymbol *)t->field_24; }
static __forceinline Tuple *ConstantOf(ValueSymbol *s) { __assume(s != 0); return s->value; }
static __forceinline __int64 ValueOf(Tuple *t) { __assume(t != 0); return *(__int64 *)&t->field_28; }

// The low 12 bits of a type are its size. The wanted size is a 16-bit parameter: the constant gets a register of its own (push 4 / pop, cmp).
static __forceinline bool HasSize(Tuple *t, unsigned short size)
{
    return size == (unsigned short)(t->type.bits & 0xfff);
}

// @ 0x101410b0 forced 0,1,2,3,4,5,11,54,55,13,14,6,7,8,26,27,28,29,48,49,70,71,32,23,24,25,41,42,61,12,17,18,19,30,9,10,33,34,50,83,51,52,53,84,20,21,22,38,39,56,57,80,31,15,16,35,36,37,74,75,64,65,66,67,68,43,44,45,46,47,76,77,78,79,69,58,59,60,72,73,40,62,63/81,82; counts entry=1000 vflags@1=2 v@1=2:200,4:50,6:300,8:100,10:150,12:300,14:400,16:300,18:200,20:100 fill; speed off; reg _res$1 edi; reg _src$1 edx; reg _n$2 edx; reg _n$1 edx; reg t847 ecx; reg t882 ecx
Tuple *__fastcall MdmGetLoadedImmed(Tuple *t, tagSYM **res)
{
    Tuple *n;
    Tuple *src, *dst;
    tagSYM *sym;
    unsigned char kind;

    switch ((unsigned)t->opcode) {
    case 0x13b:
        dst = t->dst;
        if (dst->kind != 1)
            return 0;
        n = t->src;
        kind = n->kind;
        if (kind != 7 && kind != 3)
            return 0;
        sym = (tagSYM *)dst->field_28;
        // The store stands in both arms: the compiler joins the two behind the operands of the type test.
        if (HasSize(t, 4)) {
            *res = sym;
            if (kind == 7 && TupValue(n) >= 0 && TupValue(n) <= 0x7fffffff)
                *res = sym->root;
        } else {
            *res = sym;
        }
        return n;

    case 0x32:
        src = t->src;
        if (src->kind != 1)
            return 0;
        n = src->next;
        if (n->kind != 7)
            return 0;
        if (t->next->opcode != 0xff || (t->next->condition & 0x1f) != 2)
            return 0;
        *res = (tagSYM *)src->field_28;
        return n;

    case 0x16d:
        if (KindOf(DstOf(t)) == 1 && KindOf(NextOf(SrcOf(t))) == 7 &&
            ((NextOf(SrcOf(t))->field_28 == -1 && NextOf(SrcOf(t))->field_2c == -1) ||
             (HasSize(t, 4) && ValueOf(NextOf(SrcOf(t))) == 0xffffffff) ||
             (HasSize(t, 2) && ValueOf(NextOf(SrcOf(t))) == 0xffff))) {
            n = t->src->next;
            sym = (tagSYM *)t->dst->field_28;
            if (HasSize(t, 4)) {
                *res = sym;
                if (TupValue(n) >= 0)
                    *res = sym->root;
            } else {
                *res = sym;
            }
            return n;
        }
        break;

    case 0x2a4:
        if (KindOf(SrcOf(t)) != 1 || KindOf(NextOf(SrcOf(t))) != 1)
            return 0;
        if (RegOf(SrcOf(t)) != RegOf(NextOf(SrcOf(t)))) {
            if (ValueSymOf(NextOf(SrcOf(t)))->symbolClass != 0xd)
                return 0;
            if (KindOf(ConstantOf(ValueSymOf(NextOf(SrcOf(t))))) != 7)
                return 0;
            if (ValueOf(ConstantOf(ValueSymOf(NextOf(SrcOf(t))))) != 0)
                return 0;
        }
        if (t->next->opcode != 0xff || (t->next->condition & 0x1f) != 2)
            return 0;
        *res = RegOf(SrcOf(t));
        return (Tuple *)tls_0.field_11968;

    case 0x2b5:
        if (t->src->kind == 1 && t->src->next->kind == 1 && t->src->field_28 == t->src->next->field_28) {
            sym = (tagSYM *)t->dst->field_28;
            // The same shape as above.
            if (HasSize(t, 4)) {
                *res = sym;
                *res = sym->root;
            } else {
                *res = sym;
            }
            return (Tuple *)tls_0.field_11968;
        }
        break;

    case 3:
    case 0xa:
    case 0x75:
    case 0xf7:
    case 0x29e:
        break;

    default:
        return 0;
    }

    // The tail several cases share.
    if (KindOf(SrcOf(t)) != 1)
        return 0;
    if (t->next->opcode != 0xff || (t->next->condition & 0x1f) != 2)
        return 0;
    *res = RegOf(SrcOf(t));
    return (Tuple *)tls_0.field_11968;
}
