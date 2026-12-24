// MscDeleteUnrefSsr: when linking with /LTCG and /OPT:REF, frees a symbol that nothing refers to (other than __fltused);
// returns whether it did. From misc.obj; the shape is the 2005 source's.
#include <string.h>

class ValidateNoWorkerWrite {};
template<class T, class V> class AccessControlled { public: T value; };

#pragma pack(push, 1)
struct tagSYMBOL {
    tagSYMBOL *next;          // 0x00
    char *name;               // 0x04
    char field_08[0x18];
    unsigned flags;           // 0x20
    char field_24[0x20];
    unsigned char field_44;   // 0x44
    char field_45[0x18];
    unsigned short field_5d;  // 0x5d
};
#pragma pack(pop)

struct ModuleState {
    char field_0[0x398];
    unsigned char flags_398;  // 0x398
};

extern __declspec(thread) ModuleState *tls_850;
extern AccessControlled<int, ValidateNoWorkerWrite> Ltcg, OptRef, BGIEnabled;
int SsrFree(tagSYMBOL *);

// the __assume makes the compiler read the field at each use (docs/codegen.md, "Reading fields")
static __forceinline unsigned FlagsOf(tagSYMBOL *s) { __assume(s != 0); return s->flags; }

// @ 0x10064dc0 forced 0,11,1,2,3,4,6,8,9,10/5,7; shrinkwrap off
unsigned char __fastcall MscDeleteUnrefSsr(tagSYMBOL *ssr)
{
    if (!Ltcg.value || !OptRef.value || ssr->field_5d != 0 || (FlagsOf(ssr) & 0x2000))
        return 0;
    if (BGIEnabled.value && !tls_850)
        return 0;
    if ((tls_850->flags_398 & 2) && (FlagsOf(ssr) & 0x2000000))
        return 0;
    if (!(ssr->field_44 & 1) && memcmp(ssr->name, "__fltused", 10) != 0)
        return SsrFree(ssr);
    return 0;
}
