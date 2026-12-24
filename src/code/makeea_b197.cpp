// makeEA: writes the ModRM byte, the SIB byte and the displacement of a memory or register operand.

struct tagSYM {
    char field_0[4];
    tagSYM *field_4;                                // 0x04
    unsigned char kind;                             // 0x08
    char field_9[3];
    tagSYM *field_c;                                // 0x0c: of an operand's register, the hardware register
    char field_10[0x10];
    unsigned long field_20;                         // 0x20: number of a hardware register, or flags
    char field_24[4];
    long offset;                                    // 0x28
    unsigned code;                                  // 0x2c: the register's number in an instruction
    char field_30[0x12];
    unsigned char field_42;                         // 0x42
    char field_43[0x21];
};

class TupleType {
public:
    unsigned bits;
    static bool EquivType(const TupleType &a, const TupleType &b);
    __forceinline unsigned Base() const { return bits >> 12 & 0x1f; }
    __forceinline unsigned short Size() const { return *(const unsigned short *)&bits & 0xfff; }
};
extern const TupleType g_103e7368, g_103e736c, g_103e7370;

class Tuple {
public:
    void *vtable;
    Tuple *next;
    int opcode;                                     // 0x08
    int field_c;
    TupleType type;                                 // 0x10
    int field_14;
    int field_18;
    unsigned char scale;                            // 0x1c
    char field_1d[7];
    tagSYM *sym;                                    // 0x24
    tagSYM *reg;                                    // 0x28
    tagSYM *indirectSym;                            // 0x2c
    Tuple *base;                                    // 0x30
    Tuple *index;                                   // 0x34
    long disp;                                      // 0x38
};

struct tagFUNC {
    char field_0[0x50];
    int field_50;
    char field_54[4];
    int field_58;
    unsigned char field_5c;
    char field_5d[0x17];
    tagSYM *field_74;
    tagSYM *field_78;
    char field_7c[0x44];
    int field_c0;
    char field_c4[0x20];
    unsigned field_e4;
    unsigned field_e8;
};
struct ThreadState {
    char field_0[0xdccc];
    tagFUNC *func;                                  // 0xdccc
    char field_dcd0[0x113f4 - 0xdcd0];
    tagSYM *regs;                                   // 0x113f4
    char field_113f8[0x115bc - 0x113f8];
    unsigned char *Cp;                              // 0x115bc: where the next byte of code goes
};
extern __declspec(thread) ThreadState tls_0;

struct tagSYMBOL;
class ValidateNoWorkerWrite {};
template <class T, class V> class AccessControlled { public: T value; };
extern AccessControlled<tagSYMBOL *, ValidateNoWorkerWrite> STls;
extern int g_1001b2dc[];                            // displacement size (0, 1 or 4) -> mod bits

int get_mod(Tuple *, Tuple *, int *);
int sign_extend(long);
tagSYM *get_local_base_reg(Tuple *, long *);
int immed(unsigned char, Tuple *, Tuple *, int, int, int, char);

static __forceinline int IsSigned(tagSYM *type) { return type ? type->field_42 >> 7 : 0; }

// get_local_base_reg and get_mod where they stand inline. `place` only keeps the copies apart, so that each can be
// forced by itself.
template <int place> static __forceinline tagSYM *LocalBase(Tuple *op, long *out)
{
    tagSYM *sym;
    long disp;
    if (op->opcode == 0x4fc) {
        sym = op->sym;
        disp = 0;
    } else {
        sym = op->indirectSym;
        disp = op->disp;
    }
    disp += sym->offset;
    tagSYM *base;
    if (sym->kind == 5 || IsSigned(sym->field_c->field_4))
        base = tls_0.func->field_78;
    else
        base = tls_0.func->field_74;
    if (tls_0.func->field_58 != 0) {
        long d = disp - tls_0.func->field_50;
        if (disp < -128 || disp > 127 || d >= -128 && d <= 127) {
            disp = d;
            base = &tls_0.regs[tls_0.func->field_58];
        }
    } else if (!(tls_0.func->field_e4 & 0x80000) && (tls_0.func->field_e8 & 0x4000000) && !(tls_0.func->field_5c & 1)) {
        tagSYM *frame = &tls_0.regs[6];
        if (base != frame) {
            long d = disp - tls_0.func->field_c0;
            if ((disp < -128 || disp > 127) && d >= -128 && d <= 127) {
                disp = d;
                base = frame;
            }
        }
    }
    if (out)
        *out = disp;
    return base;
}

static __forceinline int SymbolSize(tagSYM *sym)
{
    tagSYM *type = sym->field_c->field_4;
    if (type && (type->field_20 & 0x1000) && (tagSYMBOL *)type->field_c == STls.value)
        return 1;
    return 4;
}

static __forceinline int ModOfLocal(Tuple *op, int &size)
{
    tagSYM *sym = op->opcode == 0x4fc ? op->sym : op->indirectSym;
    if (!sym) {
        if (op->disp || op->base->reg->field_c->field_20 == 6 || op->base->reg->field_c->field_20 == 0xe)
            size = sign_extend(op->disp) ? 1 : 4;
        else
            size = 0;
    } else if (op->opcode == 0x4fc || op->opcode == 0x500) {
        long disp;
        tagSYM *base = LocalBase<1>(op, &disp);
        if (disp || base == &tls_0.regs[6] || base == &tls_0.regs[14])
            size = (char)disp == disp ? 1 : 4;
        else
            size = 0;
    } else {
        size = SymbolSize(sym);
    }
    return g_1001b2dc[size];
}

static __forceinline int ModOfIndirect(Tuple *op, int &size)
{
    tagSYM *sym = op->opcode == 0x4fc ? op->sym : op->indirectSym;
    if (!sym) {
        long disp = op->disp;
        if (disp || op->base->reg->field_c->field_20 == 0xe || op->base->reg->field_c->field_20 == 6)
            size = (char)disp == disp ? 1 : 4;
        else
            size = 0;
    } else if (op->opcode == 0x4fc || op->opcode == 0x500) {
        long disp;
        tagSYM *base = get_local_base_reg(op, &disp);
        if (disp || base == &tls_0.regs[6] || base == &tls_0.regs[14])
            size = sign_extend(disp) ? 1 : 4;
        else
            size = 0;
    } else {
        size = SymbolSize(sym);
    }
    return g_1001b2dc[size];
}

static __forceinline bool Same(const TupleType &a, const TupleType &b) { return a.bits == b.bits; }

static __forceinline bool IsSmallVector(const TupleType &type)
{
    return type.Base() == 0xc && type.Size() <= 0x10 || type.Base() == 0xd && type.Size() <= 0x10 ||
           type.Base() == 0xe && type.Size() <= 0x10;
}

// The hardware register of an index operand: a vector register stands for itself.
template <int place> static __forceinline tagSYM *IndexReg(Tuple *t)
{
    tagSYM *reg = t->reg;
    const TupleType &type = t->type;
    if (TupleType::EquivType(type, g_103e7370) || TupleType::EquivType(type, g_103e736c) ||
        TupleType::EquivType(type, g_103e7368) || IsSmallVector(type))
        return reg;
    return reg->field_c;
}

template <int place> static __forceinline tagSYM *IndexRegInline(Tuple *t)
{
    tagSYM *reg = t->reg;
    const TupleType &type = t->type;
    if (Same(type, g_103e7370) || Same(type, g_103e736c) || Same(type, g_103e7368) || IsSmallVector(type))
        return reg;
    return reg->field_c;
}

// Writes a byte of code.
#define EMIT(byte) *tls_0.Cp++ = (unsigned char)(byte)

// get_mod with the size in a variable of its own, so that `size` can stay in a register.
static __forceinline int ModOf(Tuple *instr, Tuple *op, int &size)
{
    int value;
    int mod = get_mod(instr, op, &value);
    size = value;
    return mod;
}

#define REX_REG()          \
    if (reg > 7) {         \
        if (reg >= 0x10)   \
            rex |= 0x40;   \
        else               \
            rex |= 4;      \
    }

// @ 0x100c2d20 open 76% other: whole body. The original is profiled code with 872 bytes moved away. A guessed profile (speed off, counts for this function and its inlined helpers) brings back the shape, but the registers still differ: rex stays in its stack byte and cl, `size` in edx, and the thread's block is taken before the call of get_mod
void makeEA(Tuple *instr, Tuple *op, int number, char *allRex, int extra, unsigned char flag)
{
    int size;
    int reg = number;
    if (number > 0xf)
        number -= 0xf;
    unsigned char modrm = (number & 7) << 3;
    unsigned char rex = 0;

    switch (op->opcode) {
    case 0x4fb: {
        int code = op->reg->code;
        if (code > 7) {
            if (code >= 0x10) {
                code -= 0xf;
                rex = 0x40;
            } else {
                rex = 1;
            }
        }
        EMIT(code % 8 | modrm | 0xc0);
        REX_REG();
        *allRex |= rex;
        return;
    }
    case 0x4fc: {
        long disp;
        tagSYM *base = LocalBase<0>(op, &disp);
        int code = base->code;
        if (base == &tls_0.regs[5]) {
            EMIT(ModOfLocal(op, size) | modrm | 4);
            EMIT((code & 7) << 3 | code & 7);
        } else {
            EMIT(ModOf(instr, op, size) | code & 7 | modrm);
        }
        if (code > 7)
            rex |= 1;
        REX_REG();
        break;
    }
    case 0x4fd:
    case 0x502:
    case 0x505:
    case 0x506:
        EMIT(modrm | 5);
        size = 4;
        REX_REG();
        break;
    case 0x4fe: {
        tagSYM *base = op->base->reg->field_c;
        int code = base->code;
        if (base->field_20 == 5 || base->field_20 == 0xd) {
            EMIT(ModOf(instr, op, size) | modrm | 4);
            unsigned char stack = tls_0.regs[5].code & 7;
            EMIT(stack << 3 | stack);
        } else {
            EMIT(ModOfIndirect(op, size) | code & 7 | modrm);
        }
        if (code > 7)
            rex |= 1;
        REX_REG();
        break;
    }
    case 0x4ff: {
        if (IndexRegInline<0>(op->index)->field_20 == 5) {
            Tuple *t = op->base;
            op->base = op->index;
            op->index = t;
        }
        int index = IndexRegInline<1>(op->index)->code;
        int base = op->base->reg->field_c->code;
        EMIT(ModOf(instr, op, size) | modrm | 4);
        EMIT((op->scale << 3 | index & 7) << 3 | base & 7);
        if (base > 7)
            rex |= 1;
        REX_REG();
        if (index > 7)
            rex |= 2;
        break;
    }
    case 0x500: {
        tagSYM *base = get_local_base_reg(op, 0);
        int index = IndexReg<0>(op->index)->code;
        EMIT(ModOf(instr, op, size) | modrm | 4);
        EMIT((op->scale << 3 | index & 7) << 3 | base->code & 7);
        if (base->code > 7)
            rex |= 1;
        REX_REG();
        if (index > 7)
            rex |= 2;
        break;
    }
    case 0x501: {
        int index = IndexReg<1>(op->index)->code;
        EMIT(modrm | 4);
        EMIT((op->scale << 3 | index & 7) << 3 | 5);
        size = 4;
        if (index > 7)
            rex |= 2;
        REX_REG();
        break;
    }
    case 0x504:
        EMIT(modrm | 4);
        EMIT(0x25);
        size = 4;
        REX_REG();
        break;
    default:
        __assume(0);
    }
    *allRex |= rex;
    immed(flag, instr, op, size, 0, extra, *allRex);
}
