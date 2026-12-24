// build: ltcg /O2
// Which symbols of an instruction /GS has to treat as vulnerable parameters (gs.obj).
#include "tuple.h"

extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

extern const unsigned __int64 BIT_masks[];
struct tagSBV;
struct tagBV {
    tagSBV *head;
    unsigned char pool;
};
#pragma pack(push, 4)
struct tagSBV {
    unsigned long firstBit;
    unsigned __int64 bits;
    tagSBV *next;
};
#pragma pack(pop)

struct tagCALLGRAPHNODE;
class ValidateNoWorkerWrite;
template <class T, class Policy> class AccessControlled { public: T value; };

class BottomUpInformation {
    char field_0[0x28];
    unsigned ipSecureParamsBv;                  // 0x28
    __declspec(noinline) bool CanReadRealValue();
public:
    unsigned get_ipSecureParamsBv();
    __forceinline unsigned SecureParams() { __assume(this != 0); if (CanReadRealValue()) return ipSecureParamsBv; return 0; }
};
struct SymInfo {
    char field_0[0x50];
    BottomUpInformation info;
};
#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[0x20];
    unsigned flags;                             // 0x20
    char field_24[0x10];
    unsigned char kind;                         // 0x34
    char field_35[6];
    unsigned typeKind : 5;                      // 0x3b
    unsigned field_3b_5 : 10;
    unsigned hasSummary : 1;
    unsigned field_3b_16 : 16;
    char field_3f[0x19];
    SymInfo *summary;                           // 0x58
};
#pragma pack(pop)
struct tagSYM {
    int type;
    tagSYMBOL *symbol;
    unsigned char kind;                         // 0x08
    char field_9;
    unsigned char flags;
    char field_b;
    tagSYM *equiv;                              // 0x0c
    tagSYM *next;                               // 0x10
    char field_14[0xc];
    unsigned long number;                       // 0x20
    char field_24[0x18];
    int vulnerable;                             // 0x3c
    int field_40;
    tagBV *shadowParams;                        // 0x44
};
struct ParamList {
    ParamList *next;
    tagSYM *sym;
};
#pragma pack(push, 4)
struct tagINTR_INFO {
    unsigned __int64 flags;
    char field_8[0x10];
};
#pragma pack(pop)
extern const tagINTR_INFO Intrin_attrs[];

// The thread's state, from its offset 8 on.
struct ThreadState {
    char field_0[0xf5dc];
    ParamList *params;                          // 0xf5dc
    tagBV *vulnerable;                          // 0xf5e0
};
struct ThreadBlock {
    char field_0[8];
    ThreadState state;
};
__declspec(thread) ThreadBlock tls_0;

// Reached through the address of the thread's state, which the assumption keeps in a register of its own
// (docs/codegen.md, "Thread-local state").
static __forceinline ThreadState *State()
{
    ThreadState *state = &tls_0.state;
    __assume(state != 0);
    return state;
}

tagSBV *SbvAlloc(tagBV *);
void GSMarkPtrSym(Tuple *);

__declspec(noinline) int GSIsPtr(tagSYM *sym)
{
    if (sym->flags & 8)
        return 1;
    tagSYMBOL *symbol = sym->equiv->symbol;
    if (symbol && (symbol->typeKind == 3 || symbol->typeKind == 4 || symbol->typeKind == 12))
        return 1;
    return 0;
}
__declspec(noinline) int GSPODParamHasPtrMember(tagSYM *sym, tagSYMBOL *)
{
    int found = 0;
    for (; sym; sym = sym->next)
        if (sym->flags & 8)
            found = 1;
    return found;
}

// Tuple::GetSymRef
static __forceinline tagSYM *SymRef(Tuple *t)
{
    tagSYM *sym;
    unsigned kind = t->kind;
    if (kind == 1)
        sym = t->sym;
    else switch (kind) {
    case 1:
    case 2:
    case 3:
        sym = t->sym;
        break;
    case 5:
    case 6:
        sym = t->indirectSym;
        break;
    default:
        sym = 0;
    }
    _ReadWriteBarrier();
    return sym;
}

static __forceinline tagSBV *HeadOf(tagBV *set)
{
    __assume(set != 0);
    return set->head;
}

static __forceinline int TestBit(tagBV *set, unsigned long bit)
{
    unsigned long first = bit & ~63UL;
    for (tagSBV *node = HeadOf(set); node; node = node->next) {
        if (node->firstBit >= first) {
            if (node->firstBit == first)
                return (node->bits & BIT_masks[bit & 63]) != 0;
            break;
        }
    }
    return 0;
}

static __forceinline tagSBV *GetOrAddNode(tagBV *set, unsigned long bit)
{
    unsigned long first = bit & ~63UL;
    tagSBV **link = &set->head;
    tagSBV *node;
    for (node = HeadOf(set); node; node = *link) {
        if (node->firstBit >= first) {
            if (node->firstBit == first)
                return node;
            break;
        }
        link = &node->next;
    }
    node = SbvAlloc(set);
    node->firstBit = first;
    node->next = *link;
    *link = node;
    return node;
}
static __forceinline void SetBit(tagBV *set, unsigned long bit)
{
    GetOrAddNode(set, bit)->bits |= BIT_masks[bit & 63];
}

// GSMarkPtrSym, inlined where it is run most.
static __forceinline void MarkPtrSym(Tuple *t)
{
    if (t->kind == KIND_REG && t->reg && t->reg->kind == 1)
        return;
    tagSYM *sym = SymRef(t);
    if (sym && sym->equiv)
        SetBit(State()->vulnerable, sym->equiv->number);
}

static __forceinline unsigned char KindOf(Tuple *t)
{
    unsigned char kind = t->kind;
    __assume(t != 0);
    return kind;
}
static __forceinline unsigned StorageOf(tagSYMBOL *s)
{
    unsigned kind = s->kind;
    __assume(s != 0);
    return kind;
}
static __forceinline unsigned HasSummary(tagSYMBOL *s)
{
    unsigned v = s->hasSummary;
    __assume(s != 0);
    return v;
}

// GSCallArgIsVulnerable
static __forceinline int CallArgIsVulnerable(Tuple *call, unsigned index)
{
    if (index >= 32)
        return 1;
    tagSYMBOL *sym = Tuple::GetCallFeSym(call);
    if (sym && StorageOf(sym) == 4 && HasSummary(sym)) {
        if (sym->summary->info.SecureParams()) {
            if (sym->summary->info.get_ipSecureParamsBv() & (1u << index))
                return 0;
        }
    }
    return 1;
}

// @ 0x100511e0 forced 0,1,2,3,4,7,8,9,12,15,16,17,18,19,22,25,26,27,28,29,30,31,32,33,41,42,43,44,45,46,47,71,73,83,116,123,124,125,126,127,130,133,134,135,141,142,128,129,131,143,132,20,21,23,34,35,36,37,39,38,40,24,72,75,76,77,79,80,10,14,48,49,52,53,54,55,58,61,62,63,64,65,66,68,67,69,70,50,51~,56,57,59,136,137,138,139,140,84,85,86,87,88,89,90,93,92,94,95,96,97,98,101,104,105,106,107,108,109,111,110,112,113,114,115,99,103,11,13,5,6,91~,60,117,118,119,120,121,122,74,78/81,82,100,102; lines docs/forced/100511e0.txt
void GSMarkParamCands(tagFUNC *, Tuple *, Tuple *instr)
{
    int pass = 0;
    for (Tuple *leaf = instr->src;; leaf = leaf->next) {
        if (!leaf) {
            if (pass++)
                break;
            leaf = instr->dst;
            if (!leaf)
                break;
        }
        if (leaf->kind == 3) {
            for (tagSYM *sym = leaf->sym->equiv; sym; sym = sym->next)
                sym->field_40 = 0;
        }
    }

    for (Tuple *dst = instr->dst; dst; dst = dst->next) {
        tagSYM *sym = SymRef(dst);
        if (!sym)
            continue;
        tagSYM *to = sym->equiv;
        if (!to || to->kind == 1)
            continue;
        for (Tuple *src = instr->src; src; src = src->next) {
            tagSYM *used = SymRef(src);
            if (!used || !used->equiv)
                continue;
            tagSYM *from = used->equiv;
            for (ParamList *p = State()->params; p; p = p->next) {
                tagBV *set = p->sym->shadowParams;
                if (TestBit(set, from->number)) {
                    _ReadWriteBarrier();
                    SetBit(set, to->number);
                }
            }
        }
    }

    unsigned op = instr->opcode;
    if (op != 0 && op < 0x4f5) {
        pass = 0;
        for (Tuple *leaf = instr->src;; leaf = leaf->next) {
            if (!leaf) {
                if (pass++)
                    break;
                leaf = instr->dst;
                if (!leaf)
                    break;
            }
            MarkPtrSym(leaf);
        }
    } else if ((op == 0x510 && KindOf(instr->dst) == 6) || ((unsigned)instr->opcode == 0x525 && KindOf(instr->dst) == 6)) {
        Tuple *memory = instr->dst;
        if (memory->src)
            GSMarkPtrSym(memory->src);
        if (memory->dst)
            GSMarkPtrSym(memory->dst);
        tagSYM *sym = memory->indirectSym;
        if (sym && sym->kind == 5 && GSIsPtr(sym))
            sym->equiv->vulnerable = 1;
    } else if (instr->kind == 0xe) {
        unsigned index = 0;
        GSMarkPtrSym(instr->src);
        for (Tuple *arg = instr->src->next; arg; arg = arg->next, ++index) {
            if (CallArgIsVulnerable(instr, index))
                MarkPtrSym(arg);
        }
    } else if (instr->kind == 0x12) {
        unsigned __int64 flags = Intrin_attrs[instr->intrinNum].flags;
        if ((flags & 0x800) || (flags & 0x4000) || (flags & 0x8000) || (flags & 0x40000000)) {
            for (Tuple *src = instr->src; src; src = src->next)
                GSMarkPtrSym(src);
        }
    }

    pass = 0;
    for (Tuple *leaf = instr->src;; leaf = leaf->next) {
        if (!leaf) {
            if (pass++)
                break;
            leaf = instr->dst;
            if (!leaf)
                break;
        }
        tagSYM *sym = SymRef(leaf);
        if (!sym)
            continue;
        tagSYM *root = sym->equiv;
        if (root && root->kind == 5) {
            tagSYMBOL *symbol = root->symbol;
            if (symbol->typeKind == 6 && (symbol->flags & 0x40000000) &&
                ((symbol->flags & 0x4000000) || GSPODParamHasPtrMember(root, symbol)))
                root->vulnerable = 1;
        }
    }
}
