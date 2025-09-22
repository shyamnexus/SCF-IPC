#pragma once

#ifdef _SUPPORT_INT_V3_

#include "commonenum.h"
#include "sdkcp_param_type.h"

class CIntelligent
{
public:
    static CIntelligent *Instance()
    {
        static CIntelligent obj;
        return &obj;
    }

    void Init();
    void ConfigSupportFuncType();
    void ControlIntForImageChange(int s32Chn, INT_CONTROL_TYPE_E eIntType, bool bStatus);
    bool IsAiIntType(const INT_CONTROL_TYPE_E eIntType);
    bool IsChnSupportIntType(const int s32Chn, const INT_CONTROL_TYPE_E eIntType = E_INT_CONTROL_MAX);
    unsigned char HasChnSupportIntType(const INT_CONTROL_TYPE_E eIntType = E_INT_CONTROL_MAX);
    bool IsChnSupportAiInt(const int s32Chn);
    unsigned char HasChnSupportAiInt();
    bool NeedHandleIntFps(const int s32Chn);
    void HandleIntFps(const int s32Chn);
    void HandleAlarmOsdSwitch(const int s32Chn);
    std::map<int, int> CheckMutualType(const int s32Chn, const INT_CONTROL_TYPE_E eIntType);
    std::map<int, int> CheckMutualType(const int s32Chn, const INT_CONTROL_TYPE_E eIntType, std::map<int, std::vector<std::string>> &mapMutualTypeStr);
    std::map<int, int> GetMutualValue(const int s32Chn, const INT_CONTROL_TYPE_E eIntType);
    int CheckAiSwitchValue(const int s32Chn);
    int CheckIntSwitchValue(const int s32Chn);
    void CloseMutualAi(INT_CONTROL_TYPE_E eIntType, int s32Chn = 0, int s32UserId = -1, const std::string &sRemoteIp = "");

    inline std::set<INT_CONTROL_TYPE_E> GetSupportFuncType(const int s32Chn)
    {
        return m_mapSupportFuncType[s32Chn];
    }

    static void ResultInfoCb(unsigned char u8Chn, SdkCp::AiFuncType_E eFuncType, const SdkCp::AiResultInfo_S &stResult);
    static void ResultImgCb(unsigned char u8Chn, SdkCp::AiFuncType_E eFuncType, const SdkCp::AiResultImg_S &stResult);

private:
    CIntelligent();

    std::map<unsigned char, std::set<INT_CONTROL_TYPE_E>> m_mapSupportFuncType{}; 
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
    bool m_bCheckAttachCrcOk{}; 
#endif
};

#endif
