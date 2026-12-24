// Putting the lexical scopes of an inlined function into its caller's (inline.obj).
class Tuple;

struct Module {
    unsigned char field_0[0x394];
    unsigned long field_394;        // 0x394
};

struct tagSYMBOL {
    unsigned char field_0[8];
    Module *module;                 // 0x08
};

// Where an inlined function's scopes came from.
struct InlineSite {
    InlineSite *outer;              // 0x00
    tagSYMBOL *function;            // 0x04
    unsigned long line;             // 0x08
    unsigned char field_c[4];
    bool field_10;                  // 0x10
    unsigned char field_11[3];
};

struct LexicalScope {
    short level;                    // 0x00
    unsigned char field_2[0xc - 2];
    LexicalScope *next;             // 0x0c
    InlineSite *site;               // 0x10
};

struct tagFUNC {
    tagSYMBOL *symbol;              // 0x00
    unsigned char field_4[0x28 - 4];
    LexicalScope *scopes;           // 0x28
};

class Tuple {
public:
    unsigned char field_0[8];
    unsigned long opcode;           // 0x08
    unsigned char field_c[0x18 - 0xc];
    Tuple *previous;                // 0x18
    unsigned char field_1c[4];
    unsigned short line;            // 0x20
    unsigned char field_22[0x2c - 0x22];
    LexicalScope *scope;            // 0x2c: of the start or end of one
};

struct ThreadState {
    unsigned char field_0[0xdcc4];
    tagFUNC *caller;                // 0x0dcc4
    unsigned char field_dcc8[0xeb94 - 0xdcc8];
    int field_eb94;                 // 0x0eb94
    unsigned char field_eb98[0x123ec - 0xeb98];
    int field_123ec;                // 0x123ec
};
extern __declspec(thread) ThreadState tls_8;

char *getmem(unsigned int pool, unsigned int size);

enum { SCOPE_START = 0x598, SCOPE_END = 0x599 };

// Links the scopes of func behind the scope of its caller that the call stands in, that many levels deeper.
// @ 0x1016eb60 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,16,17,18,19,20,21,22,23,24,25,26,27,28,29,13,14,15,30,31,35,32,33/34; shrinkwrap off; counts entry=1000 fill L2#1=30/30 L2#2=100/1000 L4#1=3/0 L9#1=0/3 L10#1=1000/1 L12#1=100/100 L12#2=1/1 L13#1=10/100 L15#1=100/300 L21#1=1000/1 L23#1=1/30 L23#2=0/1000 L27#1=300/3 L40#1=10/3 L40#2=10/0 L42#1=30/30 L44#1=1/0 L47#1=300/3 L49#1=10/1000
void MergeInlineeLexicalScope(tagFUNC *func, Tuple *call, int id)
{
    if (tls_8.field_123ec || !(func->symbol->module->field_394 & 0x1000))
        return;
    if (!tls_8.caller->scopes)
        return;
    LexicalScope *enclosing = 0;
    int level = 0;
    int nested = 0;
    for (Tuple *t = call; t; t = t->previous) {
        if (t->opcode == SCOPE_START) {
            LexicalScope *scope = t->scope;
            if (scope && !scope->site) {
                if (!enclosing)
                    enclosing = scope;
                if (nested == 0) {
                    level = scope->level;
                    break;
                }
                nested--;
            }
        } else if (t->opcode == SCOPE_END) {
            LexicalScope *scope = t->scope;
            if (scope && !scope->site)
                nested++;
        }
    }
    if (!enclosing) {
        // volatile: the original reads the caller again.
        enclosing = (*(tagFUNC *volatile *)&tls_8.caller)->scopes;
        level = enclosing->level;
    }
    LexicalScope *scopes = func->scopes;
    level++;
    InlineSite *site = (InlineSite *)getmem(0, sizeof(InlineSite));
    site->function = func->symbol;
    site->line = call->line;
    LexicalScope *last = scopes;
    do {
        last->level += level;
        if (last->site && !last->site->outer)
            last->site->outer = site;
        if (!last->site)
            last->site = site;
        if (!last->next)
            break;
        last = last->next;
    } while (last);
    bool within = false;
    if (tls_8.field_eb94 <= id)
        within = true;
    site->field_10 = within;
    last->next = enclosing->next;
    enclosing->next = scopes;
}
