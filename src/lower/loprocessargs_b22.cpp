// LoProcessArgs: gives the arguments of a call their registers and home slots.
//
// Tuple and TupleType are declared here rather than taken from tuple.h: the copies of a TupleType have to be inlined
// under a profile too, which only happens to a __forceinline copy constructor.

class Tuple;
extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

// The pool of register assignments: how much stack the calls of the function need for arguments.
struct LowerPool {
    char pad_0[0xa4];
    int argumentBytes;                              // 0xa4
};

// A symbol. Only the fields this function reads are named.
struct tagSYM {
    char field_0[4];
    tagSYM *symbol;                                 // 4  the next symbol of the class
    unsigned char symbolClass;                      // 8
    char field_9[3];
    tagSYM *root;                                   // 0xc
    int field_10;                                   // 0x10
    int field_14;                                   // 0x14
    Tuple *def;                                     // 0x18
};

class TupleType {
public:
    unsigned bits;                                  // bits 12..16: the base type
    __forceinline unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};

// Offsets as in src/include/tuple.h.
class Tuple {
public:
    void *vtable;
    Tuple *next;
    int opcode;
    unsigned char kind;
    unsigned char flags;
    unsigned char field_e;
    unsigned char condition;
    TupleType type;
    int field_14;
    Tuple *prev;
    int field_1c;
    int field_20;
    tagSYM *sym;                                    // 0x24
    tagSYM *reg;                                    // 0x28
    int field_2c;
    Tuple *src;                                     // 0x30
    Tuple *dst;                                     // 0x34
    int field_38;
    int field_3c;
    unsigned char field_40;
    unsigned char callFlags;                        // 0x41
    unsigned short field_42;
    int field_44;
    int argumentBytes;                              // 0x48

    static Tuple *FindDstSym(Tuple *t, tagSYM *sym);
    static void Remove(Tuple *t, int how);
    static void RemoveSrc(Tuple *t, Tuple *src);
    static void InsertAfter(Tuple *where, Tuple *t);
    static Tuple *MakePhysReg(unsigned long reg, TupleType type);
    static Tuple *MakeIndir(unsigned long op, TupleType type, tagSYM *sym, long off, Tuple *a, Tuple *b, unsigned int n,
                            unsigned char cc);
    static Tuple *MakeUnary(unsigned long opcode, TupleType type, Tuple *a, Tuple *b,
                            void (__fastcall *insert)(Tuple *, Tuple *), Tuple *c);
};

// The compiler's thread state, as far as this function reaches into it.
struct TlsBlock {
    char pad_0[0xb918];
    tagSYM *forwardedSym;                           // 0xb918
    char pad_b91c[0xdccc - 0xb91c];
    LowerPool *pool;                                // 0xdccc
    char pad_dcd0[0x116bc - 0xdcd0];
    int argRegisters;                               // 0x116bc  the number of argument registers in use
};
extern __declspec(thread) TlsBlock tls_0;

extern unsigned g_103fa6fc;
extern TupleType g_103fa7b8;

void __fastcall LoLoadArgIntoReg(Tuple *t, Tuple *arg, Tuple *def, int n);
unsigned long __fastcall LoMoveOpcode(TupleType type);
bool __fastcall LoRemoveArgIfDead(Tuple *t);
void __fastcall SymSetSyDef(tagSYM *sym, Tuple *t);
int __fastcall LoTrulySmallMB(Tuple *t);

static __forceinline Tuple *SymDef(tagSYM *sym) { __assume(sym != 0); return sym->def; }
// Kinds 1 and 2 are the operands that have a symbol. The mask stays a value: the original has an `and`, not a `test`.
static __forceinline int SymbolKind(unsigned char kind)
{
    int mask = (1 << kind) & 6;
    if (!mask)
        return 0;
    return mask;
}

// Tells whether the operand is a symbol with a definition in the list.
static __forceinline int HasDefinedSym(Tuple *t)
{
    if (!SymbolKind(t->kind))
        return 0;
    if (SymDef(t->sym) == 0)
        return 0;
    return 1;
}

static __forceinline void UnlinkTuple(Tuple *t)
{
    if (t->prev != 0)
        t->prev->next = t->next;
    Tuple *next = t->next;
    if (next != 0)
        next->prev = t->prev;
    t->prev = 0;
    t->next = 0;
}

static __forceinline void LinkBefore(Tuple *where, Tuple *t)
{
    t->prev = where->prev;
    where->prev = t;
    t->next = where;
    t->prev->next = t;
}

static __forceinline void ClearSymDef(tagSYM *sym)
{
    if (sym->root->field_10 != 0)
        SymSetSyDef(sym, 0);
    else
        sym->def = 0;
}

static __forceinline tagSYM *ForwardedSym() { TlsBlock *state = &tls_0; __assume(state != 0); return state->forwardedSym; }
static __forceinline int ArgRegistersInUse() { TlsBlock *state = &tls_0; __assume(state != 0); return state->argRegisters; }

// The number of the next argument register, or -1 when all four are taken.
static __forceinline int NextArgRegister()
{
    int index;
    if (ArgRegistersInUse() < 4) {
        index = ArgRegistersInUse();
        tls_0.argRegisters = index + 1;
    } else {
        index = -1;
    }
    __assume(index < 4);
    return index;
}

// @ 0x10147180 forced 0,1,2,3,15,16,17,18,19,34,4,5,6,7,8,9,20,21,22,35,36,23,24,25,37,27,28,29,30,31,32,33,39,11,12,13,14,40,41,45,46,49,50,51,52,53,54,55,57,42,43,44,38,10,56,26/47,48; conv ?Remove@Tuple@@SIXPAV1@H@Z dead=1; counts entry=1000 fill; speed off
void __fastcall LoProcessArgs(Tuple *t)
{
    int bytes;
    int home;                                       // the stack offset of the next argument, after the home area
    Tuple *p, *next, *def, *r;

    tls_0.argRegisters = 0;
    bytes = 0;
    home = 0x20;
    t->callFlags |= 0x20;

    // Move the definitions of the argument symbols in front of t.
    Tuple *where = t;
    for (p = t->src->next; p != 0; p = p->next) {
        if (HasDefinedSym(p)) {
            def = SymDef(p->sym);
            UnlinkTuple(def);
            LinkBefore(where, def);
            where = def;
            bytes += 8;
        }
    }
    t->argumentBytes = bytes;

    for (p = t->src->next; p != 0; p = next) {
        next = p->next;
        if (!HasDefinedSym(p))
            continue;
        def = SymDef(p->sym);

        // The sources of the definition lose their own definitions.
        for (r = def->src; r != 0; r = r->next) {
            unsigned char kind = r->kind;
            if (!SymbolKind(kind))
                continue;
            tagSYM *sym = r->sym;
            if (SymDef(sym) == 0)
                continue;
            if (r->type.bits == g_103fa6fc)
                continue;
            if ((r->type.BaseType() == 6 || r->type.BaseType() == 7) && !LoTrulySmallMB(r))
                continue;
            if (SymDef(sym)->opcode == 0x50d)
                continue;
            if (SymDef(sym)->opcode == 0x524)
                continue;
            if (kind == 1 && r->reg != 0 && r->reg->symbolClass != 1) {
                _ReadWriteBarrier();                // sym->def is read again here
                Tuple::FindDstSym(sym->def, sym)->reg = 0;
                r->reg = 0;
            }
            ClearSymDef(sym);
        }

        ClearSymDef(p->sym);
        if (p->kind == 1) {
            p->reg = 0;
            def->dst->reg = 0;
        }

        TupleType type = p->type;
        int index = NextArgRegister();
        if (index != -1) {
            if (ForwardedSym() != 0) {
                Tuple *value = def->src;
                if (((1 << value->kind) & 6) && value->sym->root->symbol == ForwardedSym()) {
                    // The argument is passed on as it came in.
                    Tuple::Remove(def, 0);
                    Tuple::RemoveSrc(t, p);
                    continue;
                }
            }
            LoLoadArgIntoReg(t, p, def, index);
        } else {
            Tuple *slot = Tuple::MakeIndir(0x4fe, type, 0, home, Tuple::MakePhysReg(5, g_103fa7b8), 0, 3, 0xff);
            Tuple *store = Tuple::MakeUnary(LoMoveOpcode(type), type, slot, def->src, Tuple::InsertAfter, def);
            Tuple::Remove(def, 0);
            home += 8;
            Tuple::RemoveSrc(t, p);
            LoRemoveArgIfDead(store);
        }
    }

    LowerPool *pool = tls_0.pool;
    pool->argumentBytes = home > pool->argumentBytes ? home : pool->argumentBytes;
}
