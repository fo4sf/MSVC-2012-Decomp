// LurEarlyExit: does a loop's early-exit tuple belong to a different nest?
#include "tuple.h"

struct tagLOOP;

__declspec(noreturn) void __fastcall assert(const unsigned short *file, int line);

#pragma pack(push, 1)
struct ExitLabel {
    char field_0[0x18];
    Tuple *tuple;
};
struct tagSYMBOL {
    char field_0[0x37];
    ExitLabel *label;
};
#pragma pack(pop)

struct EarlyExitNest {
    char pad_0[0xac];
    tagLOOP *owner;                                 // 0xac
};

static __forceinline unsigned char KindOf(Tuple *t)
{
    __assume(t != 0);
    return t->kind;
}

// The nearest entry tuple (kind 0x19) at p or before it.
static __forceinline Tuple *EntryBefore(Tuple *p)
{
    while (p) {
        unsigned char kind = p->kind;
        if (kind == 0x19)
            return p;
        p = p->prev;
    }
    return p;
}

// @ 0x10173b10 forced 0,2,3,8,1,4,5,6,7; counts entry=1000 bi@1.0=0:0:0 fill; speed off
int __fastcall LurEarlyExit(tagLOOP *loop, Tuple *t)
{
    Tuple *p = EntryBefore(((tagSYMBOL *)t->src->sym)->label->tuple);
    if (!p || KindOf(p) != 0x19)
        assert((const unsigned short *)L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\lur.c", 0x2378);
    return ((EarlyExitNest *)p->field_28)->owner != loop;
}
