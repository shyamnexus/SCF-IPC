#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#include "json_param_manage.h"
#include "cmder.h"
#include "systimemanage.h"
#include "timerpool.h"
#include "snapmanager.h"
#if defined(_SUPPORT_OUTLOOK_EMAIL_)
#include <sys/prctl.h>
#include <openssl/bio.h>
#include <openssl/evp.h>
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////
 ///         EmailManage::AlarmInfo_S stAlarmInfo{};
///         stAlarmInfo.s32Chn = s32Chn;
///         stAlarmInfo.eType = ALARM_MOTION;
///         stAlarmInfo.stTime = SysTimeManage::GetSysTime();
///         stAlarmInfo.AddChnSnap(s32Chn);
///         EmailManage::Instance()->AddAlarmEmail(stAlarmInfo);

///         EmailManage::AlarmInfo_S stAlarmInfo{};
///         stAlarmInfo.s32Chn = s32Chn;
///         stAlarmInfo.eType = ALARM_FR;
///         stAlarmInfo.stTime = SysTimeManage::GetSysTime();
///         stAlarmInfo.sObjName = "Face1";
///         stAlarmInfo.sGrpName = "Block List";
///         stAlarmInfo.stGrpImgInfo = stGrpImgInfo;
///         EmailManage::Instance()->AddAlarmEmail(stAlarmInfo);


///         EmailManage::EmailData_S stEmailData{};
///         stEmailData.AddNetInfoText();
///         stEmailData.AddText();
///         stEmailData.AddAnnex(stAnnexInfo);
///         EmailManage::Instance()->SendEmail(stEmailData);


////////////////////////////////////////////////////////////////////////////////////////////////////
 static std::string Base64Encode(const char *ps8Data, const int s32Size)
{
    if ((ps8Data == NULL) || (s32Size <= 0))
    {
        return "";
    }

    int s32EncodeSize = 4 * s32Size / 3;
    s32EncodeSize += (s32EncodeSize % 4) ? 4 - (s32EncodeSize % 4) : 0;

    std::vector<char> vEncodeData(s32EncodeSize + 1, 0);
    base64_bits_to_64((unsigned char *)vEncodeData.data(),
                      (unsigned char *)ps8Data,
                      s32Size);
    vEncodeData[s32EncodeSize] = 0;
    vEncodeData.resize(s32EncodeSize);

    return vEncodeData.data();
}


void EmailManage::EmailData_S::AddNetInfoText()
{
    const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
    GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

    char s8Text[128]{};
    rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
    rs_sprintf_s(s8Text, sizeof(s8Text),
                 "<p>IP: %s<br/>MAC address: %02X-%02X-%02X-%02X-%02X-%02X</p>",
                 GetDevIpAddr().c_str(),
                 pstKeyParam->MacAddr[0], pstKeyParam->MacAddr[1], pstKeyParam->MacAddr[2],
                 pstKeyParam->MacAddr[3], pstKeyParam->MacAddr[4], pstKeyParam->MacAddr[5]);

    AddText(s8Text);
}



void EmailManage::EmailData_S::AddText(const std::string &sData)
{
    RsMuteLock::RsObjLock Lock(EmailDataLock);
    sText += sData;
}



void EmailManage::EmailData_S::AddAnnex(const AnnexInfo_S &stAnnexInfo)
{
    if ((false == stAnnexInfo.sName.empty()) &&
        (false == stAnnexInfo.vData.empty()))
    {
        RsMuteLock::RsObjLock Lock(EmailDataLock);
        vAnnex.push_back(stAnnexInfo);
    }
}



void EmailManage::EmailData_S::GetEmailData(std::stringstream &sEmailData)
{
    RsMuteLock::RsObjLock Lock(EmailDataLock);

    sEmailData.clear();

    const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
    GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
    const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    if (pstParam == NULL)
    {
        GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
    }
    else
    {
        pstEmail = pstParam;
    }

    
    {
        sEmailData << "From: " << pstEmail->From << "<" << pstEmail->usename << ">\r\n";
        sEmailData << "Reply-To: " << pstEmail->usename << "\r\n";
        sEmailData << "To: ";
        for (int i = 0; i < 3; i++)
        {
            if (strlen(pstEmail->To[i]))
            {
                if (i != 0)
                {
                    sEmailData << ",";
                }

                sEmailData << pstEmail->To[i];
            }
        }
        sEmailData << "\r\n";
    }

    
    {
        DateTime_t stDateTime = SysTimeManage::GetSysTime();
        char s8Title[64]{};
        rs_sprintf_s(s8Title, sizeof(s8Title), "%s %04d/%02d/%02d %02d:%02d:%02d",
                     pstKeyParam->DeviceName, stDateTime.year, stDateTime.month, stDateTime.day,
                     stDateTime.hour, stDateTime.minute, stDateTime.second);

        sEmailData << "Subject: =?UTF-8?B?" << Base64Encode(s8Title, strlen(s8Title)) << "?=\r\n";
        sEmailData << "Content-Type: multipart/mixed;boundary=\"simple boundary\"\r\n";
        sEmailData << "This is a multi-part message in MIME format.\r\n\r\n";
        sEmailData << "--simple boundary\r\n";
    }

    
    if (false == sText.empty())
    {
        sEmailData << "Content-Type: text/html;charset=\"UTF-8\"\r\n";
        sEmailData << "Content-Transfer-Encoding: 7BIT\r\n\r\n";
        sEmailData << sText;
        sEmailData << "\r\n";
    }

    
    if (false == vAnnex.empty())
    {
        for (auto iter = vAnnex.begin(); iter != vAnnex.end(); iter++)
        {
            AnnexInfo_S &stAnnexInfo = *iter;

            std::string sName = "=?UTF-8?B?";
            sName += Base64Encode(stAnnexInfo.sName.c_str(), stAnnexInfo.sName.size());
            sName += "?=";

            sEmailData << "--simple boundary\r\n";
            sEmailData << "Content-Type: application/octet-stream;";
            sEmailData << "\tname=\"" << sName << "\"\r\n";
            sEmailData << "Content-Disposition:attachment;filename=\"" << sName << "\"\r\n";
            sEmailData << "Content-Transfer-Encoding: base64\r\n\r\n";
            sEmailData << Base64Encode(stAnnexInfo.vData.data(), stAnnexInfo.vData.size()) << "\r\n";
        }

        sEmailData << "--simple boundary--\r\n";
    }
}



void EmailManage::AlarmInfo_S::AddChnSnap(int s32SnapChn)
{
    
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC335X__) || defined(_SDK_SC338Q_64M_)
    Size_t stSize = {1280, 720};
#elif defined(__PLATFORM_NT9856X__)
    Size_t stSize = {640, 480};
#elif defined(_SUPPORT_THERMAL_)
    Size_t stSize = {1920, 1080};
    if (s32SnapChn == 1)
    {
        stSize = {1280, 720};
    }
#else
    Size_t stSize = {1920, 1080};
#endif

    bool haveSnapFlag = false;
    SnapManager::Image img;
    if (!SnapManager::GetImage(img, s32SnapChn, stSize.w, stSize.h))
    {
        CDEBUG(DBG_COLOR_RED, "get ch%d image failed, retry one time...", s32SnapChn + 1);
    }
    else
    {
        haveSnapFlag = true;
    }

    
    if (haveSnapFlag)
    {
        DateTime_t stSnapTime{};
        U64ToDateTime(img.FrameHead.Time, &stSnapTime);

        char s8Name[64]{};
        rs_sprintf_s(s8Name, sizeof(s8Name), "%s_CH%d_%04d%02d%02d_%02d%02d%02d.jpg",
                     AlarmEmail_S::GetAlarmSnapName(eType).c_str(), s32SnapChn + 1,
                     stSnapTime.year + 2000, stSnapTime.month, stSnapTime.day,
                     stSnapTime.hour, stSnapTime.minute, stSnapTime.second);

        mapChnSnapInfo[s32SnapChn].sName = s8Name;
        mapChnSnapInfo[s32SnapChn].vData.resize(img.Data.size(), 0);
        rs_memcpy_s(mapChnSnapInfo[s32SnapChn].vData.data(), mapChnSnapInfo[s32SnapChn].vData.size(), img.Data.data(), img.Data.size());
    }
}



void EmailManage::AlarmEmail_S::AddAlarm(AlarmInfo_S &stAlarmInfo)
{
    RsMuteLock::RsObjLock Lock(AlarmEmailLock);

    if ((stAlarmInfo.eType == ALARM_FR) || (stAlarmInfo.eType == ALARM_LPR))
    {
        
        
        
        if (bHasGrpImgData[stAlarmInfo.eType] == false)
        {
            bHasGrpImgData[stAlarmInfo.eType] = true;
        }
        else
        {
            stAlarmInfo.stGrpImgInfo = {};
        }
    }
    else
    {
        
        
        
        auto iter = stAlarmInfo.mapChnSnapInfo.begin();
        while(iter != stAlarmInfo.mapChnSnapInfo.end())
        {
            if (bHasChnSnapData[iter->first] == false)
            {
                bHasChnSnapData[iter->first] = true;
                iter++;
            }
            else
            {
                iter = stAlarmInfo.mapChnSnapInfo.erase(iter);
            }
        }
    }

    
    vAlarmInfo[stAlarmInfo.eType].push_back(stAlarmInfo);
}


void EmailManage::AlarmEmail_S::TimeToSendEmail()
{
    
    AlarmEmailLock.lock();
    std::vector<AlarmInfo_S> vCurAlarmInfo[ALARM_MAX];
    for (int s32Type = 0; s32Type < ALARM_MAX; s32Type++)
    {
        vCurAlarmInfo[s32Type] = std::move(vAlarmInfo[s32Type]);
        bHasGrpImgData[s32Type] = false;
    }

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        bHasChnSnapData[s32Chn] = false;
    }
    AlarmEmailLock.unlock();

    EmailData_S stEmailData{};
    bool bHaveAlarm = false;
    const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
    GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
    const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
    GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);

    
    stEmailData.AddNetInfoText();

    
    for (int s32Type = 0; s32Type < ALARM_MAX; s32Type++)
    {
        if (vCurAlarmInfo[s32Type].empty())
        {
            continue;
        }

        bHaveAlarm = true;
        char s8Text[256]{};
        std::vector<std::string> vAlarmText;

        
        rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
        rs_sprintf_s(s8Text, sizeof(s8Text), "<p>%s:", GetAlarmTitleName((AlarmType_E)s32Type).c_str());
        vAlarmText.push_back(s8Text);

        
        for (int i = 0; i < vCurAlarmInfo[s32Type].size(); i++)
        {
            
            AlarmInfo_S &stAlarmInfo = vCurAlarmInfo[s32Type][vCurAlarmInfo[s32Type].size() - i - 1];

            if ((s32Type == ALARM_FR) || (s32Type == ALARM_LPR)) 
            {
                rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                rs_sprintf_s(s8Text, sizeof(s8Text), "%d. Channel: CH%d", i + 1, stAlarmInfo.s32Chn + 1);
                vAlarmText.push_back(s8Text);

                rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                rs_sprintf_s(s8Text, sizeof(s8Text), "Name: %s", stAlarmInfo.sObjName.c_str());
                vAlarmText.push_back(s8Text);

                rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                rs_sprintf_s(s8Text, sizeof(s8Text), "Group: %s", stAlarmInfo.sGrpName.c_str());
                vAlarmText.push_back(s8Text);

                rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                rs_sprintf_s(s8Text, sizeof(s8Text), "Time: %04d-%02d-%02d %02d:%02d:%02d",
                             stAlarmInfo.stTime.year, stAlarmInfo.stTime.month, stAlarmInfo.stTime.day,
                             stAlarmInfo.stTime.hour, stAlarmInfo.stTime.minute, stAlarmInfo.stTime.second);
                vAlarmText.push_back(s8Text);

                
                if (false == stAlarmInfo.stGrpImgInfo.sName.empty())
                {
                    rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                    rs_sprintf_s(s8Text, sizeof(s8Text), "&nbsp;&nbsp;&nbsp;&nbsp;%s", stAlarmInfo.stGrpImgInfo.sName.c_str());
                    vAlarmText.push_back(s8Text);

                    stEmailData.AddAnnex(stAlarmInfo.stGrpImgInfo);
                }
            }
            else 
            {
                rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
#if (MAX_CHN_NUM > 1)
                if ((s32Type == ALARM_IO) || (s32Type == ALARM_SOUND_DETECTION) ||
                    (s32Type == ALARM_RSD)) 
                {
                    if (s32Type == ALARM_IO) 
                    {
                        rs_sprintf_s(s8Text, sizeof(s8Text), "%d. [Local<-%d] %04d/%02d/%02d %02d:%02d:%02d",
                                     i + 1, stAlarmInfo.s32Chn + 1, stAlarmInfo.stTime.year,
                                     stAlarmInfo.stTime.month, stAlarmInfo.stTime.day, stAlarmInfo.stTime.hour,
                                     stAlarmInfo.stTime.minute, stAlarmInfo.stTime.second);
                    }
                    else
                    {
                        rs_sprintf_s(s8Text, sizeof(s8Text), "%d. %04d/%02d/%02d %02d:%02d:%02d",
                                     i + 1, stAlarmInfo.stTime.year, stAlarmInfo.stTime.month,
                                     stAlarmInfo.stTime.day, stAlarmInfo.stTime.hour,
                                     stAlarmInfo.stTime.minute, stAlarmInfo.stTime.second);
                    }
                }
                else
                {
                    rs_sprintf_s(s8Text, sizeof(s8Text), "%d. [CH%d] %s %04d/%02d/%02d %02d:%02d:%02d",
                                 i + 1, stAlarmInfo.s32Chn + 1, pstOsdParam[stAlarmInfo.s32Chn][OSD_CHN_NAME].Content,
                                 stAlarmInfo.stTime.year, stAlarmInfo.stTime.month, stAlarmInfo.stTime.day,
                                 stAlarmInfo.stTime.hour, stAlarmInfo.stTime.minute, stAlarmInfo.stTime.second);
                }
#else
                rs_sprintf_s(s8Text, sizeof(s8Text), "%d. %s %04d/%02d/%02d %02d:%02d:%02d",
                             i + 1, pstKeyParam->DeviceName, stAlarmInfo.stTime.year,
                             stAlarmInfo.stTime.month, stAlarmInfo.stTime.day,
                             stAlarmInfo.stTime.hour, stAlarmInfo.stTime.minute, stAlarmInfo.stTime.second);
#endif
                vAlarmText.push_back(s8Text);

                
                for (auto iter = stAlarmInfo.mapChnSnapInfo.begin();
                     iter != stAlarmInfo.mapChnSnapInfo.end();
                     iter++)
                {
                    rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                    rs_sprintf_s(s8Text, sizeof(s8Text), "&nbsp;&nbsp;&nbsp;&nbsp;%s", iter->second.sName.c_str());
                    vAlarmText.push_back(s8Text);

                    stEmailData.AddAnnex(iter->second);
                }
            }
        }

        
        
        for (int i = 0; i < vAlarmText.size(); i++)
        {
            stEmailData.AddText(vAlarmText[i]);

            if (i == vAlarmText.size() - 1)
            {
                stEmailData.AddText("</p>");
            }
            else
            {
                stEmailData.AddText("<br/>");
            }
        }
    }

    
    if (bHaveAlarm == false)
    {
        return;
    }

    
    for (int i = 0; i < 3; i++)
    {
		if(pstEmail->EmailType) //others
		{
			if (CURLE_OK == EmailManage::Instance()->SendEmail(stEmailData))
			{
				DEBUG("SendEmail success");
				break;
			}
			else
			{
				CDEBUG(DBG_COLOR_RED, "SendEmail failed");
				sleep(3);
			}
		}
		else //outlook
		{
#ifdef _SUPPORT_OUTLOOK_EMAIL_
			if (0 == EmailManage::Instance()->m_pstOutlookEmail->sendOutlookEmail(stEmailData))
			{
				DEBUG("SendEmail success");
				break;
			}
			else
			{
				CDEBUG(DBG_COLOR_RED, "SendEmail failed");
				sleep(3);
			}
#endif
		}
    }
}
 std::string EmailManage::AlarmEmail_S::GetAlarmTitleName(AlarmType_E eType)
{
    if (eType == ALARM_MOTION)
        return "Motion detection";
    else if (eType == ALARM_IO)
        return "IO";
    else if (eType == ALARM_PEALINE)
        return "Line Crossing";
    else if (eType == ALARM_OSC)
        return "Stationary Object";
    else if (eType == ALARM_OD)
        return "Video Tampering";
    else if (eType == ALARM_PEAAREA)
        return "Perimeter Intrusion";
    else if (eType == ALARM_PD)
        return "Pedestrian & Vehicle Detection";
    else if (eType == ALARM_MULTITYPE)
        return "Multi Type Recognition";
    else if (eType == ALARM_FD)
        return "Face Detection";
    else if (eType == ALARM_FD_ATRRIBUTE)
        return "Face Attribute Detection";
    else if (eType == ALARM_CC)
        return "Cross Counting";
    else if (eType == ALARM_CD)
        return "Crowd Density Detection";
    else if (eType == ALARM_QD)
        return "Queue Length Detection";
    else if (eType == ALARM_LPD)
        return "License Plate Detection";
    else if (eType == ALARM_MOTION_PIR)
        return "PIR";
    else if (eType == ALARM_SOUND_DETECTION)
        return "Sound Detection";
    else if (eType == ALARM_RSD)
        return "Rare Sound Detection";
    else if (eType == ALARM_FIREDETECTION)
        return "Fire Detection";
    else if (eType == ALARM_MEASURE)
        return "Measurement";
    else if (eType == ALARM_INTRUSION)
        return "Intrusion Detection";
    else if (eType == ALARM_REGIONENTRANCE)
        return "Region Entrance Detection";
    else if (eType == ALARM_REGIONEXITING)
        return "Region Exiting Detection";
    else if (eType == ALARM_COMBINED)
        return "combination alarm";
    else if (eType == ALARM_FR)
        return "Face Recognition";
    else if (eType == ALARM_LPR)
        return "Plate Recognition";
    else
        CDEBUG(DBG_COLOR_RED, "Not match eType = %d", eType);

    return "Undefine";
}
 std::string EmailManage::AlarmEmail_S::GetAlarmSnapName(AlarmType_E eType)
{
    if (eType == ALARM_MOTION)
        return "Motion";
    else if (eType == ALARM_IO)
        return "IO";
    else if (eType == ALARM_PEALINE)
        return "PerimeterLine";
    else if (eType == ALARM_OSC)
        return "GoodsLostLegacy";
    else if (eType == ALARM_OD)
        return "VideoTampering";
    else if (eType == ALARM_PEAAREA)
        return "PerimeterZone";
    else if (eType == ALARM_PD)
        return "Pedestrian&VehicleDetection";
    else if (eType == ALARM_MULTITYPE)
        return "MultiTypeRecognition";
    else if (eType == ALARM_FD)
        return "FaceDetection";
    else if (eType == ALARM_FD_ATRRIBUTE)
        return "FaceAttributeDetection";
    else if (eType == ALARM_CC)
        return "CrossCounting";
    else if (eType == ALARM_CD)
        return "CrowdDensityDetection";
    else if (eType == ALARM_QD)
        return "QueueLengthDetection";
    else if (eType == ALARM_LPD)
        return "LicensePlateDetection";
    else if (eType == ALARM_MOTION_PIR)
        return "PIR";
    else if (eType == ALARM_SOUND_DETECTION)
        return "SoundDetection";
    else if (eType == ALARM_RSD)
        return "RareSoundDetection";
    else if (eType == ALARM_FIREDETECTION)
        return "FireDetection";
    else if (eType == ALARM_MEASURE)
        return "Measurement";
    else if (eType == ALARM_INTRUSION)
        return "IntrusionDetection";
    else if (eType == ALARM_REGIONENTRANCE)
        return "RegionEntranceDetection";
    else if (eType == ALARM_REGIONEXITING)
        return "RegionExitingDetection";
    else if (eType == ALARM_COMBINED)
        return "CombinationAlarm";
    else
        CDEBUG(DBG_COLOR_RED, "Not match eType = %d", eType);

    return "Undefine";
}



unsigned int EmailManage::AlarmEmail_S::GetIntervalTime()
{
    const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);

    unsigned int u32IntervalTime = 60000;

    if (pstEmail->Intervaltime == 0) // 1min
    {
        u32IntervalTime = 60000;
    }
    else if (pstEmail->Intervaltime == 1) // 3min
    {
        u32IntervalTime = 180000;
    }
    else if (pstEmail->Intervaltime == 2) // 5min
    {
        u32IntervalTime = 300000;
    }
    else if (pstEmail->Intervaltime == 3) // 10min
    {
        u32IntervalTime = 600000;
    }

    DEBUG("u32IntervalTime = %u", u32IntervalTime);
    return u32IntervalTime;
}


void EmailManage::AlarmEmail_S::UpdateTimer()
{
    RsMuteLock::RsObjLock Lock(AlarmEmailLock);

    const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);

    if (pstEmail->EmailSwitch)
    {
        if (s32TimerId == -1)
        {
            s32TimerId = TimerPool::startTimer(GetIntervalTime(),
                                               std::bind(&EmailManage::AlarmEmail_S::TimeToSendEmail, this),
                                               {"SendAlarmEmail"});
            DEBUG("Start send alarm email timer ok, s32TimerId = %d", s32TimerId);
        }
        else
        {
            TimerPool::setInterval(s32TimerId, GetIntervalTime());
        }
    }
    else
    {
        if (s32TimerId >= 0)
        {
            TimerPool::killTimer(s32TimerId);
            s32TimerId = -1;
        }

        for (int s32Type = 0; s32Type < ALARM_MAX; s32Type++)
        {
            vAlarmInfo[s32Type].clear();
            bHasGrpImgData[s32Type] = false;
        }

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            bHasChnSnapData[s32Chn] = false;
        }
    }
}

EmailManage::AlarmEmail_S::AlarmEmail_S()
{
    for (int s32Type = 0; s32Type < ALARM_MAX; s32Type++)
    {
        vAlarmInfo[s32Type].clear();
        bHasGrpImgData[s32Type] = false;
    }

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        bHasChnSnapData[s32Chn] = false;
    }

    UpdateTimer();
}

EmailManage::AlarmEmail_S::~AlarmEmail_S()
{
    if (s32TimerId >= 0)
    {
        TimerPool::killTimer(s32TimerId);
        s32TimerId = -1;
    }
}
 unsigned int EmailManage::CurlReadDataCb(char *ptr, unsigned int size, unsigned int nmemb, void *userdata)
{
    std::stringstream *ps = (std::stringstream *)userdata;
    ps->read(ptr, (size * nmemb));
    return ps->gcount();
}
 int EmailManage::SendEmail(EmailData_S &stEmailData)
{
    
    unsigned char u8Count = 0;
    while (0 != pthread_mutex_trylock(&m_SendEmailLock))
    {
        if (u8Count++ >= 5)
        {
            CDEBUG(DBG_COLOR_RED, "m_SendEmailLock timeout");
            return CURLE_OPERATION_TIMEDOUT;
        }
        else
        {
            sleep(1);
        }
    }

    if (m_pCurl == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "m_pCurl is null");
        pthread_mutex_unlock(&m_SendEmailLock);
        return CURLE_FAILED_INIT;
    }

    const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    if (stEmailData.pstParam == NULL)
    {
        GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
    }
    else
    {
        pstEmail = stEmailData.pstParam;
    }

    
    struct curl_slist *pstRcvList = NULL;
    for (int i = 0; i < 3; i++)
    {
        if (strlen(pstEmail->To[i]))
        {
            pstRcvList = curl_slist_append(pstRcvList, pstEmail->To[i]);
        }
    }
    curl_easy_setopt(m_pCurl, CURLOPT_MAIL_RCPT, pstRcvList);

    
    std::stringstream sEmailData;
    stEmailData.GetEmailData(sEmailData);
    sEmailData.flush();
    curl_easy_setopt(m_pCurl, CURLOPT_READDATA, (void *)&sEmailData);

    
    if (stEmailData.pstParam)
    {
        curl_easy_setopt(m_pCurl, CURLOPT_USERNAME, pstEmail->usename);  
        curl_easy_setopt(m_pCurl, CURLOPT_MAIL_FROM, pstEmail->usename); 
        curl_easy_setopt(m_pCurl, CURLOPT_PASSWORD, pstEmail->Password); 

        
        std::stringstream sUrl;
        if (pstEmail->SSLSwitch == 0) // OFF
        {
            sUrl << "smtp://" << pstEmail->SMTP << ":" << pstEmail->Port;
        }
        else if ((pstEmail->SSLSwitch == 1) || (pstEmail->SSLSwitch == 2)) // SSL / TLS
        {
            sUrl << "smtps://" << pstEmail->SMTP;
        }
        else if ((pstEmail->Port == 465) || (pstEmail->Port == 994)) // AUTO
        {
            sUrl << "smtps://" << pstEmail->SMTP;
        }
        else // AUTO
        {
            sUrl << "smtp://" << pstEmail->SMTP << ":" << pstEmail->Port;
        }
        curl_easy_setopt(m_pCurl, CURLOPT_URL, sUrl.str().c_str());
    }

    
    CURLcode CurlCode = curl_easy_perform(m_pCurl);

    
    if (stEmailData.pstParam)
    {
        UpdateEmailParam();
    }

    
    curl_slist_free_all(pstRcvList);

    
    if (CURLE_OK == CurlCode)
    {
        DEBUG("ok");
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "curl_easy_perform failed, ret = %d", CurlCode);
    }

    pthread_mutex_unlock(&m_SendEmailLock);
    return CurlCode;
}



bool EmailManage::UpdateEmailParam()
{
    const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);

    if (pstEmail->EmailSwitch)
    {
        if (m_pCurl == NULL)
        {
            m_pCurl = curl_easy_init();
            if (m_pCurl == NULL)
            {
                CDEBUG(DBG_COLOR_RED, "curl_easy_init failed");
                return false;
            }

            
            curl_easy_setopt(m_pCurl, CURLOPT_SASL_IR, 1L);                  
            curl_easy_setopt(m_pCurl, CURLOPT_USE_SSL, CURLUSESSL_TRY);      
            
            
            curl_easy_setopt(m_pCurl, CURLOPT_SSL_CIPHER_LIST, "ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305");
            
            curl_easy_setopt(m_pCurl, CURLOPT_SSL_VERIFYPEER, 1L);
            curl_easy_setopt(m_pCurl, CURLOPT_SSL_VERIFYHOST, 2L);
            curl_easy_setopt(m_pCurl, CURLOPT_CAINFO, CACERT_PATH);
            curl_easy_setopt(m_pCurl, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
            curl_easy_setopt(m_pCurl, CURLOPT_CONNECTTIMEOUT, 5L);           
            curl_easy_setopt(m_pCurl, CURLOPT_TIMEOUT, 10L);                 
            curl_easy_setopt(m_pCurl, CURLOPT_READFUNCTION, CurlReadDataCb); 
            curl_easy_setopt(m_pCurl, CURLOPT_HEADER, 0L);                   
            curl_easy_setopt(m_pCurl, CURLOPT_UPLOAD, 1L);                   
            curl_easy_setopt(m_pCurl, CURLOPT_MAIL_RCPT_ALLLOWFAILS, 1L);    
            
        }

        curl_easy_setopt(m_pCurl, CURLOPT_USERNAME, pstEmail->usename);  
        curl_easy_setopt(m_pCurl, CURLOPT_MAIL_FROM, pstEmail->usename); 
        curl_easy_setopt(m_pCurl, CURLOPT_PASSWORD, pstEmail->Password); 

        
        std::stringstream sUrl;
        if (pstEmail->SSLSwitch == 0) // OFF
        {
            sUrl << "smtp://" << pstEmail->SMTP << ":" << pstEmail->Port;
        }
        else if ((pstEmail->SSLSwitch == 1) || (pstEmail->SSLSwitch == 2)) // SSL / TLS
        {
            sUrl << "smtps://" << pstEmail->SMTP;
        }
        else if ((pstEmail->Port == 465) || (pstEmail->Port == 994)) // AUTO
        {
            sUrl << "smtps://" << pstEmail->SMTP;
        }
        else // AUTO
        {
            sUrl << "smtp://" << pstEmail->SMTP << ":" << pstEmail->Port;
        }
        curl_easy_setopt(m_pCurl, CURLOPT_URL, sUrl.str().c_str());
    }
    else
    {
        if (m_pCurl)
        {
            curl_easy_cleanup(m_pCurl);
            m_pCurl = NULL;
        }
    }

    
    if (m_pstAlarmEmail)
    {
        m_pstAlarmEmail->UpdateTimer();
    }

    DEBUG("ok");
    return true;
}



void EmailManage::AddAlarmEmail(AlarmInfo_S &stAlarmInfo)
{
    const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
    if (pstEmail->EmailSwitch)
    {
        
        
        if (m_pstAlarmEmail == NULL)
        {
            m_pstAlarmEmail = new AlarmEmail_S;
        }

        m_pstAlarmEmail->AddAlarm(stAlarmInfo);
    }
}

EmailManage::EmailManage()
{
    pthread_mutex_init(&m_SendEmailLock, NULL);

    Cmder::system("echo LOCALHOST >/proc/sys/kernel/hostname"); 
    UpdateEmailParam();

	#if defined(_SUPPORT_OUTLOOK_EMAIL_)
	if (m_pstOutlookEmail == NULL)
	{
		m_pstOutlookEmail = new OutlookEmail_S;
	}
	#endif
}

EmailManage::~EmailManage()
{
    if (m_pCurl)
    {
        curl_easy_cleanup(m_pCurl);
    }

    pthread_mutex_destroy(&m_SendEmailLock);
}

#if defined(_SUPPORT_OUTLOOK_EMAIL_)
std::string UrlEncode(const char* str) 
{
    std::string encodedString = "";
    while (*str)
    {
        
        if (isalnum((unsigned char)*str) || strchr("-_.~", *str))
        {
            encodedString += *str;
        }
        else
        {
            char buf[4];
            rs_snprintf_s(buf, sizeof(buf), sizeof(buf)-1, "%%%02X", (unsigned char)*str);
            encodedString += buf;
        }
        str++;
    }
    return encodedString;
}

static size_t curlAuthWtCb(void *pvPtr, size_t uiSz, size_t uiNum, void *pvDt)
{
    size_t _uiSz = uiSz * uiNum;
    if (pvDt && _uiSz)
    {
        std::string *_psrDt = (std::string *)pvDt;
        *_psrDt = (char *)pvPtr;
    }

//    if (NULL != pvPtr)
//        printf("curlAuthWtCb:%s.\n", (char *)pvPtr);
    return _uiSz;
}



void EmailManage::EmailData_S::GetOutlookEmailData(std::stringstream &sEmailData)
{
	RsMuteLock::RsObjLock Lock(EmailDataLock);

	sEmailData.clear();

	
	if (false == sText.empty())
	{
		sEmailData << sText;
		sEmailData << "\r\n";
	}
}

bool EmailManage::OutlookEmail_S::outlookEmailEnable()
{
	const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
	GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
    if (pstEmail->EmailSwitch && pstEmail->EmailType == 0)
        return true;
    else
        return false;
}

static void *asyncExeThd(void *pvParm)
{
    struct THREAD_PARAM_T
    {
        char arcNm[16];
        std::function<void()> fnExe;
    };


    if (NULL == pvParm)
        return NULL;

    struct THREAD_PARAM_T *_pstParm = (struct THREAD_PARAM_T *)pvParm;
    prctl(PR_SET_NAME, (unsigned long)_pstParm->arcNm, 0, 0, 0);
    _pstParm->fnExe();
    delete _pstParm;
    return NULL;
}


void EmailManage::OutlookEmail_S::activeOutlookEmail(std::function<void(int)> fnCb)
{
	if (!outlookEmailEnable())
	{
		DEBUG("outlookEmail has no be enable!!!");
		return;
	}

	struct THREAD_PARAM_T
    {
        char arcNm[16];
        std::function<void()> fnExe;
    };

    struct THREAD_PARAM_T *_pstParm = new struct THREAD_PARAM_T;
    if (NULL == _pstParm)
    {
		DEBUG("Failed to allocate memory!!!");
        if (fnCb)
            fnCb(-1);
    }
    else
    {
        DEBUG("CreateNormalThread getDeviceCodeByUrl");
        rs_snprintf_s(_pstParm->arcNm, sizeof(_pstParm->arcNm), sizeof(_pstParm->arcNm)-1, "%s", "activeEmail");
        _pstParm->fnExe = std::bind(&EmailManage::OutlookEmail_S::getDeviceCodeByUrl, this, fnCb);
        if (CreateNormalThread(asyncExeThd, _pstParm, 64 * 1024) < 0)
        {
			DEBUG("Failed to create thread!!!");
            delete _pstParm;
            if (fnCb)
                fnCb(-1);
        }
    }
}

void EmailManage::OutlookEmail_S::enableOutlookEmail()
{
	TimerPool::singleShot(10, std::bind(&EmailManage::OutlookEmail_S::refreshAccessToken, this), TimerDriverType("10refreshAccessToken"));
}

void EmailManage::OutlookEmail_S::disableOutlookEmail()
{
    stopGetTokenTimer(); 
    stopRefreshAcsToken(); 

    pthread_mutex_lock(&m_tkMtCtl);
    m_bActiveStatus = EMAIL_UNACTIVATED;
    m_intervalTime = 0;
    m_durationTime = 0;
    m_srDeviceCode.clear();
    m_srUserCode.clear();
    m_srVerifUrl.clear();
    m_srAccessToken.clear();
    pthread_mutex_unlock(&m_tkMtCtl);
}

void EmailManage::OutlookEmail_S::deactivateOutlookEmail()
{
    stopGetTokenTimer(); 
    stopRefreshAcsToken(); 

    pthread_mutex_lock(&m_tkMtCtl);
    m_intervalTime = 0;
    m_durationTime = 0;
    m_srDeviceCode.clear();
    m_srUserCode.clear();
    m_srVerifUrl.clear();
    m_srAccessToken.clear();
    m_srRefreshToken.clear();
	m_bActiveStatus = EMAIL_UNACTIVATED;

	IpcSysJsonPara::NewEmailParam_t emailParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam);
    memset(emailParam.RefreshToken, 0,sizeof(emailParam.RefreshToken));
	memset(emailParam.OutlookAcount, 0,sizeof(emailParam.OutlookAcount));
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam, true);
    pthread_mutex_unlock(&m_tkMtCtl);
}

void EmailManage::OutlookEmail_S::getDeviceCodeByUrl(std::function<void(int)> fnCb)
{
    stopGetTokenTimer(); 

     
    struct curl_slist *_pstHd = NULL;
    _pstHd = curl_slist_append(_pstHd,
            "Content-Type: application/x-www-form-urlencoded");

    std::string srSmtpSendUrl = UrlEncode(MAIL_SEND_URL);
    std::string postField;
    postField.reserve(1024);
    postField.append("client_id=").append(CLIENT_ID);
    postField.append("&scope=").append("openid offline_access").append(" ").append("email ").append(
            srSmtpSendUrl);

     
    long respCode = 0;
    std::string _srRcvDt;
    std::string _srUrl = GET_DEVICE_CODE_URL;
    if (0 == sendDataToOutlookServer("POST", _srUrl, _pstHd, postField.c_str(),
            postField.size(), _srRcvDt, &respCode) && 200 == respCode)
    {
         
        hl::json::document _clDoc;
        if (_clDoc.Parse(_srRcvDt.c_str()).HasParseError())
        {
			DEBUG("The json format is wrong");
            if (fnCb)
                fnCb(-1);
        }
        else
        {
            if (_clDoc.HasMember("device_code")
                    && _clDoc["device_code"].IsString())
            {
                pthread_mutex_lock(&m_tkMtCtl);
                m_srDeviceCode = _clDoc["device_code"].GetString();

                if (_clDoc.HasMember("user_code")
                        && _clDoc["user_code"].IsString())
                    m_srUserCode = _clDoc["user_code"].GetString();

                if (_clDoc.HasMember("verification_uri")
                        && _clDoc["verification_uri"].IsString())
                    m_srVerifUrl = _clDoc["verification_uri"].GetString();

                if (_clDoc.HasMember("expires_in")
                        && _clDoc["expires_in"].IsInt())
                    m_durationTime = _clDoc["expires_in"].GetInt();

                if (_clDoc.HasMember("interval")
                        && _clDoc["interval"].IsInt())
                    m_intervalTime = _clDoc["interval"].GetInt();
                pthread_mutex_unlock(&m_tkMtCtl);
				DEBUG("user_code:%s, verification_uri:%s", m_srUserCode.c_str(), m_srVerifUrl.c_str());

				
                if (!m_srDeviceCode.empty())
                {
                    startGetTokenTimer(m_intervalTime);
                    if (fnCb)
                        fnCb(0);
                }
                else
                {
					DEBUG("The device code is empty!");
                    if (fnCb)
                        fnCb(-1);
                }
            }
            else
            {
				DEBUG("The json format is wrong!");
                if (fnCb)
                    fnCb(-1);
            }
        }
    }
    else
    {
		DEBUG("Failed to send Data To Outlook Server!");
        if (fnCb)
            fnCb(-1);
    }
}

int EmailManage::OutlookEmail_S::getUserCodeAndUrl()
{
	if (!outlookEmailEnable())
	{
		DEBUG("outlookEmail has no be enable!!!");
		return -1;
	}

    stopGetTokenTimer(); 

     
    struct curl_slist *_pstHd = NULL;
    _pstHd = curl_slist_append(_pstHd,
            "Content-Type: application/x-www-form-urlencoded");

    std::string srSmtpSendUrl = UrlEncode(MAIL_SEND_URL);
    std::string postField;
    postField.reserve(1024);
    postField.append("client_id=").append(CLIENT_ID);
    postField.append("&scope=").append("openid offline_access").append(" ").append("email ").append(
            srSmtpSendUrl);

     
    long respCode = 0;
    std::string _srRcvDt;
    std::string _srUrl = GET_DEVICE_CODE_URL;
    if (0 == sendDataToOutlookServer("POST", _srUrl, _pstHd, postField.c_str(),
            postField.size(), _srRcvDt, &respCode) && 200 == respCode)
    {
         
        hl::json::document _clDoc;
        if (_clDoc.Parse(_srRcvDt.c_str()).HasParseError())
        {
			DEBUG("The json format is wrong");
			return -1;
		}
		else
        {
            if (_clDoc.HasMember("device_code")
                    && _clDoc["device_code"].IsString())
            {
                pthread_mutex_lock(&m_tkMtCtl);
                m_srDeviceCode = _clDoc["device_code"].GetString();

                if (_clDoc.HasMember("user_code")
                        && _clDoc["user_code"].IsString())
                    m_srUserCode = _clDoc["user_code"].GetString();

                if (_clDoc.HasMember("verification_uri")
                        && _clDoc["verification_uri"].IsString())
                    m_srVerifUrl = _clDoc["verification_uri"].GetString();

                if (_clDoc.HasMember("expires_in")
                        && _clDoc["expires_in"].IsInt())
                    m_durationTime = _clDoc["expires_in"].GetInt();

                if (_clDoc.HasMember("interval")
                        && _clDoc["interval"].IsInt())
                    m_intervalTime = _clDoc["interval"].GetInt();
                pthread_mutex_unlock(&m_tkMtCtl);
				DEBUG("user_code:%s, verification_uri:%s", m_srUserCode.c_str(), m_srVerifUrl.c_str());

				
                if (!m_srDeviceCode.empty())
                {
                    startGetTokenTimer(m_intervalTime);
					return 1;
				}
				else
                {
					DEBUG("The device code is empty!");
                    return -1;
                }
            }
            else
            {
				DEBUG("The json format is wrong!");
                return -1;
            }
        }
    }
    else
    {
		DEBUG("Failed to send Data To Outlook Server!");
        return -1;
    }
}

void EmailManage::OutlookEmail_S::getAccessToken()
{
    if (m_srDeviceCode.empty())
    {
		DEBUG("The device code is empty!");
        return;
    }

     
    struct curl_slist *_pstHd = NULL;
    _pstHd = curl_slist_append(_pstHd,
            "Content-Type: application/x-www-form-urlencoded");

     
    std::string postField;
    postField.reserve(1024);
    postField.append("client_id=").append(CLIENT_ID);
    postField.append("&grant_type=").append(
            "urn:ietf:params:oauth:grant-type:device_code");
    pthread_mutex_lock(&m_tkMtCtl);
    postField.append("&device_code=").append(m_srDeviceCode);
    pthread_mutex_unlock(&m_tkMtCtl);

     
    long respCode = 0;
    std::string _srRcvDt;
    std::string _srUrl = REQUEST_ACCESS_TOKEN_URL;
    if (0 == sendDataToOutlookServer("POST", _srUrl, _pstHd, postField.c_str(),
            postField.size(), _srRcvDt, &respCode))
    {
         
        hl::json::document _clDoc;
        if (_clDoc.Parse(_srRcvDt.c_str()).HasParseError())
        {
			DEBUG("The json format is wrong!");
        }
        else
        {
            if (200 == respCode)
            {
                if (_clDoc.HasMember("access_token")
                        && _clDoc["access_token"].IsString())
                {
                    pthread_mutex_lock(&m_tkMtCtl);
                    m_srAccessToken = _clDoc["access_token"].GetString();
                    pthread_mutex_unlock(&m_tkMtCtl);

					IpcSysJsonPara::NewEmailParam_t emailParam, emailParamBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam);
					rs_memcpy_s(&emailParamBp, sizeof(emailParamBp), &emailParam, sizeof(emailParam));

                    if (_clDoc.HasMember("refresh_token")
                            && _clDoc["refresh_token"].IsString())
                    {
                        m_bActiveStatus = EMAIL_ACTIVATED;
                        pthread_mutex_lock(&m_tkMtCtl);
                        m_srRefreshToken = _clDoc["refresh_token"].GetString();
						DEBUG("refresh_token:%s", m_srRefreshToken.c_str());

                        pthread_mutex_unlock(&m_tkMtCtl);
						rs_snprintf_s(emailParam.RefreshToken, sizeof(emailParam.RefreshToken), sizeof(emailParam.RefreshToken)-1, "%s", m_srRefreshToken.c_str());
                    }

                    if (_clDoc.HasMember("expires_in")
                            && _clDoc["expires_in"].IsInt())
                    {
                        
                        
                        int time = _clDoc["expires_in"].GetInt();
						CDEBUG(DBG_COLOR_RED, "time:%d", time);
                        startRefreshAcsToken(time - 5 * 60); 
                        stopGetTokenTimer(); 
                    }

                    if (_clDoc.HasMember("id_token")
                            && _clDoc["id_token"].IsString())
                    {
                        
                        std::string srIdToken = _clDoc["id_token"].GetString();
                        std::string srKey = "email";
                        m_srEmailAccount = parse_jwt_payload_value(srIdToken, srKey);
						CDEBUG(DBG_COLOR_RED, "m_srEmailAccount:%s", m_srEmailAccount.c_str());
						rs_strncpy_s(emailParam.OutlookAcount, sizeof(emailParam.OutlookAcount), m_srEmailAccount.c_str(), m_srEmailAccount.size());
                    }

					if (memcmp(&emailParam, &emailParamBp, sizeof(emailParam)))
					{
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam, true);
					}
                }
            }
            else
            {
                if (_clDoc.HasMember("error")
                    && _clDoc["error"].IsString())
                {
                    m_bActiveStatus = EMAIL_UNACTIVATED;
                    std::string srError = _clDoc["error"].GetString();
                    if (srError != std::string("expired_token"))
                    {
                        
                        startGetTokenTimer(m_intervalTime);
                    }
                    else
                    {
                        
                        pthread_mutex_lock(&m_tkMtCtl);
                        m_srDeviceCode.clear();
                        pthread_mutex_unlock(&m_tkMtCtl);
                        stopGetTokenTimer();
						CDEBUG(DBG_COLOR_RED, "the device code expired!");
                    }
                }
            }
        }
    }
    else
    {
		DEBUG("Failed to send Data To Outlook Server!");
        if (m_durationTime > 0)
        {
            m_durationTime = m_durationTime - m_intervalTime;
            startGetTokenTimer(m_intervalTime);
        }
        else
        {
            m_durationTime = 0;
            stopGetTokenTimer();
        }
    }
}

void EmailManage::OutlookEmail_S::startGetTokenTimer(int time)
{
    pthread_mutex_lock(&m_tmMtCtl);
    if (!m_srDeviceCode.empty())
    {
		int times = 0;
        bool bsetTimer = false;
        if (m_getTkTmId != INVALID_TIMER)
            bsetTimer = TimerPool::resetTimer(m_getTkTmId, time * 1000);

        if (false == bsetTimer)
            m_getTkTmId = TimerPool::startTimer(time * 1000,
                std::bind(&EmailManage::OutlookEmail_S::getAccessToken, this), times,
                TimerDriverType("11getAccessToken"));
    }
    else
    {
        if (m_getTkTmId != INVALID_TIMER)
        {
            TimerPool::killTimer(m_getTkTmId);
            m_getTkTmId = INVALID_TIMER;
        }
    }
    pthread_mutex_unlock(&m_tmMtCtl);
}

void EmailManage::OutlookEmail_S::stopGetTokenTimer()
{
    pthread_mutex_lock(&m_tmMtCtl);
    if (m_getTkTmId != INVALID_TIMER)
    {
        TimerPool::killTimer(m_getTkTmId);
        m_getTkTmId = INVALID_TIMER;
    }
    pthread_mutex_unlock(&m_tmMtCtl);
}

void EmailManage::OutlookEmail_S::startRefreshAcsToken(int time)
{
    pthread_mutex_lock(&m_tmMtCtl);
    if (!m_srRefreshToken.empty())
    {
        bool bsetTimer = false;
        if (m_rfTkTmId != INVALID_TIMER)
            bsetTimer = TimerPool::resetTimer(m_rfTkTmId, time * 1000);

        if (false == bsetTimer)
            m_rfTkTmId = TimerPool::startTimer(time * 1000,
                std::bind(&EmailManage::OutlookEmail_S::refreshAccessToken, this), -1,
                TimerDriverType("12refreshAccessToken"));
    }
    else
    {
        if (m_rfTkTmId != INVALID_TIMER)
        {
            TimerPool::killTimer(m_rfTkTmId);
            m_rfTkTmId = INVALID_TIMER;
        }
    }
    pthread_mutex_unlock(&m_tmMtCtl);
}

void EmailManage::OutlookEmail_S::stopRefreshAcsToken()
{
    pthread_mutex_lock(&m_tmMtCtl);
    if (m_rfTkTmId != INVALID_TIMER)
    {
        TimerPool::killTimer(m_rfTkTmId);
        m_rfTkTmId = INVALID_TIMER;
    }
    pthread_mutex_unlock(&m_tmMtCtl);
}

void EmailManage::OutlookEmail_S::refreshAccessToken()
{
    if (m_srRefreshToken.empty())
    {
		DEBUG("The refresh token is empty!");
        return;
    }

     
    struct curl_slist *_pstHd = NULL;
    _pstHd = curl_slist_append(_pstHd,
            "Content-Type: application/x-www-form-urlencoded");

     
    std::string postField;
    postField.reserve(512);
    postField.append("client_id=").append(CLIENT_ID);
    postField.append("&grant_type=").append("refresh_token");
    pthread_mutex_lock(&m_tkMtCtl);
    postField.append("&refresh_token=").append(m_srRefreshToken);
    pthread_mutex_unlock(&m_tkMtCtl);

     
    long respCode = 0;
    std::string _srRcvDt;
    std::string _srUrl = REQUEST_ACCESS_TOKEN_URL;
    if (0 == sendDataToOutlookServer("POST", _srUrl, _pstHd, postField.c_str(),
            postField.size(), _srRcvDt, &respCode))
    {
         
        hl::json::document _clDoc;
        if (_clDoc.Parse(_srRcvDt.c_str()).HasParseError())
        {
            startRefreshAcsToken(10); 
			DEBUG("The json format is wrong!");
        }
        else
        {
            if (200 == respCode)
            {
                if (_clDoc.HasMember("access_token")
                        && _clDoc["access_token"].IsString())
                {
                    pthread_mutex_lock(&m_tkMtCtl);
                    m_srAccessToken = _clDoc["access_token"].GetString();
					CDEBUG(DBG_COLOR_RED, "m_srAccessToken:%s", m_srAccessToken.c_str());
                    pthread_mutex_unlock(&m_tkMtCtl);

					IpcSysJsonPara::NewEmailParam_t emailParam, emailParamBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam);
					rs_memcpy_s(&emailParamBp, sizeof(emailParamBp), &emailParam, sizeof(emailParam));

                    if (_clDoc.HasMember("refresh_token")
                            && _clDoc["refresh_token"].IsString())
                    {
                        m_bActiveStatus = EMAIL_ACTIVATED;
                        pthread_mutex_lock(&m_tkMtCtl);
                        m_srRefreshToken = _clDoc["refresh_token"].GetString();
                        pthread_mutex_unlock(&m_tkMtCtl);
						rs_snprintf_s(emailParam.RefreshToken, sizeof(emailParam.RefreshToken), sizeof(emailParam.RefreshToken)-1, "%s", m_srRefreshToken.c_str());
                    }

					if (_clDoc.HasMember("id_token")
                            && _clDoc["id_token"].IsString())
                    {
                        
                        std::string srIdToken = _clDoc["id_token"].GetString();
                        std::string srKey = "email";
                        m_srEmailAccount = parse_jwt_payload_value(srIdToken, srKey);
						CDEBUG(DBG_COLOR_RED, "m_srEmailAccount:%s", m_srEmailAccount.c_str());
						rs_strncpy_s(emailParam.OutlookAcount, sizeof(emailParam.OutlookAcount), m_srEmailAccount.c_str(), m_srEmailAccount.size());
                    }
			
					if (memcmp(&emailParam, &emailParamBp, sizeof(emailParam)))
					{
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam, true);
					}

                    if (_clDoc.HasMember("expires_in")
                            && _clDoc["expires_in"].IsInt())
                    {
                        int time = _clDoc["expires_in"].GetInt();
                        startRefreshAcsToken(time - 5 * 60);
                    }
                }
                else
                {
                    startRefreshAcsToken(10); 
                }
            }
            else
            {
                if (_clDoc.HasMember("error")
                        && _clDoc["error"].IsString())
                {
                    std::string srError = _clDoc["error"].GetString();
                    if (srError == std::string("expired_token")) 
                    {
                        m_bActiveStatus = EMAIL_UNACTIVATED;
                        stopRefreshAcsToken();
						DEBUG("The refresh token expired!");
                    }
                    else
                    {
                        startRefreshAcsToken(10); 
                    }
                }
            }
        }
    }
    else
    {
        startRefreshAcsToken(10); 
    }
}

int EmailManage::OutlookEmail_S::sendOutlookEmail(EmailData_S &stEmailData)
{
    pthread_mutex_lock(&m_tkMtCtl);
    if (m_srAccessToken.empty())
    {
		DEBUG("The access token is empty!");
		pthread_mutex_unlock(&m_tkMtCtl);
        return -1;
    }
    std::string srAcsToken = m_srAccessToken;
	CDEBUG(DBG_COLOR_RED, "srAcsToken:%s", srAcsToken.c_str());
	pthread_mutex_unlock(&m_tkMtCtl);

	const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
	GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
	const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
    GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

     
    struct curl_slist *_pstHd = NULL;
    _pstHd = curl_slist_append(_pstHd, "Content-Type: application/json");
    std::string srAuthBear("Authorization: Bearer");
    srAuthBear.append(" ").append(srAcsToken);
    _pstHd = curl_slist_append(_pstHd, srAuthBear.c_str());

     
    hl::json::document _sndDoc;

    hl::json::Value _jvMsgObj(hl::json::kObjectType);

	DateTime_t stDateTime = SysTimeManage::GetSysTime();
	char s8Title[64]{};
	rs_sprintf_s(s8Title, sizeof(s8Title), "%s %04d/%02d/%02d %02d:%02d:%02d",
					pstKeyParam->DeviceName, stDateTime.year, stDateTime.month, stDateTime.day,
					stDateTime.hour, stDateTime.minute, stDateTime.second);
	std::string strSubject = s8Title;
	_jvMsgObj.AddMember("subject", strSubject, _sndDoc.GetAllocator());

	hl::json::Value _jvObj1(hl::json::kObjectType);
	std::stringstream ssEmailData;
    stEmailData.GetOutlookEmailData(ssEmailData);
    ssEmailData.flush();
	std::string strEmailData = ssEmailData.str();
	_jvObj1.AddMember("contentType", "html", _sndDoc.GetAllocator());
	_jvObj1.AddMember("content", strEmailData, _sndDoc.GetAllocator());
    _jvMsgObj.AddMember("body", _jvObj1, _sndDoc.GetAllocator());
    
    hl::json::Value _jvAddArr(hl::json::kArrayType);
	for (int i = 0; i < 3; i++)
	{
		if(strlen(pstEmail->To[i]))
		{
			std::string receiveEmail = pstEmail->To[i];
			hl::json::Value _jvEmlAddObj(hl::json::kObjectType);
			hl::json::Value _jvAddObj(hl::json::kObjectType);
			_jvAddObj.AddMember("address", receiveEmail, _sndDoc.GetAllocator());
			_jvEmlAddObj.AddMember("emailAddress", _jvAddObj, _sndDoc.GetAllocator());
			_jvAddArr.PushBack(_jvEmlAddObj, _sndDoc.GetAllocator());
		}
    }
    _jvMsgObj.AddMember("toRecipients", _jvAddArr, _sndDoc.GetAllocator());

	/*{
		hl::json::Value _jvSenderObj(hl::json::kObjectType);
		std::string senderEmail = m_srEmailAccount;
		std::string senderName = pstEmail->From;
		hl::json::Value _jvAddObj(hl::json::kObjectType);
		_jvAddObj.AddMember("address", senderEmail, _sndDoc.GetAllocator());
		_jvAddObj.AddMember("name", senderName, _sndDoc.GetAllocator());
		_jvSenderObj.AddMember("emailAddress", _jvAddObj, _sndDoc.GetAllocator());
		_jvMsgObj.AddMember("from", _jvSenderObj, _sndDoc.GetAllocator());
	}

	{
		hl::json::Value _jvSenderObj(hl::json::kObjectType);
		std::string senderEmail = m_srEmailAccount;
		std::string senderName = pstEmail->From;
		hl::json::Value _jvAddObj(hl::json::kObjectType);
		_jvAddObj.AddMember("address", senderEmail, _sndDoc.GetAllocator());
		_jvAddObj.AddMember("name", senderName, _sndDoc.GetAllocator());
		_jvSenderObj.AddMember("emailAddress", _jvAddObj, _sndDoc.GetAllocator());
		_jvMsgObj.AddMember("sender", _jvSenderObj, _sndDoc.GetAllocator());
	}*/

	bool bHasAttach = false;
    hl::json::Value _jvAttachArr(hl::json::kArrayType);
    for (auto it = stEmailData.vAnnex.begin(); it != stEmailData.vAnnex.end(); it++)
    {
		AnnexInfo_S &stAnnexInfo = *it;

		std::string sAnnexEncodeData = Base64Encode(stAnnexInfo.vData.data(), stAnnexInfo.vData.size());

		hl::json::Value _jvAttachObj(hl::json::kObjectType);
        _jvAttachObj.AddMember("@odata.type", "#microsoft.graph.fileAttachment",
                _sndDoc.GetAllocator());
        _jvAttachObj.AddMember("name", stAnnexInfo.sName, _sndDoc.GetAllocator());
        _jvAttachObj.AddMember("contentType", "application/octet-stream", _sndDoc.GetAllocator());
        _jvAttachObj.AddMember("contentBytes", sAnnexEncodeData, _sndDoc.GetAllocator());
        _jvAttachArr.PushBack(_jvAttachObj, _sndDoc.GetAllocator());
		bHasAttach = true;
    }
    _jvMsgObj.AddMember("attachments", _jvAttachArr, _sndDoc.GetAllocator());
	_jvMsgObj.AddMember("hasAttachments", bHasAttach, _sndDoc.GetAllocator());

    _sndDoc.AddMember("message", _jvMsgObj, _sndDoc.GetAllocator());
    _sndDoc.AddMember("saveToSentItems", true, _sndDoc.GetAllocator());

    int _iRet = -1;
    long respCode = 0;
    std::string _srUrl = OUTLOOK_SEND_MAIL_URL;
    hl::json::string _jsrDt(_sndDoc);
    std::string _srRcvDt;
    if (0 == sendDataToOutlookServer("POST", _srUrl, _pstHd, _jsrDt.data(),
            _jsrDt.size(), _srRcvDt, &respCode))
    {
        
        if (202 == respCode)
        {
			DEBUG("Email sent successfully!");
            _iRet = 0;
        }
        else
        {
			DEBUG("Failed to send mail! <respCode:%ld>!", respCode);
            _iRet = -1;
        }
    }
    else
    {
        
        _iRet = -1;
		DEBUG("Failed to send mail!");
    }

    return _iRet;
}

int EmailManage::OutlookEmail_S::sendDataToOutlookServer(std::string srMtd,
        std::string &srUrl, struct curl_slist *pstHd, const char *pSndDt,
        unsigned int uiSz, std::string &srRcvDt, long *pRespCode)
{
    if (srMtd.empty() || srUrl.empty() || NULL == pSndDt || 0 == uiSz)
    {
		DEBUG("Incorrect input parameters!");
        return -1;
    }

     
    CURL *pCurl = curl_easy_init();
    if (NULL == pCurl)
    {
		DEBUG("Failed to initialize curl!");
        return -1;
    }

     
    curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 10L);  
    curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 30L);  
    curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L);  
    curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, curlAuthWtCb);  
    curl_easy_setopt(pCurl, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
    
    curl_easy_setopt(pCurl, CURLOPT_SSL_CIPHER_LIST, "ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305");
    
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, 2L);
    
    curl_easy_setopt(pCurl, CURLOPT_CAINFO, CACERT_PATH);
    curl_easy_setopt(pCurl, CURLOPT_URL, srUrl.c_str());  
    curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, &srRcvDt);  
    curl_easy_setopt(pCurl, CURLOPT_CUSTOMREQUEST, srMtd.c_str());  

     
    if (pstHd)
        curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, pstHd);

	CDEBUG(DBG_COLOR_RED, "srUrl:%s", srUrl.c_str());
	CDEBUG(DBG_COLOR_GREEN, "pSndDt:%s", pSndDt);
    //printf("\033[1;31;40m<%s>(%d) -lhb- pSndDt:%s \033[0m\n",
    //        __func__, __LINE__, pSndDt);

     
    curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, pSndDt);  
    curl_easy_setopt(pCurl, CURLOPT_POSTFIELDSIZE, uiSz);  

     
    int _iRet = curl_easy_perform(pCurl);
    if (CURLE_OK == _iRet)
    {
        _iRet = 0;
         
        if (pRespCode)
            curl_easy_getinfo(pCurl, CURLINFO_RESPONSE_CODE, pRespCode);
    }
    else
    {
         
		DEBUG("Failed to send, please check the network <_iRet = %d>!", _iRet);
        _iRet = -1;
    }

    curl_easy_cleanup(pCurl);
    if (pstHd)
        curl_slist_free_all(pstHd);  

    return _iRet;
}


bool EmailManage::OutlookEmail_S::getActivateStatus()
{
	EMAIL_STATUS_E eStatus = EMAIL_UNACTIVATED;
	if (outlookEmailEnable())
	{
		pthread_mutex_lock(&m_tkMtCtl);
		EMAIL_STATUS_E eStatus = m_bActiveStatus;
		DEBUG("m_bActiveStatus:%d", eStatus);
		pthread_mutex_unlock(&m_tkMtCtl);
		return eStatus;
	}

	return eStatus;
}

std::string EmailManage::OutlookEmail_S::getVerifUrl()
{
    return m_srVerifUrl;
}

std::string EmailManage::OutlookEmail_S::getUserCode()
{
    return m_srUserCode;
}

bool EmailManage::OutlookEmail_S::parse_req(std::string& value, const std::string& key,const std::string& recv_buf)
{
    rapidjson::Document recv_info;
    if (recv_info.Parse(recv_buf.c_str()).HasParseError())
    {
        printf("[%s-%d] The json format is wrong\n", __FUNCTION__, __LINE__);
        return false;
    }

    if (recv_info.HasMember(key.c_str()))
    {
        const rapidjson::Value& json_value = recv_info[key.c_str()];
        if (json_value.IsString())
        {
            value = json_value.GetString();
        }
        else if (json_value.IsNumber())
        {
            
            if (json_value.IsInt())
            {
                value = std::to_string(json_value.GetInt());
            }
            else if (json_value.IsUint())
            {
                value = std::to_string(json_value.GetUint());
            }
            else if (json_value.IsInt64())
            {
                value = std::to_string(json_value.GetInt64());
            }
            else if (json_value.IsUint64())
            {
                value = std::to_string(json_value.GetUint64());
            }
            else if (json_value.IsDouble())
            {
                value = std::to_string(json_value.GetDouble());
            }
            else
            {
                
                return false;
            }
        }
        else
        {
            
            return false;
        }
        return true;
    }

    return false;
}

std::string EmailManage::OutlookEmail_S::base64_url_decode(const std::string& input)
{
    std::string base64 = input;
    std::replace(base64.begin(), base64.end(), '-', '+');
    std::replace(base64.begin(), base64.end(), '_', '/');
    while (base64.size() % 4)
    {
        base64 += '=';
    }

    BIO* bio = BIO_new_mem_buf(base64.data(), static_cast<int>(base64.size()));
    BIO* b64 = BIO_new(BIO_f_base64());
    bio = BIO_push(b64, bio);

    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);
    std::string output(base64.size(), '\0');
    int decodedSize = \
            BIO_read(bio, &output[0], static_cast<int>(base64.size()));
    BIO_free_all(bio);

    if (decodedSize < 0)
    {
        printf("[%s-%d] Failed to decode base64! \n", __FUNCTION__, __LINE__);
        return std::string();
    }
    output.resize(decodedSize);

	return output;
}

std::string EmailManage::OutlookEmail_S::parse_jwt_payload_value(const std::string& jwt_str, const std::string& key)
{
    size_t pos1 = jwt_str.find('.');
    size_t pos2 = jwt_str.find('.', pos1 + 1);
    if (pos1 == std::string::npos || pos2 == std::string::npos)
    {
        printf("[%s-%d] Invalid JWT format \n", __FUNCTION__, __LINE__);
        return std::string();
    }

    std::string srPayload = jwt_str.substr(pos1 + 1, pos2 - pos1 - 1);
    std::string srDecPayload  = base64_url_decode(srPayload);

    std::string srEmailAcnt;
    if (parse_req(srEmailAcnt, key, srDecPayload))
        return srEmailAcnt;

    return std::string();
}

EmailManage::OutlookEmail_S::OutlookEmail_S()
{
	const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);

	m_bActiveStatus = EMAIL_UNACTIVATED;
	m_intervalTime = 0;
	m_durationTime = 0;
	m_srRefreshToken = pstEmail->RefreshToken;
	m_rfTkTmId = 0;
	m_getTkTmId = 0;
	pthread_mutex_init(&m_tkMtCtl, NULL);
	pthread_mutex_init(&m_tmMtCtl, NULL);

	if (outlookEmailEnable())
		refreshAccessToken();
}

EmailManage::OutlookEmail_S::~OutlookEmail_S()
{
	pthread_mutex_destroy(&m_tkMtCtl);
	pthread_mutex_destroy(&m_tmMtCtl);
}
#endif
#endif
