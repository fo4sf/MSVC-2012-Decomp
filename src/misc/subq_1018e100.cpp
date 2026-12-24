// MscTypeIntrinArgs from misc.obj: gives the arguments of an intrinsic call the types that the intrinsic takes.
enum TyBaseType {};
enum TyFEAlign {};
class TupleType {
public:
    unsigned bits;
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
    __forceinline TupleType(TyBaseType base, unsigned short size, TyFEAlign align) { Init(base, size, align); }
    __forceinline unsigned short Size() const { return (unsigned short)bits & 0xfff; }
private:
    void Init(TyBaseType, unsigned short, TyFEAlign);
};
class Tuple;
struct tagSYM {
    TupleType type;                                 // 0x00
    char field_4[0x18 - 4];
    Tuple *definition;                              // 0x18
    char field_1c[0x24 - 0x1c];
    unsigned size;                                  // 0x24
};
class Tuple {
public:
    char field_0[4];
    Tuple *next;                                    // 0x04
    int opcode;                                     // 0x08
    char field_c[0x10 - 0xc];
    TupleType type;                                 // 0x10
    int field_14;
    Tuple *prev;                                    // 0x18
    char field_1c[0x24 - 0x1c];
    tagSYM *sym;                                    // 0x24
    char field_28[0x30 - 0x28];
    Tuple *src;                                     // 0x30
    Tuple *dst;                                     // 0x34
    char field_38[0x48 - 0x38];
    unsigned short intrinNum;                       // 0x48

    static Tuple *ChangeLeafType(Tuple *leaf, TupleType type);
    static Tuple *MakeTmpUnary(unsigned long opcode, TupleType type, Tuple *t,
                               void (__fastcall *insert)(Tuple *, Tuple *), Tuple *where);
    static void InsertBefore(Tuple *where, Tuple *t);
    static void Remove(Tuple *t, int how);
    static Tuple *ReplaceSrc(Tuple *t, Tuple *old, Tuple *nw);
    static Tuple *UnlinkSrc(Tuple *t, Tuple *src);
    static Tuple *AppendSrc(Tuple *t, Tuple *src);
};

struct tagINTR_INFO {
    __int64 flags;                                  // 0x20: the types of the arguments are listed one by one
    TupleType type;
    int field_c;
    int field_10;
    int field_14;
};
extern const tagINTR_INFO Intrin_attrs[];
extern const unsigned short g_10028858[];
extern TupleType g_103e8180;

TupleType *MscGetIntrinArgType(int number);
Tuple *RdrAddCvts(Tuple **src, TupleType type, Tuple **where);
__declspec(noreturn) void assert(const unsigned short *file, int line);

static __forceinline bool SameType(const TupleType &a, const TupleType &b)
{
    return a.bits == b.bits;
}

// @ 0x1018e100 open 91% schedule: byte-exact but for one block with counts, frame align pad, reg def$1 ecx, sswap src tmpType, two dead arguments (conv) and the layout forced: there the original loads def->src before *type, and this build after it (no order line reached it)
void __fastcall MscTypeIntrinArgs(Tuple *t)
{
    int number = t->intrinNum;
    switch (number) {
    case 0xb1:
    case 0xdb:
    case 0x220:
        return;
    }
    TupleType *type = MscGetIntrinArgType(number);
    int i = 0;
    Tuple *next;
    for (Tuple *leaf = t->src; leaf; leaf = next, i++, type++) {
        next = leaf->next;
        Tuple *def = leaf->sym->definition;
        if (def->opcode != 0x50d) {
            TupleType tmpType((TyBaseType)2, def->src->type.Size(), (TyFEAlign)0);
            Tuple::ChangeLeafType(def->src, tmpType);
            Tuple *tmp = Tuple::MakeTmpUnary(0x50d, tmpType, def->src, Tuple::InsertBefore, def);
            Tuple::Remove(def, 0);
            leaf = Tuple::ReplaceSrc(t, leaf, tmp->dst);
        }
        if (i >= 8) {
            if (Intrin_attrs[number].flags & 0x20)
                assert(g_10028858, 0x1899);
            type--;
        }
        def = leaf->sym->definition;
        Tuple *src = def->src;
        if (!SameType(*type, g_103e8180) && !SameType(*type, src->type)) {
            Tuple *where = def->prev;
            Tuple::UnlinkSrc(def, src);
            RdrAddCvts(&src, *type, &where);
            Tuple::AppendSrc(def, src);
            def->type = *type;
            def->dst->type = *type;
            leaf->type = *type;
            leaf->sym->type = *type;
            leaf->sym->size = leaf->sym->type.Size();
        }
    }
}
