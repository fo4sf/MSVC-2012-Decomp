// build: /O2
// MscMergeSort: bottom-up merge sort of a singly linked list, here for tagSYMLIST. From misc.obj. The original calls
// CompareSymOrderInternal directly when the comparison is CompareSymListOrder: the profile made that out of the call
// through the pointer; here it is written out.
struct tagSYMBOL;
struct tagSYMLIST {
    tagSYMLIST *next;
    tagSYMBOL *sym;
};
class SymbolEmission {
    template<class T> friend T *MscMergeSort(T *, int (*)(T *, T *), T **);
    static int CompareSymListOrder(tagSYMLIST *, tagSYMLIST *);
    static int CompareSymOrderInternal(tagSYMBOL *, tagSYMBOL *);
};

template<class T>
T *MscMergeSort(T *list, int (*compare)(T *, T *), T **last)
{
    T head;
    T *tail = 0, *left = 0, *right = 0;
    head.next = list;
    for (int k = 1; left != head.next && right != head.next; k *= 2) {
        T *prev = &head;
        T *p = head.next;
        while (p) {
            tail = p;
            left = p;
            for (int i = 1; tail->next && i < k; i++)
                tail = tail->next;
            right = tail->next;
            if (!right) {
                prev->next = left;
                right = 0;                  // it is null already; keeps the compiler from reading it back
                break;
            }
            tail->next = 0;
            tail = right;
            T *q = right;
            for (int i = 1; q->next && i < k; i++)
                q = q->next;
            p = q->next;
            q->next = 0;

            // merge the two runs, left and tail
            T merged;
            T *a = left, *b = tail;
            tail = &merged;
            while (a) {
                if (!b)
                    break;
                int order;
                if (compare == SymbolEmission::CompareSymListOrder)
                    order = SymbolEmission::CompareSymOrderInternal(a->sym, b->sym);
                else
                    order = compare(a, b);
                if (order <= 0) {
                    tail->next = a;
                    tail = a;
                    a = a->next;
                } else {
                    tail->next = b;
                    tail = b;
                    b = b->next;
                }
            }
            if (b)
                tail->next = b;
            else
                tail->next = a;
            while (tail->next)
                tail = tail->next;
            prev->next = merged.next;
            prev = tail;
        }
    }
    if (last)
        *last = tail;
    return head.next;
}

// @ 0x1011c5b0 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,28,29,20,21,22,23,24,25,26,27,30,31,32/33; counts entry=1000 @1=800 @2=2200 @5=200 @6=2000 @9=1500 @10=10000 @13=1000 @14=49000 @17=9000 @18=40000 @21=9500 @22=500 @25=500 @26=47000 @29=9000 @30=38000 @33=5000 @34=204500 @37=200000 @38=4500 @41=0 @42=200000 @53=100000 @54=100000 @57=4500 @58=5000 @61=9500 @62=30000 @65=500 @66=500 fill; frame align on; reg _q$1 eax; reg _i$1#2 ecx
template tagSYMLIST *MscMergeSort(tagSYMLIST *, int (*)(tagSYMLIST *, tagSYMLIST *), tagSYMLIST **);
