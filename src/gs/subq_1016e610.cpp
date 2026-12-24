// build: ltcg /Zc:wchar_t-
// GSMakeProtectedCopy from gs.obj: make a "<name>$GSCopy" local and copy the parameter into it, so that a buffer
// overrun cannot reach the copy that the function uses.

struct tagSYM;
struct tagSYMTAB;
struct tagPROBEINFO {
    char field_0[0x49];
    unsigned char field_49;                        // 0x49
};
enum tagMEMPOOL { POOL_FUNCTION };
extern "C" unsigned __cdecl strlen(const char *);
#pragma intrinsic(strlen)

class TupleType {
public:
    unsigned bits;                                 // the size in the low 12 bits, the base type in the next 5
    TupleType() {}
    TupleType(const TupleType &other) : bits(other.bits) {}
    __forceinline unsigned short ShortSize() const { return (unsigned short)bits & 0xfff; }
    __forceinline unsigned short TypeSize() const { unsigned size = bits & 0xfff; __assume(size != 0x1000); return size; }
    __forceinline unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    __forceinline bool IsMultiByte() const { return BaseType() == 6 || BaseType() == 7; }
    static bool __fastcall EquivType(const TupleType &, const TupleType &);
};

#pragma pack(push, 1)
struct tagSYMBOL {
    int field_0;
    char *volatile name;                           // 0x04 (volatile: the original reads it again at each use)
    char field_8[0x20 - 8];
    unsigned flags;                                // 0x20
    char field_24[0x37 - 0x24];
    tagSYM *copyOf;                                // 0x37
    unsigned baseType : 5;                         // 0x3b
    __forceinline unsigned BaseType() const { unsigned base = baseType; __assume(base != 32); return base; }
};
#pragma pack(pop)

struct tagSYM {
    TupleType type;                                // 0x00
    tagSYMBOL *symbol;                             // 0x04
    unsigned char kind;                            // 0x08
    char field_9[0x24 - 9];
    int size;                                      // 0x24
    char field_28[0x38 - 0x28];
    tagSYM *protectedCopy;                         // 0x38
};

struct tagFUNC {
    char field_0[0x18];
    tagSYMTAB *symtab;                             // 0x18
    char field_1c[0xe4 - 0x1c];
    unsigned flags;                                // 0xe4
};

class Tuple {
public:
    typedef void (__fastcall *Insert)(Tuple *, Tuple *);
    void *field_0;
    Tuple *next;                                   // 0x04
    int opcode;                                    // 0x08
    unsigned char kind;                            // 0x0c
    char field_d[0x10 - 0xd];
    TupleType type;                                // 0x10
    char field_14[0x30 - 0x14];
    Tuple *src;                                    // 0x30
    Tuple *dst;                                    // 0x34
    int field_38;
    unsigned char field_3c;                        // 0x3c

    static void __fastcall InsertBefore(Tuple *, Tuple *);
    static Tuple *__fastcall AppendDst(Tuple *, Tuple *);
    static Tuple *__fastcall AppendSrc(Tuple *, Tuple *);
    static Tuple *__fastcall Copy(Tuple *, tagMEMPOOL);
    static Tuple *__fastcall MakeSym(unsigned long, TupleType, tagSYM *);
    static Tuple *__fastcall MakeDataAddr(unsigned long, tagSYM *);
    static Tuple *__fastcall MakeIndir(unsigned long, TupleType, tagSYM *, long, Tuple *, Tuple *, unsigned, unsigned char);
    static Tuple *__fastcall MakeIntConst(TupleType, __int64);
    static Tuple *__fastcall MakeExcept(unsigned long, TupleType);
    static Tuple *__fastcall MakeUnary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *__fastcall MakeTmpUnary(unsigned long, TupleType, Tuple *, Insert, Tuple *);
    static Tuple *__fastcall MakeMbUnary(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *__fastcall MakeIntrinsic(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, Tuple *, Tuple *,
                                           unsigned short, Insert, Tuple *);
};

// A parameter that is passed by reference, and the size of what it points to.
struct ByRefParameter {
    ByRefParameter *next;
    tagSYMBOL *symbol;
    int size;
};

struct ThreadState {                               // thread-local, at 8
    char field_0[0xdc98];
    TupleType pointerType;                         // 0xdc98
    char field_dc9c[0x10728 - 0xdc9c];
    ByRefParameter *byRefParameters;               // 0x10728
    char field_1072c[0x10734 - 0x1072c];
    int probing;                                   // 0x10734
    char field_10738[0x1074c - 0x10738];
    int intrinsicIsCall;                           // 0x1074c
};
// Defined here so that the link of this file alone puts it at the start of the thread-local block, as c2.dll has it.
struct ThreadBlock { char field_0[8]; ThreadState state; };
__declspec(thread) ThreadBlock tls_0;
static __forceinline ThreadState *State()
{
    ThreadState *state = &tls_0.state;
    __assume(state != 0);
    return state;
}

extern "C" __declspec(dllimport) int __cdecl sprintf_s(char *, unsigned, const char *, ...);
char *__fastcall getmem(unsigned, unsigned);
tagSYMBOL *__fastcall newnametab(tagSYMTAB *, unsigned, long, unsigned short, tagMEMPOOL, int, unsigned long, unsigned char);
tagSYM *__fastcall SymMakeUserVar(tagSYMBOL *);
tagSYM *__fastcall SymMakeEquiv(tagSYM *, TupleType, unsigned long, long);
TupleType __fastcall p2type(unsigned, unsigned long, unsigned short, unsigned short);
extern const unsigned long SymExtractOpcode[];
void __fastcall GSMakeArrayPadIfNeeded(tagFUNC *, tagSYMBOL *);
// The bodies of these two are here (they belong to src/pogomd/probe.cpp and src/cgintrin/pas.cpp) because the whole-program
// link knew that they change neither ecx nor edx.
__declspec(noinline) int __fastcall PogoMdIntrinIsCall(unsigned short number)
{
    int intrinsic = number;
    return intrinsic == 0xd8 || intrinsic == 0xdb || intrinsic == 0x11e || intrinsic == 0x12b
        || (intrinsic > 0x150 && intrinsic <= 0x152);
}
__declspec(noinline) int CgiIntrinProducesFlow(unsigned short number)
{
    int intrinsic = number;
    return intrinsic >= 0xa3 && (intrinsic <= 0xa7 || intrinsic == 0xaa || intrinsic == 0xd8 || (unsigned)(intrinsic - 843) <= 4);
}
tagPROBEINFO *__fastcall PogoSetCallIntrInfo(Tuple *, unsigned);
unsigned __fastcall LoGetCorrectOprAlignment(Tuple *, unsigned, unsigned);
// Other callers pass other numbers: with the only call below the link would drop the argument.
int IntrinsicIsCall(unsigned short number)
{
    return PogoMdIntrinIsCall(number) || CgiIntrinProducesFlow(number);
}
extern TupleType g_103e79b4, g_103e79b8;           // the integer types of 4 bytes

static __forceinline ByRefParameter *FindByRefParameter(tagSYMBOL *symbol)
{
    ByRefParameter *p = State()->byRefParameters;
    while (p != 0) {
        if (p->symbol == symbol)
            break;
        p = p->next;
    }
    return p;
}

// @ 0x1016e610 forced 0,1,2,4,10,11,12,13,14,15,16,28,29,31,33,30,32,5,6,8,9,17,18,3/7,19,20,21,22,23,24,25,26,27; conv ?p2type@@YI?AVTupleType@@IKGG@Z dead=3,4; conv ?MakeIntrinsic@Tuple@@SIPAV1@KVTupleType@@PAV1@1111GP6IX11@Z1@Z dead=0; recalc t1076#2 on; reg s1324 esi; reg t1042 edx
void __fastcall GSMakeProtectedCopy(tagFUNC *func, Tuple *, tagSYM *sym, Tuple *operand, Tuple *before, Tuple **except)
{
    unsigned char baseType = sym->symbol->BaseType();
    Tuple *source = operand;
    func->flags |= 1;
    const TupleType *operandTypePointer = &operand->type;
    __assume(operandTypePointer != 0);
    const TupleType &operandType = *operandTypePointer;
    int size;
    if (operandType.IsMultiByte())
        size = sym->size;
    else
        size = operandType.ShortSize();
    if (sym->symbol->flags & 8) {
        ByRefParameter *parameter = FindByRefParameter(sym->symbol);
        if (parameter != 0) {
            size = parameter->size;
            baseType = 6;
            TupleType byRefType;
            byRefType = p2type(6, size, 0, 0);
            source = Tuple::MakeIndir(0x4fe, byRefType, 0, 0, operand, 0, 0, 0xff);
        }
    }
    tagSYMBOL *copy = newnametab(func->symtab, baseType, size, 1, POOL_FUNCTION, 1, sym->symbol->flags & 0x44000000, 0);
    tagSYMBOL *symbol = sym->symbol;
    if (symbol->name != 0) {
        unsigned length = strlen(symbol->name) + sizeof("GSCopy") + 1;
        char *name = getmem(0, length);
        sprintf_s(name, length, "%s$%s", symbol->name, "GSCopy");
        copy->name = name;
        copy->copyOf = sym;
    }
    sym->protectedCopy = SymMakeUserVar(copy);
    TupleType type = sym->protectedCopy->type;
    
    tagSYM *equiv = SymMakeEquiv(sym->protectedCopy, type, type.TypeSize(), 0);
    Tuple *target = Tuple::MakeSym(SymExtractOpcode[equiv->kind], type, equiv);
    if (type.IsMultiByte()) {
        if (size < 0x1000) {
            Tuple::MakeMbUnary(0x525, type, target, source, Tuple::MakeIntConst(g_103e79b8, type.TypeSize()),
                               Tuple::InsertBefore, before);
        } else {
            Tuple *count = Tuple::MakeTmpUnary(0x50d, g_103e79b4, Tuple::MakeIntConst(g_103e79b4, size),
                                               Tuple::InsertBefore, before)->dst;
            Tuple *from;
            if (source != operand)
                from = Tuple::MakeTmpUnary(0x50d, State()->pointerType, Tuple::Copy(operand, POOL_FUNCTION),
                                           Tuple::InsertBefore, before);
            else
                from = Tuple::MakeTmpUnary(0x50d, State()->pointerType,
                                           Tuple::MakeDataAddr(SymExtractOpcode[sym->kind], sym),
                                           Tuple::InsertBefore, before);
            from = from->dst;
            Tuple *to = Tuple::MakeTmpUnary(0x50d, State()->pointerType,
                                            Tuple::MakeDataAddr(SymExtractOpcode[equiv->kind], equiv),
                                            Tuple::InsertBefore, before)->dst;
            Tuple *call = Tuple::MakeIntrinsic(0, State()->pointerType, 0, to, from, count, 0, 0xac,
                                               Tuple::InsertBefore, before);
            if (source != operand) {
                unsigned targetAlign = LoGetCorrectOprAlignment(target, 8, 8);
                unsigned sourceAlign = LoGetCorrectOprAlignment(source, 8, 8);
                Tuple *first = Tuple::MakeTmpUnary(0x50d, g_103e79b4, Tuple::MakeIntConst(g_103e79b4, targetAlign),
                                                   Tuple::InsertBefore, call);
                Tuple *second = Tuple::MakeTmpUnary(0x50d, g_103e79b4, Tuple::MakeIntConst(g_103e79b4, sourceAlign),
                                                    Tuple::InsertBefore, call);
                Tuple::AppendSrc(call, first->dst);
                Tuple::AppendSrc(call, second->dst);
            }
            if (State()->probing != 0 && (PogoMdIntrinIsCall(0xac) || CgiIntrinProducesFlow(0xac))) {
                State()->intrinsicIsCall = 1;
                PogoSetCallIntrInfo(call, 0)->field_49 |= 0x20;
            }
        }
    } else {
        Tuple::MakeUnary(0x510, type, target, operand, Tuple::InsertBefore, before);
    }
    if (TupleType::EquivType(State()->pointerType, operandType)) {
        if (*except == 0) {
            Tuple *handler = Tuple::MakeExcept(0x577, State()->pointerType);
            handler->field_3c |= 2;
            *except = handler;
        }
        Tuple::AppendDst(*except, operand);
    } else {
        Tuple *handler = Tuple::MakeExcept(0x577, operandType);
        handler->field_3c |= 2;
        Tuple::AppendDst(handler, operand);
        Tuple::InsertBefore(before, handler);
    }
    GSMakeArrayPadIfNeeded(func, sym->symbol);
}
