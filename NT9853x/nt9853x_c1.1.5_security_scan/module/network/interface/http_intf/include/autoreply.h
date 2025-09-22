// #pragma once
#ifndef AUTOREPLY_H
#define AUTOREPLY_H

#include <web/login/login.h>
#include <boost/lexical_cast.hpp>
#include <time.h>
#include "apinode.h"
#include "commonfunc.h"
#include "mainthread.h"
#include "bitoperation.h"
#include "commontype.h"
#include "rs_securec.h"
#include "aitools.h"

class AutoReply
{
public:
    AutoReply(const hl::json::Value &v, const web::reply_handle_type &handle, const string &user = string(), const string &ip = string(), int mainType = 0, int subType = 0, bool writelog = false);
    AutoReply(const web::reply_handle_type &handle, const hl::json::Value &v);
    ~AutoReply();

    bool IsValid(const std::string &user_name, int type = -1);
    bool HasInValidMember();
    bool IsRevValueValid(int type = -1);

    void AddInValidMember(const string &strReason);

    hl::json::document &GetDoc() { return mDoc; }
    hl::json::Value &GetData() { return mData; }
    const hl::json::Value &GetRevData() { return mRevValue; }
    int GetUserId() { return atoi(mUser.c_str()); }
    void SetRespond(int result, string strReason = "", string errorcode = "param_error", int httpCode = 400);
    void SetRespond(int result, string strReason, string errorcode, int httpCode, int value);
    void SetRespond4Event(int result, string strReason = "", string errorcode = "param_error", int httpCode = 400, int rebootTime = 0);
    void SetHttpCodeRespond(int httpCode) { mCode = httpCode; }
    void setNotReply() { mReply = false; }
    void AddHeadRespond(const std::string &hkey, const std::string &hval) { mAddHead[hkey] = hval; }

	void AdderrInfo(string strKey,hl::json::Value &value);

    hl::json::Value &AddDescription(hl::json::Value *parent, const string &strDes);
    hl::json::Value &AddReadOnlytion(hl::json::Value *parent, const string &strDes);
    hl::json::Value &AddDefaultNametion(hl::json::Value *parent, const string &strDes);
    hl::json::Value &AddChnLinkage(hl::json::Value *parent, const string &strDes);

    enum NODE_MODE
    {
        MODE_NONE,
        MODE_R,
        MODE_W,
        MODE_RW
    };

    template <typename T, int n>
    hl::json::Value &AddMemberRange(ApiNode<T, n> &node, hl::json::Value *parent = NULL, const string &strDes = string(),
                                    const string &strUnit = string(), NODE_MODE mode = MODE_NONE, bool bAddNodeRange = true,
                                    bool bAddNodeDefValue = false, bool bAddNodeFDDefVal = false, const string &strReadOnly = string(),
                                    const string &DefaultDes = string(), bool bAddFullColorDefValue = false,
                                    const string &strChnLinkage = string(), bool bAddNodeSingleDefVal = false,
                                    bool bShowDisable = false);

    template <typename T, int n>
    hl::json::Value &AddMemberRange(ApiArrayNode &node, ApiNode<T, n> &item, hl::json::Value *parent = NULL, const string &strDes = string(),
                                    const string &strUnit = string(), bool bAddNodeRange = true, bool bAddNodeSingleDefVal = false, bool bShowDisable = false);

    template <typename T, int n>
    hl::json::Value &AddItemsMemberRange(ApiNode<T, n> &node, hl::json::Value *parent, const string &strDes = string(),
                                         const string &strUnit = string(), NODE_MODE mode = MODE_NONE, bool bAddNodeRange = true,
                                         bool bAddNodeDefValue = false, bool bAddNodeFDDefValue = false, const string &strReadOnly = string(),
                                         const string &DefaultDes = string(), bool bAddFullColorDefValue = false,
                                         const string &strChnLinkage = string(), bool bAddNodeSingleDefVal = false, bool bShowDisable = false);

    template <typename T, int n>
    hl::json::Value &AddItemsMemberRange(ApiArrayNode &node, ApiNode<T, n> &item, hl::json::Value *parent, const string &strDes = string(),
                                         const string &strUnit = string(), bool bAddNodeRange = true, bool bAddNodeSingleDefVal = false, bool bShowDisable = false);

    hl::json::Value &AddItemsMemberRange(hl::json::Value &node, hl::json::Value *parent);

    template <typename T, int n>
    hl::json::Value &AddButtonRang(ApiNode<T, n> &node, hl::json::Value *parent = NULL,
                                   const string &strDes = string(), bool isDisplay = false);

    template <typename T, int n>
    hl::json::Value &AddMemberValueRange(ApiNode<T, n> &node, int min, int max, hl::json::Value *parent, bool bAddNodeDefValue = false);

    template <typename T, int n>
    hl::json::Value &AddMemberValueRange(ApiNode<T, n> &node, hl::json::Value &value, hl::json::Value *parent);

    template <typename T, int n>
    bool AddMember(ApiNode<T, n> &node, float value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool AddMember(ApiNode<T, n> &node, double value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool AddMember(ApiNode<T, n> &node, int value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool AddMember(ApiNode<T, n> &node, unsigned int value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool AddMember(ApiNode<T, n> &node, long long value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool AddMember(ApiNode<T, n> &node, unsigned long long value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool AddMember(ApiNode<T, n> &node, string &value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    hl::json::Value &AddMember(ApiNode<T, n> &node, hl::json::Value &value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool AddMember(ApiArrayNode &node, ApiNode<T, n> &item, hl::json::Value &value, hl::json::Value *parent = NULL);

    bool AddReasonMember(string &strReason, hl::json::Value *parent = NULL);

    void MutualFuncObjList(string strChn, string strReason, string confiFun, int funOn, bool bIntType, hl::json::Value &jvListObj)
    {
        jvListObj.SetObject();

        jvListObj.AddMember("channel", strChn, mDoc.GetAllocator());
        jvListObj.AddMember("error_code", confiFun, mDoc.GetAllocator());
        jvListObj.AddMember("reason", strReason, mDoc.GetAllocator());

        hl::json::Value mutualArray(hl::json::kArrayType);

        if (bIntType)
        {
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_PID))
                mutualArray.PushBack("PID", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_SOD))
                mutualArray.PushBack("SOD", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_LCD))
                mutualArray.PushBack("LCD", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_DLPD))
                mutualArray.PushBack("PD&VD", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_DLFD))
                mutualArray.PushBack("FD", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_CC))
                mutualArray.PushBack("CC", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_CD))
                mutualArray.PushBack("CD", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_QD))
                mutualArray.PushBack("QD", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_LPD))
                mutualArray.PushBack("LPD", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_HEATMAP))
                mutualArray.PushBack("HM", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_INTRUSION))
                mutualArray.PushBack("Intrusion", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_REGIONENTRANCE))
                mutualArray.PushBack("Region Entrance", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_REGIONEXITING))
                mutualArray.PushBack("Region Exiting", mDoc.GetAllocator());
			if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_SMD))
                mutualArray.PushBack("SMD", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, E_INT_CONTROL_MULTITYPE))
                mutualArray.PushBack("MULTITYPE", mDoc.GetAllocator());
        }
        else
        {
        	if (CHK_BIT_UNINT(&funOn, 20))
                mutualArray.PushBack("Defog mode", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 21))
                mutualArray.PushBack("(D)WDR", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 22))
                mutualArray.PushBack("AI Function", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 23))
                mutualArray.PushBack("ETR(NVR) switch", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 24))
                mutualArray.PushBack("Shutter Manual", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 25))
                mutualArray.PushBack("LPD Enhance", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 26))
                mutualArray.PushBack("Exposure Compensation", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 27))
                mutualArray.PushBack("Server Config ->Http Listening ->Enable", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 28))
                mutualArray.PushBack("ROI", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 29))
                mutualArray.PushBack("Corridor Mode", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 30))
                mutualArray.PushBack("H264+/H265+", mDoc.GetAllocator());
            if (CHK_BIT_UNINT(&funOn, 31))
                mutualArray.PushBack("AI Function", mDoc.GetAllocator());
        }

        jvListObj.AddMember("mutual_array", mutualArray, mDoc.GetAllocator());
    }

    template <typename T, int n>
    bool AddChnPartFailedMember(ApiFixedNode<T, n> &node, int chn, string errorcode);
    template <typename T, int n>
    void SetRespondForMutualFunc(int s32Chn, ApiFixedNode<T, n> &node, int result, string strReason,
                                 string errorcode, string confiFun = "", int funOn = 0, bool bIntType = false, int httpCode = 400);
    template <typename T, int n>
    void SetRespondForMutualFunc(ApiFixedNode<T, n> &node, int result, string strReason,
                                 string errorcode, string confiFun = "", std::map<int, int> funOn = {}, bool bIntType = true, int httpCode = 400);

    bool HasChnPartFailed() { return mbChnPartFailed; }

    hl::json::Value &FindRespondMember(const string &strKey, bool &bFind, hl::json::Value *parent = NULL);
    template <typename T, int n>
    hl::json::Value &FindRespondMember(ApiNode<T, n> &node, bool &bFind, hl::json::Value *parent = NULL);

    const hl::json::Value &FindDataMember(const hl::json::Value &v) const;

    template <typename T, int n>
    bool FindMember(ApiNode<T, n> &node, int &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiNode<T, n> &node, unsigned int &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiNode<T, n> &node, long long &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiNode<T, n> &node, unsigned long long &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiNode<T, n> &node, string &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiNode<T, n> &node, float &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiNode<T, n> &node, double &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiNode<T, n> &node, char *value, RS_U32 valueLen, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<int> &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<unsigned int> &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<long long> &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<unsigned long long> &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<string> &value, const hl::json::Value *parent = NULL);
    const hl::json::Value &FindMember(const string &strKey, bool &bFind, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    const hl::json::Value &FindMember(ApiNode<T, n> &node, bool &bFind, const hl::json::Value *parent = NULL);
    void addsubType(int subType) { msubType2 = subType; }
    void changeType(int type) { msubType = type; }
    void setlogchn(int chn) { SET_BIT(&mLogchn, chn); }
    void ReportMsg(const string &srReason, const string &srCode, const string &srType);
    void SetAiPushSnap(AiTools::SDocument &d) { AiPushSnap = d; }
    bool isSubscribe() { return isSubscribePush; }

    void setSubscribePush(bool value) { isSubscribePush = value; }
    bool isEventPush() { return isEventpush; }
    bool EventPushNodata;

private:
    template <typename T, int n>
    bool addFloatMember(ApiNode<T, n> &node, float value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool addDoubleMember(ApiNode<T, n> &node, double value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool addIntMember(ApiNode<T, n> &node, long long value, hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool addUintMember(ApiNode<T, n> &node, unsigned long long value, hl::json::Value *parent = NULL);
    template <typename T>
    hl::json::Value &addMember(const string &strKey, T value, hl::json::Value *parent = NULL);
    hl::json::Value &addMember(const string &strKey, hl::json::Value &value, hl::json::Value *parent = NULL);

    template <typename T, int n>
    bool findBoolMember(ApiNode<T, n> &node, int &value, const hl::json::Value *parent = NULL);
    template <typename T, int n>
    bool findFixedMember(ApiNode<T, n> &node, int &value, const hl::json::Value *parent = NULL);

    bool getBoolValue(const hl::json::Value &jsValue, int &value);
    template <typename T, int n>
    int getFixedValue(ApiNode<T, n> &node, const hl::json::Value &jsValue, int &value);

protected:
    hl::json::document mDoc;
    hl::json::Value mData;
    const hl::json::Value &mRevValue;
    const web::reply_handle_type &mHandle;
    std::map<std::string, std::string> mAddHead;

private:
    bool mbValid;
    // float mCustVersion;
    bool mbInvalidMember;
    string mStrInvalidMember;
    int miValidMember;
    bool mbChnPartFailed;
    unsigned int mCode;
    string mUser;
    string mIp;
    int mMainType;
    int msubType;
    int msubType2;
    int mLogchn;
    bool mWritelog;
    bool mReply;
    AiTools::SDocument AiPushSnap; 
    bool isSubscribePush;
    bool isEventpush;
};

template <typename T>
hl::json::Value &AutoReply::addMember(const string &strKey, T value, hl::json::Value *parent)
{
    if (typeid(T) == typeid(string))
    {
        string str = boost::lexical_cast<string>(value);
        rapidjson::Value strValue(rapidjson::kStringType);
        strValue.SetString(str.c_str(), str.length(), mDoc.GetAllocator());
        return addMember(strKey, strValue, parent);
    }
    else if (typeid(T) == typeid(bool))
    {
        bool bValue = boost::lexical_cast<bool>(value);
        if (!bValue)
        {
            hl::json::Value falseValue(rapidjson::kFalseType);
            return addMember(strKey, falseValue, parent);
        }
        else
        {
            hl::json::Value trueValue(rapidjson::kTrueType);
            return addMember(strKey, trueValue, parent);
        }
    }
    else
    {
        rapidjson::Value intValue(rapidjson::kNumberType);

        if (typeid(T) == typeid(char) || typeid(T) == typeid(short) || typeid(T) == typeid(int))
        {
            intValue.SetInt(boost::lexical_cast<int>(value));
        }
        else if (typeid(T) == typeid(unsigned char) || typeid(T) == typeid(unsigned short) || typeid(T) == typeid(unsigned int))
        {
            intValue.SetUint(boost::lexical_cast<unsigned int>(value));
        }
        else if (typeid(T) == typeid(long long))
        {
            intValue.SetInt64(boost::lexical_cast<long long>(value));
        }
        else if (typeid(T) == typeid(unsigned long long))
        {
            intValue.SetUint64(boost::lexical_cast<unsigned long long>(value));
        }
        else if (typeid(T) == typeid(double))
        {
            intValue.SetDouble(boost::lexical_cast<double>(value));
        }
        else if (typeid(T) == typeid(float))
        {
            intValue.SetFloat(boost::lexical_cast<float>(value));
        }
        return addMember(strKey, intValue, parent);
    }
}

template <typename T, int n>
hl::json::Value &AutoReply::AddMemberRange(ApiNode<T, n> &node, hl::json::Value *parent, const string &strDes, const string &strUnit, NODE_MODE mode, bool bAddNodeRange, bool bAddNodeDefValue, bool bAddNodeFDDefVal, const string &strReadOnly, const string &DefaultDes, bool bAddFullColorDefValue, const string &strChnLinkage, bool bAddNodeSingleDefVal, bool bShowDisable)
{
    bool bChange = false;
    hl::json::Value *pObj = NULL;
    boost::shared_ptr<hl::json::Value> obj = boost::make_shared<hl::json::Value>();
    if (parent != NULL && node.ObjName().empty() && parent->IsObject())
    {
        pObj = parent;
        bChange = true;
    }
    else
    {
        obj->SetObject();
        pObj = obj.get();
    }

    AddDescription(pObj, strDes);
    AddChnLinkage(pObj, strChnLinkage);
    AddReadOnlytion(pObj, strReadOnly);
    AddDefaultNametion(pObj, DefaultDes);

    if (node.IsUseObject() && node.ObjName().empty())
        return addMember(node.ObjName(), *pObj, parent);

    string str;
    hl::json::Value strType(rapidjson::kStringType);
    if (node.IsUseObject())
    {
        str = "object";
    }
    else if (node.IsUseArray())
    {
        str = "array";
    }
    else if (node.IsUseBool())
    {
        str = "bool";
    }
    else
    {
        if (node.IsString())
            str = "string";
        else if (node.IsInt())
        {
            if (typeid(T) == typeid(char))
            {
                str = "int8";
            }
            else if (typeid(T) == typeid(unsigned char))
            {
                str = "uint8";
            }
            else if (typeid(T) == typeid(short))
            {
                str = "int16";
            }
            else if (typeid(T) == typeid(unsigned short))
            {
                str = "uint16";
            }
            else if (typeid(T) == typeid(int))
            {
                str = "int32";
            }
            else if (typeid(T) == typeid(unsigned int))
            {
                str = "uint32";
            }
            else if (typeid(T) == typeid(float))
            {
                str = "float";
            }
            else if (typeid(T) == typeid(long long))
            {
                str = "int64";
            }
            else if (typeid(T) == typeid(unsigned long long))
            {
                str = "uint64";
            }
            else if (typeid(T) == typeid(double))
            {
                str = "double";
            }
        }
    }

    strType.SetString(str.c_str(), str.length(), mDoc.GetAllocator());
    pObj->AddMember("type", strType, mDoc.GetAllocator());

    if (!node.IsUseObject() && !node.IsUseArray())
    {
        if (mode == MODE_R)
        {
            pObj->AddMember("mode", "r", mDoc.GetAllocator());
        }
        else if (mode == MODE_W)
        {
            pObj->AddMember("mode", "w", mDoc.GetAllocator());
        }
        else if (mode == MODE_RW)
        {
            pObj->AddMember("mode", "rw", mDoc.GetAllocator());
        }
    }

    if (strUnit.length() != 0)
    {
        hl::json::Value strUt(rapidjson::kStringType);
        strUt.SetString(strUnit.c_str(), strUnit.length(), mDoc.GetAllocator());
        pObj->AddMember("unit", strUt, mDoc.GetAllocator());
    }

    if (node.IsUseFixed())
    {
        if (bAddNodeRange)
        {
            hl::json::Value objectArray(rapidjson::kArrayType);
            for (int i = 0; i < node.GetUseCount(); ++i)
            {
                T dstValue;
                if (node.GetDstValueByIndex(i, dstValue))
                {
                    if (node.IsString())
                    {
                        hl::json::Value strValue(rapidjson::kStringType);
                        string str = boost::lexical_cast<string>(dstValue);
                        strValue.SetString(str.c_str(), str.length(), mDoc.GetAllocator());
                        objectArray.PushBack(strValue, mDoc.GetAllocator());
                    }
                    if (node.IsInt())
                        objectArray.PushBack(boost::lexical_cast<int>(dstValue), mDoc.GetAllocator()); //
                }
            }
            pObj->AddMember("items", objectArray, mDoc.GetAllocator());
            if (bShowDisable)
            {
                pObj->AddMember("show_disable", bShowDisable, mDoc.GetAllocator());
            }
            
            if (bAddNodeDefValue)
            {
                pObj->AddMember("default_value", node.GetDefaultValue(), mDoc.GetAllocator());
            }
            if (bAddFullColorDefValue)
            {
                pObj->AddMember("default_value_fullcolor", node.GetDefaultValue(), mDoc.GetAllocator());
            }
        }
        if (!bChange)
            return addMember(node.ObjName(), *pObj, parent);
    }
    else if (node.IsUseRange())
    {
        if (bAddNodeRange)
        {
            if (node.IsString())
            {
                if (node.GetMinSize() == node.GetMaxSize())
                {
                    pObj->AddMember("len", node.GetMinSize(), mDoc.GetAllocator());
                }
                else
                {
                    pObj->AddMember("min_len", node.GetMinSize(), mDoc.GetAllocator());
                    pObj->AddMember("max_len", node.GetMaxSize(), mDoc.GetAllocator());
                }
            }
            else if (node.IsInt())
            {
                pObj->AddMember("min", node.GetMin(), mDoc.GetAllocator());
                pObj->AddMember("max", node.GetMax(), mDoc.GetAllocator());
            }

            if (bAddNodeDefValue)
                pObj->AddMember("default_value", node.GetDefaultValue(), mDoc.GetAllocator());

#ifdef _UI_5_0_
            if (bAddNodeFDDefVal)
            {
                pObj->AddMember("default_value_frontal", node.GetFDFrontalDefaultValue(), mDoc.GetAllocator());
                pObj->AddMember("default_value_multi", node.GetFDMultiDefaultValue(), mDoc.GetAllocator());
            }
#endif
        }
        if (!bChange)
            return addMember(node.ObjName(), *pObj, parent);
    }
    else if (node.IsUseBool() && !bChange)
    {
        return addMember(node.ObjName(), *pObj, parent);
    }
    else if (node.IsUseArray())
    {
        if (bAddNodeRange)
        {
            if (node.GetMinSize() == node.GetMaxSize())
            {
                pObj->AddMember("size", node.GetMinSize(), mDoc.GetAllocator());
            }
            else
            {
                pObj->AddMember("min_size", node.GetMinSize(), mDoc.GetAllocator());
                pObj->AddMember("max_size", node.GetMaxSize(), mDoc.GetAllocator());
            }
            if (bAddNodeSingleDefVal)
            {
                pObj->AddMember("single", node.GetSingleDefaultValue(), mDoc.GetAllocator());
            }
        }
        hl::json::Value obj2(rapidjson::kArrayType);
        pObj->AddMember("items", obj2, mDoc.GetAllocator());
        if (!bChange)
            return addMember(node.ObjName(), *pObj, parent);
    }
    else if (node.IsUseObject())
    {
        hl::json::Value obj2(rapidjson::kObjectType);
        pObj->AddMember("items", obj2, mDoc.GetAllocator());
        if (!bChange)
            return addMember(node.ObjName(), *pObj, parent);
    }
    if (bChange)
        return *pObj;
    // return mDoc;
    return mData;
}

template <typename T, int n>
hl::json::Value &AutoReply::AddMemberRange(ApiArrayNode &node, ApiNode<T, n> &item, hl::json::Value *parent, const string &strDes, const string &strUnit, bool bAddNodeRange, bool bAddNodeSingleDefVal, bool bShowDisable)
{
    if (!node.IsUseArray())
        // return mDoc;
        return mData;

    hl::json::Value obj(rapidjson::kObjectType);

    AddDescription(&obj, strDes);

    string str = "array";
    hl::json::Value strType(rapidjson::kStringType);
    strType.SetString(str.c_str(), str.length(), mDoc.GetAllocator());
    obj.AddMember("type", strType, mDoc.GetAllocator());

    if (strUnit.length() != 0)
    {
        hl::json::Value strUt(rapidjson::kStringType);
        strUt.SetString(strUnit.c_str(), strUnit.length(), mDoc.GetAllocator());
        obj.AddMember("unit", strUt, mDoc.GetAllocator());
    }

    if (node.IsUseArray())
    {
        if (bAddNodeRange)
        {
            if (node.GetMinSize() == node.GetMaxSize())
            {
                obj.AddMember("size", node.GetMinSize(), mDoc.GetAllocator());
            }
            else
            {
                obj.AddMember("min_size", node.GetMinSize(), mDoc.GetAllocator());
                obj.AddMember("max_size", node.GetMaxSize(), mDoc.GetAllocator());
            }
            if (bAddNodeSingleDefVal)
            {
                obj.AddMember("single", node.GetSingleDefaultValue(), mDoc.GetAllocator());
            }
        }

        hl::json::Value obj2(rapidjson::kObjectType);
        obj.AddMember("items", obj2, mDoc.GetAllocator());
        hl::json::Value &objArray = addMember(node.ObjName(), obj, parent);

        if (item.IsUseObject())
            return objArray["items"];
        else
            return AddItemsMemberRange(item, &objArray);
    }
    // return mDoc;
    return mData;
}

template <typename T, int n>
hl::json::Value &AutoReply::AddButtonRang(ApiNode<T, n> &node, hl::json::Value *parent,
                                          const string &strDes, bool isDisplay)
{
    bool bChange = false;
    hl::json::Value *pObj = NULL;
    boost::shared_ptr<hl::json::Value> obj = boost::make_shared<hl::json::Value>();
    if (parent != NULL && parent->IsObject() && node.ObjName().empty())
    {
        pObj = parent;
        bChange = true;
    }
    else
    {
        obj->SetObject();
        pObj = obj.get();
    }

    AddDescription(pObj, strDes);
    pObj->AddMember("type", "button", mDoc.GetAllocator());

    if (isDisplay)
    {
        hl::json::Value bVal(rapidjson::kTrueType);
        addMember("display", bVal, pObj);
    }
    else
    {
        hl::json::Value bVal(rapidjson::kFalseType);
        addMember("display", bVal, pObj);
    }

    if (!bChange)
    {
        return addMember(node.ObjName(), *pObj, NULL);
    }

    if (bChange)
        return *pObj;
    return mData;
}

template <typename T, int n>
hl::json::Value &AutoReply::AddItemsMemberRange(ApiNode<T, n> &node, hl::json::Value *parent, const string &strDes, const string &strUnit, NODE_MODE mode, bool bAddNodeRange, bool bAddNodeDefValue, bool bAddNodeFDDefValue, const string &strReadOnly, const string &DefaultDes, bool bAddFullColorDefValue, const string &strChnLinkage, bool bAddNodeSingleDefVal, bool bShowDisable)
{
    if (parent != NULL && parent->HasMember("items"))
    {
        hl::json::Value &items = (*parent)["items"];
        return AddMemberRange(node, &items, strDes, strUnit, mode, bAddNodeRange, bAddNodeDefValue, bAddNodeFDDefValue, strReadOnly, DefaultDes, bAddFullColorDefValue, strChnLinkage, bAddNodeSingleDefVal, bShowDisable);
    }
    return mData;
}

template <typename T, int n>
hl::json::Value &AutoReply::AddItemsMemberRange(ApiArrayNode &node, ApiNode<T, n> &item, hl::json::Value *parent, const string &strDes, const string &strUnit, bool bAddNodeRange, bool bAddNodeSingleDefVal, bool bShowDisable)
{
    if (parent != NULL && parent->HasMember("items"))
    {
        hl::json::Value &items = (*parent)["items"];
        return AddMemberRange(node, item, &items, strDes, strUnit, bAddNodeRange, bAddNodeSingleDefVal, bShowDisable);
    }
    return mData;
}

template <typename T, int n>
hl::json::Value &AutoReply::AddMemberValueRange(ApiNode<T, n> &node, int min, int max, hl::json::Value *parent, bool bAddNodeDefValue)
{
    if (parent != NULL)
    {
        hl::json::Value *pRange = NULL;
        if (parent->HasMember("ranges"))
        {
            pRange = &((*parent)["ranges"]);
        }
        else
        {
            hl::json::Value objectArray(rapidjson::kArrayType);
            parent->AddMember("ranges", objectArray, mDoc.GetAllocator());
            pRange = &((*parent)["ranges"]);
        }

        if (pRange != NULL && pRange->IsArray())
        {
            hl::json::Value obj(rapidjson::kObjectType);
            if (node.IsString())
            {
                if (min == max)
                {
                    obj.AddMember("len", min, mDoc.GetAllocator());
                }
                else
                {
                    obj.AddMember("min_len", min, mDoc.GetAllocator());
                    obj.AddMember("max_len", max, mDoc.GetAllocator());
                }
            }
            else if (node.IsInt())
            {
                obj.AddMember("min", min, mDoc.GetAllocator());
                obj.AddMember("max", max, mDoc.GetAllocator());
            }

            if (bAddNodeDefValue)
                obj.AddMember("default_value", node.GetDefaultValue(), mDoc.GetAllocator());
            pRange->PushBack(obj, mDoc.GetAllocator());
            return *pRange;
        }
    }
    // return mDoc;
    return mData;
}

template <typename T, int n>
hl::json::Value &AutoReply::AddMemberValueRange(ApiNode<T, n> &node, hl::json::Value &value, hl::json::Value *parent)
{
    if (parent != NULL)
    {
        hl::json::Value *pRange = NULL;
        if (parent->HasMember("ranges"))
        {
            pRange = &((*parent)["ranges"]);
        }
        else
        {
            hl::json::Value objectArray(rapidjson::kArrayType);
            parent->AddMember("ranges", objectArray, mDoc.GetAllocator());
            pRange = &((*parent)["ranges"]);
        }

        if (pRange != NULL && pRange->IsArray())
        {
            pRange->PushBack(value, mDoc.GetAllocator());
            return *pRange;
        }
    }
    // return mDoc;
    return mData;
}

template <typename T, int n>
bool AutoReply::AddMember(ApiNode<T, n> &node, float value, hl::json::Value *parent)
{
    return addFloatMember(node, value, parent);
}

template <typename T, int n>
bool AutoReply::AddMember(ApiNode<T, n> &node, double value, hl::json::Value *parent)
{
    return addDoubleMember(node, value, parent);
}

template <typename T, int n>
bool AutoReply::AddMember(ApiNode<T, n> &node, int value, hl::json::Value *parent)
{
    return addIntMember(node, value, parent);
}

template <typename T, int n>
bool AutoReply::AddMember(ApiNode<T, n> &node, unsigned int value, hl::json::Value *parent)
{
    return addUintMember(node, value, parent);
}

template <typename T, int n>
bool AutoReply::AddMember(ApiNode<T, n> &node, long long value, hl::json::Value *parent)
{
    return addIntMember(node, value, parent);
}

template <typename T, int n>
bool AutoReply::AddMember(ApiNode<T, n> &node, unsigned long long value, hl::json::Value *parent)
{
    return addUintMember(node, value, parent);
}

template <typename T, int n>
bool AutoReply::addFloatMember(ApiNode<T, n> &node, float value, hl::json::Value *parent)
{
    if (node.IsUseBool())
    {
        if (value == 0 || value == 1)
        {
            addMember(node.ObjName(), value == 0 ? false : true, parent);
            return true;
        }
    }
    else
    {
        if (node.IsUseFixed())
        {
            T dst;
            if (node.GetDstValue((int)value, dst) && node.IsValid(dst))
            {
                addMember(node.ObjName(), dst, parent);
                return true;
            }
        }
        else
        {
            if (node.IsValid(boost::lexical_cast<T>(value)))
            {
                addMember(node.ObjName(), value, parent);
                return true;
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::addDoubleMember(ApiNode<T, n> &node, double value, hl::json::Value *parent)
{
    if (node.IsUseBool())
    {
        if (value == 0 || value == 1)
        {
            addMember(node.ObjName(), value == 0 ? false : true, parent);
            return true;
        }
    }
    else
    {
        if (node.IsUseFixed())
        {
            T dst;
            if (node.GetDstValue((int)value, dst) && node.IsValid(dst))
            {
                addMember(node.ObjName(), dst, parent);
                return true;
            }
        }
        else
        {
            if (node.IsValid(boost::lexical_cast<T>(value)))
            {
                addMember(node.ObjName(), value, parent);
                return true;
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::addIntMember(ApiNode<T, n> &node, long long value, hl::json::Value *parent)
{
    if (node.IsUseBool())
    {
        if (value == 0 || value == 1)
        {
            addMember(node.ObjName(), value == 0 ? false : true, parent);
            return true;
        }
    }
    else
    {
        if (node.IsUseFixed())
        {
            T dst;
            if (node.GetDstValue((int)value, dst) && node.IsValid(dst))
            {
                addMember(node.ObjName(), dst, parent);
                return true;
            }
        }
        else
        {
            if (node.IsValid(boost::lexical_cast<T>(value)))
            {
                addMember(node.ObjName(), value, parent);
                return true;
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::addUintMember(ApiNode<T, n> &node, unsigned long long value, hl::json::Value *parent)
{
    if (node.IsUseBool())
    {
        if (value == 0 || value == 1)
        {
            addMember(node.ObjName(), value == 0 ? false : true, parent);
            return true;
        }
    }
    else
    {
        if (node.IsUseFixed())
        {
            T dst;
            if (node.GetDstValue((int)value, dst) && node.IsValid(dst))
            {
                addMember(node.ObjName(), dst, parent);
                return true;
            }
        }
        else
        {
            if (node.IsValid(boost::lexical_cast<T>(value)))
            {
                addMember(node.ObjName(), value, parent);
                return true;
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::AddMember(ApiNode<T, n> &node, string &value, hl::json::Value *parent)
{
    if (node.IsUseRange() || (typeid(T) == typeid(string)))
    {
        if (node.IsValid(boost::lexical_cast<T>(value)))
        {
            addMember(node.ObjName(), value, parent);
            return true;
        }
    }
    return false;
}

template <typename T, int n>
hl::json::Value &AutoReply::AddMember(ApiNode<T, n> &node, hl::json::Value &value, hl::json::Value *parent)
{
    return addMember(node.ObjName(), value, parent);
}

template <typename T, int n>
bool AutoReply::AddMember(ApiArrayNode &node, ApiNode<T, n> &item, hl::json::Value &value, hl::json::Value *parent)
{
    int itemCnt = 0;
    if (node.IsUseArray())
    {
        if (value.IsArray())
        {
            int len = value.Size();
            for (int i = 0; i != len; ++i)
            {
                if (item.IsInt() && value[i].IsInt() && !item.IsValid(boost::lexical_cast<T>(value[i].GetInt())))
                {
                    return false;
                }

                if (item.IsString() && value[i].IsString() && !item.IsValid(boost::lexical_cast<T>(value[i].GetString())))
                {
                    return false;
                }

                itemCnt++;
            }
        }
        else
        {
            if (item.IsInt() && value.IsInt() && !item.IsValid(boost::lexical_cast<T>(value.GetInt())))
            {
                return false;
            }

            if (item.IsString() && value.IsString() && !item.IsValid(boost::lexical_cast<T>(value.GetString())))
            {
                return false;
            }

            itemCnt++;
        }
        if (node.IsValid(itemCnt))
        {
            bool bFind = RS_FALSE;
            hl::json::Value &objValue = FindRespondMember(node, bFind, parent);
            if (bFind)
            {
                addMember(node.ObjName(), value, &objValue);
            }
            else
            {
                if (value.IsArray())
                {
                    addMember(node.ObjName(), value, parent);
                }
                else
                {
                    hl::json::Value objArray(hl::json::kArrayType);
                    objArray.PushBack(value, mDoc.GetAllocator());
                    addMember(node.ObjName(), objArray, parent);
                }
            }
        }
        return true;
    }
    return false;
}

template <typename T, int n>
bool AutoReply::AddChnPartFailedMember(ApiFixedNode<T, n> &node, int chn, string errorcode)
{
    if (node.IsUseFixed() && node.IsString())
    {
        string channel;
        if (!node.GetDstValue(chn, channel))
            return false;

        BOOST_AUTO(chErrorCode, mDoc.FindMember("ch_error_code"));
        if (chErrorCode != mDoc.MemberEnd() && chErrorCode->value.IsArray())
        {
            hl::json::Value &chErrorCode = mDoc["ch_error_code"];
            hl::json::Value obj(hl::json::kObjectType);
            obj.AddMember("error_code", errorcode, mDoc.GetAllocator());
            obj.AddMember("channel", channel, mDoc.GetAllocator());
            chErrorCode.PushBack(obj, mDoc.GetAllocator());
        }
        else
        {
            hl::json::Value objArray(hl::json::kArrayType);
            hl::json::Value obj(hl::json::kObjectType);
            obj.AddMember("error_code", errorcode, mDoc.GetAllocator());
            obj.AddMember("channel", channel, mDoc.GetAllocator());
            objArray.PushBack(obj, mDoc.GetAllocator());
            mDoc.AddMember("ch_error_code", objArray, mDoc.GetAllocator());
        }

        mbChnPartFailed = true;
        return true;
    }

    return false;
}

template <typename T, int n>
void AutoReply::SetRespondForMutualFunc(ApiFixedNode<T, n> &node, int result, string strReason, string errorcode, string confiFun, std::map<int, int> funOn, bool bIntType, int httpCode)
{
    if (result == 1)
    {
        SetHttpCodeRespond(200);
        mDoc.AddMember("result", "success", mDoc.GetAllocator());
    }
    else
    {
        SetHttpCodeRespond(httpCode);
        mDoc.AddMember("result", "failed", mDoc.GetAllocator());
        mDoc.AddMember("channel_max", MAX_CHN_NUM, mDoc.GetAllocator());
        if (!errorcode.empty())
        {
            mDoc.AddMember("error_code", errorcode, mDoc.GetAllocator());
        }
        if (!mStrInvalidMember.empty())
        {
            string strTmp = strReason + " (" + mStrInvalidMember.substr(0, mStrInvalidMember.length() - 1) + ")";
            mDoc.AddMember("reason", strTmp, mDoc.GetAllocator());
        }
        else
        {
            hl::json::Value objArray(hl::json::kArrayType);

            for (auto iter = funOn.begin(); iter != funOn.end(); iter++)
            {
                hl::json::Value jvListObj(hl::json::kObjectType);
                string strChn;
                if (!node.GetDstValue(iter->first, strChn))
                {
                    strChn = "CH1";
                }
                MutualFuncObjList(strChn, strReason, confiFun, iter->second, bIntType, jvListObj);
                objArray.PushBack(jvListObj, mDoc.GetAllocator());
            }

            mDoc.AddMember("ch_error_code", objArray, mDoc.GetAllocator());
        }
    }
}

template <typename T, int n>
void AutoReply::SetRespondForMutualFunc(int s32Chn, ApiFixedNode<T, n> &node, int result, string strReason, string errorcode, string confiFun, int funOn, bool bIntType, int httpCode)
{
    if (result == 1)
    {
        SetHttpCodeRespond(200);
        mDoc.AddMember("result", "success", mDoc.GetAllocator());
    }
    else
    {
        SetHttpCodeRespond(httpCode);
        mDoc.AddMember("result", "failed", mDoc.GetAllocator());
        mDoc.AddMember("channel_max", MAX_CHN_NUM, mDoc.GetAllocator());
        if (!errorcode.empty())
        {
            mDoc.AddMember("error_code", errorcode, mDoc.GetAllocator());
        }
        if (!mStrInvalidMember.empty())
        {
            string strTmp = strReason + " (" + mStrInvalidMember.substr(0, mStrInvalidMember.length() - 1) + ")";
            mDoc.AddMember("reason", strTmp, mDoc.GetAllocator());
        }
        else
        {
            hl::json::Value objArray(hl::json::kArrayType);

            hl::json::Value jvListObj(hl::json::kObjectType);
            string strChn;
            if (!node.GetDstValue(s32Chn, strChn))
            {
                strChn = "CH1";
            }
            MutualFuncObjList(strChn, strReason, confiFun, funOn, bIntType, jvListObj);
            objArray.PushBack(jvListObj, mDoc.GetAllocator());

            mDoc.AddMember("ch_error_code", objArray, mDoc.GetAllocator());
        }
    }
}

template <typename T, int n>
hl::json::Value &AutoReply::FindRespondMember(ApiNode<T, n> &node, bool &bFind, hl::json::Value *parent)
{
    return FindRespondMember(node.ObjName(), bFind, parent);
}

template <typename T, int n>
const hl::json::Value &AutoReply::FindMember(ApiNode<T, n> &node, bool &bFind, const hl::json::Value *parent)
{
    return FindMember(node.ObjName(), bFind, parent);
}

template <typename T, int n>
bool AutoReply::FindMember(ApiNode<T, n> &node, int &value, const hl::json::Value *parent)
{
    if (node.IsUseBool())
    {
        return findBoolMember(node, value, parent);
    }
    else if (node.IsUseFixed())
    {
        return findFixedMember(node, value, parent);
    }
    else
    {
        const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
        if (pObjParent->IsObject())
        {
            BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
            if (obj != pObjParent->MemberEnd())
            {
                if (obj->value.IsInt() && node.IsValid(boost::lexical_cast<T>(obj->value.GetInt())))
                {
                    value = obj->value.GetInt();
                    miValidMember++;
                    return true;
                }
                else
                {
                    mbInvalidMember = true;
                    if (!obj->value.IsInt())
                    {
                        if (typeid(T) == typeid(char))
                        {
                            mStrInvalidMember += "< " + (node.ObjName() + " not int8 type >,");
                        }
                        else if (typeid(T) == typeid(short))
                        {
                            mStrInvalidMember += "< " + (node.ObjName() + " not int16 type >,");
                        }
                        else if (typeid(T) == typeid(int))
                        {
                            mStrInvalidMember += "< " + (node.ObjName() + " not int32 type >,");
                        }
                    }
                    else
                    {
                        mStrInvalidMember += "< " + (node.ObjName() + " [" + boost::lexical_cast<string>(obj->value.GetInt()) + "] out of range >,");
                    }
                }
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiNode<T, n> &node, unsigned int &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            if (obj->value.IsUint() && node.IsValid(boost::lexical_cast<T>(obj->value.GetUint())))
            {
                value = obj->value.GetUint();
                miValidMember++;
                return true;
            }
            else
            {
                mbInvalidMember = true;
                if (!obj->value.IsInt())
                {
                    if (typeid(T) == typeid(unsigned char))
                    {
                        mStrInvalidMember += "< " + (node.ObjName() + " not uint8 type >,");
                    }
                    else if (typeid(T) == typeid(unsigned short))
                    {
                        mStrInvalidMember += "< " + (node.ObjName() + " not uint16 type >,");
                    }
                    else if (typeid(T) == typeid(unsigned int))
                    {
                        mStrInvalidMember += "< " + (node.ObjName() + " not uint32 type >,");
                    }
                }
                else
                {
                    mStrInvalidMember += "< " + (node.ObjName() + " [" + boost::lexical_cast<string>(obj->value.GetInt()) + "] out of range >,");
                }
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiNode<T, n> &node, long long &value, const hl::json::Value *parent)
{
    if (node.IsUseBool())
    {
        return findBoolMember(node, value, parent);
    }
    else if (node.IsUseFixed())
    {
        return findFixedMember(node, value, parent);
    }
    else
    {
        const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
        if (pObjParent->IsObject())
        {
            BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
            if (obj != pObjParent->MemberEnd())
            {
                if (obj->value.IsInt64() && node.IsValid(boost::lexical_cast<T>(obj->value.GetInt64())))
                {
                    value = obj->value.GetInt64();
                    miValidMember++;
                    return true;
                }
                else
                {
                    mbInvalidMember = true;
                    if (!obj->value.IsInt64())
                        mStrInvalidMember += "< " + (node.ObjName() + " not int64 type >,");
                    else
                        mStrInvalidMember += "< " + (node.ObjName() + " [" + boost::lexical_cast<string>(obj->value.GetInt64()) + "] out of range >,");
                }
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiNode<T, n> &node, unsigned long long &value, const hl::json::Value *parent)
{
    if (node.IsUseBool())
    {
        int nValue;
        bool ret = findBoolMember(node, nValue, parent);
        value = nValue;
        return ret;
    }
    else if (node.IsUseFixed())
    {
        int nValue;
        bool ret = findFixedMember(node, nValue, parent);
        value = nValue;
        return ret;
    }
    else
    {
        const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
        if (pObjParent->IsObject())
        {
            BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
            if (obj != pObjParent->MemberEnd())
            {
                if (obj->value.IsUint64() && node.IsValid(boost::lexical_cast<T>(obj->value.GetUint64())))
                {
                    value = obj->value.GetUint64();
                    miValidMember++;
                    return true;
                }
                else
                {
                    mbInvalidMember = true;
                    if (!obj->value.IsUint64())
                    {
                        mStrInvalidMember += "< " + (node.ObjName() + " not uint64 type >,");
                    }
                    else
                    {
                        mStrInvalidMember += "< " + (node.ObjName() + " [" + boost::lexical_cast<string>(obj->value.GetUint64()) + "] out of range >,");
                    }
                }
            }
        }
    }

    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiNode<T, n> &node, string &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            if (obj->value.IsString() && node.IsValid(obj->value.GetString()))
            {
                value = obj->value.GetString();
                miValidMember++;
                return true;
            }
            else
            {
                mbInvalidMember = true;
                if (!obj->value.IsString())
                {
                    mStrInvalidMember += "< " + (node.ObjName() + " not string type >,");
                }
                else
                {
                    mStrInvalidMember += "< " + (node.ObjName() + " [" + obj->value.GetString() + "] illegal string length >,");
                }
            }
        }
    }

    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiNode<T, n> &node, float &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            if (obj->value.IsFloat() && node.IsValid(boost::lexical_cast<T>(obj->value.GetFloat())))
            {
                value = obj->value.GetFloat();
                miValidMember++;
                return true;
            }
            else if (obj->value.IsInt() && node.IsValid(boost::lexical_cast<int>(obj->value.GetInt())))
            {
                value = obj->value.GetInt();
                miValidMember++;
                return true;
            }
            else
            {
                mbInvalidMember = true;
                if (!obj->value.IsFloat())
                {
                    if (!obj->value.IsInt())
                    {
                        mStrInvalidMember += "< " + (node.ObjName() + " not float type >,");
                    }
                }
                else
                    mStrInvalidMember += "< " + (node.ObjName() + " [" + boost::lexical_cast<string>(obj->value.GetFloat()) + "] out of range >,");
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiNode<T, n> &node, double &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            if (obj->value.IsDouble() && node.IsValid(boost::lexical_cast<T>(obj->value.GetDouble())))
            {
                value = obj->value.GetDouble();
                miValidMember++;
                return true;
            }
            else if (obj->value.IsInt() && node.IsValid(boost::lexical_cast<int>(obj->value.GetInt())))
            {
                value = obj->value.GetInt();
                miValidMember++;
                return true;
            }
            else
            {
                mbInvalidMember = true;
                if (!obj->value.IsDouble())
                {
                    if (!obj->value.IsInt())
                    {
                        mStrInvalidMember += "< " + (node.ObjName() + " not double type >,");
                    }
                }
                else
                    mStrInvalidMember += "< " + (node.ObjName() + " [" + boost::lexical_cast<string>(obj->value.GetDouble()) + "] out of range >,");
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiNode<T, n> &node, char *value, RS_U32 valueLen, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    unsigned int tlen = 0, cplen = 0;

    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            if (obj->value.IsString() && node.IsValid(obj->value.GetString()))
            {
                rs_memset_s(value, valueLen, 0, valueLen);

                tlen = strlen(obj->value.GetString());
                cplen = tlen < valueLen ? tlen : valueLen;
                rs_memcpy_s(value, valueLen, obj->value.GetString(), cplen);

                miValidMember++;
                return true;
            }
            else
            {
                mbInvalidMember = true;
                if (!obj->value.IsString())
                {
                    mStrInvalidMember += "< " + (node.ObjName() + " not string type >,");
                }
                else
                {
                    mStrInvalidMember += "< " + (node.ObjName() + " [" + obj->value.GetString() + "] illegal string length >,");
                }
            }
        }
    }

    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<int> &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            bool bError = false;
            if (obj->value.IsArray() && node.IsValid(obj->value.Size()))
            {
                int nValue;
                int len = obj->value.Size();
                for (int i = 0; i != len; ++i)
                {
                    if (item.IsUseBool())
                    {
                        if (getBoolValue(obj->value[i], nValue))
                        {
                            value.push_back(nValue);
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                    else if (item.IsUseFixed())
                    {
                        int ret = getFixedValue(item, obj->value[i], nValue);
                        if (ret == 0)
                        {
                            value.push_back(nValue);
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                    else
                    {
                        if (item.IsInt() && obj->value[i].IsInt() && item.IsValid(boost::lexical_cast<T>(obj->value[i].GetInt())))
                        {
                            value.push_back(obj->value[i].GetInt());
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                }
                if (!bError)
                {
                    miValidMember++;
                    return true;
                }
                else
                {
                    mbInvalidMember = true;
                    mStrInvalidMember += "< " + (node.ObjName() + "> ,");
                }
            }
            else
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + "> ,");
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<unsigned int> &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            bool bError = false;
            if (obj->value.IsArray() && node.IsValid(obj->value.Size()))
            {
                int nValue;
                int len = obj->value.Size();
                for (int i = 0; i != len; ++i)
                {
                    if (item.IsUseBool())
                    {
                        if (getBoolValue(obj->value[i], nValue))
                        {
                            value.push_back(nValue);
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                    else if (item.IsUseFixed())
                    {
                        int ret = getFixedValue(item, obj->value[i], nValue);
                        if (ret == 0)
                        {
                            value.push_back(nValue);
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                    else
                    {
                        if (item.IsInt() && obj->value[i].IsUint() && item.IsValid(boost::lexical_cast<T>(obj->value[i].GetUint())))
                        {
                            value.push_back(obj->value[i].GetUint());
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                }
                if (!bError)
                {
                    miValidMember++;
                    return true;
                }
                else
                {
                    mbInvalidMember = true;
                    mStrInvalidMember += "< " + (node.ObjName() + "> ,");
                }
            }
            else
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + "> ,");
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<long long> &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            bool bError = false;
            if (obj->value.IsArray() && node.IsValid(obj->value.Size()))
            {
                int nValue;
                int len = obj->value.Size();
                for (int i = 0; i != len; ++i)
                {
                    if (item.IsUseBool())
                    {
                        if (getBoolValue(obj->value[i], nValue))
                        {
                            value.push_back(nValue);
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                    else if (item.IsUseFixed())
                    {
                        int ret = getFixedValue(item, obj->value[i], nValue);
                        if (ret == 0)
                        {
                            value.push_back(nValue);
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                    else
                    {
                        if (item.IsInt() && obj->value[i].IsInt64() && item.IsValid(boost::lexical_cast<T>(obj->value[i].GetInt64())))
                        {
                            value.push_back(obj->value[i].GetInt64());
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                }
                if (!bError)
                {
                    miValidMember++;
                    return true;
                }
                else
                {
                    mbInvalidMember = true;
                    mStrInvalidMember += "< " + (node.ObjName() + "> ,");
                }
            }
            else
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + "> ,");
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<unsigned long long> &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            bool bError = false;
            if (obj->value.IsArray() && node.IsValid(obj->value.Size()))
            {
                int nValue;
                int len = obj->value.Size();
                for (int i = 0; i != len; ++i)
                {
                    if (item.IsUseBool())
                    {
                        if (getBoolValue(obj->value[i], nValue))
                        {
                            value.push_back(nValue);
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                    else if (item.IsUseFixed())
                    {
                        int ret = getFixedValue(item, obj->value[i], nValue);
                        if (ret == 0)
                        {
                            value.push_back(nValue);
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                    else
                    {
                        if (item.IsInt() && obj->value[i].IsUint64() && item.IsValid(boost::lexical_cast<T>(obj->value[i].GetUint64())))
                        {
                            value.push_back(obj->value[i].GetUint64());
                        }
                        else
                        {
                            bError = true;
                        }
                    }
                }
                if (!bError)
                {
                    miValidMember++;
                    return true;
                }
                else
                {
                    mbInvalidMember = true;
                    mStrInvalidMember += "< " + (node.ObjName() + "> ,");
                }
            }
            else
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + "> ,");
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::FindMember(ApiArrayNode &node, ApiNode<T, n> &item, list<string> &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            bool bError = false;
            if (obj->value.IsArray() && node.IsValid(obj->value.Size()) && item.IsUseRange())
            {
                int len = obj->value.Size();
                for (int i = 0; i != len; ++i)
                {
                    if (item.IsString() && item.IsValid(boost::lexical_cast<T>(obj->value[i].GetString())))
                    {
                        value.push_back(obj->value[i].GetString());
                    }
                    else
                    {
                        bError = true;
                    }
                }
                if (!bError)
                    miValidMember++;
                return true;
            }
            else
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + " >,");
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::findBoolMember(ApiNode<T, n> &node, int &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            if (node.IsUseBool())
            {
                if (getBoolValue((*pObjParent)[node.ObjName()], value))
                {
                    miValidMember++;
                    return true;
                }
                else
                {
                    mbInvalidMember = true;
                    mStrInvalidMember += "< " + (node.ObjName() + " not bool type >,");
                }
            }
        }
    }
    return false;
}

template <typename T, int n>
bool AutoReply::findFixedMember(ApiNode<T, n> &node, int &value, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(node.ObjName()));
        if (obj != pObjParent->MemberEnd())
        {
            int ret = getFixedValue(node, (*pObjParent)[node.ObjName()], value);
            if (ret == 0)
            {
                miValidMember++;
                return true;
            }
            else if (ret == -1)
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + " not string type >,");
            }
            else if (ret == -2)
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + " [" + obj->value.GetString() + "] out of range >,");
            }
            else if (ret == -3)
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + " not int32 type >,");
            }
            else if (ret == -4)
            {
                mbInvalidMember = true;
                mStrInvalidMember += "< " + (node.ObjName() + " [" + boost::lexical_cast<string>(obj->value.GetInt()) + "] out of range >,");
            }
        }
    }
    return false;
}

template <typename T, int n>
int AutoReply::getFixedValue(ApiNode<T, n> &node, const hl::json::Value &jsValue, int &value)
{
    if (node.IsUseFixed())
    {
        if (node.IsString())
        {
            if (jsValue.IsString())
            {
                const T tmp = boost::lexical_cast<T>(jsValue.GetString());
                if (node.IsValid(tmp))
                {
                    node.GetSrcValue(tmp, value);
                    return 0;
                }
                else
                {
                    return -2;
                }
            }
            else
            {
                return -1;
            }
        }
        else if (node.IsInt())
        {
            if (jsValue.IsInt())
            {
                const T tmp = boost::lexical_cast<T>(jsValue.GetInt());
                if (node.IsValid(tmp))
                {
                    node.GetSrcValue(tmp, value);
                    return 0;
                }
                else
                {
                    return -4;
                }
            }
            else
            {
                return -3;
            }
        }
    }
    return 1;
}

#endif
