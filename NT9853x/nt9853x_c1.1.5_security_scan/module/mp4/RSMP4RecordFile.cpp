#include "RSMP4RecordFile.h"
#include "commondebug.h"
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
#include "cloudcommondefine.h"
#endif

CRSMP4RecordFile::CRSMP4RecordFile(void)
{
    m_srcAudioPts = 0;
    m_bChangeAudioPts = false;
    m_bFirstAudio = true;
}

CRSMP4RecordFile::~CRSMP4RecordFile(void)
{
    //Close();
}

void CRSMP4RecordFile::Tidy()
{
    m_bNeedIFrame = true;
    m_ullBeginTime = 0;
    m_ullEndTime = 0;
    m_srcAudioPts = 0;
    m_bChangeAudioPts = false;
    m_bFirstAudio = true;
}

int CRSMP4RecordFile::Open(const char* file, int video_type, int chn)
{
    std::string file_path(file);
    char tmp[64] = {0};
    #if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
    rs_sprintf_s(tmp,sizeof(tmp), "%s/%d_%d",CLOUD_STORAGE_VIDEO_PATH,chn,video_type);
	#endif

    bool ret = true;
    ret = m_mp4_muxer.start(file,tmp,true);

    int result = ret ? 0 : -1;
    if (result == 0) {
        Tidy();
        return 0;
    }
    return result;
}

int CRSMP4RecordFile::Close()
{
	m_mp4_muxer.stop();
	return CBaseRecordFile::Close();
}

int CRSMP4RecordFile::WriteFrame(void* frame, int& size)
{
    RSFrameHead* head = (RSFrameHead*)frame;
    bool keyFrame = (head->FrameType == RSIFrame);

    if (m_bNeedIFrame) {
        if (!keyFrame)
            return 0;

        m_bNeedIFrame = false;
        m_ullBeginTime = head->Time;
    }
    m_ullEndTime = head->Time;

    int result = -1;
     
    if (head->FrameType == RSAFrame)
    {
        if (((head->Pts-m_srcAudioPts) > 1000 && (head->Pts-m_srcAudioPts) < 2000) || m_bChangeAudioPts)
        {
            m_srcAudioPts = head->Pts;
            m_bChangeAudioPts = true;
            head->Pts = head->Pts * 90 / 8;
        }
        else
        {
            m_srcAudioPts = head->Pts;
        }

        if (m_bFirstAudio) 
        {
            m_bFirstAudio = false;
            return 0;
        }
    }
    result = m_mp4_muxer.write_frame(frame, size);

    if (result == 0)
        return CrossDay(m_ullEndTime) ? 2 : 0;
    else
    {
        return -1;
    }
}

