// build: ltcg
// Picks one of the induction variables of a loop that share a class: the most used one.
struct tagBV;
struct tagLOOP;
struct tagSYM;

struct tagSBVNEXTPOS { int field_0[3]; };

struct tagGOPTLIST {
    tagGOPTLIST *next;
};

class Tuple {
public:
    int field_0;
    Tuple *next;                  // 0x04
    unsigned long opcode;         // 0x08
    unsigned char kind;           // 0x0c
    unsigned char flags;          // 0x0d
    char field_e[0x16];
    tagSYM *sym;                  // 0x24
    __int64 value;                // 0x28
    Tuple *src;                   // 0x30
    Tuple *dst;                   // 0x34
};

struct tagBLOCK {
    tagBLOCK *next;
    char field_4[0x18];
    Tuple *first;                 // 0x1c
    Tuple *last;                  // 0x20
};

struct tagLOOP {
    char field_0[0x14];
    tagBLOCK *first;              // 0x14
    tagBLOCK *last;               // 0x18
};

struct tagSYM {
    char field_0[0xc];
    void *equiv;                  // 0x0c
    char field_10[0x18];
    int offset;                   // 0x28
    char field_2c[0x34];
    tagGOPTLIST *uses;            // 0x60
};

struct ThreadState {
    char field_30[0xdd88 - 0x30];
    unsigned long bestVar;        // 0xdd88: the key of the variable kept so far, or -1
    tagBV *classVars;             // 0xdd8c: the keys of the variables that may be kept
};
extern __declspec(thread) ThreadState tls_30;

unsigned long SbvNextEx(tagBV *bv, tagSBVNEXTPOS *pos);
void SbvClrBit(tagBV *bv, unsigned long bit);

struct SymTable {
    int field_0;
    char **pages;                 // 0x04: 32 symbols each
};
extern __declspec(thread) SymTable *tls_11534;

__declspec(noinline) tagSYM *SymKeyToSym(unsigned long key)
{
    return (tagSYM *)(tls_11534->pages[key >> 5] + (key & 31) * 0x64 + 0xc);
}

__declspec(noinline) int GoptListCount(tagGOPTLIST *list)
{
    int count = 0;
    for (; list; list = list->next)
        count++;
    return count;
}

static __forceinline ThreadState *State()
{
    ThreadState *state = &tls_30;
    __assume(state != 0);
    return state;
}

// Whether `leaf` is another variable of the class of `sym`. The less used one of the two is no longer a choice.
// The parameter only makes the copies for sources and destinations two functions: they have different profiles.
template <int isDst>
static __forceinline int CheckEquivClassVar(tagSYM *sym, Tuple *leaf, unsigned long key)
{
    if (leaf->kind != 2)
        return 0;
    tagSYM *other = leaf->sym;
    if (!other || sym->equiv != other->equiv || sym == other || sym->offset != other->offset)
        return 0;
    unsigned long best = State()->bestVar;
    if (best == -1 || best == key) {
        State()->bestVar = key;
        return 0;
    }
    int bestUses = GoptListCount(SymKeyToSym(best)->uses);
    if (GoptListCount(sym->uses) > bestUses) {
        SbvClrBit(State()->classVars, best);
        State()->bestVar = key;
    } else {
        SbvClrBit(State()->classVars, key);
    }
    return 1;
}

// @ 0x1015c110 forced 0,17,18,19,20,21,22,23,24,25,26,27,28,2,3,4,5,6,7,8,9,10,11,12,13,14,15,1,16,32,33,34,36,29,30,31,37,38,39,40,35~/41,42,43,44,45,46,47; lines docs/forced/1015c110.txt
int LoptCheckEquivClassVars(tagLOOP *loop)
{
    int found = 0;
    tagSBVNEXTPOS pos;
    State()->bestVar = -1;
    for (unsigned long key = SbvNextEx(State()->classVars, &pos); key != -1; key = SbvNextEx(0, &pos)) {
        tagSYM *sym = SymKeyToSym(key);
        for (tagBLOCK *block = loop->first; block != loop->last->next; block = block->next) {
            for (Tuple *t = block->first->next; t != block->last; t = t->next) {
                if (t->flags & 1) {
                    for (Tuple *src = t->src; src; src = src->next)
                        found = found || CheckEquivClassVar<0>(sym, src, key);
                    for (Tuple *dst = t->dst; dst; dst = dst->next)
                        found = found || CheckEquivClassVar<1>(sym, dst, key);
                }
            }
        }
    }
    return found;
}
