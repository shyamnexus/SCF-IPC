#include "rsapi_define.h"
#include "commondebug.h"
#include <locale>
#include <codecvt>
#include "gzipcompress.h"

namespace rs_api
{
    bool StringToJson(std::string str, hl::json::document &jd)
    {
        if(str.empty())
        {
            CDEBUG(DBG_COLOR_RED, "str is empty");
            return false;
        }

        jd.Parse(str.c_str());

        if(jd.IsObject())
        {
            return true;
        }

        CDEBUG(DBG_COLOR_RED, "Data is invaild, is not a object");
        return false;
    }

    std::string JsonToString(const hl::json::Value &jv)
    {
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        jv.Accept(writer);
        return buffer.GetString();
    }
    
    void RsApiResponse(cloud_pro::response_type &&cbResponseFunc, const std::string &strUrl, 
                            hl::json::document &jdDataObj, RsApi_Result_E eResult, const std::string &strReason)
    {
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        jdResponseDataObj.AddMember("url", strUrl, jdResponseDataObj.GetAllocator());
        
        hl::json::Value jvBodyObj(hl::json::kObjectType);

        switch(eResult)
        {
            case RAR_Success:               jvBodyObj.AddMember("result", "success", jdResponseDataObj.GetAllocator());                 break;
            case RAR_OperationFailed:       jvBodyObj.AddMember("result", "operation_failed", jdResponseDataObj.GetAllocator());        break;
            case RAR_ParameterError:        jvBodyObj.AddMember("result", "parameter_error", jdResponseDataObj.GetAllocator());         break;
            case RAR_NoPermission:          jvBodyObj.AddMember("result", "no_permission", jdResponseDataObj.GetAllocator());           break;
            case RAR_NotSupport:            jvBodyObj.AddMember("result", "not_support", jdResponseDataObj.GetAllocator());             break;
            case RAR_FunctionBusy:          jvBodyObj.AddMember("result", "function_busy", jdResponseDataObj.GetAllocator());           break;
            case RAR_DeviceUpgrading:       jvBodyObj.AddMember("result", "device_upgrading", jdResponseDataObj.GetAllocator());        break;
            case RAR_GroupNameError:      jvBodyObj.AddMember("result", "group_name_error", jdResponseDataObj.GetAllocator());        break;
        }
        
        if(strReason.size())
        {
            rapidjson::Value vReason(rapidjson::kStringType);
            vReason.SetString(strReason.c_str(), strReason.length(), jdResponseDataObj.GetAllocator());
            jvBodyObj.AddMember("reason", vReason, jdResponseDataObj.GetAllocator());
        }

        jvBodyObj.AddMember("data", jdDataObj, jdResponseDataObj.GetAllocator());
        jdResponseDataObj.AddMember("body", jvBodyObj, jdResponseDataObj.GetAllocator());
        
        std::shared_ptr<std::string> sResopnseData = std::make_shared<std::string>();
        *sResopnseData = JsonToString(jdResponseDataObj);
        //CDEBUG(DBG_COLOR_GREEN, "%s", (*sResopnseData).c_str());
        cbResponseFunc((eResult == RAR_Success) ? "ok" : "failed", sResopnseData);

        if(eResult != RAR_Success)
        {
            CDEBUG(DBG_COLOR_RED, "strUrl:%s, eResult = %d, strReason:%s", strUrl.c_str(), eResult, strReason.c_str());
        }
    }
    
    void RsApiResponse(cloud_pro::response_type &&cbResponseFunc, hl::json::document &jdDataObj, const std::string &strErrorCode, const std::string &url)
    {
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
    
        std::string bodyData = JsonToString(jdDataObj);
        std::shared_ptr<std::vector<char>> _rep = std_gzipCompress::gzipCompress((char*)bodyData.data(), bodyData.size());
        std::string bodyStr(_rep->data(), _rep->size());

        std::string headStr;
        std::string LineBreak = "\r\n";
        if (strErrorCode.empty())
            headStr += "HTTP/1.1 200 OK\r\n";
        else
            headStr += "HTTP/1.1 400 Bad Request\r\n";

        headStr += std::string("Content-Type: application/json\r\n");
        headStr += std::string("Content-Length: ") + std::to_string(bodyStr.size()) + LineBreak;
        headStr += std::string("Content-Encoding: gzip\r\n");

        if (url == "/API/Snapshot/Range" || url == "/API/Snapshot/Get")
            headStr += std::string("Connection: Keep-Alive\r\n");
        else
            headStr += std::string("Connection: close\r\n");

        headStr += std::string("Content-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self' 'unsafe-eval'  'unsafe-inline'; worker-src 'self' data: blob:; media-src 'self' data: blob:; img-src 'self' data:\r\n");
        headStr += std::string("X-Content-Type-Options: nosniff\r\n");
        headStr += std::string("X-XSS-Protection: 1; mode=block\r\n");
        headStr += std::string("X-Frame-Options: SAMEORIGIN\r\n");
        
        std::shared_ptr<std::string> sResopnseData = std::make_shared<std::string>();

        *sResopnseData = headStr + LineBreak;

        if (1)
        {
             printf("[ RsApiResponse ]: sResopnseHead(%s) bodyData(%s)\n", (*sResopnseData).c_str(), bodyData.c_str());
        }
           

        *sResopnseData += bodyStr;
        
        cbResponseFunc((strErrorCode.empty()) ? "ok" : "failed", sResopnseData);
    
        if (!strErrorCode.empty())
        {
            DEBUG("url:%s, strErrorCode:%s\n", url.c_str(), strErrorCode.c_str());
        }
    }
   
    RsApiBoolNode::RsApiBoolNode(const std::string _key, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
    }
    
    void RsApiBoolNode::AddRangeToParent(hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        if(jvParentObj.HasMember(vKey))
        {
            jvParentObj.RemoveMember(vKey);
        }
        
        hl::json::Value jvRangeObj(hl::json::kObjectType);
        jvRangeObj.AddMember("type", "bool", *m_pjdAllocator);
        
        jvParentObj.AddMember(vKey, jvRangeObj, *m_pjdAllocator);
    }

    bool RsApiBoolNode::AddMemberToParent(const bool bData, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        if(jvParentObj.HasMember(vKey))
        {
            jvParentObj.RemoveMember(vKey);
        }
        
        jvParentObj.AddMember(vKey, bData, *m_pjdAllocator);
        return true;
    }

    bool RsApiBoolNode::FindMemberFromParent(bool &bData, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsBool())
        {
            bool data = jvParentObj[vKey].GetBool();
            bData = data;
            return true;
        }
        return false;
    }

    bool RsApiBoolNode::FindMemberFromParent(int &s32Data, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        if(jvParentObj.HasMember(vKey) && jvParentObj[m_sKey].IsBool())
        {
            int data = jvParentObj[vKey].GetBool();
            s32Data = data;
            return true;
        }
        return false;
    }

    RsApiIntNode::RsApiIntNode(const std::string _key, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_s32MinValue = 0x80000000;
        m_s32MaxValue = 0x7fffffff;
        m_u32MinUnit = 0;
        m_mapValue.clear();
        m_lstValueSeq.clear();
    }
    
    RsApiIntNode::RsApiIntNode(const std::string _key, const int _min, const int _max, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_s32MinValue = _min;
        m_s32MaxValue = _max;
        m_u32MinUnit = 0;
        m_mapValue.clear();
        m_lstValueSeq.clear();
    }
    
    RsApiIntNode::RsApiIntNode(const std::string _key, const std::list<int> _lstValue, int _startseq, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_mapValue.clear();
        
        m_lstValueSeq = _lstValue;
        for(auto iter = m_lstValueSeq.begin(); iter != m_lstValueSeq.end(); iter++)
        {
            m_mapValue[_startseq++] = *iter;
        }
    }

    RsApiIntNode::RsApiIntNode(const std::string _key, const std::list<int> _lstValue, const std::list<int> _lstSeq, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_mapValue.clear();

        if(_lstValue.size() != _lstSeq.size())
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] Construct size(%d, %d) is not equal", _key.c_str(), _lstValue.size(), _lstSeq.size());
            return;
        }

        m_lstValueSeq = _lstValue;
        std::list<int> lstSeq = _lstSeq;
        auto iter_seq = lstSeq.begin();
        for(auto iter_value = m_lstValueSeq.begin(); iter_value != m_lstValueSeq.end(); iter_value++)
        {
            m_mapValue[*iter_seq++] = *iter_value;
        }
    }

    void RsApiIntNode::AddDefinedValue(const int s32Data, const int s32Value)
    {
        m_mapValue[s32Value] = s32Data;
        m_lstValueSeq.push_back(s32Data);
    }

    void RsApiIntNode::SetMinUnit(const unsigned int u32MinUnit)
    {
        m_u32MinUnit = u32MinUnit;
    }

    void RsApiIntNode::SetUnitName(const std::string sUnitName)
    {
        m_sUnitName = sUnitName;
    }
    
    void RsApiIntNode::SetRange(int min, int max)
    {
        m_s32MinValue = min;
        m_s32MaxValue = max;
    }

    void RsApiIntNode::SetMemberByStringValue(const std::string str, int value)
    {
        m_memberValue.insert(std::pair<std::string,int>(str, value));
    }
    
    bool RsApiIntNode::AddRangeToParent(hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        if((jvParent.IsObject() && !m_sKey.empty()) || (jvParent.IsArray() && m_sKey.empty()))
        {
            hl::json::Value jvRangeObj(hl::json::kObjectType);
            jvRangeObj.AddMember("type", "int32", *m_pjdAllocator);

            if(m_lstValueSeq.size())
            {
                hl::json::Value jvItemArr(hl::json::kArrayType);
                for(auto iter = m_lstValueSeq.begin(); iter != m_lstValueSeq.end(); iter++)
                {
                    jvItemArr.PushBack(*iter, *m_pjdAllocator);
                }
                jvRangeObj.AddMember("items", jvItemArr, *m_pjdAllocator);
            }
            else
            {
                jvRangeObj.AddMember("min", m_s32MinValue, *m_pjdAllocator);
                jvRangeObj.AddMember("max", m_s32MaxValue, *m_pjdAllocator);
                if(m_u32MinUnit > 0)
                {
                    jvRangeObj.AddMember("min_unit", m_u32MinUnit, *m_pjdAllocator);
                }

                if (m_memberValue.size() > 0)
                {
                    for (auto it : m_memberValue)
                    {
                        rapidjson::Value strKey(rapidjson::kStringType);
                        strKey.SetString(it.first.c_str(), it.first.length(), *m_pjdAllocator);
                        jvRangeObj.AddMember(strKey, it.second, *m_pjdAllocator);
                    }
                }
            }

            if(m_sUnitName.size())
            {
                jvRangeObj.AddMember("unit_name", m_sUnitName, *m_pjdAllocator);
            }
            
            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey))
                {
                    jvParent.RemoveMember(vKey);
                }
                
                jvParent.AddMember(vKey, jvRangeObj, *m_pjdAllocator);
                return true;
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
                jvParent.PushBack(jvRangeObj, *m_pjdAllocator);
                return true;
            }
        }
        
        CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
        return false;
    }
    
    bool RsApiIntNode::AddMemberToParent(const int s32Data, hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        do
        {
            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey))
                {
                    jvParent.RemoveMember(vKey);
                }
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
            }
            else
            {
                break;
            }

            if(m_mapValue.size())
            {
                for(auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
                {
                    if(iter->first == s32Data)
                    {
                        if(jvParent.IsObject() && !m_sKey.empty())
                        {
                            jvParent.AddMember(vKey, iter->second, *m_pjdAllocator);
                        }
                        else if(jvParent.IsArray() && m_sKey.empty())
                        {
                            jvParent.PushBack(iter->second, *m_pjdAllocator);
                        }
                        return true;
                    }
                }

                return false;
            }
            else
            {
                if((s32Data < m_s32MinValue) || (s32Data > m_s32MaxValue))
                {
                    CDEBUG(DBG_COLOR_RED, "[Key:%s] Add data = %d out of range[%d, %d]", m_sKey.c_str(), s32Data, m_s32MinValue, m_s32MaxValue);
                    return false;
                }

                if(jvParent.IsObject() && !m_sKey.empty())
                {
                    jvParent.AddMember(vKey, s32Data, *m_pjdAllocator);
                }
                else if(jvParent.IsArray() && m_sKey.empty())
                {
                    jvParent.PushBack(s32Data, *m_pjdAllocator);
                }
                return true;
            }
        }while(0);

        CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
        return false;
    }

    bool RsApiIntNode::FindMemberFromParent(int &s32Data, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsInt())
        {
            int data = jvParentObj[vKey].GetInt();

            if(m_mapValue.size())
            {
                for(auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
                {
                    if(iter->second == data)
                    {
                        s32Data = iter->first;
                        return true;
                    }
                }
                
                CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data = %d out of definition", m_sKey.c_str(), data);
                return false;
            }
            else
            {
                int data = jvParentObj[vKey].GetInt();
                if((data < m_s32MinValue) || (data > m_s32MaxValue))
                {
                    CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data = %d out of range[%d, %d]", m_sKey.c_str(), data, m_s32MinValue, m_s32MaxValue);
                    return false;
                }
                s32Data = data;
                return true;
            }
        }
        return false;
    }

    bool RsApiIntNode::FindMemberFromParent(std::list<int> &lstData, hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        do
        {
            hl::json::Value jvParentDataArr(hl::json::kArrayType);
            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey) && jvParent[vKey].IsArray())
                {
                    jvParentDataArr.CopyFrom(jvParent[vKey], *m_pjdAllocator);
                }
                else
                {
                    break;
                }
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
                jvParentDataArr.CopyFrom(jvParent, *m_pjdAllocator);
            }
            else
            {
                break;
            }

            lstData.clear();
            for(int i = 0; i < jvParentDataArr.Size(); i++)
            {
                if(jvParentDataArr[i].IsInt())
                {
                    int s32Data = jvParentDataArr[i].GetInt();
                    if(m_mapValue.empty())
                    {
                        if((s32Data < m_s32MinValue) || (s32Data > m_s32MaxValue))
                        {
                            CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data = %d out of range[%d, %d]", m_sKey.c_str(), s32Data, m_s32MinValue, m_s32MaxValue);
                            continue;
                        }

                        lstData.push_back(s32Data);
                    }
                    else
                    {
                        for(auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
                        {
                            if(iter->second == s32Data)
                            {
                                lstData.push_back(iter->first);
                            }
                        }
                    }
                }
            }

            return true;
        }while(0);

        return false;
    }

    RsApiDoubleNode::RsApiDoubleNode(const std::string _key, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_minValue = -1.7E-308;
        m_maxValue = 1.7E+308;
        m_defValue = 0.0;
        m_mapValue.clear();
        m_lstValueSeq.clear();
    }

    RsApiDoubleNode::RsApiDoubleNode(const std::string _key, const double _min, const double _max, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_minValue = _min;
        m_maxValue = _max;
        m_defValue = 0.0;
        m_mapValue.clear();
        m_lstValueSeq.clear();
    }

    RsApiDoubleNode::RsApiDoubleNode(const std::string _key, const std::list<double> _lstValue, double _startseq, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_mapValue.clear();

        m_lstValueSeq = _lstValue;
        for (auto iter = m_lstValueSeq.begin(); iter != m_lstValueSeq.end(); iter++)
        {
            m_mapValue[_startseq++] = *iter;
        }
    }

    RsApiDoubleNode::RsApiDoubleNode(const std::string _key, const std::list<double> _lstValue, const std::list<double> _lstSeq, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_mapValue.clear();

        if (_lstValue.size() != _lstSeq.size())
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] Construct size(%d, %d) is not equal", _key.c_str(), _lstValue.size(), _lstSeq.size());
            return;
        }

        m_lstValueSeq = _lstValue;
        std::list<double> lstSeq = _lstSeq;
        auto iter_seq = lstSeq.begin();
        for (auto iter_value = m_lstValueSeq.begin(); iter_value != m_lstValueSeq.end(); iter_value++)
        {
            m_mapValue[*iter_seq++] = *iter_value;
        }
    }

    void RsApiDoubleNode::AddDefinedValue(const double data, const double value)
    {
        m_mapValue[value] = data;
        m_lstValueSeq.push_back(data);
    }

    void RsApiDoubleNode::SetRange(double min, double max)
    {
        m_minValue = min;
        m_maxValue = max;
    }

    void RsApiDoubleNode::SetMemberByStringValue(const std::string str, double value)
    {
        m_memberValue.insert(std::pair<std::string,double>(str, value));
    }

    void RsApiDoubleNode::SetDefaultValue(double defaultValue)
    {
        m_defValue = defaultValue;
    }

    bool RsApiDoubleNode::AddRangeToParent(hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        if ((jvParent.IsObject() && !m_sKey.empty()) || (jvParent.IsArray() && m_sKey.empty()))
        {
            hl::json::Value jvRangeObj(hl::json::kObjectType);
            jvRangeObj.AddMember("type", "double", *m_pjdAllocator);

            if (m_lstValueSeq.size())
            {
                hl::json::Value jvItemArr(hl::json::kArrayType);
                for (auto iter = m_lstValueSeq.begin(); iter != m_lstValueSeq.end(); iter++)
                {
                    jvItemArr.PushBack(*iter, *m_pjdAllocator);
                }
                jvRangeObj.AddMember("items", jvItemArr, *m_pjdAllocator);
            }
            else
            {
                jvRangeObj.AddMember("min", m_minValue, *m_pjdAllocator);
                jvRangeObj.AddMember("max", m_maxValue, *m_pjdAllocator);

                if (m_defValue > 0.0)
                {
                    jvRangeObj.AddMember("default_value", m_defValue, *m_pjdAllocator);
                }

                if (m_memberValue.size() > 0)
                {
                    for (auto it : m_memberValue)
                    {
                        rapidjson::Value strKey(rapidjson::kStringType);
                        strKey.SetString(it.first.c_str(), it.first.length(), *m_pjdAllocator);
                        jvRangeObj.AddMember(strKey, it.second, *m_pjdAllocator);
                    }
                }
            }

            if (jvParent.IsObject() && !m_sKey.empty())
            {
                if (jvParent.HasMember(vKey))
                {
                    jvParent.RemoveMember(vKey);
                }

                jvParent.AddMember(vKey, jvRangeObj, *m_pjdAllocator);
                return true;
            }
            else if (jvParent.IsArray() && m_sKey.empty())
            {
                jvParent.PushBack(jvRangeObj, *m_pjdAllocator);
                return true;
            }
        }

        CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
        return false;
    }

    bool RsApiDoubleNode::AddMemberToParent(const double data, hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        do
        {
            if (jvParent.IsObject() && !m_sKey.empty())
            {
                if (jvParent.HasMember(vKey))
                {
                    jvParent.RemoveMember(vKey);
                }
            }
            else if (jvParent.IsArray() && m_sKey.empty())
            {
            }
            else
            {
                break;
            }

            if (m_mapValue.size())
            {
                for (auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
                {
                    if (iter->first == data)
                    {
                        if (jvParent.IsObject() && !m_sKey.empty())
                        {
                            jvParent.AddMember(vKey, iter->second, *m_pjdAllocator);
                        }
                        else if (jvParent.IsArray() && m_sKey.empty())
                        {
                            jvParent.PushBack(iter->second, *m_pjdAllocator);
                        }
                        return true;
                    }
                }

                return false;
            }
            else
            {
                if ((data < m_minValue) || (data > m_maxValue))
                {
                    CDEBUG(DBG_COLOR_RED, "[Key:%s] Add data = %d out of range[%d, %d]", m_sKey.c_str(), data, m_minValue, m_maxValue);
                    return false;
                }

                if (jvParent.IsObject() && !m_sKey.empty())
                {
                    jvParent.AddMember(vKey, data, *m_pjdAllocator);
                }
                else if (jvParent.IsArray() && m_sKey.empty())
                {
                    jvParent.PushBack(data, *m_pjdAllocator);
                }
                return true;
            }
        }while(0);

        CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
        return false;
    }

    bool RsApiDoubleNode::FindMemberFromParent(double &data, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        if (jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsDouble())
        {
            double tmpData = jvParentObj[vKey].GetDouble();

            if (m_mapValue.size())
            {
                for (auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
                {
                    if (iter->second == tmpData)
                    {
                        data = iter->first;
                        return true;
                    }
                }

                CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data = %d out of definition", m_sKey.c_str(), tmpData);
                return false;
            }
            else
            {
                double tmpData = jvParentObj[vKey].GetDouble();
                if ((tmpData < m_minValue) || (tmpData > m_maxValue))
                {
                    CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data = %d out of range[%d, %d]", m_sKey.c_str(), tmpData, m_minValue, m_maxValue);
                    return false;
                }
                data = tmpData;
                return true;
            }
        }
        return false;
    }

    bool RsApiDoubleNode::FindMemberFromParent(std::list<double> &lstData, hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        do
        {
            hl::json::Value jvParentDataArr(hl::json::kArrayType);
            if (jvParent.IsObject() && !m_sKey.empty())
            {
                if (jvParent.HasMember(vKey) && jvParent[vKey].IsArray())
                {
                    jvParentDataArr.CopyFrom(jvParent[vKey], *m_pjdAllocator);
                }
                else
                {
                    break;
                }
            }
            else if (jvParent.IsArray() && m_sKey.empty())
            {
                jvParentDataArr.CopyFrom(jvParent, *m_pjdAllocator);
            }
            else
            {
                break;
            }

            lstData.clear();
            for (uint i = 0; i < jvParentDataArr.Size(); i++)
            {
                if (jvParentDataArr[i].IsDouble())
                {
                    double tmpData = jvParentDataArr[i].GetDouble();
                    if (m_mapValue.empty())
                    {
                        if ((tmpData < m_minValue) || (tmpData > m_maxValue))
                        {
                            CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data = %d out of range[%d, %d]", m_sKey.c_str(), tmpData, m_minValue, m_maxValue);
                            continue;
                        }

                        lstData.push_back(tmpData);
                    }
                    else
                    {
                        for (auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
                        {
                            if (iter->second == tmpData)
                            {
                                lstData.push_back(iter->first);
                            }
                        }
                    }
                }
            }

            return true;
        }while(0);

        return false;
    }
    
    RsApiStringNode::RsApiStringNode(const std::string _key, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_s32MinSize = 0;
        m_s32MaxSize = 0x7fffffff;
        m_mapValue.clear();
        m_lstValueSeq.clear();
    }

    RsApiStringNode::RsApiStringNode(const std::string _key, const int _min, const int _max, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_s32MinSize = _min;
        m_s32MaxSize = _max;
        m_mapValue.clear();
        m_lstValueSeq.clear();
    }

    RsApiStringNode::RsApiStringNode(const std::string _key, const std::list<std::string> _lstValue, int _startseq, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_mapValue.clear();
        
        m_lstValueSeq = _lstValue;
        for(auto iter = m_lstValueSeq.begin(); iter != m_lstValueSeq.end(); iter++)
        {
            m_mapValue[_startseq++] = *iter;
        }
    }

    RsApiStringNode::RsApiStringNode(const std::string _key, const std::list<std::string> _lstValue, int _startseq, const int _min, const int _max, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_s32MinSize = _min;
        m_s32MaxSize = _max;
        m_mapValue.clear();
        
        m_lstValueSeq = _lstValue;
        for(auto iter = m_lstValueSeq.begin(); iter != m_lstValueSeq.end(); iter++)
        {
            m_mapValue[_startseq++] = *iter;
        }
    }

    RsApiStringNode::RsApiStringNode(const std::string _key, const std::list<std::string> _lstValue, const std::list<int> _lstSeq, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_mapValue.clear();

        if(_lstValue.size() != _lstSeq.size())
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] Construct size(%d, %d) is not equal", _key.c_str(), _lstValue.size(), _lstSeq.size());
            return;
        }

        m_lstValueSeq = _lstValue;
        std::list<int> lstSeq = _lstSeq;
        auto iter_seq = lstSeq.begin();
        for(auto iter_value = m_lstValueSeq.begin(); iter_value != m_lstValueSeq.end(); iter_value++)
        {
            m_mapValue[*iter_seq++] = *iter_value;
        }
    }

    void RsApiStringNode::AddDefinedValue(const std::string strData, const int s32Value)
    {
        m_mapValue[s32Value] = strData;
        m_lstValueSeq.push_back(strData);
    }
    
     int RsApiStringNode::GetUseCount()
    {
        return m_mapValue.size();
    }
    
    void RsApiStringNode::ClearValues()
    {
        m_mapValue.clear();
        m_lstValueSeq.clear();
    }


    bool RsApiStringNode::GetPairName(int pairValue, std::string &pairName)
    {
        if (m_mapValue.empty()) {
            DEBUG("RsApiStringNode[%s] pairName is int type\n", m_sKey.c_str());
            return false;
        }
        if (!m_mapValue.empty()) {
            for (auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
            {
                if (iter->first == pairValue)
                {
                    pairName = iter->second;
                    return true;
                }
            }
        }

        return false;
    }

    bool RsApiStringNode::GetPairNameByIndex(int pairIndex, std::string &pairName)
    {
        if (m_mapValue.empty()) {
            DEBUG("RsApiStringNode[%s] pairName is int type\n", m_sKey.c_str());
            return false;
        }
        int tmpindex = 0;
        
        if (!m_mapValue.empty()) {
            for (auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
            {
                if (tmpindex == pairIndex)
                {
                    pairName = iter->second;
                    return true;
                }
                tmpindex++;
            }
            
        }
        return false;
    }

    bool RsApiStringNode::GetPairValue(std::string pairName, int &pairValue)
    {
        if (m_mapValue.empty()) {
             DEBUG("RsApiStringNode[%s] pairName is int type\n", m_sKey.c_str());
            return false;
        }

        if (!m_mapValue.empty()) {
            for (auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
            {
                if (iter->second == pairName)
                {
                    pairValue = iter->first;
                    return true;
                }
            }
        }

        return false;
    }

    bool RsApiStringNode::GetPairValue(int pairName, int &pairValue)
    {
        if (m_mapValue.empty()) {
             DEBUG("RsApiStringNode[%s] pairName is int type\n", m_sKey.c_str());
            return false;
        }

        if (!m_mapValue.empty()) {
            for (auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
            {
                if (atoi(iter->second.c_str()) == pairName)
                {
                    pairValue = iter->first;
                    return true;
                }
            }
        }

        return false;
    }
   
    bool RsApiStringNode::GetPairValueByIndex(int pairIndex, int &pairValue)
    {
        if (m_mapValue.empty()) {
             DEBUG("RsApiStringNode[%s] pairName is int type\n", m_sKey.c_str());
            return false;
        }
        int tmpindex = 0;
        if (!m_mapValue.empty()) {
            for (auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
            {
                if (tmpindex == pairIndex)
                {
                    pairValue = iter->first;
                    return true;
                }
                tmpindex++;
            }
        }

        return false;
    }

    bool RsApiStringNode::AddRangeToParent(hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        if((jvParent.IsObject() && !m_sKey.empty()) || (jvParent.IsArray() && m_sKey.empty()))
        {
            hl::json::Value jvRangeObj(hl::json::kObjectType);
            jvRangeObj.AddMember("type", "string", *m_pjdAllocator);

            if(m_lstValueSeq.size())
            {
                hl::json::Value jvItemArr(hl::json::kArrayType);
                for(auto iter = m_lstValueSeq.begin(); iter != m_lstValueSeq.end(); iter++)
                {
                    rapidjson::Value vData(rapidjson::kStringType);
                    vData.SetString((*iter).c_str(), (*iter).length(), *m_pjdAllocator);
                    jvItemArr.PushBack(vData, *m_pjdAllocator);
                }
                jvRangeObj.AddMember("items", jvItemArr, *m_pjdAllocator);
            }
            else
            {
                jvRangeObj.AddMember("min_len", m_s32MinSize, *m_pjdAllocator);
                jvRangeObj.AddMember("max_len", m_s32MaxSize, *m_pjdAllocator);
            }

            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey))
                {
                    jvParent.RemoveMember(vKey);
                }
                
                jvParent.AddMember(vKey, jvRangeObj, *m_pjdAllocator);
                return true;
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
                jvParent.PushBack(jvRangeObj, *m_pjdAllocator);
                return true;
            }
        }
        
        CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
        return false;
    }
    
    bool RsApiStringNode::AddMemberToParent(const std::string strData, hl::json::Value &jvParent)
    {
        if((strData.size() < m_s32MinSize) || (strData.size() > m_s32MaxSize))
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] Add data size = %d out of range[%d, %d]", m_sKey.c_str(), strData.size(), m_s32MinSize, m_s32MaxSize);
            return false;
        }

        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        if(jvParent.IsObject() && !m_sKey.empty())
        {
            if(jvParent.HasMember(vKey))
            {
                jvParent.RemoveMember(vKey);
            }

            rapidjson::Value vData(rapidjson::kStringType);
            vData.SetString(strData.c_str(), strData.length(), *m_pjdAllocator);
            
            jvParent.AddMember(vKey, vData, *m_pjdAllocator);
            return true;
        }
        else if(jvParent.IsArray() && m_sKey.empty())
        {
            rapidjson::Value vData(rapidjson::kStringType);
            vData.SetString(strData.c_str(), strData.length(), *m_pjdAllocator);
            
            jvParent.PushBack(vData, *m_pjdAllocator);
            return true;
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
            return false;
        }
    }

    bool RsApiStringNode::AddMemberToParent(const int s32Seq, hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        do
        {
            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey))
                {
                    jvParent.RemoveMember(vKey);
                }
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
            }
            else
            {
                break;
            }

            for(auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
            {
                if(iter->first == s32Seq)
                {
                    rapidjson::Value vData(rapidjson::kStringType);
                    vData.SetString((iter->second).c_str(), (iter->second).length(), *m_pjdAllocator);
                    if(jvParent.IsObject() && !m_sKey.empty())
                    {
                        jvParent.AddMember(vKey, vData, *m_pjdAllocator);
                    }
                    else if(jvParent.IsArray() && m_sKey.empty())
                    {
                        jvParent.PushBack(vData, *m_pjdAllocator);
                    }
                    return true;
                }
            }

            return false;
        }while(0);

        CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
        return false;
    }

    static int getStringlength4Utf8(const std::string &str)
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

    bool RsApiStringNode::FindMemberFromParent(std::string &strData, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsString())
        {
            std::string data = jvParentObj[vKey].GetString();
            int length = getStringlength4Utf8(data);

            if((length < m_s32MinSize) || (length > m_s32MaxSize))
            {
                CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data size = %d out of range[%d, %d]", m_sKey.c_str(), data.size(), m_s32MinSize, m_s32MaxSize);
                return false;
            }
            strData = data;
            return true;
        }

        return false;
    }

    bool RsApiStringNode::FindMemberFromParent(int &s32Data, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsString())
        {
            std::string data = jvParentObj[vKey].GetString();
            for(auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
            {
                if(iter->second == data)
                {
                    s32Data = iter->first;
                    return true;
                }
            }
            
            CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data:%s out of definition", m_sKey.c_str(), data.c_str());
            return false;
        }
        
        return false;
    }

    bool RsApiStringNode::FindMemberFromParent(std::list<std::string> &lstData, hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        do
        {
            hl::json::Value jvParentDataArr(hl::json::kArrayType);
            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey) && jvParent[vKey].IsArray())
                {
                    jvParentDataArr.CopyFrom(jvParent[vKey], *m_pjdAllocator);
                }
                else
                {
                    break;
                }
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
                jvParentDataArr.CopyFrom(jvParent, *m_pjdAllocator);
            }
            else
            {
                break;
            }
            
            lstData.clear();
            for(int i = 0; i < jvParentDataArr.Size(); i++)
            {
                if(jvParentDataArr[i].IsString())
                {
                    std::string sData = jvParentDataArr[i].GetString();

                    if(m_mapValue.empty())
                    {
                        if((sData.size() < m_s32MinSize) || (sData.size() > m_s32MaxSize))
                        {
                            CDEBUG(DBG_COLOR_RED, "[Key:%s] Find data size = %d out of range[%d, %d], discard it", m_sKey.c_str(), sData.size(), m_s32MinSize, m_s32MaxSize);
                            continue;
                        }
                    }
                    
                    lstData.push_back(sData);
                }
            }

            return true;
        }while(0);
        
        CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
        return false;
    }
    
    bool RsApiStringNode::FindMemberFromParent(std::list<int> &lstData, hl::json::Value &jvParent)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

        do
        {
            if(m_mapValue.empty())
            {
                break;
            }
            
            hl::json::Value jvParentDataArr(hl::json::kArrayType);
            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey) && jvParent[vKey].IsArray())
                {
                    jvParentDataArr.CopyFrom(jvParent[vKey], *m_pjdAllocator);
                }
                else
                {
                    break;
                }
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
                jvParentDataArr.CopyFrom(jvParent, *m_pjdAllocator);
            }
            else
            {
                break;
            }

            lstData.clear();
            for(int i = 0; i < jvParentDataArr.Size(); i++)
            {
                if(jvParentDataArr[i].IsString())
                {
                    std::string sData = jvParentDataArr[i].GetString();
                    for(auto iter = m_mapValue.begin(); iter != m_mapValue.end(); iter++)
                    {
                        if(iter->second == sData)
                        {
                            lstData.push_back(iter->first);
                        }
                    }
                }
            }

            return true;
        }while(0);
        
        CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
        return false;
    }

    RsApiArrayNode::RsApiArrayNode(const std::string _key, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_s32MinSize = 0;
        m_s32MaxSize = 0x7fffffff;
        m_s32DefaultSize = 0;
    }
    
    RsApiArrayNode::RsApiArrayNode(const std::string _key, const int _min, const int _max, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
        m_s32MinSize = _min;
        m_s32MaxSize = _max;
        m_s32DefaultSize = 0;
    }
    
    bool RsApiArrayNode::AddRangeToParent(hl::json::Value &jvSonRangeArr, hl::json::Value &jvParentObj)
    {
        if(jvSonRangeArr.IsArray())
        {
            rapidjson::Value vKey(rapidjson::kStringType);
            vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
            
            if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsObject())
            {
                jvParentObj.RemoveMember(vKey);
            }
            
            hl::json::Value jvRangeObj(hl::json::kObjectType);
            jvRangeObj.AddMember("type", "array", *m_pjdAllocator);
            if(m_s32MinSize == m_s32MaxSize)
            {
                jvRangeObj.AddMember("size", m_s32MinSize, *m_pjdAllocator);
            }
            else
            {
                jvRangeObj.AddMember("min_size", m_s32MinSize, *m_pjdAllocator);
                jvRangeObj.AddMember("max_size", m_s32MaxSize, *m_pjdAllocator);
            }

            if (m_s32DefaultSize > 0)
            {
                jvRangeObj.AddMember("default_size", m_s32DefaultSize, *m_pjdAllocator);
            }

			if(vKey == "fps" || vKey == "bitrate" || vKey == "custom_bitrate")
			{
				jvRangeObj.AddMember("ranges", jvSonRangeArr, *m_pjdAllocator);
			}
			else
			{
            	jvRangeObj.AddMember("items", jvSonRangeArr, *m_pjdAllocator);
			}
            
            jvParentObj.AddMember(vKey, jvRangeObj, *m_pjdAllocator);
            return true;
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] jvSonRange is not json array", m_sKey.c_str());
            return false;
        }
    }
    
    bool RsApiArrayNode::AddMemberToParent(const bool bData, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        hl::json::Value jdDataArr(hl::json::kArrayType);
        
        if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsObject())
        {
            jdDataArr.CopyFrom(jvParentObj[vKey], *m_pjdAllocator);
        }

        jdDataArr.PushBack(bData, *m_pjdAllocator);
        
        jvParentObj.AddMember(vKey, jdDataArr, *m_pjdAllocator);
        return true;
    }

    bool RsApiArrayNode::AddMemberToParent(const int s32Data, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        hl::json::Value jdDataArr(hl::json::kArrayType);
        
        if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsObject())
        {
            jdDataArr.CopyFrom(jvParentObj[vKey], *m_pjdAllocator);
        }

        jdDataArr.PushBack(s32Data, *m_pjdAllocator);
        
        jvParentObj.AddMember(vKey, jdDataArr, *m_pjdAllocator);
        return true;
    }
    
    bool RsApiArrayNode::AddMemberToParent(const std::string strData, hl::json::Value &jvParentObj)
    {
        rapidjson::Value vKey(rapidjson::kStringType);
        vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
        
        hl::json::Value jdDataArr(hl::json::kArrayType);
        
        if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsObject())
        {
            jdDataArr.CopyFrom(jvParentObj[vKey], *m_pjdAllocator);
        }

        rapidjson::Value vData(rapidjson::kStringType);
        vData.SetString(strData.c_str(), strData.length(), *m_pjdAllocator);
        
        jdDataArr.PushBack(vData, *m_pjdAllocator);
        
        jvParentObj.AddMember(vKey, jdDataArr, *m_pjdAllocator);
        return true;
    }
    
    bool RsApiArrayNode::AddMemberToParent(hl::json::Value &jvSonDataArr, hl::json::Value &jvParentObj)
    {
        if(jvSonDataArr.IsArray())
        {
            rapidjson::Value vKey(rapidjson::kStringType);
            vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
            
            if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsObject())
            {
                jvParentObj.RemoveMember(vKey);
            }
            
            jvParentObj.AddMember(vKey, jvSonDataArr, *m_pjdAllocator);
            return true;
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] jvSonData is not json array", m_sKey.c_str());
            return false;
        }
    }
    
    bool RsApiArrayNode::FindMemberFromParent(hl::json::Value &jvSonDataArr, hl::json::Value &jvParentObj)
    {
        if(jvSonDataArr.IsArray())
        {
            rapidjson::Value vKey(rapidjson::kStringType);
            vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
            
            if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsArray())
            {
                jvSonDataArr.CopyFrom(jvParentObj[vKey], *m_pjdAllocator);
                return true;
            }
            return false;
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] jdSonData is not json array", m_sKey.c_str());
            return false;
        }
    }
    
    RsApiObjectNode::RsApiObjectNode(const std::string _key, hl::json::document::AllocatorType *_pallocator)
    {
        m_pjdAllocator = _pallocator;
        m_sKey = _key;
    }

    void RsApiArrayNode::SetDefaultSize(int defaultSize)
    {
        m_s32DefaultSize = defaultSize;
    }
	
    void RsApiArrayNode::SetArrayRange(int min, int max)
    {
        m_s32MinSize = min;
        m_s32MaxSize = max;
    }
    
    bool RsApiObjectNode::AddRangeToParent(hl::json::Value &jvSonRangeObj, hl::json::Value &jvParent)
    {
        if(jvSonRangeObj.IsObject())
        {
            rapidjson::Value vKey(rapidjson::kStringType);
            vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey))
                {
                    jvParent.RemoveMember(vKey);
                }
                
                hl::json::Value jvRangeObj(hl::json::kObjectType);
                jvRangeObj.AddMember("type", "object", *m_pjdAllocator);
                jvRangeObj.AddMember("items", jvSonRangeObj, *m_pjdAllocator);
                
                jvParent.AddMember(vKey, jvRangeObj, *m_pjdAllocator);
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
                jvParent.PushBack(jvSonRangeObj, *m_pjdAllocator);
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
                return false;
            }
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] jvSonRange is not json object", m_sKey.c_str());
            return false;
        }

        return true;
    }
    
    bool RsApiObjectNode::AddMemberToParent(hl::json::Value &jvSonDataObj, hl::json::Value &jvParent)
    {
        if(jvSonDataObj.IsObject())
        {
            rapidjson::Value vKey(rapidjson::kStringType);
            vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);

            if(jvParent.IsObject() && !m_sKey.empty())
            {
                if(jvParent.HasMember(vKey))
                {
                    jvParent.RemoveMember(vKey);
                }
                
                jvParent.AddMember(vKey, jvSonDataObj, *m_pjdAllocator);
            }
            else if(jvParent.IsArray() && m_sKey.empty())
            {
                jvParent.PushBack(jvSonDataObj, *m_pjdAllocator);
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[Key:%s] data error", m_sKey.c_str());
                return false;
            }
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] jvSonData is not json object", m_sKey.c_str());
            return false;
        }

        return true;
    }

    bool RsApiObjectNode::FindMemberFromParent(hl::json::Value &jvSonDataObj, hl::json::Value &jvParentObj)
    {
        if(jvSonDataObj.IsObject())
        {
            rapidjson::Value vKey(rapidjson::kStringType);
            vKey.SetString(m_sKey.c_str(), m_sKey.length(), *m_pjdAllocator);
            
            if(jvParentObj.HasMember(vKey) && jvParentObj[vKey].IsObject())
            {
                jvSonDataObj.CopyFrom(jvParentObj[vKey], *m_pjdAllocator);
                return true;
            }
            return false;
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[Key:%s] jdSonData is not json object", m_sKey.c_str());
            return false;
        }
    }
}

