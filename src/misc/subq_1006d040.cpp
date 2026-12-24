// build: /O2
// MscGetCorrespondingXMMRegister: for a register operand whose full register has an XMM type, the operand itself when
// it is wider than 128 bits and the caller doesn't mind, else the part of the register that is 128 bits wide and starts
// at bit 0. For other registers, the full register. From misc.obj.
struct TupleType {
    unsigned bits;
    __forceinline unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    __forceinline unsigned short Size() const { return bits & 0xfff; }
};
struct tagSYM {
    TupleType type;                 // 0x00
    char field_4[8];
    tagSYM *field_c;                // 0x0c  the full register
    tagSYM *field_10;               // 0x10  next part
    char field_14[0xc];
    unsigned long field_20;         // 0x20  register number
    int field_24;                   // 0x24  size in bits
    int field_28;                   // 0x28  offset in bits
    char tail[0x64 - 0x2c];         // sizeof(tagSYM) = 0x64
};
extern __declspec(thread) tagSYM *tls_113f4;    // the registers
extern TupleType g_103e8184, g_103e8188, g_103e818c;

// The original reads the table's address again for every test, hence the volatile. A field reached through an inline
// function that returns the entry has the operands of its address the other way round (esi + ecx).
static __forceinline tagSYM *Entry(unsigned long n) { tagSYM *regs = *(tagSYM *volatile *)&tls_113f4; return &regs[n]; }
static __forceinline tagSYM *Full(tagSYM *s) { __assume(s != 0); return s->field_c; }

// @ 0x1006d040 forced 0,1,2,3,4,5,6,10,11,12,13,14,7,8,9/16,17,18,19,15,20,21; counts entry=1000 @5=900 @6=100 @9=0 @10=100 @13=0 @14=100 @25=100 @26=0 @37=0 @38=0 @49=100 @50=0 @61=0 @62=0 @73=100 @74=0 @85=0 @86=0 @89=500 @90=500 @93=400 @94=100 @97=100 @98=800 @101=700 @102=1600 @105=400 @106=1200 @109=1100 @110=100 fill; reg _r$1 esi; reg _flag$1 ebx
tagSYM *__fastcall MscGetCorrespondingXMMRegister(tagSYM *sym, int flag)
{
    tagSYM *volatile *regs = (tagSYM *volatile *)&tls_113f4;
    tagSYM *t = sym->field_c;
    unsigned long r = Full(sym)->field_20;      // not t->field_20: the loop below tests t for null
    if ((*regs)[r].type.bits == g_103e8184.bits || (*regs)[r].type.bits == g_103e8188.bits ||
        (*regs)[r].type.bits == g_103e818c.bits ||
        (Entry(r)->type.BaseType() == 0xc && Entry(r)->type.Size() <= 0x10) ||
        (Entry(r)->type.BaseType() == 0xd && Entry(r)->type.Size() <= 0x10) ||
        (Entry(r)->type.BaseType() == 0xe && Entry(r)->type.Size() <= 0x10)) {
        if (!flag && sym->field_24 > 0x80)
            return sym;
        if (sym->field_28 < 0x80) {
            for (; t; t = t->field_10)
                if (t->field_24 == 0x80 && !t->field_28)
                    break;
        }
    }
    return t;
}
