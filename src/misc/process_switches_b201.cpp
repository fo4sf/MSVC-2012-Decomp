// build: ltcg /GS /Oi /Zc:wchar_t-
// The compiler's own command line: sets every switch to its default, reads the words, and turns what they said into the
// options of the module (MainMod).
#include <stdlib.h>
#include <string.h>

template <class T, class Validate> class AccessControlled {
public:
    T value;
    operator T() const { return value; }
    T operator->() const { return value; }
    AccessControlled &operator=(T newValue) { value = newValue; return *this; }
};
class ValidateNoWorkerWrite;
typedef AccessControlled<int, ValidateNoWorkerWrite> Switch;
typedef AccessControlled<unsigned, ValidateNoWorkerWrite> NumberSwitch;
typedef AccessControlled<unsigned short *, ValidateNoWorkerWrite> NameSwitch;

enum tagCPUIDENUM {};
class ArchExtensionSupport {
public:
    unsigned char field_0;
    int field_4;
    int field_8;
    void SetArchSupport(tagCPUIDENUM, unsigned);
};

struct tagMOD {
    int field_0;
    unsigned short *sourceName;                     // 4
    unsigned short *objectName;                     // 8
    char field_c[0x2d4 - 0xc];
    unsigned short *listingName;                    // 0x2d4
    char field_2d8[0x330 - 0x2d8];
    int field_330;
    int field_334;
    int field_338;
    char field_33c[0x34c - 0x33c];
    int field_34c;
    int field_350;
    int field_354;
    int field_358;
    unsigned short field_35c;
    ArchExtensionSupport arch;                      // 0x360
    char field_36c[0x388 - 0x36c];
    unsigned field_388_0 : 3;
    unsigned field_388_3 : 1;
    unsigned externalNameLength;                    // 0x38c
    int field_390;
    unsigned flag394_0 : 1;                         // 0x394
    unsigned listing : 1;
    unsigned listCode : 1;                          // the letters c, b, s and u of the listing switch
    unsigned listB : 1;
    unsigned listSource : 1;
    unsigned flag394_5 : 1;
    unsigned listU : 1;
    unsigned flag394_7 : 3;
    unsigned flag394_10 : 1;
    unsigned flag394_11 : 1;
    unsigned flag394_12 : 1;
    unsigned onlySynchronousEh : 1;
    unsigned asynchronousEh : 1;
    unsigned codeInComdat : 1;
    unsigned flag394_16 : 1;
    unsigned flag394_17 : 1;
    unsigned librarySearch : 1;
    unsigned probes : 3;
    unsigned codeBasedStrings : 1;
    unsigned newDebugInfo : 1;
    unsigned flag394_24 : 1;
    unsigned flag394_25 : 1;
    unsigned flag394_26 : 1;
    unsigned homeParams : 1;
    unsigned flag394_28 : 1;
    unsigned epilogUnwind : 1;
    unsigned flag394_30 : 1;
    unsigned flag394_31 : 1;
    unsigned flag398_0 : 1;                         // 0x398
    unsigned flag398_1 : 1;
    unsigned flag398_2 : 1;
    unsigned targetWinRt : 1;
    unsigned flag398_4 : 1;
    unsigned flag398_5 : 1;
    unsigned flag398_6 : 1;
    unsigned flag398_7 : 1;
    unsigned flag398_8 : 1;
    unsigned flag398_9 : 1;
    unsigned flag398_10 : 1;
    unsigned flag398_11 : 1;
    unsigned flag398_12 : 1;
    unsigned flag398_13 : 1;
    unsigned flag398_14 : 1;
    unsigned flag398_15 : 1;
    unsigned flag398_16 : 4;
    unsigned flag398_20 : 1;
    unsigned flag398_21 : 1;
    unsigned flag398_22 : 1;
    unsigned flag398_23 : 4;
    unsigned bgiChecks : 4;
    unsigned noNativeMetadata : 1;
    char field_39c[0x3b0 - 0x39c];
};
tagMOD MainMod;                                     // defined here, so that the link gives it its full size
extern AccessControlled<tagMOD *, ValidateNoWorkerWrite> LtcgModule;

extern Switch Synchronous_EH, ASynchronous_EH, CodeInComdat, BGIChecks, LibSrchFlg, CodeBasedStrings,
    ForceVC6Debug, EpilogUnwind, TypedIL, LibLd, LibL, LibTd, LibT, LibDd, LibD, TargetWinRT, NoNativeMetadata,
    FPogoKmode, PogoNoMDSThunks, PogoDisableCompletely, HaveOpenMP, PogoMasterFlag, PogoIncrementalAllowed,
    FPogoOverride, BGIEnabled, FHomeParams, Ltcg, UserProbe_Flag, FWvmSafe;
extern NumberSwitch ExtNamLen;
extern NameSwitch MnUnmRatioFileName, CluiPath, Basename, Obj_name, PDBName, PogoFilename, DiagnosticMutexHandleName;
// Switches without a public name.
extern int g_103e8070, g_103e8074, g_103e8078, g_103e807c, g_103e8080, g_103e8084, g_103e8088, g_103e808c,
    g_103e8090, g_103e8094, g_103e8098, g_103e809c, g_103e80a0, g_103e80a4, g_103e80a8, g_103e80ac, g_103e80b0,
    g_103e80b4, g_103e80b8, g_103e80bc, g_103e80c0, g_103e80c4, g_103e80c8, g_103e80d0, g_103e80d4, g_103e80d8,
    g_103e80dc, g_103e80e0, g_103e80e4, g_103e80e8, g_103e80f8, g_103e80fc, g_103e8120, g_103e8124, g_103e8128,
    g_103e812c, g_103e8130, g_103e8134, g_103e8148, g_103e814c, g_103e8150, g_103e8154;
extern int g_103e801c, g_103e8030, g_103e8034;      // a precompiled header, program database or winmd map is given
extern unsigned short *g_103e80f4;                  // the listing file, and the letters that say what goes into it
extern unsigned short *g_103e80f0;
extern unsigned short *g_103e80ec;                  // the source file
extern unsigned short *g_103e803c, *g_103e8044, *g_103e8040, *g_103e8038;   // the profile, one name for each use of it
struct LIST { void *head; };
extern LIST CIl_List;

struct ucmdtab;
extern const ucmdtab g_102f9928[];
unsigned short *__cdecl nextword();
void MscProcessPchMap();
void MscProcessPdbMap();
void MscProcessWinmdMap();
char *getmem(unsigned pool, unsigned size);
__declspec(noreturn) void __cdecl fatal(int, ...);
// Stand-ins for callees that live elsewhere: the link sees which of their arguments nobody reads, and passes the first
// ones in registers.
extern unsigned short *g_103f9894;
__declspec(noinline) int crack_cmd(const ucmdtab *, unsigned short *word, unsigned short *(__cdecl *)(), int)
{
    g_103f9894 = word;
    return word != 0;
}
extern unsigned short *g_102fa364;
template <>
__declspec(noinline) errno_t __cdecl wcsncpy_s<0x400>(unsigned short (&to)[0x400], const unsigned short *, size_t)
{
    return wcsncpy_s(to, 0x400, g_102fa364, (size_t)-1);
}
__declspec(noinline) void check_filename(unsigned short *name, unsigned)
{
    if (wcspbrk(name, 0))
        fatal(0x51, name, 0x104);
}
__declspec(noinline) void ArchExtensionSupport::SetArchSupport(tagCPUIDENUM cpu, unsigned)
{
    field_4 = cpu;
}
extern int g_103f9890;
__declspec(noinline) void __cdecl SetDiagnosticMutex(unsigned short *name)
{
    g_103f9890 = name != 0;
}

// @ 0x100f8ea0 open 62% schedule: with frame align pad+callee and the original block order forced, what is left is the early sete for flag398_15, one add esp and the registers of the last flags
void MscProcessSwitches()
{
    // The text of an unknown switch. As an array of int its first element is cleared with the shared zero, as in the
    // original; as an array of unsigned short it takes a zero of its own.
    unsigned unknownWords[0x200] = { 0 };
    unsigned short (&unknown)[0x400] = (unsigned short (&)[0x400])unknownWords;
    memset(&MainMod, 0, sizeof MainMod);
    g_103e80bc = -1;
    g_103e80fc = 0;
    g_103e80f8 = 0;
    g_103e80f0 = 0;
    g_103e80f4 = 0;
    g_103e80e0 = 0;
    g_103e80e4 = 0;
    g_103e80e8 = 1;
    g_103e814c = 0;
    g_103e80c8 = 0;
    Synchronous_EH = 0;
    ASynchronous_EH = 0;
    CodeInComdat = 0;
    g_103e8150 = 3;
    g_103e80d0 = 0;
    g_103e80d4 = 0;
    BGIChecks = 0;
    g_103e8070 = 0;
    g_103e8074 = 0;
    g_103e8078 = 0;
    g_103e8154 = 0;
    g_103e807c = 0;
    g_103e8080 = 0;
    g_103e8084 = 0;
    LibSrchFlg = 1;
    g_103e80dc = 0;
    g_103e80d8 = 0;
    CodeBasedStrings = 0;
    ExtNamLen = 0x101e;
    ForceVC6Debug = 0;
    g_103e80b0 = 6;
    EpilogUnwind = 0;
    g_103e8088 = 0;
    g_103e808c = 0;
    g_103e8090 = 0;
    g_103e8094 = 0;
    g_103e8098 = 0;
    g_103e809c = 0;
    g_103e80a0 = 0;
    g_103e80a4 = 1;
    g_103e80b8 = 1;
    MnUnmRatioFileName = 0;
    CluiPath = 0;
    g_103e8120 = 0;
    g_103e8124 = 0;
    g_103e8128 = 0;
    g_103e812c = 0;
    g_103e80a8 = 1;
    g_103e8130 = 0;
    g_103e8134 = 0;
    TypedIL = 0;
    g_103e8148 = 0;
    LibLd = 0;
    LibL = 0;
    LibTd = 0;
    LibT = 0;
    LibDd = 0;
    LibD = 0;
    TargetWinRT = 0;
    NoNativeMetadata = 0;

    int result;
    do {
        result = crack_cmd(g_102f9928, nextword(), nextword, 0);
        if (!result)
            break;
        if (result == 6)
            wcsncpy_s(unknown, g_102fa364, (size_t)-1);
        if (g_103e801c)
            MscProcessPchMap();
        if (g_103e8030)
            MscProcessPdbMap();
        if (g_103e8034)
            MscProcessWinmdMap();
    } while (result);
    if (unknown[0])
        fatal(7, unknown, L"p2");
    if (ExtNamLen > 0x101e)
        ExtNamLen = 0x101e;

    check_filename(Basename, 0x104);
    check_filename(Obj_name, 0x104);
    check_filename(g_103e80f4, 0x104);
    if (g_103e80ec) {
        unsigned short *name = g_103e80ec;
        g_103e80ec = (unsigned short *)getmem(5, 0x208);
        _wfullpath(g_103e80ec, name, 0x104);
    }
    check_filename(g_103e80ec, 0x104);
    check_filename(PDBName, 0x104);

    if (g_103e8134)
        g_103e8130 = 0;
    PogoNoMDSThunks = PogoNoMDSThunks | FPogoKmode;
    if (!PogoDisableCompletely) {
        if (g_103e803c) {
            PogoFilename = g_103e803c;
            PogoMasterFlag = 2;
        } else if (g_103e8044) {
            PogoFilename = g_103e8044;
            PogoMasterFlag = 2;
            PogoIncrementalAllowed = 1;
        } else if (g_103e8040) {
            PogoFilename = g_103e8040;
            FPogoOverride = 1;
        } else if (g_103e8038) {
            PogoFilename = g_103e8038;
            PogoMasterFlag = 1;
        }
        check_filename(PogoFilename, 0x104);
        if (HaveOpenMP && PogoMasterFlag)
            fatal(0x136);
    }
    if (CIl_List.head)
        Ltcg = 1;

    MainMod.listing = g_103e80f8;
    MainMod.listingName = g_103e80f4;
    MainMod.flag394_5 = g_103e80fc;
    MainMod.flag394_7 = g_103e80e8;
    MainMod.flag394_10 = g_103e80e4;
    MainMod.flag398_6 = g_103e814c;
    MainMod.flag394_11 = g_103e80e0;
    MainMod.flag394_12 = g_103e80c8;
    MainMod.onlySynchronousEh = Synchronous_EH && !ASynchronous_EH;
    MainMod.asynchronousEh = ASynchronous_EH;
    MainMod.codeInComdat = CodeInComdat;
    MainMod.flag394_16 = g_103e80d0;
    MainMod.flag394_17 = g_103e80d4;
    MainMod.bgiChecks = BGIChecks;
    BGIEnabled = BGIEnabled || BGIChecks;
    MainMod.librarySearch = LibSrchFlg;
    MainMod.objectName = Obj_name;
    MainMod.sourceName = g_103e80ec;
    MainMod.codeBasedStrings = CodeBasedStrings;
    MainMod.externalNameLength = ExtNamLen;
    MainMod.newDebugInfo = !ForceVC6Debug;
    if (PogoMasterFlag)
        g_103e80bc = 2;
    MainMod.field_34c = g_103e80bc;
    MainMod.field_350 = g_103e80c0;
    MainMod.field_354 = TypedIL;
    if (g_103e80b0 == 7)
        MainMod.arch.SetArchSupport((tagCPUIDENUM)7, 0);
    else if (g_103e80b0 == 5)
        MainMod.arch.SetArchSupport((tagCPUIDENUM)5, 0);
    else
        MainMod.arch.SetArchSupport((tagCPUIDENUM)4, 0);

    MainMod.flag394_30 = g_103e8088;
    MainMod.flag398_16 = g_103e8090;
    MainMod.flag398_20 = g_103e8094;
    MainMod.flag398_21 = g_103e8098;
    MainMod.flag398_22 = g_103e809c;
    MainMod.flag398_23 = g_103e80a0;
    MainMod.flag398_15 = !g_103e808c;
    if (LtcgModule) {
        if (!LtcgModule->flag398_15)
            MainMod.flag398_15 = 0;
        if (LtcgModule->flag398_20)
            MainMod.flag398_20 = 1;
        if (LtcgModule->flag398_21)
            MainMod.flag398_21 = 1;
        if (LtcgModule->flag398_16 > 0)
            MainMod.flag398_16 = LtcgModule->flag398_16;
        if (LtcgModule->flag398_23 > 0)
            MainMod.flag398_23 = LtcgModule->flag398_23;
    }
    MainMod.flag398_7 = g_103e8070;
    MainMod.flag398_8 = g_103e8074;
    MainMod.flag398_9 = g_103e8078;
    MainMod.flag398_10 = g_103e807c;
    MainMod.flag398_11 = g_103e8080;
    MainMod.flag398_12 = g_103e8084;
    MainMod.flag398_13 = g_103e80a4;
    MainMod.flag398_14 = g_103e8154;
    MainMod.flag394_25 = g_103e80a8;
    MainMod.flag394_26 = g_103e80ac;
    MainMod.field_35c = g_103e8150;
    MainMod.homeParams = FHomeParams;
    MainMod.flag394_28 = g_103e80b4;
    MainMod.epilogUnwind = EpilogUnwind;
    MainMod.flag394_31 = g_103e80b8;
    MainMod.targetWinRt = TargetWinRT;
    MainMod.noNativeMetadata = NoNativeMetadata;

    if (g_103e80c4) {
        MainMod.listingName = 0;
    } else {
        if (LtcgModule && LtcgModule->listing) {
            MainMod.listing = LtcgModule->listing;
            MainMod.listCode = LtcgModule->listCode;
            MainMod.listSource = LtcgModule->listSource;
            MainMod.listB = LtcgModule->listB;
            MainMod.listU = LtcgModule->listU;
        } else if (g_103e80f0) {
            MainMod.listing = 1;
            if (wcspbrk(g_103e80f0, L"cC"))
                MainMod.listCode = 1;
            if (wcspbrk(g_103e80f0, L"sS"))
                MainMod.listSource = 1;
            if (wcspbrk(g_103e80f0, L"bB"))
                MainMod.listB = 1;
            if (wcspbrk(g_103e80f0, L"uU"))
                MainMod.listU = 1;
        }
        if (MainMod.listingName) {
            MainMod.listing = 1;
        } else if (MainMod.listing) {
            if (MainMod.sourceName) {
                unsigned short name[0x100];
                unsigned short path[0x104];
                _wsplitpath_s(MainMod.sourceName, 0, 0, 0, 0, name, 0x100, 0, 0);
                wcscpy_s(path, 0x104, name);
                wcscat_s(path, 0x104, MainMod.listCode ? L".cod" : L".asm");
                MainMod.listingName = _wcsdup(path);
            }
        }
        MainMod.flag394_0 = MainMod.listing | MainMod.listCode;
    }

    MainMod.probes = g_103e80d8 | g_103e80dc << 1 | MainMod.flag398_11 << 2;
    if (MainMod.probes)
        UserProbe_Flag = 1;
    MainMod.field_388_3 = !g_103e8128;
    if (g_103e8128) {
        FWvmSafe = 1;
        g_103e8120 = 1;
    }
    MainMod.flag398_0 = g_103e8120;
    MainMod.flag398_1 = g_103e8124;
    MainMod.flag398_2 = g_103e812c;
    MainMod.field_330 = 0;
    MainMod.field_334 = 0;
    MainMod.field_338 = 0;
    MainMod.flag398_4 = g_103e8130;
    MainMod.flag398_5 = g_103e8148;
    SetDiagnosticMutex(Ltcg ? 0 : (unsigned short *)DiagnosticMutexHandleName);
}
