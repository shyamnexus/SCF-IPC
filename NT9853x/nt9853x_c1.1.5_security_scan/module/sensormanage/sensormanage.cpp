#include "sensormanage.h"
#include "producttype.h"
#include "ircutmanage.h"
#include "json_param_manage.h"
#include "mediamanage.h"
#include "pub_customer.h"
#include "commonfunc.h"

void SensorManage::Config_IMX307(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {1920, 1080};
    m_stSensorCrop[u8Chn] = {0, 0, 1920, 1080};
    m_eHdrType[u8Chn] = SdkCp::WDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P};

    
    if (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_URMET)
    {
        m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_D1};
    }
    else
    {
        m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
    }

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 50;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 60;
#else
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#endif
        }
    }
}

void SensorManage::Config_IMX335(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {1920, 1080};
    m_stSensorCrop[u8Chn] = {0, 0, 1920, 1080};
    m_eHdrType[u8Chn] = SdkCp::WDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_3M, RES_4M, RES_5M};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            if ((pair2 == RES_4M) || (pair2 == RES_5M))
            {
#ifdef __PLATFORM_MTK_SSC339G__
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 30;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#else
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
#endif
            }
            else
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
            }
        }
    }
}

void SensorManage::Config_IMX415(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {3840, 2160};
    m_stSensorCrop[u8Chn] = {0, 0, 3840, 2160};
#if defined(__PLATFORM_MTK_SSC339G__) || defined(_SDK_NT98529_)
    m_eHdrType[u8Chn] = SdkCp::WDR_E;
#else
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;
#endif

    
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K};
#else
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K};
#endif

    
#if defined(__PLATFORM_NT9852X__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
#elif defined(__PLATFORM_MTK_SSC339G__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_VGA, RES_720P, RES_1080P};
#else
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P, RES_1080P};
#endif

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                if ((pair2 == RES_4K) || (pair2 == RES_JUNI_5M) || (pair2 == RES_5M))
                {
                    m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
                    m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
                }
                else
                {
                    m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
                    m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 25;
                }
            }
            else
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
            }
        }
    }
}

void SensorManage::Config_IMX676(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {3536, 3536};
    m_stSensorCrop[u8Chn] = {0, 0, 3536, 3536};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

#if defined(__PLATFORM_NT9853X__)
    const IpcSysJsonPara::FishEyeParam_t *pstFishEyeParam = NULL;
    GetStructPtrM(pstFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
    if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
    {
        
        
        
        if (pstFishEyeParam && (u8Chn < GetMaxChnNum()))
        {
            if (pstFishEyeParam->HwDecodeEnable && (pstFishEyeParam->DisplayMode != 0))
            {
                if ((pstFishEyeParam->DisplayMode == 1) || (pstFishEyeParam->DisplayMode == 2) || (pstFishEyeParam->DisplayMode == 3))
                {
                    
                    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_JUNI_4M, RES_3200_1800, RES_4K};

                    
                    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_640_360, RES_720P, RES_1080P};
                }
                else if (pstFishEyeParam->DisplayMode == 5)
                {
                    
                    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_640_360, RES_720P, RES_1080P};

                    
                    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_640_360, RES_720P};
                }
                else if ((pstFishEyeParam->DisplayMode == 4) || ((pstFishEyeParam->DisplayMode == 6) && (u8Chn != 0)))
                {
                    
                    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_640_360, RES_720P, RES_1080P, RES_JUNI_4M};

                    
                    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_640_360, RES_720P, RES_1080P};
                }
                else if ((pstFishEyeParam->DisplayMode == 6) && (u8Chn == 0))
                {
                    
                    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080_1080_E, RES_FE_2160, RES_FE_3000};

                    
                    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_FE_720, RES_1080_1080_E, RES_1440_1440};
                }
            }
            else
            {
                
                m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_FE_720, RES_1080_1080_E, RES_FE_1520, RES_FE_2160, RES_FE_2560, RES_FE_3000,
                                                            RES_3536_3536_E};

                
                m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_FE_240, RES_FE_480, RES_FE_720, RES_1080_1080_E};
            }
        }
        else
        {
            
            m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_640_360, RES_FE_720, RES_720P, RES_1080_1080_E, RES_1080P, RES_FE_1520,
                                                        RES_FE_2160, RES_JUNI_4M, RES_FE_2560, RES_FE_3000, RES_3200_1800, RES_4K,
                                                        RES_3536_3536_E};

            
            m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_FE_240, RES_FE_480, RES_640_360, RES_FE_720, RES_720P,
                                                          RES_1440_1440, RES_1080P, RES_1080_1080_E};
        }
    }
    else
#endif
    {
        
        m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_FE_720, RES_1080_1080_E, RES_FE_1520, RES_FE_2160, RES_FE_2560, RES_FE_3000,
                                                    RES_3536_3536_E};

        
        m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_FE_240, RES_FE_480, RES_FE_720, RES_1080_1080_E};

        
        if (MediaManage::IsChnSupportMobileStream(u8Chn))
        {
            m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_FE_240, RES_FE_480};
        }
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#if defined(__PLATFORM_NT9853X__)
            if ((u8Chn < GetMaxChnNum()) &&
                pIpcJParmManage().getFuncSwitch()->FishEyeEnable &&
                pstFishEyeParam && pstFishEyeParam->HwDecodeEnable &&
                ((pstFishEyeParam->DisplayMode == 5) || (pstFishEyeParam->DisplayMode == 6)))
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
            }
            else
#endif
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
            }
        }
    }
}

void SensorManage::Config_OS04A10(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {2688, 1520};
    m_stSensorCrop[u8Chn] = {0, 0, 2688, 1520};
    m_eHdrType[u8Chn] = SdkCp::WDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080P, RES_JUNI_3M, RES_2688_1520};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_VGA, RES_720P, RES_1080P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
        }
    }
}

void SensorManage::Config_OS05A20(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {2592, 1944};
    m_stSensorCrop[u8Chn] = {0, 0, 2592, 1944};
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(_SDK_NT98528_) || defined(__PLATFORM_MTK_SSC379G__)
    m_eHdrType[u8Chn] = SdkCp::WDR_E;
#else
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;
#endif

    
#if defined(_SDK_SC327DE_128M_)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_4M, RES_5M};
#elif defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_960P, RES_1080P, RES_JUNI_3M, RES_3M, RES_4M, RES_5M};
#else
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_3M, RES_4M, RES_5M};
#endif

    
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_VGA, RES_720P, RES_1080P};
#else
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P, RES_1080P};
#endif

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#if defined(_SDK_NT98528_) || defined(__PLATFORM_MTK_SSC379G__)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#else
            if (pair2 == RES_5M)
            {
#if defined(_SDK_SC327DE_128M_)
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
#else
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
#endif
            }
            else if (pair2 == RES_4M)
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
            }
            else
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
            }
#endif
        }
    }
}

void SensorManage::Config_OS08C10(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {3840, 2160};
    m_stSensorCrop[u8Chn] = {0, 0, 3840, 2160};
#if defined(_SDK_SC338Q_64M_) || defined(__PLATFORM_NT9852X__)
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;
#else
    m_eHdrType[u8Chn] = SdkCp::WDR_E;
#endif

    
#if defined(__PLATFORM_MTK_SSC339G__) && !defined(_SDK_SC338Q_64M_) && !defined(_SDK_SC338Q_128M_)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K};
#else
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K};
#endif

    
#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC338Q_128M_) || defined(__PLATFORM_NT9852X__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
#elif defined(__PLATFORM_MTK_SSC339G__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_VGA, RES_720P, RES_1080P};
#else
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
#endif

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#if defined(__PLATFORM_MTK_SSC339G__)
#if defined(_SDK_SC338G_128M_) || defined(_SDK_SC339G_128M_)
            if ((pair2 == RES_4K) && pIpcJParmManage().getFuncSwitch()->SC338GFlag)
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
            }
            else
#endif
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
            }
#elif defined(_SDK_NT98529_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
#elif defined(_SDK_NT98528_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
#else
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#endif
        }
    }
}

void SensorManage::Config_SC200AI(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {1920, 1080};
    m_stSensorCrop[u8Chn] = {0, 0, 1920, 1080};
    m_eHdrType[u8Chn] = SdkCp::WDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P};

    
    if (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SPECO)
    {
        m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_D1};
    }
    else
    {
        m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
    }

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#if defined(_SDK_NT98525_) || defined(_SDK_SC30KQ_128M_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 50;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 60;
#else
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#endif
        }
    }
}

void SensorManage::Config_SC2315(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {1920, 1080};
    m_stSensorCrop[u8Chn] = {0, 0, 1920, 1080};
    m_eHdrType[u8Chn] = SdkCp::WDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P};

    
    if (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SPECO)
    {
        m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_D1};
    }
    else
    {
        m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
    }

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
        }
    }
}

void SensorManage::Config_SC2336(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {1920, 1080};
    m_stSensorCrop[u8Chn] = {0, 0, 1920, 1080};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080P};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_VGA};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#ifdef __PLATFORM_NT9856X__
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 25;
#else
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#endif
        }
    }
}

void SensorManage::Config_SC401AI(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {2560, 1440};
    m_stSensorCrop[u8Chn] = {0, 0, 2560, 1440};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_JUNI_4M};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_720P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#ifdef __PLATFORM_NT9856X__
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 25;
#else
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#endif
        }
    }
}

void SensorManage::Config_SC4210(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {2560, 1440};
    m_stSensorCrop[u8Chn] = {0, 0, 2560, 1440};
    m_eHdrType[u8Chn] = SdkCp::WDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_1080P, RES_JUNI_3M, RES_JUNI_4M};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            if ((pair2 == RES_QVGA) || (pair2 == RES_VGA))
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
            }
            else
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 50;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 60;
            }
        }
    }
}

void SensorManage::Config_SC4336P(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {2560, 1440};
    m_stSensorCrop[u8Chn] = {0, 0, 2560, 1440};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_JUNI_4M};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_VGA};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 25;
        }
    }
}

void SensorManage::Config_SC500AI(unsigned char u8Chn)
{
#if defined(_SDK_NT98529_) && defined(_SUPPORT_DSENSOR_)
    m_stSensorSize[u8Chn] = {5120, 1440};
    m_stSensorCrop[u8Chn] = {0, 0, 5120, 1440};
#elif defined(__PLATFORM_NT9853X__)
    m_stSensorSize[u8Chn] = {2880, 1624};
    m_stSensorCrop[u8Chn] = {0, 0, 2880, 1620};
#else
    m_stSensorSize[u8Chn] = {2880, 1620};
    m_stSensorCrop[u8Chn] = {0, 0, 2880, 1620};
#endif
#ifdef _SDK_SC338Q_64M_
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;
#else
    m_eHdrType[u8Chn] = SdkCp::WDR_E;
#endif

    
#if defined(_SDK_SC30KQ_128M_) || defined(__PLATFORM_NT9853X__)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_1080P, RES_JUNI_3M, RES_JUNI_4M, RES_WQHD_5M};
#elif defined(_SDK_NT98525_)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_4M, RES_WQHD_5M};
#elif defined(_SDK_NT98529_) && defined(_SUPPORT_DSENSOR_)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_3072_864, RES_3840_1080, RES_4096_1152, RES_4608_1296, RES_5120_1440};
#else
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_JUNI_3M, RES_JUNI_4M, RES_WQHD_5M};
#endif

    
#if defined(_SDK_NT98529_) && defined(_SUPPORT_DSENSOR_)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_1024_288, RES_1536_432, RES_2048_576};
#else
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
#endif

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
#if defined(_SDK_NT98529_) && defined(_SUPPORT_DSENSOR_)
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_VGA};
#else
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
#endif
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#if defined(_SDK_NT98529_) && defined(_SUPPORT_DSENSOR_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
#elif defined(__PLATFORM_MTK_SSC339G__)
#if defined(_SDK_SC338G_128M_) || defined(_SDK_SC339G_128M_)
            if ((pair2 == RES_4K) && pIpcJParmManage().getFuncSwitch()->SC338GFlag)
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
            }
            else
#endif
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
            }
#elif defined(_SDK_NT98529_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
#elif defined(_SDK_NT98528_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
#else
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#endif
        }
    }
}

void SensorManage::Config_SC5338(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {2880, 1620};
    m_stSensorCrop[u8Chn] = {0, 0, 2880, 1620};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080P, RES_JUNI_4M, RES_WQHD_5M};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_CIF, RES_VGA, RES_D1, RES_720P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
        }
    }
}

void SensorManage::Config_SC8238(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {3840, 2160};
    m_stSensorCrop[u8Chn] = {0, 0, 3840, 2160};
#ifdef _SDK_SC338Q_64M_
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;
#else
    m_eHdrType[u8Chn] = SdkCp::WDR_E;
#endif

    
#if defined(__PLATFORM_NT9856X__)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_4K};
#elif defined(__PLATFORM_MTK_SSC339G__) && !defined(_SDK_SC338Q_64M_) && !defined(_SDK_SC338Q_128M_)
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K};
#else
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_4M, RES_5M,
                                                RES_JUNI_5M, RES_4K};
#endif

    
#if defined(__PLATFORM_NT9856X__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_1080P};
#elif defined(_SDK_SC338Q_64M_) || defined(_SDK_SC338Q_128M_) || defined(__PLATFORM_NT9852X__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
#elif defined(__PLATFORM_MTK_SSC339G__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_VGA, RES_720P, RES_1080P};
#else
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P, RES_1080P};
#endif

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#if defined(__PLATFORM_NT9856X__)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
#elif defined(__PLATFORM_MTK_SSC339G__)
#if defined(_SDK_SC338G_128M_) || defined(_SDK_SC339G_128M_)
            if ((pair2 == RES_4K) && pIpcJParmManage().getFuncSwitch()->SC338GFlag)
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
            }
            else
#endif
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
            }
#elif defined(_SDK_NT98529_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
#elif defined(_SDK_NT98528_)
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 20;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 20;
#else
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#endif
        }
    }
}

void SensorManage::Config_SC835HAI(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {3840, 2160};
    m_stSensorCrop[u8Chn] = {0, 0, 3840, 2160};
    m_eHdrType[u8Chn] = SdkCp::WDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P, RES_1080P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
        }
    }
}

void SensorManage::Config_SC850SL(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {3840, 2160};
    m_stSensorCrop[u8Chn] = {0, 0, 3840, 2160};
    m_eHdrType[u8Chn] = SdkCp::WDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_960P, RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K};

    
#if defined(__RS_DOME__) && defined(__PLATFORM_MTK_SSC379G__)
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P, RES_1080P};
#else
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P};
#endif

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
#ifdef __PLATFORM_MTK_SSC369G__
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 25;
#else
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
#endif
        }
    }
}

void SensorManage::Config_SP2305(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {1920, 1080};
    m_stSensorCrop[u8Chn] = {0, 0, 1920, 1080};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080P};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_VGA};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
        }
    }
}

void SensorManage::Config_SP8235(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {4512, 2512};
    m_stSensorCrop[u8Chn] = {0, 0, 4512, 2512};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K, RES_4512_2512};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P, RES_1080P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            if (pair2 == RES_4512_2512)
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
            }
            else
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 25;
            }
        }
    }
}

void SensorManage::Config_OV12895_8MP(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {3840, 2160};
    m_stSensorCrop[u8Chn] = {0, 0, 3840, 2160};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_720P, RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P, RES_1080P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
        }
    }
}

void SensorManage::Config_OV12895_9MP(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {3840, 3000};
    m_stSensorCrop[u8Chn] = {0, 0, 3840, 3000};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_FE_720, RES_1080_1080_E, RES_FE_1520, RES_FE_2160, RES_FE_2560, RES_FE_3000,
                                                RES_3840_3000};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_FE_480, RES_FE_720, RES_1080_1080_E, RES_VGA, RES_960P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_FE_480, RES_VGA};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
            m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
        }
    }
}

void SensorManage::Config_OV12895_12MP(unsigned char u8Chn)
{
    m_stSensorSize[u8Chn] = {4096, 3072};
    m_stSensorCrop[u8Chn] = {0, 0, 4096, 3072};
    m_eHdrType[u8Chn] = SdkCp::DWDR_E;

    
    m_mapResList[u8Chn][MENC_TYPE_BIGSTREAM] = {RES_1080P, RES_JUNI_3M, RES_4M, RES_5M, RES_JUNI_5M, RES_4K, RES_12M};

    
    m_mapResList[u8Chn][MENC_TYPE_SMALLSTREAM] = {RES_QVGA, RES_VGA, RES_720P, RES_1080P};

    
    if (MediaManage::IsChnSupportMobileStream(u8Chn))
    {
        m_mapResList[u8Chn][MENC_TYPE_MOBILESTREAM] = {RES_QVGA, RES_VGA, RES_720P};
    }

    
    for (const auto &pair1 : m_mapResList[u8Chn])
    {
        for (const auto &pair2 : pair1.second)
        {
            if (pair2 == RES_12M)
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 15;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 15;
            }
            else
            {
                m_mapMaxFps[u8Chn][TS_PAL][pair2] = 25;
                m_mapMaxFps[u8Chn][TS_NTSC][pair2] = 30;
            }
        }
    }
}


void SensorManage::ConfigSensor()
{
    for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
    {
#ifdef __PLATFORM_NT9853X__
        SensorType_E eType = (SensorType_E)ProductType::Instance()->GetProductTypeInfo()->sensorType[0];
#else
        SensorType_E eType = (SensorType_E)ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn];
#endif

        if (eType == SENSOR_IMX307_2M)
            Config_IMX307(u8Chn);
        else if (eType == SENSOR_IMX335)
            Config_IMX335(u8Chn);
        else if (eType == SENSOR_IMX415)
            Config_IMX415(u8Chn);
        else if (eType == SENSOR_IMX676)
            Config_IMX676(u8Chn);
        else if (eType == SENSOR_OS04A10)
            Config_OS04A10(u8Chn);
        else if (eType == SENSOR_OS05A20)
            Config_OS05A20(u8Chn);
        else if (eType == SENSOR_OS08C10)
            Config_OS08C10(u8Chn);
        else if (eType == SENSOR_SC200AI)
            Config_SC200AI(u8Chn);
        else if (eType == SENSOR_SC2315_2M)
            Config_SC2315(u8Chn);
        else if (eType == SENSOR_SC2336)
            Config_SC2336(u8Chn);
        else if (eType == SENSOR_SC401AI)
            Config_SC401AI(u8Chn);
        else if (eType == SENSOR_SC4210)
            Config_SC4210(u8Chn);
        else if (eType == SENSOR_SC4336P)
            Config_SC4336P(u8Chn);
        else if ((eType == SENSOR_SC500AI) || (eType == SENSOR_SC500AI_SLAVE))
            Config_SC500AI(u8Chn);
        else if (eType == SENSOR_SC5338)
            Config_SC5338(u8Chn);
        else if (eType == SENSOR_SC8238_4K)
            Config_SC8238(u8Chn);
        else if (eType == SENSOR_SC835HAI)
            Config_SC835HAI(u8Chn);
        else if (eType == SENSOR_SC850SL)
            Config_SC850SL(u8Chn);
        else if (eType == SENSOR_SP2305_2M)
            Config_SP2305(u8Chn);
        else if (eType == SENSOR_SP8235)
            Config_SP8235(u8Chn);
        else if (eType == SENSOR_OV12895_8M)
            Config_OV12895_8MP(u8Chn);
        else if (eType == SENSOR_OV12895_9M)
            Config_OV12895_9MP(u8Chn);
        else if (eType == SENSOR_OV12895_12M)
            Config_OV12895_12MP(u8Chn);
        else
        {
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eType = %d", u8Chn + 1, eType);
            ASSERT(0);
        }
    }
}
