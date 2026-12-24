// Assign an existing or recycled points-at slot to a temporary.
struct tagSYMBOL;
struct tagBV;
struct tagPAS;
struct tagSYM {
    unsigned type;
    tagSYMBOL *symbol;
    char pad_8[4];
    tagSYM *base;
};
class ValidateNoWorkerWrite;
template<class T, class V> class AccessControlled { public: T value; };
extern AccessControlled<int, ValidateNoWorkerWrite> FWvmSafe;
struct ThreadState {
    char pad_0[0xdcf4];
    int enabled;
    char pad_dcf8[0xebf0 - 0xdcf8];
    tagPAS **sets;
    tagBV **bits;
    char pad_ebf8[0x50];
    unsigned limit;
    char pad_ec4c[4];
    unsigned count;
    char pad_ec54[0x50];
    unsigned firstSet;
    unsigned firstBit;
    unsigned nextSet;
    unsigned nextBit;
};
extern __declspec(thread) ThreadState tls_0;

enum tagMEMPOOL { Pool1 = 1 };
int __fastcall ItfIsMemberOfPas(tagSYM *, unsigned);
tagPAS *__fastcall AddToPas(tagPAS *, tagSYM *, int);
tagBV *__fastcall FbvCreate(tagMEMPOOL, unsigned long);
void __fastcall FbvSetBit(tagBV *, unsigned long);
unsigned __fastcall SSSetPASIndex(tagSYMBOL *, unsigned);

// @ 0x10103220 open 93% regalloc: padding, and the first set stays in eax beside its copy in edi; with frame align pad and copyprop L7#2 off all that differs besides block order is the second read of firstSet, which the original does after the loop and this inside it. Read after the loop (do-while, assumes, inlined helper, counts), both copies share edi
void __fastcall ItfAddPasForTmpVar(tagSYM *temp)
{
    tagSYM *base = temp->base;
    tagSYMBOL *symbol = base->symbol;
    if (tls_0.enabled && !FWvmSafe.value) {
        unsigned first = tls_0.firstSet;
        unsigned limit = tls_0.limit;
        for (unsigned set = first; set < limit; ++set) {
            if (ItfIsMemberOfPas(base, set)) {
                SSSetPASIndex(symbol, set);
                return;
            }
            first = tls_0.firstSet;
        }
        if (tls_0.nextSet >= limit) {
            tls_0.nextSet = first;
            tls_0.nextBit = tls_0.firstBit;
        }
        unsigned pas = tls_0.nextSet++;
        unsigned bit = tls_0.nextBit++;
        tls_0.sets[pas] = AddToPas(tls_0.sets[pas], base, 0);
        if (!tls_0.bits[pas])
            tls_0.bits[pas] = FbvCreate(Pool1, tls_0.count);
        FbvSetBit(tls_0.bits[pas], bit);
        SSSetPASIndex(symbol, pas);
    } else {
        SSSetPASIndex(symbol, 1);
    }
}
