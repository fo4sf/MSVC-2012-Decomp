// What the functions that split a loop for the vectoriser share: the tuples, the record of a counted loop and the
// blocks it stands in. Offsets are read off the code of 17.00.61030.
#pragma once

struct tagBLOCK;
struct tagSYM;
struct LoopInfo;
enum tagMEMPOOL { MEMPOOL_0 = 0, MEMPOOL_LOOP_BV = 0x21 };
enum TyBaseType { TY_2 = 2 };
enum TyFEAlign { TYFE_DEFAULT = 0 };

enum {                                  // Tuple::kind
    KIND_BLOCK = 0x19
};
enum {                                  // Tuple::opcode
    OP_CODE_ADDRESS = 0x505, OP_CONVERT = 0x50d, OP_ASSIGN = 0x510, OP_ADD = 0x52c, OP_SUB = 0x52d, OP_MUL = 0x52e,
    OP_DIV = 0x535, OP_COMPARE = 0x53d, OP_CALL = 0x545, OP_BRANCH = 0x546
};

class TupleType {
public:
    unsigned bits;                      // 12 bits of size, 5 of the base type
    TupleType() {}
    TupleType(TyBaseType base, unsigned short size, TyFEAlign align) { Init(base, size, align); }
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
    unsigned short Size() const { return bits & 0xfff; }
private:
    void Init(TyBaseType base, unsigned short size, TyFEAlign align);
};

struct tagSYMBOL {
    char field_0[0x20];
    unsigned flags;                     // 0x20
};
struct tagFLOWGRAPH;
struct tagFUNC {
    tagSYMBOL *symbol;
    int field_4;
    tagFLOWGRAPH *graph;                // 8
};

class Tuple {
public:
    typedef void (__fastcall *Insert)(Tuple *, Tuple *);

    void *vtable;
    Tuple *next;
    int opcode;
    unsigned char kind;
    unsigned char flags;
    unsigned char field_e, condition;
    TupleType type;                     // 0x10
    int field_14;
    Tuple *prev;                        // 0x18
    unsigned operandFlags;              // 0x1c
    int field_20;
    tagSYM *sym;                        // 0x24
    union { tagBLOCK *block; struct LoopCounts *counts; };      // 0x28
    int field_2c;
    Tuple *src;                         // 0x30
    Tuple *dst;
    int field_38;
    LoopInfo *loop;                     // 0x3c: of a DO loop

    static Tuple *AppendDst(Tuple *t, Tuple *dst);
    static Tuple *AppendDstSymSet(Tuple *t, unsigned set);
    static Tuple *AppendSrc(Tuple *t, Tuple *src);
    static Tuple *AppendSrcSymSet(Tuple *t, unsigned set);
    static Tuple *ChangeLeafType(Tuple *leaf, TupleType type);
    static Tuple *ChangeToSym(Tuple *t);
    static Tuple *Copy(Tuple *t, tagMEMPOOL pool);
    static tagBLOCK *FindBlock(Tuple *t);
    static Tuple *FindNextOpcode(Tuple *t, unsigned long opcode);
    static void InsertAfter(Tuple *where, Tuple *t);
    static void InsertBefore(Tuple *where, Tuple *t);
    static void InsertListAfter(Tuple *where, Tuple *list, Tuple *tail);
    static Tuple *InsertSrc2(Tuple *t, Tuple *src);
    static Tuple *MakeBinary(unsigned long opcode, TupleType type, Tuple *dst, Tuple *a, Tuple *b, Insert insert,
                             Tuple *where);
    static Tuple *MakeBranch(unsigned long opcode, unsigned char cond, Tuple *label, Tuple *leaf, Tuple *cmp,
                             Insert insert, Tuple *where);
    static Tuple *MakeCall(unsigned long opcode, TupleType type, Tuple *dst, Tuple *callee, unsigned char convention,
                           Insert insert, Tuple *where);
    static Tuple *MakeCodeAddr(unsigned long opcode, tagSYMBOL *sym);
    static Tuple *MakeIntConst(TupleType type, __int64 value);
    static Tuple *MakeLabel(tagSYMBOL *sym);
    static Tuple *MakeSymSet(unsigned set);
    static Tuple *MakeTmpBinary(unsigned long opcode, TupleType type, Tuple *a, Tuple *b, Insert insert, Tuple *where);
    static Tuple *MakeTmpCompare(unsigned long opcode, TupleType type, Tuple *a, Tuple *b, Insert insert, Tuple *where);
    static Tuple *MakeTmpUnary(unsigned long opcode, TupleType type, Tuple *a, Insert insert, Tuple *where);
    static Tuple *MakeTmpVar(TupleType type);
    static Tuple *MakeUnary(unsigned long opcode, TupleType type, Tuple *dst, Tuple *a, Insert insert, Tuple *where);
    static Tuple *MakeUserAddr(tagSYMBOL *sym);
    static void UnlinkList(Tuple *first, Tuple *last);
    static Tuple *UseLeaf(Tuple *leaf);
};

struct SymBase {
    int field_0;
    tagSYMBOL *symbol;                  // 4
    int field_8;
    int field_c;
    tagSYM *next;                       // 0x10: more than one symbol shares the storage
};

struct tagSYM {
    char field_0[9];
    unsigned char flags;                // 9; 2: its address is taken
    char field_a[2];
    union { SymBase *base; tagSYM *first; };    // 0xc
    tagSYM *next;                       // 0x10
    int field_14;
    Tuple *def;                         // 0x18: the only definition
};

// A statement of a loop is a basic block here.
struct tagBLOCK {
    tagBLOCK *next;
    tagBLOCK *prev;
    char field_8[0x14];
    Tuple *first;                       // 0x1c: its marker
    Tuple *last;                        // 0x20
};

struct LoopCounts {                     // what the profile says
    char field_0[0x15];
    unsigned char field_15;
    unsigned char flags;                // 0x16; 0x10: the counts are known
    char field_17[9];
    __int64 count;                      // 0x20
    __int64 entries;                    // 0x28
    char field_30[0x20];
};

// The record behind a DO loop's tuple.
struct LoopInfo {
    Tuple *lower;                       // 0
    Tuple *upper;                       // 4
    Tuple *upperDef;                    // 8
    Tuple *divisor;                     // 0xc
    Tuple *tripCount;                   // 0x10
    Tuple *field_14;
    Tuple *scalarCount;                 // 0x18
    Tuple *stride;                      // 0x1c
    Tuple *iv;                          // 0x20
    Tuple *body;                        // 0x24: the marker of the first statement
    Tuple *entry;                       // 0x28
    Tuple *exit;                        // 0x2c
    int field_30;
    int level;                          // 0x34
    bool field_38;
    unsigned char condition;            // 0x39
    char field_3a[2];
    TupleType type;                     // 0x3c
    int field_40;
    bool field_44;
    char field_45[0xf];
    Tuple *bodyEnd;                     // 0x54
    Tuple *entryEnd;                    // 0x58
    Tuple *exitEnd;                     // 0x5c
    char field_60[0xc];
    Tuple *sibling;                     // 0x6c
    Tuple *outer;                       // 0x70
    int field_74;
    Tuple *origin;                      // 0x78: where new instructions take their line and region from
    int field_7c;
    Tuple *field_80;
    int field_84;
    Tuple *field_88;
    int field_8c;
    Tuple *field_90;
    char field_94[0x24];
    LoopCounts *branchCounts;           // 0xb8
    LoopCounts *counts;                 // 0xbc
};

static __forceinline LoopInfo *InfoOf(Tuple *loop) { __assume(loop != 0); return loop->loop; }

tagBLOCK *VNF_InsertStmtBlock(tagFUNC *func, tagBLOCK *after, Tuple *first);
Tuple *VNF_GenerateTripCount(Tuple *loop, TupleType type, bool, Tuple *where);
