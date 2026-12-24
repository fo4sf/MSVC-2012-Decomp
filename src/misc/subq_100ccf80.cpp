// MscCheckSymAlignmentConstraint: whether an instruction may use a symbol of an XMM type that is known to be aligned
// to 2^(align - 1) bytes: 1 also for symbols of other types. From misc.obj.
class TupleType {
public:
    unsigned bits;
    static bool EquivType(const TupleType &a, const TupleType &b);
    unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    unsigned short Size() const { return (unsigned short)bits & 0xfff; }
};
struct tagSYM {
    TupleType type;         // 0x00
    char field_4[0x20];
    int field_24;           // 0x24  size in bytes
};
extern TupleType g_103e8184, g_103e8188, g_103e818c;
extern const __int64 Opcode_dope[];
extern const char Opcode_oprnum[];
int MscOpcodeFaultsIfNotAligned(unsigned long opcode, int alignment);

// @ 0x100ccf80 forced 0,1,2,3,4,7,8,10,12,13,28,5,6,14,15,20,21,22,23,24,25,26,27,11,16,17,9/18,19
int __fastcall MscCheckSymAlignmentConstraint(unsigned long opcode, tagSYM *sym, unsigned char align)
{
    int ret = 0;
    int n = sym->field_24;
    if (n < 16) {
        // the base type comes from the copy and the size from the symbol, which gives the original's 16-bit loads
        TupleType type = sym->type;
        if (!(type.bits == g_103e8184.bits || type.bits == g_103e8188.bits || type.bits == g_103e818c.bits ||
              (type.BaseType() == 0xc && sym->type.Size() <= 16) || (type.BaseType() == 0xd && sym->type.Size() <= 16) ||
              (type.BaseType() == 0xe && sym->type.Size() <= 16) || type.BaseType() == 5))
            return 1;
        if ((TupleType::EquivType(sym->type, g_103e818c) || (type.BaseType() == 0xe && sym->type.Size() <= 16)) &&
            (Opcode_dope[opcode] & 0x4000000) && Opcode_oprnum[opcode] >= 3)
            return 0;
        n = 16;
    }
    int log2 = 0;
    for (unsigned m = n; m >>= 1; )
        log2++;
    if (align >= (unsigned char)(log2 + 1) || !MscOpcodeFaultsIfNotAligned(opcode, n))
        ret = 1;
    return ret;
}
