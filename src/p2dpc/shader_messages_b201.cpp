// build: /GS /Zc:wchar_t- /EHs-c-
// Turns the messages of the D3D compiler into errors and warnings of this one, at the source line they belong to.
#include <stdlib.h>
#include <string.h>
#pragma intrinsic(strlen)
#include <string>
// The original calls this one. It stands before <regex>, whose own operators make the declaration ambiguous.
namespace std {
template<> bool operator==<char, char_traits<char>, allocator<char> >(const string &, const char *);
}
#include <regex>
#include <vector>
#include "pool.h"

struct tagSYM;
struct tagFUNC {
    char field_0[0x48];
    int baseLine;                                   // 0x48
};
struct Tuple {
    char field_0[0x20];
    unsigned short line;                            // 0x20
    char field_22[0x26];
    unsigned short intrinNum;                       // 0x48

    // The assertion after the read keeps the load a load of its own.
    __forceinline unsigned short get_line() { unsigned short n = line; __assume(this != 0); return n; }
};
typedef std::vector<Tuple *, UTCPoolAllocator<8, Tuple *> > TupleVector;
struct ShaderInfo {
    char field_0[0x20];
    int aliased;                                    // 0x20
    char field_24[0x58];
    TupleVector *emittedTuples;                     // 0x7c
};
ShaderInfo *sub_102342d0();                         // the stub that is compiled now

extern __declspec(thread) int tls_dcb0;             // the current source line
extern __declspec(thread) int tls_dcbc;             // the current tuple's line

unsigned short *GetDPCallSiteInfoStr();
void SetVLineToDPCallSite();
void __cdecl error(int, ...);
void __cdecl warning(unsigned, int, ...);
__declspec(noreturn) void __cdecl fatal(int, ...);

typedef std::sub_match<const char *> SubMatch;
typedef std::match_results<const char *, UTCPoolAllocator<8, SubMatch> > MatchResults;

// The original calls these; this file has no bodies for them.
namespace std {
template<> basic_regex<char>::basic_regex(const char *, regex_constants::syntax_option_type);
template<> void basic_regex<char>::_Tidy();
template<> MatchResults::match_results();
template<> MatchResults::const_reference MatchResults::operator[](size_type) const;
template<> string SubMatch::str() const;
template<> void string::_Tidy(bool, size_type);
template<> void vector<SubMatch, UTCPoolAllocator<8, SubMatch> >::_Tidy();
template<> bool _Regex_search<const char *, UTCPoolAllocator<8, SubMatch>, char, regex_traits<char>, const char *>(
    const char *, const char *, MatchResults *, const basic_regex<char, regex_traits<char> > &,
    regex_constants::match_flag_type, const char *);
}

static __forceinline void Unexpected()
{
    fatal(1, L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\p2dpc.cpp", 0x2b3b);
    __assume(0);
}

// Makes the line of the tuple that wrote this line of the shader the current one.
static __forceinline void SetLine(tagFUNC *func, Tuple *t)
{
    tls_dcbc = t->get_line();
    if (t->get_line())
        tls_dcb0 = t->get_line() + func->baseLine;
}

static __forceinline Tuple *TupleOfLine(unsigned line) { return (*sub_102342d0()->emittedTuples)[line]; }

// @ 0x1022fb00 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,62,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,33,60,61,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81; conv ??$?8DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YI_NABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@PBD@Z dead=1; conv ??0?$basic_regex@DV?$regex_traits@D@std@@@std@@QAE@PBDW4syntax_option_type@regex_constants@1@@Z dead=2; conv ??$_Regex_search@PBDV?$UTCPoolAllocator@$07V?$sub_match@PBD@std@@@@DV?$regex_traits@D@std@@PBD@std@@YI_NPBD0PAV?$match_results@PBDV?$UTCPoolAllocator@$07V?$sub_match@PBD@std@@@@@0@ABV?$basic_regex@DV?$regex_traits@D@std@@@0@W4match_flag_type@regex_constants@0@0@Z dead=4
extern "C" int sub_1022fb00(tagFUNC *func, const char *messages)
{
    int reported = 0;
    const char *text = messages;
    const char *end = text + strlen(messages);
    std::regex kernelMessage("CppAMP_kernel\\((\\d+),[\\d,\\-]+\\): (error|warning) X([\\d]+):");
    MatchResults match;
    bool found;
    do {
        found = std::regex_search(text, end, match, kernelMessage);
        if (found) {
            int skipped = 0;
            unsigned line = strtoul(match[1].str().c_str(), 0, 0);
            unsigned code = strtoul(match[3].str().c_str(), 0, 0);
            Tuple *t = TupleOfLine(line);
            SetLine(func, t);
            switch (code) {
            case 3013: {                                // too many arguments
                const char *rest = match[0].second;
                if (strstr(rest, " 'printf': intrinsic functions are limited to no more than 7 parameters") == rest
                    || strstr(rest, " 'errorf': intrinsic functions are limited to no more than 7 parameters") == rest) {
                    switch (t->intrinNum - 0x964) { // subtracted here, as the original does
                    case 0:                         // 0x964: errorf
                        error(0x61a, L"direct3d_errorf", 7);
                        break;
                    default:
                        error(0x61a, L"direct3d_printf", 7);
                        break;
                    }
                    reported = 1;
                } else if (!reported) {
                    Unexpected();
                }
                break;
            }
            case 3528:
                fatal(0x3d);
                __assume(0);
            case 3663:
            case 4026: {
                const char *rest = match[0].second;
                if (strstr(rest, " thread sync operation") == rest) {
                    error(0x619, GetDPCallSiteInfoStr());
                    reported = 1;
                } else if (!reported) {
                    Unexpected();
                }
                break;
            }
            case 3694:
            case 3695:
                if (sub_102342d0()->aliased) {
                    // The message after this one has the line.
                    std::regex location(".+\\n.+CppAMP_kernel\\((\\d+),[\\d,\\-]+\\): error X3694: error location");
                    MatchResults next;
                    if (std::regex_search(match[0].second, end, next, location)) {
                        line = strtoul(next[1].str().c_str(), 0, 0);
                        SetLine(func, TupleOfLine(line));
                        text = next[0].second;
                        skipped = 1;
                    }
                }
                error(0x621, GetDPCallSiteInfoStr());
                reported = 1;
                break;
            case 3705:
                error(0x61e, GetDPCallSiteInfoStr());
                reported = 1;
                break;
            case 4000:
            case 4575:
                if (!sub_102342d0()->aliased || t->get_line())
                    error(0x61c, GetDPCallSiteInfoStr());
                reported = 1;
                break;
            case 4008:
                warning(3, 0x368, GetDPCallSiteInfoStr());
                break;
            case 4009:
            case 4010:
                error(0x61f, GetDPCallSiteInfoStr());
                reported = 1;
                break;
            case 4029:
                error(0x61b, GetDPCallSiteInfoStr());
                reported = 1;
                break;
            default:
                if (match[2].str() == "error" && !reported)
                    Unexpected();
                break;
            }
            if (!skipped)
                text = match[0].second;
        }
    } while (found);

    tls_dcb0 = 0;
    tls_dcbc = 0;
    std::regex otherMessage("\\b(error|warning) X([\\d]+): ");
    text = messages;
    do {
        found = std::regex_search(text, end, match, otherMessage);
        if (found) {
            unsigned code = strtoul(match[2].str().c_str(), 0, 0);
            switch (code) {
            case 4505:
                SetVLineToDPCallSite();
                error(0x620, 0x1000);
                reported = 1;
                break;
            case 4586: {
                std::regex byteCount("\\((\\d+) bytes\\)");
                MatchResults size;
                std::regex_search(match[0].second, end, size, byteCount);
                unsigned bytes = strtoul(size[1].str().c_str(), 0, 0);
                SetVLineToDPCallSite();
                error(0x61d, bytes, 0x8000);
                reported = 1;
                break;
            }
            default:
                if (match[1].str() == "error" && !reported)
                    Unexpected();
                break;
            }
            text = match[0].second;
        }
    } while (found);
    tls_dcb0 = 0;
    tls_dcbc = 0;
    return reported;
}
