// build: ltcg /O2 /Oy-
// Batch 6: rehashing the destination of an expression, and the availability calculation of the
// global data flow (globopt.obj, globdf.obj).
struct tagSYM;
struct tagBV;
enum tagMEMPOOL { MP_HEAP = 0 };

class TupleType {
public:
    unsigned bits;                                  // 0..11: the size, 12..16: the base type
    __forceinline TupleType() {}
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};

// The members of a tuple that these two functions use; src/include/tuple.h has the whole class.
#pragma pack(push, 4)
class Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    Tuple *next;                                    // +4
    int opcode;                                     // +8
    unsigned char kind;                             // +0xc
    unsigned char flags;                            // +0xd
    unsigned char field_e;                          // +0xe
    unsigned char condition;                        // +0xf
    TupleType type;                                 // +0x10
    int field_14;
    Tuple *prev;                                    // +0x18
    unsigned operandFlags;                          // +0x1c
    unsigned short line;                            // +0x20
    unsigned short field_22;
    union { int field_24; tagSYM *sym; };           // +0x24
    union {
        struct { int field_28, field_2c; };         // +0x28, +0x2c: of an instruction, the hash symbol of its value
        __int64 value;                              // +0x28: of a constant
    };
    Tuple *src;                                     // +0x30
    Tuple *dst;                                     // +0x34
    int field_38;
    int field_3c;                                   // +0x3c
    int field_40;
    int field_44;
    unsigned short intrinNum;                       // +0x48

    __forceinline Tuple(unsigned char k) : kind(k) {}
    void set_isGcPtrRef(unsigned char value);
    static Tuple *UseLeaf(Tuple *t);
    static Tuple *Copy(Tuple *t, tagMEMPOOL pool);
    static void Free(Tuple *t);
    static Tuple *UnlinkDst(Tuple *t, Tuple *dst);
    static void InsertAfter(Tuple *where, Tuple *t);
    static void AppendSrcMemRefRegs(Tuple *t, Tuple *src);
    static void AppendSrcInstrMemRefRegs(Tuple *t);
    static int CmpLeafs(Tuple *a, Tuple *b);
    static Tuple *ReplaceSrc(Tuple *t, Tuple *old, Tuple *leaf);
    static Tuple *ReplaceDst(Tuple *t, Tuple *old, Tuple *leaf);
    static Tuple *ReplaceAndUnlinkSrc(Tuple *t, Tuple *old, Tuple *leaf);
    static Tuple *FindUse(Tuple *t, Tuple **use);
    static Tuple *FindUseSym(Tuple *t, tagSYM *sym, Tuple **use);
    static Tuple *FindSrcSym(Tuple *t, tagSYM *sym);
    static Tuple *ChangeLeafType(Tuple *leaf, TupleType type);
    static unsigned char QuerySideEffectDst(Tuple *t);
    static unsigned char QuerySideEffectHelper(Tuple *t, unsigned char flags);
    static void ChangeSDSUtoSDMU(Tuple *t);
    static Tuple *MakeIntConst(TupleType type, __int64 value);
    static Tuple *MakeHshSym(unsigned long opcode, TupleType type, Tuple *a, Tuple *b);
};
#pragma pack(pop)

// The operand list of an expression: a chain of tuples.
struct SymDefList {
    char pad_0[0xc];
    Tuple *first;                                   // +0xc
};

// A node of a symbol's kill list.
struct SymKillNode {
    SymKillNode *next;                              // +0
    char pad_4[4];
    tagSYM *sym;                                    // +8
};

// One 64-bit chunk of a sparse bit vector.
#pragma pack(push, 4)
struct BvNode {
    unsigned base;                                  // +0
    unsigned __int64 bits;                          // +4
    BvNode *next;                                   // +0xc
};
#pragma pack(pop)

struct BvList {
    BvNode *head;                                   // +0
};

// A node of the symbol chain that hangs off tagSYM::field_c.
struct SymChain {
    char pad_0[0x10];
    SymChain *next;                                 // +0x10
    char pad_14[0x10];
    int field_24;                                   // +0x24
    int field_28;                                   // +0x28
};

// What these functions read of a symbol. Offsets are the ones the disassembly uses.
struct tagSYM {
    char pad_0[8];
    unsigned char field_8;                          // +8: kind
    char pad_9[1];
    unsigned char field_a;                          // +0xa: flags
    char pad_b[1];
    void *field_c;                                  // +0xc: the symbol's info
    tagSYM *field_10;                               // +0x10: the next part of the same variable
    char pad_14[4];
    void *field_18;                                 // +0x18
    SymDefList *field_1c;                           // +0x1c: the operands of the expression
    unsigned field_20;                              // +0x20: a type-like key
    int field_24;                                   // +0x24
    int field_28;                                   // +0x28
    int field_2c;                                   // +0x2c
    char pad_30[0xa];                               // +0x30..0x39
    unsigned short field_3a;                        // +0x3a: flags
    SymKillNode *field_3c;                          // +0x3c
    char pad_40[8];
    BvList *field_48;                               // +0x48
    char pad_4c[4];
    unsigned field_50;                              // +0x50
};

// A set of memory locations is a tree: each node holds a list of leaves, and a leaf
// tagged 0xc holds the list of child nodes.
struct tagPAS;
struct PasLeaf {
    char pad_0[8];
    unsigned char field_8;                          // +8: tag, 0xc for a child list
    char pad_9[7];
    PasLeaf *field_10;                              // +0x10: next leaf of the list
    char pad_14[0x24];
    tagPAS *children;                               // +0x38
};

struct tagPAS {
    tagPAS *next;                                   // +0
    PasLeaf *leaves;                                // +4
};

// The two kinds of tuple that these functions make.
class SymTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    __forceinline SymTuple() : Tuple(2) {}
};
class OpTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    __forceinline OpTuple() : Tuple(0xc) {}
};
inline void *__cdecl operator new(unsigned, void *p) { return p; }

class IndirMap {
public:
    void AddIndir(Tuple *t);
};

// The compiler's state in the thread's block.
struct ThreadState {
    char pad_8[0x7ac - 8];
    Tuple *freeSymTuples;                           // 0x7ac
    char pad_7b0[0x7fc - 0x7b0];
    Tuple *freeOpTuples;                            // 0x7fc
    char pad_800[0xdcbc - 0x800];
    unsigned short line;                            // 0xdcbc: the line of the instructions being made
    char pad_dcbe[0xdd8c - 0xdcbe];
    tagBV *field_dd8c;                              // 0xdd8c
    char pad_dd90[4];
    tagBV *field_dd94;                              // 0xdd94
    char pad_dd98[0xdde0 - 0xdd98];
    unsigned char field_dde0;                       // 0xdde0
    char pad_dde1[0xde08 - 0xdde1];
    tagBV *field_de08;                              // 0xde08
    tagBV *field_de0c;                              // 0xde0c
    char pad_de10[0xde40 - 0xde10];
    Tuple *field_de40;                              // 0xde40: the most recently created expression tuple
    char pad_de44[8];
    unsigned field_de4c;                            // 0xde4c
    char pad_de50[0xe2b4 - 0xde50];
    Tuple *sources[0x200];                          // 0xe2b4: the source operands of the key being made
    char pad_eab4[8];
    IndirMap *indirMap;                             // 0xeabc
};
__declspec(thread) struct {
    char field_0[8];
    ThreadState state;
} tls_0;

extern const unsigned __int64 BIT_masks[];          // ?BIT_masks@@3QB_KB


void *__cdecl memset(void *, int, unsigned);
char *__fastcall getmem(unsigned pool, unsigned size);
void __fastcall HshInsertKill(tagSYM *sym, tagSYM *kill);
void __fastcall HshAddToKillList(tagSYM *sym, tagSYM *kill);
tagPAS *__fastcall ItfGetPas(unsigned index);
tagSYM *__fastcall HshEnterAssign(Tuple *t, unsigned char flag);
void __fastcall GCSetPtrRefTuple(Tuple *t);
void __fastcall SymFree(tagSYM *sym);
unsigned char __fastcall LoptIsRegionConstant(Tuple *t);
unsigned char __fastcall SbvTestBit(tagBV *bv, unsigned long bit);
void __fastcall SbvSetBit(tagBV *bv, unsigned long bit);
unsigned long __fastcall MapOpcode(unsigned long op);

// Tuple::line and field_22 share the 32-bit word at +0x20, which the code reads whole.
static __forceinline int &word20(Tuple *t)
{
    return *(int *)&t->line;
}

static __forceinline void AddKill(tagSYM *operand, tagSYM *sym)
{
    SymKillNode *kill = operand->field_3c;
    while (kill) {
        if (kill->sym == sym)
            return;
        kill = kill->next;
    }
    HshInsertKill(operand, sym);
}

// The kind, read into a register before it is compared.
static __forceinline unsigned char KindOf(Tuple *t)
{
    unsigned char kind = t->kind;
    __assume(kind <= 0x40);
    return kind;
}

// Whether the kind of t is in the set, as the mask that is left of it.
static __forceinline unsigned KindIn(Tuple *t, unsigned kinds)
{
    unsigned mask = (1u << t->kind) & kinds;
    if (!mask)
        return 0;
    return mask;
}

// The leaf as an operand: a copy when it is one already.
static __forceinline Tuple *AsOperand(Tuple *leaf)
{
    if (KindIn(leaf, 0xffe)) {
        if (leaf->operandFlags & 0x40)
            leaf = Tuple::Copy(leaf, MP_HEAP);
        leaf->operandFlags |= 0x40;
    }
    return leaf;
}

template<class T, unsigned Size> static __forceinline Tuple *Allocate(Tuple *&freeList)
{
    Tuple *t = freeList;
    if (t) {
        freeList = t->next;
        memset(t, 0, Size);
    } else {
        t = (Tuple *)getmem(0, Size);
    }
    __assume(t != 0);
    t->field_e |= 1;
    return ::new(t) T;
}

// Tuple::MakeSym with the opcode of a symbol leaf.
static __forceinline Tuple *MakeSymLeaf(TupleType type, tagSYM *sym)
{
    Tuple *t = Allocate<SymTuple, 0x2c>(tls_0.state.freeSymTuples);
    t->opcode = 0x4fc;
    t->type = type;
    t->sym = sym;
    return t;
}

// Tuple::MakeUnary (0x100da230) for an assignment.
static __forceinline Tuple *MakeAssign(TupleType type, Tuple *dst, Tuple *src,
                                       void (__fastcall *insert)(Tuple *, Tuple *), Tuple *where)
{
    Tuple *t = Allocate<OpTuple, 0x40>(tls_0.state.freeOpTuples);
    t->flags |= 1;
    t->opcode = MapOpcode(0x510);
    t->type = type;
    t->dst = AsOperand(dst);
    t->src = AsOperand(src);
    if (!(((unsigned short)t->dst->type.bits ^ (unsigned short)t->src->type.bits) & 0xfff) && !word20(t->dst))
        word20(t->dst) = word20(t->src);
    Tuple::AppendSrcInstrMemRefRegs(t);
    if (insert)
        insert(where, t);
    t->line = tls_0.state.line;
    GCSetPtrRefTuple(t);
    return t;
}

// Tuple::ReplaceDst, inlined, for a leaf that stands in the list itself.
static __forceinline void ReplaceDstLeaf(Tuple *t, Tuple *old, Tuple *leaf)
{
    Tuple *use = Tuple::UseLeaf(leaf);
    use->next = old->next;
    old->next = use;
    Tuple::UnlinkDst(t, old);
    if (KindIn(use, 0x60) && !(use->operandFlags & 0x8000))
        Tuple::AppendSrcMemRefRegs(t, use);
    GCSetPtrRefTuple(t);
    Tuple::Free(old);
}

// The new symbol stands for a region constant too, unless it is known not to.
static __forceinline void MarkRegionConstant(tagSYM *sym)
{
    if (tls_0.state.field_dde0)
        sym->field_3a |= 2;
    SbvSetBit(tls_0.state.field_dd94, sym->field_20);
}

static __forceinline unsigned char TestBit(BvList *bv, unsigned bit)
{
    unsigned base = bit & ~63u;
    for (BvNode *node = bv->head; node; node = node->next)
        if (node->base >= base) {
            if (node->base != base)
                return 0;
            return (node->bits & BIT_masks[bit & 63]) != 0;
        }
    return 0;
}

static __forceinline bool IsPlainVariable(Tuple *t)
{
    return ((1u << t->kind) & 6) && t->sym->field_8 == 3 && !t->sym->field_18;
}

// The value that t computes is known as the hash symbol sym: t defines the symbol, and an assignment after it copies
// the symbol to the old destination.
// @ 0x100a6410 open 83% frame: the original's frame is 8-aligned (frame align on) and its rare blocks are moved away; written again from its code, not proven yet
void __fastcall GoptRehashDst(tagSYM *sym, Tuple *t, TupleType type, unsigned char flag)
{
    Tuple *dst = t->dst;

    for (Tuple *leaf = sym->field_1c->first; leaf; leaf = leaf->next) {
        if (KindIn(leaf, 6)) {
            AddKill(leaf->sym, sym);
        } else if (KindIn(leaf, 0x60)) {
            AddKill(leaf->sym, sym);
        } else if (leaf->kind == 0xb) {
            tagPAS *parent = 0;
            tagPAS *pas = ItfGetPas(leaf->field_24);
            while (pas) {
                PasLeaf *member = pas->leaves;
                if (member->field_8 == 0xc) {
                    parent = pas;
                    pas = member->children;
                    if (!pas) {
                        pas = parent->next;
                        parent = 0;
                        continue;
                    }
                    member = pas->leaves;
                }
                do {
                    HshAddToKillList((tagSYM *)member, sym);
                    member = member->field_10;
                } while (member);
                pas = pas->next;
                if (!pas && parent) {
                    pas = parent->next;
                    parent = 0;
                }
            }
        }
    }

    if (dst->sym == sym)
        return;

    Tuple *value = MakeSymLeaf(type, sym);
    if (dst->sym->field_a & 0x40) {
        value->set_isGcPtrRef(1);
        sym->field_a |= 0x40;
    }

    if (KindIn(dst, 6) && dst->sym->field_18) {
        // A temporary with one use: the use reads the hash symbol instead.
        tagSYM *temp = (tagSYM *)dst->sym->field_c;
        Tuple *use;
        Tuple *user = Tuple::FindUseSym(t, t->dst->sym, &use);
        ReplaceDstLeaf(t, dst, value);
        TupleType useType = use->type;
        Tuple *leaf = Tuple::ReplaceAndUnlinkSrc(user, use, value);
        Tuple::Free(use);
        Tuple::ChangeLeafType(leaf, useType);
        if (!temp->field_3c && !temp->field_48)
            SymFree(temp);
        return;
    }

    tagSYM *valueSym = value->sym;
    unsigned flags;
    if ((dst->sym->field_3a & 2) && !((flags = valueSym->field_3a) & 2) && tls_0.state.field_dd8c &&
        !SbvTestBit(tls_0.state.field_dd8c, valueSym->field_20)) {
        if (tls_0.state.field_dde0)
            valueSym->field_3a = (unsigned short)(flags | 2);
        SbvSetBit(tls_0.state.field_dd94, valueSym->field_20);
    } else if (tls_0.state.field_dd94 && LoptIsRegionConstant(dst)) {
        if (!SbvTestBit(tls_0.state.field_dd8c, valueSym->field_20))
            MarkRegionConstant(valueSym);
    }

    // An assignment that follows takes the value too, and the copy goes behind it.
    Tuple *from = value;
    Tuple *where = t;
    if (flag) {
        Tuple *next = t->next;
        if (next->opcode == 0x510 && KindIn(next->dst, 6) && !Tuple::CmpLeafs(dst, next->src) &&
            !Tuple::QuerySideEffectDst(next->dst)) {
            Tuple::ReplaceSrc(next, next->src, value);
            HshEnterAssign(next, 1);
            from = next->dst;
            where = next;
        }
    }

    Tuple *copy = MakeAssign(type, dst, from, Tuple::InsertAfter, where);
    ReplaceDstLeaf(t, dst, value);
    HshEnterAssign(copy, 1);
    tls_0.state.field_de40 = t->next;

    Tuple *to = copy->dst;
    from = copy->src;
    if (IsPlainVariable(to) && IsPlainVariable(from)) {
        if (((unsigned char *)to->sym->field_c)[0xb] & 4)
            ((unsigned char *)copy->src->sym->field_c)[0xb] |= 4;
    }

    if (t->opcode >= 0x53f && (t->opcode == 0x540 || t->opcode <= 0x544))
        ((unsigned char *)copy)[0x25] = 1;

    if ((1u << to->kind) & 6) {
        tagSYM *toSym = to->sym;
        if (toSym->field_1c && toSym->field_48 && TestBit(toSym->field_48, sym->field_20) &&
            Tuple::FindSrcSym(t, toSym))
            ((unsigned char *)copy)[0x25] = 0xe;
    }
}

// ---------------------------------------------------------------------------
// GoptRehashLexicalHelper: rehash the expression of one instruction into the
// value hash table.
// ---------------------------------------------------------------------------

struct tagHASHENTRY {
    char pad_0[0x10];
    tagSYM *sym;                                    // +0x10
};

struct tagINTR_INFO {
    unsigned __int64 flags;                         // 0x40: the result can be shared
    char pad_8[0x10];
};

extern TupleType g_103e7930;                        // the type of the integer constants made here
extern const tagINTR_INFO Intrin_attrs[];           // ?Intrin_attrs@@3QBUtagINTR_INFO@@B

void __cdecl HshMakeSrcList(unsigned count, ...);
tagSYM *__cdecl HshEnterSrcList(unsigned long opcode, TupleType type, unsigned count, ...);
unsigned __fastcall HshGetLeafVal(Tuple *t);
tagHASHENTRY *__fastcall HshFindEntry(unsigned hash, unsigned long opcode, TupleType type);
tagHASHENTRY *__fastcall HshInsertEntry(unsigned hash, unsigned long opcode, TupleType type);
tagSYM *__fastcall HshEnterAssertion(unsigned long opcode, TupleType type, Tuple *a, Tuple *b);
tagSYM *__fastcall HshEnterLocal(unsigned long opcode, TupleType type);
tagSYM *__fastcall HshEnter(unsigned long opcode, TupleType type, Tuple *a, Tuple *b);
Tuple *__fastcall HshOperand(Tuple *t);
tagSYM *__fastcall HshEnterArgList(Tuple *t);
Tuple *__fastcall GoptConvertConstant(Tuple *t, TupleType type, Tuple *user);
void __fastcall HshUpdateKillLists(tagSYM *sym);
void __fastcall SbvMinus(tagBV *dst, tagBV *src);
void __fastcall SbvOr(tagBV *dst, tagBV *src);
void __fastcall GoptKillExpr(tagSYM *sym, tagSYM *first);
int __fastcall MscCanCSEIntrin(unsigned short intrinsic, Tuple *t);
int __fastcall MscWantToCSEIntrin(Tuple *t);
unsigned long __fastcall HshGetAssertionOpcode(unsigned char condition);

static __forceinline ThreadState *State()
{
    ThreadState *state = &tls_0.state;
    __assume(state != 0);
    return state;
}

// The assertions that a comparison is true, by condition: 0x53f..0x544.
static __forceinline bool IsAssertion(unsigned long opcode)
{
    return opcode >= 0x53f && opcode <= 0x544;
}

// HshGetAssertionOpcode (0x10164f90), inlined.
static __forceinline unsigned long AssertionOpcode(unsigned char condition)
{
    switch (condition) {
    case 5: return 0x543;
    case 4: return 0x542;
    case 3: return 0x541;
    case 2: return 0x540;
    case 1: return 0x53f;
    default: return 0x544;
    }
}

// HshEnterLocal (0x100a4ae0), inlined.
static __forceinline tagSYM *EnterLocal(unsigned long opcode, TupleType type)
{
    unsigned sum = opcode + (type.bits & 0xfff);
    for (int i = 0; State()->sources[i]; ++i)
        sum += HshGetLeafVal(State()->sources[i]);
    unsigned slot = sum % 101;
    tagHASHENTRY *entry = HshFindEntry(slot, opcode, type);
    if (!entry)
        entry = HshInsertEntry(slot, opcode, type);
    entry->sym->field_1c = (SymDefList *)entry;
    return entry->sym;
}

// Whether an operand can be part of an expression in the table: not a register that is used up here.
static __forceinline bool IsHashOperand(Tuple *leaf)
{
    unsigned char kind = KindOf(leaf);
    if (kind == 2 || kind == 1) {
        if (leaf->operandFlags & 0x80)
            return false;
        return true;
    }
    if (kind <= 8)
        return true;
    return false;
}

// @ 0x100a5840 open 89% frame: the original's frame is 8-aligned (frame align on) and its rare blocks are moved away; written again from its code, not proven yet
void __fastcall GoptRehashLexicalHelper(Tuple *t, unsigned char a, unsigned char b,
                                        unsigned char c, unsigned char d)
{
    Tuple *use = 0;

    // The addresses of the memory operands are rehashed first.
    for (Tuple *leaf = t->src; leaf; leaf = leaf->next) {
        if (KindIn(leaf, 0x60)) {
            TupleType type = leaf->type;
            Tuple *offset = Tuple::MakeIntConst(g_103e7930, (unsigned)leaf->field_28);
            HshMakeSrcList(2, leaf->src, offset);
            tagSYM *sym = HshEnterLocal(0x4fe, type);
            if (!(offset->operandFlags & 0x40))
                Tuple::Free(offset);
            if (leaf->sym != sym) {
                leaf->sym = sym;
                HshAddToKillList(leaf->src->sym, sym);
                State()->indirMap->AddIndir(leaf);
            }
        }
    }
    for (Tuple *leaf = t->dst; leaf; leaf = leaf->next) {
        if (KindIn(leaf, 0x60)) {
            TupleType type = leaf->type;
            Tuple *offset = Tuple::MakeIntConst(g_103e7930, (unsigned)leaf->field_28);
            tagSYM *sym = HshEnter(0x4fe, type, leaf->src, offset);
            if (!(offset->operandFlags & 0x40))
                Tuple::Free(offset);
            if (leaf->sym != sym) {
                leaf->sym = sym;
                HshAddToKillList(leaf->src->sym, sym);
                State()->indirMap->AddIndir(leaf);
            }
        }
    }

    switch (t->kind) {
    case 0xc:
        break;

    case 0x12:
        if (((Intrin_attrs[t->intrinNum].flags & 0x40) || MscCanCSEIntrin(t->intrinNum, t)) &&
            MscWantToCSEIntrin(t) && t->dst && !Tuple::QuerySideEffectDst(t->dst))
            GoptRehashDst(HshEnterArgList(t), t, t->type, b);
        // fall through
    case 0xd:
    case 0xe:
    case 0x15:
        if (t->dst && KindIn(t->dst, 6) && t->dst->sym->field_18) {
            Tuple::FindUse(t, &use);
            if (use->operandFlags & 0x80)
                Tuple::ChangeSDSUtoSDMU(t);
        }
        return;

    default:
        return;
    }

    unsigned long opcode = t->opcode;
    if (opcode == 0x50d)
        return;

    if (opcode == 0x510) {
        Tuple *dst = t->dst;
        if (c && KindIn(dst, 6) && dst->sym->field_18) {
            // An assignment to a temporary with one use: the use reads the hash symbol of the value.
            tagSYM *temp = dst->sym;
            Tuple *user = Tuple::FindUse(t, &use);
            Tuple *value = Tuple::MakeHshSym(0x51a, t->type, HshOperand(t->src), 0);
            tagSYM *valueSym = value->sym;
            Tuple::ReplaceDst(t, t->dst, value);
            TupleType useType = use->type;
            Tuple *leaf = Tuple::ReplaceSrc(user, use, value);
            Tuple::ChangeLeafType(leaf, useType);
            if (valueSym != leaf->sym)
                leaf->sym->field_1c = valueSym->field_1c;
            tagSYM *owner = (tagSYM *)temp->field_c;
            if (!owner->field_3c && !owner->field_48)
                SymFree(owner);
            HshEnterAssign(t, 1);
            HshUpdateKillLists(leaf->sym);
            return;
        }
        HshEnterAssign(t, 1);
        return;
    }

    if (opcode == 0x53e) {
        if (!t->field_2c)
            t->field_2c = (int)HshEnter(0x53e, t->type, t->src, t->src->next);
        return;
    }

    if (Tuple::QuerySideEffectHelper(t, 1))
        return;

    if (opcode == 0x53d) {
        if (t->field_2c) {
            // The comparison is shared already: the assertion of the branch or conditional move that reads it.
            Tuple *leaf;
            Tuple *user = Tuple::FindUseSym(t, t->dst->sym, &leaf);
            unsigned char condition =
                KindOf(user) == 0x10 ? (unsigned char)user->field_3c : (unsigned char)(user->condition & 0x1f);
            unsigned long assertion = AssertionOpcode(condition);
            TupleType type = t->type;
            Tuple *left = t->src;
            Tuple *right = left->next;
            if (IsAssertion(assertion)) {
                t->field_2c = (int)HshEnterAssertion(assertion, type, left, right);
            } else {
                HshMakeSrcList(2, left, right);
                t->field_2c = (int)HshEnterLocal(assertion, type);
            }
            return;
        }

        use = Tuple::FindUse(t, &use);
        if (Tuple::QuerySideEffectHelper(use, 1))
            return;
        unsigned long assertion = HshGetAssertionOpcode((unsigned char)use->field_3c);
        use->field_2c = (int)HshEnter(assertion, t->type, t->src, t->src->next);
        TupleType type = use->type;
        unsigned long useOpcode = use->opcode;
        Tuple *left = HshOperand(t->src);
        Tuple *right = HshOperand(t->src->next);
        Tuple *whenTrue = HshOperand(use->src->next);
        Tuple *whenFalse = HshOperand(use->src->next->next);
        GoptRehashDst(HshEnterSrcList(useOpcode, type, 6, left, right, whenTrue, whenFalse,
                                      Tuple::MakeIntConst(g_103e7930, (int)(unsigned char)use->field_3c),
                                      Tuple::MakeIntConst(g_103e7930, t->type.bits)),
                      use, type, b);
        return;
    }

    Tuple *dst = t->dst;
    if (KindIn(dst, 6) && dst->sym->field_18 && !a)
        return;

    // x - constant is x + -constant.
    if (t->opcode == 0x52d && (dst->type.bits & 0x1f000) == 0x1000 && KindOf(t->src->next) == 7) {
        Tuple *constant = t->src->next;
        constant->value = -constant->value;
        GoptConvertConstant(t->src->next, t->type, 0);
        opcode = 0x52c;
        t->opcode = MapOpcode(opcode);
    }

    TupleType type = dst->type;
    Tuple *left = t->src;
    Tuple *right = 0;
    if (!left || !IsHashOperand(left)) {
        left = 0;
    } else {
        right = left->next;
        if (right && KindOf(right) != 7 && !IsHashOperand(right))
            right = 0;
    }

    tagSYM *sym;
    if (IsAssertion(opcode)) {
        sym = HshEnterAssertion(opcode, type, left, right);
    } else {
        HshMakeSrcList(2, left, right);
        sym = EnterLocal(opcode, type);
    }

    tagSYM *oldDst = t->dst->sym;
    GoptRehashDst(sym, t, type, b);
    if (!d || t->dst->sym == oldDst || !oldDst->field_48)
        return;
    if (oldDst->field_50 == tls_0.state.field_de4c)
        return;

    // The symbol that t no longer defines, and what overlaps it, stop being available.
    SbvMinus(tls_0.state.field_de08, (tagBV *)oldDst->field_48);
    if (tls_0.state.field_de0c)
        SbvOr(tls_0.state.field_de0c, (tagBV *)oldDst->field_48);
    tagSYM *first = (tagSYM *)oldDst->field_c;
    oldDst->field_50 = tls_0.state.field_de4c;
    for (tagSYM *part = first; part; part = part->field_10) {
        if (part != oldDst && part->field_28 < oldDst->field_24 + oldDst->field_28 &&
            oldDst->field_28 < part->field_24 + part->field_28)
            GoptKillExpr(part, first);
    }
}

// ---------------------------------------------------------------------------
// GdfCalcAvail: the availability sets of a range of basic blocks (globdf.obj).
// ---------------------------------------------------------------------------

struct tagBV {
    BvNode *head;                                   // +0
    signed char width;                              // +4: the node size class
};

struct tagBLOCK {
    tagBLOCK *next;                                 // +0
    char pad_4[4];
    void *field_8;                                  // +8: a chain of instructions
    char pad_c[4];
    void *field_c;                                  // +0xc: a chain
    char pad_10[8];
    unsigned field_18;                              // +0x18: flags
    char pad_1c[0x28];
    tagBV *field_44;                                // +0x44
    tagBV *field_48;                                // +0x48
    char pad_4c[4];
    tagBV *field_50;                                // +0x50
    tagBV *field_54;                                // +0x54
    char pad_58[0x54];
    void *field_ac;                                 // +0xac
    char pad_b0[8];
    int field_b8;                                   // +0xb8
};

// A node of one of the chains an instruction keeps.
struct AvailNode {
    AvailNode *next;                                // +0
    char pad_4[8];
    AvailNode *field_c;                             // +0xc
    char pad_10[0xa8];
    int field_b8;                                   // +0xb8
};

// An instruction of a block's chain.
struct InstrNode {
    InstrNode *next;                                // +0
    char pad_4[4];
    tagBLOCK *field_8;                              // +8
};

BvNode *__fastcall SbvAlloc(tagBV *bv);
void __fastcall SbvFreeNode(tagBV *bv, BvNode *node);
void __fastcall SbvCopy(tagBV *dst, tagBV *src);
void __fastcall SbvAnd(tagBV *dst, tagBV *src);
void __fastcall SbvSetAll(tagBV *dst, void *sym);
tagBV *__fastcall BvAllocPbv(int pool);

void __fastcall GdfCalcAvail(tagBLOCK *a, tagBLOCK *b);

