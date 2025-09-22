#include "ftpvideomanage.h"
#include "ftpvideocreator.h"
#include "json_param_manage.h"

FtpVideoManage::FtpVideoManage()
{
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_init(&m_ControlLock[s32Chn], NULL);
    }
}

FtpVideoManage::~FtpVideoManage()
{
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_destroy(&m_ControlLock[s32Chn]);
    }
}

/// @brief �������� ftp ¼��
/// @param u8AlarmSeq �� ����Դ��ţ�ͨ�� ����ʾ��Ӧͨ���ţ� ��澯��ʾ��Ӧ �� ���豸�澯Ĭ��Ϊ 0��
/// @param eAlarmType �������� �澯����
/// @param u32LinkChnBit ������Щͨ���ϴ� ftp video����λ��ʾ
void FtpVideoManage::StartFtpVideo(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned int u32LinkChnBit)
{
    const IpcSysJsonPara::NewFtpParam_t *pFtp = NULL;
    GetStructPtrM(pFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32LinkChnBit, s32Chn))
        {
            pthread_mutex_lock(&m_ControlLock[s32Chn]);

            // ��ͨ����ǰ�� Щ�澯�������� ftp video
            unsigned long long u32CurAlarmTypeBit = 0, u32NewAlarmTypeBit = 0;
            for (unsigned long long s32Type = 0; s32Type < ALARM_MAX; s32Type++)
            {
                if (m_u8AlarmSeqBit[s32Chn][s32Type])
                {
                    SET_BIT_LL(&u32CurAlarmTypeBit, s32Type);
                }
            }

            u32NewAlarmTypeBit = u32CurAlarmTypeBit;
            SET_BIT_LL(&u32NewAlarmTypeBit, eAlarmType);

            if ((u32CurAlarmTypeBit != u32NewAlarmTypeBit) ||
                (pFtp->VideoStreamType != m_u8StreamType[s32Chn]))
            {
                FtpVideoCreator::StartRecord(s32Chn, u32NewAlarmTypeBit, pFtp->VideoStreamType);
                m_u8StreamType[s32Chn] = pFtp->VideoStreamType;
            }

            SET_BIT(&m_u8AlarmSeqBit[s32Chn][eAlarmType], u8AlarmSeq);

            pthread_mutex_unlock(&m_ControlLock[s32Chn]);
        }
    }
}

/// @brief �����ر� ftp ¼��
/// @param u8AlarmSeq �� ����Դ��ţ�ͨ�� ����ʾ��Ӧͨ���ţ� ��澯��ʾ��Ӧ �� ���豸�澯Ĭ��Ϊ 0��
/// @param eAlarmType �������� �澯����
void FtpVideoManage::StopFtpVideo(unsigned char u8AlarmSeq, AlarmType_E eAlarmType)
{
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_lock(&m_ControlLock[s32Chn]);

        // ��ͨ����ǰ�� Щ�澯�������� ftp video
        unsigned long long u32CurAlarmTypeBit = 0, u32NewAlarmTypeBit = 0;
        for (int s32Type = 0; s32Type < ALARM_MAX; s32Type++)
        {
            if (m_u8AlarmSeqBit[s32Chn][s32Type])
            {
                SET_BIT_LL(&u32CurAlarmTypeBit, s32Type);
            }
        }

        // �Ƴ�ָ������Դ �Ÿ澯����
        CLR_BIT(&m_u8AlarmSeqBit[s32Chn][eAlarmType], u8AlarmSeq);

        // ���º������ �澯�������� ftp video
        for (int s32Type = 0; s32Type < ALARM_MAX; s32Type++)
        {
            if (m_u8AlarmSeqBit[s32Chn][s32Type])
            {
                SET_BIT_LL(&u32NewAlarmTypeBit, s32Type);
            }
        }

        // ���ͷ� �仯
        if (u32NewAlarmTypeBit != u32CurAlarmTypeBit)
        {
            if (u32NewAlarmTypeBit)
            {
                FtpVideoCreator::StartRecord(s32Chn, u32NewAlarmTypeBit, m_u8StreamType[s32Chn]);
            }
            else
            {
                FtpVideoCreator::StopRecord(s32Chn);
            }
        }

        pthread_mutex_unlock(&m_ControlLock[s32Chn]);
    }
}