// build: ltcg
// What the assertions that reach a point say about a condition.
// @ 0x100a3fc0 open 92% layout: with frame align pad, ftail L13#2..#5 and L21#2..#5 off, swap 152 and 182 and the original's block order forced, only one extra reload (mov ecx, [ebp-4]) before the last jmp of each key loop's cold case is left
class Tuple;
struct tagSYM;

class TupleType {
public:
    unsigned bits;                  // 0..11: size, 12..16: base type
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};
#pragma pack(push, 4)
struct tagSBV {
    unsigned long firstBit;
    unsigned __int64 bits;          // +4
    tagSBV *next;                   // +0xc
};
#pragma pack(pop)
struct tagBV {
    tagSBV *head;
};
class Tuple {
public:
    char pad_0[4];
    Tuple *next;                    // +4
    char pad_8[4];
    unsigned char kind;             // +0xc
    char pad_d[0x17];
    tagSYM *sym;                    // +0x24
    __int64 value;                  // +0x28
};
struct tagHSH {
    char pad_0[4];
    unsigned long opcode;           // +4
    TupleType type;                 // +8
    Tuple *srcs;                    // +0xc
};
struct tagSYM {
    char pad_0[0x1c];
    tagHSH *hsh;                    // +0x1c
    unsigned long key;              // +0x20
    char pad_24[4];
    unsigned field_28;              // +0x28
};
struct tagHASHENTRY {
    char pad_0[0x10];
    tagSYM *sym;                    // +0x10
};

// The compiler's state in the thread's block.
struct ThreadState {
    char pad_0[0xe2ac];
    Tuple *sources[0x200];          // +0xe2ac: the source operands of the key being made
};
__declspec(thread) struct {
    char field_0[8];
    ThreadState state;
} tls_0;

extern const unsigned __int64 BIT_masks[];

extern const unsigned long g_100168f4[], g_10016904[], g_10016914[], g_1001691c[], g_1001692c[], g_10016934[];

// These two are matched in hash.cpp. They stand here because the function below counts on the registers that they
// leave alone.
__declspec(noinline) const unsigned long *HshGetTrueAssertionOpcodeTable(unsigned long opcode)
{
    switch (opcode) {
        case 0x543: return g_100168f4;
        case 0x542: return g_1001692c;
        case 0x541: return g_10016914;
        case 0x540: return g_1001691c;
        case 0x53f: return g_10016934;
        default: return g_10016904;
    }
}
__declspec(noinline) const unsigned long *HshGetFalseAssertionOpcodeTable(unsigned long opcode)
{
    switch (opcode) {
        case 0x543: return g_1001692c;
        case 0x542: return g_100168f4;
        case 0x541: return g_10016904;
        case 0x540: return g_10016934;
        case 0x53f: return g_1001691c;
        default: return g_10016914;
    }
}
void __cdecl HshMakeSrcList(unsigned count, ...);
tagHASHENTRY *HshFindEntry(unsigned hash, unsigned long opcode, TupleType type);

static __forceinline tagSBV *GetNode(tagBV *bv, unsigned long bit)
{
    unsigned long first = bit & ~63UL;
    for (tagSBV *node = bv->head; node; node = node->next)
        if (node->firstBit >= first) {
            if (node->firstBit != first)
                return 0;
            return node;
        }
    return 0;
}

unsigned char SbvTestBit(tagBV *bv, unsigned long bit);

static __forceinline unsigned char TestBit(tagBV *bv, unsigned long bit)
{
    tagSBV *node = GetNode(bv, bit);
    if (!node)
        return 0;
    return (node->bits & BIT_masks[bit & 63]) != 0;
}

// A constant copied whole: the original loads both halves to use the low byte.
struct ValueBytes {
    unsigned char low;
    unsigned char rest[7];
};
static __forceinline unsigned LeafValue(Tuple *t)
{
    if (!t)
        return 0;
    unsigned char kind = t->kind;
    if (kind <= 3)
        return t->sym->key;
    if (kind == 4)
        return t->sym->field_28;
    if (kind <= 6)
        return t->sym->key;
    if (kind == 7) {
        ValueBytes value = *(const ValueBytes *)&t->value;
        return value.low;
    }
    if (kind == 8)
        return (unsigned)t->sym;
    return (unsigned)t->sym;
}

// The source operands of the key are in the thread's block; the checked address keeps the test and the use two reads.
static __forceinline ThreadState *State()
{
    ThreadState *state = &tls_0.state;
    __assume(state != 0);
    return state;
}

static __forceinline unsigned Key(unsigned long opcode, TupleType type)
{
    unsigned sum = opcode + (type.bits & 0xfff);
    for (int i = 0; State()->sources[i]; ++i)
        sum += LeafValue(State()->sources[i]);
    return sum % 101;
}

static __forceinline tagSYM *FindSym(unsigned long opcode, TupleType type)
{
    unsigned hash = Key(opcode, type);
    tagHASHENTRY *entry = HshFindEntry(hash, opcode, type);
    return entry ? entry->sym : 0;
}

// 1: the condition is known to be true, 2: known to be false, 3: unknown.
int GoptDetermineCondition(tagBV *avail, tagSYM *condition)
{
    if (TestBit(avail, condition->key))
        return 1;
    tagHSH *hash = condition->hsh;
    TupleType type = hash->type;
    Tuple *a = hash->srcs;
    Tuple *b = a->next;
    const unsigned long *opcodes = HshGetTrueAssertionOpcodeTable(hash->opcode);
    unsigned long opcode;
    while ((opcode = *opcodes) != 0) {
        opcodes++;
        HshMakeSrcList(2, a, b);
        tagSYM *assertion = FindSym(opcode, type);
        if (assertion && TestBit(avail, assertion->key))
            return 1;
    }
    opcodes = HshGetFalseAssertionOpcodeTable(hash->opcode);
    while ((opcode = *opcodes) != 0) {
        opcodes++;
        HshMakeSrcList(2, a, b);
        tagSYM *assertion = FindSym(opcode, type);
        if (assertion && SbvTestBit(avail, assertion->key))
            return 2;
    }
    return 3;
}
