// Entry of an exception handler: the callee-saved registers get a definition there, so that nothing is kept in them
// over the handler (lglobmd.obj).
#include <string.h>

enum tagMEMPOOL { MP_HEAP = 0 };

class TupleType {
public:
    unsigned bits;
    TupleType() {}
    TupleType(const TupleType &other) : bits(other.bits) {}
};

#pragma pack(push, 1)
struct tagSYM {                                 // 100 bytes; registers are the first of a table
    TupleType type;                             // +0
    char field_4[5];
    unsigned char flags_9;                      // +9
    char field_a[0x16];
    int regNumber;                              // +0x20
    char field_24[0x40];
};
#pragma pack(pop)

char *getmem(unsigned pool, unsigned size);
unsigned long MapOpcode(unsigned long op);

class Tuple {
    virtual int virtual_function_to_aid_debuggability();
    static void *operator new(unsigned, tagMEMPOOL);
    friend class RegTuple *NewReg(TupleType type, tagSYM *sym);
public:
    Tuple *next;                                // +4
    unsigned long opcode;                       // +8
    unsigned char kind, flags, allocationFlags, condition;  // +0xc
    TupleType type;                             // +0x10
    int field_14;
    Tuple *prev;                                // +0x18
    unsigned operandFlags;
    unsigned short line, field_22;
    Tuple(unsigned char k) : kind(k) {}

    static Tuple *MakeExcept(unsigned long op, TupleType type);
    static Tuple *MakePhysReg(unsigned long reg, TupleType type);
    static Tuple *AppendDst(Tuple *instr, Tuple *dst);
    static void InsertAfter(Tuple *where, Tuple *t);
};
class RegTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    tagSYM *sym, *reg;                          // +0x24
    RegTuple() : Tuple(1) {}
};

extern __declspec(thread) Tuple *tls_7ac;       // free RegTuples
extern __declspec(thread) tagSYM *tls_113f4;    // the registers' symbols

// Read again for the flags: the original loads the table's address twice.
static __forceinline int RegNumber(unsigned r) { return (*(tagSYM *volatile *)&tls_113f4)[r].regNumber; }

inline void *__cdecl operator new(unsigned, void *p) { return p; }

// Two copies of Tuple::MakeReg: the original inlined Tuple::operator new into the second only.
static __forceinline RegTuple *NewReg(TupleType type, tagSYM *sym)
{
    RegTuple *t = new(MP_HEAP) RegTuple;
    t->opcode = MapOpcode(0x4fb);
    t->type = type;
    t->sym = sym;
    t->reg = sym;
    return t;
}

static __forceinline RegTuple *NewRegInline(TupleType type, tagSYM *sym)
{
    Tuple *p = tls_7ac;
    if (p) {
        tls_7ac = p->next;
        memset(p, 0, sizeof(RegTuple));
    } else {
        p = (Tuple *)getmem(MP_HEAP, sizeof(RegTuple));
    }
    __assume(p != 0);
    p->allocationFlags |= 1;
    RegTuple *t = ::new(p) RegTuple;
    t->opcode = MapOpcode(0x4fb);
    t->type = type;
    t->sym = sym;
    t->reg = sym;
    return t;
}

// @ 0x100bfa00 open 85% regalloc: every block is there; offset and table base sit in ecx/edx for the original's edx/eax, a dead store of the type (frame 0x14) is missing, and the block order differs; tried __assume accessors, one or two allocators, fit
void LmdBeginHandleEntry(Tuple *entry)
{
    Tuple *instr = Tuple::MakeExcept(0x577, tls_113f4[5].type);
    Tuple::AppendDst(instr, Tuple::MakePhysReg(5, tls_113f4[5].type));
    Tuple::InsertAfter(entry, instr);

    instr = 0;
    for (unsigned r = 1; r <= 16; ++r)
        if (tls_113f4[RegNumber(r)].flags_9 & 0x10) {
            Tuple *reg = NewReg(tls_113f4[r].type, &tls_113f4[r]);
            if (!instr)
                instr = Tuple::MakeExcept(0x577, tls_113f4[1].type);
            Tuple::AppendDst(instr, reg);
        }
    if (instr)
        Tuple::InsertAfter(entry, instr);

    instr = 0;
    for (unsigned r = 0x70; r <= 0x7f; ++r)
        if (tls_113f4[RegNumber(r)].flags_9 & 0x10) {
            Tuple *reg = NewRegInline(tls_113f4[r].type, &tls_113f4[r]);
            if (!instr)
                instr = Tuple::MakeExcept(0x577, tls_113f4[r].type);
            Tuple::AppendDst(instr, reg);
        }
    if (instr)
        Tuple::InsertAfter(entry, instr);

    instr = Tuple::MakeExcept(0x577, tls_113f4[0x161].type);
    Tuple::AppendDst(instr, Tuple::MakePhysReg(0x161, tls_113f4[0x161].type));
    Tuple::InsertAfter(entry, instr);
}
