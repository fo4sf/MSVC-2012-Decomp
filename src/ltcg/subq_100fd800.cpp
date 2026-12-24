// LtcgMapFile (ltcg.obj): maps a part of a file, or finds the mapping that was made before.
// build: /Zc:wchar_t-
#include <string.h>
#pragma intrinsic(wcscmp)

struct tagFILEMAPLIST {
    tagFILEMAPLIST *next;       // 0x00
    tagFILEMAPLIST *prev;       // 0x04
    wchar_t *name;              // 0x08
    unsigned long length;       // 0x0c
    unsigned long offset;       // 0x10
    void *view;                 // 0x14
    unsigned size;              // 0x18
    int id : 24;                // 0x1c
    unsigned isPch : 1;
};
class rwlock;
extern rwlock *global_symtab_lock;
template <class T, rwlock *&Lock>
class LockedAccess {
public:
    T ptr;
};
extern LockedAccess<tagFILEMAPLIST *, global_symtab_lock> FileMapList, FileMapListEnd;

// What the thread compiles.
struct ModuleState {
    char field_0[0x230];
    void *view;                 // 0x230
    char field_234[0x250 - 0x234];
    int fileId;                 // 0x250
    tagFILEMAPLIST *file;       // 0x254
};
extern __declspec(thread) ModuleState *tls_850;
struct ThreadState {
    char field_0[0x848];
    ModuleState *module;        // 0x850 of the thread's block
};
extern __declspec(thread) ThreadState tls_8;
extern int g_103e7fac;          // the number of the next mapped file

char *FMapFile(wchar_t *name, unsigned *size, unsigned length, unsigned offset);
void LtcgCachePolicy(unsigned, int);
void *p2malloc(unsigned);
wchar_t *p2wcsdup(const wchar_t *);
void LtcgPromoteFile(tagFILEMAPLIST *);
void LtcgAddToMappedILByteCount(unsigned);

static __forceinline int NextId()
{
    return g_103e7fac++;
}

// @ 0x100fd800 forced 0,1,2,3,4,5,6,8,11,12,7,20,22,24,25,26,27,28,29,31,32,33,34,30/9,10,13,14,15,16,17,18,19,21,23; frame align on
void *__fastcall LtcgMapFile(wchar_t *name, unsigned long length, unsigned long offset, unsigned int *sizeOut, int isPch)
{
    unsigned size;
    for (tagFILEMAPLIST *f = FileMapList.ptr; f; f = f->next) {
        if (!wcscmp(f->name, name) && offset == f->offset && length == f->length) {
            LtcgPromoteFile(f);
            *sizeOut = f->size;
            if (!isPch) {
                ThreadState *state = &tls_8;
                __assume(state != 0);
                state->module->file = f;
            }
            if (!f->view) {
                LtcgCachePolicy(f->size, 1);
                void *view = FMapFile(name, &size, length, offset);
                unsigned bytes = size;
                f->view = view;
                LtcgAddToMappedILByteCount(bytes);
                f->id = NextId();
            }
            if (!isPch) {
                tls_850->fileId = f->id;
                tls_850->view = f->view;
            }
            return f->view;
        }
    }
    if (offset)
        LtcgCachePolicy(offset, 1);
    void *view = FMapFile(name, &size, length, offset);
    if (!view) {
        *sizeOut = 0;
        return 0;
    }
    unsigned bytes = size;
    if (!offset)
        LtcgCachePolicy(bytes, 1);
    tagFILEMAPLIST *f = (tagFILEMAPLIST *)p2malloc(sizeof(tagFILEMAPLIST));
    f->name = p2wcsdup(name);
    f->view = view;
    if (!isPch) {
        f->id = NextId();
        tls_850->fileId = f->id;
        tls_850->view = f->view;
    }
    f->length = length;
    f->size = bytes;
    f->offset = offset;
    f->next = FileMapList.ptr;
    f->prev = 0;
    FileMapList.ptr = f;
    if (f->next)
        f->next->prev = f;
    else
        FileMapListEnd.ptr = f;
    f->isPch = isPch;
    *sizeOut = bytes;
    LtcgAddToMappedILByteCount(bytes);
    if (!isPch)
        tls_850->file = f;
    return view;
}
