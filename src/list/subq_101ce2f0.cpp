// std::map<tagMOD *, ListerSet>::operator[](tagMOD *const &) from list.obj.
// build: /EHs-c-
#include "fleet/list_s050.h"
#include <set>
#include <map>

typedef std::set<LISTER_BUFFER *, LISTER_BUFFER::ListBufferSorter, UTCPoolAllocator<8, LISTER_BUFFER *> > ListerSet;
typedef std::map<tagMOD *, ListerSet, std::less<tagMOD *>, UTCPoolAllocator<8, std::pair<tagMOD *, ListerSet> > > ListerMap;
typedef std::_Tree_val<std::_Tree_simple_types<std::pair<tagMOD *const, ListerSet> > > ListerMapVal;

// Calls in the original: the comparator, the iterators' operator==, the set's constructor and its _Tidy.
namespace std {
template<> __declspec(noinline) bool less<tagMOD *>::operator()(tagMOD *const &left, tagMOD *const &right) const
{
    return left < right;
}
template<> __declspec(noinline) bool _Tree_const_iterator<ListerMapVal>::operator==(
    const _Tree_const_iterator<ListerMapVal> &right) const
{
    return this->_Ptr == right._Ptr;
}
template<> _Tree_alloc<false, _Tree_base_types<LISTER_BUFFER *, UTCPoolAllocator<8, LISTER_BUFFER *> > >::_Tree_alloc(
    const UTCPoolAllocator<8, LISTER_BUFFER *> &);
}
template<> void ListerSet::_Mybase::_Tidy();

// @ 0x101ce2f0 open 77% frame: with the pair constructor and insert kept as calls (inline no), their unread arguments dropped (conv dead: pair 3, less 0, _Tree_alloc 1) only `sub esp, 0x1c` differs from 0x18: 4 bytes of padding below the locals; frame align pad puts them above
template ListerSet &ListerMap::operator[](tagMOD *const &);
