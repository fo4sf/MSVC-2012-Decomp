// build: ltcg
// gzmd.obj: the call of the run-time check of a function's stack variables, _RTC_CheckStackVars(frame, descriptor), or
// _RTC_CheckStackVars2(frame, descriptor, list of _alloca blocks), before the epilog. The function's result is saved
// around the call. The marker of the epilog's start moves behind the new code, and is returned.
struct tagSYMBOL;
class TupleType {
public:
    unsigned bits;
    TupleType() {}
    TupleType(const TupleType &other) : bits(other.bits) {}
};

struct tagSYM {
    char field_0[0x20];
    unsigned number;                                // 0x20: the machine register
    char field_24[0x64 - 0x24];
};

struct tagFUNC {
    char field_0[0x74];
    tagSYM *frameRegister;                          // 0x74
    char field_78[0xb8 - 0x78];
    int frameBias;                                  // 0xb8
    char field_bc[0xe8 - 0xbc];
    unsigned flags2;                                // 0xe8
};

class Tuple {
public:
    typedef void (*Insert)(Tuple *, Tuple *);
    void *field_0;
    Tuple *next;                                    // 0x04
    int opcode;                                     // 0x08
    unsigned char kind;                             // 0x0c
    char field_d[0x18 - 0xd];
    Tuple *prev;                                    // 0x18
    static Tuple *MakePhysReg(unsigned long, TupleType);
    static Tuple *MakeUserVar(tagSYMBOL *);
    static Tuple *MakeDataAddr(unsigned long, tagSYM *);
    static Tuple *MakeCodeAddr(unsigned long, tagSYMBOL *);
    static Tuple *MakeUnary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeBinary(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeCall(unsigned long, TupleType, Tuple *, Tuple *, unsigned char, Insert, Tuple *);
    static Tuple *MakeIndir(unsigned long, TupleType, tagSYM *, long, Tuple *, Tuple *, unsigned, unsigned char);
    static Tuple *MakeEa(unsigned long, TupleType, tagSYM *, long, Tuple *, Tuple *);
    static void InsertAfter(Tuple *, Tuple *);
    static void MoveAfter(Tuple *, Tuple *);
    static Tuple *AppendDst(Tuple *, Tuple *);
    static Tuple *AppendSrc(Tuple *, Tuple *);
};

// Registers of the x64 code this c2 makes, by their numbers in its table.
enum { REG_RAX = 1, REG_RCX = 2, REG_RDX = 3, REG_RSP = 5, REG_RDI = 8, REG_R8 = 9, REG_EDX = 0x13, REG_R8D = 0x19, REG_FLAGS = 0x161 };

struct ThreadState {                                // thread-local, at 8
    char field_0[0xe0e4];
    tagSYMBOL *volatile allocaList;                 // 0xe0e4 (volatile: the original reads it again at each use)
    char field_e0e8[0x113ec - 0xe0e8];
    tagSYM *registers;                              // 0x113ec
    char field_113f0[0x1169c - 0x113f0];
    long resultOffset;                              // 0x1169c
    char field_116a0[0x116ac - 0x116a0];
    int resultRegister;                             // 0x116ac
};
struct ThreadBlock { char field_0[8]; ThreadState state; };
__declspec(thread) ThreadBlock tls_0;
static __forceinline ThreadState *State()
{
    ThreadState *state = &tls_0.state;
    __assume(state != 0);
    return state;
}

extern TupleType g_103fa6dc, g_103fa6e0, g_103fa6e4, g_103fa6e8, g_103fa6ec, g_103fa6f0, g_103fa6f4;

tagSYM *SymMakeUserVar(tagSYMBOL *);
tagSYM *MscGetCorrespondingXMMRegister(tagSYM *, int);
tagSYMBOL *libentry(const char *, int, unsigned long);

// xor reg, reg after `where`.
static __forceinline Tuple *ClearRegister(unsigned long number, Tuple *where)
{
    Tuple *t = Tuple::MakeBinary(0x2b5, g_103fa6e0, Tuple::MakePhysReg(number, g_103fa6e0),
                                 Tuple::MakePhysReg(number, g_103fa6e0), Tuple::MakePhysReg(number, g_103fa6e0),
                                 Tuple::InsertAfter, where);
    Tuple::AppendDst(t, Tuple::MakePhysReg(REG_FLAGS, g_103fa6f0));
    return t;
}

// @ 0x10047870 forced 0,1,2,4,5,7,12,13,14,17,18,19,22,23,24,26,30,31,33,38,39,40,41,42,44,45,46,43,8,9,10,34,35,36,6/3,11,15,16,20,21,25,27,28,29,32,37; conv ?MakeCodeAddr@Tuple@@SIPAV1@KPAUtagSYMBOL@@@Z align; frame align pad
Tuple *RtcMDCheckStackVars(tagFUNC *func, Tuple *last, tagSYMBOL *symbol)
{
    int hasAlloca = 0;
    const char *name;
    if (symbol == 0 || State()->allocaList != 0) {
        hasAlloca = 1;
        name = "_RTC_CheckStackVars2";
    } else {
        name = "_RTC_CheckStackVars";
    }
    Tuple *where = last;
    Tuple *descriptor;
    if (symbol != 0)
        descriptor = Tuple::MakeDataAddr(0x4fd, SymMakeUserVar(symbol));
    else
        descriptor = 0;

    unsigned result = MscGetCorrespondingXMMRegister(&tls_0.state.registers[tls_0.state.resultRegister], 0)->number;
    switch (result) {
    case REG_RAX:
        where = Tuple::MakeUnary(0x13b, g_103fa6dc, Tuple::MakePhysReg(REG_RDI, g_103fa6dc),
                                 Tuple::MakePhysReg(REG_RAX, g_103fa6dc), Tuple::InsertAfter, last);
        break;
    case 0x70:
        where = Tuple::MakeUnary(0x32b, g_103fa6ec,
                                 Tuple::MakeIndir(0x4fe, g_103fa6ec, 0, tls_0.state.resultOffset,
                                                  Tuple::MakePhysReg(REG_RSP, g_103fa6e8), 0, 6, 0xff),
                                 Tuple::MakePhysReg(0x70, g_103fa6ec), Tuple::InsertAfter, last);
        break;
    case 0x90:
        where = Tuple::MakeUnary(0x143, g_103fa6e4,
                                 Tuple::MakeIndir(0x4fe, g_103fa6e4, 0, tls_0.state.resultOffset,
                                                  Tuple::MakePhysReg(REG_RSP, g_103fa6e8), 0, 6, 0xff),
                                 Tuple::MakePhysReg(0x90, g_103fa6e4), Tuple::InsertAfter, last);
        break;
    }

    bool isBasePointer = (func->flags2 & 0x4000000) && func->frameRegister == &tls_0.state.registers[6];
    if (func->frameBias == 0 || func->frameRegister == &tls_0.state.registers[5] || isBasePointer)
        where = Tuple::MakeUnary(0x13b, g_103fa6dc, Tuple::MakePhysReg(REG_RCX, g_103fa6dc),
                                 Tuple::MakePhysReg(func->frameRegister->number, g_103fa6dc), Tuple::InsertAfter, where);
    else
        where = Tuple::MakeUnary(0x114, g_103fa6e8, Tuple::MakePhysReg(REG_RCX, g_103fa6dc),
                                 Tuple::MakeEa(0x4fe, g_103fa6e8, 0, -func->frameBias,
                                               Tuple::MakePhysReg(func->frameRegister->number, g_103fa6e8), 0),
                                 Tuple::InsertAfter, where);
    if (symbol != 0)
        where = Tuple::MakeUnary(0x114, g_103fa6dc, Tuple::MakePhysReg(REG_RDX, g_103fa6dc), descriptor,
                                 Tuple::InsertAfter, where);
    else
        where = ClearRegister(REG_EDX, where);
    Tuple *setup = where;
    if (hasAlloca) {
        if (tls_0.state.allocaList != 0)
            setup = Tuple::MakeUnary(0x13b, g_103fa6dc, Tuple::MakePhysReg(REG_R8, g_103fa6dc),
                                     Tuple::MakeUserVar(tls_0.state.allocaList), Tuple::InsertAfter, where);
        else
            setup = ClearRegister(REG_R8D, where);
    }

    tagSYMBOL *entry = libentry(name, 0, 0);
    where = Tuple::MakeCall(0x18, g_103fa6f4, 0, Tuple::MakeCodeAddr(0x505, entry), 4, Tuple::InsertAfter, setup);
    Tuple::AppendDst(where, Tuple::MakePhysReg(REG_FLAGS, g_103fa6f0));
    Tuple::AppendSrc(where, Tuple::MakePhysReg(REG_RCX, g_103fa6dc));
    Tuple::AppendSrc(where, Tuple::MakePhysReg(REG_RDX, g_103fa6dc));
    if (hasAlloca)
        Tuple::AppendSrc(where, Tuple::MakePhysReg(REG_R8, g_103fa6dc));
    switch (result) {
    case REG_RAX:
        where = Tuple::MakeUnary(0x13b, g_103fa6dc, Tuple::MakePhysReg(REG_RAX, g_103fa6dc),
                                 Tuple::MakePhysReg(REG_RDI, g_103fa6dc), Tuple::InsertAfter, where);
        break;
    case 0x70:
        where = Tuple::MakeUnary(0x32b, g_103fa6ec, Tuple::MakePhysReg(0x70, g_103fa6ec),
                                 Tuple::MakeIndir(0x4fe, g_103fa6ec, 0, tls_0.state.resultOffset,
                                                  Tuple::MakePhysReg(REG_RSP, g_103fa6e8), 0, 6, 0xff),
                                 Tuple::InsertAfter, where);
        break;
    case 0x90:
        where = Tuple::MakeUnary(0x143, g_103fa6e4, Tuple::MakePhysReg(0x90, g_103fa6e4),
                                 Tuple::MakeIndir(0x4fe, g_103fa6e4, 0, tls_0.state.resultOffset,
                                                  Tuple::MakePhysReg(REG_RSP, g_103fa6e8), 0, 6, 0xff),
                                 Tuple::InsertAfter, where);
        break;
    }

    Tuple *t;
    for (t = last; t != 0; t = t->prev) {
        if (t->kind == 0x16 && t->opcode == 0x597)
            break;
    }
    if (t != 0)
        Tuple::MoveAfter(where, t);
    return t;
}
