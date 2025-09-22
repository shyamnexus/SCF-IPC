#pragma once

#include <vector>
using std::vector;

#include "BaseRecordFile.h"

typedef struct {
    ULONGLONG Time; //Equal to RSFrameHead.Time
    ULONGLONG Offset; //Frame offset from the beginning of the file
    ULONGLONG OffsetRefIFrame;
    char      can_not_be_ref;
    char      reserve1[7];
}RSFileFrameIndexItem;

class CRSPrivateRecordFile : public CBaseRecordFile
{
public:
    CRSPrivateRecordFile(void);
    ~CRSPrivateRecordFile(void);

    int Open(const char* file);
    int Close();
    int WriteFrame(void* frame, int& size);

private:
    void Tidy();
    int  WriteFileInfo();
	
    RSFileHead                   m_FileHead;
    vector<RSFileFrameIndexItem> m_vecFrameIndices;
    uint64_t_RS                     m_FileOffset;

    uint64_t_RS                     m_ullCurFrameOffSet;
    uint64_t_RS                     m_ullLastIFrameOffSet;
    int                          m_nLastIFrameNo;
};
