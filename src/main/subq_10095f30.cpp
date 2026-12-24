// std::_Tree<std::_Tmap_traits<tagSYMBOL *, std::pair<_LARGE_INTEGER, _LARGE_INTEGER>,
//     std::less<tagSYMBOL *>, UTCPoolAllocator<48, std::pair<tagSYMBOL *, std::pair<_LARGE_INTEGER, _LARGE_INTEGER> > >,
//     false> >::_Insert_at from main.obj.
// build: ltcg
#define _HAS_EXCEPTIONS 0
#include "pool.h"
#include <xmemory>

// "map/set<T> too long": the original's merged string, named by its address.
extern const char g_1002793c[];

#define _Xlength_error(x) _Xlength_error((const char *)g_1002793c)
#include <map>
#undef _Xlength_error
#include <stdlib.h>
#include <utility>

extern const char g_1002793c[] = "map/set<T> too long";

struct tagSYMBOL;
struct tagMOD;
class WARNING_TABLE { public: int data[631]; };
union _LARGE_INTEGER { struct { unsigned LowPart; long HighPart; } u; long long QuadPart; };

typedef std::pair<_LARGE_INTEGER, _LARGE_INTEGER> TimeSpan;
typedef std::_Tree<std::_Tmap_traits<tagSYMBOL *, TimeSpan, std::less<tagSYMBOL *>,
    UTCPoolAllocator<48, std::pair<tagSYMBOL *, TimeSpan> >, false> > TimeTree;
typedef std::_Tree_node<std::pair<tagSYMBOL *const, TimeSpan>, void *> TimeNode;
typedef std::_Tree<std::_Tmap_traits<tagMOD *, WARNING_TABLE, std::less<tagMOD *>,
    UTCPoolAllocator<48, std::pair<tagMOD *, WARNING_TABLE> >, false> > WarningTree;

// Pool 48 is the ordinary heap: its nodes are freed one by one.
template<>
inline void UTCPoolAllocator<48, TimeNode>::deallocate(TimeNode *node, size_type) const
{
    free(node);
}

// The original link folded identical rotate bodies and kept the name of the warning table map's _Rrotate:
// this tree's right rotation is that call.
struct WarningAccess : WarningTree {
    void RotateRight(_Nodeptr node) { _Rrotate(node); }
};
namespace std {
template <> __forceinline void TimeTree::_Rrotate(_Nodeptr node)
{
    ((WarningAccess *)this)->RotateRight((WarningAccess::_Nodeptr)node);
}
}

// @ 0x10095f30 open 98% layout: byte-exact with `layout 0,2,4,7,9,21,10,15,16,20,22,11,12,13,14,17,19,5,6,8,18,3/1` forced, but its cold piece (0x102a9056, 23 bytes) was folded with the one of 0x10093f70, and data/functions.csv gives it to that function only: the check then sees a jump out of the function. It is proven as soon as the table lists the piece here too
template TimeTree::iterator TimeTree::_Insert_at<TimeTree::value_type &, TimeNode *>(
    bool, TimeNode *, TimeTree::value_type &, TimeNode *);
