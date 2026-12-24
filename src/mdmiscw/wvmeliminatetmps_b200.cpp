// build: ltcg
// Removes the temporaries of a managed function that can live on the evaluation stack: one use, and one definition or
// the two of "a = c ? x : y". The load and the store of such a temporary go away, and what lies between them runs one
// level deeper.
struct tagSYM;
struct tagSYMBOL;
struct tagFUNC;

class TupleType {
public:
    unsigned bits;                                  // bits 12..16: the base type
    unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    TupleType() {}
    TupleType(const TupleType &other) : bits(other.bits) {}
};

struct NestedOperand;
struct LabelSym;

class Tuple {
public:
    void *vtable;
    Tuple *next;
    unsigned opcode;
    unsigned char kind;                             // 0x0c
    unsigned char flags;                            // 0x0d: 1 for an instruction
    unsigned char field_e;
    unsigned char condition;
    TupleType type;
    int field_14;
    Tuple *prev;
    unsigned operandFlags;                          // 0x1c
    int line;
    union {                                         // 0x24
        tagSYM *sym;
        LabelSym *label;
        struct { unsigned char field_24, depth; };  // depth: of the evaluation stack
    };
    int field_28;
    int field_2c;
    Tuple *src;                                     // 0x30: of a label, the branches to it
    Tuple *dst;
    int field_38;
    union { unsigned number; NestedOperand *nested; };  // 0x3c

    static void Remove(Tuple *t, int how);
    static void Free(Tuple *t);
    static void InsertAfter(Tuple *where, Tuple *t);
    static Tuple *MakeInstr(unsigned long op, TupleType type, void (*insert)(Tuple *, Tuple *), Tuple *t);
};

struct tagBLOCK { char field_0[0x1c]; Tuple *first; };
struct BlockRange { tagBLOCK *first; };
struct tagFUNC { int field_0[2]; BlockRange *blocks; char field_c[0xbc]; int maxStack; };

// What an instruction with a function nested in it carries.
struct NestedInfo { char field_0[0x34]; tagFUNC *func; };
struct NestedOperand { int field_0; NestedInfo *info; };

#pragma pack(push, 1)
struct tagSYMBOL { char field_0[0x35]; unsigned char field_35; };
struct tagSYM {                                     // 0x64 bytes
    TupleType type;
    tagSYMBOL *symbol;                              // 0x04
    unsigned char kind;                             // 0x08
    unsigned char flags;                            // 0x09: 2 when the address is taken
    char field_a[2];
    tagSYM *base;                                   // 0x0c
    tagSYM *equiv;                                  // 0x10
    int field_14;
    Tuple *definition;                              // 0x18
    int field_1c;
    int field_20;
    int size;                                       // 0x24
    char field_28[0xc];
    tagSYM *link;                                   // 0x34: the next temporary in the list
    int defs;                                       // 0x38
    int uses;                                       // 0x3c
    unsigned firstDef;                              // 0x40: positions in the function
    unsigned secondDef;                             // 0x44
    unsigned use;                                   // 0x48
    char field_4c[0x18];
};
struct LabelSym { char field_0[0x34]; unsigned char kind; char field_35[2]; Tuple *label; };
#pragma pack(pop)

struct SymPage { SymPage *next; tagSYM *end; int field_8; tagSYM syms[1]; };
struct SymTable { char field_0[0x10]; SymPage *pages; };

// A label that something further down branches back to.
struct BackLabel { BackLabel *next; Tuple *label; };

struct ThreadState {
    char field_0[0xdcf4];
    int field_dcf4;
    char field_dcf8[0x11534 - 0xdcf8];
    SymTable *symbols;                              // 0x11534
};
__declspec(thread) ThreadState tls_0;
extern const TupleType g_103fa13c;

char *getmem(unsigned pool, unsigned size);
Tuple *WvmGetQuestionOpDef(tagSYM *sym, Tuple *def, Tuple **after);

// Two callees that stand here for the whole-program link: it sees that the first keeps edx, and that the second does
// not read its second argument.
__declspec(noinline) void SymSetAddrTaken(tagSYM *sym)
{
    if (!(sym->flags & 2))
        for (tagSYM *p = sym->base; p; p = p->equiv)
            p->flags |= 2;
}

__declspec(noinline) void Tuple::Remove(Tuple *t, int)
{
    t->prev->next = t->next;
    t->next->prev = t->prev;
    Free(t);
}

// The assertion after the read keeps the byte in a register of its own (docs/codegen.md, "Reading fields").
static __forceinline unsigned char DepthOf(Tuple *t)
{
    unsigned char depth = t->depth;
    __assume(t != 0);
    return depth;
}
static __forceinline unsigned char ClassOf(tagSYMBOL *symbol)
{
    unsigned char field_35 = symbol->field_35;
    __assume(symbol != 0);
    return field_35;
}

static __forceinline void SetAddrTaken(tagSYM *sym)
{
    if (sym->base->equiv)
        SymSetAddrTaken(sym);
    else
        sym->flags |= 2;
}

// The original reads these two again for every test, into a register; a plain member would be compared in memory.
static __forceinline unsigned FirstOf(tagSYM *s) { return *(volatile unsigned *)&s->firstDef; }
static __forceinline unsigned LastOf(tagSYM *s) { return *(volatile unsigned *)&s->use; }

static __forceinline bool IsOutside(Tuple *label, tagSYM *s)
{
    if (label->number < FirstOf(s))
        return true;
    if (label->number > LastOf(s))
        return true;
    return false;
}

static __forceinline bool Overlaps(tagSYM *o, tagSYM *s)
{
    if (o->use < s->firstDef)
        return false;
    if (o->firstDef > s->firstDef && o->use > s->use)
        return true;
    if (o->firstDef < s->firstDef && o->use < s->use)
        return true;
    if (o->firstDef < s->secondDef && s->secondDef < o->use)
        return true;
    return false;
}

// @ 0x100f10d0 open 95% regalloc: the calls, constants and conditions agree and the frame has the original's size; what is left is registers (table in ebx and the label list in edx in the numbering loop, s in ebx, def spilled above secondDef) and the block order (the loops are rotated by placement, two asserts sit in the middle, which stops the search). reg lines for s, inner, table, secondDef and list, prio lines and fit were tried: each fixes its loop and moves another variable
void WvmEliminateTmps(tagFUNC *func)
{
    tagSYM *tmps = 0;
    for (SymPage *page = tls_0.symbols->pages; page; page = page->next) {
        for (tagSYM *sym = page->syms; sym < page->end; sym++) {
            if (sym->kind == 0x10)
                continue;
            if (sym->base != sym)
                continue;
            unsigned base = sym->type.BaseType();
            if ((base == 6 || base == 7 || sym->size >= 4) && base != 5
                && ((sym->kind == 3 && !sym->definition)
                    || (sym->kind == 4 && (ClassOf(sym->symbol) == 0x26 || tls_0.field_dcf4)))) {
                sym->defs = 0;
                sym->uses = 0;
                sym->firstDef = 0;
                sym->secondDef = 0;
                sym->use = 0;
                tagSYM *e = sym;
                do {
                    e->flags &= ~2;
                    e = e->equiv;
                } while (e);
                sym->link = tmps;
                tmps = sym;
            }
        }
    }
    if (!tmps)
        return;

    unsigned n = 1;
    for (Tuple *t = func->blocks->first->first; t; t = t->next) {
        if (t->flags & 1) {
            switch (t->opcode) {
            case 0x5c8: {
                tagSYM *sym = t->src->sym->base;
                sym->uses++;
                sym->use = n;
                break;
            }
            case 0x5ce: {
                tagSYM *sym = t->src->sym->base;
                sym->defs++;
                if (!sym->firstDef)
                    sym->firstDef = n;
                else if (!sym->secondDef)
                    sym->secondDef = n;
                break;
            }
            case 0x697:
            case 0x69d:
                SetAddrTaken(t->src->sym->base);
                break;
            case 0x579:
                for (Tuple *u = t->nested->info->func->blocks->first->first; u; u = u->next) {
                    switch (u->opcode) {
                    case 0x5c8:
                    case 0x5ce:
                    case 0x697:
                    case 0x69d: {
                        tagSYM *sym = u->src->sym->base;
                        if (sym->base->symbol || sym->kind == 6)
                            SetAddrTaken(sym);
                        break;
                    }
                    }
                }
                break;
            }
            n++;
        } else if (t->kind == 0x1a) {
            t->number = n;
            n++;
        }
    }

    // One variable for two lists, first the sorted temporaries and then the labels: the original keeps both in one
    // stack slot.
    void *list = 0;
    tagSYM *rest;
    for (tagSYM *tmp = tmps; tmp; tmp = rest) {
        rest = tmp->link;
        if (!(tmp->flags & 2) && tmp->defs <= 2 && tmp->uses == 1) {
            unsigned distance = tmp->use - tmp->firstDef;
            tagSYM **link = (tagSYM **)&list;
            tagSYM *p;
            while ((p = *link) != 0 && distance > p->use - p->firstDef)
                link = &p->link;
            tmp->link = *link;
            *link = tmp;
        }
    }
    tagSYM *sorted = (tagSYM *)list;
    if (!sorted)
        return;

    Tuple **table = (Tuple **)getmem(8, n * sizeof(Tuple *));
    list = 0;
    unsigned at = 1;
    for (Tuple *instr = func->blocks->first->first; instr; instr = instr->next) {
        if ((instr->flags & 1) || instr->kind == 0x1a) {
            table[at] = instr;
            if (instr->kind == 0x11 && instr->src->kind == 4 && instr->src->label->kind == 3) {
                Tuple *label = instr->src->label->label;
                if (label->number < at) {
                    BackLabel *known = (BackLabel *)list;
                    while (known && known->label != label)
                        known = known->next;
                    if (!known) {
                        known = (BackLabel *)getmem(8, sizeof(BackLabel));
                        known->label = label;
                        known->next = (BackLabel *)list;
                        list = known;
                    }
                }
            }
            at++;
        }
    }

    tagSYM *done = 0;
    tagSYM *following;
    for (tagSYM *s = sorted; s; s = following) {
        Tuple *use = table[s->use];
        following = s->link;
        if (use->next->opcode == 0x621 && !tls_0.field_dcf4)
            continue;
        if (DepthOf(use))
            continue;
        if ((use->flags & 1) && (use->src->operandFlags & 0x100))
            continue;
        Tuple *def = table[s->firstDef];
        if (s->defs == 0)
            continue;
        Tuple *secondDef;
        Tuple *after;
        if (s->defs == 2) {
            secondDef = WvmGetQuestionOpDef(s, def, &after);
            if (!secondDef)
                continue;
        } else {
            secondDef = 0;
        }

        // Two ranges may lie one inside the other, but not overlap.
        tagSYM *o;
        unsigned last = LastOf(s);
        for (o = done; o; o = o->link) {
            if (o->firstDef > last)
                continue;
            if (Overlaps(o, s))
                break;
            last = LastOf(s);
        }
        if (o)
            continue;

        int branches = 0;
        Tuple *walk;
        for (walk = def; walk != use; walk = walk->next) {
            if (walk->kind == 0x11) {
                if (walk->src->kind == 4 && walk->src->label->kind == 3) {
                    Tuple *join = walk->src->label->label;
                    if (IsOutside(join, s))
                        break;
                    branches++;
                }
            } else if (walk->kind == 0xf || walk->opcode == 0x551 || walk->opcode == 0x54b || walk->opcode == 0x581
                       || walk->opcode == 0x57a || walk->opcode == 0x5d4) {
                break;
            } else if (walk->kind == 0x1a) {
                BackLabel *back = (BackLabel *)list;
                while (back && back->label != walk)
                    back = back->next;
                if (back)
                    break;
                for (Tuple *r = walk->src; r; r = r->next)
                    branches--;
            }
        }
        if (walk != use)
            continue;
        if (branches && !secondDef)
            continue;

        for (Tuple *inner = def->next; inner != use; inner = inner->next)
            if (inner->flags & 1)
                inner->depth++;
        s->link = done;
        done = s;
        if (secondDef) {
            Tuple::Remove(secondDef, 1);
            if (after)
                Tuple::MakeInstr(0x671, g_103fa13c, Tuple::InsertAfter, after);
        }
    }

    if (done) {
        int deepest = func->maxStack;
        for (Tuple *deep = func->blocks->first->first; deep; deep = deep->next)
            if ((deep->flags & 1) && deep->depth > deepest)
                deepest = deep->depth;
        func->maxStack = deepest;
        for (tagSYM *gone = done; gone; gone = gone->link) {
            Tuple::Remove(table[gone->firstDef], 1);
            Tuple::Remove(table[gone->use], 1);
        }
    }
}
