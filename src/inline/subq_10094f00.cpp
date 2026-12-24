// Reads the body of a candidate for inlining and prepares it for its place in the caller.
#pragma pack(push, 1)
struct tagTYPE {
    char pad_00[0xb7];
    unsigned flags_b7;
};
#pragma pack(pop)

struct tagMODULE {
    char pad_00[4];
    void *field_4;
    char pad_08[0x38e];
    unsigned char flags_396;
};

struct tagSYMBOL {
    char pad_00[0x08];
    tagMODULE *module;          // 0x08
    char pad_0c[0x4c];
    tagTYPE *type;              // 0x58
    unsigned flags_5c;
    unsigned short size;        // 0x60
};

class Tuple {
public:
    char pad_00[0x20];
    unsigned short line;        // 0x20
};

struct tagFUNC {
    char pad_00[0x48];
    int first_line;             // 0x48
    char pad_4c[0x98];
    unsigned flags_e4;
};

struct tagCANDIDATES {
    tagCANDIDATES *next;
    Tuple *call;                // 0x04
    char pad_08[0x14];
    unsigned flags;             // 0x1c
};

struct tagWVMFUNCFLAGSSTATE {
    int field_0[9];
};

extern __declspec(thread) tagMODULE *tls_850;
extern __declspec(thread) void *tls_854;
extern __declspec(thread) unsigned tls_dcb0;
extern __declspec(thread) unsigned tls_dcbc;
extern __declspec(thread) unsigned tls_dd08;
extern __declspec(thread) unsigned tls_eadc;
extern __declspec(thread) tagMODULE *tls_ebbc;
extern __declspec(thread) int tls_1073c;
extern __declspec(thread) int tls_107f0;
extern __declspec(thread) int tls_123f4;
extern __declspec(thread) int tls_123f8;
extern __declspec(thread) int tls_123fc;
extern __declspec(thread) int tls_12404;
extern __declspec(thread) int tls_12408;
extern __declspec(thread) int tls_1240c;
extern __declspec(thread) int tls_12414;
extern __declspec(thread) int tls_12418;
extern __declspec(thread) int tls_12410;

class ValidateNoWorkerWrite;
template <class T, class V> class AccessControlled { public: T value; };
extern AccessControlled<int, ValidateNoWorkerWrite> Ltcg;

tagSYMBOL *__fastcall GetCandidateEntry(Tuple *);
void __fastcall WvmInitFuncFlags(tagSYMBOL *);
tagFUNC *__fastcall RdrReadProc(tagSYMBOL *);
bool __fastcall SSGetEEAlwaysPartialInline(tagSYMBOL *);
int __fastcall PrepareInlinee(tagFUNC *, tagFUNC *, tagCANDIDATES *, long *, int, int, int, int);
void __fastcall WvmAddFuncFlagState(tagWVMFUNCFLAGSSTATE *);
void __fastcall RemoveBESyms(tagFUNC *, int);
void __fastcall GSOpt(tagFUNC *, int);

// @ 0x10094f00 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,23,13,14,15,16,17,18,19,20,21,22,25,26,24,27,28,30,29/31,32; counts entry=9361 fill L9=0/9361 L15#2=1/9360 L15#3=9356/4 L40=217/9144 L42#2=1/9360 L42#3=9356/4 L44#1=0/9361 L44#2=9352/9 L50=0/9361 L52=0/9361 L53=7380/1981 L57=1/9360 L61#1=1/0 L61#2=0/0 L67=0/1 @9=0 @10=9361 @37=0 @38=9361 @65=8726 @66=635; speed off; prio t574 last
tagFUNC *__fastcall GetInlinee(tagCANDIDATES *cand, tagFUNC *f, long *budget, int depth, int p8, int flags,
                               int placeFlag)
{
    tagMODULE *savedModule = tls_850;
    Tuple *call = cand->call;
    tagSYMBOL *symbol = GetCandidateEntry(call);
    int first = 0;
    unsigned savedSpeed = 0;
    tagWVMFUNCFLAGSSTATE state;

    if (!tls_ebbc) {
        tls_ebbc = tls_850;
        first = 1;
    }
    tls_850 = symbol->module;
    tls_854 = tls_850->field_4;
    if (tls_1073c == 0 && ((cand->flags & 0x10) || SSGetEEAlwaysPartialInline(symbol))) {
        savedSpeed = tls_dd08;
        tls_dd08 = symbol->type->flags_b7 & 0x800000;
    }
    int saved0 = tls_123f4;
    state.field_0[0] = saved0;
    int saved1 = tls_123f8;
    state.field_0[1] = saved1;
    int saved2 = tls_123fc;
    state.field_0[2] = saved2;
    int saved3 = tls_12404;
    state.field_0[3] = saved3;
    int saved4 = tls_12408;
    state.field_0[4] = saved4;
    int saved5 = tls_1240c;
    state.field_0[5] = saved5;
    int saved6 = tls_12414;
    state.field_0[6] = saved6;
    int saved7 = tls_12418;
    state.field_0[7] = saved7;
    int saved8 = tls_12410;
    state.field_0[8] = saved8;
    WvmInitFuncFlags(symbol);
    tagFUNC *inlinee = RdrReadProc(symbol);
    tls_dcbc = call->line;
    if (call->line)
        tls_dcb0 = call->line + f->first_line;
    if (tls_1073c == 0 && ((cand->flags & 0x10) || SSGetEEAlwaysPartialInline(symbol)))
        tls_dd08 = savedSpeed;
    if ((symbol->module->flags_396 & 1) && (inlinee->flags_e4 & 2))
        GSOpt(inlinee, 1);
    if (Ltcg.value) {
        tls_850 = savedModule;
        tls_854 = savedModule->field_4;
    }
    if (first)
        tls_ebbc = 0;
    if (!(symbol->flags_5c & 0x2000)) {
        if (symbol->size > 40)
            *budget -= symbol->size;
        tls_eadc += symbol->size;
    }
    if (PrepareInlinee(inlinee, f, cand, budget, depth, p8, flags, placeFlag)) {
        WvmAddFuncFlagState(&state);
        return inlinee;
    }
    if (SSGetEEAlwaysPartialInline(symbol) && !(cand->flags & 0x10)) {
        cand->flags |= 0x10;
        PrepareInlinee(inlinee, f, cand, budget, depth, p8, flags, placeFlag);
        return inlinee;
    }
    RemoveBESyms(inlinee, depth);
    if (tls_1073c == 2)
        tls_107f0 = 0;
    tls_123f4 = saved0;
    tls_123f8 = saved1;
    tls_123fc = saved2;
    tls_12404 = saved3;
    tls_12408 = saved4;
    tls_1240c = saved5;
    tls_12414 = saved6;
    tls_12418 = saved7;
    tls_12410 = saved8;
    return 0;
}
