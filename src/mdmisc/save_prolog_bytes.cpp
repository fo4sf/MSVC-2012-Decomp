// Shortening an instruction's memory operand by addressing it from a register the prolog has set (mdmisc.obj).
struct tagFUNC;
enum tagMEMPOOL { MEMPOOL_DEFAULT = 0 };

class TupleType {
public:
    unsigned bits;
    TupleType() : bits(0) {}
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};
extern TupleType g_103fa808;        // the type of an address

struct tagSYM {
    unsigned char field_0[0x24];
    unsigned pas;                   // 0x24: the memory the symbol stands for
};

class Tuple {
public:
    void *vtable;                   // 0x00
    Tuple *next;                    // 0x04
    unsigned opcode;                // 0x08
    unsigned char kind;             // 0x0c
    unsigned char field_d[3];
    TupleType type;                 // 0x10
    unsigned char field_14[0x1c - 0x14];
    unsigned operandFlags;          // 0x1c
    unsigned char field_20[4];
    tagSYM *sym;                    // 0x24
    unsigned char field_28[8];
    Tuple *src;                     // 0x30
    Tuple *dst;                     // 0x34
    long displacement;              // 0x38

    static Tuple *Copy(Tuple *t, tagMEMPOOL pool);
    static Tuple *MakePhysReg(unsigned long reg, TupleType type);
    static Tuple *MakeEa(unsigned long opcode, TupleType type, tagSYM *sym, long displacement, Tuple *base,
                         Tuple *index);
    static Tuple *MakeIndir(unsigned long opcode, TupleType type, tagSYM *sym, long displacement, Tuple *base,
                            Tuple *index, unsigned pas, unsigned char alignment);
    static Tuple *ReplaceSrcMemOpt(Tuple *t, Tuple *leaf, Tuple *by);
    static Tuple *ReplaceDstMemOpt(Tuple *t, Tuple *leaf, Tuple *by);
};

int __fastcall MdmWillSavePrologBytes(tagFUNC *func, Tuple *t, Tuple *leaf, unsigned long reg, long delta,
                                      long *displacement);
unsigned __fastcall ItfNewSymPAS(tagSYM *sym, unsigned pas);

// The mask in a local keeps the original's `and` where a test of the expression would be a `test`.
static __forceinline int IsMemory(unsigned char kind)
{
    int mask = (1 << kind) & 0x60;
    if (!mask)
        return 0;
    return mask;
}

// The original holds one zero in edx for log2, for the copy's pool and for MakeEa's missing symbol, so both calls are
// given log2.
// @ 0x100489b0 forced counts entry=1000 fill L8#1=99/1 L18#1=99/1 L27#1=99/1; speed off; reg own ecx; copyprop L9#2 off; copyprop L19#6 off
int __fastcall MdmSavePrologBytes(tagFUNC *func, Tuple *t, Tuple *leaf, Tuple *, unsigned long reg, long delta,
                                  int isSrc)
{
    long displacement;
    if (MdmWillSavePrologBytes(func, t, leaf, reg, delta, &displacement) <= 0)
        return 0;
    Tuple *base = Tuple::MakePhysReg(reg, g_103fa808);
    Tuple *by;
    int log2 = 0;
    if (IsMemory(leaf->kind)) {
        by = Tuple::Copy(leaf, (tagMEMPOOL)log2);
        by->src = Tuple::Copy(base, MEMPOOL_DEFAULT);
        by->src->operandFlags |= 0x40;
        Tuple *own = by->src;
        long offset = displacement;
        own->operandFlags |= 0x80;
        by->displacement = offset;
    } else {
        tagSYM *sym = leaf->sym;
        if (t->opcode == 0x114) {
            by = Tuple::MakeEa(0x4fe, g_103fa808, (tagSYM *)log2, displacement, base, 0);
        } else {
            for (unsigned size = leaf->type.bits; size >>= 1; )
                log2++;
            by = Tuple::MakeIndir(0x4fe, leaf->type, 0, displacement, base, 0, ItfNewSymPAS(sym, sym->pas),
                                  (unsigned char)log2 + 1);
        }
    }
    if (isSrc)
        Tuple::ReplaceSrcMemOpt(t, leaf, by);
    else
        Tuple::ReplaceDstMemOpt(t, leaf, by);
    return 1;
}
