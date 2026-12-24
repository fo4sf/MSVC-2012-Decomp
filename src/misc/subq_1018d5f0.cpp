// @ 0x1018d5f0 open 75% regalloc: the original saves edi late (after the test for 0x220, with pop edi before the return value) and keeps the returned object in esi; forced counts, tail merges and layout do not give that
// TupleType MscGetIntrinReturnType(int) from misc.obj.
class TupleType {
public:
    unsigned bits;
    TupleType() : bits(0) { }
    TupleType(const TupleType &t) : bits(t.bits) { }
};
struct tagINTR_INFO {
    __int64 flags;
    TupleType type;
    int field_c;
    int field_10;
    int field_14;
};
struct tagINTR_ARGS {
    short number;
    TupleType ret;
    TupleType args[8];
};
extern const tagINTR_INFO Intrin_attrs[];
extern const tagINTR_ARGS Diff_arg_intrinsics[];
extern TupleType g_103e8170;
extern __declspec(thread) char tls_8[];
extern const unsigned short g_10028858[];
__declspec(noreturn) void __fastcall assert(const unsigned short *file, int line);

TupleType __fastcall MscGetIntrinReturnType(int intrin)
{
    if (intrin != 0x17c)
        {
        char *state = tls_8 + 8;
        __assume(state != 0);
        if (*(int *)(state + 0x123ec) != 0 || intrin == 0x21b || intrin == 0x220)
            return TupleType();
        if ((Intrin_attrs[intrin].flags & 0x20) == 0)
            return Intrin_attrs[intrin].type;
        int k = 0;
        while (Diff_arg_intrinsics[k].number && Diff_arg_intrinsics[k].number != intrin)
            k++;
        if (Diff_arg_intrinsics[k].number != intrin)
            assert(g_10028858, 0x18ef);
        return Diff_arg_intrinsics[k].ret;
        }
    return g_103e8170;
}
