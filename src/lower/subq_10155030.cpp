// Lowers a switch into jump tables (lower.obj).
struct tagSYM;
struct tagSYMBOL;
class TupleType {
public:
    unsigned bits;
    TupleType() {}
    TupleType(const TupleType &other) : bits(other.bits) {}
};
class Tuple {
public:
    typedef void (__fastcall *Insert)(Tuple *, Tuple *);

    void *vtable;                  // 0x00
    Tuple *next;                   // 0x04
    int opcode;                    // 0x08
    unsigned char kind;            // 0x0c
    unsigned char flags;           // 0x0d
    char field_e[2];
    TupleType type;                // 0x10
    char field_14[4];
    Tuple *prev;                   // 0x18
    unsigned field_1c : 4;         // 0x1c
    unsigned field_1c_4 : 28;
    char field_20[0xc];
    tagSYMBOL *label;              // 0x2c: a label's symbol
    Tuple *src;                    // 0x30
    Tuple *dst;                    // 0x34
    char field_38[0xc];
    Tuple *indexTable;             // 0x44: the labels of a switch's tables
    Tuple *jumpTable;              // 0x48
    unsigned field_4c;             // 0x4c
    unsigned isSubSwitch : 1;      // 0x50

    static void InsertBefore(Tuple *, Tuple *);
    static Tuple *MakeUnary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeBinary(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeIndir(unsigned long, TupleType, tagSYM *, long, Tuple *, Tuple *, unsigned, unsigned char);
    static Tuple *MakeDataAddr(unsigned long, tagSYM *);
    static Tuple *MakeLabel(tagSYMBOL *);
    static Tuple *ReplaceSrc(Tuple *, Tuple *, Tuple *);
};
#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[0x35];
    unsigned char field_35;        // 0x35
    char field_36[0x11];
    unsigned short field_47;       // 0x47
};
#pragma pack(pop)
extern TupleType g_103fa7b8;       // a 32-bit unsigned integer
extern TupleType g_103fa7c0;
extern TupleType g_103fa7ac;       // an unsigned byte
class ValidateNoWorkerWrite {};
template <class T, class V> class AccessControlled {
    T value;
public:
    operator T() const { return value; }
};
extern AccessControlled<tagSYMBOL *, ValidateNoWorkerWrite> ImageBaseSsr;
Tuple *LoForceOprToType(Tuple *, TupleType, Tuple *);
Tuple *LoMakeTmpVarReg(TupleType);
tagSYM *SymMakeUserVar(tagSYMBOL *);
tagSYMBOL *newlabel();
int SwMdTwoLevelJumpTable(Tuple *);
Tuple *SwMdLowerSubSwitch(Tuple *);

// A value that stands in memory, which an address can't use as its index.
static __forceinline bool IsIndirect(Tuple *t)
{
    unsigned char kind = t->kind;
    __assume(kind < 0x40);
    return kind == 6;
}

// @ 0x10155030 forced 0,1,2,4,6,10,12,13,5,7,9,3/8,11; reg _src$1 ecx
Tuple *__fastcall LoSwitch(Tuple *t)
{
    Tuple *index;
    Tuple *src = t->src;
    if (src->kind == 6 || src->kind == 7) {
        index = LoMakeTmpVarReg(g_103fa7b8);
        Tuple::MakeUnary(0x13b, g_103fa7b8, index, LoForceOprToType(t->src, g_103fa7b8, t), Tuple::InsertBefore, t);
    } else {
        index = LoForceOprToType(t->src, g_103fa7b8, t);
    }
    if (t->isSubSwitch)
        return SwMdLowerSubSwitch(t);

    // The tables hold addresses relative to the start of the image.
    Tuple *base = LoMakeTmpVarReg(g_103fa7b8);
    Tuple::MakeUnary(0x13b, g_103fa7b8, base, Tuple::MakeDataAddr(0x4fd, SymMakeUserVar(ImageBaseSsr)),
                     Tuple::InsertBefore, t);
    if (SwMdTwoLevelJumpTable(t)) {
        Tuple *table = Tuple::MakeLabel(newlabel());
        t->indexTable = table;
        table->label->field_35 = 2;
        table->label->field_47 |= 1;
        if (IsIndirect(index)) {
            Tuple *value = index;
            index = LoMakeTmpVarReg(g_103fa7b8);
            Tuple::MakeUnary(0x13b, g_103fa7b8, index, value, Tuple::InsertBefore, t);
        }
        Tuple *entry = LoMakeTmpVarReg(g_103fa7b8);
        Tuple::MakeUnary(0x160, g_103fa7b8, entry,
                         Tuple::MakeIndir(0x4ff, g_103fa7ac, SymMakeUserVar(table->label), 0, base, index, 6, 0xff),
                         Tuple::InsertBefore, t);
        index = entry;
    }
    Tuple *table = Tuple::MakeLabel(newlabel());
    t->jumpTable = table;
    table->label->field_35 = 2;
    table->label->field_47 |= 1;
    if (IsIndirect(index)) {
        Tuple *value = index;
        index = LoMakeTmpVarReg(g_103fa7b8);
        Tuple::MakeUnary(0x13b, g_103fa7b8, index, value, Tuple::InsertBefore, t);
    }
    Tuple *target = LoMakeTmpVarReg(g_103fa7b8);
    Tuple *entry = Tuple::MakeIndir(0x4ff, g_103fa7c0, SymMakeUserVar(table->label), 0, base, index, 6, 0xff);
    entry->field_1c = 2;
    Tuple::MakeUnary(0x161, g_103fa7b8, target, entry, Tuple::InsertBefore, t);
    t->field_4c = 0;
    Tuple::MakeBinary(3, g_103fa7b8, target, target, base, Tuple::InsertBefore, t);
    Tuple::ReplaceSrc(t, t->src, target);
    return t;
}
