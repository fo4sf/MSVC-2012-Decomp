// build: ltcg
// gz.obj: emit the frame-descriptor table of a function (its variables for the run-time stack checks) before the
// function's exit tuple.
struct tagSYM;
struct tagSYMBOL;
struct tagSYMTAB { int field_0; };
extern "C" unsigned __cdecl strlen(const char *);
#pragma intrinsic(strlen)
extern "C" __declspec(dllimport) int __cdecl sprintf_s(char *, unsigned, const char *, ...);

enum tagMEMPOOL { POOL_FUNCTION, POOL_MODULE = 4 };
enum INIT_TYPE { INIT_HEAD, INIT_INTEGER, INIT_SYMBOLIC };
enum PutSymFlags { PUT_NONE };

class ValidateNoWorkerWrite;
template<class T, class V> class AccessControlled {
public:
    T value;
    __forceinline operator T() const { return value; }
};
class SymbolEmission {
public:
    static AccessControlled<bool, ValidateNoWorkerWrite> DeferSymbolEmission;
    static void AssociateInitSymbol(tagSYMBOL *);
};

struct tagSYMBOL {
    int field_0;
    char *name;                                     // 0x04
    int field_8;
    int field_c;                                    // 0x0c
    char field_10[0x18 - 0x10];
    int frameOffset;                                // 0x18
    int size;                                       // 0x1c
    char field_20[0x28 - 0x20];
    int index;                                      // 0x28
    char field_2c[0x36 - 0x2c];
    unsigned char field_36_low : 5;                 // 0x36
    unsigned char isEmitted : 1;
    unsigned char field_36_high : 2;
};
struct tagSYM {
    int field_0;
    tagSYMBOL *symbol;                              // 0x04
};
class Tuple {
public:
    char field_0[0x24];
    tagSYM *sym;                                    // 0x24
};

struct RTCFRAMEDESC {
    tagSYMBOL *symbol;                              // 0x00
    Tuple *name;                                    // 0x04
    int isUsed;                                     // 0x08
    RTCFRAMEDESC *next;                             // 0x0c
};

struct tagFUNC {
    tagSYMBOL *symbol;                              // 0x00
    char field_4[0x74 - 4];
    int field_74;                                   // 0x74
    char field_78[0xa4 - 0x78];
    int localsOffset;                               // 0xa4
    char field_a8[0xe4 - 0xa8];
    unsigned flags;                                 // 0xe4
    unsigned flags2;                                // 0xe8
};

#pragma pack(push, 1)
struct initil {
    int field_0;
    initil *next;                                   // 0x04
    int kind;                                       // 0x08
    unsigned short size;                            // 0x0c
    union {
        __int64 value;                              // 0x0e
        struct { char field_e[2]; int symbolIndex; };   // 0x10
    };
    int field_16;
    int isInteger;                                  // 0x1a
};
#pragma pack(pop)

struct ThreadState {
    char field_0[0xe0c4];
    RTCFRAMEDESC *frameDescriptors;                 // 0xe0c4
    char field_e0c8[0xe0ec - 0xe0c8];
    int checkAlloca;                                // 0xe0ec
    char field_e0f0[0xf704 - 0xe0f0];
    tagSYMTAB *symtab;                              // 0xf704
    char field_f708[0x113f4 - 0xf708];
    int field_113f4;                                // 0x113f4
};
__declspec(thread) ThreadState tls_0;

extern tagSYMTAB Symtab0;
char *getmem(unsigned, unsigned);
tagSYMBOL *newnametabwithname(char *, tagSYMTAB *, unsigned, long, unsigned short, tagMEMPOOL, int, unsigned long,
                              unsigned char, int, int);
void SsrSegmap(tagSYMBOL *, int);
initil *new_init(INIT_TYPE);
initil *put_init(initil *, tagSYMBOL *);
initil **InitCreateSymbolicSubrec(initil **, tagSYMBOL *, long, char, INIT_TYPE);
int to_be_emitted(tagSYMBOL *, int);
tagSYMBOL *putsym(tagSYMTAB *, tagSYMBOL *, PutSymFlags);
long MdmGetRBPLocalOffset(tagFUNC *, long);
Tuple *RtcMDCheckStackVars(tagFUNC *, Tuple *, tagSYMBOL *);

static __forceinline tagSYMTAB *EmissionSymtab()
{
    return SymbolEmission::DeferSymbolEmission ? &Symtab0 : tls_0.symtab;
}

static __forceinline tagSYMBOL *MakeTable(long size)
{
    bool deferred = SymbolEmission::DeferSymbolEmission;
    tagMEMPOOL pool = deferred ? POOL_MODULE : POOL_FUNCTION;
    return newnametabwithname(0, deferred ? &Symtab0 : tls_0.symtab, 6, size, 4, pool, 4, 0x80, 0, 0, 0);
}

// Appends an integer of 4 bytes to the initialiser, and returns where the next part goes.
static __forceinline initil **AddInteger(initil **link, __int64 value)
{
    *link = new_init(INIT_INTEGER);
    (*link)->isInteger = 1;
    (*link)->size = 4;
    (*link)->kind = 2;
    (*link)->value = value;
    return &(*link)->next;
}

// @ 0x10047490 forced 0,1,36,2,5,6,7,8,11,14,15,16,18,19,20,21,22,23,24,25,27,29,30,31,32,34,35,3,4,9,10,33/12,13,17,26,28; frame align on; conv ?MdmGetRBPLocalOffset@@YIJPAUtagFUNC@@J@Z dead=0,1
Tuple *RtcEmitFrameDescriptor(tagFUNC *func, Tuple *last)
{
    if (func->flags & 0x80000)
        return last;
    int count = 0;
    RTCFRAMEDESC *desc;
    if (tls_0.frameDescriptors == 0 && tls_0.checkAlloca == 0)
        return last;
    for (desc = tls_0.frameDescriptors; desc != 0; desc = desc->next) {
        if (desc->isUsed)
            count++;
    }
    if (count == 0 && tls_0.checkAlloca == 0)
        return last;
    tagSYMBOL *symbol = 0;
    if (count != 0) {
        long offset;
        if ((func->flags2 & 0x4000000) && func->field_74 == tls_0.field_113f4 + 0x258)
            offset = MdmGetRBPLocalOffset(func, 0);
        else
            offset = func->localsOffset;

        tagSYMBOL *table = MakeTable(count << 6);
        unsigned length = strlen(func->symbol->name) + sizeof("$rtcVarDesc");
        char *name = getmem(4, length);
        sprintf_s(name, length, "%s%s", func->symbol->name, "$rtcVarDesc");
        table->name = name;
        table->field_c = 0;
        SsrSegmap(table, 0);
        SymbolEmission::AssociateInitSymbol(table);
        initil *init = new_init(INIT_HEAD);
        init->symbolIndex = table->index;
        initil **link = &init->next;
        for (desc = tls_0.frameDescriptors; desc != 0; desc = desc->next) {
            if (desc->isUsed) {
                unsigned long variableOffset = desc->symbol->frameOffset;
                unsigned long size = desc->symbol->size;
                link = AddInteger(link, (unsigned long)(offset + variableOffset));
                link = AddInteger(link, size);
                link = InitCreateSymbolicSubrec(link, desc->name->sym->symbol, 0, 8, INIT_SYMBOLIC);
            }
        }
        put_init(init, table);
        to_be_emitted(table, table->isEmitted);
        tagSYMBOL *variables = putsym(EmissionSymtab(), table, PUT_NONE);

        table = MakeTable(0x10);
        length = strlen(func->symbol->name) + sizeof("$rtcFrameData");
        name = getmem(4, length);
        sprintf_s(name, length, "%s%s", func->symbol->name, "$rtcFrameData");
        table->name = name;
        table->field_c = 0;
        SsrSegmap(table, 0);
        SymbolEmission::AssociateInitSymbol(table);
        init = new_init(INIT_HEAD);
        init->symbolIndex = table->index;
        link = AddInteger(&init->next, count);
        link = AddInteger(link, 0);
        InitCreateSymbolicSubrec(link, variables, 0, 8, INIT_SYMBOLIC);
        put_init(init, table);
        to_be_emitted(table, table->isEmitted);
        symbol = putsym(EmissionSymtab(), table, PUT_NONE);
    }
    return RtcMDCheckStackVars(func, last, symbol);
}
