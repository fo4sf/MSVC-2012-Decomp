// @ 0x1012e2e0 forced 0,1,2,4,6,7,8,20,21,22,23,24,25,26,3,5,9,10,11,12,13,14,15,17,18,19,16; frame align pad
// build: /GS
// ltcg.obj: CilWriteFlags - writes the .cil$fg section of the IL object: the number of command line arguments that go
// into it, then each of them. CilCheckFlag sorts them: 0 is written, 1 is written with the full path of the argument
// after it, 2 is left out, and so are the two arguments of the rest.
#include <string.h>
#pragma intrinsic(strlen)

unsigned long __fastcall newkey();
#pragma pack(push, 1)
struct tagSYMBOL {
    char pad_0[0x43];
    int field_43;
};
#pragma pack(pop)

tagSYMBOL *__fastcall newseg(const char *name, char *type, unsigned long key, int align, int flags);
tagSYMBOL *__fastcall seginit(tagSYMBOL *seg);
void __fastcall coff_setsection(tagSYMBOL *seg);
enum tagCILCHECK {
    CILCHECK_WRITE,
    CILCHECK_WRITE_PATH,
    CILCHECK_SKIP,
    CILCHECK_SKIP_TWO
};
tagCILCHECK __fastcall CilCheckFlag(unsigned index, char **argv);
void __cdecl CoffWriteLong(unsigned long value);
void __fastcall IfilePutNbytes(const char *data, unsigned size, int checksum);

extern "C" __declspec(dllimport) char *__cdecl _fullpath(char *absPath, const char *relPath, size_t maxLength);

static __forceinline void PutString(const char *s)
{
    IfilePutNbytes(s, strlen(s) + 1, 0);
}

void __fastcall CilWriteFlags(unsigned argc, char **argv)
{
    unsigned long key = newkey();
    tagSYMBOL *seg = newseg(".cil$fg", "ILFILE", key, 4, 1);
    seginit(seg);
    seg->field_43 = 1;
    coff_setsection(seg);

    int count = 0;
    for (unsigned i = 1; i < argc; ) {
        tagCILCHECK c = CilCheckFlag(i, argv);
        if (c <= CILCHECK_WRITE_PATH) {
            count++;
            i++;
        } else if (c == CILCHECK_SKIP) {
            i++;
        } else {
            i += 2;
        }
    }
    CoffWriteLong(count);

    for (unsigned i = 1; i < argc; ) {
        switch (CilCheckFlag(i, argv)) {
        case CILCHECK_WRITE:
            PutString(argv[i]);
            i++;
            break;
        case CILCHECK_WRITE_PATH:
            PutString(argv[i]);
            i++;
            if (i != argc) {
                char full[0x104];
                char *p = _fullpath(full, argv[i], 0x104);
                if (p == 0)
                    p = argv[i];
                PutString(p);
                i++;
            }
            break;
        case CILCHECK_SKIP:
            i++;
            break;
        default:
            i += 2;
        }
    }
}
