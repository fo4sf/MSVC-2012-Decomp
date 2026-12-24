// build: ltcg
// SduRemoveNoEffect (sdsu.obj): takes out of an instruction what nothing uses.
struct tagSYM;
class TupleType {
public:
    unsigned bits;
    TupleType() {}
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
    __forceinline unsigned BaseType() const { return (bits >> 12) & 0x1f; }
};
enum tagMEMPOOL { MEMPOOL_ZERO = 0 };
class Tuple {
public:
    void *field_0;
    Tuple *next;
    int opcode;
    unsigned char kind;
    unsigned char flags;
    unsigned char field_e;
    unsigned char condition;
    TupleType type;
    int field_14;
    Tuple *prev;
    int operandFlags;
    int line;
    tagSYM *sym;
    tagSYM *reg;
    tagSYM *indirect;
    Tuple *src;
    Tuple *dst;
    unsigned long get_opcode();
    static unsigned char QuerySideEffectHelper(Tuple *, unsigned char);
    static Tuple *Copy(Tuple *, tagMEMPOOL);
    static Tuple *MakeUnary(unsigned long, TupleType, Tuple *, Tuple *, void (__fastcall *)(Tuple *, Tuple *), Tuple *);
    static Tuple *MakeMbUnary(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, void (__fastcall *)(Tuple *, Tuple *),
                              Tuple *);
    static Tuple *MakeIntConst(TupleType, __int64);
    static Tuple *MakeExcept(unsigned long, TupleType);
    static Tuple *MakeTmpVar(TupleType);
    static Tuple *AppendSrc(Tuple *, Tuple *);
    static int HasVolatileSrc(Tuple *);
    static Tuple *Volatilize(Tuple *, int);
    static void InsertListAfter(Tuple *, Tuple *);
    static void InsertListAfter(Tuple *, Tuple *, Tuple *);
    static void RemoveDst(Tuple *, Tuple *);
    static void RemoveEx(Tuple *);
    static void Unlink(Tuple *);
    static void Free(Tuple *);
};
struct tagSYM {
    TupleType type;
    int field_4;
    unsigned char kind;
    unsigned char field_9[3];
    tagSYM *home;
    int field_10[2];
    Tuple *def;
};
// The two callees that leave ecx alone: the caller relies on that.
__declspec(noinline) unsigned long Tuple::get_opcode()
{
    return opcode;
}
__declspec(noinline) void Tuple::Unlink(Tuple *t)
{
    if (t->prev)
        t->prev->next = t->next;
    if (t->next)
        t->next->prev = t->prev;
    t->prev = 0;
    t->next = 0;
}
extern TupleType g_103f336c;
Tuple *SduRemoveNoEffectLeaf(Tuple *);
Tuple *SduRemoveNoEffectDef(Tuple *);
Tuple *LoAssign(Tuple *);
int remove_tmpreg(Tuple *, Tuple *);

// The mask of a kind, kept in a local and returned by value: that keeps the original's `and eax, 6`.
static __forceinline int IsLeafKind(Tuple *t)
{
    int mask = (1 << t->kind) & 0xffe;
    if (!mask)
        return 0;
    return mask;
}
static __forceinline int HasDef(Tuple *leaf)
{
    unsigned char kind = leaf->kind;
    __assume(leaf != 0);
    unsigned mask = (1u << kind) & 6;
    if (!mask)
        return 0;
    return leaf->sym->def != 0;
}
static __forceinline bool IsSymbolSet(Tuple *leaf)
{
    return leaf->kind == 0xb || leaf->kind == 0xa;
}

// Removes the instruction when it has no side effect and none of its destinations matters. Otherwise it takes away
// the destinations that are only temporaries. Returns where the caller goes on.
// @ 0x10128100 forced 0,1,4,5,7,8,46,9,18,19,22,30,31,32,33,34,35,36,37,63,64,65,66,67,68,69,70,58,59,10,11,12,13,16,17,43,44,54,55,56,57,2,3,20,27,28,29,47,40,14,15,60,45~,23,24,38,39,25,26,61,62,41,42,50,51,48,49,21~,6,52,53/72,73,74,75,76,77,78,79,80,81,82,71; lines docs/forced/10128100.txt
Tuple *SduRemoveNoEffect(Tuple *instr, int force)
{
    Tuple *where = instr;
    int all = 1;
    if (!instr)
        return 0;
    if (IsLeafKind(instr))
        return SduRemoveNoEffectLeaf(instr);
    if (!(instr->flags & 1))
        return instr;
    if (!force) {
        for (Tuple *dst = instr->dst; dst; dst = dst->next) {
            unsigned char kind = dst->kind;
            if (kind == 0xb || kind == 0xa)
                continue;
            if (HasDef(dst) && (kind == 1 || instr->opcode == 0x524 || instr->opcode == 0x525))
                continue;
            if (kind == 1 && (dst->sym->kind == 1 || HasDef(dst)))
                continue;
            all = 0;
            break;
        }
    }
    Tuple *next;
    for (Tuple *dst = instr->dst; dst; dst = next) {
        next = dst->next;
        if (HasDef(dst)) {
            if (dst->kind == 1) {
                if (all) {
                    remove_tmpreg(instr, dst);
                    continue;
                }
            } else if (instr->opcode == 0x524 || instr->opcode == 0x525) {
                if (all) {
                    Tuple::RemoveDst(instr, dst);
                    continue;
                }
            } else
                continue;
            Tuple *except = Tuple::MakeExcept(0x577, dst->sym->type);
            Tuple::AppendSrc(except, dst);
            Tuple::InsertListAfter(where, except, 0);
            where = where->next;
        }
    }
    // Left by `break` when the instruction stays.
    do {
        if (!force) {
            for (Tuple *dst = instr->dst; dst; dst = dst->next) {
                if (IsSymbolSet(dst))
                    continue;
                if (dst->kind == 1 && dst->sym->kind == 1)
                    continue;
                return where;
            }
            if (Tuple::QuerySideEffectHelper(instr, 1)) {
                unsigned kind = instr->kind;
                if (kind == 0x11)
                    break;
                switch (kind) {
                case 0xc:
                case 0xd:
                    if (!instr->dst || instr->dst->kind == 0xb || instr->dst->kind == 0xa) {
                        if (Tuple::QuerySideEffectHelper(instr, 0)) {
                            Tuple *tmp = Tuple::MakeTmpVar(instr->type);
                            tmp->operandFlags |= 0x40;
                            instr->dst = tmp;
                        } else {
                            Tuple *last = instr;
                            for (Tuple *src = instr->src; src; src = src->next) {
                                if (src->operandFlags & 0x80)
                                    continue;
                                if (src->type.BaseType() == 6 || src->type.BaseType() == 7)
                                    last = Tuple::MakeMbUnary(0x525, src->type, Tuple::MakeTmpVar(src->type),
                                                              Tuple::Copy(src, MEMPOOL_ZERO),
                                                              Tuple::MakeIntConst(g_103f336c, (int)((unsigned short)src->type.bits & 0xfff)),
                                                              Tuple::InsertListAfter, last);
                                else
                                    last = Tuple::MakeUnary(0x510, src->type, Tuple::MakeTmpVar(src->type),
                                                            Tuple::Copy(src, MEMPOOL_ZERO), Tuple::InsertListAfter, last);
                                if (Tuple::HasVolatileSrc(last))
                                    Tuple::Volatilize(last, 0);
                                if (instr->get_opcode() && instr->get_opcode() < 0x4f5)
                                    LoAssign(last);
                            }
                            Tuple::Unlink(instr);
                            Tuple::Free(instr);
                            instr = last;
                        }
                    }
                    break;
                case 0xe:
                case 0xf:
                case 0x11:
                case 0x12:
                case 0x14:
                case 0x15:
                    break;
                default:
                    __assume(0);
                }
                break;
            }
        }
        Tuple *next2;
        for (Tuple *src = instr->src; src; src = next2) {
            next2 = src->next;
            if (HasDef(src))
                SduRemoveNoEffectDef(src);
        }
        Tuple *removed = instr;
        instr = instr->prev;
        Tuple::RemoveEx(removed);
    } while (0);
    return instr;
}
