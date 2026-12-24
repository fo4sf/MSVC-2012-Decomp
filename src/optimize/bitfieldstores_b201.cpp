// A store that changes one byte, word or dword of a memory operand and keeps the rest, x = x & mask | value, becomes a
// store of that part alone.
enum TyBaseType {};
enum TyFEAlign {};
struct tagBLOCK;
class Tuple;
class TupleType {
public:
    union { unsigned bits; unsigned short size : 12; };
    unsigned BaseType() const { return bits >> 12 & 0x1f; }
    TupleType() {}
    TupleType(TyBaseType base, unsigned short size, TyFEAlign align) { Init(base, size, align); }
    TupleType(const TupleType &other) : bits(other.bits) {}
private:
    void Init(TyBaseType, unsigned short, TyFEAlign);
};
struct tagSYM {
    char field_0[8];
    unsigned char kind;                             // 8
};
class Tuple {
public:
    void *field_0;
    Tuple *next;
    int opcode;
    unsigned char kind;
    unsigned char flags;
    unsigned char field_e;
    unsigned char condition;
    TupleType type;                                 // 0x10
    int field_14;
    Tuple *prev;
    tagBLOCK *block;
    int line;
    tagSYM *sym;                                    // 0x24
    __int64 value;                                  // 0x28, of a constant
    Tuple *src;                                     // 0x30
    Tuple *dst;

    static __int64 FixIval(__int64, TupleType);
    static Tuple *UnlinkSrc(Tuple *, Tuple *);
    static Tuple *ReplaceSrc(Tuple *, Tuple *, Tuple *);
    static Tuple *MakeIntConst(TupleType, __int64);
};
enum { KIND_SYM = 2, KIND_INDIR = 6, KIND_CONST = 7 };
enum { OP_PAREN = 0x510, OP_SHL = 0x530, OP_AND = 0x531, OP_OR = 0x532 };

struct ThreadState {
    char field_0[0x123ec];
    int field_123ec;                                // the thread's 0x123f4
};
extern __declspec(thread) ThreadState tls_8;

int OptAreEqualTrees(Tuple *, Tuple *);
void OptModifyAddr(Tuple *, int, long);
void OptChangeDstType(Tuple *, TupleType);
Tuple *OptInsertConvert(Tuple *, Tuple *, TupleType);

// The accessors read the field anew at each use, as the original does; the volatile reads below serve the same end.
static __forceinline bool IsConst(Tuple *t)
{
    unsigned char kind = t->kind;
    __assume(t != 0);
    return kind == KIND_CONST;
}

static __forceinline __int64 ValueOf(Tuple *t)
{
    __int64 bits = t->value;
    __assume(t != 0);
    return bits;
}

// Not the variables the compiler keeps in registers of its own.
static __forceinline bool IsStorable(Tuple *target)
{
    __assume(target != 0);
    unsigned char kind = target->kind;
    if (kind == KIND_INDIR)
        return true;
    if (kind != KIND_SYM)
        return false;
    unsigned char symKind = target->sym->kind;
    return symKind != 4 && symKind != 3 && symKind != 5 && symKind != 6;
}

// Which part of the operand the mask clears: its offset and its size, a byte, word or dword.
static __forceinline bool FindClearedPart(__int64 mask, TupleType type, int size, int &offset, int &bytes)
{
    int i;
    __int64 byte = Tuple::FixIval(0xff, type);
    for (i = 0; i < size; i++) {
        if (Tuple::FixIval(~byte, type) == mask) {
            offset = i;
            bytes = 1;
            return true;
        }
        byte <<= 8;
        byte = Tuple::FixIval(byte, type);
    }
    __int64 word = 0xffff;
    for (i = 0; i < size; i += 2) {
        if (Tuple::FixIval(~word, type) == mask) {
            offset = i;
            bytes = 2;
            return true;
        }
        word <<= 16;
        word = Tuple::FixIval(word, type);
    }
    __int64 dword = 0xffffffff;
    for (i = 0; i < size; i += 4) {
        if (Tuple::FixIval(~dword, type) == mask) {
            offset = i;
            bytes = 4;
            return true;
        }
        dword <<= 32;
        dword = Tuple::FixIval(dword, type);
    }
    return false;
}

// With the block order, `frame align pad`, `spill k0x510`, `spill k0` and a few registers forced, two things still differ:
// the original keeps the slot of the new type's temporary in that of `tree` (c2force: the temporary is live from the start,
// because nothing sets it before Init), and it stores `mask` in the AND case after clearing `value`, not at the load.
// @ 0x10170680 open 97% regalloc: the temporary TupleType has a stack slot of its own, mask is stored at its load; layout: the rest is register choices and the block order, which forcing gives
Tuple *OptBitfieldStores(Tuple *t, Tuple **address)
{
    ThreadState *state = &tls_8;
    __assume(state != 0);
    if (state->field_123ec)
        return 0;
    if (!IsStorable(*address))
        return 0;

    Tuple *tree = t->src;
    Tuple *parent = tree;
    Tuple *load;
    Tuple *mask;
    Tuple *value;
    __int64 valueBits;
    if (tree->opcode == OP_AND) {
        load = tree->src;
        Tuple *constant = load->next;
        if (constant->next)
            return 0;
        value = 0;
        valueBits = 0;
        mask = constant;
    } else if (tree->opcode == OP_OR) {
        Tuple *masked = tree->src;
        value = masked->next;
        if (!value || value->next)
            return 0;
        if (masked->opcode != OP_AND)
            return 0;
        load = masked->src;
        mask = load->next;
        if (!mask || mask->next)
            return 0;
        while (value->opcode == OP_PAREN) {
            parent = value;
            value = value->src;
        }
        valueBits = -1;
        if (value->kind == KIND_CONST) {
            valueBits = value->value;
        } else if (value->opcode == OP_AND) {
            Tuple *operand = value->src;
            if (IsConst(operand->next))
                valueBits = ValueOf(*(Tuple *volatile *)&operand->next);
        } else if (value->opcode == OP_SHL) {
            Tuple *shifted = value->src;
            Tuple *count = shifted->next;
            if (IsConst(count) && shifted->opcode == OP_AND) {
                shifted = shifted->src;
                if (IsConst(shifted->next))
                    valueBits = ValueOf(*(Tuple *volatile *)&shifted->next) << ValueOf(count);
            }
        }
    } else {
        return 0;
    }

    if (!OptAreEqualTrees(*address, load))
        return 0;
    if (mask->kind != KIND_CONST)
        return 0;
    int size = load->type.size;
    TupleType type = load->type;
    __int64 kept = mask->value;
    if (kept & valueBits)
        return 0;
    int offset;
    int bytes;
    if (!FindClearedPart(kept, type, size, offset, bytes))
        return 0;

    Tuple *stored;
    if (!value) {
        stored = Tuple::MakeIntConst(t->type, 0);
    } else if (value->kind == KIND_CONST) {
        value->value >>= offset * 8;
        value->value = Tuple::FixIval(value->value, value->type);
        stored = value;
        Tuple::UnlinkSrc(parent, stored);
    } else if (offset) {
        if (value->opcode != OP_SHL)
            return 0;
        stored = value->src;
        if (stored->next->kind != KIND_CONST || stored->next->value != offset * 8)
            return 0;
        Tuple::UnlinkSrc(value, stored);
    } else {
        stored = value;
        Tuple::UnlinkSrc(parent, stored);
    }
    Tuple::ReplaceSrc(t, tree, stored);
    OptModifyAddr(*address, bytes, offset);
    t->type = TupleType((TyBaseType)t->type.BaseType(), bytes, (TyFEAlign)0);
    OptChangeDstType(t->dst, t->type);
    OptInsertConvert(t->src, t, TupleType((TyBaseType)t->type.BaseType(), bytes, (TyFEAlign)0));
    return t;
}
