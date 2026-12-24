// build: ltcg
// Library string members from list.obj.
#include "fleet/list_s050.h"
#define private public
#include <string>
#undef private

// _Xlen and _Inside are identical in every string of char; the original link folded
// them and kept the basic_string<char> copies, so its calls carry those names.
// Never run here: the bodies only exist to give the calls the folded names.
namespace std {
template <>
__declspec(noinline) void basic_string<char, char_traits<char>, allocator<char> >::_Xlen() const
{
}

template <>
__declspec(noinline) bool basic_string<char, char_traits<char>, allocator<char> >::_Inside(const char *_Ptr)
{
    return _Ptr != 0 && _Ptr >= _Myptr() && _Myptr() + _Mysize > _Ptr;
}
} // namespace std

// @ 0x101d1030 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17
template <> ListerString& ListerString::append(const char *_Ptr, ListerString::size_type _Count)
{
    if (reinterpret_cast<std::string &>(*this)._Inside(_Ptr))
        return append(*this, _Ptr - this->_Myptr(), _Count);
    if (npos - this->_Mysize <= _Count)
        reinterpret_cast<std::string &>(*this)._Xlen();
    size_type _Num;
    if (0 < _Count && _Grow(_Num = this->_Mysize + _Count))
        {
        std::char_traits<char>::copy(this->_Myptr() + this->_Mysize, _Ptr, _Count);
        _Eos(_Num);
        }
    return *this;
}

// the address of the specialization keeps it in the object
ListerString& (ListerString::*subq_101d1030_append_fn)(const char*, ListerString::size_type) =
    &ListerString::append;
