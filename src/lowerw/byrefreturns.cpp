// build: ltcg
// Checks where a returned reference comes from, and lets it live on the stack (lowerw.obj).
#include "accessors.h"

struct tagSYM;
struct tagSYMBOL;
struct tagBLOCK;

class TupleType {
public:
    unsigned bits;                          // bits 0..11: the size, 12..16: the base type
    unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    TupleType() {}
    TupleType(const TupleType &other) : bits(other.bits) {}
};

enum { KIND_BLOCK = 0x19 };                 // Tuple::kind
enum { TUPLE_IS_INSTR = 1 };                // Tuple::flags

class Tuple {
public:
    typedef void Insert(Tuple *where, Tuple *t);

    void *vtable;
    Tuple *next;
    unsigned long opcode;
    unsigned char kind;
    unsigned char flags;
    char field_e[2];
    TupleType type;
    char field_14[4];
    Tuple *prev;
    union {
        unsigned operandFlags;
        struct {
            char field_1c[2];
            unsigned char field_1e;
        };
    };
    unsigned short line;
    char field_22[2];
    union {
        tagSYM *sym;
        tagSYMBOL *symbol;
    };
    union {
        int field_28;
        __int64 constant;
        tagBLOCK *owner;
    };
    Tuple *src, *dst;
    char field_38[4];
    union {                                 // what an instruction of its kind needs
        int field_3c;
        unsigned char relation;
        Tuple *label;
        struct tagSEHINFO *sehInfo;
        struct tagEXCEPTINFO *exceptInfo;
        struct EhInfo *ehInfo;
    };
    char field_40[8];
    unsigned short intrinNum;

    static Tuple *FindPrev(Tuple *, unsigned char kind);
    static Tuple *FindPrevOpcode(Tuple *, unsigned long);
    static void InsertBefore(Tuple *where, Tuple *t);
    static Tuple *MakeInstr(unsigned long, TupleType, Insert *, Tuple *where);
    static void Remove(Tuple *, int);
};

struct tagCORSIG {
    int length;
    unsigned char data[1];
};
struct tagCILMETASCOPE;
struct tagOOHASH;
struct _finally_info;
struct _eh_try_info;
struct tagOONODE {
    char field_0[0x34];
    unsigned char flags;
};
struct tagMOD {
    char field_0[0x2f4];
    char metaScope[0x34];                   // a tagCILMETASCOPE
    tagOOHASH *types;
};

#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[8];
    tagMOD *module;
    char field_c[0x14];
    unsigned flags;                         // +0x20
    char field_24[0x13];
    Tuple *ehRegion;                        // +0x37
    unsigned attributes;                    // +0x3b
    char field_3f[6];
    unsigned long field_45;
    char field_49[4];
    unsigned long token;                    // +0x4d
    char field_51[4];
    tagCORSIG *signature;                   // +0x55
};
#pragma pack(pop)

struct tagSYM {
    char field_0[4];
    tagSYMBOL *symbol;
    unsigned char storage;
    unsigned char field_9;
    char field_a[2];
    tagSYM *base, *nextEquiv;
    char field_14[4];
    Tuple *definition;
    char field_1c[4];
    unsigned long index;
    long size, offset;
};
CHECKED_READ(clauses)
CHECKED_READ(line)

struct FlowArc {
    FlowArc *next;
    int field_4, field_8;
    tagBLOCK *target;
};

struct tagBLOCK {
    tagBLOCK *next;
    char field_4[8];
    FlowArc *successors;
    char field_10[8];
    union {
        unsigned flags;
        unsigned char lowFlags;
    };
    Tuple *begin, *end;
};

struct FlowGraph { tagBLOCK *first; };
struct tagFUNC {
    int field_0, field_4;
    FlowGraph *graph;
    char field_c[0x3c];
    int firstLine;
    char field_4c[0x98];
    unsigned flags;                         // +0xe4
};

enum STATETYPE { ST_NONE = 0, ST_BYREF = 1, ST_BAD = 2 };

extern TupleType g_103f99c4;

char *getmem(unsigned pool, unsigned size);
unsigned short *__NMSG_TEXT(unsigned);
unsigned long IMetaGetFieldTypeDefToken(tagCILMETASCOPE *, unsigned long);
tagOONODE *ooFindType(tagOOHASH *, unsigned);
void FgBuildFlowGraphMinimal(tagFUNC *, bool);
Tuple *SehGetScopeGotoLabel(Tuple *, Tuple *, int, void (*)(Tuple *));
void TCFpushCatch(tagEXCEPTINFO *);
void TCFpushFinally(_finally_info *);
void TCFpushSEH(tagSEHINFO *);
void TCFpushTry(_eh_try_info *);

void WvmEmitVerifiableByrefError(const unsigned short *, int);
STATETYPE WvmProcessFindDef(Tuple *, int);

struct ClauseNode {
    int field_0, field_4;
    ClauseNode *next;
};

// What this file uses of the compiler's per-thread state.
struct ThreadState {
    char field_0[0xdcb0];
    int fileLine;                           // the current line in the file
    int field_dcb4[2];
    int line;                               // and in the function
    int field_dcc0[3];
    tagFUNC *func;                          // +0xdccc
    char field_dcd0[0x4cd4];
    ClauseNode *clauses;                    // +0x129a4: the exception clauses around the current instruction
    ClauseNode *freeClauses;
};
__declspec(thread) ThreadState tls_0;

// The compiler hands out the address of its state elsewhere, so that a store through any pointer may change it.
void Opaque(const void *);
void TakeAddress() { Opaque(&tls_0); }

static __forceinline void SetCurrentLine(Tuple *t)
{
    tls_0.line = Read_line(t);
    if (t->line)
        tls_0.fileLine = tls_0.func->firstLine + t->line;
}

STATETYPE WvmCheckGeneratingInstruction(Tuple *t, int report);

// @ 0x101f3d80 forced conv ?Remove@Tuple@@SIXPAV1@H@Z dead=1; frame align pad; spill k0x5c8; reg k0x1 ebx; reg t365 ecx
STATETYPE WvmProcessFindDef(Tuple *t, int report)
{
    int found = 0;
    tagSYM *sym = t->src->sym;
    STATETYPE state = ST_BAD;
    if (sym->field_9 & 2) {
        WvmEmitVerifiableByrefError(__NMSG_TEXT(0xee), report);
        state = ST_BAD;
    }
    Tuple *def;
    for (def = t->prev; def; def = def->prev) {
        if (def->kind == KIND_BLOCK)
            break;
        switch (def->opcode) {
        case 0x5c8:
            if (def->src->sym == sym)
                found = 1;
            continue;
        case 0x5ce:
            if (def->src->sym != sym)
                continue;
            if (def->prev->opcode == 0x5c8) {
                found = 1;
                sym = def->prev->src->sym;
                if (!(sym->field_9 & 2))
                    continue;
                WvmEmitVerifiableByrefError(__NMSG_TEXT(0xee), report);
                state = ST_BAD;
            } else {
                state = WvmCheckGeneratingInstruction(def->prev, report);
            }
            break;
        default:
            continue;
        }
        break;
    }
    Tuple *stop = def;                      // a copy, so that the test for null stays
    if (!stop || stop->kind == KIND_BLOCK)
        WvmEmitVerifiableByrefError(__NMSG_TEXT(0xf1), report);
    if (state == ST_BYREF) {
        Tuple *end = t->next;
        Tuple *next;
        for (Tuple *p = def; p != end; p = next) {
            next = p->next;
            if (p->opcode == 0x5a1)
                Tuple::Remove(p, 0);
        }
        SetCurrentLine(def);
        if (found)
            Tuple::MakeInstr(0x670, g_103f99c4, Tuple::InsertBefore, def);
        else
            Tuple::Remove(def, 0);
        Tuple::Remove(t, 0);
    }
    return state;
}

// The nearest instruction or block tuple at t or before it.
static __forceinline Tuple *InstrOrBlockBefore(Tuple *t)
{
    for (; t; t = t->prev)
        if ((t->flags & TUPLE_IS_INSTR) || t->kind == KIND_BLOCK)
            break;
    return t;
}

// @ 0x101f2a30 forced 0,3,4,44,5,6,7,9,10,13,14,21,22,23,32,33,36,37,38,12,39,41,45,46,40,1,2,42,43~,31,19,24,20,15,16,25,26,27,11,17,28,29,34,35,30,18,8; lines docs/forced/101f2a30.txt
STATETYPE WvmCheckGeneratingInstruction(Tuple *t, int report)
{
    STATETYPE state;
    int again = 1;
    if (!t || !(t->flags & TUPLE_IS_INSTR)) {
        WvmEmitVerifiableByrefError(__NMSG_TEXT(0xef), report);
        return ST_BAD;
    }
    while (again) {
        again = 0;
        switch (t->opcode) {
        case 0x61b:
        case 0x61c:
        case 0x61d:
        case 0x682:
        case 0x696:
        case 0x6a1:
        case 0x6a2:
            state = ST_BYREF;
            break;
        case 0x670:
            again = 1;
            t = InstrOrBlockBefore(t->prev);
            if (!t || !(t->flags & TUPLE_IS_INSTR)) {
                WvmEmitVerifiableByrefError(__NMSG_TEXT(0xef), report);
                return ST_BAD;
            }
            break;
        case 0x5d5:
            WvmEmitVerifiableByrefError(__NMSG_TEXT(0xf2), report);
            state = ST_BAD;
            break;
        case 0x5c8:
            state = WvmProcessFindDef(t, report);
            break;
        case 0x695: {
            tagSYMBOL *field = t->src->sym->symbol;
            tagMOD *module = field->module;
            tagOONODE *type = ooFindType(module->types,
                IMetaGetFieldTypeDefToken((tagCILMETASCOPE *)module->metaScope, field->token));
            if (type->flags & 2) {
                state = WvmCheckGeneratingInstruction(t->prev, 0);
                if (state == ST_BAD)
                    WvmEmitVerifiableByrefError(__NMSG_TEXT(0xf7), report);
            } else {
                state = ST_BYREF;
            }
            break;
        }
        case 0x697:
        case 0x69d:
            WvmEmitVerifiableByrefError(__NMSG_TEXT(0xf3), report);
            state = ST_BAD;
            break;
        default:
            WvmEmitVerifiableByrefError(__NMSG_TEXT(0xef), report);
            state = ST_BAD;
            break;
        }
    }
    return state;
}

struct BlockList {
    tagBLOCK *block;
    BlockList *next;
};
struct EhInfo {
    int field_0, field_4;
    _finally_info *finallyInfo;
    int field_c;
    _eh_try_info *tryInfo;
};

// The real one's body, here for the link: the caller keeps values in the registers it leaves alone.
__declspec(noinline) int TCFinClause()
{
    return tls_0.clauses != 0;
}

// @ 0x101f3ff0 forced conv ?FgBuildFlowGraphMinimal@@YIXPAUtagFUNC@@_N@Z dead=1; reg _func$1#1 esi
void WvmStackAllocByRefReturnValues(tagFUNC *func)
{
    FgBuildFlowGraphMinimal(func, false);

    // Mark the blocks that can be reached.
    tagBLOCK *b = func->graph->first;
    tagBLOCK *next = 0;
    BlockList *pending = 0;
    b->flags |= 1;
    for (;;) {
        Tuple *last = b->end->prev;
        switch (last->opcode) {
        case 0x54c:
        case 0x54e:
            break;
        case 0x54b:
        case 0x551: {
            Tuple *label;
            if (last->opcode == 0x551) {
                label = last->label;
                if (!label)
                    break;
            } else {
                Tuple *region = last->src->symbol->ehRegion;
                Tuple *scope = Tuple::FindPrevOpcode(last, 0x578);
                label = SehGetScopeGotoLabel(0, region, scope->field_3c, 0);
            }
            Tuple *start = Tuple::FindPrev(label, KIND_BLOCK);
            if (!(start->owner->lowFlags & 1)) {
                next = start->owner;
                next->flags |= 1;
            }
            break;
        }
        default:
            for (FlowArc *arc = b->successors; arc; arc = arc->next) {
                tagBLOCK *target = arc->target;
                if (!(target->flags & 1)) {
                    target->flags |= 1;
                    if (!next) {
                        next = target;
                    } else {
                        BlockList *node = (BlockList *)getmem(8, 0xc);
                        node->next = pending;
                        node->block = target;
                        pending = node;
                    }
                }
            }
            break;
        }
        if (next) {
            b = next;
            next = 0;
        } else {
            if (!pending)
                break;
            b = pending->block;
            pending = pending->next;
        }
    }

    tls_0.freeClauses = 0;
    tls_0.clauses = 0;
    for (b = func->graph->first; b; b = b->next) {
        if (func->flags & 0x4800000) {
            for (Tuple *t = b->begin->next; t != b->end; t = t->next) {
                if (t->kind != 0x14)
                    continue;
                switch (t->opcode) {
                case 0x56d:
                    TCFpushSEH(t->sehInfo);
                    break;
                case 0x57d:
                    TCFpushTry(t->ehInfo->tryInfo);
                    break;
                case 0x57e:
                    TCFpushCatch(t->exceptInfo);
                    break;
                case 0x586:
                case 0x58b:
                    TCFpushFinally(t->ehInfo->finallyInfo);
                    break;
                case 0x570:
                case 0x572:
                case 0x57f:
                case 0x587:
                case 0x589: {
                    ClauseNode *outer = Read_clauses(&tls_0)->next;
                    Read_clauses(&tls_0)->next = tls_0.freeClauses;
                    tls_0.freeClauses = tls_0.clauses;
                    tls_0.clauses = outer;
                    break;
                }
                }
            }
        }
        if (!(b->flags & 1))
            continue;
        Tuple *begin = b->begin;
        Tuple *prev;
        int state = 0;
        for (Tuple *instr = b->end->prev; instr != begin; instr = prev) {
            prev = instr->prev;
            if (instr->flags & TUPLE_IS_INSTR) {
                if (!state) {
                    if (instr->opcode != 0x621)
                        break;
                    tls_0.line = instr->line;
                    if (Read_line(instr))
                        tls_0.fileLine = Read_line(instr) + func->firstLine;
                    if (TCFinClause()) {
                        WvmEmitVerifiableByrefError(__NMSG_TEXT(0xf0), 1);
                        break;
                    }
                    if (instr->prev && (instr->prev->flags & TUPLE_IS_INSTR))
                        state = WvmCheckGeneratingInstruction(instr->prev, 1);
                    else
                        state = ST_BYREF;
                }
                if (state >= ST_BYREF)
                    break;
            }
        }
    }
}

