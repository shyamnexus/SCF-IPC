#pragma once
#include <assert.h>
#include "RSFrame.h"
#include "stdafx.h"
class CBaseRecordFile
{
public:
    CBaseRecordFile(void);
    virtual ~CBaseRecordFile(void);

    virtual int Open(const char* file);
    virtual int Open(const char* file, int video_type, int chn);
    virtual int Close();
    virtual int WriteFrame(void* frame, int& size);
protected:
    int Read(void* buf, int size);
    int Write(void* buf, int size);
    int Seek(int offset, int whence);
    uint64_t_RS Tell();
    bool CrossDay(uint64_t_RS time);

    FILE*       m_pFile;
    bool        m_bNeedIFrame;

    uint64_t_RS    m_ullBeginTime;
    uint64_t_RS    m_ullEndTime;
    int         m_nIFrameCount;
    int         m_nPreHour;
    int         m_nPreYDay;
    bool        m_bYDayInit;
};
