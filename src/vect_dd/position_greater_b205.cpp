// build: ltcg /Ob1
// Checked dependence arithmetic: the bounds of a subscript equation for the direction ">".
class Tuple;
struct tagDDReference;

// The compiler's thread-local state from the offset where this file's link puts it.
struct ThreadState {
    char field_0[0xf5d6];
    bool overflow;                                  // 0xf5d6: a checked operation overflowed
};
extern __declspec(thread) ThreadState tls_0;

class DDSafeIntException {
public:
    static void Overflow() { tls_0.overflow = true; }
};

namespace msl { namespace utilities {
enum SafeIntError { Success, Overflow };

namespace details {
template<class T, class Policy, int Method> class NegationHelper {
public:
    static SafeIntError Negative(T, T &);
};
template<class T, class U, class Policy, int Method> class SafeCastHelper {
public:
    static SafeIntError Cast(U, T &);
};
template<class T, class U, class Policy, int Method> class MultiplicationHelper {
public:
    static SafeIntError Multiply(const T &, const U &, T &);
};
template<class T, class U, class Policy, int Method> class AdditionHelper {
public:
    static SafeIntError Addition(const T &, const U &, T &);
};
template<> SafeIntError NegationHelper<int, DDSafeIntException, 1>::Negative(int value, int &out)
{
    if (value == (int)0x80000000) {
        DDSafeIntException::Overflow();
        return Overflow;
    }
    out = -value;
    return Success;
}
template<> SafeIntError SafeCastHelper<int, __int64, DDSafeIntException, 4>::Cast(__int64 value, int &out)
{
    if (value > 0x7fffffff || value < (int)0x80000000) {
        DDSafeIntException::Overflow();
        return Overflow;
    }
    out = (int)value;
    return Success;
}
template<> SafeIntError MultiplicationHelper<int, int, DDSafeIntException, 1>::Multiply(
    const int &a, const int &b, int &out)
{
    __int64 product = (__int64)a * b;
    if (product > 0x7fffffff || product < (int)0x80000000) {
        DDSafeIntException::Overflow();
        return Overflow;
    }
    out = (int)product;
    return Success;
}
template<> SafeIntError AdditionHelper<int, int, DDSafeIntException, 6>::Addition(
    const int &a, const int &b, int &out)
{
    __int64 sum = (__int64)a + b;
    if (sum > 0x7fffffff || sum < (int)0x80000000) {
        DDSafeIntException::Overflow();
        return Overflow;
    }
    out = (int)sum;
    return Success;
}
}

template<class T, class Policy> class SafeInt {
    T value;
public:
    __forceinline SafeInt(T n) : value(n) {}
    T Value() const { return value; }
    SafeInt operator-() const;
    SafeInt operator+(SafeInt) const;
    SafeInt operator-(SafeInt) const;
    SafeInt operator*(SafeInt) const;
    template<class U> SafeInt &operator=(const U &);
    template<class U> SafeInt operator+(U) const;
    template<class U> SafeInt operator-(U) const;
    template<class U> SafeInt operator*(U) const;
    template<class U> bool operator<=(U) const;
    template<class U> bool operator>=(U) const;
};

typedef SafeInt<int, DDSafeIntException> Coeff;
typedef details::SafeCastHelper<int, __int64, DDSafeIntException, 4> Narrow;
typedef details::AdditionHelper<int, int, DDSafeIntException, 6> Add;
typedef details::MultiplicationHelper<int, int, DDSafeIntException, 1> Mul;

template<> __declspec(noinline) Coeff Coeff::operator-() const
{
    int result;
    details::NegationHelper<int, DDSafeIntException, 1>::Negative(value, result);
    return result;
}
template<> __declspec(noinline) Coeff Coeff::operator+(Coeff rhs) const
{
    int result = 0;
    Add::Addition(value, rhs.Value(), result);
    return result;
}
template<> __declspec(noinline) Coeff Coeff::operator-(Coeff rhs) const
{
    int result = 0;
    Narrow::Cast((__int64)value - rhs.Value(), result);
    return result;
}
template<> __declspec(noinline) Coeff Coeff::operator*(Coeff rhs) const
{
    int result = 0;
    Mul::Multiply(value, rhs.Value(), result);
    return result;
}
template<class T, class P> template<class U> __declspec(noinline)
SafeInt<T, P> SafeInt<T, P>::operator-(U) const
{
    T result = 0;
    details::SafeCastHelper<T, __int64, P, 4>::Cast((__int64)value - 1, result);
    return result;
}
template Coeff Coeff::operator-<int>(int) const;

template<class T, class P> template<class U> __declspec(noinline)
SafeInt<T, P> SafeInt<T, P>::operator+(U n) const
{
    T result = 0;
    details::AdditionHelper<T, U, P, 6>::Addition(value, n, result);
    return result;
}
template Coeff Coeff::operator+<int>(int) const;

template<class T, class P> template<class U> __declspec(noinline)
bool SafeInt<T, P>::operator>=(U) const
{
    return value >= 0;
}
template bool Coeff::operator>=<int>(int) const;
}}

class DataDependence {
    static int DD_ExtractLoopBound(Tuple *, bool, int, int);
    static int DD_ExtractLoopBoundCoeff(int, int, bool, int, Tuple *[], tagDDReference *, tagDDReference *);
    static void __fastcall DD_ComputePositionGreaterThan(int, msl::utilities::Coeff *, msl::utilities::Coeff *,
        msl::utilities::Coeff * const, msl::utilities::Coeff * const, msl::utilities::Coeff * const,
        msl::utilities::Coeff * const, int, Tuple ** const, tagDDReference *, tagDDReference *);
};

__declspec(noinline) int DataDependence::DD_ExtractLoopBound(Tuple *loop, bool upper, int level, int index)
{
    return (loop ? level : 0) + (upper ? index : -index);
}

__declspec(noinline) int DataDependence::DD_ExtractLoopBoundCoeff(int level, int index, bool upper, int common,
                                                                  Tuple *loops[], tagDDReference *, tagDDReference *)
{
    if (level > common)
        return upper ? 0x7fffffff : (int)0x80000000;
    return DD_ExtractLoopBound(loops[level], upper, level, index);
}

typedef msl::utilities::Coeff Coeff;

// Macros, as the original computes the operand once for the test and again for the value.
#define POSITIVE_PART(x) ((x) >= 0 ? (x) : Coeff(0))
#define NEGATIVE_PART(x) ((x) >= 0 ? Coeff(0) : -(x))

// The bounds of a dependence equation's two sides when the common loop's index is greater in the sink than in the source.
// @ 0x100e9f20 forced 0,1,3,4,6,7,8,10,12,13,15,16,21,23,24,26,27,29,30,35,36,38,39,40,42,44,46,99,22,45,47,48,49,51,53,54,56,57,58,60,62,63,65,66,71,73,74,76,78,79,81,82,87,88,90,91,92,94,96,98~,17,18,20,11,31,32,34,43,61,67,68,70,5,9,14,19,25,55,59,64,69/2,28,33,37,41,50,52,72,75,77,80,83,84,85,86,89,93,95,97; csplit @43; csplit @44; csplit @45; csplit @46; csplit @47; csplit @60; csplit @61; csplit @62; csplit @63
void DataDependence::DD_ComputePositionGreaterThan(
    int level, Coeff *low, Coeff *high,
    Coeff * const lowSource, Coeff * const lowSink, Coeff * const highSource, Coeff * const highSink,
    int common, Tuple ** const loops, tagDDReference *source, tagDDReference *sink)
{
    Coeff upper = DD_ExtractLoopBoundCoeff(level, 0, true, common, loops, source, sink);
    Coeff lower = DD_ExtractLoopBoundCoeff(level, 0, false, common, loops, source, sink);

    tls_0.overflow = false;
    *low = *low - NEGATIVE_PART(lowSource[level] - POSITIVE_PART(lowSink[level])) * (upper + 1)
        + (POSITIVE_PART(lowSource[level] + POSITIVE_PART(lowSink[level])) + NEGATIVE_PART(lowSink[level])) * lower
        - lowSink[level];
    if (tls_0.overflow)
        *low = Coeff((int)0x80000000);

    tls_0.overflow = false;
    // The whole-program build shares the first two tests of highSink[level]: no call lies between them.
    bool sinkPositive = highSink[level] >= 0;
    *high = *high + POSITIVE_PART(highSource[level] + NEGATIVE_PART(highSink[level])) * (upper + 1)
        - ((highSource[level] + (sinkPositive ? Coeff(0) : -highSink[level]) >= 0
            ? Coeff(0) : -(highSource[level] + NEGATIVE_PART(highSink[level])))
            + (sinkPositive ? highSink[level] : Coeff(0))) * lower
        - lowSource[level];
    if (tls_0.overflow)
        *high = Coeff(0x7fffffff);

    for (int i = 1; i <= level - 1; ++i) {
        Coeff lower = DD_ExtractLoopBoundCoeff(level, i, false, common, loops, source, sink);
        Coeff upper = DD_ExtractLoopBoundCoeff(level, i, true, common, loops, source, sink);

        tls_0.overflow = false;
        lowSink[i] = lowSink[i] + NEGATIVE_PART(lowSink[level]) * lower;
        if (tls_0.overflow)
            lowSink[i] = Coeff(0x7fffffff);

        tls_0.overflow = false;
        lowSource[i] = lowSource[i] - NEGATIVE_PART(lowSource[level] - POSITIVE_PART(lowSink[level])) * upper
            + POSITIVE_PART(lowSource[level] - POSITIVE_PART(lowSink[level])) * lower;
        if (tls_0.overflow)
            lowSource[i] = Coeff(0x7fffffff);

        tls_0.overflow = false;
        highSink[i] = highSink[i] + POSITIVE_PART(highSink[level]) * lower;
        if (tls_0.overflow)
            highSink[i] = Coeff(0x7fffffff);

        tls_0.overflow = false;
        highSource[i] = highSource[i] + POSITIVE_PART(highSource[level] - NEGATIVE_PART(highSink[level])) * upper
            - NEGATIVE_PART(highSource[level] - NEGATIVE_PART(highSink[level])) * lower;
        if (tls_0.overflow)
            highSource[i] = Coeff(0x7fffffff);
    }
}
