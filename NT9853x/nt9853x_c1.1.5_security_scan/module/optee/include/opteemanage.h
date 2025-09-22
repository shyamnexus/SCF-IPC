#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_

#ifndef __OPTEE_MANAGE_H__
#define __OPTEE_MANAGE_H__

#ifdef __cplusplus
extern "C"
{
#endif
#include "secureinterface.h"
#ifdef __cplusplus
}
#endif

#include <string>
#include <vector>
#include <map>

class OpteeManage
{
public:
    
    enum ParamType_E
    {
        RSA_PUBLIC_KEY_E,      
        DATABASE_KEY_E,        
        OPENSSH_PRIVATE_KEY_E,
        BURN_VERIFY_KEY_E, 
        OPTEE_MAX,
    };

    static OpteeManage *Instance()
    {
        static OpteeManage obj;
        return &obj;
    }

    void Init();
    bool CheckWriteDataOk();
    bool WriteData(ParamType_E eParamType, const char *ps8Data, unsigned int u32Size);

    const char *GetRawDataPtr(ParamType_E eParamType, unsigned int *pu32DataSize = NULL)
    {
        if(pu32DataSize)
            *pu32DataSize = m_mapParamRawData[eParamType].size();

        return m_mapParamRawData[eParamType].data();
    }

private:
    void EnableOptee();
    void DisableOptee();

    bool m_bOpteeEnable{};                                        
    secure_ctx m_stOpteeInfo{};                                   
    std::map<ParamType_E, std::string> m_mapParamObjName{};       
    std::map<ParamType_E, std::vector<char>> m_mapParamRawData{}; 
};

#endif
#endif
