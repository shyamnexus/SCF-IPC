#include <hl/singleton.h>
#include <hl/smart_buffer.h>
#include <hl/json.h>
#include <map>

#include "httpapi_intf.h"
#include "usermanage.h"
#include "timerpool.h"
#include "base64.h"
#include "netlib.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif
#include "product_category_manage.h"

AutoReply::AutoReply(const hl::json::Value &v, const web::reply_handle_type &handle, const string &user, const string &ip, int mainType, int subType, bool writelog) : mRevValue(FindDataMember(v)), mHandle(handle), mbValid(true), mbInvalidMember(false), miValidMember(0), mbChnPartFailed(false), mCode(200),
                                                                                                                                                                       mUser(user), mIp(ip), mMainType(mainType), msubType(subType), msubType2(-1), mLogchn(0), mWritelog(writelog), mReply(true)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    v.Accept(writer);
    std::string strJson = buffer.GetString();
    isSubscribePush = false;
    isEventpush = false;

    mData.SetObject();
}

AutoReply::AutoReply(const web::reply_handle_type &handle, const hl::json::Value &v) : mReply(false), isSubscribePush(true), mRevValue(v), mHandle(handle)
{
    mData.SetObject();
    isEventpush = true;
    EventPushNodata = false;
}

AutoReply::~AutoReply()
{
    if(!isEventPush())
    {
        do
        {
            std::map<std::string, std::string>::iterator it;
            if (!mReply)
                break;

            if (!mDoc.HasMember("result"))
            {
                if (HasChnPartFailed())
                    SetRespond(0, "A part of channel failed!", "part_failed", 400);
                else
                    SetRespond(1);
            }

            mDoc.AddMember("data", mData, mDoc.GetAllocator());

            boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
            rep->set_code((hl::http::reply::status_code_enum)mCode);

            hl::json::string str(mDoc);
            rep->set_content(str.data(), str.size());

            for (it = mAddHead.begin(); it != mAddHead.end(); ++it)
            {
                rep->set_header(it->first, it->second);
            }

            mHandle(rep);
        } while (0);
    }
}

bool AutoReply::IsValid(const std::string &user_name, int type)
{
    int userid = atoi(user_name.c_str());

    if (userid == MAX_USER_NUM)
    {
        return true;
    }
	
	#ifdef _SUPPORT_RS_CLOUD_
    if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
        if (userid == CLOUD_USER_INDEX)
        {
            return true;
        }
    }
	#endif
	
    if (!UserManage::isUserExist(userid)) 
    {
        SetRespond(0, "The user not exist!", "user_no_exist");
        return false;
    }
    else if (!UserManage::isUserEnabled(userid)) 
    {
        SetRespond(0, "The user not enabled!", "user_disabled");
        return false;
    }
    else if (!UserManage::instance()->judgeAuthority(userid, UserManage::UA_Login)) 
    {
        SetRespond(0, "No remote login permission!", "no_permission");
        return false;
    }

    int passwdState = UserManage::instance()->getUserPasswdState(userid);
    
    if (type != mini_http::ACTION_LoginSetPwd && 0 == userid)
    {
        if (UserManage::isUserFirstLogin(userid)) 
        {
            SetRespond(0, "This user is first login!", "first_login");
            return false;
        }
        else if (passwdState == PES_MustModify) 
        {
            SetRespond(0, "This user must force change the password!", "passwd_expired_login");
            return false;
        }
        else if (passwdState == PES_WeakRule) 
        {
            SetRespond(0, "This user must force change the password!", "passwd_weak_login");
            return false;
        }
    }

    return true; 
}

bool AutoReply::HasInValidMember()
{
    if (mbInvalidMember || miValidMember == 0)
        return true;

    return false;
}

bool AutoReply::IsRevValueValid(int type)
{
    if(type == mini_http::ACTION_SET)
    {
        return (hl::json::null_value() != mRevValue);
    }
    return true;
}

void AutoReply::AddInValidMember(const string &strReason)
{
    mbInvalidMember = true;
    mStrInvalidMember += strReason;
}

void AutoReply::SetRespond4Event(int result, string strReason, string errorcode, int httpCode, int rebootTime)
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
        if (!mStrInvalidMember.empty())
        {
            string strTmp = strReason + " (" + mStrInvalidMember.substr(0, mStrInvalidMember.length() - 1) + ")";
            mDoc.AddMember("reason", strTmp, mDoc.GetAllocator());
        }
        else
        {
            mDoc.AddMember("reason", strReason, mDoc.GetAllocator());
        }
        if (!errorcode.empty())
            mDoc.AddMember("error_code", errorcode, mDoc.GetAllocator());

        if (rebootTime != 0)
        {
            mDoc.AddMember("restart_time", rebootTime, mDoc.GetAllocator());
        }
        else
        {
            mDoc.AddMember("restart_time", 60, mDoc.GetAllocator());
        }
    }
}

void AutoReply::SetRespond(int result, string strReason, string errorcode, int httpCode)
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

        if (!mStrInvalidMember.empty())
        {
            string strTmp = strReason + " (" + mStrInvalidMember.substr(0, mStrInvalidMember.length() - 1) + ")";
            mDoc.AddMember("reason", strTmp, mDoc.GetAllocator());
        }
        else
        {
            mDoc.AddMember("reason", strReason, mDoc.GetAllocator());
        }

        if (!errorcode.empty())
        {
            mDoc.AddMember("error_code", errorcode, mDoc.GetAllocator());
        }
    }
}

void AutoReply::SetRespond(int result, string strReason, string errorcode, int httpCode, int value)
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

        if (!mStrInvalidMember.empty())
        {
            string strTmp = strReason + " (" + mStrInvalidMember.substr(0, mStrInvalidMember.length() - 1) + ")";
            mDoc.AddMember("reason", strTmp, mDoc.GetAllocator());
        }
        else
        {
            mDoc.AddMember("reason", strReason, mDoc.GetAllocator());
            mDoc.AddMember("value", value, mDoc.GetAllocator());
        }

        if (!errorcode.empty())
        {
            mDoc.AddMember("error_code", errorcode, mDoc.GetAllocator());
        }
    }
}

void AutoReply::AdderrInfo(string strKey,hl::json::Value &value)
{
	SetHttpCodeRespond(400);
	mDoc.AddMember("result", "failed", mDoc.GetAllocator());
	mDoc.AddMember("type_source_err", value, mDoc.GetAllocator());
}


hl::json::Value &AutoReply::addMember(const string &strKey, hl::json::Value &value, hl::json::Value *parent)
{
    rapidjson::Value strObj(rapidjson::kStringType);
    strObj.SetString(strKey.c_str(), strKey.length(), mDoc.GetAllocator());
    if (parent != NULL)
    {
        if (parent->IsArray())
        {
            parent->PushBack(value, mDoc.GetAllocator());
            return (*parent)[parent->Size() - 1];
        }
        else
        {
            parent->AddMember(strObj, value, mDoc.GetAllocator());
            return (*parent)[strKey];
        }
    }
    else
    {
        mData.AddMember(strObj, value, mDoc.GetAllocator());
        return mData[strKey];
    }
    return mData;
}

hl::json::Value &AutoReply::AddDescription(hl::json::Value *parent, const string &strDes)
{
    if (parent != NULL && strDes.length() != 0)
    {
        hl::json::Value strDescription(rapidjson::kStringType);
        strDescription.SetString(strDes.c_str(), strDes.length(), mDoc.GetAllocator());
        parent->AddMember("description", strDescription, mDoc.GetAllocator());
        return (*parent)["description"];
    }
    // return mDoc;
    return mData;
}

hl::json::Value &AutoReply::AddChnLinkage(hl::json::Value *parent, const string &strDes)
{
    if (parent != NULL && strDes.length() != 0)
    {
        hl::json::Value strChnLinkage(rapidjson::kStringType);
        strChnLinkage.SetString(strDes.c_str(), strDes.length(), mDoc.GetAllocator());
        parent->AddMember("chn_linkage", strChnLinkage, mDoc.GetAllocator());
        return (*parent)["chn_linkage"];
    }
    return mData;
}

hl::json::Value &AutoReply::AddReadOnlytion(hl::json::Value *parent, const string &strDes)
{
    if (parent != NULL && strDes.length() != 0)
    {
        hl::json::Value strReadOnlytion(rapidjson::kStringType);
        strReadOnlytion.SetString(strDes.c_str(), strDes.length(), mDoc.GetAllocator());
        parent->AddMember("read_only", strReadOnlytion, mDoc.GetAllocator());
        return (*parent)["read_only"];
    }
    return mData;
}

hl::json::Value &AutoReply::AddDefaultNametion(hl::json::Value *parent, const string &strDes)
{
    if (parent != NULL && strDes.length() != 0)
    {
        hl::json::Value strDefasultNametion(rapidjson::kStringType);
        strDefasultNametion.SetString(strDes.c_str(), strDes.length(), mDoc.GetAllocator());
        parent->AddMember("default", strDefasultNametion, mDoc.GetAllocator());
        return (*parent)["default"];
    }
    return mData;
}

hl::json::Value &AutoReply::AddItemsMemberRange(hl::json::Value &value, hl::json::Value *parent)
{
    if (parent != NULL && parent->HasMember("items"))
    {
        hl::json::Value &items = (*parent)["items"];
        return addMember("", value, &items);
    }
    return mData;
}

bool AutoReply::AddReasonMember(string &strReason, hl::json::Value *parent)
{
    rapidjson::Value strValue(rapidjson::kStringType);
    strValue.SetString(strReason.c_str(), strReason.length(), mDoc.GetAllocator());
    addMember("reason", strValue, parent);
    return true;
}

hl::json::Value &AutoReply::FindRespondMember(const string &strKey, bool &bFind, hl::json::Value *parent)
{
    // hl::json::Value *pObjParent = parent == NULL ? &mDoc : parent;mData
    hl::json::Value *pObjParent = parent == NULL ? &mData : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(strKey));
        if (obj != pObjParent->MemberEnd())
        {
            bFind = true;
            return (*pObjParent)[strKey];
        }
    }
    bFind = false;
    return (*pObjParent);
}

const hl::json::Value &AutoReply::FindDataMember(const hl::json::Value &v) const
{
    if (v.IsObject())
    {
        BOOST_AUTO(obj, v.FindMember("data"));
        if (obj != v.MemberEnd() && obj->value.IsObject())
        {
            return v["data"];
        }
    }

    return hl::json::null_value();
}

const hl::json::Value &AutoReply::FindMember(const string &strKey, bool &bFind, const hl::json::Value *parent)
{
    const hl::json::Value *pObjParent = parent == NULL ? &mRevValue : parent;
    if (pObjParent->IsObject())
    {
        BOOST_AUTO(obj, pObjParent->FindMember(strKey));
        if (obj != pObjParent->MemberEnd())
        {
            bFind = true;
            miValidMember++;
            return (*pObjParent)[strKey];
        }
    }
    bFind = false;
    return (*pObjParent);
}

bool AutoReply::getBoolValue(const hl::json::Value &jsValue, int &value)
{
    if (jsValue.IsBool())
    {
        bool boolValue = jsValue.GetBool();
        value = boolValue ? 1 : 0;
        return true;
    }
    return false;
}

void AutoReply::ReportMsg(const string &srReason, const string &srCode, const string &srType)
{
    mData.AddMember("reason", srReason, mDoc.GetAllocator());
    mData.AddMember("error_code", srCode, mDoc.GetAllocator());
    mData.AddMember("type", srType, mDoc.GetAllocator());
}
