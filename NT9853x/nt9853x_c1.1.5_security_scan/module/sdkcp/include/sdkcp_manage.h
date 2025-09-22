#ifndef __SDKCP_MANAGE_H__
#define __SDKCP_MANAGE_H__

class SdkCpManage
{
public:
    static SdkCpManage *Instance()
    {
        static SdkCpManage obj;
        return &obj;
    }

    void Init();
    void DeInit();
    void SetChnParam(unsigned char u8Chn, unsigned int u32Type, const void *pParam = 0L, bool bBlockWait = false);
    void SetParam(unsigned int u32Type, unsigned char u8ChnBit, const void *pParam = 0L, bool bBlockWait = false);
};

#endif
