// build: /O2
// Linear-scan queue comparators. A position and a reference kind form one endpoint.
struct tagSYM;
struct Position {
    unsigned number : 29;
    unsigned flags : 3;
};
struct Point {
    Position pos;
    unsigned char kind : 3;
};

struct tagLSRAINTERVAL {
    tagSYM *sym;
    Point start;
    Point end;
};

static __forceinline int ComparePoints(Point a, Point b)
{
    if (a.pos.number == b.pos.number && a.kind != b.kind) {
        if (a.kind == 3 || a.kind == 2 || b.kind == 4 || b.kind == 5)
            return 1;
        if (b.kind == 3 || b.kind == 2 || a.kind == 4 || a.kind == 5)
            return -1;
        return 0;
    }
    return (int)a.pos.number - (int)b.pos.number;
}

// @ 0x1009e370 forced 0,3,4,5,11,7,8,14,9,10,6,1,2/12,18,19,20,21,22,27,28,29,34,35,26,15,16,17,23,24,25,30,31,32,33,36,13; counts entry=100000 fill; reg _a$1 edx; reg _b$1 ecx
int __fastcall LsraSortEndPt(tagLSRAINTERVAL **queue, int i, int j)
{
    tagLSRAINTERVAL *a = queue[i];
    tagLSRAINTERVAL *b = queue[j];
    if (a) {
        if (b) {
            int order = ComparePoints(a->end, b->end);
            return order ? order : ComparePoints(b->start, a->start);
        }
        return -1;
    }
    return 1;
}

// @ 0x1009e2a0 forced 0,3,4,5,7,8,12,9,15,16,36,13,17,14,10,11,20,21,22,26,1,2,6/27,28,29,34,35~,18,19,23,24,25,30,31,32,33,37,38,39; counts entry=100000 fill; reg _a$1 edx; reg _b$1 ecx
int __fastcall LsraSortStartPt(tagLSRAINTERVAL **queue, int i, int j)
{
    tagLSRAINTERVAL *a = queue[i];
    tagLSRAINTERVAL *b = queue[j];
    if (a) {
        if (b) {
            Point y = b->start;
            Point x = a->start;
            // The distance is computed on both ways to it, as in the original: with one computation after the test of the
            // kinds this build jumps to a shared copy (the profile may have duplicated it there).
            if (x.pos.number != y.pos.number) {
                int order = (int)x.pos.number - (int)y.pos.number;
                if (order)
                    return order;
            } else if (x.kind != y.kind) {
                if (x.kind == 2 || x.kind == 3)
                    return 1;
                if (y.kind == 2 || y.kind == 3)
                    return -1;
                if (y.kind == 4 || y.kind == 5)
                    return 1;
                if (x.kind == 4 || x.kind == 5)
                    return -1;
            } else {
                int order = (int)x.pos.number - (int)y.pos.number;
                if (order)
                    return order;
            }
            return ComparePoints(a->end, b->end);
        }
        return -1;
    }
    return 1;
}
