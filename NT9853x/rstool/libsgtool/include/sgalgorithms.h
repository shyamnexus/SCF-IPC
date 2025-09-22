#ifndef SGALGORITHMS_H
#define SGALGORITHMS_H

#include "sgglobal.h"


namespace __SGAlgorithms_p {

template <typename __AccessIter, typename T, typename LessThan>
void sgSortHelper(__AccessIter start, __AccessIter end, const T &t,
                  LessThan lessThan);

template <typename __AccessIter, typename T>
inline void sgSortHelper(__AccessIter begin, __AccessIter end, const T &dummy);

template <typename __AccessIter, typename T, typename LessThan>
void sgStableSortHelper(__AccessIter start, __AccessIter end, const T &t,
                        LessThan lessThan);

template <typename __AccessIter, typename T>
inline void sgStableSortHelper(__AccessIter, __AccessIter, const T &);

template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgLowerBoundHelper(__AccessIter begin, __AccessIter end,
                                const T &value, LessThan lessThan);

template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgUpperBoundHelper(__AccessIter begin, __AccessIter end,
                                const T &value, LessThan lessThan);

template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgBinaryFindHelper(__AccessIter begin, __AccessIter end,
                                const T &value, LessThan lessThan);

}

template <typename __InputIter, typename __OutputIter>
inline __OutputIter sgCopy(__InputIter begin, __InputIter end, __OutputIter dest)
{
    while (begin != end)
        *dest++ = *begin++;
    return dest;
}

template <typename BiIterator1, typename BiIterator2>
inline BiIterator2 sgCopyBackward(BiIterator1 begin, BiIterator1 end, BiIterator2 dest)
{
    while (begin != end)
        *--dest = *--end;
    return dest;
}

template <typename __InputIter1, typename __InputIter2>
inline bool sgEqual(__InputIter1 first1, __InputIter1 last1, __InputIter2 first2)
{
    for (; first1 != last1; ++first1, ++first2)
        if (!(*first1 == *first2))
            return false;
    return true;
}

template <typename ForwardIterator, typename T>
inline void sgFill(ForwardIterator first, ForwardIterator last, const T &val)
{
    for (; first != last; ++first)
        *first = val;
}

template <typename Container, typename T>
inline void sgFill(Container &container, const T &val)
{
    sgFill(container.begin(), container.end(), val);
}

template <typename __InputIter, typename T>
inline __InputIter sgFind(__InputIter first, __InputIter last, const T &val)
{
    while (first != last && !(*first == val))
        ++first;
    return first;
}

template <typename Container, typename T>
inline typename Container::const_iterator sgFind(const Container &container, const T &val)
{
    return sgFind(container.constBegin(), container.constEnd(), val);
}

template <typename __InputIter, typename T, typename Size>
inline void sgCount(__InputIter first, __InputIter last, const T &value, Size &n)
{
    for (; first != last; ++first)
        if (*first == value)
            ++n;
}

template <typename Container, typename T, typename Size>
inline void sgCount(const Container &container, const T &value, Size &n)
{
    sgCount(container.constBegin(), container.constEnd(), value, n);
}

template <typename T>
class sgLess
{
public:
    inline bool operator()(const T &t1, const T &t2) const
    {
        return (t1 < t2);
    }
};

template <typename T>
class sgGreater
{
public:
    inline bool operator()(const T &t1, const T &t2) const
    {
        return (t2 < t1);
    }
};

template <typename __AccessIter>
inline void sgSort(__AccessIter start, __AccessIter end)
{
    if (start != end)
        __SGAlgorithms_p::sgSortHelper(start, end, *start);
}

template <typename __AccessIter, typename LessThan>
inline void sgSort(__AccessIter start, __AccessIter end, LessThan lessThan)
{
    if (start != end)
        __SGAlgorithms_p::sgSortHelper(start, end, *start, lessThan);
}

template<typename Container>
inline void sgSort(Container &c)
{
    if (!c.empty())
        __SGAlgorithms_p::sgSortHelper(c.begin(), c.end(), *c.begin());
}

template <typename __AccessIter>
inline void sgStableSort(__AccessIter start, __AccessIter end)
{
    if (start != end)
        __SGAlgorithms_p::sgStableSortHelper(start, end, *start);
}

template <typename __AccessIter, typename LessThan>
inline void sgStableSort(__AccessIter start, __AccessIter end, LessThan lessThan)
{
    if (start != end)
        __SGAlgorithms_p::sgStableSortHelper(start, end, *start, lessThan);
}

template<typename Container>
inline void sgStableSort(Container &c)
{
    if (!c.empty())
        __SGAlgorithms_p::sgStableSortHelper(c.begin(), c.end(), *c.begin());
}

template <typename __AccessIter, typename T>
__AccessIter sgLowerBound(__AccessIter begin, __AccessIter end, const T &value)
{
    __AccessIter middle;
    int n = end - begin;
    int half;

    while (n > 0) {
        half = n >> 1;
        middle = begin + half;
        if (*middle < value) {
            begin = middle + 1;
            n -= half + 1;
        } else {
            n = half;
        }
    }
    return begin;
}

template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgLowerBound(__AccessIter begin, __AccessIter end, const T &value, LessThan lessThan)
{
    return __SGAlgorithms_p::sgLowerBoundHelper(begin, end, value, lessThan);
}

template <typename Container, typename T>
typename Container::const_iterator sgLowerBound(const Container &container, const T &value)
{
    return __SGAlgorithms_p::sgLowerBoundHelper(container.constBegin(), container.constEnd(), value, sgLess<T>());
}

template <typename __AccessIter, typename T>
__AccessIter sgUpperBound(__AccessIter begin, __AccessIter end, const T &value)
{
    __AccessIter middle;
    int n = end - begin;
    int half;

    while (n > 0) {
        half = n >> 1;
        middle = begin + half;
        if (value < *middle) {
            n = half;
        } else {
            begin = middle + 1;
            n -= half + 1;
        }
    }
    return begin;
}

template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgUpperBound(__AccessIter begin, __AccessIter end, const T &value, LessThan lessThan)
{
    return __SGAlgorithms_p::sgUpperBoundHelper(begin, end, value, lessThan);
}

template <typename Container, typename T>
typename Container::const_iterator sgUpperBound(const Container &container, const T &value)
{
    return __SGAlgorithms_p::sgUpperBoundHelper(container.constBegin(), container.constEnd(), value, sgLess<T>());
}

template <typename __AccessIter, typename T>
__AccessIter sgBinaryFind(__AccessIter begin, __AccessIter end, const T &value)
{
    __AccessIter it = sgLowerBound(begin, end, value);

    if (it == end || value < *it)
        return end;

    return it;
}

template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgBinaryFind(__AccessIter begin, __AccessIter end, const T &value, LessThan lessThan)
{
    return __SGAlgorithms_p::sgBinaryFindHelper(begin, end, value, lessThan);
}

template <typename Container, typename T>
typename Container::const_iterator sgBinaryFind(const Container &container, const T &value)
{
    return __SGAlgorithms_p::sgBinaryFindHelper(container.constBegin(), container.constEnd(), value, sgLess<T>());
}

template <typename ForwardIterator>
void sgDeleteAll(ForwardIterator begin, ForwardIterator end)
{
    while (begin != end) {
        delete *begin;
        ++begin;
    }
}

template <typename Container>
inline void sgDeleteAll(const Container &c)
{
    sgDeleteAll(c.begin(), c.end());
}

namespace __SGAlgorithms_p {

template <typename __AccessIter, typename T, typename LessThan>
void sgSortHelper(__AccessIter start, __AccessIter end, const T &t, LessThan lessThan)
{
top:
    int span = int(end - start);
    if (span < 2)
        return;

    --end;
    __AccessIter low = start, high = end - 1;
    __AccessIter pivot = start + span / 2;

    if (lessThan(*end, *start))
        sgSwap(*end, *start);
    if (span == 2)
        return;

    if (lessThan(*pivot, *start))
        sgSwap(*pivot, *start);
    if (lessThan(*end, *pivot))
        sgSwap(*end, *pivot);
    if (span == 3)
        return;

    sgSwap(*pivot, *end);

    while (low < high) {
        while (low < high && lessThan(*low, *end))
            ++low;

        while (high > low && lessThan(*end, *high))
            --high;

        if (low < high) {
            sgSwap(*low, *high);
            ++low;
            --high;
        } else {
            break;
        }
    }

    if (lessThan(*low, *end))
        ++low;

    sgSwap(*end, *low);
    sgSortHelper(start, low, t, lessThan);

    start = low + 1;
    ++end;
    goto top;
}

template <typename __AccessIter, typename T>
inline void sgSortHelper(__AccessIter begin, __AccessIter end, const T &dummy)
{
    sgSortHelper(begin, end, dummy, sgLess<T>());
}

template <typename __AccessIter>
void sgReverse(__AccessIter begin, __AccessIter end)
{
    --end;
    while (begin < end)
        sgSwap(*begin++, *end--);
}

template <typename __AccessIter>
void sgRotate(__AccessIter begin, __AccessIter middle, __AccessIter end)
{
    sgReverse(begin, middle);
    sgReverse(middle, end);
    sgReverse(begin, end);
}

template <typename __AccessIter, typename T, typename LessThan>
void sgMerge(__AccessIter begin, __AccessIter pivot, __AccessIter end, T &t, LessThan lessThan)
{
    const int len1 = pivot - begin;
    const int len2 = end - pivot;

    if (len1 == 0 || len2 == 0)
        return;

    if (len1 + len2 == 2) {
        if (lessThan(*(begin + 1), *(begin)))
            sgSwap(*begin, *(begin + 1));
        return;
    }

    __AccessIter firstCut;
    __AccessIter secondCut;
    int len2Half;
    if (len1 > len2) {
        const int len1Half = len1 / 2;
        firstCut = begin + len1Half;
        secondCut = sgLowerBound(pivot, end, *firstCut, lessThan);
        len2Half = secondCut - pivot;
    } else {
        len2Half = len2 / 2;
        secondCut = pivot + len2Half;
        firstCut = sgUpperBound(begin, pivot, *secondCut, lessThan);
    }

    sgRotate(firstCut, pivot, secondCut);
    const __AccessIter newPivot = firstCut + len2Half;
    sgMerge(begin, firstCut, newPivot, t, lessThan);
    sgMerge(newPivot, secondCut, end, t, lessThan);
}

template <typename __AccessIter, typename T, typename LessThan>
void sgStableSortHelper(__AccessIter begin, __AccessIter end, const T &t, LessThan lessThan)
{
    const int span = end - begin;
    if (span < 2)
       return;

    const __AccessIter middle = begin + span / 2;
    sgStableSortHelper(begin, middle, t, lessThan);
    sgStableSortHelper(middle, end, t, lessThan);
    sgMerge(begin, middle, end, t, lessThan);
}

template <typename __AccessIter, typename T>
inline void sgStableSortHelper(__AccessIter begin, __AccessIter end, const T &dummy)
{
    sgStableSortHelper(begin, end, dummy, sgLess<T>());
}

template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgLowerBoundHelper(__AccessIter begin, __AccessIter end, const T &value, LessThan lessThan)
{
    __AccessIter middle;
    int n = int(end - begin);
    int half;

    while (n > 0) {
        half = n >> 1;
        middle = begin + half;
        if (lessThan(*middle, value)) {
            begin = middle + 1;
            n -= half + 1;
        } else {
            n = half;
        }
    }
    return begin;
}


template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgUpperBoundHelper(__AccessIter begin, __AccessIter end, const T &value, LessThan lessThan)
{
    __AccessIter middle;
    int n = end - begin;
    int half;

    while (n > 0) {
        half = n >> 1;
        middle = begin + half;
        if (lessThan(value, *middle)) {
            n = half;
        } else {
            begin = middle + 1;
            n -= half + 1;
        }
    }
    return begin;
}

template <typename __AccessIter, typename T, typename LessThan>
__AccessIter sgBinaryFindHelper(__AccessIter begin, __AccessIter end, const T &value, LessThan lessThan)
{
    __AccessIter it = sgLowerBoundHelper(begin, end, value, lessThan);

    if (it == end || lessThan(value, *it))
        return end;

    return it;
}

}

#endif // SGALGORITHMS_H
