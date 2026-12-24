// build: ltcg
// Library string member from list.obj: append(const _Myt&, size_type, size_type).
#include "fleet/list_s050.h"

#define private public
#include <string>
#undef private

typedef std::basic_string<char, std::char_traits<char>, UTCPoolAllocator<48, char> > ListerString;

// _Xran/_Xlen are identical in every string instantiation; the original link's
// ICF kept the basic_string<char> copies, so its calls carry those names.
// Never run here: the bodies only exist to give the calls the folded names.
namespace std {
template <>
__declspec(noinline) void basic_string<char, char_traits<char>, allocator<char> >::_Xran() const
{
}

template <>
__declspec(noinline) void basic_string<char, char_traits<char>, allocator<char> >::_Xlen() const
{
}
} // namespace std

// @ 0x101d0f10 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17
template <>
ListerString& ListerString::append(const ListerString& _Right,
    ListerString::size_type _Roff, ListerString::size_type _Count)
{
    if (_Right.size() < _Roff)
        reinterpret_cast<std::string &>(*this)._Xran();    // _Roff off end
    size_type _Num = _Right.size() - _Roff;
    if (_Num < _Count)
        _Count = _Num;    // trim _Count to size
    if (npos - this->_Mysize <= _Count)
        reinterpret_cast<std::string &>(*this)._Xlen();    // result too long
    if (0 < _Count && _Grow(_Num = this->_Mysize + _Count))
        {   // make room and append new stuff
        std::char_traits<char>::copy(this->_Myptr() + this->_Mysize,
            _Right._Myptr() + _Roff, _Count);
        _Eos(_Num);
        }
    return (*this);
}

// The address of the specialization keeps it in the object.
ListerString& (ListerString::*subq_101d0f10_append_fn)(const ListerString&,
    ListerString::size_type, ListerString::size_type) = &ListerString::append;
