#pragma once

#include <stdint.h>
#include <arpa/inet.h>

#include "BaseRecordFile.h"
#include "mp4_packups/encode_mp4.h"
#include "mp4_packups/decode_mp4.h"

class CRSMP4RecordFile : public CBaseRecordFile
{
public:
    CRSMP4RecordFile(void);
    ~CRSMP4RecordFile(void);
    int Open(const char* file, int video_type, int chn);
    int Close();
    int WriteFrame(void* frame, int& size);

private:
    void Tidy();

    rs_mp4::muxer m_mp4_muxer;
    unsigned long long m_srcAudioPts;
    bool m_bChangeAudioPts;
    bool m_bFirstAudio;
};
