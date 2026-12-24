// What a loop's instructions are, counted: the unrolling of vectorised loops asks for it.
#include "statements_b163.h"

extern TupleType g_103e7368, g_103e736c, g_103e7370;    // the 8-byte vector types

bool VECT_IsAddressInstruction(Tuple *t);

enum { OP_ASSIGN = 0x510, OP_CONVERT = 0x514, OP_ADD = 0x52c, OP_MUL = 0x52e, OP_INTRINSIC = 0x553 };

static __forceinline bool FitsXmm(const TupleType &type)
{
    // volatile: each base type's test loads the size again
    return (*(const volatile unsigned short *)&type.bits & 0xfff) <= 16;
}

// A type of at most 16 bytes?
static __forceinline bool IsNarrowVector(const TupleType &type)
{
    if (TupleType::EquivType(type, g_103e7370) || TupleType::EquivType(type, g_103e736c) ||
        TupleType::EquivType(type, g_103e7368))
        return true;
    unsigned base = type.BaseType();
    return (base == 12 && FitsXmm(type)) || (base == 13 && FitsXmm(type)) || (base == 14 && FitsXmm(type));
}

// The same field holds a mark in an instruction.
static __forceinline unsigned char MarkOf(Tuple *t)
{
    unsigned char mark = *(unsigned char *)&t->sym;
    __assume(t != 0);
    return mark;
}

// Is the operand one of these kinds?
static __forceinline int IsKindIn(Tuple *leaf, int kinds)
{
    int mask = (1 << KindOf(leaf)) & kinds;     // read before the shift's 1: it decides the registers of the test
    if (!mask)
        return 0;
    return mask;
}

// Is the address `x + iv * y`, with this loop's variable?
static __forceinline bool IsIndexedByIv(Tuple *t, DoLoop *info)
{
    Tuple *add = t->src->sym->def->src;
    if (!IsKindIn(add, 6) || !SymOf(add)->def)
        return false;
    Tuple *def = SymOf(add)->def;
    if (def->opcode != OP_ADD)
        return false;
    Tuple *base = def->src;
    Tuple *index = base->next;
    if (!IsKindIn(base, 0xc))
        return false;
    if (!IsKindIn(index, 6) || !SymOf(index)->def)
        return false;
    def = SymOf(index)->def;
    if (def->opcode != OP_MUL)
        return false;
    Tuple *iv = def->src;
    if (IsKindIn(iv, 6) && SymOf(iv)->def) {
        def = SymOf(iv)->def;
        if (def->opcode == OP_CONVERT || def->opcode == OP_ASSIGN)
            iv = def->src;
    }
    return iv->kind == 2 && iv->sym->base == info->iv->sym->base;
}

// @ 0x101a8050 forced 0,1,2,3,4,5,6,8,9,10,11,12,14,15,16,17,18,19,20,22,23,44,79,80,81,82,7,24,25,26,27,30,31,33,34,35,36,37,38,39,40,41,42,43~,67,68,69,70,73,72,74,76,77~,51,32,45,46,52,53,54,55,56,57,58,59,60,61,63,64,65,66,28,29,71,78,13,47,48,49,50,21/62,75
void __fastcall sub_101a8050(tagFUNC *func, Tuple *loop, unsigned &all, unsigned &instructions, unsigned &addresses,
                             unsigned &vectors, unsigned &loads, unsigned &stores, unsigned &sources,
                             unsigned &results, unsigned &memorySources, unsigned &memoryResults, bool &simple)
{
    unsigned nAll = 0, nInstructions = 0, nAddresses = 0, nVectors = 0, nLoads = 0, nStores = 0;
    unsigned nSources = 0, nResults = 0, nMemorySources = 0, nMemoryResults = 0;
    bool isSimple = true;
    DoLoop *info = (DoLoop *)loop->field_3c;
    for (Tuple *t = info->body; t; t = t->next) {
        if (MarkOf(t))
            continue;
        nAll++;
        if (!(t->flags & TUPLE_IS_INSTR))
            continue;
        nInstructions++;
        switch (t->opcode) {
        case OP_CONVERT:
            if (IsNarrowVector(t->type))
                nVectors++;
            break;
        case OP_INTRINSIC:
            if (IsNarrowVector(t->type)) {
                nVectors++;
                switch (t->intrinNum) {
                case 0x205: case 0x2a7: case 0x2a8: case 0x30a: case 0x30b: case 0x804: case 0x806:
                    nLoads++;
                    break;
                case 0x20a: case 0x2b1: case 0x2b4: case 0x31b: case 0x31c: case 0x805: case 0x807:
                    nStores++;
                    if (IsIndexedByIv(t, info))
                        isSimple = false;
                    break;
                }
            }
            break;
        default:
            if (VECT_IsAddressInstruction(t)) {
                nAddresses++;
                break;
            }
            for (Tuple *leaf = t->src; leaf; leaf = leaf->next) {
                unsigned char kind = leaf->kind;
                if (IsKindIn(leaf, 0x7e))
                    nSources++;
                if (kind == 6)
                    nMemorySources++;
            }
            for (Tuple *leaf = t->dst; leaf; leaf = leaf->next) {
                if ((1 << leaf->kind) & 0x7e)
                    nResults++;
                if (leaf->kind == 6)
                    nMemoryResults++;
            }
        }
    }
    all = nAll;
    instructions = nInstructions;
    addresses = nAddresses;
    vectors = nVectors;
    loads = nLoads;
    stores = nStores;
    sources = nSources;
    results = nResults;
    memorySources = nMemorySources;
    memoryResults = nMemoryResults;
    simple = isSimple;
}
