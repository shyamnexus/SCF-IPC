#include "RSAVIRecordFile.h"

#ifndef _countof
#define _countof(a) (sizeof(a)/sizeof(a[0]))
#endif

const int g_wave_codec[] = 
{
    0x0001, //ԭʼ����(WAVE_FORMAT_PCM)
    0x0006,	//RSAudioEncodeG711A
    0x0007, //G711 Mu(WAVE_FORMAT_MULAW)
    0x0011,//0x0061, //ADPCM  (WAVE_FORMAT_ADPCM) 
    0x0064, //G726	 (WAVE_FORMAT_G726_ADPCM)
    0x0064, //G726	 (WAVE_FORMAT_G726_ADPCM)
    0x0064, //G726	 (WAVE_FORMAT_G726_ADPCM)
    0x0064, //G726	 (WAVE_FORMAT_G726_ADPCM)
    0x0000,	//δ֪������(WAVE_FORMAT_UNKNOWN)
    0x0000,	//δ֪������(WAVE_FORMAT_UNKNOWN)
    0x0000	//δ֪������(WAVE_FORMAT_UNKNOWN)
};

CRSAVIRecordFile::CRSAVIRecordFile(void)
{

}

CRSAVIRecordFile::~CRSAVIRecordFile(void)
{

}

void CRSAVIRecordFile::Tidy()
{
    m_bNeedIFrame = true;
    m_ullBeginTime = 0;
    m_ullEndTime = 0;
}

int CRSAVIRecordFile::Open(const char* file)
{
    m_avi_muxer.start(file);
    Tidy();
    return 0;
}

int CRSAVIRecordFile::Close()
{
    m_avi_muxer.stop();
    return CBaseRecordFile::Close();
}

int CRSAVIRecordFile::WriteFrame(void* frame, int& size)
{
    if(0 == m_avi_muxer.write_frame(frame,size))
        return 0;
    else
        return -1;
}


