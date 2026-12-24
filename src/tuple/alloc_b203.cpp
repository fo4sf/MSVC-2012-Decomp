// build: /O2
// Tuple::Alloc: a cleared tuple of one kind. Each kind has a class of its own, whose constructor stores the kind and the
// vftable; storage comes from the list of freed tuples of that size.
extern "C" void *__cdecl memset(void *, int, unsigned);
__forceinline void *__cdecl operator new(unsigned, void *p) { return p; }

enum tagMEMPOOL { MP_HEAP = 0, MP_OP = 0x1b };
char *getmem(unsigned, unsigned);

class Tuple {
    virtual int virtual_function_to_aid_debuggability();
    static void *operator new(unsigned, tagMEMPOOL);
protected:
    static Tuple *Alloc(unsigned char kind, tagMEMPOOL pool);
    template<class T> static T *AllocInline(tagMEMPOOL pool);
    __forceinline Tuple(unsigned char k) : kind(k) {}
public:
    Tuple *next;                    // 0x04
    unsigned long opcode;
    unsigned char kind, flags;      // 0x0c
    unsigned char heap : 1;         // 0x0e
    unsigned char condition;        // 0x0f, bit 7: from the pool of the optimiser's instructions
    __forceinline void SetHeap(int value) { __assume(value <= 1); heap = value; }
};

// One class for each kind. The sizes are what is allocated; the members are not needed here.
#define TUPLE_CLASS(name, k, size) \
    class name : public Tuple { \
        virtual int virtual_function_to_aid_debuggability(); \
        char contents[(size) - 0x10]; \
    public: \
        __forceinline name() : Tuple(k) {} \
    };
TUPLE_CLASS(RegTuple, 0x1, 0x2c)
TUPLE_CLASS(SymTuple, 0x2, 0x2c)
TUPLE_CLASS(DataAddrTuple, 0x3, 0x2c)
TUPLE_CLASS(CodeAddrTuple, 0x4, 0x2c)
TUPLE_CLASS(EaTuple, 0x5, 0x40)
TUPLE_CLASS(IndirTuple, 0x6, 0x40)
TUPLE_CLASS(IntConstTuple, 0x7, 0x30)
TUPLE_CLASS(FloatConstTuple, 0x8, 0x30)
TUPLE_CLASS(TextConstTuple, 0x9, 0x28)
TUPLE_CLASS(RegSetTuple, 0xa, 0x28)
TUPLE_CLASS(SymSetTuple, 0xb, 0x28)
TUPLE_CLASS(OpTuple, 0xc, 0x40)
TUPLE_CLASS(MbOpTuple, 0xd, 0x40)
TUPLE_CLASS(CallTuple, 0xe, 0x50)
TUPLE_CLASS(ReturnTuple, 0xf, 0x40)
TUPLE_CLASS(QuestionTuple, 0x10, 0x40)
TUPLE_CLASS(BranchTuple, 0x11, 0x48)
TUPLE_CLASS(IntrinsicTuple, 0x12, 0x50)
TUPLE_CLASS(SwitchTuple, 0x13, 0x54)
TUPLE_CLASS(ExceptTuple, 0x14, 0x40)
TUPLE_CLASS(TupListTuple, 0x15, 0x44)
TUPLE_CLASS(PragmaTuple, 0x16, 0x30)
TUPLE_CLASS(EntryTuple, 0x17, 0x34)
TUPLE_CLASS(ExitTuple, 0x18, 0x2c)
TUPLE_CLASS(BlockTuple, 0x19, 0x34)
TUPLE_CLASS(LabelTuple, 0x1a, 0x40)
TUPLE_CLASS(SplitPointTuple, 0x1b, 0x34)
TUPLE_CLASS(BranchListTuple, 0x1c, 0x1c)
TUPLE_CLASS(CaseListTuple, 0x1d, 0x24)
TUPLE_CLASS(CondSetterListTuple, 0x1e, 0x14)
TUPLE_CLASS(DoLoopTuple, 0x1f, 0x40)

// The lists of freed tuples, by size.
extern __declspec(thread) Tuple *tls_6fc[];

// The body of Tuple::operator new; the profile had it inlined for the five common kinds.
template<class T> __forceinline T *Tuple::AllocInline(tagMEMPOOL pool)
{
    Tuple *t = tls_6fc[sizeof(T)];
    if (t) {
        tls_6fc[sizeof(T)] = t->next;
        memset(t, 0, sizeof(T));
    } else {
        t = (Tuple *)getmem(pool, sizeof(T));
        if (pool == MP_OP)
            t->condition |= 0x80;
    }
    t->SetHeap(pool == MP_HEAP);
    return ::new(t) T;
}

// @ 0x100db060 forced 0,1,8,9,10,5,6,7,11,12,13,14,15,16,17,2,3,4,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,37,38,39,40,41,42,43,44,45,46,34,35,36,47,57,49,50,51,52,53,54,55,56,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,48/84,85,86,87,88,89,90,91,92,93,94,95,96,97,98; counts entry=100000 v@1=4:80000,2:20000 vflags@1=2 switch@L3=1:3000,0:15000,6:6000,5:5000,2:2500,11:1500,3:1000,24:900,13:800,7:700,16:600,10:500,21:400,25:300,14:200,4:150,22:120,23:110,15:100,19:90,9:80,17:70,30:60,12:50,8:0,18:0,20:0,26:0,27:0,28:0,29:0,default:0 fill; frame align pad
Tuple *Tuple::Alloc(unsigned char kind, tagMEMPOOL pool)
{
    Tuple *t;
    switch (kind) {
    case 0x1: t = AllocInline<RegTuple>(pool); break;
    case 0x2: t = AllocInline<SymTuple>(pool); break;
    case 0x3: t = AllocInline<DataAddrTuple>(pool); break;
    case 0x4: t = new(pool) CodeAddrTuple; break;
    case 0x5: t = new(pool) EaTuple; break;
    case 0x6: t = AllocInline<IndirTuple>(pool); break;
    case 0x7: t = AllocInline<IntConstTuple>(pool); break;
    case 0x8: t = new(pool) FloatConstTuple; break;
    case 0x9: t = new(pool) TextConstTuple; break;
    case 0xa: t = new(pool) RegSetTuple; break;
    case 0xb: t = new(pool) SymSetTuple; break;
    case 0xc: t = new(pool) OpTuple; break;
    case 0xd: t = new(pool) MbOpTuple; break;
    case 0xe: t = new(pool) CallTuple; break;
    case 0xf: t = new(pool) ReturnTuple; break;
    case 0x10: t = new(pool) QuestionTuple; break;
    case 0x11: t = new(pool) BranchTuple; break;
    case 0x12: t = new(pool) IntrinsicTuple; break;
    case 0x13: t = new(pool) SwitchTuple; break;
    case 0x14: t = new(pool) ExceptTuple; break;
    case 0x15: t = new(pool) TupListTuple; break;
    case 0x16: t = new(pool) PragmaTuple; break;
    case 0x17: t = new(pool) EntryTuple; break;
    case 0x18: t = new(pool) ExitTuple; break;
    case 0x19: t = new(pool) BlockTuple; break;
    case 0x1a: t = new(pool) LabelTuple; break;
    case 0x1b: t = new(pool) SplitPointTuple; break;
    case 0x1c: t = new(pool) BranchListTuple; break;
    case 0x1d: t = new(pool) CaseListTuple; break;
    case 0x1e: t = new(pool) CondSetterListTuple; break;
    case 0x1f: t = new(MP_HEAP) DoLoopTuple; break;
    }
    return t;
}
