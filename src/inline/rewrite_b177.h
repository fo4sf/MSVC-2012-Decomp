// What inline.obj's two functions that put one operand in the place of another read and call: the formal of an inlinee
// for the actual, the callee's return value for the call's result.
#pragma once

struct tagSYMBOL;
struct tagSYM;
struct s_realt;
class Tuple;

class TupleType {
public:
    unsigned bits;                                  // bits 0..11: the size
    TupleType() {}
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
    static bool EquivType(const TupleType &a, const TupleType &b);
    __forceinline unsigned short Size() const { return bits & 0xfff; }
};

enum { KIND_REG = 1, KIND_SYM, KIND_DATA_ADDR, KIND_CODE_ADDR, KIND_6 = 6, KIND_INT_CONST, KIND_FLOAT_CONST };
enum { OP_REG = 0x4fb, OP_AUTO_SYM, OP_STATIC_SYM, OP_COPY = 0x510 };

class Tuple {
public:
    void *vtable;
    Tuple *next;
    int opcode;
    unsigned char kind;
    unsigned char isGcPtrRef;                       // bit 7
    unsigned char field_e[2];
    TupleType type;
    int field_14;
    Tuple *prev;
    union {
        unsigned operandFlags;
        struct { unsigned field_1c : 8; unsigned isVolatile : 1; };
    };
    unsigned short line;
    unsigned short field_22;
    union { tagSYM *sym; unsigned short rangeNumber; s_realt *real; };
    union { long offset; __int64 value; };
    Tuple *src;
    Tuple *dst;

    static Tuple *FindUseSym(Tuple *t, tagSYM *sym, Tuple **out);
    static Tuple *FindMemRef(Tuple *t, Tuple *use, Tuple **out);
    static Tuple *ReplaceAndUnlinkSrc(Tuple *t, Tuple *a, Tuple *b);
    static Tuple *ReplaceSrc(Tuple *t, Tuple *a, Tuple *b);
    static Tuple *ReplaceDst(Tuple *t, Tuple *a, Tuple *b);
    static void Free(Tuple *t);
    static void Unlink(Tuple *t);
    static void InsertBefore(Tuple *where, Tuple *t);
    static int HasVolatile(Tuple *t);
    static Tuple *ChangeLeafType(Tuple *t, TupleType type);
    static Tuple *MakeSym(unsigned long op, TupleType type, tagSYM *sym);
    static Tuple *MakeReg(unsigned long op, TupleType type, tagSYM *sym, tagSYM *base);
    static Tuple *MakeDataAddr(unsigned long op, tagSYM *sym);
    static Tuple *MakeIntConst(TupleType type, __int64 value);
    static Tuple *MakeFloatConst(TupleType type, s_realt *value);
    static Tuple *MakeTmpUnary(unsigned long op, TupleType type, Tuple *t, void (*insert)(Tuple *, Tuple *), Tuple *where);
    void set_isGcPtrRef(unsigned char v);
};

struct tagACTUAL { int field_0[3]; Tuple *value; };

struct tagSYM {
    TupleType type;                                 // 0x00
    tagSYMBOL *symbol;                              // 0x04
    unsigned char kind;                             // 0x08
    unsigned char field_9;                          // 0x09
    unsigned short field_a;
    tagSYM *base;                                   // 0x0c
    int addressTaken;                               // 0x10
    int field_14;
    Tuple *def;                                     // 0x18
    int references;                                 // 0x1c
    int field_20;
    unsigned long size;                             // 0x24
    long offset;                                    // 0x28
    int field_2c[2];
    tagACTUAL *actual;                              // 0x34: of a formal
};

Tuple *MoveExpr(Tuple *t, int line);
tagSYM *SymMakeEquiv(tagSYM *sym, TupleType type, unsigned long size, long offset);
void SymSetAddrTaken(tagSYM *sym);
void assert(const unsigned short *file, int line);
extern const unsigned short g_10028228[];

// Each test reads the kind again.
static __forceinline unsigned char SymKind(tagSYM *sym) { return *(volatile unsigned char *)&sym->kind; }
static __forceinline int IsRegOrSym(Tuple *t) { return (1 << t->kind) & 6; }
static __forceinline bool IsKind3Or4(tagSYM *sym) { return SymKind(sym) == 3 || SymKind(sym) == 4; }
static __forceinline bool IsKind5Or6(tagSYM *sym) { return SymKind(sym) == 5 || SymKind(sym) == 6; }
static __forceinline unsigned long SymOpcode(tagSYM *sym)
{
    return IsKind3Or4(sym) || IsKind5Or6(sym) ? OP_AUTO_SYM : OP_STATIC_SYM;
}
