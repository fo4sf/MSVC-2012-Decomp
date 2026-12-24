// std::map<tagMOD *, ListerSet>::operator[](tagMOD *&&) from list.obj.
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

// @ 0x101ce260 forced inline ??$?0AAPAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@QAE@AAPAUtagMOD@@$$QAV?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@1@PAPAX@Z no; inline ??$insert@U?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@@?$_Tree@V?$_Tmap_traits@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@U?$less@PAUtagMOD@@@3@V?$UTCPoolAllocator@$07U?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@@@$0A@@std@@@std@@QAE?AV?$_Tree_iterator@V?$_Tree_val@U?$_Tree_simple_types@U?$pair@QAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@@std@@@std@@@1@V?$_Tree_const_iterator@V?$_Tree_val@U?$_Tree_simple_types@U?$pair@QAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@@std@@@std@@@1@$$QAU?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@1@@Z no; conv ??$?0AAPAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@?$pair@PAUtagMOD@@V?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@QAE@AAPAUtagMOD@@$$QAV?$set@PAVLISTER_BUFFER@@UListBufferSorter@1@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@1@PAPAX@Z dead=3; conv ??R?$less@PAUtagMOD@@@std@@QBE_NABQAUtagMOD@@0@Z dead=0; conv ??0?$_Tree_alloc@$0A@U?$_Tree_base_types@PAVLISTER_BUFFER@@V?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@std@@@std@@QAE@ABV?$UTCPoolAllocator@$07PAVLISTER_BUFFER@@@@@Z dead=1
// Written out: the original copies the key to a temporary and gives pair's constructor that, where this release's <map>
// passes std::move(_Keyval).
template<> ListerSet &ListerMap::operator[](tagMOD *&&_Keyval)
{
    iterator _Where = this->lower_bound(_Keyval);
    if (_Where == this->end() || this->_Getcomp()(_Keyval, this->_Key(_Where._Mynode()))) {
        tagMOD *_Key_copy = _Keyval;
        _Where = this->insert(_Where, std::pair<tagMOD *, ListerSet>(_Key_copy, ListerSet()));
    }
    return _Where->second;
}

template class std::map<tagMOD *, ListerSet, std::less<tagMOD *>, UTCPoolAllocator<8, std::pair<tagMOD *, ListerSet> > >;
