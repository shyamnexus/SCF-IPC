#ifdef _SUPPORT_INT_V3_
#include "json_ai_param.h"
#include "json_param_manage.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
    /*********************	PerimeterLineParam_Data start*************/
    PerimeterLineParam_Data::PerimeterLineParam_Data() : JsonparamBase(TYPE_ALARM_PEA_LINE)
    {
        rs_memset_s(_alarmlcdPm, sizeof(_alarmlcdPm), 0, sizeof(_alarmlcdPm));
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            _alarmlcdPm[i].TargetValidity = 3;
#ifdef _SUPPORT_THERMAL_
            if (i == 0)
            {
                _alarmlcdPm[i].MinPixel = 64;
            }
            else if (i == 1)
            {
                _alarmlcdPm[i].MinPixel = 32;
            }
#else
            _alarmlcdPm[i].MinPixel = 64;
#endif
            _alarmlcdPm[i].MaxPixel = 640;
        }
    }

    bool PerimeterLineParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmlcdPm[itmpChn].ChnSwitch);
                    Getdata4json_int("AlarmOutTime", tMainVal, _alarmlcdPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordDelayTime", tMainVal, _alarmlcdPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarmlcdPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("EmailLink", tMainVal, _alarmlcdPm[itmpChn].EmailLink);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarmlcdPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmlcdPm[itmpChn].RecordLink);
                    Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmlcdPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmlcdPm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("CloudSwitch", tMainVal, _alarmlcdPm[itmpChn].CloudSwitch);
                    // Getdata4json_int("PushSwitch", tMainVal, _alarmlcdPm[itmpChn].PushSwitch);

                    Getdata4json_int("RuleSwitchCloud", tMainVal, _alarmlcdPm[itmpChn].RuleSwitch);
                    Getdata4json_int("RuleTypeCloud", tMainVal, _alarmlcdPm[itmpChn].RuleType);
                    Getdata4json_int("Scene", tMainVal, _alarmlcdPm[itmpChn].Scene);
                    Getdata4json_int("Sensitive", tMainVal, _alarmlcdPm[itmpChn].Sensitive);
                    Getdata4json_int("TargetValidity", tMainVal, _alarmlcdPm[itmpChn].TargetValidity);
                    Getdata4json_int("MinPixel", tMainVal, _alarmlcdPm[itmpChn].MinPixel);
                    Getdata4json_int("MaxPixel", tMainVal, _alarmlcdPm[itmpChn].MaxPixel);
                    Getdata4json_int("IVALines", tMainVal, _alarmlcdPm[itmpChn].IVALines);
                    Getdata4json_int("DrawLineEnable", tMainVal, _alarmlcdPm[itmpChn].DrawLineEnable);
                    Getdata4json_int("LineTwoWay", tMainVal, _alarmlcdPm[itmpChn].LineTwoWay);
                    Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmlcdPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmlcdPm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CheckPdVd", tMainVal, _alarmlcdPm[itmpChn].CheckPdVd);
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmlcdPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarmlcdPm[itmpChn].CloudVdSwitch);
                    Getdata4json_int("IoSwitch", tMainVal, _alarmlcdPm[itmpChn].IoSwitch);
                    Getdata4json_line("RuleLineCloud", jsonDoc, tMainVal, _alarmlcdPm[itmpChn].RuleLine,
                                      sizeof(_alarmlcdPm[itmpChn].RuleLine) / sizeof(_alarmlcdPm[itmpChn].RuleLine[0]));
                    Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarmlcdPm[itmpChn].ptzLinkageInfo);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }
    bool PerimeterLineParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmlcdPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _alarmlcdPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _alarmlcdPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarmlcdPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailLink", _alarmlcdPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarmlcdPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmlcdPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpUploadSwitch", _alarmlcdPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmlcdPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudSwitch", _alarmlcdPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
            // tobjVal.AddMember("PushSwitch", _alarmlcdPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());

            tobjVal.AddMember("RuleSwitchCloud", _alarmlcdPm[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleTypeCloud", _alarmlcdPm[itmpChn].RuleType, jsonDoc.GetAllocator());
            tobjVal.AddMember("Scene", _alarmlcdPm[itmpChn].Scene, jsonDoc.GetAllocator());
            tobjVal.AddMember("Sensitive", _alarmlcdPm[itmpChn].Sensitive, jsonDoc.GetAllocator());
            tobjVal.AddMember("TargetValidity", _alarmlcdPm[itmpChn].TargetValidity, jsonDoc.GetAllocator());
            tobjVal.AddMember("MinPixel", _alarmlcdPm[itmpChn].MinPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("MaxPixel", _alarmlcdPm[itmpChn].MaxPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("IVALines", _alarmlcdPm[itmpChn].IVALines, jsonDoc.GetAllocator());
            tobjVal.AddMember("DrawLineEnable", _alarmlcdPm[itmpChn].DrawLineEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdUploadSwitch", _alarmlcdPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmlcdPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CheckPdVd", _alarmlcdPm[itmpChn].CheckPdVd, jsonDoc.GetAllocator());
            tobjVal.AddMember("LineTwoWay", _alarmlcdPm[itmpChn].LineTwoWay, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarmlcdPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarmlcdPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarmlcdPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            Add2arrLinemember("RuleLineCloud", jsonDoc, tobjVal, _alarmlcdPm[itmpChn].RuleLine,
                              sizeof(_alarmlcdPm[itmpChn].RuleLine) / sizeof(_alarmlcdPm[itmpChn].RuleLine[0]));
            Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmlcdPm[itmpChn].ptzLinkageInfo);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool PerimeterLineParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_U8 MaxSwitch = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmlcdPm[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarmlcdPm[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].AlarmOutTime > 6)
            {
                _alarmlcdPm[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].RecordDelayTime > 254)
            {
                _alarmlcdPm[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].AlarmOutManager > MaxSwitch)
            {
                _alarmlcdPm[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].EmailLink > MaxSwitch)
            {
                _alarmlcdPm[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].RecordSwitch > MaxSwitch)
            {
                _alarmlcdPm[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarmlcdPm[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].CloudSwitch > MaxSwitch)
            {
                _alarmlcdPm[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].RuleSwitch > 15) 
            {
                _alarmlcdPm[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].RuleType > 170) 
            {
                _alarmlcdPm[i].RuleType = 0;
                s8RetValue += -1;
            }
            if ((_alarmlcdPm[i].Sensitive < 1) || (_alarmlcdPm[i].Sensitive > 100))
            {
                _alarmlcdPm[i].Sensitive = 50;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].TargetValidity <= 0 || _alarmlcdPm[i].TargetValidity > 4) // 1-4
            {
                _alarmlcdPm[i].TargetValidity = 3;
                s8RetValue += -1;
            }
#ifdef _SUPPORT_THERMAL_
            if (_alarmlcdPm[i].MinPixel > 1080 || _alarmlcdPm[0].MinPixel < 64 || _alarmlcdPm[1].MinPixel < 32)
            {
                if (_alarmlcdPm[0].MinPixel < 64)
                {
                    _alarmlcdPm[0].MinPixel = 64;
                }
                if (_alarmlcdPm[1].MinPixel < 32)
                {
                    _alarmlcdPm[i].MinPixel = 32;
                }
                s8RetValue += -1;
            }
#else
            if (_alarmlcdPm[i].MinPixel > 1080 || _alarmlcdPm[i].MinPixel < 64)
            {
                _alarmlcdPm[i].MinPixel = 64;
                s8RetValue += -1;
            }
#endif
            if (_alarmlcdPm[i].MaxPixel > 1080 || _alarmlcdPm[i].MaxPixel < 320)
            {
                _alarmlcdPm[i].MaxPixel = 320;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].Scene >= SWITCH_INVALID)
            {
                _alarmlcdPm[i].Scene = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].LineTwoWay > 15) 
            {
                _alarmlcdPm[i].LineTwoWay = 0;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].IoSwitch >= SWITCH_INVALID)
            {
                _alarmlcdPm[i].IoSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }

            if (_alarmlcdPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarmlcdPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarmlcdPm[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmlcdPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmlcdPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarmlcdPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
        }

        return true;
    }
    void PerimeterLineParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmlcdPm), _alarmlcdPm, sizeof(_alarmlcdPm));
    }
    void PerimeterLineParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmlcdPm[i], sizeof(_alarmlcdPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmlcdPm, sizeof(_alarmlcdPm), param, sizeof(_alarmlcdPm));
        }
    }
    void *PerimeterLineParam_Data::GetParamStructPtr()
    {
        return (void *)_alarmlcdPm;
    }

    bool PerimeterLineParam_Data::GetParamDataIsArray() { return true; }

    void *PerimeterLineParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;
        PerimeterLineParam_t *pm = new PerimeterLineParam_t[MAX_CHN_NUM];
        tsz = sizeof(PerimeterLineParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmlcdPm, tsz);

        return (void *)pm;
    }

    bool PerimeterLineParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        PerimeterLineParam_t *temp_param = (PerimeterLineParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(PerimeterLineParam_t), 0, sizeof(PerimeterLineParam_t));
        temp_param[i].Sensitive = 50;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].TargetValidity = 3;
#ifdef _SUPPORT_THERMAL_
        if (i == 0)
        {
            temp_param[i].MinPixel = 64;
        }
        else if (i == 1)
        {
            temp_param[i].MinPixel = 32;
        }
#else
        temp_param[i].MinPixel = 64;
#endif
        temp_param[i].MaxPixel = 640;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = 0;
        temp_param[i].FtpVdUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].ChnSwitch = SWITCH_OFF;

        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;

        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);

        return true;
    }

    bool PerimeterLineParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarmlcdPm, sizeof(_alarmlcdPm), 0, sizeof(_alarmlcdPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmlcdPm), i);
        }
        return true;
    }

    bool PerimeterLineParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmlcdPm), i);
        }
        return true;
    }

    void PerimeterLineParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	PerimeterLineParam_Data end*************/

    /*********************	PerimeterParam_Data start*************/
    PerimeterParam_Data::PerimeterParam_Data() : JsonparamBase(TYPE_ALARM_PEA_PERIMETER)
    {
        rs_memset_s(_alarmpidPm, sizeof(_alarmpidPm), 0, sizeof(_alarmpidPm));
    }

    bool PerimeterParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmpidPm[itmpChn].ChnSwitch);
                    Getdata4json_int("AlarmOutTime", tMainVal, _alarmpidPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordDelayTime", tMainVal, _alarmpidPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarmpidPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("EmailLink", tMainVal, _alarmpidPm[itmpChn].EmailLink);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarmpidPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmpidPm[itmpChn].RecordLink);
                    Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmpidPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmpidPm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("CloudSwitch", tMainVal, _alarmpidPm[itmpChn].CloudSwitch);
                    // Getdata4json_int("PushSwitch", tMainVal, _alarmpidPm[itmpChn].PushSwitch);

                    Getdata4json_int("RuleSwitch", tMainVal, _alarmpidPm[itmpChn].RuleSwitch);
                    Getdata4json_int("RuleType", tMainVal, _alarmpidPm[itmpChn].RuleType);
                    Getdata4json_int("Scene", tMainVal, _alarmpidPm[itmpChn].Scene);
                    Getdata4json_int("Sensitive", tMainVal, _alarmpidPm[itmpChn].Sensitive);
                    Getdata4json_int("IVALines", tMainVal, _alarmpidPm[itmpChn].IVALines);
                    Getdata4json_int("DrawLineEnable", tMainVal, _alarmpidPm[itmpChn].DrawLineEnable);
                    Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmpidPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmpidPm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CheckPdVd", tMainVal, _alarmpidPm[itmpChn].CheckPdVd);
                    // Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmpidPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarmpidPm[itmpChn].CloudVdSwitch);
                    Getdata4json_line("RuleLine", jsonDoc, tMainVal, _alarmpidPm[itmpChn].RuleLine,
                                      sizeof(_alarmpidPm[itmpChn].RuleLine) / sizeof(_alarmpidPm[itmpChn].RuleLine[0]));
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmpidPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("IoSwitch", tMainVal, _alarmpidPm[itmpChn].IoSwitch);
                    Getdata4json_arrstring("RuleName", jsonDoc, tMainVal, _alarmpidPm[itmpChn].RuleName,
                                           sizeof(_alarmpidPm[itmpChn].RuleName) / sizeof(_alarmpidPm[itmpChn].RuleName[0]));
                    Getdata4json_arrstring("AnalyticsModuleName", jsonDoc, tMainVal, _alarmpidPm[itmpChn].AnalyticsModuleName,
                                           sizeof(_alarmpidPm[itmpChn].AnalyticsModuleName) / sizeof(_alarmpidPm[itmpChn].AnalyticsModuleName[0]));
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }

    bool PerimeterParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmpidPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _alarmpidPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _alarmpidPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarmpidPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailLink", _alarmpidPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarmpidPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmpidPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpUploadSwitch", _alarmpidPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmpidPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudSwitch", _alarmpidPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
            // tobjVal.AddMember("PushSwitch", _alarmpidPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());

            tobjVal.AddMember("RuleSwitch", _alarmpidPm[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleType", _alarmpidPm[itmpChn].RuleType, jsonDoc.GetAllocator());
            tobjVal.AddMember("Scene", _alarmpidPm[itmpChn].Scene, jsonDoc.GetAllocator());
            tobjVal.AddMember("Sensitive", _alarmpidPm[itmpChn].Sensitive, jsonDoc.GetAllocator());
            tobjVal.AddMember("IVALines", _alarmpidPm[itmpChn].IVALines, jsonDoc.GetAllocator());
            tobjVal.AddMember("DrawLineEnable", _alarmpidPm[itmpChn].DrawLineEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdUploadSwitch", _alarmpidPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmpidPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CheckPdVd", _alarmpidPm[itmpChn].CheckPdVd, jsonDoc.GetAllocator());
            // tobjVal.AddMember("DeterrenceLinkSwitch", _alarmpidPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarmpidPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            Add2arrLinemember("RuleLine", jsonDoc, tobjVal, _alarmpidPm[itmpChn].RuleLine,
                              sizeof(_alarmpidPm[itmpChn].RuleLine) / sizeof(_alarmpidPm[itmpChn].RuleLine[0]));
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarmpidPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarmpidPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            Add2arrStringMember("RuleName", tobjVal, jsonDoc, &_alarmpidPm[itmpChn].RuleName[0],
                                sizeof(_alarmpidPm[itmpChn].RuleName) / sizeof(_alarmpidPm[itmpChn].RuleName[0]));
            Add2arrStringMember("AnalyticsModuleName", tobjVal, jsonDoc, &_alarmpidPm[itmpChn].AnalyticsModuleName[0],
                                sizeof(_alarmpidPm[itmpChn].AnalyticsModuleName) / sizeof(_alarmpidPm[itmpChn].AnalyticsModuleName[0]));

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool PerimeterParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_U8 MaxSwitch = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmpidPm[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarmpidPm[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].AlarmOutTime > 6)
            {
                _alarmpidPm[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].RecordDelayTime > 254)
            {
                _alarmpidPm[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].AlarmOutManager > MaxSwitch)
            {
                _alarmpidPm[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].EmailLink > MaxSwitch)
            {
                _alarmpidPm[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].RecordSwitch > MaxSwitch)
            {
                _alarmpidPm[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarmpidPm[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].CloudSwitch > MaxSwitch)
            {
                _alarmpidPm[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].RuleSwitch > 15) 
            {
                _alarmpidPm[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].RuleType > 170) 
            {
                _alarmpidPm[i].RuleType = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].Sensitive > 3) 
            {
                _alarmpidPm[i].Sensitive = 0;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].Scene >= SWITCH_INVALID)
            {
                _alarmpidPm[i].Scene = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
            {
                _alarmpidPm[i].DeterrenceLinkSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmpidPm[i].IoSwitch >= SWITCH_INVALID)
            {
                _alarmpidPm[i].IoSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarmpidPm[i].RuleName[num]) < sizeof(_alarmpidPm[i].RuleName[num]))
                {
                    rs_sprintf_s(_alarmpidPm[i].RuleName[num], sizeof(_alarmpidPm[i].RuleName[num]), "PID_rule%d", num);
                }
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarmpidPm[i].AnalyticsModuleName[num]) < sizeof(_alarmpidPm[i].AnalyticsModuleName[num]))
                {
                    // rs_memset_s(_alarmpidPm[i].AnalyticsModuleName[num], sizeof(_alarmpidPm[i].AnalyticsModuleName[num]), 0, sizeof(_alarmpidPm[i].AnalyticsModuleName[num]));
                    rs_sprintf_s(_alarmpidPm[i].AnalyticsModuleName[num], sizeof(_alarmpidPm[i].AnalyticsModuleName[num]), "PIDAnalyticsModuleName%d", num);
                }
            }
        }

        return true;
    }
    void PerimeterParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmpidPm), _alarmpidPm, sizeof(_alarmpidPm));
    }
    void PerimeterParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmpidPm[i], sizeof(_alarmpidPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmpidPm, sizeof(_alarmpidPm), param, sizeof(_alarmpidPm));
        }
    }
    void *PerimeterParam_Data::GetParamStructPtr()
    {
        return (void *)_alarmpidPm;
    }

    bool PerimeterParam_Data::GetParamDataIsArray() { return true; }

    void *PerimeterParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        PerimeterParam_t *pm = new PerimeterParam_t[MAX_CHN_NUM];
        tsz = sizeof(PerimeterParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmpidPm, tsz);

        return (void *)pm;
    }

    bool PerimeterParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        PerimeterParam_t *temp_param = (PerimeterParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(PerimeterParam_t), 0, sizeof(PerimeterParam_t));
        temp_param[i].Sensitive = 1;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = 0;
        temp_param[i].FtpVdUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].ChnSwitch = SWITCH_OFF;
        temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;

        for (int num = 0; num < MAX_RULES_NUM; num++)
        {
            rs_sprintf_s(temp_param[i].RuleName[num], sizeof(temp_param[i].RuleName[num]), "PID_rule%d", num);
        }

        for (int num = 0; num < MAX_RULES_NUM; num++)
        {
            // rs_memset_s(temp_param[i].AnalyticsModuleName[num], sizeof(temp_param[i].AnalyticsModuleName[num]), 0, sizeof(temp_param[i].AnalyticsModuleName[num]));
            rs_sprintf_s(temp_param[i].AnalyticsModuleName[num], sizeof(temp_param[i].AnalyticsModuleName[num]), "PIDAnalyticsModuleName%d", num);
        }
        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);

        return true;
    }

    bool PerimeterParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarmpidPm, sizeof(_alarmpidPm), 0, sizeof(_alarmpidPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmpidPm), i);
        }
        return true;
    }

    bool PerimeterParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmpidPm), i);
        }
        return true;
    }

    void PerimeterParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	PerimeterParam_Data end*************/

    /*********************	OscParam_t_Data start*************/
    OscParam_t_Data::OscParam_t_Data() : JsonparamBase(TYPE_ALARM_OSC)
    {
        rs_memset_s(_alarmsodPm, sizeof(_alarmsodPm), 0, sizeof(_alarmsodPm));
    }

    bool OscParam_t_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmsodPm[itmpChn].ChnSwitch);
                    Getdata4json_int("AlarmOutTime", tMainVal, _alarmsodPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordDelayTime", tMainVal, _alarmsodPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarmsodPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("EmailLink", tMainVal, _alarmsodPm[itmpChn].EmailLink);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarmsodPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmsodPm[itmpChn].RecordLink);
                    Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmsodPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmsodPm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("CloudSwitch", tMainVal, _alarmsodPm[itmpChn].CloudSwitch);
                    // Getdata4json_int("PushSwitch", tMainVal, _alarmsodPm[itmpChn].PushSwitch);

                    Getdata4json_int("RuleSwitch", tMainVal, _alarmsodPm[itmpChn].RuleSwitch);
                    Getdata4json_int("RuleType", tMainVal, _alarmsodPm[itmpChn].RuleType);
                    Getdata4json_arr("RuleRectEnable", jsonDoc, tMainVal, _alarmsodPm[itmpChn].RuleRectEnable,
                                     sizeof(_alarmsodPm[itmpChn].RuleRectEnable) / sizeof(_alarmsodPm[itmpChn].RuleRectEnable[0]));
                    Getdata4json_int("Scene", tMainVal, _alarmsodPm[itmpChn].Scene);
                    Getdata4json_int("Sensitive", tMainVal, _alarmsodPm[itmpChn].Sensitive);
                    Getdata4json_int("IVALines", tMainVal, _alarmsodPm[itmpChn].IVALines);
                    Getdata4json_int("DrawLineEnable", tMainVal, _alarmsodPm[itmpChn].DrawLineEnable);
                    Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmsodPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmsodPm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmsodPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarmsodPm[itmpChn].CloudVdSwitch);
                    Getdata4json_int("IoSwitch", tMainVal, _alarmsodPm[itmpChn].IoSwitch);
                    Getdata4json_line("RuleRect", jsonDoc, tMainVal, _alarmsodPm[itmpChn].RuleRect,
                                      sizeof(_alarmsodPm[itmpChn].RuleRect) / sizeof(_alarmsodPm[itmpChn].RuleRect[0]));
                    Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarmsodPm[itmpChn].ptzLinkageInfo);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }
    bool OscParam_t_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmsodPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _alarmsodPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _alarmsodPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarmsodPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailLink", _alarmsodPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarmsodPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmsodPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpUploadSwitch", _alarmsodPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmsodPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudSwitch", _alarmsodPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
            // tobjVal.AddMember("PushSwitch", _alarmsodPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleSwitch", _alarmsodPm[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleType", _alarmsodPm[itmpChn].RuleType, jsonDoc.GetAllocator());
            AddArrMember("RuleRectEnable", jsonDoc, tobjVal, _alarmsodPm[itmpChn].RuleRectEnable,
                         sizeof(_alarmsodPm[itmpChn].RuleRectEnable) / sizeof(_alarmsodPm[itmpChn].RuleRectEnable[0]));
            tobjVal.AddMember("Scene", _alarmsodPm[itmpChn].Scene, jsonDoc.GetAllocator());
            tobjVal.AddMember("Sensitive", _alarmsodPm[itmpChn].Sensitive, jsonDoc.GetAllocator());
            tobjVal.AddMember("IVALines", _alarmsodPm[itmpChn].IVALines, jsonDoc.GetAllocator());
            tobjVal.AddMember("DrawLineEnable", _alarmsodPm[itmpChn].DrawLineEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdUploadSwitch", _alarmsodPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmsodPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarmsodPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarmsodPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarmsodPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            Add2arrLinemember("RuleRect", jsonDoc, tobjVal, _alarmsodPm[itmpChn].RuleRect,
                              sizeof(_alarmsodPm[itmpChn].RuleRect) / sizeof(_alarmsodPm[itmpChn].RuleRect[0]));
            Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmsodPm[itmpChn].ptzLinkageInfo);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }
    bool OscParam_t_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_S32 MaxSwitch = 0;
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmsodPm[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarmsodPm[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].AlarmOutTime > 4)
            {
                _alarmsodPm[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].RecordDelayTime > 254)
            {
                _alarmsodPm[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].AlarmOutManager > MaxSwitch)
            {
                _alarmsodPm[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].EmailLink > MaxSwitch)
            {
                _alarmsodPm[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].RecordSwitch > MaxSwitch)
            {
                _alarmsodPm[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarmsodPm[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].CloudSwitch > MaxSwitch)
            {
                _alarmsodPm[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].RuleSwitch > 15) 
            {
                _alarmsodPm[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].RuleType > 170) 
            {
                _alarmsodPm[i].RuleType = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].Sensitive > 3) 
            {
                _alarmsodPm[i].Sensitive = 0;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].Scene >= SWITCH_INVALID)
            {
                _alarmsodPm[i].Scene = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
            {
                _alarmsodPm[i].DeterrenceLinkSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].IoSwitch >= SWITCH_INVALID)
            {
                _alarmsodPm[i].IoSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarmsodPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarmsodPm[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmsodPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmsodPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarmsodPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
        }
        return true;
    }
    void OscParam_t_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmsodPm), _alarmsodPm, sizeof(_alarmsodPm))
    }
    void OscParam_t_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmsodPm[i], sizeof(_alarmsodPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmsodPm, sizeof(_alarmsodPm), param, sizeof(_alarmsodPm));
        }
    }
    void *OscParam_t_Data::GetParamStructPtr()
    {
        return (void *)_alarmsodPm;
    }
    bool OscParam_t_Data::GetParamDataIsArray() { return true; }

    void *OscParam_t_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        OscParam_t *pm = new OscParam_t[MAX_CHN_NUM];
        tsz = sizeof(OscParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmsodPm, tsz);

        return (void *)pm;
    }

    bool OscParam_t_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        OscParam_t *temp_param = (OscParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(OscParam_t), 0, sizeof(OscParam_t));
        temp_param[i].Sensitive = 1;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = 0;
        temp_param[i].FtpVdUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].ChnSwitch = SWITCH_OFF;
        temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;

        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;

        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);

        return true;
    }

    bool OscParam_t_Data::SetDefaultParam()
    {
        rs_memset_s(_alarmsodPm, sizeof(_alarmsodPm), 0, sizeof(_alarmsodPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmsodPm), i);
        }
        return true;
    }

    bool OscParam_t_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmsodPm), i);
        }
        return true;
    }

    void OscParam_t_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	OscParam_t_Data end*************/

    /*********************	ParamPdfdcc_Base start *****************/
    bool ParamPdfdcc_Base::Parsedata2Basestruct(std::string &tTypeName, hl::json::document &jsonDoc, int Chn)
    {
        bool ret = false;
        auto valIt = jsonDoc.FindMember(tTypeName);
        int itmpChn = 0;
        if (valIt != jsonDoc.MemberEnd() && valIt->value.IsArray())
        {
            for (unsigned int j = 0; j < valIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = valIt->value[j];
                JsonparamBase::Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    JsonparamBase::Getdata4json_int("ChnSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].ChnSwitch);
                    JsonparamBase::Getdata4json_int("AlarmOutTime", tMainVal, _alarm_Intpdfdcc[itmpChn].AlarmOutTime);
                    JsonparamBase::Getdata4json_int("RecordDelayTime", tMainVal, _alarm_Intpdfdcc[itmpChn].RecordDelayTime);
                    JsonparamBase::Getdata4json_int("AlarmOutManager", tMainVal, _alarm_Intpdfdcc[itmpChn].AlarmOutManager);
                    JsonparamBase::Getdata4json_int("EmailLink", tMainVal, _alarm_Intpdfdcc[itmpChn].EmailLink);
                    JsonparamBase::Getdata4json_int("RecordSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].RecordSwitch);
                    JsonparamBase::Getdata4json_int("RecordLink", tMainVal, _alarm_Intpdfdcc[itmpChn].RecordLink);
                    JsonparamBase::Getdata4json_int("FtpUploadSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].FtpUploadSwitch);
                    JsonparamBase::Getdata4json_int("FtpPicLinkChn", tMainVal, _alarm_Intpdfdcc[itmpChn].FtpPicLinkChn);
                    JsonparamBase::Getdata4json_int("CloudSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].CloudSwitch);
                    JsonparamBase::Getdata4json_int("PushSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].PushSwitch);
                    JsonparamBase::Getdata4json_int("RuleSwitchCloud", tMainVal, _alarm_Intpdfdcc[itmpChn].RuleSwitch);
                    JsonparamBase::Getdata4json_int("RuleType", tMainVal, _alarm_Intpdfdcc[itmpChn].RuleType);
                    JsonparamBase::Getdata4json_int("Scene", tMainVal, _alarm_Intpdfdcc[itmpChn].Scene);
                    JsonparamBase::Getdata4json_int("Sensitive", tMainVal, _alarm_Intpdfdcc[itmpChn].Sensitive);
                    JsonparamBase::Getdata4json_int("IVALines", tMainVal, _alarm_Intpdfdcc[itmpChn].IVALines);
                    JsonparamBase::Getdata4json_int("RuleTypeAddCloud", tMainVal, _alarm_Intpdfdcc[itmpChn].RuleTypeAdd);
                    JsonparamBase::Getdata4json_int("DrawLineEnable", tMainVal, _alarm_Intpdfdcc[itmpChn].DrawLineEnable);
                    JsonparamBase::Getdata4json_int("SnapInterval", tMainVal, _alarm_Intpdfdcc[itmpChn].SnapInterval);
                    JsonparamBase::Getdata4json_int("FaceEnhance", tMainVal, _alarm_Intpdfdcc[itmpChn].FaceEnhance);
                    JsonparamBase::Getdata4json_int("SmartMosaic", tMainVal, _alarm_Intpdfdcc[itmpChn].SmartMosaic);
                    JsonparamBase::Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].FtpVdUploadSwitch);
                    JsonparamBase::Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarm_Intpdfdcc[itmpChn].FtpVideoLinkChn);
                    JsonparamBase::Getdata4json_int("CloudVdSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].CloudVdSwitch);
                    JsonparamBase::Getdata4json_line("RuleLineCloud", jsonDoc, tMainVal, _alarm_Intpdfdcc[itmpChn].RuleLine,
                                                     sizeof(_alarm_Intpdfdcc[itmpChn].RuleLine) / sizeof(_alarm_Intpdfdcc[itmpChn].RuleLine[0]));
                    JsonparamBase::Getdata4json_int("PrivacyAgreement", tMainVal, _alarm_Intpdfdcc[itmpChn].PrivacyAgreement);
                    JsonparamBase::Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].DeterrenceLinkSwitch);
                    JsonparamBase::Getdata4json_int("IoSwitch", tMainVal, _alarm_Intpdfdcc[itmpChn].IoSwitch);
                    JsonparamBase::Getdata4json_arrstring("RuleName", jsonDoc, tMainVal, _alarm_Intpdfdcc[itmpChn].RuleName,
                                                          sizeof(_alarm_Intpdfdcc[itmpChn].RuleName) / sizeof(_alarm_Intpdfdcc[itmpChn].RuleName[0]));
                    JsonparamBase::Getdata4json_arrstring("AnalyticsModuleName", jsonDoc, tMainVal, _alarm_Intpdfdcc[itmpChn].AnalyticsModuleName,
                                                          sizeof(_alarm_Intpdfdcc[itmpChn].AnalyticsModuleName) / sizeof(_alarm_Intpdfdcc[itmpChn].AnalyticsModuleName[0]));
                    JsonparamBase::Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarm_Intpdfdcc[itmpChn].ptzLinkageInfo);
                    {
                        bool hasMem = JsonparamBase::Getdata4json_arr("newSensitive", jsonDoc, tMainVal, _alarm_Intpdfdcc[itmpChn].newSensitive, MAX_RULES_NUM);
                        if (!hasMem) 
                        {
                            for (int i = 0; i < MAX_RULES_NUM; i++)
                            {
                                _alarm_Intpdfdcc[itmpChn].newSensitive[i] = _alarm_Intpdfdcc[itmpChn].Sensitive;
                            }
                        }
                    }
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }

    bool ParamPdfdcc_Base::ToJsonObject_Base(hl::json::document &jsonDoc, hl::json::Value &tobjVal, int itmpChn)
    {
        // tobjVal.SetObject();
        tobjVal.AddMember("ChnSwitch", _alarm_Intpdfdcc[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("AlarmOutTime", _alarm_Intpdfdcc[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
        tobjVal.AddMember("RecordDelayTime", _alarm_Intpdfdcc[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
        tobjVal.AddMember("AlarmOutManager", _alarm_Intpdfdcc[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
        tobjVal.AddMember("EmailLink", _alarm_Intpdfdcc[itmpChn].EmailLink, jsonDoc.GetAllocator());
        tobjVal.AddMember("RecordSwitch", _alarm_Intpdfdcc[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("RecordLink", _alarm_Intpdfdcc[itmpChn].RecordLink, jsonDoc.GetAllocator());
        tobjVal.AddMember("FtpUploadSwitch", _alarm_Intpdfdcc[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FtpPicLinkChn", _alarm_Intpdfdcc[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
        tobjVal.AddMember("CloudSwitch", _alarm_Intpdfdcc[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("PushSwitch", _alarm_Intpdfdcc[itmpChn].PushSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("RuleSwitchCloud", _alarm_Intpdfdcc[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("RuleType", _alarm_Intpdfdcc[itmpChn].RuleType, jsonDoc.GetAllocator());
        tobjVal.AddMember("Scene", _alarm_Intpdfdcc[itmpChn].Scene, jsonDoc.GetAllocator());
        tobjVal.AddMember("Sensitive", _alarm_Intpdfdcc[itmpChn].Sensitive, jsonDoc.GetAllocator());
        tobjVal.AddMember("IVALines", _alarm_Intpdfdcc[itmpChn].IVALines, jsonDoc.GetAllocator());
        tobjVal.AddMember("RuleTypeAddCloud", _alarm_Intpdfdcc[itmpChn].RuleTypeAdd, jsonDoc.GetAllocator());
        tobjVal.AddMember("DrawLineEnable", _alarm_Intpdfdcc[itmpChn].DrawLineEnable, jsonDoc.GetAllocator());
        tobjVal.AddMember("SnapInterval", _alarm_Intpdfdcc[itmpChn].SnapInterval, jsonDoc.GetAllocator());
        tobjVal.AddMember("FaceEnhance", _alarm_Intpdfdcc[itmpChn].FaceEnhance, jsonDoc.GetAllocator());
        tobjVal.AddMember("SmartMosaic", _alarm_Intpdfdcc[itmpChn].SmartMosaic, jsonDoc.GetAllocator());
        tobjVal.AddMember("FtpVdUploadSwitch", _alarm_Intpdfdcc[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FtpVideoLinkChn", _alarm_Intpdfdcc[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
        tobjVal.AddMember("CloudVdSwitch", _alarm_Intpdfdcc[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
        JsonparamBase::Add2arrLinemember("RuleLineCloud", jsonDoc, tobjVal, _alarm_Intpdfdcc[itmpChn].RuleLine,
                                         sizeof(_alarm_Intpdfdcc[itmpChn].RuleLine) / sizeof(_alarm_Intpdfdcc[itmpChn].RuleLine[0]));
        tobjVal.AddMember("PrivacyAgreement", _alarm_Intpdfdcc[itmpChn].PrivacyAgreement, jsonDoc.GetAllocator());
        tobjVal.AddMember("DeterrenceLinkSwitch", _alarm_Intpdfdcc[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("IoSwitch", _alarm_Intpdfdcc[itmpChn].IoSwitch, jsonDoc.GetAllocator());
        JsonparamBase::Add2arrStringMember("RuleName", tobjVal, jsonDoc, _alarm_Intpdfdcc[itmpChn].RuleName,
                                           sizeof(_alarm_Intpdfdcc[itmpChn].RuleName) / sizeof(_alarm_Intpdfdcc[itmpChn].RuleName[0]));
        JsonparamBase::Add2arrStringMember("AnalyticsModuleName", tobjVal, jsonDoc, _alarm_Intpdfdcc[itmpChn].AnalyticsModuleName,
                                           sizeof(_alarm_Intpdfdcc[itmpChn].AnalyticsModuleName) / sizeof(_alarm_Intpdfdcc[itmpChn].AnalyticsModuleName[0]));
        JsonparamBase::Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarm_Intpdfdcc[itmpChn].ptzLinkageInfo);
        JsonparamBase::AddArrMember("newSensitive", jsonDoc, tobjVal, _alarm_Intpdfdcc[itmpChn].newSensitive,
                                    sizeof(_alarm_Intpdfdcc[itmpChn].newSensitive) / sizeof(_alarm_Intpdfdcc[itmpChn].newSensitive[0]));

        return true;
    }

    /*********************	ParamPdfdcc_Base end *****************/

    /*********************	ParamPdfd_Base start *****************/
    bool ParamPdfd_Base::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
        {
            int ret = Parsedata2Basestruct(tTypeName, jsonDoc);
            if (ret == false)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }

            ret = Parsedata2UnionStruct(tTypeName, jsonDoc);
            if (ret == false)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }

        return true;
    }

    bool ParamPdfd_Base::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            int ret = ToJsonObject_Base(jsonDoc, tobjVal, itmpChn);
            if (ret == false)
            {
                DEBUG("ToJsonObject fail...");
                return false;
            }
            ret = ToJsonObject4Union(jsonDoc, tobjVal, itmpChn);
            if (ret == false)
            {
                DEBUG("ToJsonObject fail...");
                return false;
            }
            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    void ParamPdfd_Base::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarm_Intpdfdcc), _alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc));
    }
    void ParamPdfd_Base::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarm_Intpdfdcc[i], sizeof(_alarm_Intpdfdcc[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc), param, sizeof(_alarm_Intpdfdcc));
        }
    }
    void *ParamPdfd_Base::GetParamStructPtr()
    {
        return (void *)_alarm_Intpdfdcc;
    }

    bool ParamPdfd_Base::Parsedata2UnionStruct(std::string &tTypeName, hl::json::document &jsonDoc, int Chn)
    {
        bool ret = false;
        int itmpChn = 0;
        auto valIt = jsonDoc.FindMember(tTypeName);
        if (valIt != jsonDoc.MemberEnd() && valIt->value.IsArray())
        {
            for (unsigned int j = 0; j < valIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = valIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("SnapModel", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.SnapModel);
                    Getdata4json_int("SnapFrameNum", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.SnapFrameNum);
                    Getdata4json_int("RollRange", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.RollRange);
                    Getdata4json_int("PitchRange", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.PitchRange);
                    Getdata4json_int("YawRange", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.YawRange);
                    Getdata4json_int("BlurStage", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.BlurStage);
                    Getdata4json_int("MinPixel", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.MinPixel);
                    Getdata4json_int("RuleKind", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.RuleKind);
                    Getdata4json_int("FaceType", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.FaceType);
                    Getdata4json_int("DetectType", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.DetectType);
                    Getdata4json_int("MotionDet", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.MotionDet);
                    Getdata4json_int("MaxPixel", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.MaxPixel);
                    Getdata4json_int("isEnableAttribute", tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.isEnableAttribute);
                    {
                        bool hasMem = Getdata4json_arr("newDetecType", jsonDoc, tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.newDetecType, MAX_RULES_NUM);
                        if (!hasMem) 
                        {
                            for (int i = 0; i < MAX_RULES_NUM; i++)
                            {
                                _alarm_Intpdfdcc[itmpChn].pdfd.newDetecType[i] = _alarm_Intpdfdcc[itmpChn].pdfd.DetectType;
                            }
                        }
                        hasMem = Getdata4json_arr("newMotionDet", jsonDoc, tMainVal, _alarm_Intpdfdcc[itmpChn].pdfd.newMotionDet, MAX_RULES_NUM);
                        if (!hasMem) 
                        {
                            for (int i = 0; i < MAX_RULES_NUM; i++)
                            {
                                _alarm_Intpdfdcc[itmpChn].pdfd.newMotionDet[i] = _alarm_Intpdfdcc[itmpChn].pdfd.MotionDet;
                            }
                        }
                    }
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }

        return true;
    }

    bool ParamPdfd_Base::ToJsonObject4Union(hl::json::document &jsonDoc, hl::json::Value &jsonVal, int itmpChn)
    {
        // jsonVal.SetObject();
        jsonVal.AddMember("SnapModel", _alarm_Intpdfdcc[itmpChn].pdfd.SnapModel, jsonDoc.GetAllocator());
        jsonVal.AddMember("SnapFrameNum", _alarm_Intpdfdcc[itmpChn].pdfd.SnapFrameNum, jsonDoc.GetAllocator());
        jsonVal.AddMember("RollRange", _alarm_Intpdfdcc[itmpChn].pdfd.RollRange, jsonDoc.GetAllocator());
        jsonVal.AddMember("PitchRange", _alarm_Intpdfdcc[itmpChn].pdfd.PitchRange, jsonDoc.GetAllocator());
        jsonVal.AddMember("YawRange", _alarm_Intpdfdcc[itmpChn].pdfd.YawRange, jsonDoc.GetAllocator());
        jsonVal.AddMember("BlurStage", _alarm_Intpdfdcc[itmpChn].pdfd.BlurStage, jsonDoc.GetAllocator());
        jsonVal.AddMember("MinPixel", _alarm_Intpdfdcc[itmpChn].pdfd.MinPixel, jsonDoc.GetAllocator());
        jsonVal.AddMember("RuleKind", _alarm_Intpdfdcc[itmpChn].pdfd.RuleKind, jsonDoc.GetAllocator());
        jsonVal.AddMember("FaceType", _alarm_Intpdfdcc[itmpChn].pdfd.FaceType, jsonDoc.GetAllocator());
        jsonVal.AddMember("DetectType", _alarm_Intpdfdcc[itmpChn].pdfd.DetectType, jsonDoc.GetAllocator());
        jsonVal.AddMember("MotionDet", _alarm_Intpdfdcc[itmpChn].pdfd.MotionDet, jsonDoc.GetAllocator());
        jsonVal.AddMember("MaxPixel", _alarm_Intpdfdcc[itmpChn].pdfd.MaxPixel, jsonDoc.GetAllocator());
        jsonVal.AddMember("isEnableAttribute", _alarm_Intpdfdcc[itmpChn].pdfd.isEnableAttribute, jsonDoc.GetAllocator());
        AddArrMember("newDetecType", jsonDoc, jsonVal, _alarm_Intpdfdcc[itmpChn].pdfd.newDetecType, MAX_RULES_NUM);
        AddArrMember("newMotionDet", jsonDoc, jsonVal, _alarm_Intpdfdcc[itmpChn].pdfd.newMotionDet, MAX_RULES_NUM);

        return true;
    }

    /*********************	ParamPdfd_Base end *****************/

    /*********************	FDAlarmParam_Data start *****************/
    FDAlarmParam_Data::FDAlarmParam_Data() : ParamPdfd_Base(TYPE_ALARM_FD)
    {
        rs_memset_s(_alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc), 0, sizeof(_alarm_Intpdfdcc));
    }

    bool FDAlarmParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_S32 MaxSwitch = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarm_Intpdfdcc[i].PrivacyAgreement >= 3)
            {
                _alarm_Intpdfdcc[i].PrivacyAgreement = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].DeterrenceLinkSwitch >= 2)
            {
                _alarm_Intpdfdcc[i].DeterrenceLinkSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].IoSwitch >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].IoSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].AlarmOutTime > 4)
            {
                _alarm_Intpdfdcc[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RecordDelayTime > 254)
            {
                _alarm_Intpdfdcc[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].AlarmOutManager > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].EmailLink > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RecordSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].CloudSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].FaceEnhance >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].FaceEnhance = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].SmartMosaic >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].SmartMosaic = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].PushSwitch >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].PushSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RuleSwitch > 15) 
            {
                _alarm_Intpdfdcc[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RuleType > 170) 
            {
                _alarm_Intpdfdcc[i].RuleType = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].Sensitive > 100 || _alarm_Intpdfdcc[i].Sensitive < 1)
            {
                _alarm_Intpdfdcc[i].Sensitive = 60;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].Scene >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].Scene = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].SnapInterval > 255 || _alarm_Intpdfdcc[i].SnapInterval < 1)
            {
                _alarm_Intpdfdcc[i].SnapInterval = 2;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.RollRange > 180)
            {
#if defined(_SDK_HI_3519_32M_) || defined(_SDK_HI_3519_32M_M256M_)
                _alarm_Intpdfdcc[i].pdfd.RollRange = 30;
#else
                _alarm_Intpdfdcc[i].pdfd.RollRange = 45;
#endif
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.PitchRange > 180)
            {
#if defined(_SDK_HI_3519_32M_) || defined(_SDK_HI_3519_32M_M256M_)
                _alarm_Intpdfdcc[i].pdfd.PitchRange = 30;
#else
                _alarm_Intpdfdcc[i].pdfd.PitchRange = 45;
#endif
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.YawRange > 180)
            {
                _alarm_Intpdfdcc[i].pdfd.YawRange = 45;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.BlurStage > 100)
            {
                _alarm_Intpdfdcc[i].pdfd.BlurStage = 100;
                s8RetValue += -1;
            }
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || \
    defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9853X__)
            if (_alarm_Intpdfdcc[i].pdfd.SnapFrameNum > 255 || _alarm_Intpdfdcc[i].pdfd.SnapFrameNum < 1)
            {
                _alarm_Intpdfdcc[i].pdfd.SnapFrameNum = 1;
                s8RetValue += -1;
            }
#else
            if (_alarm_Intpdfdcc[i].pdfd.SnapFrameNum > 3 || _alarm_Intpdfdcc[i].pdfd.SnapFrameNum < 1)
            {
                _alarm_Intpdfdcc[i].pdfd.SnapFrameNum = 1;
                s8RetValue += -1;
            }
#endif
            if (_alarm_Intpdfdcc[i].pdfd.SnapModel > 5)
            {
                _alarm_Intpdfdcc[i].pdfd.SnapModel = 2;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.MinPixel > 1080 || _alarm_Intpdfdcc[i].pdfd.MinPixel < 32 || _alarm_Intpdfdcc[i].pdfd.MinPixel >= _alarm_Intpdfdcc[i].pdfd.MaxPixel)
            {
                _alarm_Intpdfdcc[i].pdfd.MinPixel = 64;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.MaxPixel > 1080 || _alarm_Intpdfdcc[i].pdfd.MaxPixel < 320 || _alarm_Intpdfdcc[i].pdfd.MinPixel >= _alarm_Intpdfdcc[i].pdfd.MaxPixel)
            {
                _alarm_Intpdfdcc[i].pdfd.MaxPixel = 640;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.FaceType > 2)
            {
                _alarm_Intpdfdcc[i].pdfd.FaceType = 0;
                s8RetValue += -1;
            }
            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarm_Intpdfdcc[i].RuleName[num]) < sizeof(_alarm_Intpdfdcc[i].RuleName[num]))
                {
                    rs_sprintf_s(_alarm_Intpdfdcc[i].RuleName[num], sizeof(_alarm_Intpdfdcc[i].RuleName[num]), "FD_rule%d", num);
                }
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]) < sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]))
                {
                    // rs_memset_s(_alarm_Intpdfdcc[i].AnalyticsModuleName[num], sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]), 0, sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]));
                    rs_sprintf_s(_alarm_Intpdfdcc[i].AnalyticsModuleName[num], sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]), "MyFaceRecognitionModule%d", num);
                }
            }

            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].ChnSwitch == SWITCH_OFF && _alarm_Intpdfdcc[i].FaceEnhance != SWITCH_OFF)
            {
                _alarm_Intpdfdcc[i].FaceEnhance = SWITCH_OFF;
                s8RetValue += -1;
            }
        }

        return true;
    }

    bool FDAlarmParam_Data::GetParamDataIsArray() { return true; }

    void *FDAlarmParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        PDFDCCParam_t *pm = new PDFDCCParam_t[MAX_CHN_NUM];
        tsz = sizeof(PDFDCCParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarm_Intpdfdcc, tsz);

        return (void *)pm;
    }

    bool FDAlarmParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        PDFDCCParam_t *temp_param = (PDFDCCParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(PDFDCCParam_t), 0, sizeof(PDFDCCParam_t));
        temp_param[i].PrivacyAgreement = 0;
        temp_param[i].DeterrenceLinkSwitch = 0;
        temp_param[i].Sensitive = 60;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = SWITCH_OFF;
        temp_param[i].FtpVdUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = SWITCH_OFF;
        temp_param[i].ChnSwitch = SWITCH_OFF;
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__)
        temp_param[i].pdfd.SnapFrameNum = 1;
        temp_param[i].pdfd.RollRange = 30;
        temp_param[i].pdfd.PitchRange = 30;
#if 0
		temp_param[i].RuleLine[0].StartX = 30;
		temp_param[i].RuleLine[0].StartY = 30;
		temp_param[i].RuleLine[0].EndX = 30;
		temp_param[i].RuleLine[0].EndY = 545;
		temp_param[i].RuleLine[1].StartX = 675;
		temp_param[i].RuleLine[1].StartY = 545;
		temp_param[i].RuleLine[1].EndX = 675;
		temp_param[i].RuleLine[1].EndY = 30;
		temp_param[i].RuleLine[2].StartX = 675;
		temp_param[i].RuleLine[2].StartY = 30;
		temp_param[i].RuleLine[2].EndX = 675;
		temp_param[i].RuleLine[2].EndY = 30;
		temp_param[i].RuleLine[3].StartX = 675;
		temp_param[i].RuleLine[3].StartY = 30;
		temp_param[i].RuleLine[3].EndX = 675;
		temp_param[i].RuleLine[3].EndY = 30;
		temp_param[i].RuleLine[16].StartX = 322;
		temp_param[i].RuleLine[16].StartY = 30;
		temp_param[i].RuleLine[16].EndX = 322;
		temp_param[i].RuleLine[16].EndY = 545;
#endif
        temp_param[i].pdfd.MotionDet = 0;
#else
        temp_param[i].pdfd.SnapFrameNum = 3;
        temp_param[i].pdfd.RollRange = 45;
        temp_param[i].pdfd.PitchRange = 45;
#endif
        temp_param[i].pdfd.YawRange = 45;
        temp_param[i].pdfd.BlurStage = 100;
        temp_param[i].pdfd.MinPixel = 64;
        temp_param[i].pdfd.MaxPixel = 640;
        temp_param[i].SnapInterval = 2;
        temp_param[i].pdfd.SnapModel = 2;

        for (int num = 0; num < MAX_RULES_NUM; num++)
        {
            rs_sprintf_s(temp_param[i].RuleName[num], sizeof(temp_param[i].RuleName[num]), "FD_rule%d", num);
        }

        for (int num = 0; num < MAX_RULES_NUM; num++)
        {
            // rs_memset_s(temp_param[i].AnalyticsModuleName[num], sizeof(temp_param[i].AnalyticsModuleName[num]), 0, sizeof(temp_param[i].AnalyticsModuleName[num]));
            rs_sprintf_s(temp_param[i].AnalyticsModuleName[num], sizeof(temp_param[i].AnalyticsModuleName[num]), "MyFaceRecognitionModule%d", num);
        }
        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;

        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);

        return true;
    }

    bool FDAlarmParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc), 0, sizeof(_alarm_Intpdfdcc));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarm_Intpdfdcc), i);
        }
        return true;
    }

    bool FDAlarmParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarm_Intpdfdcc), i);
        }
        return true;
    }

    void FDAlarmParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	FDAlarmParam_Data end *****************/

    /*********************	PDAlarmParam_Data start *****************/
    PDAlarmParam_Data::PDAlarmParam_Data() : ParamPdfd_Base(TYPE_ALARM_PD)
    {
        rs_memset_s(_alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc), 0, sizeof(_alarm_Intpdfdcc));
    }

    bool PDAlarmParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_S32 MaxSwitch = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarm_Intpdfdcc[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].AlarmOutTime > 4)
            {
                _alarm_Intpdfdcc[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RecordDelayTime > 254)
            {
                _alarm_Intpdfdcc[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].AlarmOutManager > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].EmailLink > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RecordSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].CloudSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].PushSwitch >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].PushSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RuleSwitch > 15) 
            {
                _alarm_Intpdfdcc[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RuleType > 170) 
            {
                _alarm_Intpdfdcc[i].RuleType = 0;
                s8RetValue += -1;
            }
            if ((_alarm_Intpdfdcc[i].Sensitive > 100) || (_alarm_Intpdfdcc[i].Sensitive < 1))
            {
                _alarm_Intpdfdcc[i].Sensitive = 60;
                s8RetValue += -1;
            }
            for (int index = 0; index < MAX_RULES_NUM; index++)
            {
                if ((_alarm_Intpdfdcc[i].newSensitive[index] > 100) || (_alarm_Intpdfdcc[i].newSensitive[index] < 1))
                {
                    _alarm_Intpdfdcc[i].newSensitive[index] = 60;
                    s8RetValue += -1;
                }
            }
            if (_alarm_Intpdfdcc[i].Scene >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].Scene = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].DeterrenceLinkSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }

            if (_alarm_Intpdfdcc[i].SnapInterval > 255 || _alarm_Intpdfdcc[i].SnapInterval < 1)
            {
                _alarm_Intpdfdcc[i].SnapInterval = 2;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.RollRange > 180)
            {
                _alarm_Intpdfdcc[i].pdfd.RollRange = 30;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.PitchRange > 180)
            {
                _alarm_Intpdfdcc[i].pdfd.PitchRange = 30;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.YawRange > 180)
            {
                _alarm_Intpdfdcc[i].pdfd.YawRange = 45;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.BlurStage > 100)
            {
                _alarm_Intpdfdcc[i].pdfd.BlurStage = 100;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.SnapFrameNum > 255 || _alarm_Intpdfdcc[i].pdfd.SnapFrameNum < 1)
            {
                _alarm_Intpdfdcc[i].pdfd.SnapFrameNum = 1;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.SnapModel > 5)
            {
                _alarm_Intpdfdcc[i].pdfd.SnapModel = 2;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.MinPixel > 1080 || _alarm_Intpdfdcc[i].pdfd.MinPixel < 32 || _alarm_Intpdfdcc[i].pdfd.MinPixel >= _alarm_Intpdfdcc[i].pdfd.MaxPixel)
            {
                _alarm_Intpdfdcc[i].pdfd.MinPixel = 64;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].pdfd.MaxPixel > 1080 || _alarm_Intpdfdcc[i].pdfd.MaxPixel < 320 || _alarm_Intpdfdcc[i].pdfd.MinPixel >= _alarm_Intpdfdcc[i].pdfd.MaxPixel)
            {
                _alarm_Intpdfdcc[i].pdfd.MaxPixel = 640;
                s8RetValue += -1;
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarm_Intpdfdcc[i].RuleName[num]) < sizeof(_alarm_Intpdfdcc[i].RuleName[num]))
                {
                    rs_sprintf_s(_alarm_Intpdfdcc[i].RuleName[num], sizeof(_alarm_Intpdfdcc[i].RuleName[num]), "PD_rule%d", num);
                }
                if (pIpcJParmManage().getFuncSwitch()->SupportNewAIDetectType)
                {
                    if (_alarm_Intpdfdcc[i].pdfd.newDetecType[num] > 7 || _alarm_Intpdfdcc[i].pdfd.newDetecType[num] < 1)
                    {
                        _alarm_Intpdfdcc[i].pdfd.newDetecType[num] = 3;
                        s8RetValue += -1;
                    }
                }
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]) < sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]))
                {
                    // rs_memset_s(_alarm_Intpdfdcc[i].AnalyticsModuleName[num], sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]), 0, sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]));
                    rs_sprintf_s(_alarm_Intpdfdcc[i].AnalyticsModuleName[num], sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]), "PDAnalyticsModuleName%d", num);
                }
            }

            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
        }

        return true;
    }

    bool PDAlarmParam_Data::GetParamDataIsArray() { return true; }

    void *PDAlarmParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        PDFDCCParam_t *pm = new PDFDCCParam_t[MAX_CHN_NUM];
        tsz = sizeof(PDFDCCParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarm_Intpdfdcc, tsz);

        return (void *)pm;
    }

    bool PDAlarmParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        PDFDCCParam_t *temp_param = (PDFDCCParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(PDFDCCParam_t), 0, sizeof(PDFDCCParam_t));
        temp_param[i].Sensitive = 1;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = SWITCH_OFF;
        temp_param[i].FtpVdUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = SWITCH_OFF;
        temp_param[i].ChnSwitch = SWITCH_OFF;

        temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || \
    defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) ||           \
    defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9856X__) ||     \
    defined(__PLATFORM_NT9853X__)
        temp_param[i].pdfd.SnapFrameNum = 1;
        temp_param[i].pdfd.RollRange = 30;
        temp_param[i].pdfd.PitchRange = 30;
        temp_param[i].pdfd.DetectType = 3;
        temp_param[i].pdfd.YawRange = 45;
        temp_param[i].pdfd.BlurStage = 100;
#ifdef _SUPPORT_THERMAL_
        if (i == 0)
        {
            temp_param[i].pdfd.MinPixel = 64;
        }
        else if (i == 1)
        {
            temp_param[i].pdfd.MinPixel = 32;
        }
#else
        temp_param[i].pdfd.MinPixel = 64;
#endif

        temp_param[i].pdfd.MaxPixel = 640;
        temp_param[i].SnapInterval = 2;
        temp_param[i].pdfd.SnapModel = 0;
        temp_param[i].Sensitive = 60;
        temp_param[i].pdfd.MotionDet = 1;
        for (int index = 0; index < MAX_RULES_NUM; index++)
        {
            temp_param[i].pdfd.newDetecType[index] = temp_param[i].pdfd.DetectType;
            temp_param[i].newSensitive[index] = temp_param[i].Sensitive;
            temp_param[i].pdfd.newMotionDet[index] = temp_param[i].pdfd.MotionDet;
        }

#endif

        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;

        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);

        return true;
    }

    bool PDAlarmParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc), 0, sizeof(_alarm_Intpdfdcc));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarm_Intpdfdcc), i);
        }
        return true;
    }

    bool PDAlarmParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarm_Intpdfdcc), i);
        }
        return true;
    }

    void PDAlarmParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	PDAlarmParam_Data end *****************/

    /*********************	CCAlarmParam_Data start *****************/
    CCAlarmParam_Data::CCAlarmParam_Data() : JsonparamBase(TYPE_ALARM_CC)
    {
        rs_memset_s(_alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc), 0, sizeof(_alarm_Intpdfdcc));
    }

    bool CCAlarmParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
        int itmpChn = 0;
        {
            int ret = Parsedata2Basestruct(tTypeName, jsonDoc, itmpChn);
            if (ret == false)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
            ret = Parsedata2UnionStruct(tTypeName, jsonDoc, itmpChn);
            if (ret == false)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        return true;
    }
    bool CCAlarmParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            int ret = ToJsonObject_Base(jsonDoc, tobjVal, itmpChn);
            if (ret == false)
            {
                DEBUG("ToJsonObject fail...");
                return false;
            }
            ret = ToJsonObject4Union(jsonDoc, tobjVal, itmpChn);
            if (ret == false)
            {
                DEBUG("ToJsonObject fail...");
                return false;
            }
            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }
        return true;
    }

    bool CCAlarmParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_S32 MaxSwitch = 0;
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarm_Intpdfdcc[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].AlarmOutTime > 4)
            {
                _alarm_Intpdfdcc[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RecordDelayTime > 254)
            {
                _alarm_Intpdfdcc[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].AlarmOutManager > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].EmailLink > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RecordSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].CloudSwitch > MaxSwitch)
            {
                _alarm_Intpdfdcc[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RuleSwitch > 1) 
            {
                _alarm_Intpdfdcc[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].PushSwitch >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].PushSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].RuleType > 170) 
            {
                _alarm_Intpdfdcc[i].RuleType = 0;
                s8RetValue += -1;
            }
            if ((_alarm_Intpdfdcc[i].cc.AlarmNum < 1) || (_alarm_Intpdfdcc[i].cc.AlarmNum > 255))
            {
                _alarm_Intpdfdcc[i].cc.AlarmNum = 1;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].Sensitive > 3) 
            {
                _alarm_Intpdfdcc[i].Sensitive = 1;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].Scene >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].Scene = SWITCH_OFF;
                s8RetValue += -1;
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarm_Intpdfdcc[i].RuleName[num]) < sizeof(_alarm_Intpdfdcc[i].RuleName[num]))
                {
                    rs_sprintf_s(_alarm_Intpdfdcc[i].RuleName[num], sizeof(_alarm_Intpdfdcc[i].RuleName[num]), "CC_rule%d", num);
                }
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]) < sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]))
                {
                    // rs_memset_s(_alarm_Intpdfdcc[i].AnalyticsModuleName[num], sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]), 0, sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]));
                    rs_sprintf_s(_alarm_Intpdfdcc[i].AnalyticsModuleName[num], sizeof(_alarm_Intpdfdcc[i].AnalyticsModuleName[num]), "MyLineCountingModule%d", num);
                }
            }
            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarm_Intpdfdcc[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
        }

        return true;
    }

    void CCAlarmParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarm_Intpdfdcc), _alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc));
    }
    void CCAlarmParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarm_Intpdfdcc[i], sizeof(_alarm_Intpdfdcc[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc), param, sizeof(_alarm_Intpdfdcc));
        }
    }
    void *CCAlarmParam_Data::GetParamStructPtr()
    {
        return (void *)_alarm_Intpdfdcc;
    }

    bool CCAlarmParam_Data::GetParamDataIsArray() { return true; }

    void *CCAlarmParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        PDFDCCParam_t *pm = new PDFDCCParam_t[MAX_CHN_NUM];
        tsz = sizeof(PDFDCCParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarm_Intpdfdcc, tsz);

        return (void *)pm;
    }

    bool CCAlarmParam_Data::Parsedata2UnionStruct(std::string &tTypeName, hl::json::document &jsonDoc, int itmpChn)
    {
        bool ret = false;

        auto valIt = jsonDoc.FindMember(tTypeName);
        if (valIt != jsonDoc.MemberEnd() && valIt->value.IsArray())
        {
            for (unsigned int j = 0; j < valIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = valIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    GetvalueData4json_TimeSet("stStart", jsonDoc, tMainVal, &_alarm_Intpdfdcc[itmpChn].cc.stStart);
                    GetvalueData4json_TimeSet("stEnd", jsonDoc, tMainVal, &_alarm_Intpdfdcc[itmpChn].cc.stEnd);
                    Getdata4json_int("AlarmNum", tMainVal, _alarm_Intpdfdcc[itmpChn].cc.AlarmNum);
                    Getdata4json_int("CCRuleType", tMainVal, _alarm_Intpdfdcc[itmpChn].cc.CCRuleType);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }

        return true;
    }

    bool CCAlarmParam_Data::ToJsonObject4Union(hl::json::document &jsonDoc, hl::json::Value &jsonVal, int itmpChn)
    {
        // jsonVal.SetObject();
        Add2TimesetMember("stStart", jsonDoc, jsonVal, &_alarm_Intpdfdcc[itmpChn].cc.stStart);
        Add2TimesetMember("stEnd", jsonDoc, jsonVal, &_alarm_Intpdfdcc[itmpChn].cc.stEnd);
        jsonVal.AddMember("AlarmNum", _alarm_Intpdfdcc[itmpChn].cc.AlarmNum, jsonDoc.GetAllocator());
        jsonVal.AddMember("CCRuleType", _alarm_Intpdfdcc[itmpChn].cc.CCRuleType, jsonDoc.GetAllocator());

        return true;
    }

    bool CCAlarmParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        PDFDCCParam_t *temp_param = (PDFDCCParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(PDFDCCParam_t), 0, sizeof(PDFDCCParam_t));
        temp_param[i].Sensitive = 1;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].cc.CCRuleType = 1;
        temp_param[i].cc.stEnd.Hour = 23;
        temp_param[i].cc.stEnd.Minute = 59;
        temp_param[i].cc.stEnd.Second = 59;
        temp_param[i].cc.AlarmNum = 1;
        temp_param[i].FtpUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = 0;
        temp_param[i].FtpVdUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].ChnSwitch = 0;

        for (int num = 0; num < MAX_RULES_NUM; num++)
        {
            rs_sprintf_s(temp_param[i].RuleName[num], sizeof(temp_param[i].RuleName[num]), "CC_rule%d", num);
        }

        for (int num = 0; num < MAX_RULES_NUM; num++)
        {
            // rs_memset_s(temp_param[i].AnalyticsModuleName[num], sizeof(temp_param[i].AnalyticsModuleName[num]), 0, sizeof(temp_param[i].AnalyticsModuleName[num]));
            rs_sprintf_s(temp_param[i].AnalyticsModuleName[num], sizeof(temp_param[i].AnalyticsModuleName[num]), "MyLineCountingModule%d", num);
        }
        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);

        return true;
    }

    bool CCAlarmParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarm_Intpdfdcc, sizeof(_alarm_Intpdfdcc), 0, sizeof(_alarm_Intpdfdcc));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarm_Intpdfdcc), i);
        }
        return true;
    }

    bool CCAlarmParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarm_Intpdfdcc), i);
        }
        return true;
    }

    void CCAlarmParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	CCAlarmParam_Data end *****************/

    /*********************	MultiTypeRecParam_t_Data start *****************/
    MultiTypeRecParam_t_Data::MultiTypeRecParam_t_Data() : JsonparamBase(TYPE_ALARM_MULTITYPE)
    {
        rs_memset_s(_alarmMtrPm, sizeof(_alarmMtrPm), 0, sizeof(_alarmMtrPm));
    }

    bool MultiTypeRecParam_t_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmMtrPm[itmpChn].ChnSwitch);
                    Getdata4json_int("AlarmOutTime", tMainVal, _alarmMtrPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordDelayTime", tMainVal, _alarmMtrPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarmMtrPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("EmailLink", tMainVal, _alarmMtrPm[itmpChn].EmailLink);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarmMtrPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmMtrPm[itmpChn].RecordLink);
                    Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmMtrPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmMtrPm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("CloudSwitch", tMainVal, _alarmMtrPm[itmpChn].CloudSwitch);
                    Getdata4json_int("PushSwitch", tMainVal, _alarmMtrPm[itmpChn].PushSwitch);
                    Getdata4json_int("RuleSwitchCloud", tMainVal, _alarmMtrPm[itmpChn].RuleSwitch);
                    Getdata4json_int("Scene", tMainVal, _alarmMtrPm[itmpChn].Scene);
                    Getdata4json_int("Sensitive", tMainVal, _alarmMtrPm[itmpChn].Sensitive);
                    Getdata4json_arr("DetectType", jsonDoc, tMainVal, _alarmMtrPm[itmpChn].DetectType, 10);
                    Getdata4json_int("SnapModel", tMainVal, _alarmMtrPm[itmpChn].SnapModel);
                    Getdata4json_int("SnapFrameNum", tMainVal, _alarmMtrPm[itmpChn].SnapFrameNum);
                    Getdata4json_int("SnapInterval", tMainVal, _alarmMtrPm[itmpChn].SnapInterval);
                    Getdata4json_int("MotionDet", tMainVal, _alarmMtrPm[itmpChn].MotionDet);
                    Getdata4json_int("MaxPixel", tMainVal, _alarmMtrPm[itmpChn].MaxPixel);
                    Getdata4json_int("MinPixel", tMainVal, _alarmMtrPm[itmpChn].MinPixel);
                    Getdata4json_int("IVALines", tMainVal, _alarmMtrPm[itmpChn].IVALines);
                    Getdata4json_int("DrawLineEnable", tMainVal, _alarmMtrPm[itmpChn].DrawLineEnable);
                    Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmMtrPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmMtrPm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarmMtrPm[itmpChn].CloudVdSwitch);
                    Getdata4json_line("RuleLineCloud", jsonDoc, tMainVal, _alarmMtrPm[itmpChn].RuleLine,
                                      sizeof(_alarmMtrPm[itmpChn].RuleLine) / sizeof(_alarmMtrPm[itmpChn].RuleLine[0]));
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmMtrPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("IoSwitch", tMainVal, _alarmMtrPm[itmpChn].IoSwitch);
                    Getdata4json_arrstring("RuleName", jsonDoc, tMainVal, _alarmMtrPm[itmpChn].RuleName,
                                           sizeof(_alarmMtrPm[itmpChn].RuleName) / sizeof(_alarmMtrPm[itmpChn].RuleName[0]));
                    Getdata4json_arrstring("AnalyticsModuleName", jsonDoc, tMainVal, _alarmMtrPm[itmpChn].AnalyticsModuleName,
                                           sizeof(_alarmMtrPm[itmpChn].AnalyticsModuleName) / sizeof(_alarmMtrPm[itmpChn].AnalyticsModuleName[0]));
                    Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarmMtrPm[itmpChn].ptzLinkageInfo);

                    {
                        bool hasMem = Getdata4json_arr2("newDetecType", jsonDoc, tMainVal, _alarmMtrPm[itmpChn].newDetecType, MAX_RULES_NUM, 10);
                        if (!hasMem) 
                        {
                            for (int i = 0; i < MAX_RULES_NUM; i++)
                            {
                                rs_memcpy_s(_alarmMtrPm[itmpChn].newDetecType[i], sizeof(_alarmMtrPm[itmpChn].DetectType), _alarmMtrPm[itmpChn].DetectType, sizeof(_alarmMtrPm[itmpChn].DetectType));
                            }
                        }
                    }
                    {
                        bool hasMem = Getdata4json_arr("newSensitive", jsonDoc, tMainVal, _alarmMtrPm[itmpChn].newSensitive, MAX_RULES_NUM);
                        hasMem = Getdata4json_arr("newMotionDet", jsonDoc, tMainVal, _alarmMtrPm[itmpChn].newMotionDet, MAX_RULES_NUM);
                        if (!hasMem) 
                        {
                            for (int i = 0; i < MAX_RULES_NUM; i++)
                            {
                                _alarmMtrPm[itmpChn].newMotionDet[i] = _alarmMtrPm[itmpChn].MotionDet;
                            }
                        }
                    }
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }
    bool MultiTypeRecParam_t_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmMtrPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _alarmMtrPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _alarmMtrPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarmMtrPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailLink", _alarmMtrPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarmMtrPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmMtrPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpUploadSwitch", _alarmMtrPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmMtrPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudSwitch", _alarmMtrPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("PushSwitch", _alarmMtrPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleSwitchCloud", _alarmMtrPm[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("Scene", _alarmMtrPm[itmpChn].Scene, jsonDoc.GetAllocator());
            tobjVal.AddMember("MotionDet", _alarmMtrPm[itmpChn].MotionDet, jsonDoc.GetAllocator());
            tobjVal.AddMember("MaxPixel", _alarmMtrPm[itmpChn].MaxPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("MinPixel", _alarmMtrPm[itmpChn].MinPixel, jsonDoc.GetAllocator());

            tobjVal.AddMember("SnapModel", _alarmMtrPm[itmpChn].SnapModel, jsonDoc.GetAllocator());
            tobjVal.AddMember("SnapFrameNum", _alarmMtrPm[itmpChn].SnapFrameNum, jsonDoc.GetAllocator());
            tobjVal.AddMember("SnapInterval", _alarmMtrPm[itmpChn].SnapInterval, jsonDoc.GetAllocator());
            tobjVal.AddMember("Sensitive", _alarmMtrPm[itmpChn].Sensitive, jsonDoc.GetAllocator());
            JsonparamBase::AddArrMember("DetectType", jsonDoc, tobjVal, _alarmMtrPm[itmpChn].DetectType, 10);
            JsonparamBase::AddArr2Member("newDetecType", jsonDoc, tobjVal, _alarmMtrPm[itmpChn].newDetecType, MAX_RULES_NUM, 10);
            tobjVal.AddMember("IVALines", _alarmMtrPm[itmpChn].IVALines, jsonDoc.GetAllocator());
            tobjVal.AddMember("DrawLineEnable", _alarmMtrPm[itmpChn].DrawLineEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdUploadSwitch", _alarmMtrPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmMtrPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarmMtrPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            JsonparamBase::Add2arrLinemember("RuleLineCloud", jsonDoc, tobjVal, _alarmMtrPm[itmpChn].RuleLine,
                                             sizeof(_alarmMtrPm[itmpChn].RuleLine) / sizeof(_alarmMtrPm[itmpChn].RuleLine[0]));
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarmMtrPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarmMtrPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            JsonparamBase::Add2arrStringMember("RuleName", tobjVal, jsonDoc, _alarmMtrPm[itmpChn].RuleName,
                                               sizeof(_alarmMtrPm[itmpChn].RuleName) / sizeof(_alarmMtrPm[itmpChn].RuleName[0]));
            JsonparamBase::Add2arrStringMember("AnalyticsModuleName", tobjVal, jsonDoc, _alarmMtrPm[itmpChn].AnalyticsModuleName,
                                               sizeof(_alarmMtrPm[itmpChn].AnalyticsModuleName) / sizeof(_alarmMtrPm[itmpChn].AnalyticsModuleName[0]));
            JsonparamBase::Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmMtrPm[itmpChn].ptzLinkageInfo);
            JsonparamBase::AddArrMember("newSensitive", jsonDoc, tobjVal, _alarmMtrPm[itmpChn].newSensitive,
                                        sizeof(_alarmMtrPm[itmpChn].newSensitive) / sizeof(_alarmMtrPm[itmpChn].newSensitive[0]));
            JsonparamBase::AddArrMember("newMotionDet", jsonDoc, tobjVal, _alarmMtrPm[itmpChn].newMotionDet, MAX_RULES_NUM);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool MultiTypeRecParam_t_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_S32 MaxSwitch = 0;

        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmMtrPm[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarmMtrPm[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].AlarmOutTime > 4)
            {
                _alarmMtrPm[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].RecordDelayTime > 254)
            {
                _alarmMtrPm[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].AlarmOutManager > MaxSwitch)
            {
                _alarmMtrPm[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].EmailLink > MaxSwitch)
            {
                _alarmMtrPm[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].RecordSwitch > MaxSwitch)
            {
                _alarmMtrPm[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarmMtrPm[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].CloudSwitch > MaxSwitch)
            {
                _alarmMtrPm[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].PushSwitch >= SWITCH_INVALID)
            {
                _alarmMtrPm[i].PushSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].RuleSwitch > 15) 
            {
                _alarmMtrPm[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].Sensitive > 100 || _alarmMtrPm[i].Sensitive < 1) 
            {
                _alarmMtrPm[i].Sensitive = 60;
                s8RetValue += -1;
            }
            for (int index = 0; index < MAX_RULES_NUM; index++)
            {
                if (_alarmMtrPm[i].newSensitive[index] > 100 || _alarmMtrPm[i].newSensitive[index] < 1)
                {
                    _alarmMtrPm[i].newSensitive[index] = 60;
                    s8RetValue += -1;
                }
            }

            bool allZero = true;
            for (int index = 0; index < 10; index++)
            {
                if (_alarmMtrPm[i].DetectType[index] != 0)
                {
                    allZero = false;
                    break;
                }
            }
            if (allZero)
            {
                _alarmMtrPm[i].DetectType[0] = 3;
            }

            bool newZero = true;

            for (int row = 0; row < MAX_RULES_NUM; row++)
            {
                newZero = true;
                for (int index = 0; index < 10; index++)
                {
                    if (_alarmMtrPm[i].newDetecType[row][index] != 0)
                    {
                        newZero = false;
                        break;
                    }
                }
                if (newZero)
                {
                    _alarmMtrPm[i].newDetecType[row][0] = 3;
                }
            }
            if (_alarmMtrPm[i].Scene >= SWITCH_INVALID)
            {
                _alarmMtrPm[i].Scene = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].SnapInterval > 255 || _alarmMtrPm[i].SnapInterval < 1)
            {
                _alarmMtrPm[i].SnapInterval = 2;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].MinPixel > 1080 || _alarmMtrPm[i].MinPixel < 32 || _alarmMtrPm[i].MinPixel >= _alarmMtrPm[i].MaxPixel)
            {
                _alarmMtrPm[i].MinPixel = 64;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].MaxPixel > 1080 || _alarmMtrPm[i].MaxPixel < 320 || _alarmMtrPm[i].MinPixel >= _alarmMtrPm[i].MaxPixel)
            {
                _alarmMtrPm[i].MaxPixel = 640;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
            {
                _alarmMtrPm[i].DeterrenceLinkSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarmMtrPm[i].RuleName[num]) < sizeof(_alarmMtrPm[i].RuleName[num]))
                {
                    rs_sprintf_s(_alarmMtrPm[i].RuleName[num], sizeof(_alarmMtrPm[i].RuleName[num]), "Mtr_rule%d", num);
                }
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarmMtrPm[i].AnalyticsModuleName[num]) < sizeof(_alarmMtrPm[i].AnalyticsModuleName[num]))
                {
                    rs_sprintf_s(_alarmMtrPm[i].AnalyticsModuleName[num], sizeof(_alarmMtrPm[i].AnalyticsModuleName[num]), "MtrAnalyticsModuleName%d", num);
                }
            }

            if (_alarmMtrPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarmMtrPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].ptzLinkageInfo.PtzLinkageName >= 4)
            {
                _alarmMtrPm[i].ptzLinkageInfo.PtzLinkageName = 0;
                s8RetValue += -1;
            }
            if (_alarmMtrPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmMtrPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarmMtrPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
        }
        return true;
    }
    void MultiTypeRecParam_t_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmMtrPm), _alarmMtrPm, sizeof(_alarmMtrPm));
    }
    void MultiTypeRecParam_t_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmMtrPm[i], sizeof(_alarmMtrPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmMtrPm, sizeof(_alarmMtrPm), param, sizeof(_alarmMtrPm));
        }
    }
    void *MultiTypeRecParam_t_Data::GetParamStructPtr()
    {
        return (void *)_alarmMtrPm;
    }

    bool MultiTypeRecParam_t_Data::GetParamDataIsArray() { return true; }

    void *MultiTypeRecParam_t_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;
        MultiTypeRecParam_t *pm = new MultiTypeRecParam_t[MAX_CHN_NUM];
        tsz = sizeof(MultiTypeRecParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmMtrPm, tsz);

        return (void *)pm;
    }

    bool MultiTypeRecParam_t_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        MultiTypeRecParam_t *temp_param = (MultiTypeRecParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(MultiTypeRecParam_t), 0, sizeof(MultiTypeRecParam_t));
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = SWITCH_OFF;
        temp_param[i].FtpVdUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = SWITCH_OFF;
        temp_param[i].ChnSwitch = SWITCH_OFF;

        temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;

        temp_param[i].DetectType[0] = 3;

        temp_param[i].Sensitive = 60;
        for (int index = 0; index < MAX_RULES_NUM; index++)
        {
            rs_memcpy_s(temp_param[i].newDetecType[index], sizeof(temp_param[i].DetectType), temp_param[i].DetectType, sizeof(temp_param[i].DetectType));
            temp_param[i].newSensitive[index] = temp_param[i].Sensitive;
        }

        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;

        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);

        temp_param[i].MinPixel = 64;
        temp_param[i].MaxPixel = 640;

        return true;
    }

    bool MultiTypeRecParam_t_Data::SetDefaultParam()
    {
        rs_memset_s(_alarmMtrPm, sizeof(_alarmMtrPm), 0, sizeof(_alarmMtrPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmMtrPm), i);
        }
        return true;
    }

    bool MultiTypeRecParam_t_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmMtrPm), i);
        }
        return true;
    }

    void MultiTypeRecParam_t_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	MultiTypeRecParam_t_Data end *****************/

    /*********************	HeatMapParam_Data start *****************/
    HeatMapParam_Data::HeatMapParam_Data() : JsonparamBase(TYPE_ALARM_HEATMAP)
    {
        rs_memset_s(_alarmHmPm, sizeof(_alarmHmPm), 0, sizeof(_alarmHmPm));
    }

    bool HeatMapParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmHmPm[itmpChn].ChnSwitch);
                    Getdata4json_int("RuleSwitch", tMainVal, _alarmHmPm[itmpChn].RuleSwitch);
                    Getdata4json_int("RuleType", tMainVal, _alarmHmPm[itmpChn].RuleType);
                    Getdata4json_line("RuleLine", jsonDoc, tMainVal, _alarmHmPm[itmpChn].RuleLine,
                                      sizeof(_alarmHmPm[itmpChn].RuleLine) / sizeof(_alarmHmPm[itmpChn].RuleLine[0]));
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }
    bool HeatMapParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmHmPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleSwitch", _alarmHmPm[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleType", _alarmHmPm[itmpChn].RuleType, jsonDoc.GetAllocator());
            Add2arrLinemember("RuleLine", jsonDoc, tobjVal, _alarmHmPm[itmpChn].RuleLine,
                              sizeof(_alarmHmPm[itmpChn].RuleLine) / sizeof(_alarmHmPm[itmpChn].RuleLine[0]));

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }
    bool HeatMapParam_Data::ValidateParam()
    {
        RS_S8 ret = 0;
        RS_S32 i = 0;

        for (i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmHmPm[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarmHmPm[i].ChnSwitch = SWITCH_OFF;
                ret += -1;
            }
            if (_alarmHmPm[i].RuleSwitch > 1) 
            {
                _alarmHmPm[i].RuleSwitch = 0;
                ret += -1;
            }
            if (_alarmHmPm[i].RuleType > 16843009)
            {
                _alarmHmPm[i].RuleType = 0;
                ret += -1;
            }
        }

        return true;
    }
    void HeatMapParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmHmPm), _alarmHmPm, sizeof(_alarmHmPm));
    }
    void HeatMapParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmHmPm[i], sizeof(_alarmHmPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmHmPm, sizeof(_alarmHmPm), param, sizeof(_alarmHmPm));
        }
    }
    void *HeatMapParam_Data::GetParamStructPtr()
    {
        return (void *)_alarmHmPm;
    }

    bool HeatMapParam_Data::GetParamDataIsArray() { return true; }

    void *HeatMapParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        HeatMapParam_t *pm = new HeatMapParam_t[MAX_CHN_NUM];
        tsz = sizeof(HeatMapParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmHmPm, tsz);

        return (void *)pm;
    }

    bool HeatMapParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        HeatMapParam_t *temp_param = (HeatMapParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(HeatMapParam_t), 0, sizeof(HeatMapParam_t));
        temp_param[i].RuleSwitch = 1;
        temp_param[i].RuleLine[0].StartX = 0;
        temp_param[i].RuleLine[0].StartY = 0;
        temp_param[i].RuleLine[0].EndX = 704;
        temp_param[i].RuleLine[0].EndY = 0;
        temp_param[i].RuleLine[1].StartX = 704;
        temp_param[i].RuleLine[1].StartY = 576;
        temp_param[i].RuleLine[1].EndX = 0;
        temp_param[i].RuleLine[1].EndY = 576;
        temp_param[i].RuleLine[2].StartX = 0;
        temp_param[i].RuleLine[2].StartY = 576;
        temp_param[i].RuleLine[2].EndX = 0;
        temp_param[i].RuleLine[2].EndY = 576;
        temp_param[i].RuleLine[3].StartX = 0;
        temp_param[i].RuleLine[3].StartY = 576;
        temp_param[i].RuleLine[3].EndX = 0;
        temp_param[i].RuleLine[3].EndY = 576;

        return true;
    }

    bool HeatMapParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarmHmPm, sizeof(_alarmHmPm), 0, sizeof(_alarmHmPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmHmPm), i);
        }
        return true;
    }

    bool HeatMapParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmHmPm), i);
        }
        return true;
    }

    void HeatMapParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	HeatMapParam_Data end *****************/

    /*********************	CDQDParam_Base start *****************/
    bool CDQDParam_Base::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmCDQDPm[itmpChn].ChnSwitch);
                    Getdata4json_int("LatchTime", tMainVal, _alarmCDQDPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordPostTime", tMainVal, _alarmCDQDPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarmCDQDPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("EmailSwitch", tMainVal, _alarmCDQDPm[itmpChn].EmailLink);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarmCDQDPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmCDQDPm[itmpChn].RecordLink);
                    Getdata4json_int("FTPPicSwitch", tMainVal, _alarmCDQDPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmCDQDPm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("CloudPicSwitch", tMainVal, _alarmCDQDPm[itmpChn].CloudSwitch);
                    Getdata4json_int("PushSwitch", tMainVal, _alarmCDQDPm[itmpChn].PushSwitch);
                    Getdata4json_int("RuleSwitch", tMainVal, _alarmCDQDPm[itmpChn].RuleSwitch);
                    Getdata4json_int("Sensitive", tMainVal, _alarmCDQDPm[itmpChn].Sensitive);
                    Getdata4json_int("MaxDetNum", tMainVal, _alarmCDQDPm[itmpChn].MaxDetNum);
                    Getdata4json_int("MaxProTime", tMainVal, _alarmCDQDPm[itmpChn].MaxProTime);
                    Getdata4json_int("MaxPixel", tMainVal, _alarmCDQDPm[itmpChn].MaxPixel);
                    Getdata4json_int("MinPixel", tMainVal, _alarmCDQDPm[itmpChn].MinPixel);
                    Getdata4json_int("IVALines", tMainVal, _alarmCDQDPm[itmpChn].IVALines);
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmCDQDPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_pointarr("RuleLine", jsonDoc, tMainVal, _alarmCDQDPm[itmpChn].RuleLine,
                                          sizeof(_alarmCDQDPm[itmpChn].RuleLine) / sizeof(_alarmCDQDPm[itmpChn].RuleLine[0]));
                    Getdata4json_int("Scene", tMainVal, _alarmCDQDPm[itmpChn].Scene);
                    Getdata4json_int("FTPVdSwitch", tMainVal, _alarmCDQDPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmCDQDPm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarmCDQDPm[itmpChn].CloudVdSwitch);
                    Getdata4json_int("DrawLineEnable", tMainVal, _alarmCDQDPm[itmpChn].DrawLineEnable);
                    Getdata4json_int("IoSwitch", tMainVal, _alarmCDQDPm[itmpChn].IoSwitch);
                    Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarmCDQDPm[itmpChn].ptzLinkageInfo);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }
    bool CDQDParam_Base::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmCDQDPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("LatchTime", _alarmCDQDPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordPostTime", _alarmCDQDPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarmCDQDPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailSwitch", _alarmCDQDPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarmCDQDPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmCDQDPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("FTPPicSwitch", _alarmCDQDPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmCDQDPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudPicSwitch", _alarmCDQDPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("PushSwitch", _alarmCDQDPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleSwitch", _alarmCDQDPm[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("Sensitive", _alarmCDQDPm[itmpChn].Sensitive, jsonDoc.GetAllocator());
            tobjVal.AddMember("MaxDetNum", _alarmCDQDPm[itmpChn].MaxDetNum, jsonDoc.GetAllocator());
            tobjVal.AddMember("MaxProTime", _alarmCDQDPm[itmpChn].MaxProTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("MaxPixel", _alarmCDQDPm[itmpChn].MaxPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("MinPixel", _alarmCDQDPm[itmpChn].MinPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("IVALines", _alarmCDQDPm[itmpChn].IVALines, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarmCDQDPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            Add2pointarrMember("RuleLine", jsonDoc, tobjVal, _alarmCDQDPm[itmpChn].RuleLine,
                               sizeof(_alarmCDQDPm[itmpChn].RuleLine) / sizeof(_alarmCDQDPm[itmpChn].RuleLine[0]));
            tobjVal.AddMember("Scene", _alarmCDQDPm[itmpChn].Scene, jsonDoc.GetAllocator());
            tobjVal.AddMember("FTPVdSwitch", _alarmCDQDPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmCDQDPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarmCDQDPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("DrawLineEnable", _alarmCDQDPm[itmpChn].DrawLineEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarmCDQDPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmCDQDPm[itmpChn].ptzLinkageInfo);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }
    bool CDQDParam_Base::ValidateParam()
    {
        RS_S8 ret = 0;
        RS_S32 MaxSwitch = 0;
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmCDQDPm[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarmCDQDPm[i].ChnSwitch = SWITCH_OFF;
                ret += -1;
            }
            if (_alarmCDQDPm[i].EmailLink > MaxSwitch)
            {
                _alarmCDQDPm[i].EmailLink = 0;
                ret += -1;
            }
            if (_alarmCDQDPm[i].RecordSwitch > MaxSwitch)
            {
                _alarmCDQDPm[i].RecordSwitch = 0;
                ret += -1;
            }
            if (_alarmCDQDPm[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarmCDQDPm[i].FtpUploadSwitch = 0;
                ret += -1;
            }
            if (_alarmCDQDPm[i].CloudSwitch > MaxSwitch)
            {
                _alarmCDQDPm[i].CloudSwitch = 0;
                ret += -1;
            }
            if (_alarmCDQDPm[i].PushSwitch > SWITCH_INVALID)
            {
                _alarmCDQDPm[i].PushSwitch = SWITCH_OFF;
                ret += -1;
            }
            if (_alarmCDQDPm[i].RuleSwitch > 3)
            {
                _alarmCDQDPm[i].RuleSwitch = 0;
                ret += -1;
            }
            if (_alarmCDQDPm[i].Sensitive > 3)
            {
                _alarmCDQDPm[i].Sensitive = 1;
                ret += -1;
            }
            if (_alarmCDQDPm[i].MaxDetNum < 1)
            {
                _alarmCDQDPm[i].MaxDetNum = 50;
                ret += -1;
            }
            if (_alarmCDQDPm[i].IVALines > SWITCH_INVALID)
            {
                _alarmCDQDPm[i].IVALines = SWITCH_OFF;
                ret += -1;
            }
            if (_alarmCDQDPm[i].FtpVdUploadSwitch > MaxSwitch)
            {
                _alarmCDQDPm[i].FtpVdUploadSwitch = 0;
                ret += -1;
            }
            if (_alarmCDQDPm[i].CloudVdSwitch > MaxSwitch)
            {
                _alarmCDQDPm[i].CloudVdSwitch = 0;
                ret += -1;
            }
            if (_alarmCDQDPm[i].DrawLineEnable > SWITCH_INVALID)
            {
                _alarmCDQDPm[i].DrawLineEnable = SWITCH_OFF;
                ret += -1;
            }
            if (_alarmCDQDPm[i].MaxPixel > 1080)
            {
                _alarmCDQDPm[i].MaxPixel = 1080;
                ret += -1;
            }
            if (_alarmCDQDPm[i].MinPixel > 1080)
            {
                _alarmCDQDPm[i].MinPixel = 1080;
                ret += -1;
            }

            if (_alarmCDQDPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarmCDQDPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                ret += -1;
            }
            if (_alarmCDQDPm[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarmCDQDPm[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                ret += -1;
            }
            if (_alarmCDQDPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmCDQDPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarmCDQDPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
                ret += -1;
            }
        }

        return true;
    }
    void CDQDParam_Base::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmCDQDPm), _alarmCDQDPm, MAX_CHN_NUM * sizeof(CDQDParam_t));
    }
    void CDQDParam_Base::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmCDQDPm[i], sizeof(_alarmCDQDPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmCDQDPm, sizeof(_alarmCDQDPm), param, sizeof(_alarmCDQDPm));
        }
    }
    void *CDQDParam_Base::GetParamStructPtr()
    {
        return (void *)_alarmCDQDPm;
    }

    bool CDQDParam_Base::GetParamDataIsArray() { return true; }

    void *CDQDParam_Base::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        CDQDParam_t *pm = new CDQDParam_t[MAX_CHN_NUM];
        tsz = sizeof(CDQDParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmCDQDPm, tsz);

        return (void *)pm;
    }

    /*********************	CDQDParam_Base end *****************/

    /*********************	CDParam_Dara start *****************/
    CDParam_Dara::CDParam_Dara() : CDQDParam_Base(TYPE_ALARM_CROWDAREA)
    {
        rs_memset_s(_alarmCDQDPm, sizeof(_alarmCDQDPm), 0, sizeof(_alarmCDQDPm));
    }

    bool CDParam_Dara::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        CDQDParam_t *temp_param = (CDQDParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(CDQDParam_t), 0, sizeof(CDQDParam_t));
        temp_param[i].ChnSwitch = 0;
        temp_param[i].AlarmOutTime = 0;
        temp_param[i].RecordDelayTime = 0;
        temp_param[i].AlarmOutManager = 0;
        temp_param[i].EmailLink = 0;
        temp_param[i].RecordSwitch = RS_TRUE;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);
        temp_param[i].FtpUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = 0;
        temp_param[i].PushSwitch = 0;

        temp_param[i].RuleSwitch = 1;
        temp_param[i].Sensitive = 1;
        temp_param[i].MaxDetNum = 50;
        temp_param[i].MaxProTime = 60;
        temp_param[i].MaxPixel = 640;
        temp_param[i].MinPixel = 32;
        temp_param[i].IVALines = 1;
        temp_param[i].DeterrenceLinkSwitch = 0;
        rs_memset_s(temp_param[i].RuleLine, sizeof(temp_param[i].RuleLine), 0, sizeof(temp_param[i].RuleLine));

        temp_param[i].RuleLine[0].x = 30;
        temp_param[i].RuleLine[1].x = 240;
        temp_param[i].RuleLine[2].x = 465;
        temp_param[i].RuleLine[3].x = 675;
        temp_param[i].RuleLine[4].x = 675;
        temp_param[i].RuleLine[5].x = 465;
        temp_param[i].RuleLine[6].x = 240;
        temp_param[i].RuleLine[7].x = 30;

        temp_param[i].RuleLine[0].y = 175;
        temp_param[i].RuleLine[1].y = 30;
        temp_param[i].RuleLine[2].y = 30;
        temp_param[i].RuleLine[3].y = 175;
        temp_param[i].RuleLine[4].y = 400;
        temp_param[i].RuleLine[5].y = 545;
        temp_param[i].RuleLine[6].y = 545;
        temp_param[i].RuleLine[7].y = 400;

        temp_param[i].Scene = 1;
        temp_param[i].FtpVdUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].DrawLineEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
        return true;
    }

    bool CDParam_Dara::SetDefaultParam()
    {
        rs_memset_s(_alarmCDQDPm, sizeof(_alarmCDQDPm), 0, sizeof(_alarmCDQDPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmCDQDPm), i);
        }
        return true;
    }

    bool CDParam_Dara::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmCDQDPm), i);
        }
        return true;
    }

    void CDParam_Dara::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	CDParam_Dara end *****************/

    /*********************	QDParam_Dara start *****************/
    QDParam_Dara::QDParam_Dara() : CDQDParam_Base(TYPE_ALARM_CROWDQUE)
    {
        rs_memset_s(_alarmCDQDPm, sizeof(_alarmCDQDPm), 0, sizeof(_alarmCDQDPm));
    }

    bool QDParam_Dara::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        CDQDParam_t *temp_param = (CDQDParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(CDQDParam_t), 0, sizeof(CDQDParam_t));
        temp_param[i].ChnSwitch = 0;
        temp_param[i].AlarmOutTime = 0;
        temp_param[i].RecordDelayTime = 0;
        temp_param[i].AlarmOutManager = 0;
        temp_param[i].EmailLink = 0;
        temp_param[i].RecordSwitch = RS_TRUE;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);
        temp_param[i].FtpUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = 0;
        temp_param[i].PushSwitch = 0;

        temp_param[i].RuleSwitch = 1;
        temp_param[i].Sensitive = 1;
        temp_param[i].MaxDetNum = 10;
        temp_param[i].MaxProTime = 60;
        temp_param[i].MaxPixel = 640;
        temp_param[i].MinPixel = 32;
        temp_param[i].IVALines = 1;
        temp_param[i].DeterrenceLinkSwitch = 0;
        rs_memset_s(temp_param[i].RuleLine, sizeof(temp_param[i].RuleLine), 0, sizeof(temp_param[i].RuleLine));

        temp_param[i].RuleLine[0].x = 30;
        temp_param[i].RuleLine[1].x = 240;
        temp_param[i].RuleLine[2].x = 465;
        temp_param[i].RuleLine[3].x = 675;
        temp_param[i].RuleLine[4].x = 675;
        temp_param[i].RuleLine[5].x = 465;
        temp_param[i].RuleLine[6].x = 240;
        temp_param[i].RuleLine[7].x = 30;

        temp_param[i].RuleLine[0].y = 175;
        temp_param[i].RuleLine[1].y = 30;
        temp_param[i].RuleLine[2].y = 30;
        temp_param[i].RuleLine[3].y = 175;
        temp_param[i].RuleLine[4].y = 400;
        temp_param[i].RuleLine[5].y = 545;
        temp_param[i].RuleLine[6].y = 545;
        temp_param[i].RuleLine[7].y = 400;

        temp_param[i].Scene = 1;
        temp_param[i].FtpVdUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].DrawLineEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
        return true;
    }

    bool QDParam_Dara::SetDefaultParam()
    {
        rs_memset_s(_alarmCDQDPm, sizeof(_alarmCDQDPm), 0, sizeof(_alarmCDQDPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmCDQDPm), i);
        }
        return true;
    }

    bool QDParam_Dara::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmCDQDPm), i);
        }
        return true;
    }

    void QDParam_Dara::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	QDParam_Dara end *****************/

    /*********************	LPDParam_Data start *****************/
    LPDParam_Data::LPDParam_Data() : JsonparamBase(TYPE_ALARM_LPD)
    {
        // rs_memset_s(_alarmLPDPm, sizeof(_alarmLPDPm), 0, sizeof(_alarmLPDPm));
        SetDefaultParam();
    }

    bool LPDParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmLPDPm[itmpChn].ChnSwitch);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarmLPDPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("AlarmOutTime", tMainVal, _alarmLPDPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarmLPDPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmLPDPm[itmpChn].RecordLink);
                    Getdata4json_int("RecordDelayTime", tMainVal, _alarmLPDPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("EmailSwitch", tMainVal, _alarmLPDPm[itmpChn].EmailSwitch);
                    Getdata4json_int("FtpPicSwitch", tMainVal, _alarmLPDPm[itmpChn].FtpPicSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmLPDPm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("FtpVdSwitch", tMainVal, _alarmLPDPm[itmpChn].FtpVdSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmLPDPm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CloudPicSwitch", tMainVal, _alarmLPDPm[itmpChn].CloudPicSwitch);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarmLPDPm[itmpChn].CloudVdSwitch);
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmLPDPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("SnapInterval", tMainVal, _alarmLPDPm[itmpChn].SnapInterval);
                    Getdata4json_int("RuleSwitch", tMainVal, _alarmLPDPm[itmpChn].RuleSwitch);
                    Getdata4json_int("SelectMode", tMainVal, _alarmLPDPm[itmpChn].SelectMode);
                    Getdata4json_int("DetectionMode", tMainVal, _alarmLPDPm[itmpChn].DetectionMode);
                    Getdata4json_int("DrawLineSwitch", tMainVal, _alarmLPDPm[itmpChn].DrawLineSwitch);
                    Getdata4json_int("LPDEnhance", tMainVal, _alarmLPDPm[itmpChn].LPDEnhance);
                    Getdata4json_int("DayEnhanceLevel", tMainVal, _alarmLPDPm[itmpChn].DayEnhanceLevel);
                    Getdata4json_int("NightEnhanceLevel", tMainVal, _alarmLPDPm[itmpChn].NightEnhanceLevel);
                    Getdata4json_int("TriggerlineEnable", tMainVal, _alarmLPDPm[itmpChn].TriggerlineEnable);
                    Getdata4json_int("IoSwitch", tMainVal, _alarmLPDPm[itmpChn].IoSwitch);
                    Getdata4json_line("Triggerline", jsonDoc, tMainVal, _alarmLPDPm[itmpChn].Triggerline,
                                      sizeof(_alarmLPDPm[itmpChn].Triggerline) / sizeof(_alarmLPDPm[itmpChn].Triggerline[0]));
                    Getdata4json_pointarr("RuleLine", jsonDoc, tMainVal, _alarmLPDPm[itmpChn].RuleLine,
                                          sizeof(_alarmLPDPm[itmpChn].RuleLine) / sizeof(_alarmLPDPm[itmpChn].RuleLine[0]));
                    Getdata4json_int("MaxPixel", tMainVal, _alarmLPDPm[itmpChn].MaxPixel);
                    Getdata4json_int("MinPixel", tMainVal, _alarmLPDPm[itmpChn].MinPixel);
                    Getdata4json_int("DetectRange", tMainVal, _alarmLPDPm[itmpChn].DetectRange);
                    Getdata4json_int("DetectType", tMainVal, _alarmLPDPm[itmpChn].DetectType);
                    Getdata4json_arrstring("RuleName", jsonDoc, tMainVal, _alarmLPDPm[itmpChn].RuleName,
                                           sizeof(_alarmLPDPm[itmpChn].RuleName) / sizeof(_alarmLPDPm[itmpChn].RuleName[0]));
                    Getdata4json_arrstring("AnalyticsModuleName", jsonDoc, tMainVal, _alarmLPDPm[itmpChn].AnalyticsModuleName,
                                           sizeof(_alarmLPDPm[itmpChn].AnalyticsModuleName) / sizeof(_alarmLPDPm[itmpChn].AnalyticsModuleName[0]));
                    Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarmLPDPm[itmpChn].ptzLinkageInfo);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }

    bool LPDParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmLPDPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarmLPDPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _alarmLPDPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarmLPDPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmLPDPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _alarmLPDPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailSwitch", _alarmLPDPm[itmpChn].EmailSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicSwitch", _alarmLPDPm[itmpChn].FtpPicSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmLPDPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdSwitch", _alarmLPDPm[itmpChn].FtpVdSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmLPDPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudPicSwitch", _alarmLPDPm[itmpChn].CloudPicSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarmLPDPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarmLPDPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("SnapInterval", _alarmLPDPm[itmpChn].SnapInterval, jsonDoc.GetAllocator());
            tobjVal.AddMember("RuleSwitch", _alarmLPDPm[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("SelectMode", _alarmLPDPm[itmpChn].SelectMode, jsonDoc.GetAllocator());
            tobjVal.AddMember("DetectionMode", _alarmLPDPm[itmpChn].DetectionMode, jsonDoc.GetAllocator());
            tobjVal.AddMember("DrawLineSwitch", _alarmLPDPm[itmpChn].DrawLineSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("LPDEnhance", _alarmLPDPm[itmpChn].LPDEnhance, jsonDoc.GetAllocator());
            tobjVal.AddMember("DayEnhanceLevel", _alarmLPDPm[itmpChn].DayEnhanceLevel, jsonDoc.GetAllocator());
            tobjVal.AddMember("NightEnhanceLevel", _alarmLPDPm[itmpChn].NightEnhanceLevel, jsonDoc.GetAllocator());
            Add2pointarrMember("RuleLine", jsonDoc, tobjVal, _alarmLPDPm[itmpChn].RuleLine,
                               sizeof(_alarmLPDPm[itmpChn].RuleLine) / sizeof(_alarmLPDPm[itmpChn].RuleLine[0]));
            tobjVal.AddMember("DetectRange", _alarmLPDPm[itmpChn].DetectRange, jsonDoc.GetAllocator());
            tobjVal.AddMember("MaxPixel", _alarmLPDPm[itmpChn].MaxPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("MinPixel", _alarmLPDPm[itmpChn].MinPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("DetectType", _alarmLPDPm[itmpChn].DetectType, jsonDoc.GetAllocator());
            tobjVal.AddMember("TriggerlineEnable", _alarmLPDPm[itmpChn].TriggerlineEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarmLPDPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            Add2arrLinemember("Triggerline", jsonDoc, tobjVal, _alarmLPDPm[itmpChn].Triggerline,
                              sizeof(_alarmLPDPm[itmpChn].Triggerline) / sizeof(_alarmLPDPm[itmpChn].Triggerline[0]));
            Add2arrStringMember("RuleName", tobjVal, jsonDoc, &_alarmLPDPm[itmpChn].RuleName[0],
                                sizeof(_alarmLPDPm[itmpChn].RuleName) / sizeof(_alarmLPDPm[itmpChn].RuleName[0]));
            Add2arrStringMember("AnalyticsModuleName", tobjVal, jsonDoc, &_alarmLPDPm[itmpChn].AnalyticsModuleName[0],
                                sizeof(_alarmLPDPm[itmpChn].AnalyticsModuleName) / sizeof(_alarmLPDPm[itmpChn].AnalyticsModuleName[0]));
            Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmLPDPm[itmpChn].ptzLinkageInfo);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }
    bool LPDParam_Data::ValidateParam()
    {
        RS_S8 retval = 0;
        RS_U8 MaxSwitch = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmLPDPm[i].ChnSwitch >= SWITCH_INVALID)
            {
                _alarmLPDPm[i].ChnSwitch = SWITCH_OFF;
                retval += -1;
            }
            if (_alarmLPDPm[i].RecordSwitch > MaxSwitch)
            {
                _alarmLPDPm[i].RecordSwitch = 0;
                retval += -1;
            }
            if (_alarmLPDPm[i].EmailSwitch > MaxSwitch)
            {
                _alarmLPDPm[i].EmailSwitch = 0;
                retval += -1;
            }
            if (_alarmLPDPm[i].FtpPicSwitch > MaxSwitch)
            {
                _alarmLPDPm[i].FtpPicSwitch = 0;
                retval += -1;
            }
            if (_alarmLPDPm[i].FtpVdSwitch > MaxSwitch)
            {
                _alarmLPDPm[i].FtpVdSwitch = 0;
                retval += -1;
            }
            if (_alarmLPDPm[i].CloudPicSwitch > MaxSwitch)
            {
                _alarmLPDPm[i].CloudPicSwitch = 0;
                retval += -1;
            }
            if (_alarmLPDPm[i].CloudVdSwitch > MaxSwitch)
            {
                _alarmLPDPm[i].CloudVdSwitch = 0;
                retval += -1;
            }
            if (_alarmLPDPm[i].DrawLineSwitch >= SWITCH_INVALID)
            {
                _alarmLPDPm[i].DrawLineSwitch = SWITCH_OFF;
                retval += -1;
            }
            if (_alarmLPDPm[i].MaxPixel > 1080)
            {
                _alarmLPDPm[i].MaxPixel = 640;
                retval += -1;
            }
            if (_alarmLPDPm[i].MinPixel > 1080)
            {
                _alarmLPDPm[i].MinPixel = 64;
                retval += -1;
            }
            if (_alarmLPDPm[i].DayEnhanceLevel > 255)
            {
                _alarmLPDPm[i].DayEnhanceLevel = 220;
                retval += -1;
            }
            if (_alarmLPDPm[i].NightEnhanceLevel > 255)
            {
                _alarmLPDPm[i].NightEnhanceLevel = 99;
                retval += -1;
            }
            if (_alarmLPDPm[i].IoSwitch >= SWITCH_INVALID)
            {
                _alarmLPDPm[i].IoSwitch = SWITCH_OFF;
                retval += -1;
            }
            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarmLPDPm[i].RuleName[num]) < sizeof(_alarmLPDPm[i].RuleName[num]))
                {
                    rs_sprintf_s(_alarmLPDPm[i].RuleName[num], sizeof(_alarmLPDPm[i].RuleName[num]), "LPD_rule%d", num);
                }
            }

            for (int num = 0; num < MAX_RULES_NUM; num++)
            {
                if (strlen(_alarmLPDPm[i].AnalyticsModuleName[num]) < sizeof(_alarmLPDPm[i].AnalyticsModuleName[num]))
                {
                    // rs_memset_s(_alarmLPDPm[i].AnalyticsModuleName[num], sizeof(_alarmLPDPm[i].AnalyticsModuleName[num]), 0, sizeof(_alarmLPDPm[i].AnalyticsModuleName[num]));
                    rs_sprintf_s(_alarmLPDPm[i].AnalyticsModuleName[num], sizeof(_alarmLPDPm[i].AnalyticsModuleName[num]), "MyLicensePlateRecognitionModule%d", num);
                }
            }

            if (_alarmLPDPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarmLPDPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                retval += -1;
            }
            if (_alarmLPDPm[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarmLPDPm[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                retval += -1;
            }
            if (_alarmLPDPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmLPDPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarmLPDPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
                retval += -1;
            }
            if (_alarmLPDPm[i].ChnSwitch == SWITCH_OFF && _alarmLPDPm[i].LPDEnhance != SWITCH_OFF)
            {
                _alarmLPDPm[i].LPDEnhance = SWITCH_OFF;
                retval += -1;
            }
        }

        return true;
    }
    void LPDParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmLPDPm), _alarmLPDPm, sizeof(_alarmLPDPm))
    }

    void LPDParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmLPDPm[i], sizeof(_alarmLPDPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmLPDPm, sizeof(_alarmLPDPm), param, sizeof(_alarmLPDPm));
        }
    }

    void *LPDParam_Data::GetParamStructPtr()
    {
        return (void *)_alarmLPDPm;
    }

    bool LPDParam_Data::GetParamDataIsArray() { return true; }

    void *LPDParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        LPDParam_t *pm = new LPDParam_t[MAX_CHN_NUM];
        tsz = sizeof(LPDParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmLPDPm, tsz);

        return (void *)pm;
    }

    bool LPDParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        LPDParam_t *temp_param = (LPDParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(LPDParam_t), 0, sizeof(LPDParam_t));
        temp_param[i].ChnSwitch = 0;
        temp_param[i].AlarmOutManager = 0;
        temp_param[i].AlarmOutTime = 0;
        temp_param[i].RecordSwitch = RS_TRUE;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);
        temp_param[i].RecordDelayTime = 0;
        temp_param[i].EmailSwitch = 0;
        temp_param[i].FtpPicSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].FtpVdSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudPicSwitch = 0;
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].DeterrenceLinkSwitch = 0;
        temp_param[i].SnapInterval = 2;
        temp_param[i].RuleSwitch = 1;
        temp_param[i].DrawLineSwitch = 1;
#ifdef __PLATFORM_NT9852X__
        temp_param[i].LPDEnhance = 0;
        temp_param[i].DayEnhanceLevel = 60;
        temp_param[i].NightEnhanceLevel = 50;
#elif __PLATFORM_AX620__
        temp_param[i].LPDEnhance = 0;
        temp_param[i].DayEnhanceLevel = 36;
        temp_param[i].NightEnhanceLevel = 50;
#else
        temp_param[i].LPDEnhance = 0;
        temp_param[i].DayEnhanceLevel = 220;
        temp_param[i].NightEnhanceLevel = 99;
#endif
        rs_memset_s(temp_param[i].RuleLine, sizeof(temp_param[i].RuleLine), 0, sizeof(temp_param[i].RuleLine));
        temp_param[i].RuleLine[0].x = 30;
        temp_param[i].RuleLine[1].x = 240;
        temp_param[i].RuleLine[2].x = 465;
        temp_param[i].RuleLine[3].x = 675;
        temp_param[i].RuleLine[4].x = 675;
        temp_param[i].RuleLine[5].x = 465;
        temp_param[i].RuleLine[6].x = 240;
        temp_param[i].RuleLine[7].x = 30;

        temp_param[i].RuleLine[0].y = 175;
        temp_param[i].RuleLine[1].y = 30;
        temp_param[i].RuleLine[2].y = 30;
        temp_param[i].RuleLine[3].y = 175;
        temp_param[i].RuleLine[4].y = 400;
        temp_param[i].RuleLine[5].y = 545;
        temp_param[i].RuleLine[6].y = 545;
        temp_param[i].RuleLine[7].y = 400;

        rs_memset_s(temp_param[i].Triggerline, sizeof(temp_param[i].Triggerline), 0, sizeof(temp_param[i].Triggerline));
        temp_param[i].Triggerline[0].StartX = 100;
        temp_param[i].Triggerline[0].StartY = 30;
        temp_param[i].Triggerline[0].EndX = 100;
        temp_param[i].Triggerline[0].EndY = 546;
        temp_param[i].TriggerlineEnable = 1;
        temp_param[i].DetectionMode = 1;

        temp_param[i].MinPixel = 64;
        temp_param[i].MaxPixel = 640;
        temp_param[i].DetectRange = 0;
        temp_param[i].DetectType = 0;
        for (int num = 0; num < MAX_RULES_NUM; num++)
        {
            rs_sprintf_s(temp_param[i].RuleName[num], sizeof(temp_param[i].RuleName[num]), "LPD_rule%d", num);
        }

        for (int num = 0; num < MAX_RULES_NUM; num++)
        {
            // rs_memset_s(temp_param[i].AnalyticsModuleName[num], sizeof(temp_param[i].AnalyticsModuleName[num]), 0, sizeof(_alarmLPDPm[i].AnalyticsModuleName[num]));
            rs_sprintf_s(temp_param[i].AnalyticsModuleName[num], sizeof(temp_param[i].AnalyticsModuleName[num]), "MyLicensePlateRecognitionModule%d", num);
        }

        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;

        return true;
    }

    bool LPDParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarmLPDPm, sizeof(_alarmLPDPm), 0, sizeof(_alarmLPDPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmLPDPm), i);
        }
        return true;
    }

    bool LPDParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmLPDPm), i);
        }
        return true;
    }

    void LPDParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	LPDParam_Data end *****************/

    /*********************	RSDParam_Data start *****************/
    RSDParam_Data::RSDParam_Data() : JsonparamBase(TYPE_ALARM_RSD)
    {
        rs_memset_s(_alarmRSDPm, sizeof(_alarmRSDPm), 0, sizeof(_alarmRSDPm));
    }

    bool RSDParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmRSDPm[itmpChn].ChnSwitch);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarmRSDPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("AlarmOutTime", tMainVal, _alarmRSDPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarmRSDPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmRSDPm[itmpChn].RecordLink);
                    Getdata4json_int("RecordDelayTime", tMainVal, _alarmRSDPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("EmailSwitch", tMainVal, _alarmRSDPm[itmpChn].EmailSwitch);
                    Getdata4json_int("FtpPicSwitch", tMainVal, _alarmRSDPm[itmpChn].FtpPicSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmRSDPm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("FtpVdSwitch", tMainVal, _alarmRSDPm[itmpChn].FtpVdSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmRSDPm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CloudPicSwitch", tMainVal, _alarmRSDPm[itmpChn].CloudPicSwitch);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarmRSDPm[itmpChn].CloudVdSwitch);
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmRSDPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("Sensitive", tMainVal, _alarmRSDPm[itmpChn].Sensitive);
                    Getdata4json_int("DetectType", tMainVal, _alarmRSDPm[itmpChn].DetectType);
                    Getdata4json_int("IoSwitch", tMainVal, _alarmRSDPm[itmpChn].IoSwitch);
                    Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarmRSDPm[itmpChn].ptzLinkageInfo);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }

    bool RSDParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmRSDPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarmRSDPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _alarmRSDPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarmRSDPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmRSDPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _alarmRSDPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailSwitch", _alarmRSDPm[itmpChn].EmailSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicSwitch", _alarmRSDPm[itmpChn].FtpPicSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmRSDPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdSwitch", _alarmRSDPm[itmpChn].FtpVdSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmRSDPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudPicSwitch", _alarmRSDPm[itmpChn].CloudPicSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarmRSDPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarmRSDPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("Sensitive", _alarmRSDPm[itmpChn].Sensitive, jsonDoc.GetAllocator());
            tobjVal.AddMember("DetectType", _alarmRSDPm[itmpChn].DetectType, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarmRSDPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmRSDPm[itmpChn].ptzLinkageInfo);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool RSDParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmRSDPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarmRSDPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmRSDPm[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarmRSDPm[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmRSDPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmRSDPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarmRSDPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
        }
        return true;
    }

    void RSDParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmRSDPm), _alarmRSDPm, sizeof(_alarmRSDPm));
    }

    void RSDParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmRSDPm[i], sizeof(_alarmRSDPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmRSDPm, sizeof(_alarmRSDPm), param, sizeof(_alarmRSDPm));
        }
    }

    void *RSDParam_Data::GetParamStructPtr()
    {
        return (void *)_alarmRSDPm;
    }

    bool RSDParam_Data::GetParamDataIsArray() { return true; }

    void *RSDParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        RSDParam_t *pm = new RSDParam_t[MAX_CHN_NUM];
        tsz = sizeof(RSDParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmRSDPm, tsz);

        return (void *)pm;
    }

    bool RSDParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        RSDParam_t *temp_param = (RSDParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(RSDParam_t), 0, sizeof(RSDParam_t));
        temp_param[i].ChnSwitch = 0;
        temp_param[i].AlarmOutManager = 0;
        temp_param[i].AlarmOutTime = 0;
        temp_param[i].RecordSwitch = RS_TRUE;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);
        temp_param[i].RecordDelayTime = 0;
        temp_param[i].EmailSwitch = 0;
        temp_param[i].FtpPicSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].FtpVdSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudPicSwitch = 0;
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].DeterrenceLinkSwitch = 0;
        temp_param[i].Sensitive = 60;
        temp_param[i].DetectType = 1;
        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
        return true;
    }

    bool RSDParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarmRSDPm, sizeof(_alarmRSDPm), 0, sizeof(_alarmRSDPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmRSDPm), i);
        }
        return true;
    }

    bool RSDParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmRSDPm), i);
        }
        return true;
    }

    void RSDParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	RSDParam_Data end *****************/

    /*********************AIFuncSchedParam_Data start****************************/
    AIFuncSchedParam_Data::AIFuncSchedParam_Data() : JsonparamBase(TYPE_AIFUNC_SCHEDULE)
    {
        rs_memset_s(_jsonAischPm, sizeof(_jsonAischPm), 0, sizeof(_jsonAischPm));
    }

    bool AIFuncSchedParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("Switch", tMainVal, _jsonAischPm[itmpChn].Switch);
                    Getdata4json_int("ThermalSwitch", tMainVal, _jsonAischPm[itmpChn].ThermalSwitch);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }
    bool AIFuncSchedParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("Switch", _jsonAischPm[itmpChn].Switch, jsonDoc.GetAllocator());
            tobjVal.AddMember("ThermalSwitch", _jsonAischPm[itmpChn].ThermalSwitch, jsonDoc.GetAllocator());
            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }
    bool AIFuncSchedParam_Data::ValidateParam()
    {
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_jsonAischPm[i].Switch > SWITCH_INVALID)
            {
                _jsonAischPm[i].Switch = SWITCH_OFF;
            }
            if (_jsonAischPm[i].Switch > SWITCH_INVALID)
            {
                _jsonAischPm[i].ThermalSwitch = SWITCH_OFF;
            }
        }

        return true;
    }
    bool AIFuncSchedParam_Data::SetDefaultParam()
    {
        rs_memset_s(_jsonAischPm, sizeof(_jsonAischPm), 0, sizeof(_jsonAischPm));
        return true;
    }
    bool AIFuncSchedParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            rs_memset_s(&_jsonAischPm[i], sizeof(_jsonAischPm[i]), 0, sizeof(_jsonAischPm[i]));
        }

        return true;
    }
    void AIFuncSchedParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_jsonAischPm), _jsonAischPm, sizeof(_jsonAischPm));
    }

    void AIFuncSchedParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_jsonAischPm[i], sizeof(_jsonAischPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_jsonAischPm, sizeof(_jsonAischPm), param, sizeof(_jsonAischPm));
        }
    }

    void *AIFuncSchedParam_Data::GetParamStructPtr()
    {
        return (void *)_jsonAischPm;
    }

    bool AIFuncSchedParam_Data::GetParamDataIsArray() { return true; }

    void *AIFuncSchedParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        AIFuncSchedParam_t *pm = new AIFuncSchedParam_t[MAX_CHN_NUM];
        tsz = sizeof(AIFuncSchedParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _jsonAischPm, tsz);

        return (void *)pm;
    }

    /*********************AIFuncSchedParam_Data end****************************/

    /*********************	Aifaceatd_Data start ************/
    Aifaceatd_Data::Aifaceatd_Data() : JsonparamBase(TYPE_AIFACEATD)
    {
        rs_memset_s(_jsonFaceatdPm, sizeof(_jsonFaceatdPm), 0, sizeof(_jsonFaceatdPm));
    }

    bool Aifaceatd_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _jsonFaceatdPm[itmpChn].ChnSwitch);
                    Getdata4json_int("Enable", tMainVal, _jsonFaceatdPm[itmpChn].Enable);
                    Getdata4json_int("SendMode", tMainVal, _jsonFaceatdPm[itmpChn].SendMode);
                    Getdata4json_int("SendWkOrDay", tMainVal, _jsonFaceatdPm[itmpChn].SendWkOrDay);
                    Getdata4json_int("WorkDay", tMainVal, _jsonFaceatdPm[itmpChn].WorkDay);
                    Getdata4json_uint("GroupId", tMainVal, _jsonFaceatdPm[itmpChn].GroupId);

                    Getdata4json_charstring("SendTime", tMainVal, _jsonFaceatdPm[itmpChn].SendTime, sizeof(_jsonFaceatdPm[itmpChn].SendTime));
                    Getdata4json_charstring("OnDutyTime", tMainVal, _jsonFaceatdPm[itmpChn].OnDutyTime, sizeof(_jsonFaceatdPm[itmpChn].OnDutyTime));
                    Getdata4json_charstring("OffDutyTime", tMainVal, _jsonFaceatdPm[itmpChn].OffDutyTime, sizeof(_jsonFaceatdPm[itmpChn].OffDutyTime));
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
            return true;
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }

    bool Aifaceatd_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        for (int itmpChn = 0; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _jsonFaceatdPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("Enable", _jsonFaceatdPm[itmpChn].Enable, jsonDoc.GetAllocator());
            tobjVal.AddMember("SendMode", _jsonFaceatdPm[itmpChn].SendMode, jsonDoc.GetAllocator());
            tobjVal.AddMember("SendWkOrDay", _jsonFaceatdPm[itmpChn].SendWkOrDay, jsonDoc.GetAllocator());
            tobjVal.AddMember("WorkDay", _jsonFaceatdPm[itmpChn].WorkDay, jsonDoc.GetAllocator());
            tobjVal.AddMember("GroupId", _jsonFaceatdPm[itmpChn].GroupId, jsonDoc.GetAllocator());
            Add2stringMember("SendTime", tobjVal, jsonDoc, _jsonFaceatdPm[itmpChn].SendTime);
            Add2stringMember("OnDutyTime", tobjVal, jsonDoc, _jsonFaceatdPm[itmpChn].OnDutyTime);
            Add2stringMember("OffDutyTime", tobjVal, jsonDoc, _jsonFaceatdPm[itmpChn].OffDutyTime);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool Aifaceatd_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_U8 MaxSwitch = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }
        for (int itmpChn = 0; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            if (_jsonFaceatdPm[itmpChn].ChnSwitch > MaxSwitch)
            {
                _jsonFaceatdPm[itmpChn].ChnSwitch = 0;
                s8RetValue += -1;
            }
            if (_jsonFaceatdPm[itmpChn].Enable >= SWITCH_INVALID)
            {
                _jsonFaceatdPm[itmpChn].Enable = SWITCH_ON;
                s8RetValue += -1;
            }
            if (_jsonFaceatdPm[itmpChn].GroupId > 0xFFFF)
            {
                _jsonFaceatdPm[itmpChn].GroupId = 0;
                s8RetValue += -1;
            }
            if (strlen(_jsonFaceatdPm[itmpChn].SendTime) >= sizeof(_jsonFaceatdPm[itmpChn].SendTime))
            {
                rs_strncpy_s(_jsonFaceatdPm[itmpChn].SendTime, sizeof(_jsonFaceatdPm[itmpChn].SendTime), "08:30:00", sizeof("08:30:00"));
                s8RetValue += -1;
            }
            if (strlen(_jsonFaceatdPm[itmpChn].OnDutyTime) >= sizeof(_jsonFaceatdPm[itmpChn].OnDutyTime))
            {
                rs_strncpy_s(_jsonFaceatdPm[itmpChn].OnDutyTime, sizeof(_jsonFaceatdPm[itmpChn].SendTime), "08:30:00", sizeof("08:30:00"));
                s8RetValue += -1;
            }
            if (strlen(_jsonFaceatdPm[itmpChn].OffDutyTime) >= sizeof(_jsonFaceatdPm[itmpChn].OffDutyTime))
            {
                rs_strncpy_s(_jsonFaceatdPm[itmpChn].OffDutyTime, sizeof(_jsonFaceatdPm[itmpChn].SendTime), "17:30:00", sizeof("17:30:00"));
                s8RetValue += -1;
            }
        }

        return true;
    }
    bool Aifaceatd_Data::SetDefaultParam()
    {
        rs_memset_s(_jsonFaceatdPm, sizeof(_jsonFaceatdPm), 0, sizeof(_jsonFaceatdPm));
        for (int itmpChn = 0; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            _jsonFaceatdPm[itmpChn].ChnSwitch = 0;
            _jsonFaceatdPm[itmpChn].Enable = 0;
            _jsonFaceatdPm[itmpChn].SendMode = 0;
            _jsonFaceatdPm[itmpChn].SendWkOrDay = 0;
            _jsonFaceatdPm[itmpChn].WorkDay = 0x1f;
            _jsonFaceatdPm[itmpChn].GroupId = 0xffff;
            rs_strcpy_s(_jsonFaceatdPm[itmpChn].SendTime, sizeof(_jsonFaceatdPm[itmpChn].SendTime), "08:30:00");
            rs_strcpy_s(_jsonFaceatdPm[itmpChn].OnDutyTime, sizeof(_jsonFaceatdPm[itmpChn].OnDutyTime), "08:30:00");
            rs_strcpy_s(_jsonFaceatdPm[itmpChn].OffDutyTime, sizeof(_jsonFaceatdPm[itmpChn].OffDutyTime), "17:30:00");
        }

        return true;
    }

    bool Aifaceatd_Data::SetDefaultParam(unsigned char chn)
    {
        for (int itmpChn = 0; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            if (itmpChn != chn)
            {
                continue;
            }
            rs_memset_s(&_jsonFaceatdPm[itmpChn], sizeof(_jsonFaceatdPm[itmpChn]), 0, sizeof(_jsonFaceatdPm[itmpChn]));
            _jsonFaceatdPm[itmpChn].ChnSwitch = 0;
            _jsonFaceatdPm[itmpChn].Enable = 0;
            _jsonFaceatdPm[itmpChn].SendMode = 0;
            _jsonFaceatdPm[itmpChn].SendWkOrDay = 0;
            _jsonFaceatdPm[itmpChn].WorkDay = 0x1f;
            _jsonFaceatdPm[itmpChn].GroupId = 0xffff;
            rs_strcpy_s(_jsonFaceatdPm[itmpChn].SendTime, sizeof(_jsonFaceatdPm[itmpChn].SendTime), "08:30:00");
            rs_strcpy_s(_jsonFaceatdPm[itmpChn].OnDutyTime, sizeof(_jsonFaceatdPm[itmpChn].OnDutyTime), "08:30:00");
            rs_strcpy_s(_jsonFaceatdPm[itmpChn].OffDutyTime, sizeof(_jsonFaceatdPm[itmpChn].OffDutyTime), "17:30:00");
        }

        return true;
    }

    void Aifaceatd_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_jsonFaceatdPm), _jsonFaceatdPm, sizeof(_jsonFaceatdPm));
    }

    void Aifaceatd_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_jsonFaceatdPm[i], sizeof(_jsonFaceatdPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_jsonFaceatdPm, sizeof(_jsonFaceatdPm), param, sizeof(_jsonFaceatdPm));
        }
    }

    void *Aifaceatd_Data::GetParamStructPtr()
    {
        return (void *)_jsonFaceatdPm;
    }
    /*********************	Aifaceatd_Data end **************/

    /*********************	FaceAttribute_Data start ***********/
    FaceAttribute_Data::FaceAttribute_Data() : JsonparamBase(TYPE_AIFACEATT)
    {
        rs_memset_s(_jsonexFaceAttributePm, sizeof(_jsonexFaceAttributePm), 0, sizeof(_jsonexFaceAttributePm));
    }

    bool FaceAttribute_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("AlarmType", tMainVal, _jsonexFaceAttributePm[itmpChn].AlarmType);
                    Getdata4json_int("AlarmOutTime", tMainVal, _jsonexFaceAttributePm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordSwitch", tMainVal, _jsonexFaceAttributePm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _jsonexFaceAttributePm[itmpChn].RecordLink);
                    Getdata4json_int("RecordDelayTime", tMainVal, _jsonexFaceAttributePm[itmpChn].RecordDelayTime);
                    Getdata4json_int("AlarmOutManager", tMainVal, _jsonexFaceAttributePm[itmpChn].AlarmOutManager);
                    Getdata4json_int("EmailSwitch", tMainVal, _jsonexFaceAttributePm[itmpChn].EmailSwitch);
                    Getdata4json_int("FtpPicSwitch", tMainVal, _jsonexFaceAttributePm[itmpChn].FtpPicSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _jsonexFaceAttributePm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("FtpVdSwitch", tMainVal, _jsonexFaceAttributePm[itmpChn].FtpVdSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _jsonexFaceAttributePm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CloudPicSwitch", tMainVal, _jsonexFaceAttributePm[itmpChn].CloudPicSwitch);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _jsonexFaceAttributePm[itmpChn].CloudVdSwitch);
                }
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }

    bool FaceAttribute_Data::ToJsonObject(hl::json::document &jsonDoc,
                                          hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        for (int itmpChn = 0; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmType", _jsonexFaceAttributePm[itmpChn].AlarmType, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _jsonexFaceAttributePm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _jsonexFaceAttributePm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _jsonexFaceAttributePm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _jsonexFaceAttributePm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailSwitch", _jsonexFaceAttributePm[itmpChn].EmailSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _jsonexFaceAttributePm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicSwitch", _jsonexFaceAttributePm[itmpChn].FtpPicSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _jsonexFaceAttributePm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdSwitch", _jsonexFaceAttributePm[itmpChn].FtpVdSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _jsonexFaceAttributePm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudPicSwitch", _jsonexFaceAttributePm[itmpChn].CloudPicSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _jsonexFaceAttributePm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool FaceAttribute_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_U8 MaxSwitch = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_jsonexFaceAttributePm[i].AlarmType >= 3)
            {
                _jsonexFaceAttributePm[i].AlarmType = 0;
                s8RetValue += -1;
            }
            if (_jsonexFaceAttributePm[i].RecordSwitch > MaxSwitch)
            {
                _jsonexFaceAttributePm[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_jsonexFaceAttributePm[i].EmailSwitch > MaxSwitch)
            {
                _jsonexFaceAttributePm[i].EmailSwitch = 0;
                s8RetValue += -1;
            }
            if (_jsonexFaceAttributePm[i].FtpPicSwitch > MaxSwitch)
            {
                _jsonexFaceAttributePm[i].FtpPicSwitch = 0;
                s8RetValue += -1;
            }
            if (_jsonexFaceAttributePm[i].CloudPicSwitch > MaxSwitch)
            {
                _jsonexFaceAttributePm[i].CloudPicSwitch = 0;
                s8RetValue += -1;
            }
        }

        return true;
    }
    bool FaceAttribute_Data::SetDefaultParam()
    {
        rs_memset_s(_jsonexFaceAttributePm, sizeof(_jsonexFaceAttributePm), 0, sizeof(_jsonexFaceAttributePm));
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            _jsonexFaceAttributePm[i].AlarmType = 0;
            _jsonexFaceAttributePm[i].RecordSwitch = 0;
            SET_BIT_BYTE(&_jsonexFaceAttributePm[i].RecordLink, i);
            _jsonexFaceAttributePm[i].RecordDelayTime = 5;
            _jsonexFaceAttributePm[i].AlarmOutTime = 5;
            _jsonexFaceAttributePm[i].EmailSwitch = 0;
            _jsonexFaceAttributePm[i].FtpPicSwitch = 0;
            SET_BIT_BYTE(&_jsonexFaceAttributePm[i].FtpPicLinkChn, i);
            _jsonexFaceAttributePm[i].FtpVdSwitch = 0;
            SET_BIT_BYTE(&_jsonexFaceAttributePm[i].FtpVideoLinkChn, i);
            _jsonexFaceAttributePm[i].CloudPicSwitch = 0;
        }

        return true;
    }
    bool FaceAttribute_Data::SetDefaultParam(unsigned char chn)
    {
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            rs_memset_s(&_jsonexFaceAttributePm[i], sizeof(_jsonexFaceAttributePm[i]), 0, sizeof(_jsonexFaceAttributePm[i]));
            _jsonexFaceAttributePm[i].AlarmType = 0;
            _jsonexFaceAttributePm[i].RecordSwitch = 0;
            SET_BIT_BYTE(&_jsonexFaceAttributePm[i].RecordLink, i);
            _jsonexFaceAttributePm[i].RecordDelayTime = 5;
            _jsonexFaceAttributePm[i].AlarmOutTime = 5;
            _jsonexFaceAttributePm[i].EmailSwitch = 0;
            _jsonexFaceAttributePm[i].FtpPicSwitch = 0;
            SET_BIT_BYTE(&_jsonexFaceAttributePm[i].FtpPicLinkChn, i);
            _jsonexFaceAttributePm[i].FtpVdSwitch = 0;
            SET_BIT_BYTE(&_jsonexFaceAttributePm[i].FtpVideoLinkChn, i);
            _jsonexFaceAttributePm[i].CloudPicSwitch = 0;
        }

        return true;
    }

    void FaceAttribute_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_jsonexFaceAttributePm), _jsonexFaceAttributePm, sizeof(_jsonexFaceAttributePm));
    }

    void FaceAttribute_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_jsonexFaceAttributePm[i], sizeof(_jsonexFaceAttributePm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_jsonexFaceAttributePm, sizeof(_jsonexFaceAttributePm), param, sizeof(_jsonexFaceAttributePm));
        }
    }

    void *FaceAttribute_Data::GetParamStructPtr()
    {
        return (void *)_jsonexFaceAttributePm;
    }

    bool FaceAttribute_Data::GetParamDataIsArray() { return true; }

    void *FaceAttribute_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        FaceAttribute_Param_t *pm = new FaceAttribute_Param_t[MAX_CHN_NUM];
        tsz = sizeof(FaceAttribute_Param_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _jsonexFaceAttributePm, tsz);

        return (void *)pm;
    }
    /*********************	FaceAttribute_Data end *************/

    /*********************	IntrusionParam_Data start*************/
    IntrusionParam_Data::IntrusionParam_Data() : JsonparamBase(TYPE_ALARM_INTRUSION)
    {
        // rs_memset_s(_alarmIntrusionPm, sizeof(_alarmIntrusionPm), 0, sizeof(_alarmIntrusionPm));
        SetDefaultParam();
    }

    bool IntrusionParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarmIntrusionPm[itmpChn].ChnSwitch);
                    Getdata4json_int("CheckPdVd", tMainVal, _alarmIntrusionPm[itmpChn].CheckPdVd);
                    Getdata4json_int("TimeThreshold", tMainVal, _alarmIntrusionPm[itmpChn].TimeThreshold);
                    Getdata4json_int("Sensitive", tMainVal, _alarmIntrusionPm[itmpChn].Sensitive);
                    Getdata4json_int("TargetValidity", tMainVal, _alarmIntrusionPm[itmpChn].TargetValidity);
                    Getdata4json_int("MinPixel", tMainVal, _alarmIntrusionPm[itmpChn].MinPixel);
                    Getdata4json_int("MaxPixel", tMainVal, _alarmIntrusionPm[itmpChn].MaxPixel);
                    Getdata4json_int("AlarmOutTime", tMainVal, _alarmIntrusionPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordDelayTime", tMainVal, _alarmIntrusionPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarmIntrusionPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("EmailLink", tMainVal, _alarmIntrusionPm[itmpChn].EmailLink);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarmIntrusionPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmIntrusionPm[itmpChn].RecordLink);
                    Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmIntrusionPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmIntrusionPm[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("CloudSwitch", tMainVal, _alarmIntrusionPm[itmpChn].CloudSwitch);

                    Getdata4json_int("RuleSwitch", tMainVal, _alarmIntrusionPm[itmpChn].RuleSwitch);
                    Getdata4json_int("IVALines", tMainVal, _alarmIntrusionPm[itmpChn].IVALines);
                    Getdata4json_int("DrawLineEnable", tMainVal, _alarmIntrusionPm[itmpChn].DrawLineEnable);
                    Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmIntrusionPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmIntrusionPm[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarmIntrusionPm[itmpChn].CloudVdSwitch);
                    Getdata4json_line("RuleLine", jsonDoc, tMainVal, _alarmIntrusionPm[itmpChn].RuleLine,
                                      sizeof(_alarmIntrusionPm[itmpChn].RuleLine) / sizeof(_alarmIntrusionPm[itmpChn].RuleLine[0]));
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmIntrusionPm[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("IoSwitch", tMainVal, _alarmIntrusionPm[itmpChn].IoSwitch);
                    Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarmIntrusionPm[itmpChn].ptzLinkageInfo);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }

    bool IntrusionParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarmIntrusionPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("CheckPdVd", _alarmIntrusionPm[itmpChn].CheckPdVd, jsonDoc.GetAllocator());
            tobjVal.AddMember("TimeThreshold", _alarmIntrusionPm[itmpChn].TimeThreshold, jsonDoc.GetAllocator());
            tobjVal.AddMember("Sensitive", _alarmIntrusionPm[itmpChn].Sensitive, jsonDoc.GetAllocator());
            tobjVal.AddMember("TargetValidity", _alarmIntrusionPm[itmpChn].TargetValidity, jsonDoc.GetAllocator());
            tobjVal.AddMember("MinPixel", _alarmIntrusionPm[itmpChn].MinPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("MaxPixel", _alarmIntrusionPm[itmpChn].MaxPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _alarmIntrusionPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _alarmIntrusionPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarmIntrusionPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailLink", _alarmIntrusionPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarmIntrusionPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmIntrusionPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpUploadSwitch", _alarmIntrusionPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmIntrusionPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudSwitch", _alarmIntrusionPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());

            tobjVal.AddMember("RuleSwitch", _alarmIntrusionPm[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("IVALines", _alarmIntrusionPm[itmpChn].IVALines, jsonDoc.GetAllocator());
            tobjVal.AddMember("DrawLineEnable", _alarmIntrusionPm[itmpChn].DrawLineEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdUploadSwitch", _alarmIntrusionPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmIntrusionPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarmIntrusionPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            Add2arrLinemember("RuleLine", jsonDoc, tobjVal, _alarmIntrusionPm[itmpChn].RuleLine,
                              sizeof(_alarmIntrusionPm[itmpChn].RuleLine) / sizeof(_alarmIntrusionPm[itmpChn].RuleLine[0]));
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarmIntrusionPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarmIntrusionPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmIntrusionPm[itmpChn].ptzLinkageInfo);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool IntrusionParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_U8 MaxSwitch = 0;
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarmIntrusionPm[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarmIntrusionPm[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].TimeThreshold > 10) // 0-10s
            {
                _alarmIntrusionPm[i].TimeThreshold = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].TargetValidity <= 0 || _alarmIntrusionPm[i].TargetValidity > 4) // 1-4
            {
                _alarmIntrusionPm[i].TargetValidity = 3;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].MinPixel > 1080 || _alarmIntrusionPm[i].MinPixel < 64)
            {
#ifdef _SUPPORT_THERMAL_
                if (i == 0)
                {
                    _alarmIntrusionPm[i].MinPixel = 64;
                }
                else if (i == 1)
                {
                    _alarmIntrusionPm[i].MinPixel = 32;
                }
#else
                _alarmIntrusionPm[i].MinPixel = 64;
#endif
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].MaxPixel > 1080 || _alarmIntrusionPm[i].MaxPixel < 320)
            {
                _alarmIntrusionPm[i].MaxPixel = 320;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].AlarmOutTime > 6)
            {
                _alarmIntrusionPm[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].RecordDelayTime > 254)
            {
                _alarmIntrusionPm[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].AlarmOutManager > MaxSwitch)
            {
                _alarmIntrusionPm[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].EmailLink > MaxSwitch)
            {
                _alarmIntrusionPm[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].RecordSwitch > MaxSwitch)
            {
                _alarmIntrusionPm[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarmIntrusionPm[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].CloudSwitch > MaxSwitch)
            {
                _alarmIntrusionPm[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].RuleSwitch > 15) 
            {
                _alarmIntrusionPm[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].Sensitive > 100) // 1~100
            {
                _alarmIntrusionPm[i].Sensitive = 1;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
            {
                _alarmIntrusionPm[i].DeterrenceLinkSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarmIntrusionPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarmIntrusionPm[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarmIntrusionPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmIntrusionPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarmIntrusionPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
        }

        return true;
    }
    void IntrusionParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarmIntrusionPm), _alarmIntrusionPm, sizeof(_alarmIntrusionPm));
    }
    void IntrusionParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarmIntrusionPm[i], sizeof(_alarmIntrusionPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarmIntrusionPm, sizeof(_alarmIntrusionPm), param, sizeof(_alarmIntrusionPm));
        }
    }
    void *IntrusionParam_Data::GetParamStructPtr()
    {
        return (void *)_alarmIntrusionPm;
    }

    bool IntrusionParam_Data::GetParamDataIsArray() { return true; }

    void *IntrusionParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        IntrusionParam_t *pm = new IntrusionParam_t[MAX_CHN_NUM];
        tsz = sizeof(IntrusionParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarmIntrusionPm, tsz);

        return (void *)pm;
    }

    bool IntrusionParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        IntrusionParam_t *temp_param = (IntrusionParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(IntrusionParam_t), 0, sizeof(IntrusionParam_t));
        temp_param[i].TimeThreshold = 0;
        temp_param[i].Sensitive = 50;
        temp_param[i].TargetValidity = 3;
#ifdef _SUPPORT_THERMAL_
        if (i == 0)
        {
            temp_param[i].MinPixel = 64;
        }
        else if (i == 1)
        {
            temp_param[i].MinPixel = 32;
        }
#else
        temp_param[i].MinPixel = 64;
#endif

        temp_param[i].MaxPixel = 640;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = 0;
        temp_param[i].FtpVdUploadSwitch = 0;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = 0;
        temp_param[i].ChnSwitch = 0;
        temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;
        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);
        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
        return true;
    }

    bool IntrusionParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarmIntrusionPm, sizeof(_alarmIntrusionPm), 0, sizeof(_alarmIntrusionPm));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarmIntrusionPm), i);
        }
        return true;
    }

    bool IntrusionParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarmIntrusionPm), i);
        }
        return true;
    }

    void IntrusionParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	IntrusionParam_Data end*************/

    /*********************	RegionEnterExitParam_Base start*************/
    bool RegionEnterExitParam_Base::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn < MAX_CHN_NUM)
                {
                    Getdata4json_int("ChnSwitch", tMainVal, _alarm_RegEntExt[itmpChn].ChnSwitch);
                    Getdata4json_int("CheckPdVd", tMainVal, _alarm_RegEntExt[itmpChn].CheckPdVd);
                    Getdata4json_int("Sensitive", tMainVal, _alarm_RegEntExt[itmpChn].Sensitive);
                    Getdata4json_int("TargetValidity", tMainVal, _alarm_RegEntExt[itmpChn].TargetValidity);
                    Getdata4json_int("MinPixel", tMainVal, _alarm_RegEntExt[itmpChn].MinPixel);
                    Getdata4json_int("MaxPixel", tMainVal, _alarm_RegEntExt[itmpChn].MaxPixel);
                    Getdata4json_int("AlarmOutTime", tMainVal, _alarm_RegEntExt[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordDelayTime", tMainVal, _alarm_RegEntExt[itmpChn].RecordDelayTime);
                    Getdata4json_int("AlarmOutManager", tMainVal, _alarm_RegEntExt[itmpChn].AlarmOutManager);
                    Getdata4json_int("EmailLink", tMainVal, _alarm_RegEntExt[itmpChn].EmailLink);
                    Getdata4json_int("RecordSwitch", tMainVal, _alarm_RegEntExt[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarm_RegEntExt[itmpChn].RecordLink);
                    Getdata4json_int("FtpUploadSwitch", tMainVal, _alarm_RegEntExt[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarm_RegEntExt[itmpChn].FtpPicLinkChn);
                    Getdata4json_int("CloudSwitch", tMainVal, _alarm_RegEntExt[itmpChn].CloudSwitch);

                    Getdata4json_int("RuleSwitch", tMainVal, _alarm_RegEntExt[itmpChn].RuleSwitch);
                    Getdata4json_int("IVALines", tMainVal, _alarm_RegEntExt[itmpChn].IVALines);
                    Getdata4json_int("DrawLineEnable", tMainVal, _alarm_RegEntExt[itmpChn].DrawLineEnable);
                    Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarm_RegEntExt[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarm_RegEntExt[itmpChn].FtpVideoLinkChn);
                    Getdata4json_int("CloudVdSwitch", tMainVal, _alarm_RegEntExt[itmpChn].CloudVdSwitch);
                    Getdata4json_line("RuleLine", jsonDoc, tMainVal, _alarm_RegEntExt[itmpChn].RuleLine,
                                      sizeof(_alarm_RegEntExt[itmpChn].RuleLine) / sizeof(_alarm_RegEntExt[itmpChn].RuleLine[0]));
                    Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarm_RegEntExt[itmpChn].DeterrenceLinkSwitch);
                    Getdata4json_int("IoSwitch", tMainVal, _alarm_RegEntExt[itmpChn].IoSwitch);
                    Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal, &_alarm_RegEntExt[itmpChn].ptzLinkageInfo);
                }
            }

            if (itmpChn == -1)
            {
                DEBUG("Has not member(%s)...", tTypeName.c_str());
                return false;
            }
        }
        else
        {
            DEBUG("Has not member(%s)...", tTypeName.c_str());
            return false;
        }

        return true;
    }

    bool RegionEnterExitParam_Base::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("ChnSwitch", _alarm_RegEntExt[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("CheckPdVd", _alarm_RegEntExt[itmpChn].CheckPdVd, jsonDoc.GetAllocator());
            tobjVal.AddMember("Sensitive", _alarm_RegEntExt[itmpChn].Sensitive, jsonDoc.GetAllocator());
            tobjVal.AddMember("TargetValidity", _alarm_RegEntExt[itmpChn].TargetValidity, jsonDoc.GetAllocator());
            tobjVal.AddMember("MinPixel", _alarm_RegEntExt[itmpChn].MinPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("MaxPixel", _alarm_RegEntExt[itmpChn].MaxPixel, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _alarm_RegEntExt[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _alarm_RegEntExt[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _alarm_RegEntExt[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailLink", _alarm_RegEntExt[itmpChn].EmailLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _alarm_RegEntExt[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarm_RegEntExt[itmpChn].RecordLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpUploadSwitch", _alarm_RegEntExt[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarm_RegEntExt[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudSwitch", _alarm_RegEntExt[itmpChn].CloudSwitch, jsonDoc.GetAllocator());

            tobjVal.AddMember("RuleSwitch", _alarm_RegEntExt[itmpChn].RuleSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("IVALines", _alarm_RegEntExt[itmpChn].IVALines, jsonDoc.GetAllocator());
            tobjVal.AddMember("DrawLineEnable", _alarm_RegEntExt[itmpChn].DrawLineEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVdUploadSwitch", _alarm_RegEntExt[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarm_RegEntExt[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("CloudVdSwitch", _alarm_RegEntExt[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
            Add2arrLinemember("RuleLine", jsonDoc, tobjVal, _alarm_RegEntExt[itmpChn].RuleLine,
                              sizeof(_alarm_RegEntExt[itmpChn].RuleLine) / sizeof(_alarm_RegEntExt[itmpChn].RuleLine[0]));
            tobjVal.AddMember("DeterrenceLinkSwitch", _alarm_RegEntExt[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("IoSwitch", _alarm_RegEntExt[itmpChn].IoSwitch, jsonDoc.GetAllocator());
            Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarm_RegEntExt[itmpChn].ptzLinkageInfo);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool RegionEnterExitParam_Base::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_U8 MaxSwitch = 0;
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_alarm_RegEntExt[i].ChnSwitch > SWITCH_INVALID)
            {
                _alarm_RegEntExt[i].ChnSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].TargetValidity <= 0 || _alarm_RegEntExt[i].TargetValidity > 4) // 1-4
            {
                _alarm_RegEntExt[i].TargetValidity = 3;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].MinPixel > 1080 || _alarm_RegEntExt[i].MinPixel < 64)
            {
#ifdef _SUPPORT_THERMAL_
                if (i == 0)
                {
                    _alarm_RegEntExt[i].MinPixel = 64;
                }
                else if (i == 1)
                {
                    _alarm_RegEntExt[i].MinPixel = 32;
                }
#else
                _alarm_RegEntExt[i].MinPixel = 64;
#endif
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].MaxPixel > 1080 || _alarm_RegEntExt[i].MaxPixel < 320)
            {
                _alarm_RegEntExt[i].MaxPixel = 320;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].AlarmOutTime > 6)
            {
                _alarm_RegEntExt[i].AlarmOutTime = 0;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].RecordDelayTime > 254)
            {
                _alarm_RegEntExt[i].RecordDelayTime = 0;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].AlarmOutManager > MaxSwitch)
            {
                _alarm_RegEntExt[i].AlarmOutManager = 0;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].EmailLink > MaxSwitch)
            {
                _alarm_RegEntExt[i].EmailLink = 0;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].RecordSwitch > MaxSwitch)
            {
                _alarm_RegEntExt[i].RecordSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].FtpUploadSwitch > MaxSwitch)
            {
                _alarm_RegEntExt[i].FtpUploadSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].CloudSwitch > MaxSwitch)
            {
                _alarm_RegEntExt[i].CloudSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].RuleSwitch > 15) 
            {
                _alarm_RegEntExt[i].RuleSwitch = 0;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].Sensitive > 100) // 1~100
            {
                _alarm_RegEntExt[i].Sensitive = 1;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
            {
                _alarm_RegEntExt[i].DeterrenceLinkSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
            {
                _alarm_RegEntExt[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].ptzLinkageInfo.PtzLinkageName >= 3)
            {
                _alarm_RegEntExt[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_alarm_RegEntExt[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarm_RegEntExt[i].ptzLinkageInfo.PtzLinkageNum > 255)
            {
                _alarm_RegEntExt[i].ptzLinkageInfo.PtzLinkageNum = 1;
                s8RetValue += -1;
            }
        }

        return true;
    }

    void RegionEnterExitParam_Base::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_alarm_RegEntExt), _alarm_RegEntExt, sizeof(_alarm_RegEntExt));
    }
    void RegionEnterExitParam_Base::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_alarm_RegEntExt[i], sizeof(_alarm_RegEntExt[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_alarm_RegEntExt, sizeof(_alarm_RegEntExt), param, sizeof(_alarm_RegEntExt));
        }
    }
    void *RegionEnterExitParam_Base::GetParamStructPtr()
    {
        return (void *)_alarm_RegEntExt;
    }

    bool RegionEnterExitParam_Base::GetParamDataIsArray() { return true; }

    void *RegionEnterExitParam_Base::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        RegionEnterExitParam_t *pm = new RegionEnterExitParam_t[MAX_CHN_NUM];
        tsz = sizeof(RegionEnterExitParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _alarm_RegEntExt, tsz);

        return (void *)pm;
    }
    /*********************	RegionEnterExitParam_Base end*************/

    /*********************	RegionEntranceParam_Data start*************/
    RegionEntranceParam_Data::RegionEntranceParam_Data() : RegionEnterExitParam_Base(TYPE_ALARM_REGIONENTRANCE)
    {
        // rs_memset_s(_alarm_RegEntExt, sizeof(_alarm_RegEntExt), 0, sizeof(_alarm_RegEntExt));
        SetDefaultParam();
    }

    bool RegionEntranceParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        RegionEnterExitParam_t *temp_param = (RegionEnterExitParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(RegionEnterExitParam_t), 0, sizeof(RegionEnterExitParam_t));
        temp_param[i].Sensitive = 50;
        temp_param[i].TargetValidity = 3;
#ifdef _SUPPORT_THERMAL_
        if (i == 0)
        {
            temp_param[i].MinPixel = 64;
        }
        else if (i == 1)
        {
            temp_param[i].MinPixel = 32;
        }
#else
        temp_param[i].MinPixel = 64;
#endif
        temp_param[i].MaxPixel = 640;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = SWITCH_OFF;
        temp_param[i].FtpVdUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = SWITCH_OFF;
        temp_param[i].ChnSwitch = SWITCH_OFF;
        temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;
        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);
        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
        return true;
    }

    bool RegionEntranceParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarm_RegEntExt, sizeof(_alarm_RegEntExt), 0, sizeof(_alarm_RegEntExt));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarm_RegEntExt), i);
        }
        return true;
    }

    bool RegionEntranceParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarm_RegEntExt), i);
        }
        return true;
    }

    void RegionEntranceParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
        return;
    }

    /*********************	RegionEntranceParam_Data end*************/

    /*********************	RegionExitingParam_Data start*************/
    RegionExitingParam_Data::RegionExitingParam_Data() : RegionEnterExitParam_Base(TYPE_ALARM_REGIONEXITING)
    {
        // rs_memset_s(_alarm_RegEntExt, sizeof(_alarm_RegEntExt), 0, sizeof(_alarm_RegEntExt));
        SetDefaultParam();
    }

    bool RegionExitingParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        RegionEnterExitParam_t *temp_param = (RegionEnterExitParam_t *)param;

        rs_memset_s(&temp_param[i], sizeof(RegionEnterExitParam_t), 0, sizeof(RegionEnterExitParam_t));
        temp_param[i].Sensitive = 50;
        temp_param[i].TargetValidity = 3;
#ifdef _SUPPORT_THERMAL_
        if (i == 0)
        {
            temp_param[i].MinPixel = 64;
        }
        else if (i == 1)
        {
            temp_param[i].MinPixel = 32;
        }
#else
        temp_param[i].MinPixel = 64;
#endif
        temp_param[i].MaxPixel = 640;
        temp_param[i].DrawLineEnable = SWITCH_ON;
        temp_param[i].IVALines = SWITCH_ON;
        temp_param[i].FtpUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
        temp_param[i].CloudSwitch = SWITCH_OFF;
        temp_param[i].FtpVdUploadSwitch = SWITCH_OFF;
        SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
        temp_param[i].CloudVdSwitch = SWITCH_OFF;
        temp_param[i].ChnSwitch = SWITCH_OFF;
        temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;
        temp_param[i].RecordSwitch = SWITCH_ON;
        SET_BIT_BYTE(&temp_param[i].RecordLink, i);
        temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
        temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
        return true;
    }

    bool RegionExitingParam_Data::SetDefaultParam()
    {
        rs_memset_s(_alarm_RegEntExt, sizeof(_alarm_RegEntExt), 0, sizeof(_alarm_RegEntExt));

        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(static_cast<void *>(_alarm_RegEntExt), i);
        }
        return true;
    }

    bool RegionExitingParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void *>(_alarm_RegEntExt), i);
        }
        return true;
    }

    void RegionExitingParam_Data::GetParamStructDefaultData(void *param)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            SetChannelDefaultParam(param, i);
        }
    }

    /*********************	RegionExitingParam_Data end*************/

}
#endif
