#include "limit_count_manager.h"
#include "json_param_manage.h"
#include "mediamanage.h"

LimitCountManager::LimitCountManager()
{
    m_u8LoginCount = 0;
    m_u32BandWidthCount = 0;
    m_mapClientStream.clear();
    m_bSameClientCtrl = false;

#if defined(_SDK_SC338Q_64M_)
    m_u8MaxLoginNum = 5;
    m_u8MaxStreamNum = 6;
    m_u32MaxBandWidth = 24 * 1024;
#elif defined(_SDK_SC30KQ_128M_) || defined(__PLATFORM_MTK_SSC339G__) || defined(_SDK_NT98528_) || \
    defined(_SDK_NT98529_) || defined(_SDK_SC379G_128M_) || defined(__PLATFORM_NT9853X__)
    m_u8MaxLoginNum = 15;
    m_u8MaxStreamNum = 14;
    m_u32MaxBandWidth = 36 * 1024;
#elif defined(_SDK_SC369G_128M_)
    m_u8MaxLoginNum = 32;
    m_u8MaxStreamNum = 92;
    m_u32MaxBandWidth = 100 * 1024;
#elif defined(_SDK_NT98525_)
    m_u8MaxLoginNum = 5;
    m_u8MaxStreamNum = 6;
    m_u32MaxBandWidth = 12 * 1024;
#elif defined(_SDK_SC327DE_128M_)
    m_u8MaxLoginNum = 5;
    m_u8MaxStreamNum = 6;
    m_u32MaxBandWidth = 12 * 1024;
#elif defined(_SDK_SC338Q_64M_)
    m_u8MaxLoginNum = 5;
    m_u8MaxStreamNum = 6;
    m_u32MaxBandWidth = 24 * 1024;
#elif defined(_SDK_SC335X_16M_)
    m_u8MaxLoginNum = 5;
    m_u8MaxStreamNum = 4;
    m_u32MaxBandWidth = 12 * 1024;
#elif defined(_SDK_NT98528_) && defined(_SUPPORT_THERMAL_)
    m_u8MaxLoginNum = 3;
    m_u8MaxStreamNum = 12;
    m_u32MaxBandWidth = 36 * 1024;
#else
    m_u8MaxLoginNum = 5;
    m_u8MaxStreamNum = 10;
    m_u32MaxBandWidth = 20 * 1024;
#endif

    DEBUG("m_u8MaxLoginNum = %d, m_u8MaxStreamNum = %d, m_u32MaxBandWidth = %d",
          m_u8MaxLoginNum, m_u8MaxStreamNum, m_u32MaxBandWidth);
}

bool LimitCountManager::CheckLogin()
{
    return m_u8LoginCount < m_u8MaxLoginNum;
}

void LimitCountManager::AddLoginCount()
{
    m_u8LoginCount++;
    DEBUG("m_u8LoginCount = %d", m_u8LoginCount);
}

void LimitCountManager::SubLoginCount()
{
    if (!m_bSameClientCtrl)
    {
        if (m_u8LoginCount > 0)
        {
            m_u8LoginCount--;
        }
    }
    else
    {
        m_bSameClientCtrl = false;
    }

    DEBUG("m_u8LoginCount = %d", m_u8LoginCount);
}

void LimitCountManager::SetSameClient()
{
    m_bSameClientCtrl = true;
    DEBUG("m_bSameClientCtrl = %d", m_bSameClientCtrl);
}
 int LimitCountManager::AddStream(int s32Chn, int s32StreamType, std::string &sStreamId)
{
	modCommon::AutoLock tauto(m_lock);
    if (sStreamId.empty())
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] s32StreamType = %d, sStreamId is empty", s32Chn + 1, s32StreamType);
        return 0;
    }
    else if (m_mapClientStream.end() != m_mapClientStream.find(sStreamId))
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] s32StreamType = %d, sStreamId[%s] exist",
               s32Chn + 1, s32StreamType, sStreamId.c_str());
        return -1;
    }
    else if (m_mapClientStream.size() >= m_u8MaxStreamNum)
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] Stream num limit, s32StreamType = %d, sStreamId:%s, cur num = %d, m_u8MaxStreamNum = %d",
               s32Chn + 1, s32StreamType, sStreamId.c_str(), m_mapClientStream.size(), m_u8MaxStreamNum);
        return -2;
    }

    unsigned int u32CurBandWidth = 0;

    if (s32StreamType == 0)
    {
        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);

        if (1 == pstMainStream[s32Chn].BitrateMode)
        {
            u32CurBandWidth = pstMainStream[s32Chn].CustomBitrate;
        }
        else
        {
            u32CurBandWidth = MediaManage::GetMainStreamBitrate((MAIN_BitrateMode_E)pstMainStream[s32Chn].Bitrate);
        }
    }
    else if (s32StreamType == 1)
    {
        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);

        if (1 == pstSubStream[s32Chn].BitrateMode)
        {
            u32CurBandWidth = pstSubStream[s32Chn].CustomBitrate;
        }
        else
        {
            u32CurBandWidth = MediaManage::GetSubStreamBitrate((SUB_BitrateMode_E)pstSubStream[s32Chn].Bitrate);
        }
    }
    else if (s32StreamType == 2)
    {
        const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
        GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);

        if (pstMobileStream[s32Chn].VideoSwtich)
        {
            if (1 == pstMobileStream[s32Chn].BitrateMode)
            {
                u32CurBandWidth = pstMobileStream[s32Chn].CustomBitrate;
            }
            else
            {
                u32CurBandWidth = MediaManage::GetSubStreamBitrate((SUB_BitrateMode_E)pstMobileStream[s32Chn].Bitrate);
            }
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] s32StreamType = %d not match", s32Chn + 1, s32StreamType);
        return 0;
    }

    if (m_u32BandWidthCount + u32CurBandWidth > m_u32MaxBandWidth)
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] Band width limit, s32StreamType = %d, sStreamId:%s, u32CurBandWidth = %d, m_u32BandWidthCount = %d, m_u32MaxBandWidth = %d",
               s32Chn + 1, s32StreamType, sStreamId.c_str(), u32CurBandWidth, m_u32BandWidthCount, m_u32MaxBandWidth);
        return -3;
    }

    m_u32BandWidthCount += u32CurBandWidth;
    m_mapClientStream[sStreamId] = u32CurBandWidth;

    DEBUG("[CH%d] s32StreamType = %d, cur stream num = %d, m_mapClientStream[%s] = %d, m_u32BandWidthCount = %d",
          s32Chn + 1, s32StreamType, m_mapClientStream.size(), sStreamId.c_str(), m_mapClientStream[sStreamId], m_u32BandWidthCount);

    return 1;
}



void LimitCountManager::SubStream(std::string &sStreamId)
{
	modCommon::AutoLock tauto(m_lock);
    auto iter = m_mapClientStream.find(sStreamId);
    if (iter == m_mapClientStream.end())
    {
        CDEBUG(DBG_COLOR_RED, "sStreamId[%s] not exist", sStreamId.c_str());
        return;
    }

    unsigned int u32CurBandWidth = iter->second;
    m_u32BandWidthCount -= u32CurBandWidth;
    m_mapClientStream.erase(iter);

    DEBUG("Cur stream num = %d, sStreamId:%s, u32CurBandWidth = %d, m_u32BandWidthCount = %d",
          m_mapClientStream.size(), sStreamId.c_str(), u32CurBandWidth, m_u32BandWidthCount);
}
