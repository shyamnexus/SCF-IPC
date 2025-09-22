#ifndef __APINODE_INTF_H__
#define __APINODE_INTF_H__

#include <boost/assign/list_of.hpp>
#include <boost/assign/std/vector.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/typeof/typeof.hpp>

#include <list>
#include <string>
#include "rs_securec.h"
#include <locale>
#include <codecvt>
using namespace boost::assign;
using namespace std;

template <typename T, int n = 1>
class ApiNode
{
public:
    enum NODE_TYPE
    {
        NODE_NONE,
        NODE_RANGE,
        NODE_FIXED,
        NODE_BOOL,
        NODE_ARRAY,
        NODE_OBJECT
    };

    ApiNode():mDefaultValue(),mFDFrontalDefaultValue(),mFDMultiDefaultValue()
    {
        mUseCnt = 0;
        mType = NODE_NONE;
        bUse = false;
		mSingleDefaultValue = false;
		rs_memset_s(mSrc, sizeof(mSrc), 0, sizeof(mSrc));
    }

    explicit ApiNode(const string &name):mDefaultValue(),mFDFrontalDefaultValue(),mFDMultiDefaultValue()
    {
        mUseCnt = 0;
        if (IsBool())
        {
            mType = NODE_BOOL;
            bUse = true;
        }
        else 
        {
            mType = NODE_NONE;
            bUse = false;
        }
        mObj = name;
		mSingleDefaultValue = false;
		rs_memset_s(mSrc, sizeof(mSrc), 0, sizeof(mSrc));
    }

    NODE_TYPE GetType() { return mType; }
    bool SetType(NODE_TYPE type)
    {
        if (mType == NODE_NONE)
        {
            mType = type;
            bUse = true;
            return true;
        }
        return false;
    }

    void SetObjName(const string &name) { mObj = name; }
    string& ObjName() { return mObj; }

    void Clear()
    {
        bUse = false;
        mUseCnt = 0;
    }

    bool IsUseRange() { return mType == NODE_RANGE ? true : false; }
    bool IsUseFixed() { return mType == NODE_FIXED ? true : false; }
    bool IsUseBool() { return mType == NODE_BOOL ? true : false; }
    bool IsUseArray() { return mType == NODE_ARRAY ? true : false; }
    bool IsUseObject() { return mType == NODE_OBJECT ? true : false; }

    bool IsBool() { return typeid(T) == typeid(bool) ? true : false; }
    bool IsInt()
    {
        if (mType == NODE_RANGE || mType == NODE_FIXED) 
        {
            if (typeid(T) == typeid(char) || typeid(T) == typeid(unsigned char) || \
                typeid(T) == typeid(short) || typeid(T) == typeid(unsigned short) || \
                typeid(T) == typeid(float) || \
                typeid(T) == typeid(int) || typeid(T) == typeid(unsigned int) || \
                typeid(T) == typeid(double) || \
                typeid(T) == typeid(long long) || typeid(T) == typeid(unsigned long long)) {
                return true;
            }
        }
        return false;
    }
    bool IsString() { return typeid(T) == typeid(string) ? true : false; }
    bool IsFloat() { return typeid(T) == typeid(float) ? true : false; }
    bool IsDouble() { return typeid(T) == typeid(double) ? true : false; }

    bool AddValue(T dst, int src)
    {
        if ((mType == NODE_NONE || mType == NODE_FIXED) && mUseCnt < n)
        {
            mType = NODE_FIXED;
            mDst[mUseCnt] = dst;
            mSrc[mUseCnt] = src;
            mUseCnt++;
            bUse = true;
            return true;
        }
        return false;
    }

    bool SetRange(T min, T max)
    {
        if (n == 2 && mType == NODE_RANGE)
        {
            mDst[0] = min;
            mDst[1] = max;
            bUse = true;
            return true;
        }
        return false;
    }

    bool SetSize(int min, int max)
    {
        if (n == 2 && (mType == NODE_RANGE || mType == NODE_ARRAY))
        {
            mSrc[0] = min;
            mSrc[1] = max;
            bUse = true;
            return true;
        }
        return false;
    }

    int GetUseCount() { return mUseCnt; }

    int getStringlength4Utf8(const std::string &str)
    {    
        try
        {
            // ����һ��wstring��ASCII�ַ���ת������
            std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
            std::wstring wideString = conv.from_bytes(str);

            // ��wstringת��ΪUTF-8�ַ���
            std::string utf8String = conv.to_bytes(wideString);

            // ����UTF-8�ַ����ĳ���
            int length = utf8String.length();
            return length;
        }
        catch(const std::exception& e)
        {
            CDEBUG(DBG_COLOR_RED, "Error: Unexpected exception (%s) - %s", typeid(e).name(), e.what());
            return -1;
        }
    }

    bool IsValid(const T &v)
    {
        if (mType == NODE_BOOL) 
        {
            return true;
        } 
        else if (mType == NODE_FIXED)
        {
            for (int i = 0; i < mUseCnt; i++)
            {
                if (mDst[i] == v)
                    return true;
            }
        }
        else if (mType == NODE_RANGE) 
        {
            if(IsString())
            {
                string str = boost::lexical_cast<string>(v);
                int len = getStringlength4Utf8(str);
                
                if (n == 2 && len >= mSrc[0] && len <= mSrc[1]) 
                {
                    return true;
                }
                else if(len == -1)
                {
                    return false;
                }
                else
                {
                    if(mSrc[0] != 0 && mSrc[1] != 0)
                        CDEBUG(DBG_COLOR_RED, "[%s] is out of range,str.length():%d, utf-8.len:%d, min:%d, max:%d", \
                            str.c_str(), str.length(), len, mSrc[0], mSrc[1]);
                }
            }
            else
            {
                if (n ==2 && v >= mDst[0] && v <= mDst[1]) 
                {
                    return true;
                }
            }
        }
        else if (mType == NODE_ARRAY) 
        {
            int len = boost::lexical_cast<int>(v);
            if (n == 2 && len >= mSrc[0] && len <= mSrc[1]) 
            {
                return true;
            }
        }
        return false;
    }

    bool GetSrcValue(const T &dst, int &src)
    {
        if (bUse) 
        {
            for (int i = 0; i < mUseCnt; i++)
            {
                if (mDst[i] == dst) 
                {
                    src = mSrc[i];
                    return true;
                }
            }
        }
        return false;
    }

    bool GetSrcValueByIndex(int index, int &src)
    {
        if (bUse)
        {
            if (index >= 0 && index < mUseCnt)
            {
                src = mSrc[index];
                return true;
            }
        }
        return false;
    }

    bool GetDstValue(int src, T &dst)
    {
        if (bUse)
        {
            for (int i = 0; i < mUseCnt; i++)
            {
                if (mSrc[i] == src)
                {
                    dst = mDst[i];
                    return true;
                }
            }
        }
        return false;
    }

    bool GetDstValueByIndex(int index, T &dst)
    {
        if (bUse)
        {
            if (index >= 0 && index < mUseCnt)
            {
                dst = mDst[index];
                return true;
            }
        }
        return false;
    }

    T GetMin() 
    { 
        if (bUse && mType == NODE_RANGE && n == 2)
            return mDst[0];
        return T();
    }

    T GetMax() 
    { 
        if (bUse && mType == NODE_RANGE && n == 2)
            return mDst[1];
        return T();
    }

    int GetMinSize()
    {
        if (bUse && (mType == NODE_RANGE || mType == NODE_ARRAY) && n == 2)
            return mSrc[0];
        return -1;
    }

    int GetMaxSize()
    {
        if (bUse && (mType == NODE_RANGE || mType == NODE_ARRAY) && n == 2)
            return mSrc[1];
        return -1;
    }


    bool SetDefaultValue(T defValue)
    {
    	if(IsString())
    	{
            mDefaultValue = defValue;
            return true;
		}
		
        if(((n == 2 && mType == NODE_RANGE) && ((defValue >= mDst[0]) && (defValue <= mDst[1]))) || mType == NODE_FIXED)
        {
            mDefaultValue = defValue;
            return true;
        }
        return false;
    }

    T GetDefaultValue()
    {
        if (bUse && ((mType == NODE_RANGE && n == 2) || mType == NODE_FIXED))
        {
            return mDefaultValue;
        }
        return T();
    }

	bool SetFDFrontalDefaultValue(T defValue)
    {
    	if(IsString())
    	{
            mFDFrontalDefaultValue = defValue;
            return true;
		}
		
        if((n == 2 && mType == NODE_RANGE) && ((defValue >= mDst[0]) && (defValue <= mDst[1])))
        {
            mFDFrontalDefaultValue = defValue;
            return true;
        }
        return false;
    }

    T GetFDFrontalDefaultValue()
    {
        if (bUse && mType == NODE_RANGE && n == 2)
        {
            return mFDFrontalDefaultValue;
        }
        return T();
    }

	bool SetFDMultiDefaultValue(T defValue)
    {
    	if(IsString())
    	{
            mFDMultiDefaultValue = defValue;
            return true;
		}
		
        if((n == 2 && mType == NODE_RANGE) && ((defValue >= mDst[0]) && (defValue <= mDst[1])))
        {
            mFDMultiDefaultValue = defValue;
            return true;
        }
        return false;
    }

    T GetFDMultiDefaultValue()
    {
        if (bUse && mType == NODE_RANGE && n == 2)
        {
            return mFDMultiDefaultValue;
        }
        return T();
    }

	bool SetSingleDefaultValue(bool defValue)
    {
        mSingleDefaultValue = defValue;
        return true;
    }

    bool GetSingleDefaultValue()
    {
        return mSingleDefaultValue;
    }

protected:
    string mObj;
    NODE_TYPE mType;
    bool bUse;
    int mUseCnt;
    T mDst[n] = {};
    int mSrc[n];
	T mDefaultValue;
	T mFDFrontalDefaultValue;
	T mFDMultiDefaultValue;
    bool mSingleDefaultValue;
};

class ApiObjectNode
    : public ApiNode<int>
{
public:
    ApiObjectNode()
    {
        ApiNode<int>::SetType(ApiNode<int>::NODE_OBJECT);
    }

    ApiObjectNode(const string &name)
    {
        ApiNode<int>::SetObjName(name);
        ApiNode<int>::SetType(ApiNode<int>::NODE_OBJECT);
    }
};

template <typename T, int n>
class ApiFixedNode
    : public ApiNode<T, n>
{
public:
    ApiFixedNode()
    {
        ApiNode<T, n>::SetType(ApiNode<T, n>::NODE_FIXED);
    }

    explicit ApiFixedNode(const string &name)
    {
        ApiNode<T, n>::SetObjName(name);
        ApiNode<T, n>::SetType(ApiNode<T, n>::NODE_FIXED);
    }

    ApiFixedNode(const string &name, const list<T> &ilDst, bool bDstToSrc, int srcOffset)
    {
        ApiNode<T, n>::SetObjName(name);
        ApiNode<T, n>::SetType(ApiNode<T, n>::NODE_FIXED);
        SetFixedList(ilDst, bDstToSrc, srcOffset);
    }

    ApiFixedNode(const string &name, const list<T> &ilDst, const list<int> &ilSrc)
    {
        ApiNode<T, n>::SetObjName(name);
        ApiNode<T, n>::SetType(ApiNode<T, n>::NODE_FIXED);
        SetFixedList(ilDst, ilSrc);
    }

    bool SetFixedList(const list<T> &ilDst, bool bDstToSrc = false, int srcOffset = 0)
    {
        if (ilDst.size() > n || (bDstToSrc && !ApiNode<T, n>::IsInt()))
        {
            return false;
        }
        ApiNode<T, n>::mUseCnt = ilDst.size();
        int index = 0;
        for (BOOST_AUTO(ptr, ilDst.begin()); ptr != ilDst.end(); ptr++)
        {
            if (bDstToSrc) 
            {
                ApiNode<T, n>::mSrc[index] = boost::lexical_cast<int>(*ptr) + srcOffset;
            }
            else 
            {
                ApiNode<T, n>::mSrc[index] = index + srcOffset;
            }
            ApiNode<T, n>::mDst[index++] = *ptr;
        }
        ApiNode<T, n>::bUse = true;
        return true;
    }

    bool SetFixedList(const list<T> &ilDst, const list<int> &ilSrc)
    {
        if (ilDst.size() > n || ilDst.size() != ilSrc.size()) 
        {
            printf("\033[;31m ApiFixedNode[%s] set fixed list failed!!! \033[0m\n", ApiNode<T, n>::mObj.c_str());
            return false;
        }
        ApiNode<T, n>::mUseCnt = ilDst.size();
        int index = 0;
        for (BOOST_AUTO(ptr, ilDst.begin()); ptr != ilDst.end(); ptr++)
            ApiNode<T, n>::mDst[index++] = *ptr;

        index = 0;
        for (BOOST_AUTO(ptr, ilSrc.begin()); ptr != ilSrc.end(); ptr++)
            ApiNode<T, n>::mSrc[index++] = *ptr;

        ApiNode<T, n>::bUse = true;
        return true;
    }
};

template <typename T>
class ApiRangeNode
    : public ApiNode<T, 2>
{
public:
    ApiRangeNode()
    {
        ApiNode<T, 2>::SetType(ApiNode<T, 2>::NODE_RANGE);
    }

    explicit ApiRangeNode(const string &name)
    {
        ApiNode<T, 2>::SetObjName(name);
        ApiNode<T, 2>::SetType(ApiNode<T, 2>::NODE_RANGE);
    }

    ApiRangeNode(const string &name, T min, T max)
    {
        ApiNode<T, 2>::SetObjName(name);
        ApiNode<T, 2>::SetType(ApiNode<T, 2>::NODE_RANGE);
        ApiNode<T, 2>::SetRange(min, max);
    }

	ApiRangeNode(const string &name, T min, T max, T def)
    {
        ApiNode<T, 2>::SetObjName(name);
        ApiNode<T, 2>::SetType(ApiNode<T, 2>::NODE_RANGE);
        ApiNode<T, 2>::SetRange(min, max);
        ApiNode<T, 2>::SetDefaultValue(def);
    }
};

template <>
class ApiRangeNode<string>
    : public ApiNode<string, 2>
{
public:
    ApiRangeNode()
    {
        ApiNode<string, 2>::SetType(ApiNode<string, 2>::NODE_RANGE);
    }

    explicit ApiRangeNode(const string &name)
    {
        ApiNode<string, 2>::SetObjName(name);
        ApiNode<string, 2>::SetType(ApiNode<string, 2>::NODE_RANGE);
    }

    ApiRangeNode(const string &name, int min, int max)
    {
        ApiNode<string, 2>::SetObjName(name);
        ApiNode<string, 2>::SetType(ApiNode<string, 2>::NODE_RANGE);
        ApiNode<string, 2>::SetSize(min, max);
    }
};

class ApiArrayNode
    : public ApiNode<int, 2>
{
public:
    ApiArrayNode()
    {
        ApiNode<int, 2>::SetType(ApiNode<int, 2>::NODE_ARRAY);
    }

    explicit ApiArrayNode(const string &name)
    {
        ApiNode<int, 2>::SetObjName(name);
        ApiNode<int, 2>::SetType(ApiNode<int, 2>::NODE_ARRAY);
    }

    ApiArrayNode(const string &name, int min, int max)
    {
        ApiNode<int, 2>::SetObjName(name);
        ApiNode<int, 2>::SetType(ApiNode<int, 2>::NODE_ARRAY);
        ApiNode<int, 2>::SetSize(min, max);
    }
};
#endif