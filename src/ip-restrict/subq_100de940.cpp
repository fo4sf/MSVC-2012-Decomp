// Turning an "address of symbol" source operand into a plain symbol source.
enum TyBaseType { TY_UINT = 2 };
enum TyFEAlign { TY_ALIGN_NONE };

class TupleType {
public:
    unsigned size : 12;            // the size and the base type make up the low 17 bits
    unsigned base : 5;
    unsigned rest : 15;
    TupleType(const TupleType &other) { *(unsigned *)this = *(const unsigned *)&other; }
    TupleType(TyBaseType kind, unsigned short bytes, TyFEAlign align) { Init(kind, bytes, align); }
    TupleType &operator=(const TupleType &other) { size = other.size; base = other.base; return *this; }
private:
    void Init(TyBaseType, unsigned short, TyFEAlign);
};

struct tagSYMBOL;
struct tagSYM;

class Tuple {
public:
    void *vtable;
    Tuple *next;                   // 0x04
    int opcode;
    unsigned char kind;            // 0x0c
    char field_d[0x17];
    tagSYM *sym;                   // 0x24
    char field_28[8];
    Tuple *src;                    // 0x30
    static Tuple *MakeSym(unsigned long op, TupleType type, tagSYM *sym);
    static Tuple *ReplaceSrc(Tuple *t, Tuple *oldSrc, Tuple *newSrc);
};

#pragma pack(push, 1)
// What a symbol of storage class 4 points to.
struct SymbolInfo {
    char field_0[0x40];
    unsigned char bit0 : 1;        // 0x40
    unsigned char : 7;
};
// The front end's record of a symbol.
struct tagSYMBOL {
    char field_0[0x1c];
    int field_1c;                  // 0x1c
    char field_20[0x1b];
    unsigned field_3b : 5;         // 0x3b
    unsigned : 27;
    unsigned char : 1;             // 0x3f
    unsigned char field_3f : 3;
    unsigned char : 4;
};
struct tagSYM {
    TupleType type;                // 0x00
    SymbolInfo *info;              // 0x04
    unsigned char storage;         // 0x08
    char field_9;
    unsigned char field_a_0 : 7;   // 0x0a
    unsigned char addressTaken : 1;
    unsigned char field_b_0 : 5;   // 0x0b
    unsigned char field_b_5 : 1;
    unsigned char : 2;
    tagSYM *parent;                // 0x0c: the symbol this one is a part of, itself for a whole one
    tagSYM *nextPart;              // 0x10
    char field_14[0x10];
    unsigned short bytes;          // 0x24
    char field_26[0x12];
    tagSYMBOL *addressSymbol;      // 0x38: stands for the address of this symbol
    char field_3c[4];
    tagSYM *pointee;               // 0x40
};
#pragma pack(pop)

enum tagSSR_TYPE { SSR_0, SSR_1 };
enum tagMEMPOOL { POOL_0 };

tagSYMBOL *newsym(tagSSR_TYPE, tagMEMPOOL);
unsigned long newkey();
unsigned long SSSetKey(tagSYMBOL *, unsigned long);
tagSYM *SymMakeUserVar(tagSYMBOL *);

static __forceinline int InfoBit(tagSYM *sym) { SymbolInfo *info = sym->info; unsigned bit = info->bit0; __assume(sym != 0); return bit; }

namespace InterProceduralRestrictAnalysis {
void ChangeAddrSrcToSymSrc(Tuple *t);
}

// @ 0x100de940 forced frame align pad; conv ?Init@TupleType@@AAEXW4TyBaseType@@GW4TyFEAlign@@@Z dead=3
void InterProceduralRestrictAnalysis::ChangeAddrSrcToSymSrc(Tuple *t)
{
    Tuple *next;
    for (Tuple *src = t->src; src; src = next) {
        next = src->next;
        if (src->kind != 3)
            continue;
        tagSYM *sym = src->sym;
        if (sym && sym->parent == sym && sym->parent->info && sym->storage == 4 && !InfoBit(sym)) {
            tagSYMBOL *address = sym->addressSymbol;
            if (!address) {
                for (tagSYM *part = sym->parent; part; part = part->nextPart)
                    part->addressTaken = 1;
                address = newsym(SSR_1, POOL_0);
                sym->addressSymbol = address;
                SSSetKey(address, newkey());
                address->field_1c = 8;
                address->field_3b = 3;
                address->field_3f = 1;
            }
            tagSYM *var = SymMakeUserVar(address);
            var->pointee = sym;
            var->type = TupleType(TY_UINT, var->bytes, TY_ALIGN_NONE);
            var->field_b_5 = 1;
            Tuple::ReplaceSrc(t, src, Tuple::MakeSym(0x4fc, var->type, var));
        }
    }
}
