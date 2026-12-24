// The walk over a managed function's tuples, and the lowering of its switches and array element checks (lowerw.obj).
// build: /Zc:wchar_t-
#include "managed.h"

unsigned long IMetaSkipSigModifier(const unsigned char *, unsigned long);

// What defines a symbol of its own is lowered where the symbol is used.
static __forceinline bool IsLoweredAtUse(Tuple *t)
{
    return t->dst && ((1 << t->dst->kind) & 6) && t->dst->sym->definition;
}

// @ 0x100eb4c0 forced 0,1,2,3,4,5,6,7,15,16,9,10,8,11,14,12,13; conv ?WvmLoEntry@@YIXPAUtagFUNC@@PAVTuple@@@Z dead=0; frame align pad; reg line ecx
void WvmLower(tagFUNC *func)
{
    WvmLoInit(func);
    WvmLoPreprocess(func);
    Tuple *last = func->graph->last->end;
    Tuple *t = func->graph->first->begin->next;
    while (t != last) {
        Tuple *next = t->next;
        tls_dcbc = t->line;
        unsigned short line = Read_line(t);
        if (line)
            tls_dcb0 = func->firstLine + line;
        switch (t->kind) {
        case 0xc: case 0xd: case 0xe: case 0x10: case 0x12:
            if (!IsLoweredAtUse(t))
                WvmLoStatement(func, t);
            break;
        case 0xf: case 0x11: case 0x13:
            WvmLoStatement(func, t);
            break;
        case 0x14:
            if (t->opcode != 0x588 || !IsLoweredAtUse(t))
                WvmLoStatement(func, t);
            break;
        case 0x15: case 0x16: case 0x19:
            WvmMoveTuple(t);
            break;
        case 0x17:
            WvmLoEntry(func, t);
            break;
        case 0x18:
            WvmLoExit(func, t);
            break;
        case 0x1a:
            WvmLoLabel(t);
            break;
        default:
            __assume(0);                    // the original does not check the range either
        }
        t = next;
    }
    WvmLoTerm(func);
}

// Makes the cases one jump table: a value outside all of the ranges goes to the default.
// @ 0x101f3880 forced 0,1,2,4,3,5,6,7,8,9,10,11,12,13,14; frame align on; shrinkwrap off; speed off; reg _c$1 ecx; counts entry=0 bi@17.0=0:0:0 fill
void WvmLoSwitch(tagFUNC *func, Tuple *t, unsigned char expand)
{
    int count = 0;
    volatile int left = 0;      // the values from `value` on; the original stores it in every pass of the first loop
    int value = 0;
    tls_1243c = true;
    if (!expand) {
        WvmLoOperand(func, t->src);
        Tuple::RemoveSrc(t, t->src);
        WvmMoveTuple(t);
        return;
    }
    tls_12438 = t;
    for (SwitchCase *c = t->cases; c; c = c->next)
        left = count = c->high + 1;
    WvmMakeUnary(0x66e, g_103f99c4, Tuple::MakeIntConst(g_103fa10c, count));
    SwitchCase *range = t->cases;
    while (range) {
        Tuple *branch = WvmMakeBranch(0x66f, g_103fa134, 0, value < range->low ? t->defaultLabel : range->label);
        Tuple::AppendSrc(branch, Tuple::MakeIntConst(g_103fa10c, left));
        ++value;
        --left;
        if (value > range->high)
            range = range->next;
    }
    WvmMakeBranch(0x627, g_103fa134, 0, t->defaultLabel);
    tls_12438 = 0;
    Tuple::RemoveSwitch(t);
}

// The opcode that loads an element, by TupleType::GetIndex.
extern const unsigned long g_103f9c68[];

// The opcode that loads the array element at `address`, which stands for the call of the array's address method.
// @ 0x101b27f0 forced 0,2,4,5,6,7,8,9,10,12,13,14,21,23,24,25,31,32,3,1,11,15,16,17,18,19,20,22,26/27,28,29,30; shrinkwrap off; reg _array$1 ecx
unsigned long WvmLoCorArrElemAddrCheck(Tuple *t, Tuple *address)
{
    if ((t->type.bits & 0x1f000) == 0x7000)
        return 0x68c;
    if (t->dst->flags & 0x80)
        return 0x688;
    if (LeafKindMask(address) && Read_definition(address->sym)) {
        Tuple *call = Read_definition(address->sym);
        if (call->kind == 0x12 && Read_intrinNum(call) == 0xba7) {
            Tuple *array = call->src->sym->definition->src;
            if (array->kind == 2 && Read_symbol(array->sym)) {
                tagCORSIG *sig = Read_symbol(array->sym)->signature;
                unsigned char *data = sig->data;
                unsigned long skipped = IMetaSkipSigModifier(data, sig->length);
                if (data[skipped] == ELEMENT_TYPE_SZARRAY || data[skipped] == ELEMENT_TYPE_ARRAY) {
                    TupleType type;
                    unsigned long opcode;
                    switch (data[skipped + 1]) {
                    case 2: case 3: case 4: case 5:
                        opcode = 0x684;
                        break;
                    case 6: case 7:
                        opcode = 0x685;
                        break;
                    case 8: case 9:
                        opcode = 0x686;
                        break;
                    case 0xa: case 0xb:
                        opcode = 0x687;
                        break;
                    case 0xc:
                        opcode = 0x689;
                        break;
                    case 0xd:
                        opcode = 0x68a;
                        break;
                    case 0xe: case 0xf: case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x1c: case 0x1d:
                        opcode = 0x688;
                        break;
                    default:
                        type = (t->dst->flags & 0x80) ? g_103fa120 : t->dst->type;
                        return g_103f9c68[type.GetIndex()];
                    }
                    type = t->dst->type;
                    if ((type.bits & 0x1f000) == 0x7000) {
                        opcode = 0x68c;
                    } else {
                        type = (t->dst->flags & 0x80) ? g_103fa120 : type;
                        if (opcode != g_103f9c68[type.GetIndex()])
                            return 0x6c3;
                    }
                    return opcode;
                }
            }
        }
    }
    return 0x6c3;
}
