// @ 0x10116170 open 82% regalloc: byte-exact but for the constant 1, which the original keeps in ecx for the tests of a function symbol and loads again for the other path. With counts and frame align on, reg of the kind (ebx, edi), the last edx dropped (conv dead=1) and the layout forced, only its 5 uses differ; no prio, reg or unspill line for k1 gives the ecx range
// mod.obj: ModCheckReplacedSymtabReferences. A symbol was referenced n times:
// count it, and mark it (or the symbol that replaces it) as referenced. The
// 2005 source gives the logic; the fields and helpers are the 2012 ones.
struct tagMOD;
#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[8];
    tagMOD *module;                     // 0x8
    char field_c[0x20 - 0xc];
    unsigned flags;                     // 0x20
    char field_24[0x34 - 0x24];
    unsigned char kind;                 // 0x34: 1 function, 4 data
    char field_35;
    unsigned char flags36;
    char field_37[4];
    unsigned type : 5;                  // 0x3b (not aligned)
    unsigned storage : 4;
    unsigned field_3b_9 : 6;
    unsigned field_3b_15 : 1;
    unsigned field_3b_16 : 1;
    unsigned field_3b_17 : 15;
    char field_3f[0x5c - 0x3f];
    unsigned char flags5c;
    unsigned short references;          // 0x5d (not aligned)
};
#pragma pack(pop)
extern __declspec(thread) tagMOD *tls_850;

tagSYMBOL *ModGetReplacedSymbol(tagSYMBOL *);
int ModMarkSymAsReferenced(tagSYMBOL *, int);
int SSSetIsVisited(tagSYMBOL *, int);
unsigned short InterlockedSaturatedAdd16(volatile unsigned short *, unsigned short);

// Fields read with an assertion (docs/codegen.md).
static __forceinline unsigned StorageOf(tagSYMBOL *s)
{
    unsigned v = s->storage;
    __assume(s != 0);
    return v;
}
static __forceinline unsigned Bit15(tagSYMBOL *s)
{
    unsigned v = s->field_3b_15;
    __assume(s != 0);
    return v;
}
static __forceinline int KindOf(tagSYMBOL *s)
{
    __assume(s != 0);
    return s->kind;
}
static __forceinline bool Replaceable(tagSYMBOL *s)
{
    int kind = s->kind;
    return (kind == 1 && (s->flags & 0x20)) || kind == 4;
}
static __forceinline tagMOD *CurrentModule()
{
    tagMOD **p = &tls_850;
    __assume(p != 0);
    return *p;
}

void __fastcall ModCheckReplacedSymtabReferences(tagSYMBOL *s, unsigned short n)
{
    if (s->kind == 1)
        InterlockedSaturatedAdd16(&s->references, n);
    if (s->module != CurrentModule() && Replaceable(s)) {
        s = ModGetReplacedSymbol(s);
        if (s == 0)
            return;
        const int kind = s->kind;
        __assume(s != 0);
        if ((kind == 4 &&
             StorageOf(s) == 5 &&
             Bit15(s) &&
             (s->flags5c & 0x20) == 0) ||
            (kind == 1 &&
             StorageOf(s) == 1 &&
             (s->flags & 0x40) == 0) ||
            (s->kind == 4 &&
             s->field_3b_16 &&
             (s->flags36 & 1) == 0)) {
            SSSetIsVisited(s, 1);
            ModMarkSymAsReferenced(s, 0);
        }
    } else {
        if ((s->flags36 & 1) == 0 && s->module == CurrentModule())
            ModMarkSymAsReferenced(s, 0);
    }
}
