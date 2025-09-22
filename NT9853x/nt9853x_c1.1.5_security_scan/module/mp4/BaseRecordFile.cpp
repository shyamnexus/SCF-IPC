#include "BaseRecordFile.h"
#include <time.h>

static const char pad[RSFileDataAlign] = {0};

CBaseRecordFile::CBaseRecordFile(void)
{
    m_pFile=NULL;
    m_nIFrameCount = 0;
    m_ullBeginTime = 0;
    m_ullEndTime = 0;
    m_nPreHour = 0;
    m_nPreYDay = 0;
    m_bYDayInit = false;
    m_bNeedIFrame = true;
}

CBaseRecordFile::~CBaseRecordFile(void)
{
    Close();
}

int CBaseRecordFile::Open(const char* file)
{
    m_pFile = fopen(file, "wb");
    return m_pFile ? 0 : -1;
}

int CBaseRecordFile::Open(const char* file, int video_type, int chn)
{
    return -1;
}

int CBaseRecordFile::Close()
{
    if (m_pFile) {
        fclose(m_pFile);
        m_pFile = NULL;
    }

    m_nIFrameCount = 0;
    m_nPreHour = 0;
    m_nPreYDay = 0;
    m_bYDayInit = false;

    return 0;
}

int CBaseRecordFile::WriteFrame(void* frame, int& size)
{
    if (m_pFile == NULL) return -1;

    if (Write(frame, size) != 0)
        return -1;

    int padSize = RSFileDataAlign - (size & (RSFileDataAlign - 1));
    if (padSize && padSize != 8) {
        if (1 != fwrite(pad, padSize, 1, m_pFile))
            return -1;
        size += padSize;
    }
    return 0;
}

int CBaseRecordFile::Read(void* buf, int size)
{
    if (fread(buf, size, 1, m_pFile) == 1)
        return 0;
    else if (feof(m_pFile))
        return 0;
    else
        return -1;
}

int CBaseRecordFile::Write(void* buf, int size)
{
    return (fwrite(buf, size, 1, m_pFile) == 1) ? 0 : -1;
}

int CBaseRecordFile::Seek(int offset, int whence)
{
    return (fseek(m_pFile, offset, whence) == 0) ? 0 : -1;
}

uint64_t_RS CBaseRecordFile::Tell()
{
    return ftell(m_pFile);
}

bool CBaseRecordFile::CrossDay(uint64_t_RS time)
{
    bool bRe = false;
    if (++m_nIFrameCount == 5) {
        tm t = {0};
        time_t ltime = time/1000000;

        gmtime_r(&ltime, &t);
        int nCurHour = t.tm_hour;
        int nCurYDay = t.tm_yday;
        if (!m_bYDayInit) {
            m_nPreYDay = nCurYDay;
            m_bYDayInit = true;
        }
        if ((nCurHour == 0 && m_nPreHour == 23) || (nCurYDay != m_nPreYDay))
            bRe = true;
        m_nPreHour = nCurHour;
        m_nPreYDay = nCurYDay;
        m_nIFrameCount = 0;
    }
    return bRe;
}
