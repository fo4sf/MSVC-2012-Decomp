// Binary operations of managed code (lowerw.obj).
// build: ltcg /Ob1 /Zc:wchar_t-
#include "managed.h"

extern s_realt Flzero;
// The state of the thread that this file reads. One struct, because the link gives each variable of its own another
// place than it has in the original.
struct ThreadState {
    char field_0[0xdcb8];
    int lineBase;                       // 0xdcb8: the line of the file before the function's first
    char field_dcbc[0xed60 - 0xdcbc];
    tagBV *divisionLines;               // 0xed60: lines warned of: division by zero
    tagBV *remainderLines;              // 0xed64: and remainder by zero
};
__declspec(thread) ThreadState tls_0;

unsigned long LinVirtualToPhysicalLine(unsigned long);
void SbvSetBit(tagBV *, unsigned long);
unsigned char SbvTestBit(tagBV *, unsigned long);
void __cdecl warning(unsigned, int, ...);

// fmath.obj's comparison (0x1014e140), here so that the link passes its arguments in registers, as in
// src/wpautl/constant_equality.cpp. mask: 1 equal, 2 greater, 4 less.
extern "C" int __cdecl _FMcompare(unsigned short mask, const s_realt *a, const s_realt *b)
{
    volatile double x = *(const double *)a, y = *(const double *)b;
    double left = x, right = y;
    unsigned short relation = left == right ? 1 : left > right ? 2 : 4;
    if (mask & relation)
        return 1;
    return 0;
}

// Another caller, as the whole program has many: without one the link folds the arguments of the only call into
// _FMcompare.
int CompareReals(const s_realt *a, const s_realt *b)
{
    return _FMcompare(4, a, b) ? -1 : _FMcompare(2, a, b);
}

static __forceinline unsigned long PhysicalLine(Tuple *t)
{
    return LinVirtualToPhysicalLine(t->line + tls_0.lineBase);
}

// The opcode for signed operands; the one after it is for unsigned ones.
static __forceinline unsigned long BySign(TupleType type, unsigned long opcode)
{
    return (type.bits & 0x1f000) == 0x2000 ? opcode + 1 : opcode;
}

// Byte-exact with `layout 0,1,3,31,4,6,11,12,14,18,19,7,9/2,5,8,15,16,17,20,21,22,28,23,30,24,25,26,27,13,10,29`,
// `reg t547 ecx` and `reg t554 ecx` once tools/lib/linked.py also follows a jump table in the main piece to the cold
// one: today it cuts the cold piece where only the table leads on (331 of 507 bytes), so no force line can be proven.
// @ 0x10183250 layout
void WvmLoBinary(tagFUNC *func, Tuple *t, int checked)
{
    TupleType type = t->type;
    unsigned long opcode;
    switch (t->opcode) {
    case 0x52c:
        opcode = checked ? BySign(type, 0x60f) : 0x60e;
        break;
    case 0x52d:
        opcode = checked ? BySign(type, 0x612) : 0x611;
        break;
    case 0x52e:
        opcode = checked ? BySign(type, 0x615) : 0x614;
        break;
    case 0x530:
        opcode = 0x66b;
        break;
    case 0x531:
        opcode = 0x665;
        break;
    case 0x532:
        opcode = 0x664;
        break;
    case 0x533:
        opcode = 0x666;
        break;
    case 0x534:
        opcode = 0x617 + (type.BaseType() == 2);
        if (type.BaseType() == 5) {
            if (Read_kind(Read_next(t->src)) == 8 && _FMcompare(1, &Read_next(t->src)->real, &Flzero))
                warning(3, 0x2d3);
        } else if (Read_kind(Read_next(t->src)) == 7 && Read_next(t->src)->constant == 0) {
            if (!(t->lineFlags & 1) || !SbvTestBit(tls_0.divisionLines, PhysicalLine(t))) {
                warning(3, 0x2d3);
                SbvSetBit(tls_0.divisionLines, PhysicalLine(t));
            }
        }
        break;
    case 0x535:
        opcode = BySign(type, 0x619);
        if (Read_kind(Read_next(t->src)) == 7 && Read_next(t->src)->constant == 0) {
            if (!(t->lineFlags & 1) || !SbvTestBit(tls_0.divisionLines, PhysicalLine(t))) {
                warning(3, 0x2d4);
                SbvSetBit(tls_0.remainderLines, PhysicalLine(t));
            }
        }
        break;
    case 0x537:
        // Both ways are the same, as in the original: it still has the `and eax, 0xfff` of a test of the size.
        if ((type.bits & 0xfff) == 8)
            opcode = BySign(type, 0x66c);
        else
            opcode = BySign(type, 0x66c);
        break;
    default:
        __assume(0);                        // the original does not check the range either
    }
    WvmLoOperand(func, t->src);
    WvmLoOperand(func, t->src->next);
    WvmMakeInstr(opcode, type);
}
