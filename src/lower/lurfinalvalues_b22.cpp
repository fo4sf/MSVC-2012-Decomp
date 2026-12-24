// LurCalculateFinalValues: the values the induction variables of a loop have after it.
//
// Tuple and TupleType are declared here rather than taken from tuple.h: the copies of a TupleType have to be inlined
// under a profile too, which only happens to a __forceinline copy constructor.

class Tuple;
struct tagSYM;
enum tagMEMPOOL { POOL_0 };

class TupleType {
public:
    unsigned bits;                                  // bits 12..16: the base type
    static bool EquivType(const TupleType &a, const TupleType &b);
    __forceinline unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};

typedef void (__fastcall *InsertFn)(Tuple *, Tuple *);

// Offsets as in src/include/tuple.h.
class Tuple {
public:
    void *vtable;
    Tuple *next;
    int opcode;
    unsigned char kind;
    unsigned char flags;
    unsigned char field_e;
    unsigned char condition;
    TupleType type;                                 // 0x10
    int field_14;
    Tuple *prev;
    int field_1c;
    unsigned short line;                            // 0x20
    unsigned short field_22;
    tagSYM *sym;                                    // 0x24
    __int64 value;                                  // 0x28
    Tuple *src;                                     // 0x30
    Tuple *dst;                                     // 0x34

    static Tuple *Copy(Tuple *t, tagMEMPOOL pool);
    static void ChangeSDSUtoSDMU(Tuple *t);
    static Tuple *MakeIntConst(TupleType type, __int64 value);
    static void InsertAfter(Tuple *where, Tuple *t);
    static Tuple *MakeUnary(unsigned long op, TupleType type, Tuple *a, Tuple *b, InsertFn insert, Tuple *where);
    static Tuple *MakeTmpUnary(unsigned long op, TupleType type, Tuple *a, InsertFn insert, Tuple *where);
    static Tuple *MakeTmpBinary(unsigned long op, TupleType type, Tuple *a, Tuple *b, InsertFn insert, Tuple *where);
};

// A secondary induction variable of the loop.
struct tagSEC {
    Tuple *variable;                                // 0
    Tuple *stride;                                  // 4
    char field_8[0xc];
    tagSEC *next;                                    // 0x14
};

// The primary induction variable of the loop: from initial to final by step.
struct tagLUR {
    char field_0[0x38];
    Tuple *initial;                                 // 0x38
    int field_3c;
    Tuple *final;                                   // 0x40
    Tuple *step;                                    // 0x44
    Tuple *variable;                                // 0x48
};

struct tagLOOP {
    char field_0[0x40];
    tagLUR *lur;                                    // 0x40
    tagSEC *secondary;                               // 0x44
};

Tuple *__fastcall LurGenBinary(unsigned long op, Tuple *dst, Tuple *a, Tuple *b, Tuple *where);
int __fastcall LurCanRenameSecondaryIV(tagSEC *iv);

static __forceinline unsigned short LineOf(Tuple *t) { __assume(t != 0); return t->line; }
static __forceinline unsigned short LineAt(unsigned short *line) { __assume(line != 0); return *line; }

// @ 0x1008ad50 forced 0,10,11,12,13,2,4,5,14,15,16,17,8,9,3,6,18,19,1,20/7; speed off; frame align pad; counts entry=1000 fill; reg _step$1 edi; reg _kind$1 dl; reg _initial$1 esi; reg _last$1 eax; reg _stepValue$1 ecx; reg _stepValue$2 eax; reg _iv$1 ebx; reg _t$1 ebx; reg _count$1 esi; reg _stride$1 edi; reg _x$1 esi; reg _p$10 edi; reg _p$11 edi; prio _iv$1 first; reg _trips$1#1 esi; reg _trips$1#2 eax; reg t749 ecx; reg _last$2#1 eax; reg _last$2#2 eax; reg _last$2#3 edx; reg _line$1#1 ecx; reg _line$1#2 edx; reg t767 edx; reg t766 eax; reg s985 ecx; reg s986 ecx; reg s987 ecx; reg _variable$1#1 ecx
void __fastcall LurCalculateFinalValues(tagLOOP *loop, unsigned char kind, Tuple *t)
{
    tagLUR *lur = loop->lur;
    Tuple *step = lur->step;
    Tuple *initial = lur->initial;
    Tuple *last = lur->final;
    __int64 stepValue = step->value;
    Tuple *p, *trips, *x, *negated;
    unsigned short *line;

    // The number of trips: the distance rounded away from zero, divided by the step.
    if (kind == 5) {
        p = LurGenBinary(0x52d, 0, last, initial, t);
        p->line = LineOf(t);
        p = LurGenBinary(0x52c, 0, p->dst, step, t);
        p->line = LineOf(t);
        trips = LurGenBinary(0x534, 0, p->dst, step, t);
        trips->line = LineOf(t);
    } else if (kind == 3) {
        p = LurGenBinary(0x52d, 0, last, initial, t);
        p->line = LineOf(t);
        p = LurGenBinary(0x52c, 0, p->dst, Tuple::MakeIntConst(step->type, stepValue - 1), t);
        p->line = LineOf(t);
        trips = LurGenBinary(0x534, 0, p->dst, step, t);
        trips->line = LineOf(t);
    } else if (kind == 6) {
        negated = Tuple::MakeIntConst(step->type, -stepValue);
        p = LurGenBinary(0x52d, 0, initial, last, t);
        p = LurGenBinary(0x52c, 0, p->dst, negated, t);
        p->line = LineOf(t);
        trips = LurGenBinary(0x534, 0, p->dst, negated, t);
        trips->line = LineOf(t);
    } else {
        negated = Tuple::MakeIntConst(step->type, -stepValue);
        p = LurGenBinary(0x52d, 0, initial, last, t);
        p = LurGenBinary(0x52c, 0, p->dst, Tuple::MakeIntConst(step->type, stepValue + 1), t);
        p->line = LineOf(t);
        trips = LurGenBinary(0x534, 0, p->dst, negated, t);
        trips->line = LineOf(t);
    }

    // The final value of the primary variable: trips * step + initial.
    p = LurGenBinary(0x52e, 0, trips->dst, step, t);
    p = LurGenBinary(0x52c, 0, p->dst, initial, t);
    p->line = LineOf(t);
    Tuple::ChangeSDSUtoSDMU(trips);
    Tuple *result = p->dst;
    last = Tuple::MakeUnary(0x510, result->type, Tuple::Copy(lur->variable, POOL_0), result, Tuple::InsertAfter, p);
    last->line = LineOf(p);
    line = &last->line;

    // The secondary variables: trips * stride + the variable itself.
    for (tagSEC *iv = loop->secondary; iv != 0; iv = iv->next) {
        if (LurCanRenameSecondaryIV(iv)) {
            Tuple *count = trips->dst;
            Tuple *variable = iv->variable;
            Tuple *stride = iv->stride;
            if (!TupleType::EquivType(count->type, variable->type)) {
                last = Tuple::MakeTmpUnary(0x514, variable->type, count, Tuple::InsertAfter, last);
                count = last->dst;
            }
            if ((count->type.BaseType() == 1) != (stride->type.BaseType() == 1))
                stride = Tuple::MakeIntConst(count->type, stride->value);
            else
                stride = Tuple::Copy(stride, POOL_0);
            x = Tuple::MakeTmpBinary(0x52e, count->type, Tuple::Copy(count, POOL_0), stride, Tuple::InsertAfter, last);
            x->line = LineAt(line);
            p = Tuple::MakeTmpBinary(0x52c, variable->type, Tuple::Copy(variable, POOL_0), Tuple::Copy(x->dst, POOL_0),
                                     Tuple::InsertAfter, x);
            p->line = LineOf(x);
            result = p->dst;
            last = Tuple::MakeUnary(0x510, result->type, Tuple::Copy(variable, POOL_0), Tuple::Copy(result, POOL_0),
                                    Tuple::InsertAfter, p);
            line = &last->line;
            *line = p->line;
        }
    }
}
