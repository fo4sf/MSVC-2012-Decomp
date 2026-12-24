// build: ltcg
// gzmd.obj: fill the stack variables with Debug_stackfill (0xcccccccc) after the prolog:
// mov rdi, rsp; mov rcx, count; mov eax, fill; rep stosd.
class TupleType {
public:
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
private:
    unsigned long bits;
};
class Tuple;
struct tagSYM {
    char field_0[4];
    tagSYM *base;                                   // 0x04
    char field_8[0x34 - 0x08];
    tagSYM *field_34;                               // 0x34
};
class Tuple {
public:
    Tuple *field_0;
    Tuple *next;                                    // 0x04
    int opcode;                                     // 0x08
    unsigned char kind;                             // 0x0c
    char field_d[0x18 - 0x0d];
    Tuple *prev;                                    // 0x18
    char field_1c[0x24 - 0x1c];
    tagSYM *sym;                                    // 0x24
    char field_28[0x34 - 0x28];
    Tuple *dst;                                     // 0x34

    static void InsertAfter(Tuple *, Tuple *);
    static Tuple *MakePhysReg(unsigned long, TupleType);
    static Tuple *MakeIntConst(TupleType, __int64);
    static Tuple *MakeUnary(unsigned long, TupleType, Tuple *, Tuple *, void (*)(Tuple *, Tuple *), Tuple *);
    static Tuple *MakeBinary(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, void (*)(Tuple *, Tuple *), Tuple *);
    static Tuple *AppendSrc(Tuple *, Tuple *);
    static Tuple *AppendDst(Tuple *, Tuple *);
};
struct tagFUNC {
    char field_0[0x2c];
    tagSYM *field_2c;                               // 0x2c
    char field_30[0xe4 - 0x30];
    unsigned flags;                                 // 0xe4
};

extern TupleType g_103fa6dc, g_103fa6e0;
class ValidateNoWorkerWrite;
template <class T, class V> class AccessControlled { public: T value; };
extern AccessControlled<unsigned, ValidateNoWorkerWrite> Debug_stackfill;
__declspec(noreturn) void assert(const unsigned short *, int);
Tuple *RtcMDReloadRCXFromHomeLocation(tagFUNC *, Tuple *);

#define GZMD_C (const unsigned short *)L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\amd64\\gzmd.c"

// Registers of the x64 code this c2 makes, by their numbers in its table.
enum { REG_RCX = 2, REG_RSP = 5, REG_RDI = 8, REG_EAX = 0x11 };

// The size is always a whole number of dwords. With the flags 0xa00000 the code is searched back from `last`, down to the
// tuple of kind 0x17, for the move into the frame's register, and the new code goes before that move.
// @ 0x10196e10 forced 0,1,2,3,6,8,9,10,11,12,19,21,22,16,17,18,14,15,20,13,7/4,5; frame align on; copyprop L8#1 off; copyprop L9#1 off; speed off; counts entry=1000 bi@25.0=0:0:0 fill; reg t449 eax; reg t465 ecx; spill _func$1#2
Tuple *RtcMDInsertStackInitialization(tagFUNC *func, Tuple *last, unsigned long size)
{
    Tuple *where = last;
    if (func->flags & 0x80000)
        return last;
    if ((int)size <= 0)
        assert(GZMD_C, 0x2a);
    int wordSize = 4;                               // a variable: the original divides, with idiv
    int count = (int)size / wordSize;
    if ((int)size % wordSize != 0)
        assert(GZMD_C, 0x2b);

    if (func->flags & 0xa00000) {
        for (;;) {
            if (where->kind == 0x17)
                break;
            if (where->opcode == 0x13b && where->dst->kind == 2 &&
                where->dst->sym->base == func->field_2c->field_34)
                break;
            where = where->prev;
        }
        if (where->kind == 0x17)
            where = last;
        else
            where = where->prev;
    }

    where = Tuple::MakeUnary(0x13b, g_103fa6dc, Tuple::MakePhysReg(REG_RDI, g_103fa6dc),
                             Tuple::MakePhysReg(REG_RSP, g_103fa6dc), Tuple::InsertAfter, where);
    where = Tuple::MakeUnary(0x13b, g_103fa6dc, Tuple::MakePhysReg(REG_RCX, g_103fa6dc),
                             Tuple::MakeIntConst(g_103fa6dc, count), Tuple::InsertAfter, where);
    where = Tuple::MakeUnary(0x13b, g_103fa6e0, Tuple::MakePhysReg(REG_EAX, g_103fa6e0),
                             Tuple::MakeIntConst(g_103fa6e0, Debug_stackfill.value), Tuple::InsertAfter, where);
    where = Tuple::MakeBinary(0x20f, g_103fa6e0, Tuple::MakePhysReg(REG_RDI, g_103fa6dc),
                              Tuple::MakePhysReg(REG_EAX, g_103fa6e0), Tuple::MakePhysReg(REG_RDI, g_103fa6dc),
                              Tuple::InsertAfter, where);
    Tuple::AppendSrc(where, Tuple::MakePhysReg(REG_RCX, g_103fa6dc));
    Tuple::AppendDst(where, Tuple::MakePhysReg(REG_RCX, g_103fa6dc));
    where = RtcMDReloadRCXFromHomeLocation(func, where);
    if (func->flags & 0xa00000)
        return last;
    return where;
}
