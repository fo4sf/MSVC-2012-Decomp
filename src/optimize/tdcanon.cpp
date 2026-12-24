// build: ltcg /O2
// Top-down canonicalisation of an expression tree (optimize.obj). The whole-program link is needed: the original calls
// OptInsertUnary without its opcode argument, and it turns the recursive call at the end into a loop, which needs
// OptDistrib's body to show that &t does not escape.
// The profile had OptTdCanonTree compiled for speed and its callees in this file for size: they stand between
// `#pragma optimize("s", on)` and `#pragma optimize("", on)`, which gives each function the original's choice.
enum tagMEMPOOL { Pool0 };

class TupleType {
public:
    unsigned bits;              // bits 0..11: the size in bytes; bits 12..16: the base type (1: signed integer)
    TupleType(const TupleType &other) : bits(other.bits) {}
    static bool EquivType(const TupleType &a, const TupleType &b);
};

class Tuple;

// The symbol behind a register or temporary operand.
struct tagSYM {
    char field_0[0xc];
    tagSYM *base;               // +0x0c: the base of its equivalence class
    char field_10[8];
    Tuple *definition;          // +0x18: the single tuple that defines it, when it has one
    char field_1c[0xc];
    long offset;                // +0x28: its offset inside the base
};

class Tuple {
public:
    void *vtable;
    Tuple *next;                // +0x04
    unsigned long opcode;       // +0x08
    unsigned char kind;         // +0x0c
    unsigned char flags;        // +0x0d: 1 for an instruction
    unsigned char field_e;
    unsigned char condition;
    TupleType type;             // +0x10
    int field_14;
    int field_18;
    unsigned operandFlags;      // +0x1c
    unsigned short line;
    unsigned short field_22;
    union {
        tagSYM *sym;            // +0x24 of a leaf
        unsigned char field_24; // +0x24 of an instruction
    };
    union {
        struct {
            int field_28;
            int field_2c;
        };
        __int64 ival;           // +0x28 of an integer constant
    };
    Tuple *src;                 // +0x30
    Tuple *dst;                 // +0x34

    static Tuple *Copy(Tuple *t, tagMEMPOOL pool);
    static Tuple *MakeTmpBinary(unsigned long opcode, TupleType type, Tuple *a, Tuple *b,
                                void (__fastcall *insert)(Tuple *, Tuple *), Tuple *where);
    static Tuple *AppendSrc(Tuple *t, Tuple *src);
    static Tuple *UnlinkSrc(Tuple *t, Tuple *src);
    static Tuple *ReplaceSrc(Tuple *t, Tuple *old, Tuple *nw);
    static Tuple *FindLeafPrev(Tuple *list, Tuple *leaf);
    static Tuple *InsertAfterLeaf(Tuple *instr, Tuple *after, Tuple *leaf);
    static void CopyDebugTags(Tuple *to, Tuple *from);
    static void ChangeToExtract(Tuple *t);
    static __int64 FixIval(__int64 value, TupleType type);
    static void Free(Tuple *t);
    // Accessors, inline as in the original (get_kind has kept copies in the DLL; the name of the +0x24 byte's
    // accessor is not known). Read through them, each kind test reloads the kind and recomputes 1 << kind, the
    // +0x24 byte is loaded before its compare and a shift count's high half is stored, as in the original.
    unsigned char get_kind() { return kind; }
    unsigned char get_field_24() { return field_24; }
    __int64 get_ival() { return ival; }
};

class ValidateNoWorkerWrite;
template<class T, class V> class AccessControlled { public: T value; };
extern AccessControlled<int, ValidateNoWorkerWrite> NoCodeGenPass;

// The compiler's thread-local state. The one-file link places this definition at offset 0 of the thread's block, as the
// state starts in the original; the optimizer's part of it starts at offset 8.
__declspec(thread) char tls_0[0xf6f8];

Tuple *OptLiftSrc(Tuple *t, Tuple *parent);
Tuple *OptZapDummyAssign(Tuple *t, Tuple *parent);
Tuple *OptPushShortConvert(Tuple *t, Tuple *parent);
int OptDistrib(Tuple **pt, unsigned long opcode, Tuple *parent);
Tuple *OptInsertUnary(unsigned long opcode, Tuple *src, Tuple *parent);
int OptIsLegalDistrib(Tuple *factor, Tuple *t);
Tuple *OptPeeps(Tuple *t, Tuple *parent);
Tuple *OptConstFold(Tuple *t, Tuple *parent);
Tuple *OptHasConst(Tuple *list);
int OptEndOfPureExpr(Tuple *t, Tuple *end);
Tuple *OptInsertConvert(Tuple *src, Tuple *parent, TupleType type);
Tuple *OptTupMakeTmpUnary(unsigned long opcode, TupleType type, Tuple *src,
                          void (__fastcall *insert)(Tuple *, Tuple *), Tuple *where);
unsigned long MapOpcode(unsigned long opcode);
tagSYM *SymMakeEquiv(tagSYM *sym, TupleType type, unsigned long size, long offset);
void SymFree(tagSYM *sym);

enum {
    OPASSIGN = 0x510,
    OPLOAD = 0x512,
    OPCONVERT = 0x514,
    OPNEG = 0x516,
    OPADD = 0x52c,
    OPMUL = 0x52e,
    OPSHL = 0x530,
    OPAND = 0x531,
    OPOR = 0x532,
    OPXOR = 0x533,
    OPSHR = 0x537,
    OPCMP = 0x53d,
};

#define IS_REG(t)    ((1 << (t)->get_kind()) & 0x6)     // kinds 1 and 2: register or temporary
#define IS_ADDR(t)   ((1 << (t)->get_kind()) & 0x18)    // kinds 3 and 4: the address of data or code
#define IS_SYMREF(t) ((1 << (t)->get_kind()) & 0x1e)    // kinds 1 to 4: an operand that names a symbol
#define IS_MEM(t)    ((1 << (t)->get_kind()) & 0x60)    // kinds 5 and 6: memory through a base
#define IS_CONST(t)  ((1 << (t)->get_kind()) & 0x180)   // kinds 7 and 8: integer or floating constant
#define IS_LEAF(t)   ((1 << (t)->get_kind()) & 0xffe)   // kinds 1 to 11

// The thread's state, reached through its address (docs/codegen.md, "Thread-local state").
static inline char *State()
{
    char *state = tls_0 + 8;
    __assume(state != 0);
    return state;
}
#define TREE_CHANGED (*(int *)(State() + 0xf6e4))     // tls_f6ec: a rewrite changed the tree
#define OPT_PASS     (*(int *)(State() + 0xf6ec))     // tls_f6f4: the OptFuncExpr pass (1 or 2)
// The callees name tls_f6ec directly; their code has the folded offset.
#define TREE_CHANGED_DIRECT (*(int *)(tls_0 + 0xf6ec))

#pragma optimize("s", on)

// Whether distributing the constant factor over the sum t's other operand keeps every constant of the sum: each
// constant that is not a signed integer has to survive (c * k) / k, or (c << k) >> k, in t's type.
// @ 0x1004cd70 forced 0,1,3,5,16,17,6,15,19,20,7,8,9,10,11,18,4,12,2~,13,14
__declspec(noinline) int OptIsLegalDistrib(Tuple *factor, Tuple *t)
{
    if (factor->get_kind() == 7 && (t->opcode == OPMUL || t->opcode == OPSHL)) {
        Tuple *sum = t->src;
        if (sum == factor)
            sum = sum->next;
        for (Tuple *c = sum->src; c; c = c->next) {
            if (c->get_kind() != 7 || (c->type.bits & 0x1f000) == 0x1000)
                continue;
            volatile unsigned __int64 v;
            if (t->opcode == OPMUL) {
                if (factor->get_ival() == 0)
                    return 0;
                v = Tuple::FixIval(c->get_ival() * factor->get_ival(), t->type);
                v = Tuple::FixIval(v / factor->get_ival(), t->type);
                if (v != c->get_ival())
                    return 0;
            } else {
                v = Tuple::FixIval(c->get_ival() << factor->get_ival(), t->type);
                v = Tuple::FixIval(v >> factor->get_ival(), t->type);
                if (v != c->get_ival())
                    return 0;
            }
        }
    }
    return 1;
}

// Distributes t over the operands of its one operand with opcode op, when t's other operand is its only constant:
// (a op b) * k becomes (a * k) op (b * k). Returns 1 when it did.
// The mask in a local, returned by value, keeps the full-width `and`s of this original (docs/codegen.md); the
// IS_CONST and IS_LEAF macros above give the `test`s of the other functions of this file.
static __forceinline int distribConstKindMask(Tuple *t)
{
    int mask = (1 << t->get_kind()) & 0x180;
    if (!mask)
        return 0;
    return mask;
}

static __forceinline int distribLeafKindMask(Tuple *t)
{
    int mask = (1 << t->get_kind()) & 0xffe;
    if (!mask)
        return 0;
    return mask;
}

// @ 0x1004ca30 forced 0,2,3,4,16,17,5,6,7,8,9,11,12,13,14,15,10~/1
int OptDistrib(Tuple **pt, unsigned long op, Tuple *parent)
{
    if (NoCodeGenPass.value && OPT_PASS == 1)
        return 0;
    Tuple *t = *pt;
    Tuple *factor = 0;
    Tuple *s;
    for (s = t->src; s; s = s->next) {
        if (s->opcode == op)
            continue;
        if (!distribConstKindMask(s) || factor)
            return 0;
        factor = s;
    }
    if (!factor)
        return 0;
    if (op == OPADD && !OptIsLegalDistrib(factor, t))
        return 0;
    Tuple::UnlinkSrc(t, factor);
    Tuple *sum = t->src;
    Tuple::CopyDebugTags(sum, t);
    s = sum->src;
    sum->src = 0;
    Tuple *next;
    for (; s; s = next) {
        next = s->next;
        if (distribLeafKindMask(s))
            s->operandFlags &= ~0x40;
        s->next = 0;
        Tuple *product = Tuple::MakeTmpBinary(t->opcode, t->type, s, Tuple::Copy(factor, Pool0), 0, 0);
        product->field_24 = 2;
        Tuple::AppendSrc(sum, product);
        OptConstFold(OptPeeps(product, sum), sum);
    }
    Tuple::Free(factor);
    TREE_CHANGED_DIRECT = 1;
    *pt = OptPeeps(t, parent);
    return 1;
}

// Forwards a copy into a temporary: t, or the base of the memory operand t, is a temporary whose one definition
// copies a single value into it. The value takes the temporary's place, and the copy and the temporary are freed.
// The mask in a local, returned by value, keeps the full-width `and`s of this original (docs/codegen.md); the
// IS_... macros above give the `test`s of the other functions of this file.
static __forceinline int zapKindMask(Tuple *t, unsigned mask)
{
    int m = (1 << t->get_kind()) & mask;
    if (!m)
        return 0;
    return m;
}

// @ 0x1004ba50 forced 0,1,2,3,5,6,7,8,9,10,11,14,15,16,17,18,22,23,24,26,27,28,30,31,29,32,34,33,4/12,13,19,20,21,25; frame align pad; reg t584 ecx; swap 16
Tuple *OptZapDummyAssign(Tuple *t, Tuple *parent)
{
    if (t->get_kind() == 6 && t->dst)
        return t;
    Tuple *leaf = zapKindMask(t, 0x60) ? t->src : t;
    Tuple *def = leaf->sym->definition;
    Tuple *src = def->src;
    if (src->get_kind() == 4 || def->get_field_24() == 1 || src->next)
        return t;
    if (zapKindMask(t, 0x60) && !zapKindMask(src, 0x1e))
        return t;
    if ((unsigned short)(leaf->type.bits ^ src->type.bits) & 0xfff)
        return t;
    if ((src->flags & 1) && OptEndOfPureExpr(src, 0))
        return t;
    TupleType type(zapKindMask(src, 0x18) ? t->type : leaf->type);
    if (zapKindMask(src, 0x6) || (zapKindMask(src, 0x18) && zapKindMask(t, 0x60)))
        src->sym = SymMakeEquiv(src->sym, type, type.bits & 0xfff, leaf->sym->offset);
    else if ((src->flags & 1) && !TupleType::EquivType(t->type, src->type))
        src = OptInsertConvert(src, def, t->type);
    Tuple::UnlinkSrc(def, src);
    if (zapKindMask(src, 0xffe)) {
        src->type = type;
        if (src->get_kind() == 7)
            src->ival = Tuple::FixIval(src->get_ival(), type);
    }
    if (zapKindMask(t, 0x60)) {
        if (src->get_kind() == 3) {
            Tuple::ChangeToExtract(src);
            if (parent)
                Tuple::ReplaceSrc(parent, t, src);
        } else {
            // The value becomes the base of the memory operand.
            t->src = src;
            src->operandFlags |= 0xc0;
            Tuple::Free(leaf);
            src = t;
        }
    } else if (parent)
        Tuple::ReplaceSrc(parent, t, src);
    SymFree(def->dst->sym->base);
    Tuple::Free(def);
    TREE_CHANGED_DIRECT = 1;
    return src;
}

#pragma optimize("", on)

// FindLeafPrev and OptInsertUnary (0x1004cc20) as unary_insert.cpp proves them, kept out of line as in the original.
// Every caller passes OPNEG, so the linked build passes no opcode to OptInsertUnary.
__declspec(noinline) Tuple *Tuple::FindLeafPrev(Tuple *list, Tuple *leaf)
{
    Tuple *prev = 0;
    for (; list && list != leaf; list = list->next)
        prev = list;
    return prev;
}

static inline void Reinsert(Tuple *parent, Tuple *prev, Tuple *expr)
{
    if (prev)
        Tuple::InsertAfterLeaf(parent, prev, expr);
    else {
        expr->next = parent->src;
        parent->src = expr;
    }
}

__declspec(noinline) Tuple *OptInsertUnary(unsigned long, Tuple *src, Tuple *parent)
{
    Tuple *prev;
    if (parent) {
        prev = Tuple::FindLeafPrev(parent->src, src);
        Tuple::UnlinkSrc(parent, src);
    }
    Tuple *expr = OptTupMakeTmpUnary(0x516, src->type, src, 0, 0);
    if (parent)
        Reinsert(parent, prev, expr);
    return expr;
}

extern "C" void _ReadWriteBarrier(void);
#pragma intrinsic(_ReadWriteBarrier)
static __forceinline Tuple *DefinitionOf(tagSYM *sym)
{
    __assume(sym != 0);
    return sym->definition;
}

static __forceinline unsigned long OpcodeOf(Tuple *t)
{
    __assume(t != 0);
    return t->opcode;
}

// OptDistrib over a sum. The profile had the original's OptDistrib inlined at the OPMUL case below; there the store to
// TREE_CHANGED goes through the state's address, where OptDistrib's own names it directly, so the copy is written out.
static __forceinline int OptDistribSum(Tuple **pt, Tuple *parent)
{
    if (NoCodeGenPass.value && OPT_PASS == 1)
        return 0;
    Tuple *t = *pt;
    Tuple *factor = 0;
    Tuple *s;
    for (s = t->src; s; s = s->next) {
        if (s->opcode == OPADD)
            continue;
        if (!zapKindMask(s, 0x180) || factor)
            return 0;
        factor = s;
    }
    if (!factor)
        return 0;
    if (!OptIsLegalDistrib(factor, t))
        return 0;
    Tuple::UnlinkSrc(t, factor);
    Tuple *sum = t->src;
    Tuple::CopyDebugTags(sum, t);
    s = sum->src;
    sum->src = 0;
    Tuple *next;
    for (; s; s = next) {
        next = s->next;
        if (zapKindMask(s, 0xffe))
            s->operandFlags &= ~0x40;
        s->next = 0;
        Tuple *product = Tuple::MakeTmpBinary(t->opcode, t->type, s, Tuple::Copy(factor, Pool0), 0, 0);
        product->field_24 = 2;
        Tuple::AppendSrc(sum, product);
        OptConstFold(OptPeeps(product, sum), sum);
    }
    Tuple::Free(factor);
    TREE_CHANGED = 1;
    *pt = OptPeeps(t, parent);
    return 1;
}

// @ 0x1004c1f0 open 91% inline: the original inlines the OPMUL call to OptDistrib (profile); its bit tests use and where ours use test; it keeps more values in memory (one more slot), its block order is the profile's and its table has an entry for OPCMP
Tuple *OptTdCanonTree(Tuple *t, Tuple *parent)
{
    Tuple *src;
    unsigned char kind = t->kind;
    switch (kind) {
    case 1:
    case 2:
        if (zapKindMask(t, 0x6) && DefinitionOf(t->sym)
            && (OpcodeOf(DefinitionOf(t->sym)) == OPASSIGN || OpcodeOf(DefinitionOf(t->sym)) == OPLOAD))
            t = OptZapDummyAssign(t, parent);
        break;
    case 5:
    case 6:
        src = t->src;
        if (src && zapKindMask(src, 0x6) && DefinitionOf(src->sym)
            && (OpcodeOf(DefinitionOf(src->sym)) == OPASSIGN || OpcodeOf(DefinitionOf(src->sym)) == OPLOAD)) {
            t = OptZapDummyAssign(t, parent);
            if (parent && !zapKindMask(t, 0x60) && parent->opcode == OPLOAD)
                parent->opcode = MapOpcode(OPASSIGN);
        }
        break;
    case 12:
        src = t->src;
        switch (t->opcode) {
        case OPASSIGN:
            if (parent) {
                t = OptLiftSrc(t, parent);
                TREE_CHANGED = 1;
            }
            break;
        case OPCONVERT:
            t = OptPushShortConvert(t, parent);
            break;
        case OPNEG:
            if (src->opcode == OPADD) {
                t = OptLiftSrc(t, parent);
                Tuple *next;
                for (Tuple *s = t->src; s; s = next) {
                    next = s->next;
                    OptInsertUnary(OPNEG, s, t);
                }
                TREE_CHANGED = 1;
            }
            break;
        case OPMUL:
            OptDistribSum(&t, parent);
            break;
        case OPSHL:
            if (src->opcode == OPADD && OptDistrib(&t, OPADD, parent))
                break;
            // fall through: the rest of the shift rules
        case OPSHR:
            if (src->opcode == OPAND && OptDistrib(&t, OPAND, parent))
                break;
            if (src->opcode == OPOR && OptDistrib(&t, OPOR, parent))
                break;
            if (src->opcode == OPXOR)
                OptDistrib(&t, OPXOR, parent);
            break;
        case OPAND:
            if (OptDistrib(&t, OPOR, parent))
                break;
            OptDistrib(&t, OPXOR, parent);
            break;
        case OPOR:
            if (src->opcode == OPAND && !OptHasConst(src))
                OptDistrib(&t, OPAND, parent);
            break;
        case OPCMP:
            _ReadWriteBarrier();
            break;
        }
        break;
    }
    if (!zapKindMask(t, 0xffe)) {
        int changed = 0;
        Tuple *next;
        for (Tuple *s = t->src; s; s = next) {
            next = s->next;
            if (OptTdCanonTree(s, t) != s)
                changed = 1;
        }
        if (changed)
            return OptTdCanonTree(t, parent);
    }
    return t;
}
