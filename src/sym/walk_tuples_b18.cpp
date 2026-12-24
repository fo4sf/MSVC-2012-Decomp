// build: /O2
// SymWalkTuples (sym.obj): the symbol walk over a tuple list.

#include "tuple.h"

// The data handed to a SymWalk callback: 0x14 bytes.
struct tagSYMWALKDATA {
    tagSYM **slot;          // +0
    void *field_4;          // +4
    void *field_8;          // +8
    int field_c;            // +0xc
    int field_10;           // +0x10: the argument the walk was started with
};

// The parts of a back-end symbol this walk reads (src/include/sym.h has the rest).
struct tagSYM {
    TupleType type;         // +0x00
    tagSYMBOL *symbol;      // +0x04
    unsigned char field_8;  // +8: its kind
    char field_9;
    unsigned char mark;     // +0xa: the bits a walk sets
    char field_b[0x18 - 0xb];
    Tuple *field_18;        // +0x18: a definition tuple
    char field_1c[4];
    tagSYM *field_20;       // +0x20
    tagSYM *field_24;       // +0x24
    tagSYM *field_28;       // +0x28
    tagSYM *field_2c;       // +0x2c
};

struct tagBLOCK {
    char field_0[0x1c];
    Tuple *marker;          // +0x1c: the tuple the block starts with
};
struct tagFLOWGRAPH {
    tagBLOCK *first;
};
struct tagFUNC {
    char field_0[8];
    tagFLOWGRAPH *graph;    // +8
};
struct tagTUPLELINK {
    char field_0[0x34];
    tagFUNC *field_34;      // +0x34
};

// What Tuple+0x3c points at for the kinds that carry one.
struct tagTUPLEAUX {
    void *field_0;          // +0
    tagTUPLELINK *field_4;  // +4
    char field_8[0x1c - 8];
    void *field_1c;         // +0x1c
    void *field_20;         // +0x20
    void *field_24;         // +0x24
    void *field_28;         // +0x28
    void *field_2c;         // +0x2c
};

static __forceinline tagTUPLEAUX *Aux(Tuple *t)
{
    return (tagTUPLEAUX *)t->field_3c;
}

void __fastcall SymMarkVisited(tagSYMWALKDATA *data);
void __fastcall SymWalkTuples(Tuple *t, void (__fastcall *cb)(tagSYMWALKDATA *), tagSYMWALKDATA *data);

struct TlsBlock8 {
    char field_0[0x10734];
    int field_10734;        // TLS 0x1073c: at 1 the operand lists of calls and branches are walked too
};
extern __declspec(thread) TlsBlock8 tls_8;

static __forceinline TlsBlock8 *State()
{
    TlsBlock8 *state = &tls_8;
    __assume(state != 0);
    return state;
}

// Call the callback; the most common one is done in place.
static __forceinline void Visit(void (__fastcall *cb)(tagSYMWALKDATA *), tagSYMWALKDATA *data)
{
    if (cb == SymMarkVisited)
        (*data->slot)->mark |= 2;
    else
        cb(data);
}

// The operands of a tuple: the sources with field_c 0, the destinations with 1.
static __forceinline void WalkOperands(Tuple *t, void (__fastcall *cb)(tagSYMWALKDATA *), tagSYMWALKDATA *data)
{
    int save = data->field_c;
    data->field_8 = t;
    volatile int saved = save;      // volatile: read again right after each call, as the profiled original does
    if (t->src) {
        data->field_c = 0;
        SymWalkTuples(t->src, cb, data);
        save = saved;
    }
    if (t->dst) {
        data->field_c = 1;
        SymWalkTuples(t->dst, cb, data);
        save = saved;
    }
    data->field_c = save;
}

// Walk a tuple list: visit what each tuple carries and recurse into its operands. The walk data
// holds the slot being visited, the tuple it belongs to and a caller's context.
// @ 0x100907e0 forced 0,1,2,3,4,6,7,8,9,57,58,59,20,21,29,52,53,54,55,56,10,11,12,17,18,19,23,25,26,27,13,14,15,16,49,51,5,22,28/50,24,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48
void __fastcall SymWalkTuples(Tuple *t, void (__fastcall *cb)(tagSYMWALKDATA *), tagSYMWALKDATA *data)
{
    while (t) {
        Tuple *next = t->next;
        switch (t->kind) {
        case 0x01:
            data->field_4 = t;
            data->slot = (tagSYM **)&t->sym;
            Visit(cb, data);
            if (t->reg && t->reg->field_8 != 2) {
                data->slot = (tagSYM **)&t->reg;
                Visit(cb, data);
            }
            break;
        case 0x02:
        case 0x03:
            data->field_4 = t;
            data->slot = (tagSYM **)&t->sym;
            Visit(cb, data);
            break;
        case 0x05:
        case 0x06:
            if (data->field_10) {
                if (t->src)
                    SymWalkTuples(t->src, cb, data);
                if (t->dst)
                    SymWalkTuples(t->dst, cb, data);
            }
            if (t->field_2c) {
                data->field_4 = t;
                data->slot = (tagSYM **)&t->field_2c;
                cb(data);
            }
            break;
        case 0x14:
            switch (t->opcode) {
            case 0x579:
                if (Aux(t)->field_0)
                    SymWalkTuples((Tuple *)Aux(t)->field_0, cb, data);
                if (Aux(t)->field_4 && Aux(t)->field_4->field_34)
                    SymWalkTuples(Aux(t)->field_4->field_34->graph->first->marker, cb, data);
                break;
            case 0x58d:
                SymWalkTuples((Tuple *)t->field_3c, cb, data);
                break;
            }
            // fall through
        case 0x0e:
        case 0x11:
        case 0x12:
            if (State()->field_10734 == 1) {
                tagSYM *a = 0, *b = 0;
                if (t->kind == 0x11 &&
                    (t->field_3c || t->opcode == 0x54d ||
                     ((unsigned)t->opcode > 0x5bb && (unsigned)t->opcode < 0x71d &&
                      t->opcode != 0x627 && t->opcode != 0x63f &&
                      t->opcode != 0x6ae && t->opcode != 0x6af))) {
                    tagSYM *s = t->reg;
                    if (s && s->field_28) {
                        a = s->field_20;
                        b = s->field_24;
                    }
                } else if (t->kind == 0x0e || t->kind == 0x12) {
                    tagSYM *s = t->reg;
                    if (s && s->field_20) {
                        a = s->field_28;
                        b = s->field_2c;
                    }
                }
                if (a) {
                    SymWalkTuples((Tuple *)a, cb, data);
                    SymWalkTuples((Tuple *)b, cb, data);
                }
            }
            // fall through
        case 0x0c:
        case 0x0d:
        case 0x0f:
        case 0x10:
        case 0x13:
            WalkOperands(t, cb, data);
            break;
        case 0x15:
            SymWalkTuples((Tuple *)t->field_3c, cb, data);
            WalkOperands(t, cb, data);
            break;
        case 0x1f:
            SymWalkTuples((Tuple *)Aux(t)->field_20, cb, data);
            SymWalkTuples((Tuple *)Aux(t)->field_0, cb, data);
            SymWalkTuples((Tuple *)Aux(t)->field_4, cb, data);
            SymWalkTuples((Tuple *)Aux(t)->field_1c, cb, data);
            SymWalkTuples((Tuple *)Aux(t)->field_28, cb, data);
            SymWalkTuples((Tuple *)Aux(t)->field_24, cb, data);
            SymWalkTuples((Tuple *)Aux(t)->field_2c, cb, data);
            WalkOperands(t, cb, data);
            break;
        case 0x04:
        case 0x07:
        case 0x08:
        case 0x09:
        case 0x0a:
        case 0x0b:
        case 0x16:
        case 0x17:
        case 0x18:
        case 0x19:
        case 0x1a:
        case 0x1d:
            break;
        default:
            __assume(0);
        }
        t = next;
    }
}
