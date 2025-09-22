#pragma once
#include <vector>
#include "BaseRecordFile.h"
#include "avi/encode_avi.h"
#include "avi/decode_avi.h"
class CRSAVIRecordFile : public CBaseRecordFile
{
public:
    CRSAVIRecordFile(void);
    ~CRSAVIRecordFile(void);

    int Open(const char* file);
    int Close();
    int WriteFrame(void* frame, int& size);

private:
    void Tidy();
    rs_avi::muxer m_avi_muxer;

};
