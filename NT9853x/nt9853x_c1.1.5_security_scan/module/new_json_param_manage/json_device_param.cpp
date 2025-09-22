#include "json_device_param.h"
#include "json_param_manage.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
    /*********************	StorageDevParam_Data start *****************/
    StorageDevParam_Data::StorageDevParam_Data() : JsonparamBase(TYPE_STORAGE_DEVICE)
    {
        rs_memset_s(&_deviceStorageDevPm, sizeof(_deviceStorageDevPm), 0, sizeof(_deviceStorageDevPm));
    }
    bool StorageDevParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {
                    Getdata4json_int("Redundancy", tMainVal, _deviceStorageDevPm.Redundancy);
                    Getdata4json_int("OverWritePeriod", tMainVal, _deviceStorageDevPm.OverWritePeriod);
                    Getdata4json_int("OverWriteSwitch", tMainVal, _deviceStorageDevPm.OverWriteSwitch);
                    break;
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
    bool StorageDevParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;
        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
        tobjVal.AddMember("Redundancy", _deviceStorageDevPm.Redundancy, jsonDoc.GetAllocator());
        tobjVal.AddMember("OverWritePeriod", _deviceStorageDevPm.OverWritePeriod, jsonDoc.GetAllocator());
        tobjVal.AddMember("OverWriteSwitch", _deviceStorageDevPm.OverWriteSwitch, jsonDoc.GetAllocator());

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }
    bool StorageDevParam_Data::SetDefaultParam()
    {
        _deviceStorageDevPm.OverWriteSwitch = SWITCH_ON;
        _deviceStorageDevPm.OverWritePeriod = 0;
        _deviceStorageDevPm.Redundancy = 0;
        return true;
    }
    bool StorageDevParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;

        if (_deviceStorageDevPm.Redundancy > 1)
        {
            _deviceStorageDevPm.Redundancy = 0;
            s8RetValue += -1;
        }
        if (_deviceStorageDevPm.OverWriteSwitch >= SWITCH_INVALID)
        {
            _deviceStorageDevPm.OverWriteSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }

        if (_deviceStorageDevPm.OverWriteSwitch)
        {
            if (1) 
            {
                if ((_deviceStorageDevPm.OverWritePeriod > 90 * 24) || (_deviceStorageDevPm.OverWritePeriod % 24)) 
                {
                    _deviceStorageDevPm.OverWritePeriod = 24;
                    s8RetValue += -1;
                }
            }
            else
            {
                if (_deviceStorageDevPm.OverWritePeriod > 90 * 24)
                {
                    _deviceStorageDevPm.OverWritePeriod = 24;
                    s8RetValue += -1;
                }
            }
        }

        return true;
    }
    void StorageDevParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_deviceStorageDevPm), &_deviceStorageDevPm, sizeof(_deviceStorageDevPm));
    }
    void StorageDevParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_deviceStorageDevPm, sizeof(_deviceStorageDevPm), param, sizeof(_deviceStorageDevPm));
    }
    void *StorageDevParam_Data::GetParamStructPtr()
    {
        return (void *)&_deviceStorageDevPm;
    }

    /*********************	StorageDevParam_Data end *****************/

    /*********************	Ptz_Set_Data start *****************/
    Ptz_Set_Data::Ptz_Set_Data() : JsonparamBase(TYPE_PTZ_SETING)
    {
        rs_memset_s(&_devicePtzPm, sizeof(Ptz_Set_t), 0, sizeof(Ptz_Set_t));
    }
    bool Ptz_Set_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                    auto ptzsubIt = tMainVal.FindMember("UnitPtz");
                    if (ptzsubIt != tMainVal.MemberEnd() && ptzsubIt->value.IsObject())
                    {
                        hl::json::Value &tSubval = ptzsubIt->value;
                        Getdata4json_int("Protocol", tSubval, _devicePtzPm.UnitPtz[itmpChn].Protocol);
                        Getdata4json_int("Baudrate", tSubval, _devicePtzPm.UnitPtz[itmpChn].Baudrate);
                        Getdata4json_int("DataBit", tSubval, _devicePtzPm.UnitPtz[itmpChn].DataBit);
                        Getdata4json_int("StopBit", tSubval, _devicePtzPm.UnitPtz[itmpChn].StopBit);
                        Getdata4json_int("Check", tSubval, _devicePtzPm.UnitPtz[itmpChn].Check);
                        Getdata4json_int("Number", tSubval, _devicePtzPm.UnitPtz[itmpChn].Number);
                        Getdata4json_int("EnablePtzCruise", tSubval, _devicePtzPm.UnitPtz[itmpChn].EnablePtzCruise);
                        Getdata4json_int("reserve", tSubval, _devicePtzPm.UnitPtz[itmpChn].reserve);
                    }
#ifdef __RS_DOME__
                    auto ptzsubIt2 = tMainVal.FindMember("UnitPtzFocus");
                    if (ptzsubIt2 != tMainVal.MemberEnd() && ptzsubIt2->value.IsObject())
                    {
                        hl::json::Value &tSubval2 = ptzsubIt2->value;
                        Getdata4json_int("FocusMode", tSubval2, _devicePtzPm.UnitPtzFocus[itmpChn].FocusMode);
                    }

                    Getdata4json_int("ZoomStatus", tMainVal, _devicePtzPm.ZoomStatus);
                    Getdata4json_int("PanTiltStatus", tMainVal, _devicePtzPm.PanTiltStatus);
                    Getdata4json_int("PresetStatus", tMainVal, _devicePtzPm.PresetStatus);
                    Getdata4json_int("MinFocusDistance", tMainVal, _devicePtzPm.MinFocusDistance);
#endif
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
    bool Ptz_Set_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            hl::json::Value tobjsub(hl::json::kObjectType);
            tobjsub.AddMember("Protocol", _devicePtzPm.UnitPtz[itmpChn].Protocol, jsonDoc.GetAllocator());
            tobjsub.AddMember("Baudrate", _devicePtzPm.UnitPtz[itmpChn].Baudrate, jsonDoc.GetAllocator());
            tobjsub.AddMember("DataBit", _devicePtzPm.UnitPtz[itmpChn].DataBit, jsonDoc.GetAllocator());
            tobjsub.AddMember("StopBit", _devicePtzPm.UnitPtz[itmpChn].StopBit, jsonDoc.GetAllocator());
            tobjsub.AddMember("Check", _devicePtzPm.UnitPtz[itmpChn].Check, jsonDoc.GetAllocator());
            tobjsub.AddMember("Number", _devicePtzPm.UnitPtz[itmpChn].Number, jsonDoc.GetAllocator());
            tobjsub.AddMember("EnablePtzCruise", _devicePtzPm.UnitPtz[itmpChn].EnablePtzCruise, jsonDoc.GetAllocator());
            tobjsub.AddMember("reserve", _devicePtzPm.UnitPtz[itmpChn].reserve, jsonDoc.GetAllocator());

            tobjVal.AddMember("UnitPtz", tobjsub, jsonDoc.GetAllocator());
#ifdef __RS_DOME__
            hl::json::Value tobjsub2(hl::json::kObjectType);
            tobjsub2.AddMember("FocusMode", _devicePtzPm.UnitPtzFocus[itmpChn].FocusMode, jsonDoc.GetAllocator());
            tobjVal.AddMember("UnitPtzFocus", tobjsub2, jsonDoc.GetAllocator());

            tobjVal.AddMember("ZoomStatus", _devicePtzPm.ZoomStatus, jsonDoc.GetAllocator());
            tobjVal.AddMember("PanTiltStatus", _devicePtzPm.PanTiltStatus, jsonDoc.GetAllocator());
            tobjVal.AddMember("PresetStatus", _devicePtzPm.PresetStatus, jsonDoc.GetAllocator());
            tobjVal.AddMember("MinFocusDistance", _devicePtzPm.MinFocusDistance, jsonDoc.GetAllocator());
#endif
            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }
    bool Ptz_Set_Data::SetDefaultParam()
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            _devicePtzPm.UnitPtz[i].Protocol = 0;
            _devicePtzPm.UnitPtz[i].Baudrate = 3;
            _devicePtzPm.UnitPtz[i].DataBit = 0;
            _devicePtzPm.UnitPtz[i].StopBit = 0;
            _devicePtzPm.UnitPtz[i].Check = 0;
            // pstPtz->UnitPtz[i].Number = 254;
            _devicePtzPm.UnitPtz[i].EnablePtzCruise = 1;
            _devicePtzPm.UnitPtz[i].reserve = 0;
#ifdef __RS_DOME__
            _devicePtzPm.UnitPtzFocus[i].FocusMode = 1;
            _devicePtzPm.ZoomStatus = 1;
            _devicePtzPm.PanTiltStatus = 1;
            _devicePtzPm.PresetStatus = 1;
            _devicePtzPm.MinFocusDistance = 4;
#endif
        }
        return true;
    }
    bool Ptz_Set_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_S32 i = 0;

        for (i = 0; i < MAX_CHN_NUM; i++)
        {
            if (_devicePtzPm.UnitPtz[i].Protocol > 1)
            {
                _devicePtzPm.UnitPtz[i].Protocol = 0;
                s8RetValue += -1;
            }
            if (_devicePtzPm.UnitPtz[i].Baudrate > 4)
            {
                _devicePtzPm.UnitPtz[i].Baudrate = 3;
                s8RetValue += -1;
            }
            if (_devicePtzPm.UnitPtz[i].DataBit > 3)
            {
                _devicePtzPm.UnitPtz[i].DataBit = 0;
                s8RetValue += -1;
            }
            if (_devicePtzPm.UnitPtz[i].StopBit > 1)
            {
                _devicePtzPm.UnitPtz[i].StopBit = 0;
                s8RetValue += -1;
            }
            if (_devicePtzPm.UnitPtz[i].Check > 4)
            {
                _devicePtzPm.UnitPtz[i].Check = 0;
                s8RetValue += -1;
            }
            if (_devicePtzPm.UnitPtz[i].Number > 255)
            {
                _devicePtzPm.UnitPtz[i].Number = 0;
                s8RetValue += -1;
            }
            if (_devicePtzPm.UnitPtz[i].EnablePtzCruise > 1)
            {
                _devicePtzPm.UnitPtz[i].EnablePtzCruise = 0;
                s8RetValue += -1;
            }
#ifdef __RS_DOME__
            if (_devicePtzPm.UnitPtzFocus[i].FocusMode > 2)
            {
                _devicePtzPm.UnitPtzFocus[i].FocusMode = 1;
                s8RetValue += -1;
            }
            if (_devicePtzPm.ZoomStatus > 4)
            {
                _devicePtzPm.ZoomStatus = 1;
                s8RetValue += -1;
            }
            if (_devicePtzPm.PanTiltStatus > 4)
            {
                _devicePtzPm.PanTiltStatus = 1;
                s8RetValue += -1;
            }
            if (_devicePtzPm.PresetStatus > 4)
            {
                _devicePtzPm.PresetStatus = 1;
                s8RetValue += -1;
            }
            if (_devicePtzPm.MinFocusDistance > 7)
            {
                _devicePtzPm.MinFocusDistance = 4;
                s8RetValue += -1;
            }
#endif
        }

        return true;
    }
    void Ptz_Set_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(Ptz_Set_t), &_devicePtzPm, sizeof(Ptz_Set_t));
    }
    void Ptz_Set_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_devicePtzPm, sizeof(Ptz_Set_t), param, sizeof(Ptz_Set_t));
    }
    void *Ptz_Set_Data::GetParamStructPtr()
    {
        return (void *)&_devicePtzPm;
    }

    /*********************	Ptz_Set_Data end *****************/

    /*********************	PresetInfoParam_Data start *****************/
    PresetInfoParam_Data::PresetInfoParam_Data() : JsonparamBase(TYPE_PRESET_INFO_PARAM)
    {
        rs_memset_s(&_devicePresetInfoPm, sizeof(PresetInfoParam_t), 0, sizeof(PresetInfoParam_t));
    }

    bool PresetInfoParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {
                    Getdata4json_arr("m_isSetpre", jsonDoc, tMainVal, _devicePresetInfoPm.m_isSetpre,
                                     sizeof(_devicePresetInfoPm.m_isSetpre) / sizeof(_devicePresetInfoPm.m_isSetpre[0]));
                    Getdata4json_arrstring("m_SetpreName", jsonDoc, tMainVal, _devicePresetInfoPm.m_SetpreName,
                                           sizeof(_devicePresetInfoPm.m_SetpreName) / sizeof(_devicePresetInfoPm.m_SetpreName[0]));
                    Getdata4json_arr("m_VerticalSetprePostion", jsonDoc, tMainVal, _devicePresetInfoPm.m_VerticalSetprePostion,
                                     sizeof(_devicePresetInfoPm.m_VerticalSetprePostion) / sizeof(_devicePresetInfoPm.m_VerticalSetprePostion[0]));
                    Getdata4json_arr("m_HorizonSetprePostion", jsonDoc, tMainVal, _devicePresetInfoPm.m_HorizonSetprePostion,
                                     sizeof(_devicePresetInfoPm.m_HorizonSetprePostion) / sizeof(_devicePresetInfoPm.m_HorizonSetprePostion[0]));
                    Getdata4json_int("VerticalPos", tMainVal, _devicePresetInfoPm.VerticalPos);
                    Getdata4json_int("HorizonPos", tMainVal, _devicePresetInfoPm.HorizonPos);
                    Getdata4json_int("VerticalStagesCounter", tMainVal, _devicePresetInfoPm.VerticalStagesCounter);
                    Getdata4json_int("HorizonStagesCounter", tMainVal, _devicePresetInfoPm.HorizonStagesCounter);
                    Getdata4json_int("PrivacyModeSwitch", tMainVal, _devicePresetInfoPm.PrivacyModeSwitch);
                    Getdata4json_int("TraceModeSwitch", tMainVal, _devicePresetInfoPm.TraceModeSwitch);
                    Getdata4json_int("isSavePos", tMainVal, _devicePresetInfoPm.isSavePos);
                    Getdata4json_int("s32MaxVerticalPos", tMainVal, _devicePresetInfoPm.s32MaxVerticalPos);
                    Getdata4json_int("s32MaxHorizonPos", tMainVal, _devicePresetInfoPm.s32MaxHorizonPos);

                    break;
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

    bool PresetInfoParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;

        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());

        AddArrMember("m_isSetpre", jsonDoc, tobjVal, _devicePresetInfoPm.m_isSetpre,
                     sizeof(_devicePresetInfoPm.m_isSetpre) / sizeof(_devicePresetInfoPm.m_isSetpre[0]));
        Add2arrStringMember("m_SetpreName", tobjVal, jsonDoc, _devicePresetInfoPm.m_SetpreName,
                            sizeof(_devicePresetInfoPm.m_SetpreName) / sizeof(_devicePresetInfoPm.m_SetpreName[0]));
        AddArrMember("m_VerticalSetprePostion", jsonDoc, tobjVal, _devicePresetInfoPm.m_VerticalSetprePostion,
                     sizeof(_devicePresetInfoPm.m_VerticalSetprePostion) / sizeof(_devicePresetInfoPm.m_VerticalSetprePostion[0]));
        AddArrMember("m_HorizonSetprePostion", jsonDoc, tobjVal, _devicePresetInfoPm.m_HorizonSetprePostion,
                     sizeof(_devicePresetInfoPm.m_HorizonSetprePostion) / sizeof(_devicePresetInfoPm.m_HorizonSetprePostion[0]));

        tobjVal.AddMember("VerticalPos", _devicePresetInfoPm.VerticalPos, jsonDoc.GetAllocator());
        tobjVal.AddMember("HorizonPos", _devicePresetInfoPm.HorizonPos, jsonDoc.GetAllocator());
        tobjVal.AddMember("VerticalStagesCounter", _devicePresetInfoPm.VerticalStagesCounter, jsonDoc.GetAllocator());

        tobjVal.AddMember("HorizonStagesCounter", _devicePresetInfoPm.HorizonStagesCounter, jsonDoc.GetAllocator());
        tobjVal.AddMember("PrivacyModeSwitch", _devicePresetInfoPm.PrivacyModeSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("TraceModeSwitch", _devicePresetInfoPm.TraceModeSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("isSavePos", _devicePresetInfoPm.isSavePos, jsonDoc.GetAllocator());
        tobjVal.AddMember("s32MaxVerticalPos", _devicePresetInfoPm.s32MaxVerticalPos, jsonDoc.GetAllocator());
        tobjVal.AddMember("s32MaxHorizonPos", _devicePresetInfoPm.s32MaxHorizonPos, jsonDoc.GetAllocator());

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }

    bool PresetInfoParam_Data::SetDefaultParam()
    {
        RS_U32 VerPostion = 0, HorPostion = 0;
        for (RS_S32 i = 0; i < 4; i++)
        {
            if (i == 0)
            {
                _devicePresetInfoPm.m_isSetpre[i] = RS_TRUE;
                rs_strcpy_s(_devicePresetInfoPm.m_SetpreName[i], sizeof(_devicePresetInfoPm.m_SetpreName[i]), "Home");
                _devicePresetInfoPm.m_VerticalSetprePostion[i] = (RS_S32)VerPostion;
                _devicePresetInfoPm.m_HorizonSetprePostion[i] = (RS_S32)HorPostion;
            }
            else
            {
                _devicePresetInfoPm.m_isSetpre[i] = RS_FALSE;
                rs_memset_s(_devicePresetInfoPm.m_SetpreName[i], sizeof(RS_S8) * 64, 0, sizeof(RS_S8) * 64);
                _devicePresetInfoPm.m_VerticalSetprePostion[i] = -1;
                _devicePresetInfoPm.m_HorizonSetprePostion[i] = -1;
            }
        }
        return true;
    }
    bool PresetInfoParam_Data::ValidateParam()
    {
        return true;
    }
    void PresetInfoParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(PresetInfoParam_t), &_devicePresetInfoPm, sizeof(PresetInfoParam_t));
    }
    void PresetInfoParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_devicePresetInfoPm, sizeof(PresetInfoParam_t), param, sizeof(PresetInfoParam_t));
    }
    void *PresetInfoParam_Data::GetParamStructPtr()
    {
        return (void *)&_devicePresetInfoPm;
    }

    /*********************	PresetInfoParam_Data end *****************/

    /*********************	FishEyeParam_Data start *****************/
    FishEyeParam_Data::FishEyeParam_Data() : JsonparamBase(TYPE_FISHEYE_SET)
    {
        rs_memset_s(_deviceFishEyePm, sizeof(_deviceFishEyePm), 0, sizeof(_deviceFishEyePm));
    }
    bool FishEyeParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                    Getdata4json_int("HwDecodeEnable", tMainVal, _deviceFishEyePm[itmpChn].HwDecodeEnable);
                    Getdata4json_int("MountType", tMainVal, _deviceFishEyePm[itmpChn].MountType);
                    Getdata4json_int("DisplayMode", tMainVal, _deviceFishEyePm[itmpChn].DisplayMode);
                    Getdata4json_int("HorizontalPos", tMainVal, _deviceFishEyePm[itmpChn].HorizontalPos);
                    Getdata4json_int("VerticalPos", tMainVal, _deviceFishEyePm[itmpChn].VerticalPos);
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
    bool FishEyeParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        for (int itmpChn = 0; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("HwDecodeEnable", _deviceFishEyePm[itmpChn].HwDecodeEnable, jsonDoc.GetAllocator());
            tobjVal.AddMember("MountType", _deviceFishEyePm[itmpChn].MountType, jsonDoc.GetAllocator());
            tobjVal.AddMember("DisplayMode", _deviceFishEyePm[itmpChn].DisplayMode, jsonDoc.GetAllocator());
            tobjVal.AddMember("HorizontalPos", _deviceFishEyePm[itmpChn].HorizontalPos, jsonDoc.GetAllocator());
            tobjVal.AddMember("VerticalPos", _deviceFishEyePm[itmpChn].VerticalPos, jsonDoc.GetAllocator());
            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }
    bool FishEyeParam_Data::SetDefaultParam()
    {
        for (int chn = 0; chn < MAX_CHN_NUM; chn++)
        {
            SetDefaultParam(chn);
        }

        return true;
    }
    bool FishEyeParam_Data::SetDefaultParam(unsigned char chn)
    {
        if (chn >= MAX_CHN_NUM)
        {
            return false;
        }

        rs_memset_s(&_deviceFishEyePm[chn], sizeof(_deviceFishEyePm[chn]), 0, sizeof(_deviceFishEyePm[chn]));
#ifdef __PLATFORM_NT9853X__
        if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
        {
            _deviceFishEyePm[chn].HwDecodeEnable = 1;
            _deviceFishEyePm[chn].MountType = 1;
            _deviceFishEyePm[chn].DisplayMode = 3;
        }
#endif
        return true;
    }
    bool FishEyeParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;

        for (int chn = 0; chn < MAX_CHN_NUM; chn++)
        {
            if (_deviceFishEyePm[chn].HwDecodeEnable >= SWITCH_INVALID)
            {
                _deviceFishEyePm[chn].HwDecodeEnable = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_deviceFishEyePm[chn].MountType > 2)
            {
                _deviceFishEyePm[chn].MountType = 0;
                s8RetValue += -1;
            }
            if (_deviceFishEyePm[chn].DisplayMode > 6)
            {
                _deviceFishEyePm[chn].DisplayMode = 0;
                s8RetValue += -1;
            }
            if ((_deviceFishEyePm[chn].HwDecodeEnable == SWITCH_OFF) &&
                (_deviceFishEyePm[chn].DisplayMode != 0))
            {
                _deviceFishEyePm[chn].DisplayMode = 0;
                s8RetValue += -1;
            }
            if ((_deviceFishEyePm[chn].HorizontalPos < -100) || (_deviceFishEyePm[chn].HorizontalPos > 100))
            {
                _deviceFishEyePm[chn].HorizontalPos = 0;
                s8RetValue += -1;
            }
            if ((_deviceFishEyePm[chn].VerticalPos < -100) || (_deviceFishEyePm[chn].VerticalPos > 100))
            {
                _deviceFishEyePm[chn].VerticalPos = 0;
                s8RetValue += -1;
            }
            
            if ((_deviceFishEyePm[chn].DisplayMode == 2) && (_deviceFishEyePm[chn].MountType == 1))
            {
                _deviceFishEyePm[chn].MountType = 0;
                s8RetValue += -1;
            }
            
#ifdef __PLATFORM_NT9853X__
            if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag && _deviceFishEyePm[chn].HwDecodeEnable)
            {
                if (_deviceFishEyePm[chn].MountType != 1)
                {
                    _deviceFishEyePm[chn].MountType = 1;
                    s8RetValue += -1;
                }
                if (_deviceFishEyePm[chn].DisplayMode != 3)
                {
                    _deviceFishEyePm[chn].DisplayMode = 3;
                    s8RetValue += -1;
                }
            }
#endif
        }

        return true;
    }
    void FishEyeParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_deviceFishEyePm), _deviceFishEyePm, sizeof(_deviceFishEyePm));
    }
    void FishEyeParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_deviceFishEyePm[i], sizeof(_deviceFishEyePm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_deviceFishEyePm, sizeof(_deviceFishEyePm), param, sizeof(_deviceFishEyePm));
        }
    }
    void *FishEyeParam_Data::GetParamStructPtr()
    {
        return (void *)_deviceFishEyePm;
    }
    bool FishEyeParam_Data::GetParamDataIsArray() { return true; }
    void *FishEyeParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        FishEyeParam_t *pm = new FishEyeParam_t[MAX_CHN_NUM];
        tsz = sizeof(FishEyeParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _deviceFishEyePm, tsz);

        return (void *)pm;
    }
    /*********************	FishEyeParam_Data end *****************/

    /*********************	FloodLightParam_Data start *****************/
    FloodLightParam_Data::FloodLightParam_Data() : JsonparamBase(TYPE_FLOODLIGHT_PARAM)
    {
        rs_memset_s(_deviceFloodLightPm, sizeof(FloodLightParam_t), 0, sizeof(FloodLightParam_t))
    }
    bool FloodLightParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                    Getdata4json_int("BrightTime", tMainVal, _deviceFloodLightPm[itmpChn].BrightTime);
                    Getdata4json_int("FloodLightMode", tMainVal, _deviceFloodLightPm[itmpChn].FloodLightMode);
                    Getdata4json_int("FloodLightSwitch", tMainVal, _deviceFloodLightPm[itmpChn].FloodLightSwitch);
                    Getdata4json_int("StrobeFrequency", tMainVal, _deviceFloodLightPm[itmpChn].StrobeFrequency);
                    Getdata4json_arr("RegionSetting", jsonDoc, tMainVal, _deviceFloodLightPm[itmpChn].RegionSetting,
                                     sizeof(_deviceFloodLightPm[itmpChn].RegionSetting) / sizeof(_deviceFloodLightPm[itmpChn].RegionSetting[0]));
                    Getdata4json_int("Sensitivity", tMainVal, _deviceFloodLightPm[itmpChn].Sensitivity);
                    Getdata4json_int("AlarmOutTime", tMainVal, _deviceFloodLightPm[itmpChn].AlarmOutTime);
                    Getdata4json_int("RecordDelayTime", tMainVal, _deviceFloodLightPm[itmpChn].RecordDelayTime);
                    Getdata4json_int("EmailLink", tMainVal, _deviceFloodLightPm[itmpChn].EmailLink);
                    Getdata4json_int("AlarmOutManager", tMainVal, _deviceFloodLightPm[itmpChn].AlarmOutManager);
                    Getdata4json_int("RecordSwitch", tMainVal, _deviceFloodLightPm[itmpChn].RecordSwitch);
                    Getdata4json_int("OnvifSensitivity", tMainVal, _deviceFloodLightPm[itmpChn].OnvifSensitivity);
                    Getdata4json_int("SensitivityExNight", tMainVal, _deviceFloodLightPm[itmpChn].SensitivityExNight);
                    Getdata4json_int("loudAlarmLink", tMainVal, _deviceFloodLightPm[itmpChn].loudAlarmLink);
                    Getdata4json_int("SirenSwitch", tMainVal, _deviceFloodLightPm[itmpChn].SirenSwitch);
                    Getdata4json_int("SirenTime", tMainVal, _deviceFloodLightPm[itmpChn].SirenTime);
                    Getdata4json_int("ColorImageCtrl", tMainVal, _deviceFloodLightPm[itmpChn].ColorImageCtrl);
                    Getdata4json_int("DeterrenceSwitch", tMainVal, _deviceFloodLightPm[itmpChn].DeterrenceSwitch);
                    Getdata4json_int("DeterrenceZoneMode", tMainVal, _deviceFloodLightPm[itmpChn].DeterrenceZoneMode);
                    Getdata4json_int("DeterrenceZoneMaxRegionNum", tMainVal, _deviceFloodLightPm[itmpChn].DeterrenceZoneMaxRegionNum);
                    Getdata4json_int("EnforcerLightSwitch", tMainVal, _deviceFloodLightPm[itmpChn].EnforcerLightSwitch);
                    Getdata4json_int("EnforcerBrightTime", tMainVal, _deviceFloodLightPm[itmpChn].EnforcerBrightTime);
                    Getdata4json_int("SirenType", tMainVal, _deviceFloodLightPm[itmpChn].SirenType);
                    Getdata4json_int("DeterrenceInterval", tMainVal, _deviceFloodLightPm[itmpChn].DeterrenceInterval);
                    dataTransfer_base64("DeterrenceZoneCoordinates", jsonDoc, tMainVal, _deviceFloodLightPm[itmpChn].DeterrenceZoneCoordinates,
                                        sizeof(_deviceFloodLightPm[itmpChn].DeterrenceZoneCoordinates));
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
    bool FloodLightParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("BrightTime", _deviceFloodLightPm[itmpChn].BrightTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("FloodLightMode", _deviceFloodLightPm[itmpChn].FloodLightMode, jsonDoc.GetAllocator());
            tobjVal.AddMember("FloodLightSwitch", _deviceFloodLightPm[itmpChn].FloodLightSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("StrobeFrequency", _deviceFloodLightPm[itmpChn].StrobeFrequency, jsonDoc.GetAllocator());
            AddArrMember("RegionSetting", jsonDoc, tobjVal, _deviceFloodLightPm[itmpChn].RegionSetting,
                         sizeof(_deviceFloodLightPm[itmpChn].RegionSetting) / sizeof(_deviceFloodLightPm[itmpChn].RegionSetting[0]));
            tobjVal.AddMember("Sensitivity", _deviceFloodLightPm[itmpChn].Sensitivity, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutTime", _deviceFloodLightPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordDelayTime", _deviceFloodLightPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("EmailLink", _deviceFloodLightPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("AlarmOutManager", _deviceFloodLightPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordSwitch", _deviceFloodLightPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("EnforcerLightSwitch", _deviceFloodLightPm[itmpChn].EnforcerLightSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("EnforcerBrightTime", _deviceFloodLightPm[itmpChn].EnforcerBrightTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("OnvifSensitivity", _deviceFloodLightPm[itmpChn].OnvifSensitivity, jsonDoc.GetAllocator());
            tobjVal.AddMember("SensitivityExNight", _deviceFloodLightPm[itmpChn].SensitivityExNight, jsonDoc.GetAllocator());
            tobjVal.AddMember("loudAlarmLink", _deviceFloodLightPm[itmpChn].loudAlarmLink, jsonDoc.GetAllocator());
            tobjVal.AddMember("SirenSwitch", _deviceFloodLightPm[itmpChn].SirenSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("SirenTime", _deviceFloodLightPm[itmpChn].SirenTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("ColorImageCtrl", _deviceFloodLightPm[itmpChn].ColorImageCtrl, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceSwitch", _deviceFloodLightPm[itmpChn].DeterrenceSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceZoneMode", _deviceFloodLightPm[itmpChn].DeterrenceZoneMode, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceZoneMaxRegionNum", _deviceFloodLightPm[itmpChn].DeterrenceZoneMaxRegionNum, jsonDoc.GetAllocator());
            tobjVal.AddMember("EnforcerLightSwitch", _deviceFloodLightPm[itmpChn].SirenTime, jsonDoc.GetAllocator());
            tobjVal.AddMember("EnforcerBrightTime", _deviceFloodLightPm[itmpChn].ColorImageCtrl, jsonDoc.GetAllocator());
            tobjVal.AddMember("SirenType", _deviceFloodLightPm[itmpChn].SirenType, jsonDoc.GetAllocator());
            tobjVal.AddMember("DeterrenceInterval", _deviceFloodLightPm[itmpChn].DeterrenceInterval, jsonDoc.GetAllocator());
            dataTransfer_debase64("DeterrenceZoneCoordinates", jsonDoc, tobjVal, _deviceFloodLightPm[itmpChn].DeterrenceZoneCoordinates);

            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }
    bool FloodLightParam_Data::SetDefaultParam()
    {
        for (int chn = 0; chn < MAX_CHN_NUM; chn++)
        {
            _deviceFloodLightPm[chn].BrightTime = 60;
            _deviceFloodLightPm[chn].FloodLightMode = 0;
            _deviceFloodLightPm[chn].FloodLightSwitch = SWITCH_OFF;
            _deviceFloodLightPm[chn].StrobeFrequency = 1;
            _deviceFloodLightPm[chn].Sensitivity = 4;
            _deviceFloodLightPm[chn].SensitivityExNight = 4;
            _deviceFloodLightPm[chn].AlarmOutManager = 0;
            _deviceFloodLightPm[chn].AlarmOutTime = 0;
            _deviceFloodLightPm[chn].RecordDelayTime = 0;
            _deviceFloodLightPm[chn].EmailLink = SWITCH_OFF;
            _deviceFloodLightPm[chn].loudAlarmLink = SWITCH_OFF;
            _deviceFloodLightPm[chn].RecordSwitch = SWITCH_OFF;
            _deviceFloodLightPm[chn].EnforcerLightSwitch = SWITCH_OFF;
            _deviceFloodLightPm[chn].EnforcerBrightTime = 60;
            //_deviceFloodLightPm[chn].ColorImageCtrl = SWITCH_ON;
            rs_memset_s(_deviceFloodLightPm[chn].RegionSetting, sizeof(_deviceFloodLightPm[chn].RegionSetting), 0xff, sizeof(_deviceFloodLightPm[chn].RegionSetting));

            _deviceFloodLightPm[chn].DeterrenceZoneMaxRegionNum = 3;
            _deviceFloodLightPm[chn].DeterrenceZoneMode = 0;
            _deviceFloodLightPm[chn].DeterrenceSwitch = 0;
            _deviceFloodLightPm[chn].DeterrenceInterval = 0;

            _deviceFloodLightPm[chn].DeterrenceZoneCoordinates[0][0] = 0;
            _deviceFloodLightPm[chn].DeterrenceZoneCoordinates[0][1] = 0;
            _deviceFloodLightPm[chn].DeterrenceZoneCoordinates[0][2] = 704;
            _deviceFloodLightPm[chn].DeterrenceZoneCoordinates[0][3] = 480;
            for (RS_U8 j = 1; j < 3; ++j)
            {
                _deviceFloodLightPm[chn].DeterrenceZoneCoordinates[j][0] = 0;
                _deviceFloodLightPm[chn].DeterrenceZoneCoordinates[j][1] = 0;
                _deviceFloodLightPm[chn].DeterrenceZoneCoordinates[j][2] = 0;
                _deviceFloodLightPm[chn].DeterrenceZoneCoordinates[j][3] = 0;
            }

#if defined(__PLATFORM_NT9856X__)
            _deviceFloodLightPm[chn].SirenType = 1;
#endif
        }

        return true;
    }
    bool FloodLightParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            _deviceFloodLightPm[i].BrightTime = 60;
            _deviceFloodLightPm[i].FloodLightMode = 0;
            _deviceFloodLightPm[i].FloodLightSwitch = SWITCH_OFF;
            _deviceFloodLightPm[i].StrobeFrequency = 1;
            _deviceFloodLightPm[i].Sensitivity = 4;
            _deviceFloodLightPm[i].SensitivityExNight = 4;
            _deviceFloodLightPm[i].AlarmOutManager = 0;
            _deviceFloodLightPm[i].AlarmOutTime = 0;
            _deviceFloodLightPm[i].RecordDelayTime = 0;
            _deviceFloodLightPm[i].EmailLink = SWITCH_OFF;
            _deviceFloodLightPm[i].loudAlarmLink = SWITCH_OFF;
            _deviceFloodLightPm[i].RecordSwitch = SWITCH_OFF;
            _deviceFloodLightPm[i].EnforcerLightSwitch = SWITCH_OFF;
            _deviceFloodLightPm[i].EnforcerBrightTime = 60;
            //_deviceFloodLightPm[i].ColorImageCtrl = SWITCH_ON;
            rs_memset_s(_deviceFloodLightPm[i].RegionSetting, sizeof(_deviceFloodLightPm[i].RegionSetting), 0xff, sizeof(_deviceFloodLightPm[i].RegionSetting));

            _deviceFloodLightPm[i].DeterrenceZoneMaxRegionNum = 3;
            _deviceFloodLightPm[i].DeterrenceZoneMode = 0;
            _deviceFloodLightPm[i].DeterrenceSwitch = 0;
            _deviceFloodLightPm[i].DeterrenceInterval = 0;

            _deviceFloodLightPm[i].DeterrenceZoneCoordinates[0][0] = 0;
            _deviceFloodLightPm[i].DeterrenceZoneCoordinates[0][1] = 0;
            _deviceFloodLightPm[i].DeterrenceZoneCoordinates[0][2] = 704;
            _deviceFloodLightPm[i].DeterrenceZoneCoordinates[0][3] = 480;
            for (RS_U8 j = 1; j < 3; ++j)
            {
                _deviceFloodLightPm[i].DeterrenceZoneCoordinates[j][0] = 0;
                _deviceFloodLightPm[i].DeterrenceZoneCoordinates[j][1] = 0;
                _deviceFloodLightPm[i].DeterrenceZoneCoordinates[j][2] = 0;
                _deviceFloodLightPm[i].DeterrenceZoneCoordinates[j][3] = 0;
            }
#if defined(__PLATFORM_NT9856X__)
            _deviceFloodLightPm[i].SirenType = 0;
#endif
        }

        return true;
    }
    bool FloodLightParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_S8 MaxSwitch = 0;
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_BYTE(&MaxSwitch, i);
        }
        for (int chn = 0; chn < MAX_CHN_NUM; chn++)
        {
            if (_deviceFloodLightPm[chn].BrightTime < 5 || _deviceFloodLightPm[chn].BrightTime > 180)
            {
                _deviceFloodLightPm[chn].BrightTime = 60;
                s8RetValue += -1;
            }
            if (_deviceFloodLightPm[chn].FloodLightMode >= 2)
            {
                _deviceFloodLightPm[chn].FloodLightMode = 0;
                s8RetValue += -1;
            }
            if (_deviceFloodLightPm[chn].FloodLightSwitch >= SWITCH_INVALID)
            {
                _deviceFloodLightPm[chn].FloodLightSwitch = SWITCH_ON;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].StrobeFrequency > 2)
            {
                _deviceFloodLightPm[chn].StrobeFrequency = 1;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].Sensitivity > 8 || _deviceFloodLightPm[chn].Sensitivity < 1)
            {
                _deviceFloodLightPm[chn].Sensitivity = 5;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].SensitivityExNight > 8 || _deviceFloodLightPm[chn].SensitivityExNight < 1)
            {
                _deviceFloodLightPm[chn].SensitivityExNight = 5;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].AlarmOutTime > 6)
            {
                _deviceFloodLightPm[chn].AlarmOutTime = 0;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].RecordDelayTime > 254)
            {
                _deviceFloodLightPm[chn].RecordDelayTime = 0;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].AlarmOutManager > MaxSwitch)
            {
                _deviceFloodLightPm[chn].AlarmOutManager = 0;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].EmailLink > MaxSwitch)
            {
                _deviceFloodLightPm[chn].EmailLink = 0;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].RecordSwitch > MaxSwitch)
            {
                _deviceFloodLightPm[chn].RecordSwitch = 0;
                s8RetValue += -1;
            }

            if (_deviceFloodLightPm[chn].loudAlarmLink >= SWITCH_INVALID)
            {
                _deviceFloodLightPm[chn].loudAlarmLink = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_deviceFloodLightPm[chn].SirenSwitch >= SWITCH_INVALID)
            {
                _deviceFloodLightPm[chn].loudAlarmLink = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_deviceFloodLightPm[chn].SirenType < 0 || _deviceFloodLightPm[chn].SirenType > 4)
            {
                _deviceFloodLightPm[chn].SirenType = 1;
                s8RetValue += -1;
            }
            if (_deviceFloodLightPm[chn].SirenTime > 180 || _deviceFloodLightPm[chn].SirenTime < 5)
            {
                _deviceFloodLightPm[chn].SirenTime = 10;
                s8RetValue += -1;
            }
            if (_deviceFloodLightPm[chn].ColorImageCtrl > 2)
            {
                _deviceFloodLightPm[chn].ColorImageCtrl = 1;
                s8RetValue += -1;
            }
            if (_deviceFloodLightPm[chn].DeterrenceInterval > 300 || _deviceFloodLightPm[chn].DeterrenceInterval < 0)
            {
                _deviceFloodLightPm[chn].DeterrenceInterval = 0;
                s8RetValue += -1;
            }
        }

        return true;
    }
    void FloodLightParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_deviceFloodLightPm), _deviceFloodLightPm, sizeof(_deviceFloodLightPm));
    }
    void FloodLightParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_deviceFloodLightPm[i], sizeof(_deviceFloodLightPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_deviceFloodLightPm, sizeof(_deviceFloodLightPm), param, sizeof(_deviceFloodLightPm));
        }
    }
    void *FloodLightParam_Data::GetParamStructPtr()
    {
        return (void *)_deviceFloodLightPm;
    }
    bool FloodLightParam_Data::GetParamDataIsArray() { return true; }
    void *FloodLightParam_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        FloodLightParam_t *pm = new FloodLightParam_t[MAX_CHN_NUM];
        tsz = sizeof(FloodLightParam_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _deviceFloodLightPm, tsz);

        return (void *)pm;
    }

    /*********************	FloodLightParam_Data end *****************/
#ifdef _SUPPORT_CLOUDSTORAGE_
    /*********************	NewCloudStorage_Data start *****************/
    NewCloudStorage_Data::NewCloudStorage_Data() : JsonparamBase(TYPE_NETWORK_CLOUD_NEW)
    {
        rs_memset_s(&_deviceNewCloudStoragePm, sizeof(_deviceNewCloudStoragePm), 0, sizeof(_deviceNewCloudStoragePm));
    }
    bool NewCloudStorage_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {
                    Getdata4json_charstring("Dropboxtoken", tMainVal, _deviceNewCloudStoragePm.Dropboxtoken, sizeof(_deviceNewCloudStoragePm.Dropboxtoken));
                    Getdata4json_arrstring("DriveName", jsonDoc, tMainVal, _deviceNewCloudStoragePm.DriveName,
                                           sizeof(_deviceNewCloudStoragePm.DriveName) / sizeof(_deviceNewCloudStoragePm.DriveName[0]));
                    Getdata4json_int("AlarmEnable", tMainVal, _deviceNewCloudStoragePm.AlarmEnable);
                    Getdata4json_int("CloudType", tMainVal, _deviceNewCloudStoragePm.CloudType);
                    Getdata4json_int("CloudEnable", tMainVal, _deviceNewCloudStoragePm.CloudEnable);
                    Getdata4json_int("CloudOverWrite", tMainVal, _deviceNewCloudStoragePm.CloudOverWrite);
                    Getdata4json_int("IntervalTime", tMainVal, _deviceNewCloudStoragePm.IntervalTime);
                    Getdata4json_int("VideoBKFormat", tMainVal, _deviceNewCloudStoragePm.VideoBKFormat);
                    Getdata4json_charstring("DropboxRefreshToken", tMainVal, _deviceNewCloudStoragePm.DropboxRefreshToken, sizeof(_deviceNewCloudStoragePm.DropboxRefreshToken));
                    Getdata4json_charstring("AppKey", tMainVal, _deviceNewCloudStoragePm.AppKey, sizeof(_deviceNewCloudStoragePm.AppKey));
                    Getdata4json_charstring("AppSecret", tMainVal, _deviceNewCloudStoragePm.AppSecret, sizeof(_deviceNewCloudStoragePm.AppSecret));
                    break;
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
    bool NewCloudStorage_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;

        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
        Add2stringMember("Dropboxtoken", tobjVal, jsonDoc, _deviceNewCloudStoragePm.Dropboxtoken);
        Add2arrStringMember("DriveName", tobjVal, jsonDoc, _deviceNewCloudStoragePm.DriveName, MAX_CHN_NUM);
        tobjVal.AddMember("AlarmEnable", _deviceNewCloudStoragePm.AlarmEnable, jsonDoc.GetAllocator());
        tobjVal.AddMember("CloudType", _deviceNewCloudStoragePm.CloudType, jsonDoc.GetAllocator());
        tobjVal.AddMember("CloudEnable", _deviceNewCloudStoragePm.CloudEnable, jsonDoc.GetAllocator());
        tobjVal.AddMember("CloudOverWrite", _deviceNewCloudStoragePm.CloudOverWrite, jsonDoc.GetAllocator());
        tobjVal.AddMember("IntervalTime", _deviceNewCloudStoragePm.IntervalTime, jsonDoc.GetAllocator());
        tobjVal.AddMember("VideoBKFormat", _deviceNewCloudStoragePm.VideoBKFormat, jsonDoc.GetAllocator());
        Add2stringMember("DropboxRefreshToken", tobjVal, jsonDoc, _deviceNewCloudStoragePm.DropboxRefreshToken);
        Add2stringMember("AppKey", tobjVal, jsonDoc, _deviceNewCloudStoragePm.AppKey);
        Add2stringMember("AppSecret", tobjVal, jsonDoc, _deviceNewCloudStoragePm.AppSecret);
        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }
    bool NewCloudStorage_Data::SetDefaultParam()
    {
        rs_memset_s(&_deviceNewCloudStoragePm, sizeof(_deviceNewCloudStoragePm), 0, sizeof(_deviceNewCloudStoragePm));

        ReadOnlyparam_t stReadOnlyparam{};
        IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        _deviceNewCloudStoragePm.AlarmEnable = SWITCH_OFF;
        _deviceNewCloudStoragePm.CloudEnable = SWITCH_OFF;
        _deviceNewCloudStoragePm.CloudType = SWITCH_OFF;
        _deviceNewCloudStoragePm.IntervalTime = 0;
        if (MAX_CHN_NUM < 2)
        {
            if (strlen(stReadOnlyparam.DeviceType) != 0)
            {
                rs_memcpy_s(_deviceNewCloudStoragePm.DriveName[0], sizeof(_deviceNewCloudStoragePm.DriveName[0]), stReadOnlyparam.DeviceType, sizeof(stReadOnlyparam.DeviceType));
            }
            else
            {
                rs_memcpy_s(_deviceNewCloudStoragePm.DriveName[0], sizeof(_deviceNewCloudStoragePm.DriveName[0]), "IP CAMERA", sizeof("IP CAMERA"));
            }
        }
        else
        {
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                rs_sprintf_s(_deviceNewCloudStoragePm.DriveName[ch], sizeof(_deviceNewCloudStoragePm.DriveName[ch]), "CH%d", ch + 1);
            }
        }

        rs_memset_s(_deviceNewCloudStoragePm.Dropboxtoken, sizeof(_deviceNewCloudStoragePm.Dropboxtoken), 0, sizeof(_deviceNewCloudStoragePm.Dropboxtoken));

        return true;
    }

    bool NewCloudStorage_Data::ValidateParam()
    {
        RS_S8 recval = 0;
        if (_deviceNewCloudStoragePm.CloudEnable > SWITCH_INVALID)
        {
            _deviceNewCloudStoragePm.CloudEnable = SWITCH_OFF;
            recval += -1;
        }
        if (strlen(_deviceNewCloudStoragePm.Dropboxtoken) >= sizeof(_deviceNewCloudStoragePm.Dropboxtoken))
        {
            memset(_deviceNewCloudStoragePm.Dropboxtoken, 0, sizeof(_deviceNewCloudStoragePm.Dropboxtoken));
            recval += -1;
        }
        if (strlen(_deviceNewCloudStoragePm.DriveName[0]) >= sizeof(_deviceNewCloudStoragePm.DriveName[0]))
        {
            memset(_deviceNewCloudStoragePm.DriveName[0], 0, sizeof(_deviceNewCloudStoragePm.DriveName[0]));
            recval += -1;
        }
        if (_deviceNewCloudStoragePm.CloudType > 1)
        {
            _deviceNewCloudStoragePm.CloudType = 0;
            recval += -1;
        }
        if (_deviceNewCloudStoragePm.AlarmEnable > SWITCH_INVALID)
        {
            _deviceNewCloudStoragePm.AlarmEnable = SWITCH_OFF;
            recval += -1;
        }

        return true;
    }
    void NewCloudStorage_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_deviceNewCloudStoragePm), &_deviceNewCloudStoragePm, sizeof(_deviceNewCloudStoragePm));
    }

    void NewCloudStorage_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_deviceNewCloudStoragePm, sizeof(_deviceNewCloudStoragePm), param, sizeof(_deviceNewCloudStoragePm));
    }

    void *NewCloudStorage_Data::GetParamStructPtr()
    {
        return (void *)&_deviceNewCloudStoragePm;
    }
#endif
    /*********************	NewCloudStorage_Data end *****************/

    /*********************	UrmetHttpParam_Data start *****************/
#ifdef _SUPPORT_URMETHTTP_
    UrmetHttpParam_Data::UrmetHttpParam_Data() : JsonparamBase(TYPE_NETWORK_URMETHTTP)
    {
        rs_memset_s(&_deviceUrmetHttpPm, sizeof(_deviceUrmetHttpPm), 0, sizeof(_deviceUrmetHttpPm));
    }

    bool UrmetHttpParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {

                    Getdata4json_int("UrmetNotificationSwitch", tMainVal, _deviceUrmetHttpPm.UrmetNotificationSwitch);
                    Getdata4json_int("CurAlarmType", tMainVal, _deviceUrmetHttpPm.CurAlarmType);
                    Getdata4json_int("UrmetAlarmBitEnable", tMainVal, _deviceUrmetHttpPm.UrmetAlarmBitEnable);
                    Getdata4json_charstring("UrmetName", tMainVal, _deviceUrmetHttpPm.UrmetName, sizeof(_deviceUrmetHttpPm.UrmetName));
                    Getdata4json_charstring("UrmetURL", tMainVal, _deviceUrmetHttpPm.UrmetURL, sizeof(_deviceUrmetHttpPm.UrmetURL));
                    Getdata4json_charstring("UserName", tMainVal, _deviceUrmetHttpPm.UserName, sizeof(_deviceUrmetHttpPm.UserName));
                    Getdata4json_charstring("Password", tMainVal, _deviceUrmetHttpPm.Password, sizeof(_deviceUrmetHttpPm.Password));
                    Getdata4json_UrmetHttp("UrmetNotificationAlarmInfo", jsonDoc, tMainVal, _deviceUrmetHttpPm.UrmetNotificationAlarmInfo,
                                           sizeof(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo) / sizeof(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[0]));
                    break;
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

    bool UrmetHttpParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;

        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());

        tobjVal.AddMember("UrmetNotificationSwitch", _deviceUrmetHttpPm.UrmetNotificationSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("CurAlarmType", _deviceUrmetHttpPm.CurAlarmType, jsonDoc.GetAllocator());
        tobjVal.AddMember("UrmetAlarmBitEnable", _deviceUrmetHttpPm.UrmetAlarmBitEnable, jsonDoc.GetAllocator());
        Add2stringMember("UrmetName", tobjVal, jsonDoc, _deviceUrmetHttpPm.UrmetName);
        Add2stringMember("UrmetURL", tobjVal, jsonDoc, _deviceUrmetHttpPm.UrmetURL);
        Add2stringMember("UserName", tobjVal, jsonDoc, _deviceUrmetHttpPm.UserName);
        Add2stringMember("Password", tobjVal, jsonDoc, _deviceUrmetHttpPm.Password);
        Add2UrmetHttpMember("UrmetNotificationAlarmInfo", jsonDoc, tobjVal, _deviceUrmetHttpPm.UrmetNotificationAlarmInfo,
                            sizeof(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo) / sizeof(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[0]));

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }

    bool UrmetHttpParam_Data::SetDefaultParam()
    {
        _deviceUrmetHttpPm.UrmetNotificationSwitch = SWITCH_OFF;
        _deviceUrmetHttpPm.UrmetAlarmBitEnable = 0x1ff;
        rs_strcpy_s(_deviceUrmetHttpPm.UrmetName, sizeof(_deviceUrmetHttpPm.UrmetName), "push_notification");
        rs_strcpy_s(_deviceUrmetHttpPm.UrmetURL, sizeof(_deviceUrmetHttpPm.UrmetURL), "http://www.cloud.urmet.com/tool/webapi/public/pn_raise_event/");
        rs_strcpy_s(_deviceUrmetHttpPm.UserName, sizeof(_deviceUrmetHttpPm.UserName), "urmet");
        rs_strcpy_s(_deviceUrmetHttpPm.Password, sizeof(_deviceUrmetHttpPm.Password), "urmet");
        for (RS_U8 i = 0; i < 9; i++)
        {
            _deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].AlarmType = i;
            _deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].PostAlarmTime = 30;
            _deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].IntervalTime = 30;
            rs_strcpy_s(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].MessageInfo, sizeof(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].MessageInfo), "uid=B28XH1PYCW25TN9WGAWJ;event_type=1;event_time=0");
        }
        return true;
    }

    bool UrmetHttpParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        RS_S32 i = 0;

        if (_deviceUrmetHttpPm.UrmetNotificationSwitch >= SWITCH_INVALID)
        {
            _deviceUrmetHttpPm.UrmetNotificationSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        if (_deviceUrmetHttpPm.UrmetAlarmBitEnable >= 0xFFFFFFFF)
        {
            _deviceUrmetHttpPm.UrmetAlarmBitEnable = 0;
            s8RetValue += -1;
        }
        if (strlen(_deviceUrmetHttpPm.UrmetName) >= sizeof(_deviceUrmetHttpPm.UrmetName))
        {
            memset(_deviceUrmetHttpPm.UrmetName, 0, sizeof(_deviceUrmetHttpPm.UrmetName));
            s8RetValue += -1;
        }
        if (strlen(_deviceUrmetHttpPm.UrmetURL) >= sizeof(_deviceUrmetHttpPm.UrmetURL))
        {
            memset(_deviceUrmetHttpPm.UrmetURL, 0, sizeof(_deviceUrmetHttpPm.UrmetURL));
            s8RetValue += -1;
        }
        if (strlen(_deviceUrmetHttpPm.UserName) >= sizeof(_deviceUrmetHttpPm.UserName))
        {
            memset(_deviceUrmetHttpPm.UserName, 0, sizeof(_deviceUrmetHttpPm.UserName));
            s8RetValue += -1;
        }
        if (strlen(_deviceUrmetHttpPm.Password) >= sizeof(_deviceUrmetHttpPm.Password))
        {
            memset(_deviceUrmetHttpPm.Password, 0, sizeof(_deviceUrmetHttpPm.Password));
            s8RetValue += -1;
        }

        for (i = 0; i < 9; i++)
        {
            if (_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].AlarmType > 0xFF)
            {
                _deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].AlarmType = 0;
                s8RetValue += -1;
            }
            if (_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].PostAlarmTime > 200 || _deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].PostAlarmTime == 0)
            {
                _deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].PostAlarmTime = 30;
                s8RetValue += -1;
            }
            if (_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].IntervalTime > 200 || _deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].IntervalTime == 0)
            {
                _deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].IntervalTime = 30;
                s8RetValue += -1;
            }
            if (strlen(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].MessageInfo) >= sizeof(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].MessageInfo))
            {
                memset(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].MessageInfo, 0, sizeof(_deviceUrmetHttpPm.UrmetNotificationAlarmInfo[i].MessageInfo));
                s8RetValue += -1;
            }
        }

        return true;
    }

    void UrmetHttpParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_deviceUrmetHttpPm), &_deviceUrmetHttpPm, sizeof(_deviceUrmetHttpPm));
    }

    void UrmetHttpParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_deviceUrmetHttpPm, sizeof(_deviceUrmetHttpPm), param, sizeof(_deviceUrmetHttpPm));
    }

    void *UrmetHttpParam_Data::GetParamStructPtr()
    {
        return (void *)&_deviceUrmetHttpPm;
    }

    bool UrmetHttpParam_Data::Add2UrmetHttpMember(const std::string &fName, hl::json::document &jsonDoc, hl::json::Value &jVal,
                                                  UrmetNotificationParam_t *param, int num)
    {
        if (!param)
        {
            DEBUG("<%s>[%d] error data", __func__, __LINE__);
            return false;
        }
        hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
        hl::json::Value tarrVal(hl::json::kArrayType);
        for (int i = 0; i < num; i++)
        {
            hl::json::Value tobjpos(hl::json::kObjectType);

            tobjpos.AddMember("AlarmType", param[i].AlarmType, jsonDoc.GetAllocator());
            tobjpos.AddMember("PostAlarmTime", param[i].PostAlarmTime, jsonDoc.GetAllocator());
            tobjpos.AddMember("IntervalTime", param[i].IntervalTime, jsonDoc.GetAllocator());
            tobjpos.AddMember("AlarmEnable", param[i].AlarmEnable, jsonDoc.GetAllocator());
            Add2stringMember("MessageInfo", tobjpos, jsonDoc, param[i].MessageInfo);
            tarrVal.PushBack(tobjpos, jsonDoc.GetAllocator());
        }
        jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());

        return true;
    }

    bool UrmetHttpParam_Data::Getdata4json_UrmetHttp(const std::string &fName, hl::json::document &jsonDoc, hl::json::Value &jVal,
                                                     UrmetNotificationParam_t *param, int num)
    {
        auto valIt = jVal.FindMember(fName);
        if (valIt != jVal.MemberEnd() && valIt->value.IsArray())
        {
            hl::json::Value arrMember(hl::json::kArrayType);
            arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
            int tmp_len = arrMember.Size() > num ? num : arrMember.Size();
            for (RS_U32 i = 0; i < tmp_len; i++)
            {
                if (arrMember[i].HasMember("AlarmType"))
                {
                    param[i].AlarmType = arrMember[i]["AlarmType"].GetInt();
                }
                if (arrMember[i].HasMember("PostAlarmTime"))
                {
                    param[i].PostAlarmTime = arrMember[i]["PostAlarmTime"].GetInt();
                }
                if (arrMember[i].HasMember("IntervalTime"))
                {
                    param[i].IntervalTime = arrMember[i]["IntervalTime"].GetInt();
                }
                if (arrMember[i].HasMember("AlarmEnable"))
                {
                    param[i].AlarmEnable = arrMember[i]["AlarmEnable"].GetInt();
                }
                if (arrMember[i].HasMember("MessageInfo"))
                {
                    std::string tmp = arrMember[i]["MessageInfo"].GetString();
                    rs_memcpy_s(param[i].MessageInfo, sizeof(param[i].MessageInfo), tmp.c_str(), tmp.length());
                }
            }
        }
        return true;
    }
#endif
/*********************	UrmetHttpParam_Data end *****************/

/*********************	NASDeviceInfo_Data start *****************/
#ifdef _SUPPORT_NETHDD_
    NASDeviceInfo_Data::NASDeviceInfo_Data() : JsonparamBase(TYPE_NAS_DEVICE)
    {
        rs_memset_s(&_deviceNASDevicePm, sizeof(_deviceNASDevicePm), 0, sizeof(_deviceNASDevicePm));
    }

    bool NASDeviceInfo_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {
                    Getdata4json_NetHddInfo("NetHddInfo", jsonDoc, tMainVal, _deviceNASDevicePm.NetHddInfo,
                                            sizeof(_deviceNASDevicePm.NetHddInfo) / sizeof(_deviceNASDevicePm.NetHddInfo[0]));

                    break;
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

    bool NASDeviceInfo_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;

        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
        Add2NetHddInfoMember("NetHddInfo", jsonDoc, tobjVal, _deviceNASDevicePm.NetHddInfo,
                             sizeof(_deviceNASDevicePm.NetHddInfo) / sizeof(_deviceNASDevicePm.NetHddInfo[0]));

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }

    bool NASDeviceInfo_Data::SetDefaultParam()
    {
        rs_memset_s(&_deviceNASDevicePm, sizeof(_deviceNASDevicePm), 0, sizeof(_deviceNASDevicePm));
        return true;
    }

    bool NASDeviceInfo_Data::ValidateParam()
    {
        return true;
    }

    void NASDeviceInfo_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_deviceNASDevicePm), &_deviceNASDevicePm, sizeof(_deviceNASDevicePm));
    }

    void NASDeviceInfo_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_deviceNASDevicePm, sizeof(_deviceNASDevicePm), param, sizeof(_deviceNASDevicePm));
    }

    void *NASDeviceInfo_Data::GetParamStructPtr()
    {
        return (void *)&_deviceNASDevicePm;
    }

    bool NASDeviceInfo_Data::Add2NetHddInfoMember(const std::string &fName, hl::json::document &jsonDoc, hl::json::Value &jVal,
                                                  NetworkHddInfo_t *pnet, int num)
    {
        if (!pnet)
        {
            DEBUG("<%s>[%d] error data", __func__, __LINE__);
            return false;
        }
        hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
        hl::json::Value tarrVal(hl::json::kArrayType);
        for (int i = 0; i < num; i++)
        {
            hl::json::Value tobj(hl::json::kObjectType);

            tobj.AddMember("Enable", pnet[i].Enable, jsonDoc.GetAllocator());
            tobj.AddMember("MountType", pnet[i].MountType, jsonDoc.GetAllocator());
            Add2stringMember("UserName", tobj, jsonDoc, pnet[i].UserName);
            Add2stringMember("Password", tobj, jsonDoc, pnet[i].Password);
            Add2stringMember("MountIP", tobj, jsonDoc, pnet[i].MountIP);
            Add2stringMember("MountDir", tobj, jsonDoc, pnet[i].MountDir);
            tobj.AddMember("MountSize", pnet[i].MountSize, jsonDoc.GetAllocator());

            tarrVal.PushBack(tobj, jsonDoc.GetAllocator());
        }
        jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());

        return true;
    }

    bool NASDeviceInfo_Data::Getdata4json_NetHddInfo(const std::string &fName, hl::json::document &jsonDoc, hl::json::Value &jVal,
                                                     NetworkHddInfo_t *pnet, int num)
    {
        auto valIt = jVal.FindMember(fName);
        if (valIt != jVal.MemberEnd() && valIt->value.IsArray())
        {
            hl::json::Value arrMember(hl::json::kArrayType);
            arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
            int tmp_len = arrMember.Size() > num ? num : arrMember.Size();
            for (RS_U32 i = 0; i < tmp_len; i++)
            {
                if (arrMember[i].HasMember("Enable"))
                {
                    pnet[i].Enable = arrMember[i]["Enable"].GetInt();
                }
                if (arrMember[i].HasMember("MountType"))
                {
                    pnet[i].MountType = arrMember[i]["MountType"].GetInt();
                }
                if (arrMember[i].HasMember("UserName"))
                {
                    std::string tmp = arrMember[i]["UserName"].GetString();
                    rs_memcpy_s(pnet[i].UserName, sizeof(pnet[i].UserName), tmp.c_str(), tmp.length());
                }
                if (arrMember[i].HasMember("Password"))
                {
                    std::string tmp = arrMember[i]["Password"].GetString();
                    rs_memcpy_s(pnet[i].Password, sizeof(pnet[i].Password), tmp.c_str(), tmp.length());
                }
                if (arrMember[i].HasMember("MountIP"))
                {
                    std::string tmp = arrMember[i]["MountIP"].GetString();
                    rs_memcpy_s(pnet[i].MountIP, sizeof(pnet[i].MountIP), tmp.c_str(), tmp.length());
                }
                if (arrMember[i].HasMember("MountDir"))
                {
                    std::string tmp = arrMember[i]["MountDir"].GetString();
                    rs_memcpy_s(pnet[i].MountDir, sizeof(pnet[i].MountDir), tmp.c_str(), tmp.length());
                }
                if (arrMember[i].HasMember("MountSize"))
                {
                    pnet[i].MountSize = arrMember[i]["MountSize"].GetInt();
                }
            }
        }
        return true;
    }
#endif
    /*********************	NASDeviceInfo_Data end *****************/

#ifdef __RS_DOME__
    /*********************	PtzScheduleSet_Data start *****************/
    PtzScheduleSet_Data::PtzScheduleSet_Data() : JsonparamBase(TYPE_PTZ_SCHEDULE_SET)
    {
        rs_memset_s(&_devicePtzSchedulePm, sizeof(_devicePtzSchedulePm), 0, sizeof(_devicePtzSchedulePm));
    }
    bool PtzScheduleSet_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {

                    Getdata4json_int("Recovertime", tMainVal, _devicePtzSchedulePm.Recovertime);
                    Getdata4json_int("CruiseSwhich", tMainVal, _devicePtzSchedulePm.CruiseSwhich);
                    Getdata4json_int("RecoverPtzFlag", tMainVal, _devicePtzSchedulePm.RecoverPtzFlag);
                    Getdata4json_int("TourRecoverflag", tMainVal, _devicePtzSchedulePm.TourRecoverflag);
                    Getdata4json_int("ScheduleTourWayFlag", tMainVal, _devicePtzSchedulePm.ScheduleTourWayFlag);
                    Getdata4json_arr("Interval_time", jsonDoc, tMainVal, _devicePtzSchedulePm.Interval_time,
                                     sizeof(_devicePtzSchedulePm.Interval_time) / sizeof(_devicePtzSchedulePm.Interval_time[0]));
                    Getdata4json_PtzScheduleTasks("PtzScheduleTasks", jsonDoc, tMainVal, _devicePtzSchedulePm.PtzScheduleTasks, 7, 48);

                    break;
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
    bool PtzScheduleSet_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;

        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());

        tobjVal.AddMember("Recovertime", _devicePtzSchedulePm.Recovertime, jsonDoc.GetAllocator());
        tobjVal.AddMember("CruiseSwhich", _devicePtzSchedulePm.CruiseSwhich, jsonDoc.GetAllocator());
        tobjVal.AddMember("RecoverPtzFlag", _devicePtzSchedulePm.RecoverPtzFlag, jsonDoc.GetAllocator());
        tobjVal.AddMember("TourRecoverflag", _devicePtzSchedulePm.TourRecoverflag, jsonDoc.GetAllocator());
        tobjVal.AddMember("ScheduleTourWayFlag", _devicePtzSchedulePm.ScheduleTourWayFlag, jsonDoc.GetAllocator());
        AddArrMember("Interval_time", jsonDoc, tobjVal, _devicePtzSchedulePm.Interval_time,
                     sizeof(_devicePtzSchedulePm.Interval_time) / sizeof(_devicePtzSchedulePm.Interval_time[0]));
        Add2PtzScheduleTasksMember("PtzScheduleTasks", jsonDoc, tobjVal, _devicePtzSchedulePm.PtzScheduleTasks, 7, 48);

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }

    bool PtzScheduleSet_Data::Getdata4json_PtzScheduleTasks(const std::string &fName, hl::json::document &jsonDoc, hl::json::Value &jVal,
                                                            PtzScheduleTasks_t (*pTasks)[48], int x, int y)
    {
        auto valIt = jVal.FindMember(fName);
        if (valIt != jVal.MemberEnd() && valIt->value.IsArray())
        {
            hl::json::Value arrMember(hl::json::kArrayType);
            arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
            int tmp_x = arrMember.Size() > x ? x : arrMember.Size();
            for (RS_U32 i = 0; i < tmp_x; i++)
            {
                hl::json::Value arrMemberSub(hl::json::kArrayType);
                arrMemberSub.CopyFrom(arrMember[i], jsonDoc.GetAllocator());
                int tmp_y = arrMemberSub.Size() > y ? y : arrMemberSub.Size();
                for (int j = 0; j < tmp_y; j++)
                {
                    if (arrMemberSub[j].HasMember("PtzScheduledTasksName"))
                    {
                        pTasks[i][j].PtzScheduledTasksName = arrMemberSub[j]["PtzScheduledTasksName"].GetInt();
                    }
                    if (arrMemberSub[j].HasMember("PtzScheduledTasksNum"))
                    {
                        pTasks[i][j].PtzScheduledTasksNum = arrMemberSub[j]["PtzScheduledTasksNum"].GetInt();
                    }
                }
            }
        }
        return true;
    }

    bool PtzScheduleSet_Data::Add2PtzScheduleTasksMember(const std::string &fName, hl::json::document &jsonDoc, hl::json::Value &jVal,
                                                         PtzScheduleTasks_t (*pTasks)[48], int x, int y)
    {
        if (!pTasks)
        {
            DEBUG("<%s>[%d] error data", __func__, __LINE__);
            return false;
        }
        hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
        hl::json::Value tarrVal(hl::json::kArrayType);
        for (int i = 0; i < x; i++)
        {
            hl::json::Value tobjpos(hl::json::kArrayType);
            for (int j = 0; j < y; j++)
            {
                hl::json::Value tobjpossub(hl::json::kObjectType);
                tobjpossub.AddMember("PtzScheduledTasksName", pTasks[i][j].PtzScheduledTasksName, jsonDoc.GetAllocator());
                tobjpossub.AddMember("PtzScheduledTasksNum", pTasks[i][j].PtzScheduledTasksNum, jsonDoc.GetAllocator());
                tobjpos.PushBack(tobjpossub, jsonDoc.GetAllocator());
            }
            tarrVal.PushBack(tobjpos, jsonDoc.GetAllocator());
        }
        jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());

        return true;
    }
    bool PtzScheduleSet_Data::SetDefaultParam()
    {
        _devicePtzSchedulePm.CruiseSwhich = SWITCH_OFF;
        _devicePtzSchedulePm.Recovertime = 5;
        _devicePtzSchedulePm.RecoverPtzFlag = 0;
        _devicePtzSchedulePm.TourRecoverflag = 0;
        for (int i = 0; i != 7; i++)
        {
            for (int j = 0; j < 48; j++)
            {
                _devicePtzSchedulePm.PtzScheduleTasks[i][j].PtzScheduledTasksName = 0;
                _devicePtzSchedulePm.PtzScheduleTasks[i][j].PtzScheduledTasksNum = 0;
            }
        }
        return true;
    }
    bool PtzScheduleSet_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;

        if (_devicePtzSchedulePm.CruiseSwhich >= SWITCH_INVALID)
        {
            _devicePtzSchedulePm.CruiseSwhich = SWITCH_OFF;
            s8RetValue += -1;
        }
        if (_devicePtzSchedulePm.Recovertime > 720)
        {
            _devicePtzSchedulePm.Recovertime = 0;
            s8RetValue += -1;
        }
        return true;
    }

    void PtzScheduleSet_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_devicePtzSchedulePm), &_devicePtzSchedulePm, sizeof(_devicePtzSchedulePm));
    }

    void PtzScheduleSet_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_devicePtzSchedulePm, sizeof(_devicePtzSchedulePm), param, sizeof(_devicePtzSchedulePm));
    }

    void *PtzScheduleSet_Data::GetParamStructPtr()
    {
        return (void *)&_devicePtzSchedulePm;
    }

    /*********************	PtzScheduleSet_Data end *****************/

    /*********************	PTZ_INFO_Data start *****************/
    PTZ_INFO_Data::PTZ_INFO_Data() : JsonparamBase(TYPE_HK_PTZ_INFO)
    {
        rs_memset_s(&_devicePtzinfoPm, sizeof(_devicePtzinfoPm), 0, sizeof(_devicePtzinfoPm));
    }

    bool PTZ_INFO_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {
                    Getdata4json_int("currentCruiseMode", tMainVal, _devicePtzinfoPm.currentCruiseMode);
                    Getdata4json_int("panBeltTimes", tMainVal, _devicePtzinfoPm.panBeltTimes);
                    Getdata4json_int("tiltBeltTimes", tMainVal, _devicePtzinfoPm.tiltBeltTimes);
                    Getdata4json_int("flagWatchBreak", tMainVal, _devicePtzinfoPm.flagWatchBreak);
                    Getdata4json_int("scheduleTasksBreakWatchFlag", tMainVal, _devicePtzinfoPm.scheduleTasksBreakWatchFlag);
                    Getdata4json_int("isUsed", tMainVal, _devicePtzinfoPm.isUsed);
                    Getdata4json_int("lineScanDigitalZoomPos", tMainVal, _devicePtzinfoPm.lineScanDigitalZoomPos);
                    Getdata4json_int("ptzLinkageCruiseOpenStatus", tMainVal, _devicePtzinfoPm.ptzLinkageCruiseOpenStatus);
                    Getdata4json_PTZPOINT("preset_point", jsonDoc, tMainVal, _devicePtzinfoPm.preset_point,
                                          sizeof(_devicePtzinfoPm.preset_point) / sizeof(_devicePtzinfoPm.preset_point[0]));

                    break;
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

    bool PTZ_INFO_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;

        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());

        tobjVal.AddMember("currentCruiseMode", _devicePtzinfoPm.currentCruiseMode, jsonDoc.GetAllocator());
        tobjVal.AddMember("panBeltTimes", _devicePtzinfoPm.panBeltTimes, jsonDoc.GetAllocator());
        tobjVal.AddMember("tiltBeltTimes", _devicePtzinfoPm.tiltBeltTimes, jsonDoc.GetAllocator());
        tobjVal.AddMember("flagWatchBreak", _devicePtzinfoPm.flagWatchBreak, jsonDoc.GetAllocator());
        tobjVal.AddMember("scheduleTasksBreakWatchFlag", _devicePtzinfoPm.scheduleTasksBreakWatchFlag, jsonDoc.GetAllocator());
        tobjVal.AddMember("isUsed", _devicePtzinfoPm.isUsed, jsonDoc.GetAllocator());
        tobjVal.AddMember("lineScanDigitalZoomPos", _devicePtzinfoPm.lineScanDigitalZoomPos, jsonDoc.GetAllocator());
        tobjVal.AddMember("ptzLinkageCruiseOpenStatus", _devicePtzinfoPm.ptzLinkageCruiseOpenStatus, jsonDoc.GetAllocator());
        Add2PTZpointMember("preset_point", jsonDoc, tobjVal, _devicePtzinfoPm.preset_point,
                           sizeof(_devicePtzinfoPm.preset_point) / sizeof(_devicePtzinfoPm.preset_point[0]));

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }

    bool PTZ_INFO_Data::SetDefaultParam()
    {
        
        for (int i = 0; i < 256; ++i)
        {
            _devicePtzinfoPm.preset_point[i].time_interval = 0;
            _devicePtzinfoPm.preset_point[i].PresetBusy = 0;
            rs_memset_s(_devicePtzinfoPm.preset_point[i].name, sizeof(_devicePtzinfoPm.preset_point[i].name), 0, sizeof(_devicePtzinfoPm.preset_point[i].name));
            rs_memset_s(_devicePtzinfoPm.preset_point[i].token, sizeof(_devicePtzinfoPm.preset_point[i].token), 0, sizeof(_devicePtzinfoPm.preset_point[i].token));
            rs_sprintf_s(_devicePtzinfoPm.preset_point[i].token, sizeof(_devicePtzinfoPm.preset_point[i].token), "%d", i + 1);
            _devicePtzinfoPm.preset_point[i].panPos = 0;
            _devicePtzinfoPm.preset_point[i].tiltPos = 0;
            _devicePtzinfoPm.preset_point[i].zoomPos = 0;
            _devicePtzinfoPm.preset_point[i].focusPos = 0;
            _devicePtzinfoPm.preset_point[i].digitalZoomPos = 0;
        }
        _devicePtzinfoPm.currentCruiseMode = PTZ_NO_CRUISE;
        _devicePtzinfoPm.flagWatchBreak = 0;
        _devicePtzinfoPm.scheduleTasksBreakWatchFlag = 0;
        _devicePtzinfoPm.lineScanDigitalZoomPos = 0;
        _devicePtzinfoPm.ptzLinkageCruiseOpenStatus = 0;
        return true;
    }

    bool PTZ_INFO_Data::ValidateParam()
    {
        return true;
    }

    void PTZ_INFO_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_devicePtzinfoPm), &_devicePtzinfoPm, sizeof(_devicePtzinfoPm));
    }

    void PTZ_INFO_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_devicePtzinfoPm, sizeof(_devicePtzinfoPm), param, sizeof(_devicePtzinfoPm));
    }

    void *PTZ_INFO_Data::GetParamStructPtr()
    {
        return (void *)&_devicePtzinfoPm;
    }

    bool PTZ_INFO_Data::Getdata4json_PTZPOINT(const std::string &fName, hl::json::document &jsonDoc, hl::json::Value &jVal,
                                              PTZ_POINT_T *ppoint, int num)
    {
        auto valIt = jVal.FindMember(fName);
        if (valIt != jVal.MemberEnd() && valIt->value.IsArray())
        {
            hl::json::Value arrMember(hl::json::kArrayType);
            arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
            int tmp_len = arrMember.Size() > num ? num : arrMember.Size();
            for (RS_U32 i = 0; i < tmp_len; i++)
            {
                if (arrMember[i].HasMember("name"))
                {
                    std::string tmp = arrMember[i]["name"].GetString();
                    rs_memcpy_s(ppoint[i].name, sizeof(ppoint[i].name), tmp.c_str(), tmp.length());
                }
                if (arrMember[i].HasMember("token"))
                {
                    std::string tmp = arrMember[i]["token"].GetString();
                    rs_memcpy_s(ppoint[i].token, sizeof(ppoint[i].token), tmp.c_str(), tmp.length());
                }
                if (arrMember[i].HasMember("panPos"))
                {
                    ppoint[i].panPos = arrMember[i]["panPos"].GetInt();
                }
                if (arrMember[i].HasMember("tiltPos"))
                {
                    ppoint[i].tiltPos = arrMember[i]["tiltPos"].GetInt();
                }
                if (arrMember[i].HasMember("PresetBusy"))
                {
                    ppoint[i].PresetBusy = arrMember[i]["PresetBusy"].GetInt();
                }
                if (arrMember[i].HasMember("time_interval"))
                {
                    ppoint[i].time_interval = arrMember[i]["time_interval"].GetInt();
                }
                if (arrMember[i].HasMember("zoomPos"))
                {
                    ppoint[i].zoomPos = arrMember[i]["zoomPos"].GetInt();
                }
                if (arrMember[i].HasMember("focusPos"))
                {
                    ppoint[i].focusPos = arrMember[i]["focusPos"].GetInt();
                }
                if (arrMember[i].HasMember("digitalZoomPos"))
                {
                    ppoint[i].digitalZoomPos = arrMember[i]["digitalZoomPos"].GetInt();
                }
            }
        }
        return true;
    }

    bool PTZ_INFO_Data::Add2PTZpointMember(const std::string &fName, hl::json::document &jsonDoc, hl::json::Value &jVal,
                                           PTZ_POINT_T *ppoint, int num)
    {
        if (!ppoint)
        {
            DEBUG("<%s>[%d] error data", __func__, __LINE__);
            return false;
        }
        hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
        hl::json::Value tarrVal(hl::json::kArrayType);
        for (int i = 0; i < num; i++)
        {
            hl::json::Value tobj(hl::json::kObjectType);

            Add2stringMember("name", tobj, jsonDoc, ppoint[i].name);
            Add2stringMember("token", tobj, jsonDoc, ppoint[i].token);
            tobj.AddMember("panPos", ppoint[i].panPos, jsonDoc.GetAllocator());
            tobj.AddMember("tiltPos", ppoint[i].tiltPos, jsonDoc.GetAllocator());
            tobj.AddMember("PresetBusy", ppoint[i].PresetBusy, jsonDoc.GetAllocator());
            tobj.AddMember("time_interval", ppoint[i].time_interval, jsonDoc.GetAllocator());
            tobj.AddMember("zoomPos", ppoint[i].zoomPos, jsonDoc.GetAllocator());
            tobj.AddMember("focusPos", ppoint[i].focusPos, jsonDoc.GetAllocator());
            tobj.AddMember("digitalZoomPos", ppoint[i].digitalZoomPos, jsonDoc.GetAllocator());

            tarrVal.PushBack(tobj, jsonDoc.GetAllocator());
        }
        jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());

        return true;
    }

/*********************	PTZ_INFO_Data end *****************/
#endif

    /*********************	CustomRecordParm_Data start *****************/
    CustomRecordParm_Data::CustomRecordParm_Data() : JsonparamBase(TYPE_CUSTOM_RECORD)
    {
        rs_memset_s(&_deviceCustomRecordPm, sizeof(_deviceCustomRecordPm), 0, sizeof(_deviceCustomRecordPm));
    }

    bool CustomRecordParm_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {
                    Getdata4json_int("LinkAlarmid", tMainVal, _deviceCustomRecordPm.LinkAlarmid);
                    Getdata4json_int("CurMaxConfigAudioid", tMainVal, _deviceCustomRecordPm.CurMaxConfigAudioid);
                    Getdata4json_int("MaxConfigAudioNum", tMainVal, _deviceCustomRecordPm.MaxConfigAudioNum);
                    Getdata4json_int("MaxSolidAudioNum", tMainVal, _deviceCustomRecordPm.MaxSolidAudioNum);
                    Getdata4json_arr("AudioListIndex", jsonDoc, tMainVal, _deviceCustomRecordPm.AudioListIndex,
                                     sizeof(_deviceCustomRecordPm.AudioListIndex) / sizeof(_deviceCustomRecordPm.AudioListIndex[0]));
                    Getdata4json_arrstring("AudioName", jsonDoc, tMainVal, _deviceCustomRecordPm.AudioName,
                                           sizeof(_deviceCustomRecordPm.AudioName) / sizeof(_deviceCustomRecordPm.AudioName[0]));
                    Getdata4json_arr("Playlist", jsonDoc, tMainVal, _deviceCustomRecordPm.Playlist,
                                     sizeof(_deviceCustomRecordPm.Playlist) / sizeof(_deviceCustomRecordPm.Playlist[0]));

                    break;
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

    bool CustomRecordParm_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;

        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
        tobjVal.AddMember("LinkAlarmid", _deviceCustomRecordPm.LinkAlarmid, jsonDoc.GetAllocator());
        tobjVal.AddMember("CurMaxConfigAudioid", _deviceCustomRecordPm.CurMaxConfigAudioid, jsonDoc.GetAllocator());
        tobjVal.AddMember("MaxConfigAudioNum", _deviceCustomRecordPm.MaxConfigAudioNum, jsonDoc.GetAllocator());
        tobjVal.AddMember("MaxSolidAudioNum", _deviceCustomRecordPm.MaxSolidAudioNum, jsonDoc.GetAllocator());
        AddArrMember("AudioListIndex", jsonDoc, tobjVal, _deviceCustomRecordPm.AudioListIndex,
                     sizeof(_deviceCustomRecordPm.AudioListIndex) / sizeof(_deviceCustomRecordPm.AudioListIndex[0]));
        Add2arrStringMember("AudioName", tobjVal, jsonDoc, _deviceCustomRecordPm.AudioName,
                            sizeof(_deviceCustomRecordPm.AudioName) / sizeof(_deviceCustomRecordPm.AudioName[0]));
        AddArrMember("Playlist", jsonDoc, tobjVal, _deviceCustomRecordPm.Playlist,
                     sizeof(_deviceCustomRecordPm.Playlist) / sizeof(_deviceCustomRecordPm.Playlist[0]));

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }

    bool CustomRecordParm_Data::SetDefaultParam()
    {
        rs_memset_s(&_deviceCustomRecordPm, sizeof(_deviceCustomRecordPm), 0, sizeof(_deviceCustomRecordPm));
        _deviceCustomRecordPm.LinkAlarmid = 1;
        _deviceCustomRecordPm.CurMaxConfigAudioid = 0;
        _deviceCustomRecordPm.MaxConfigAudioNum = 2; // config max id
        _deviceCustomRecordPm.MaxSolidAudioNum = 0;  // config max id
        return true;
    }

    bool CustomRecordParm_Data::ValidateParam()
    {
        return true;
    }

    void CustomRecordParm_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_deviceCustomRecordPm), &_deviceCustomRecordPm, sizeof(_deviceCustomRecordPm));
    }

    void CustomRecordParm_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_deviceCustomRecordPm, sizeof(_deviceCustomRecordPm), param, sizeof(_deviceCustomRecordPm));
    }

    void *CustomRecordParm_Data::GetParamStructPtr()
    {
        return (void *)&_deviceCustomRecordPm;
    }

    /*********************	CustomRecordParm_Data end *****************/

    /*********************MobilePush_Data start*********************/
    MobilePush_Data::MobilePush_Data() : JsonparamBase(TYPE_MOBILE_PUSH)
    {
        // rs_memset_s(&_mobilePushPm, sizeof(_mobilePushPm), 0, sizeof(_mobilePushPm));
        SetDefaultParam();
    }

    bool MobilePush_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                    Getdata4json_int("enable", tMainVal, _mobilePushPm[itmpChn].enable);
                    Getdata4json_int("subSwitch", tMainVal, _mobilePushPm[itmpChn].subSwitch);
                    Getdata4json_int("interval", tMainVal, _mobilePushPm[itmpChn].interval);
                    Getdata4json_int("doNotDisturb", tMainVal, _mobilePushPm[itmpChn].doNotDisturb);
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
    }

    bool MobilePush_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        int itmpChn = 0;
        for (; itmpChn < MAX_CHN_NUM; itmpChn++)
        {
            hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
            tobjVal.AddMember("enable", _mobilePushPm[itmpChn].enable, jsonDoc.GetAllocator());
            tobjVal.AddMember("subSwitch", _mobilePushPm[itmpChn].subSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("interval", _mobilePushPm[itmpChn].interval, jsonDoc.GetAllocator());
            tobjVal.AddMember("doNotDisturb", _mobilePushPm[itmpChn].doNotDisturb, jsonDoc.GetAllocator());
            jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        }

        return true;
    }

    bool MobilePush_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        return true;
    }
    void MobilePush_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_mobilePushPm), _mobilePushPm, sizeof(_mobilePushPm));
    }
    void MobilePush_Data::SetParamStructData(void *param, unsigned char bit)
    {
        if (bit != 0)
        {
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
            for (int i = 0; i < MAX_CHN_NUM; i++)
            {
                if (CHK_BIT_BYTE(&bit, i))
                {
                    rs_memcpy_s(&_mobilePushPm[i], sizeof(_mobilePushPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
                }
            }
        }
        else
        {
            rs_memcpy_s(_mobilePushPm, sizeof(_mobilePushPm), param, sizeof(_mobilePushPm));
        }
    }
    void *MobilePush_Data::GetParamStructPtr()
    {
        return (void *)_mobilePushPm;
    }

    bool MobilePush_Data::GetParamDataIsArray() { return true; }

    void *MobilePush_Data::NewParamStructPtr()
    {
        unsigned int tsz = 0;

        MobilePush_t *pm = new MobilePush_t[MAX_CHN_NUM];
        tsz = sizeof(MobilePush_t) * MAX_CHN_NUM;
        rs_memcpy_s(pm, tsz, _mobilePushPm, tsz);

        return (void *)pm;
    }

    bool MobilePush_Data::SetDefaultParam()
    {
        rs_memset_s(_mobilePushPm, sizeof(_mobilePushPm), 0, sizeof(_mobilePushPm));
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            _mobilePushPm[i].enable = SWITCH_ON;
            for (int j = MOBILEPUSH_NULL_E; j < MOBILEPUSH_MAX; j++)
            {
                SET_BIT_UNINT(&_mobilePushPm[i].subSwitch, j);
            }
            _mobilePushPm[i].interval = 1;
            _mobilePushPm[i].doNotDisturb = 0;
        }

        return true;
    }

    bool MobilePush_Data::SetDefaultParam(unsigned char chn)
    {
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            if (i != chn)
            {
                continue;
            }
            rs_memset_s(&_mobilePushPm[i], sizeof(_mobilePushPm[i]), 0, sizeof(_mobilePushPm[i]));
            _mobilePushPm[i].enable = SWITCH_ON;
#ifdef __PLATFORM_NT9856X__
            SET_BIT_UNINT(&_mobilePushPm[i].subSwitch, IpcSysJsonPara::MOBILEPUSH_MOTION_E);
            SET_BIT_UNINT(&_mobilePushPm[i].subSwitch, IpcSysJsonPara::MOBILEPUSH_PD_E);
#else
            for (int j = MOBILEPUSH_NULL_E; j < MOBILEPUSH_MAX; j++)
            {
                SET_BIT_UNINT(&_mobilePushPm[i].subSwitch, j);
            }
#endif
            _mobilePushPm[i].interval = 1;
            _mobilePushPm[i].doNotDisturb = 0;
        }

        return true;
    }
    /*********************MobilePush_Data end***********************/

    /*********************	DoorLockParam_Data start *****************/
    DoorLockParam_Data::DoorLockParam_Data() : JsonparamBase(TYPE_DOORLOCK)
    {
        rs_memset_s(&_deviceDoorLockPm, sizeof(DoorLockParam_t), 0, sizeof(DoorLockParam_t));
    }

    bool DoorLockParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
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
                if (itmpChn == 0)
                {
                    Getdata4json_charstring("DoorName", tMainVal, _deviceDoorLockPm.DoorName, sizeof(_deviceDoorLockPm.DoorName));
                    Getdata4json_int("DurationTime", tMainVal, _deviceDoorLockPm.DurationTime);
                    Getdata4json_int("DisabilityDurationTime", tMainVal, _deviceDoorLockPm.DisabilityDurationTime);
                    Getdata4json_int("TimeoutAlarm", tMainVal, _deviceDoorLockPm.TimeoutAlarm);
                    Getdata4json_int("MagneticSensorType", tMainVal, _deviceDoorLockPm.MagneticSensorType);
                    Getdata4json_int("ExitButtonType", tMainVal, _deviceDoorLockPm.ExitButtonType);
                    Getdata4json_int("LockStatus", tMainVal, _deviceDoorLockPm.LockStatus);
                    
                    Getdata4json_int("RecognitionInterval", tMainVal, _deviceDoorLockPm.RecognitionInterval);
                    Getdata4json_int("AuthenticationInterval", tMainVal, _deviceDoorLockPm.AuthenticationInterval);
                    Getdata4json_int("FailedAlarmSwitch", tMainVal, _deviceDoorLockPm.FailedAlarmSwitch);
                    Getdata4json_int("FailedCounts", tMainVal, _deviceDoorLockPm.FailedCounts);
                    Getdata4json_int("TamperDetectSwitch", tMainVal, _deviceDoorLockPm.TamperDetectSwitch);
                    
                    Getdata4json_int("RingType", tMainVal, _deviceDoorLockPm.RingType);
                    Getdata4json_int("RingTime", tMainVal, _deviceDoorLockPm.RingTime);
                    Getdata4json_int("TouchlessCallSwitch", tMainVal, _deviceDoorLockPm.TouchlessCallSwitch);
                    Getdata4json_int("LEDType", tMainVal, _deviceDoorLockPm.LEDType);

                    Getdata4json_int("NFCCardSwitch", tMainVal, _deviceDoorLockPm.NFCCardSwitch);
                    Getdata4json_int("MifareCardSwitch", tMainVal, _deviceDoorLockPm.MifareCardSwitch);
                    Getdata4json_int("DesfireCardSwitch", tMainVal, _deviceDoorLockPm.DesfireCardSwitch);
                    Getdata4json_int("FM1208CardSwitch", tMainVal, _deviceDoorLockPm.FM1208CardSwitch);
                    Getdata4json_int("AuthenticationMode", tMainVal, _deviceDoorLockPm.AuthenticationMode);

                    break;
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

    bool DoorLockParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);
        int itmpChn = 0;

        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
        
        Add2stringMember("DoorName", tobjVal, jsonDoc, _deviceDoorLockPm.DoorName);
        tobjVal.AddMember("DurationTime", _deviceDoorLockPm.DurationTime, jsonDoc.GetAllocator());
        tobjVal.AddMember("DisabilityDurationTime", _deviceDoorLockPm.DisabilityDurationTime, jsonDoc.GetAllocator());
        tobjVal.AddMember("TimeoutAlarm", _deviceDoorLockPm.TimeoutAlarm, jsonDoc.GetAllocator());
        tobjVal.AddMember("MagneticSensorType", _deviceDoorLockPm.MagneticSensorType, jsonDoc.GetAllocator());
        tobjVal.AddMember("ExitButtonType", _deviceDoorLockPm.ExitButtonType, jsonDoc.GetAllocator());
        tobjVal.AddMember("LockStatus", _deviceDoorLockPm.LockStatus, jsonDoc.GetAllocator());

        tobjVal.AddMember("RecognitionInterval", _deviceDoorLockPm.RecognitionInterval, jsonDoc.GetAllocator());
        tobjVal.AddMember("AuthenticationInterval", _deviceDoorLockPm.AuthenticationInterval, jsonDoc.GetAllocator());
        tobjVal.AddMember("FailedAlarmSwitch", _deviceDoorLockPm.FailedAlarmSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FailedCounts", _deviceDoorLockPm.FailedCounts, jsonDoc.GetAllocator());
        tobjVal.AddMember("TamperDetectSwitch", _deviceDoorLockPm.TamperDetectSwitch, jsonDoc.GetAllocator());
        
        tobjVal.AddMember("RingType", _deviceDoorLockPm.RingType, jsonDoc.GetAllocator());
        tobjVal.AddMember("RingTime", _deviceDoorLockPm.RingTime, jsonDoc.GetAllocator());
        tobjVal.AddMember("TouchlessCallSwitch", _deviceDoorLockPm.TouchlessCallSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("LEDType", _deviceDoorLockPm.LEDType, jsonDoc.GetAllocator());
        
        tobjVal.AddMember("NFCCardSwitch", _deviceDoorLockPm.NFCCardSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("MifareCardSwitch", _deviceDoorLockPm.MifareCardSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("DesfireCardSwitch", _deviceDoorLockPm.DesfireCardSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FM1208CardSwitch", _deviceDoorLockPm.FM1208CardSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("AuthenticationMode", _deviceDoorLockPm.AuthenticationMode, jsonDoc.GetAllocator());

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }

    bool DoorLockParam_Data::SetDefaultParam()
    {
        rs_memset_s(&_deviceDoorLockPm, sizeof(_deviceDoorLockPm), 0, sizeof(_deviceDoorLockPm));
        _deviceDoorLockPm.DurationTime = 5;
        _deviceDoorLockPm.DisabilityDurationTime = 20;
        _deviceDoorLockPm.TimeoutAlarm = 30;
        _deviceDoorLockPm.MagneticSensorType = 0;
        _deviceDoorLockPm.ExitButtonType = 0;
        _deviceDoorLockPm.LockStatus = 0;
        
        _deviceDoorLockPm.RecognitionInterval = 1;
        _deviceDoorLockPm.AuthenticationInterval = 0;
        _deviceDoorLockPm.FailedAlarmSwitch = SWITCH_OFF;
        _deviceDoorLockPm.FailedCounts = 5;
        _deviceDoorLockPm.TamperDetectSwitch = SWITCH_OFF;
        
        _deviceDoorLockPm.RingType = 0;
        _deviceDoorLockPm.RingTime = 60;
        _deviceDoorLockPm.TouchlessCallSwitch = SWITCH_OFF;
        _deviceDoorLockPm.LEDType = 0;

        _deviceDoorLockPm.NFCCardSwitch = 0;
        _deviceDoorLockPm.MifareCardSwitch = 0;
        _deviceDoorLockPm.DesfireCardSwitch = 0;
        _deviceDoorLockPm.FM1208CardSwitch = 0;
        _deviceDoorLockPm.AuthenticationMode = 0;
        
        return true;
    }
    bool DoorLockParam_Data::ValidateParam()
    {
        char s8RetValue = 0;

        if (strlen(_deviceDoorLockPm.DoorName) >= sizeof(_deviceDoorLockPm.DoorName))
        {
            rs_memset_s(_deviceDoorLockPm.DoorName, sizeof(_deviceDoorLockPm.DoorName), 0, sizeof(_deviceDoorLockPm.DoorName));
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.DurationTime > 255 || _deviceDoorLockPm.DurationTime < 1)
        {
            _deviceDoorLockPm.DurationTime = 5;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.DisabilityDurationTime > 255 || _deviceDoorLockPm.DisabilityDurationTime < 5)
        {
            _deviceDoorLockPm.DisabilityDurationTime = 20;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.TimeoutAlarm > 255 || _deviceDoorLockPm.TimeoutAlarm < 1)
        {
            _deviceDoorLockPm.TimeoutAlarm = 30;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.MagneticSensorType > 1)
        {
            _deviceDoorLockPm.MagneticSensorType = 0;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.ExitButtonType > 1)
        {
            _deviceDoorLockPm.ExitButtonType = 0;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.LockStatus > 1)
        {
            _deviceDoorLockPm.LockStatus = 0;
            s8RetValue += -1;
        }
        
        if (_deviceDoorLockPm.RecognitionInterval > 10 || _deviceDoorLockPm.RecognitionInterval < 1)
        {
            _deviceDoorLockPm.RecognitionInterval = 1;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.AuthenticationInterval > 600)
        {
            _deviceDoorLockPm.AuthenticationInterval = 0;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.FailedAlarmSwitch >= SWITCH_INVALID)
        {
            _deviceDoorLockPm.FailedAlarmSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.FailedCounts > 10 || _deviceDoorLockPm.FailedCounts < 1)
        {
            _deviceDoorLockPm.FailedCounts = 5;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.TamperDetectSwitch >= SWITCH_INVALID)
        {
            _deviceDoorLockPm.TamperDetectSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        
        if (_deviceDoorLockPm.RingType >= 1)
        {
            _deviceDoorLockPm.RingType = 0;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.RingTime > 180 || _deviceDoorLockPm.RingTime < 10)
        {
            _deviceDoorLockPm.RingTime = 60;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.TouchlessCallSwitch >= SWITCH_INVALID)
        {
            _deviceDoorLockPm.TouchlessCallSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.LEDType > 2)
        {
            _deviceDoorLockPm.LEDType = 0;
            s8RetValue += -1;
        }

        if (_deviceDoorLockPm.NFCCardSwitch >= SWITCH_INVALID)
        {
            _deviceDoorLockPm.NFCCardSwitch = SWITCH_ON;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.MifareCardSwitch >= SWITCH_INVALID)
        {
            _deviceDoorLockPm.MifareCardSwitch = SWITCH_ON;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.DesfireCardSwitch >= SWITCH_INVALID)
        {
            _deviceDoorLockPm.DesfireCardSwitch = SWITCH_ON;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.FM1208CardSwitch >= SWITCH_INVALID)
        {
            _deviceDoorLockPm.FM1208CardSwitch = SWITCH_ON;
            s8RetValue += -1;
        }
        if (_deviceDoorLockPm.AuthenticationMode > 2)
        {
            _deviceDoorLockPm.AuthenticationMode = 0;
            s8RetValue += -1;
        }
        
        return ((s8RetValue < 0) ? false : true);
    }
    void DoorLockParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(DoorLockParam_t), &_deviceDoorLockPm, sizeof(DoorLockParam_t));
    }
    void DoorLockParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_deviceDoorLockPm, sizeof(DoorLockParam_t), param, sizeof(DoorLockParam_t));
    }
    void *DoorLockParam_Data::GetParamStructPtr()
    {
        return (void *)&_deviceDoorLockPm;
    }
    /*********************	DoorLockParam_Data end *****************/
}
