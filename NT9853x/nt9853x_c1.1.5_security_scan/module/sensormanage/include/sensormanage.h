#ifndef __SENSORMANAGE_H__
#define __SENSORMANAGE_H__

#include "sdkcp_enum_type.h"
#include "commondef.h"
#include "pub_media.h"
#include <map>
#include <vector>

class SensorManage
{
public:
    static SensorManage *Instance()
    {
        static SensorManage obj;
        return &obj;
    }

    inline Size_t GetSensorSize(unsigned char u8Chn)
    {
        if (u8Chn >= MAX_CHN_NUM)
            return {};
        else
            return m_stSensorSize[u8Chn];
    }

    inline Rect_t GetSensorCrop(unsigned char u8Chn)
    {
        if (u8Chn >= MAX_CHN_NUM)
            return {};
        else
            return m_stSensorCrop[u8Chn];
    }

    inline Resolution_E GetMaxRes(unsigned char u8Chn, MENC_STREAM_TYPE_E eType)
    {
        if ((u8Chn >= MAX_CHN_NUM) || m_mapResList[u8Chn][eType].empty())
            return RES_MAX;
        else
            return m_mapResList[u8Chn][eType].back();
    }

    inline std::vector<Resolution_E> GetResList(unsigned char u8Chn, MENC_STREAM_TYPE_E eType)
    {
        if (u8Chn >= MAX_CHN_NUM)
            return {};
        else
            return m_mapResList[u8Chn][eType];
    }

    
    inline unsigned char GetMaxFps(unsigned char u8Chn, tvsystem_t eFormat, Resolution_E eRes)
    {
        if (u8Chn >= MAX_CHN_NUM)
            return 0;
        else
            return m_mapMaxFps[u8Chn][eFormat][eRes];
    }

    inline SdkCp::HdrType_E GetHdrType(unsigned char u8Chn)
    {
        if (u8Chn >= MAX_CHN_NUM)
            return SdkCp::NOT_SUPPORT_HDR_E;
        else
            return m_eHdrType[u8Chn];
    }

    inline bool IsWebShowDebugPage()
    {
        return m_bWebShowDebugPage;
    }

    inline void SetWebShowDebugPage(bool bEnalbe)
    {
        m_bWebShowDebugPage = bEnalbe;
    }

    void ConfigSensor();

private:
    void Config_IMX307(unsigned char u8Chn);
    void Config_IMX335(unsigned char u8Chn);
    void Config_IMX415(unsigned char u8Chn);
    void Config_IMX676(unsigned char u8Chn);

    void Config_OS04A10(unsigned char u8Chn);
    void Config_OS05A20(unsigned char u8Chn);
    void Config_OS08C10(unsigned char u8Chn);

    void Config_SC200AI(unsigned char u8Chn);
    void Config_SC2315(unsigned char u8Chn);
    void Config_SC2336(unsigned char u8Chn);
    void Config_SC401AI(unsigned char u8Chn);
    void Config_SC4210(unsigned char u8Chn);
    void Config_SC4336P(unsigned char u8Chn);
    void Config_SC500AI(unsigned char u8Chn);
    void Config_SC5338(unsigned char u8Chn);
    void Config_SC8238(unsigned char u8Chn);
    void Config_SC835HAI(unsigned char u8Chn);
    void Config_SC850SL(unsigned char u8Chn);

    void Config_SP2305(unsigned char u8Chn);
    void Config_SP8235(unsigned char u8Chn);

    void Config_OV12895_8MP(unsigned char u8Chn);
    void Config_OV12895_9MP(unsigned char u8Chn);
    void Config_OV12895_12MP(unsigned char u8Chn);

    
    std::map<MENC_STREAM_TYPE_E, std::vector<Resolution_E>> m_mapResList[MAX_CHN_NUM]{};

    
    std::map<tvsystem_t, std::map<Resolution_E, unsigned char>> m_mapMaxFps[MAX_CHN_NUM]{};

    
    Size_t m_stSensorSize[MAX_CHN_NUM]{};

    
    Rect_t m_stSensorCrop[MAX_CHN_NUM]{};

    
    SdkCp::HdrType_E m_eHdrType[MAX_CHN_NUM]{};

    
    bool m_bWebShowDebugPage{};
};

#endif
