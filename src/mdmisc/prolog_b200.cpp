// build: ltcg
// The code at the start of a function (mdmisc.obj). The callees with a body here are the ones the whole-program link
// looked into: FindNextOpcode leaves its first argument in ecx, and Remove ignores its last one.
class ValidateNoWorkerWrite;
template <class T, class V> class AccessControlled { public: T value; };

enum TyBaseType { TY_MULTIBYTE = 0xc };
enum TyFEAlign { TY_ALIGN_DEFAULT = 0 };
class TupleType {
    void Init(TyBaseType base, unsigned short size, TyFEAlign align);
public:
    unsigned bits;                  // bits 0..11 the size in bytes, 12..16 the base type
    TupleType() {}
    __forceinline explicit TupleType(unsigned value) : bits(value) {}
    __forceinline TupleType(TyBaseType base, unsigned short size) { Init(base, size, TY_ALIGN_DEFAULT); }
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};
// Kept out of line, as in the original; the second caller keeps its arguments from being taken for constants.
__declspec(noinline) void TupleType::Init(TyBaseType base, unsigned short size, TyFEAlign)
{
    bits = (size & 0xfff) | ((base & 0x1f) << 12);
}
TupleType MakeTupleType(TyBaseType base, unsigned short size) { return TupleType(base, size); }
extern TupleType g_103fa804;
extern TupleType g_103fa808;        // the type of an address
extern TupleType g_103fa810;        // the type of the condition codes

struct tagSYMBOL {
    char field_0[0x20];
    unsigned flags;                 // 0x20: 0x40: the arguments' registers are stored at the start
};
struct tagSYM {
    char field_0[0x20];
    unsigned long physReg;          // 0x20
    char field_24[0x64 - 0x24];
};
class Tuple {
public:
    typedef void (__fastcall *InsertFn)(Tuple *, Tuple *);
    void *vtable;
    Tuple *next;                    // 0x04
    unsigned long opcode;           // 0x08
    unsigned char kind;             // 0x0c
    unsigned char flags;
    char field_e[0x18 - 0xe];
    Tuple *prev;                    // 0x18
    unsigned operandFlags;          // 0x1c
    unsigned short line;            // 0x20
    char field_22[0x2c - 0x22];
    Tuple *parameters;              // 0x2c
    Tuple *src;                     // 0x30
    Tuple *dst;                     // 0x34

    static Tuple *FindNext(Tuple *t, unsigned char kind);
    static Tuple *FindNextOpcode(Tuple *t, unsigned long opcode);
    static void Remove(Tuple *t, int);
    static void Free(Tuple *t);
    static void InsertAfter(Tuple *where, Tuple *t);
    static Tuple *AppendSrc(Tuple *t, Tuple *src);
    static Tuple *AppendDst(Tuple *t, Tuple *dst);
    static Tuple *Volatilize(Tuple *t, int);
    static Tuple *MakePhysReg(unsigned long reg, TupleType type);
    static Tuple *MakeReg(unsigned long opcode, TupleType type, tagSYM *sym, tagSYM *base);
    static Tuple *MakeUserVar(tagSYMBOL *symbol);
    static Tuple *MakeIntConst(TupleType type, __int64 value);
    static Tuple *MakeEa(unsigned long opcode, TupleType type, tagSYM *sym, long offset, Tuple *base, Tuple *index);
    static Tuple *MakeIndir(unsigned long opcode, TupleType type, tagSYM *sym, long offset, Tuple *base, Tuple *index,
                            unsigned int, unsigned char);
    static Tuple *MakeUnary(unsigned long opcode, TupleType type, Tuple *dst, Tuple *src, InsertFn insert,
                            Tuple *where);
    static Tuple *MakeBinary(unsigned long opcode, TupleType type, Tuple *dst, Tuple *left, Tuple *right,
                             InsertFn insert, Tuple *where);
};
__declspec(noinline) Tuple *Tuple::FindNextOpcode(Tuple *t, unsigned long opcode)
{
    for (t = t->next; t && t->opcode != opcode; t = t->next)
        ;
    return t;
}
__declspec(noinline) void Tuple::Remove(Tuple *t, int)
{
    t->prev->next = t->next;
    t->next->prev = t->prev;
    Free(t);
}

struct Block {
    char field_0[0x1c];
    Tuple *first;                   // 0x1c
};
struct tagFLOWGRAPH { Block *first, *last; };
struct tagREGION {
    char field_0[4];
    int kind;                       // 0x04
    char field_8[0x24 - 8];
    tagSYMBOL *field_24;            // 0x24
    char field_28[4];
    tagSYMBOL *field_2c;            // 0x2c
    char field_30[8];
    int frameOffset;                // 0x38
};
struct tagFUNC {
    tagSYMBOL *symbol;              // 0x00
    char field_4[4];
    tagFLOWGRAPH *blocks;           // 0x08
    char field_c[0x2c - 0xc];
    tagREGION *regions;             // 0x2c
    char field_30[0x48 - 0x30];
    int firstLine;                  // 0x48
    int alignment;                  // 0x4c
    unsigned frameRegOffset;        // 0x50: how far above the stack pointer the frame register points
    char field_54[4];
    unsigned long frameReg;         // 0x58
    unsigned char field_5c;         // bit 0: the frame is aligned at run time
    char field_5d[0x68 - 0x5d];
    tagSYMBOL *cookie;              // 0x68: where the security cookie is kept
    char field_6c[4];
    unsigned frameSize;             // 0x70
    tagSYM *localBase;              // 0x74
    tagSYM *paramBase;              // 0x78
    tagSYM *cookieBase;             // 0x7c
    char field_80[0x98 - 0x80];
    int pushedRegs;                 // 0x98
    char field_9c;
    unsigned char field_9d;
    char field_9e[0xa4 - 0x9e];
    int outArgs;                    // 0xa4
    char field_a8[0xb8 - 0xa8];
    int field_b8;
    char field_bc[4];
    int field_c0;
    char field_c4[0xe4 - 0xc4];
    unsigned flags;                 // 0xe4
    unsigned flags2;                // 0xe8
};
struct tagMOD { char field_0[0x396]; unsigned char flags_396; };
struct ThreadState {
    char field_0[0x850];
    tagMOD *module;                 // 0x850
    char field_854[0xdcb0 - 0x854];
    int field_dcb0;
    char field_dcb4[0xdcbc - 0xdcb4];
    int line;                       // 0xdcbc
    char field_dcc0[0xdcdc - 0xdcc0];
    int field_dcdc;
    char field_dce0[0x1073c - 0xdce0];
    int pogo;                       // 0x1073c
    char field_10740[0x113f4 - 0x10740];
    tagSYM *registers;              // 0x113f4
    char field_113f8[0x116bc - 0x113f8];
    int field_116bc;
    int field_116c0;
    int field_116c4;
    char field_116c8[0x11964 - 0x116c8];
    int pushes;                     // 0x11964
};
__declspec(thread) ThreadState tls_0;

extern AccessControlled<int, ValidateNoWorkerWrite> RTC_GZFlag;
extern AccessControlled<long, ValidateNoWorkerWrite> StackThreshold;
extern AccessControlled<tagSYMBOL *, ValidateNoWorkerWrite> SecurityCookie;
extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)
extern const int g_10009fc8[];      // the registers of the arguments

int LoFindArgReg();
Tuple *SavePushCallees(tagFUNC *, Tuple *, int);
Tuple *SaveCallees(tagFUNC *, Tuple *, unsigned long *saved, int);
Tuple *MdmGenChkstk(Tuple *size, Tuple *where);
void MdmPatchSetJmps(tagFUNC *);
void PogoGenEntry(tagFUNC *, Tuple *);
Tuple *RtcMDInsertStackInitialization(tagFUNC *, Tuple *, unsigned long);

enum { REG_AX = 1, REG_SP = 5, REG_BP = 6, REG_95 = 0x95, REG_FLAGS = 0x161 };

static __forceinline int Slots(int n) { int bytes = n; __assume(n < 100); return bytes * 8; }
// The original keeps an unused copy of the type on the stack.
static __forceinline TupleType Copy(const TupleType &type)
{
    unsigned bits = type.bits;
    TupleType copy;
    *(volatile unsigned *)&copy.bits = bits;
    return TupleType(bits);
}

// Writes the start of the function between its two marks: the pushes, the frame register, the stack frame, the saved
// registers and the security cookie. Returns the size of the frame.

// @ 0x10092c80 open 85% frame: the calls, their arguments and the tests agree. With `frame align on` what is left is stack slots: the original keeps symbol, offset, both TupleType locals, xmm and saved in one slot, ours gives each local whose address is taken one of its own (cjoin is refused: LiveOnDef). Then registers (last in esi; the constants 0x80000 and 0x595, kept in registers here, go away with spill lines) and the block order. Inline helpers for the two stores, Init with and without a body, and fit were tried
unsigned long MdmGenProlog(tagFUNC *func)
{
    tagSYMBOL *symbol = *(tagSYMBOL *volatile *)&func->symbol;     // read first, as in the original
    tls_0.pushes = 0;
    Tuple *t = func->blocks->first->first->next;
    while (t && t->kind != 0x16)
        t = t->next;
    while (t->opcode != 0x595) {
        _ReadWriteBarrier();
        if (t->opcode == 0x596)
            break;
        t = t->next;
    }
    Tuple *where = t->prev;
    tls_0.line = where->line;
    _ReadWriteBarrier();                // the original reads the line again
    unsigned short line = where->line;
    if (line)
        tls_0.field_dcb0 = line + func->firstLine;

    if (symbol->flags & 0x40) {
        int offset = tls_0.field_116c0;
        tls_0.field_116bc = tls_0.field_116c4;
        int arg;
        while ((arg = LoFindArgReg()) != -1) {
            Tuple *reg = Tuple::MakePhysReg(g_10009fc8[arg], g_103fa808);
            Tuple *sp = Tuple::MakePhysReg(REG_SP, g_103fa808);
            Tuple *slot = Tuple::MakeIndir(0x4fe, g_103fa808, 0, offset, sp, 0, 1, 0xff);
            where = Tuple::MakeUnary(0x13b, g_103fa808, slot, reg, Tuple::InsertAfter, where);
            offset += 8;
        }
    }
    if ((func->flags2 & 0x80) && (func->flags2 & 0xc000000))
        func->flags2 |= 0x10000000;
    if ((func->flags2 & 0x80) && !(func->flags2 & 0x10000000)) {
        where = Tuple::MakeUnary(0x1fe, g_103fa804, Tuple::MakePhysReg(REG_SP, g_103fa808),
                                 Tuple::MakePhysReg(REG_SP, g_103fa808), Tuple::InsertAfter, where);
        Tuple::AppendSrc(where, Tuple::MakePhysReg(REG_FLAGS, g_103fa810));
        tls_0.pushes = 1;
    } else {
        tls_0.pushes = 0;
    }

    Tuple *at = SavePushCallees(func, where, func->field_9d);
    if (func->frameReg) {
        // The frame register points into the frame, so that a one-byte offset reaches more of it.
        unsigned offset = func->frameSize;
        if (offset > 0x100) {
            if (func->outArgs > 0x80)
                offset = func->outArgs + 0x80;
            else
                offset = 0x100;
        } else if (offset > 0x80) {
            Tuple *p = Tuple::FindNext(func->blocks->first->first, 0x17)->parameters;
            unsigned above = 0;
            for (; p; p = p->next)
                above += 8;
            if (above <= 0x20)
                above = 0x20;
            above = above + 8 + func->pushedRegs * 8;
            if (above >= 0x80)
                above = 0x80;
            offset = offset - 0x87 + above;
        }
        func->frameRegOffset = offset;
        if (offset == func->frameSize)
            at = Tuple::MakeUnary(0x13b, g_103fa808, Tuple::MakePhysReg(func->frameReg, g_103fa808),
                                  Tuple::MakePhysReg(REG_SP, g_103fa808), Tuple::InsertAfter, at);
        else
            at = Tuple::MakeUnary(0x114, g_103fa808, Tuple::MakePhysReg(func->frameReg, g_103fa808),
                                  Tuple::MakeEa(0x4fe, g_103fa808, 0, offset - func->frameSize, Tuple::MakePhysReg(REG_SP, g_103fa808), 0),
                                  Tuple::InsertAfter, at);
    }
    if (func->flags2 & 0x4000000)
        func->field_c0 = func->frameSize + Slots(tls_0.pushes - 1);
    if (func->flags2 & 0x8000000) {
        int offset = Slots(tls_0.pushes - 1);
        TupleType type(TY_MULTIBYTE, 16);
        Tuple *sp = Tuple::MakePhysReg(REG_SP, g_103fa808);
        TupleType vector = type;
        Tuple *xmm = Tuple::MakePhysReg(REG_95, vector);
        Tuple *slot = Tuple::MakeIndir(0x4fe, vector, 0, offset, sp, 0, 6, 0xff);
        at = Tuple::Volatilize(Tuple::MakeUnary(0x141, vector, xmm, slot, Tuple::InsertAfter, at), 1);
    }

    unsigned size = func->frameSize;
    if (size) {
        if (size >= (unsigned)StackThreshold.value) {
            at = MdmGenChkstk(Tuple::MakeIntConst(g_103fa808, size), at->next);
        } else {
            at = Tuple::MakeBinary(0x29e, g_103fa808,
                                   Tuple::MakeReg(0x4fb, Copy(g_103fa808), &tls_0.registers[REG_SP], &tls_0.registers[REG_SP]),
                                   Tuple::MakeReg(0x4fb, Copy(g_103fa808), &tls_0.registers[REG_SP], &tls_0.registers[REG_SP]),
                                   Tuple::MakeIntConst(g_103fa808, size), Tuple::InsertAfter, at);
            Tuple::AppendDst(at, Tuple::MakeReg(0x4fb, Copy(g_103fa810), &tls_0.registers[REG_FLAGS],
                                                &tls_0.registers[REG_FLAGS]));
        }
    }
    if (func->flags2 & 0x8000000) {
        TupleType type(TY_MULTIBYTE, 16);
        Tuple *sp = Tuple::MakePhysReg(REG_SP, g_103fa808);
        TupleType vector = type;
        Tuple *xmm = Tuple::MakePhysReg(REG_95, vector);
        Tuple *slot = Tuple::MakeIndir(0x4fe, vector, 0, func->field_b8, sp, 0, 6, 0xff);
        at = Tuple::Volatilize(Tuple::MakeUnary(0x141, vector, slot, xmm, Tuple::InsertAfter, at), 1);
    }

    if ((func->flags2 & 0x4000000) && func->paramBase == &tls_0.registers[REG_BP]) {
        int offset = func->field_b8 - func->field_c0;
        if (!(func->flags & 0x80000))
            func->regions->frameOffset = offset;
    } else if (func->paramBase != &tls_0.registers[REG_SP]) {
        int offset = func->field_b8;
        if (offset) {
            at = Tuple::MakeUnary(0x114, g_103fa808,
                                  Tuple::MakeReg(0x4fb, g_103fa808, func->paramBase, func->paramBase),
                                  Tuple::MakeEa(0x4fe, g_103fa808, 0, offset, Tuple::MakePhysReg(REG_SP, g_103fa808), 0),
                                  Tuple::InsertAfter, at);
            if (func->flags & 0x800)
                MdmPatchSetJmps(func);
        } else {
            at = Tuple::MakeUnary(0x13b, g_103fa808,
                                  Tuple::MakeReg(0x4fb, g_103fa808, func->paramBase, func->paramBase),
                                  Tuple::MakePhysReg(REG_SP, g_103fa808), Tuple::InsertAfter, at);
        }
        if (!(func->flags & 0x80000))
            func->regions->frameOffset = offset;
    } else if (!(func->flags & 0x80000) && (func->field_5c & 1)) {
        func->regions->frameOffset = func->field_b8;
    }

    Tuple *mark = at->next;
    if (mark->opcode == 0x596) {
        Tuple *other = mark;
        mark = Tuple::FindNextOpcode(other, 0x595);
        Tuple::Remove(other, 0);
    }
    if (tls_0.pogo == 1) {
        if (!(func->flags & 0x80000))
            PogoGenEntry(func, mark->next);
    }
    unsigned long saved;
    Tuple *last = SaveCallees(func, mark->prev, &saved, func->field_9d);
    if (!(func->flags & 0x80000) && (func->field_5c & 1)) {
        tagSYM *base = func->localBase;
        int offset = func->field_b8 + func->alignment;
        last = Tuple::MakeUnary(0x114, g_103fa808, Tuple::MakeReg(0x4fb, g_103fa808, func->localBase, func->localBase),
                                Tuple::MakeEa(0x4fe, g_103fa808, 0, offset, Tuple::MakePhysReg(REG_SP, g_103fa808), 0),
                                Tuple::InsertAfter, last);
        last = Tuple::MakeBinary(0xa, g_103fa808, Tuple::MakeReg(0x4fb, g_103fa808, base, base),
                                 Tuple::MakeReg(0x4fb, g_103fa808, base, base),
                                 Tuple::MakeIntConst(g_103fa808, -func->alignment), Tuple::InsertAfter, last);
        Tuple::AppendDst(last, Tuple::MakePhysReg(REG_FLAGS, g_103fa810));
    }
    if (tls_0.field_dcdc || RTC_GZFlag.value) {
        if (saved > 0)
            last = RtcMDInsertStackInitialization(func, last, saved);
    }
    if ((tls_0.module->flags_396 & 1) && func->cookie) {
        Tuple *reg = Tuple::MakePhysReg(REG_AX, g_103fa808);
        last = Tuple::MakeUnary(0x13b, g_103fa808, reg, Tuple::MakeUserVar(SecurityCookie.value), Tuple::InsertAfter,
                                last);
        last = Tuple::MakeBinary(0x2b5, g_103fa808, reg, reg,
                                 Tuple::MakePhysReg(func->cookieBase->physReg, g_103fa808), Tuple::InsertAfter, last);
        Tuple::AppendDst(last, Tuple::MakePhysReg(REG_FLAGS, g_103fa810));
        last = Tuple::MakeUnary(0x13b, g_103fa808, Tuple::MakeUserVar(func->cookie), reg, Tuple::InsertAfter, last);
        last->dst->operandFlags |= 0x100;
        Tuple::Volatilize(last, 1);
    }
    tagREGION *region = func->regions;
    if (region && ((region->kind == 2 && region->field_24) || (region->kind == 5 && region->field_2c))) {
        Tuple *slot = Tuple::MakeUserVar(region->kind == 2 ? region->field_24 : region->field_2c);
        Tuple::MakeUnary(0x13b, g_103fa808, slot, Tuple::MakePhysReg(REG_SP, g_103fa808), Tuple::InsertAfter, mark);
    }
    return size;
}
