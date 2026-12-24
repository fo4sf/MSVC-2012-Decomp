// build: ltcg
// @ 0x101d4300 exact
// std::_Tree::_Insert_nohint for the symbol timing map (main.obj).
#define _HAS_EXCEPTIONS 0
#include "pool.h"
#include <map>
#include <utility>
#include <stdlib.h>

struct tagSYMBOL;
union _LARGE_INTEGER { struct { unsigned LowPart; long HighPart; } u; long long QuadPart; };
typedef std::pair<_LARGE_INTEGER, _LARGE_INTEGER> TimeSpan;
typedef std::_Tree_node<std::pair<tagSYMBOL *const, TimeSpan>, void *> TimingNode;

// Pool 48 is the ordinary heap: its nodes are freed one by one.
template<>
inline void UTCPoolAllocator<48, TimingNode>::deallocate(TimingNode *node, size_type) const
{
    free(node);
}

namespace std {

typedef _Tree_val<_Tree_simple_types<std::pair<tagSYMBOL *const, TimeSpan> > > TimingVal;

template<>
struct less<tagSYMBOL *> {
    __declspec(noinline) bool operator()(tagSYMBOL *const &_Left, tagSYMBOL *const &_Right) const
    {
        return _Left < _Right;
    }
};

// Calls in the original.
template<>
bool _Tree_const_iterator<TimingVal>::operator==(const _Tree_const_iterator<TimingVal> &) const;
// The original link folded our calls into these, so the names have to exist.
template class _String_const_iterator<_String_val<_Simple_types<char> > >;
template struct less<unsigned int>;

}

template class std::map<tagSYMBOL *, TimeSpan, std::less<tagSYMBOL *>,
    UTCPoolAllocator<48, std::pair<tagSYMBOL *, TimeSpan> > >;
