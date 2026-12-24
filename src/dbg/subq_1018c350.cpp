// build: /EHs-c- /GS /Ob1
// IdScopeManager::Emit (dbg.obj): writes the scope information of a module into its debug section: the lines of
// the user-defined types (0xf6), the pairs of local and global ids (0xf8) and the ids that come from each other
// module (0xf7).
#include "buffer.h"
#include <malloc.h>

template<int Pool, class T> class UTCPoolAllocator;

// The library's containers, as far as the function uses them. The original has the small members in line and calls
// the others. The called ones have bodies here, simpler than the library's, where the compiler has to see that they
// do not keep the address of an argument: that decides which locals share a stack slot.
namespace std {
template<class A, class B> struct pair {
    A first;
    B second;
};
template<class T> struct less;

template<class T> struct _Simple_types { typedef T value_type; };
template<class Types> class _Vector_val;
template<class T> class _Vector_const_iterator;
template<class T> class _Vector_iterator;
template<class T> class _Vector_const_iterator<_Vector_val<_Simple_types<T> > > {
public:
    T *ptr;
    __forceinline _Vector_const_iterator(T *p) : ptr(p) {}
};
template<class T> class _Vector_iterator<_Vector_val<_Simple_types<T> > >
    : public _Vector_const_iterator<_Vector_val<_Simple_types<T> > > {
public:
    __forceinline _Vector_iterator(T *p) : _Vector_const_iterator<_Vector_val<_Simple_types<T> > >(p) {}
};

template<class T, class Alloc> class vector {
    T *first, *last, *end_;
public:
    typedef _Vector_iterator<_Vector_val<_Simple_types<T> > > iterator;
    typedef _Vector_const_iterator<_Vector_val<_Simple_types<T> > > const_iterator;
    __forceinline vector() : first(0), last(0), end_(0) {}
    explicit vector(unsigned);
    vector(const vector &);
    __forceinline ~vector() { _Tidy(); }
    __forceinline iterator begin() { return iterator(first); }
    __forceinline iterator end() { return iterator(last); }
    __forceinline unsigned size() const { return last - first; }
    __forceinline T &operator[](unsigned i) { return first[i]; }
    __declspec(noinline) void push_back(const T &v)
    {
        _Reserve(1);
        *last++ = v;
    }
    __declspec(noinline) void push_back(T &&v)
    {
        _Reserve(1);
        *last++ = v;
    }
    template<class It> iterator insert(const_iterator, It, It);
protected:
    void _Tidy();
    void _Reserve(unsigned);
};

template<class T> struct _Tree_simple_types { typedef T value_type; };
template<class T> struct _Tree_node {
    _Tree_node *left, *parent, *right;
    char color, isNil;
    T value;                                                    // 0x10
};
template<class Types> class _Tree_val {
public:
    typedef typename Types::value_type value_type;
    typedef _Tree_node<value_type> Node;
};
struct _Iterator_base0 {};
template<class Val, class Base = _Iterator_base0> class _Tree_unchecked_const_iterator {
public:
    typename Val::Node *node;
    __forceinline _Tree_unchecked_const_iterator(typename Val::Node *n) : node(n) {}
    __declspec(noinline) _Tree_unchecked_const_iterator &operator++()
    {
        if (!node->isNil) {
            if (!node->right->isNil) {
                node = node->right;
                while (!node->left->isNil)
                    node = node->left;
            } else {
                typename Val::Node *parent;
                while (!(parent = node->parent)->isNil && node == parent->right)
                    node = parent;
                node = parent;
            }
        }
        return *this;
    }
};
template<class Val> class _Tree_const_iterator : public _Tree_unchecked_const_iterator<Val> {
public:
    __forceinline _Tree_const_iterator(typename Val::Node *n) : _Tree_unchecked_const_iterator<Val>(n) {}
    __forceinline const typename Val::value_type &operator*() const { return this->node->value; }
    __forceinline _Tree_const_iterator &operator++()
    {
        _Tree_unchecked_const_iterator<Val>::operator++();
        return *this;
    }
    __declspec(noinline) bool operator==(const _Tree_const_iterator &o) const { return this->node == o.node; }
    __declspec(noinline) bool operator!=(const _Tree_const_iterator &o) const { return !(*this == o); }
};
template<class Val> class _Tree_iterator : public _Tree_const_iterator<Val> {
public:
    __forceinline _Tree_iterator(typename Val::Node *n) : _Tree_const_iterator<Val>(n) {}
    __forceinline typename Val::value_type *operator->() const { return &this->node->value; }
};
template<class K, class T, class Less, class Alloc, bool Multi> class _Tmap_traits {
public:
    typedef K key_type;
    typedef pair<const K, T> value_type;
    typedef _Tree_iterator<_Tree_val<_Tree_simple_types<value_type> > > iterator;
};
template<class K, class Less, class Alloc, bool Multi> class _Tset_traits {
public:
    typedef K key_type;
    typedef K value_type;
    typedef _Tree_const_iterator<_Tree_val<_Tree_simple_types<K> > > iterator;
};
template<class Traits> class _Tree {
    _Tree_node<typename Traits::value_type> *head;
    unsigned count;
public:
    typedef typename Traits::key_type key_type;
    typedef typename Traits::iterator iterator;
    __forceinline iterator begin() { return iterator(head->left); }
    __forceinline iterator end() { return iterator(head); }
    __forceinline unsigned size() const { return count; }
    __forceinline bool empty() const { return count == 0; }
    __declspec(noinline) iterator find(const key_type &key)
    {
        auto n = head->parent;
        while (!n->isNil && !(key == n->value.first))
            n = key < n->value.first ? n->left : n->right;
        return iterator(n->isNil ? head : n);
    }
};
template<class K, class T, class Less, class Alloc> class map : public _Tree<_Tmap_traits<K, T, Less, Alloc, false> > {};
template<class K, class Less, class Alloc> class set : public _Tree<_Tset_traits<K, Less, Alloc, false> > {};
}

struct tagMOD;
struct tagSYMBOL {
    char field_0[8];
    tagMOD *module;                                             // 0x08
    char field_c[0x20];
    unsigned long typeId;                                       // 0x2c
};

namespace CodeViewInfo {
struct tagLocalIdAndGlobalIdPair {
    unsigned long localId;
    unsigned long globalId;
};
}

typedef unsigned long Id;
typedef std::vector<Id, UTCPoolAllocator<8, Id> > IdBuffer;
typedef std::vector<Id, UTCPoolAllocator<4, Id> > IdList;
typedef std::vector<CodeViewInfo::tagLocalIdAndGlobalIdPair,
    UTCPoolAllocator<8, CodeViewInfo::tagLocalIdAndGlobalIdPair> > IdPairs;
typedef std::vector<IdList, UTCPoolAllocator<4, IdList> > IdLists;
template<> unsigned IdLists::size() const;
typedef std::pair<tagMOD *, Id> ModuleId;
typedef std::pair<Id, Id> FileLine;

class IdScopeManager {
    tagMOD *module;                                             // 0x00
    std::map<ModuleId, Id, std::less<ModuleId>, UTCPoolAllocator<4, std::pair<ModuleId, Id> > > ids;    // 0x04
    std::set<Id, std::less<Id>, UTCPoolAllocator<4, Id> > used;                                         // 0x0c
    std::map<tagMOD *, Id, std::less<tagMOD *>, UTCPoolAllocator<4, std::pair<tagMOD *, Id> > > modules; // 0x14
    std::vector<tagMOD *, UTCPoolAllocator<4, tagMOD *> > moduleList;                                   // 0x1c
    IdLists moduleIds;                                                                                  // 0x28
    std::map<tagSYMBOL *, FileLine, std::less<tagSYMBOL *>,
        UTCPoolAllocator<4, std::pair<tagSYMBOL *, FileLine> > > sourceLines;                           // 0x34
    std::map<tagSYMBOL *, IdList, std::less<tagSYMBOL *>,
        UTCPoolAllocator<4, std::pair<tagSYMBOL *, IdList> > > extraFiles;                              // 0x3c
    bool hasExtraFiles;                                         // 0x44
public:
    Id EncodeIdCrossScope(tagMOD *, bool, Id);
    void Emit();
};

struct tagMOD {
    char field_0[8];
    const wchar_t *name;                                        // 0x08
    char field_c[0x2bc];
    IdScopeManager *scope;                                      // 0x2c8
};

namespace DebugInfoClasses {
// A growable buffer that starts out in a storage of its own.
template<int Bytes>
class DbgBuffer : public CPPCollectionClasses::GrowableBuffer<PoolAlloc0> {
    unsigned char storage[Bytes];
    unsigned count;
public:
    __forceinline ~DbgBuffer()
    {
        if (ownsBuffer && data)
            ((PooledMemoryAllocatorFreelist *)data - 1)->used = 0;
    }
};

struct DebugSSectionWriter {
    tagSYMBOL *section;                                         // 0x00
    DbgBuffer<4096> bytes;                                      // 0x04
    DbgBuffer<1024> relocations;                                // 0x1018
    DebugSSectionWriter(tagSYMBOL *);
    __forceinline ~DebugSSectionWriter() {}
};

class V7DebugSSectionWriter : public DebugSSectionWriter {
    unsigned long lastSubsection;                               // 0x142c
    V7DebugSSectionWriter *next;                                // 0x1430
    unsigned long field_1434;                                   // 0x1434
    unsigned long field_1438;                                   // 0x1438
public:
    __forceinline ~V7DebugSSectionWriter() {}
    __forceinline V7DebugSSectionWriter(tagSYMBOL *section) : DebugSSectionWriter(section), lastSubsection(~0u) {}
    void WriteSubsection(int, const void *, unsigned);
};
}
using DebugInfoClasses::V7DebugSSectionWriter;

extern "C" __declspec(dllimport) int __stdcall WideCharToMultiByte(
    unsigned, unsigned long, const wchar_t *, int, char *, int, const char *, int *);
extern "C" unsigned __fastcall DbgAddStringToStringTable(const char *);
tagSYMBOL *symlook(unsigned long, tagMOD *);

// With c2force's lines `speed:off`, `counts:entry=1000 fill L4#1=1000/0 bi@21.0=0:0:0 L30#1=1000/0 L37#1=800/200
// bi@177.0=0:0:0 L42#1=600/400 L48#1=800/200 bi@233.0=0:0:0 L58#1=800/200` (a guessed profile: no user-defined types)
// and `layout:0,1,2,3,4,5,6,7,8,9,15,10,11,14,18,19/27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,16,17,22,12,13,23,
// 24,25,20,21,26` everything but the body of the loop over `used` is the original's, the stack slots included.
// @ 0x1018c350 open 93% other: with a guessed profile and the block order forced, 802 of 804 hot bytes: the original copies the id to a second register before it stores globalId
void IdScopeManager::Emit()
{
    IdBuffer lines;
    bool started = false;
    for (auto it = sourceLines.begin(); it != sourceLines.end(); ++it) {
        if (!started) {
            started = true;
            if (hasExtraFiles)
                lines.push_back(1);
            else
                lines.push_back(0);
        }
        tagSYMBOL *type = it->first;
        Id id = module->scope->EncodeIdCrossScope(type->module, true, type->typeId);
        Id file = it->second.first;
        Id line = it->second.second;
        lines.push_back(id);
        lines.push_back(file);
        lines.push_back(line);
        if (hasExtraFiles) {
            auto extra = extraFiles.find(type);
            if (extra == extraFiles.end()) {
                lines.push_back(0);
            } else {
                IdList &files = extra->second;
                lines.push_back(files.size());
                lines.insert(lines.end(), files.begin(), files.end());
            }
        }
    }
    if (!sourceLines.empty()) {
        V7DebugSSectionWriter writer(symlook(7, module));
        writer.WriteSubsection(0xf6, &lines[0], lines.size() * sizeof(Id));
    }

    IdPairs pairs(used.size());
    unsigned n = 0;
    for (auto it = used.begin(); it != used.end(); ++it, ++n) {
        Id id = *it;
        pairs[n].localId = id;
        pairs[n].globalId = id;
    }
    if (pairs.size() != 0) {
        V7DebugSSectionWriter writer(symlook(7, module));
        writer.WriteSubsection(0xf8, &pairs[0], pairs.size() * sizeof(pairs[0]));
    }

    IdBuffer imports;
    for (unsigned i = 0; i < moduleIds.size(); ++i) {
        IdList list = moduleIds[i];
        tagMOD *mod = moduleList[i];
        int length = WideCharToMultiByte(65001, 0, mod->name, -1, 0, 0, 0, 0);
        char *name = (char *)_alloca(length);
        WideCharToMultiByte(65001, 0, mod->name, -1, name, length, 0, 0);
        imports.push_back(DbgAddStringToStringTable(name));
        imports.push_back(list.size());
        imports.insert(imports.end(), list.begin(), list.end());
    }
    if (imports.size() != 0) {
        V7DebugSSectionWriter writer(symlook(7, module));
        writer.WriteSubsection(0xf7, &imports[0], imports.size() * sizeof(Id));
    }
}
