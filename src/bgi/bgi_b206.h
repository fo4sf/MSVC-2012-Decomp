// What the walks over calls, initialisers and unsafe symbols in bgi.obj read. Offsets are read off their code.
#pragma once
#include "accessors.h"

struct tagSYM;
struct tagMOD;
struct tagSYMTAB;
enum tagMEMPOOL { POOL_0 };

struct initil {
    int kind;                       // 0x00
    initil *next;                   // 0x04
    unsigned long key;              // 0x08
};
#pragma pack(push, 1)
struct tagSYMBOL {
    tagSYMBOL *link;                // 0x00
    char *name;                     // 0x04
    tagMOD *mod;                    // 0x08
    int field_c[3];
    int offset;                     // 0x18
    int size;                       // 0x1c
    unsigned flags;                 // 0x20
    int field_24;
    unsigned long key;              // 0x28
    int field_2c[2];
    unsigned char storage;          // 0x34
    unsigned char segment;          // 0x35
    unsigned char field_36;         // 0x36
    initil *init;                   // 0x37
    unsigned field_3b_low : 10;     // 0x3b
    unsigned isImport : 1;
    unsigned field_3b_11 : 1;
    unsigned field_3b_high : 20;
};
#pragma pack(pop)

class TupleType {
public:
    unsigned bits;
    TupleType() {}
    TupleType(const TupleType &other) : bits(other.bits) {}
};
class Tuple {
public:
    void *vtable;
    Tuple *next;                    // 0x04
    int opcode;                     // 0x08
    unsigned char kind;             // 0x0c
    unsigned char flags;
    unsigned char field_e;
    unsigned char condition;
    TupleType type;                 // 0x10
    int field_14;
    Tuple *prev;                    // 0x18
    unsigned operandFlags;          // 0x1c
    unsigned short line;            // 0x20
    unsigned short field_22;
    union { tagSYM *sym; tagSYMBOL *symbol; };  // 0x24
    int offset;                     // 0x28
    tagSYM *indirectSym;            // 0x2c
    Tuple *src;                     // 0x30
    Tuple *dst;                     // 0x34
    int displacement;               // 0x38
    int field_3c[3];
    unsigned short intrinNum;       // 0x48

    typedef void (*Insert)(Tuple *, Tuple *);
    static void InsertBefore(Tuple *, Tuple *);
    static void Unlink(Tuple *);
    static Tuple *Copy(Tuple *, tagMEMPOOL);
    static Tuple *FindNext(Tuple *, unsigned char kind);
    static Tuple *FindDefSym(Tuple *, tagSYM *, Tuple **);
    static Tuple *ReplaceSrc(Tuple *, Tuple *, Tuple *);
    static void ChangeSDSUtoSDMU(Tuple *);
    static Tuple *MakeCodeAddr(unsigned long, tagSYMBOL *);
    static Tuple *MakeSymSimple(tagSYM *);
    static Tuple *MakeTmpVar(TupleType);
    static Tuple *MakeIntConst(TupleType, __int64);
    static Tuple *MakeExcept(unsigned long, TupleType);
    static Tuple *AppendSrc(Tuple *, Tuple *);
    static Tuple *AppendDst(Tuple *, Tuple *);
    static Tuple *MakeTmpUnary(unsigned long, TupleType, Tuple *, Insert, Tuple *);
    static Tuple *MakeTmpMbUnary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeTmpBinary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
};
struct tagSYM {
    int field_0;
    tagSYMBOL *symbol;              // 0x04
    unsigned char kind;             // 0x08
    unsigned char field_9;
    unsigned char field_a;
    unsigned char field_b;
    tagSYM *owner;                  // 0x0c
    int field_10[2];
    Tuple *def;                     // 0x18
    int field_1c[2];
    int size;                       // 0x24
    int offset;                     // 0x28
    int field_2c[4];
    int field_3c;                   // 0x3c
};
struct tagBLOCK { int field_0[7]; Tuple *first; Tuple *last; };
struct tagFUNCBODY { tagBLOCK *first; tagBLOCK *last; };
struct tagFUNC { int field_0[2]; tagFUNCBODY *body; char field_c[0x3c]; int firstLine; };
struct tagSYMLIST { tagSYMLIST *next; tagSYMBOL *sym; };
struct _tag_NSYMLIST { unsigned count; tagSYMLIST *head; tagSYMLIST *tail; unsigned pool; };
struct tagTUPLIST { tagTUPLIST *next; Tuple *tuple; };

CHECKED_READ(def)

// Whether `kind` is one of `kinds` (a mask); by value, so that the mask is not folded into a test.
static __forceinline int In(unsigned kind, int kinds)
{
    int found = 1 << kind & kinds;
    if (found)
        found = 1;
    return found;
}
