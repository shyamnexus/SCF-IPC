#include "RSPrivateRecordFile.h"
#include <algorithm>

#ifndef min
#  define min(a, b) ((a) < (b) ? (a) : (b))
#endif

#ifndef RTL_FIELD_SIZE
#define RTL_FIELD_SIZE(t, f) (sizeof(((t *)0)->f))
#endif

CRSPrivateRecordFile::CRSPrivateRecordFile(void)
{
}

CRSPrivateRecordFile::~CRSPrivateRecordFile(void)
{
    Close();
}

void CRSPrivateRecordFile::Tidy()
{
    memset(&m_FileHead, 0, sizeof(m_FileHead));
    m_ullBeginTime = 0;
    m_ullEndTime = 0;
    m_vecFrameIndices.clear();

    m_bNeedIFrame = true;
    m_FileOffset = sizeof(RSFileHead) + sizeof(RSFileHeadInfo);
    m_ullLastIFrameOffSet = 0;
    m_nLastIFrameNo = 0;
    m_ullCurFrameOffSet = 0;
}

int CRSPrivateRecordFile::Open(const char* file)
{
    Tidy();
    if (CBaseRecordFile::Open(file) != 0)
        return -1;
    memset(&m_FileHead, 0, sizeof(RSFileHead));
    m_FileHead.Tag = RSFileTag;
    m_FileHead.Status = RSFileWritingData;
    m_FileHead.HeadInfoSize = sizeof(RSFileHeadInfo);
    m_FileHead.TailInfoOffset = 0;
	
    RSFileHeadInfo fileHeadInfo = {0};

    if (Write(&m_FileHead, sizeof(m_FileHead)) == 0 && Write(&fileHeadInfo, sizeof(fileHeadInfo)) == 0) {
        Tidy();
        return 0;
    }else{
        Close();
        return -1;
    }
}

int CRSPrivateRecordFile::Close()
{
    if (m_pFile)
        WriteFileInfo();
    return CBaseRecordFile::Close();
}

int CRSPrivateRecordFile::WriteFrame(void* frame, int& size)
{
    RSFrameHead* head = (RSFrameHead*)frame;

    if (m_bNeedIFrame) {
        if (head->FrameType != RSIFrame)
            return 0;
        m_bNeedIFrame = false;
        m_ullBeginTime = head->Time;
    }

    if (head->FrameType == RSVirIFrame && ((head->FrameNo-head->VideoHead.IFrameNoOffset) != (unsigned int)m_nLastIFrameNo)) {
        m_bNeedIFrame = true;
        return 0;
    }
    bool keyFrame = (head->FrameType == RSIFrame || head->FrameType == RSVirIFrame);
    int nTotalSize = size;
    if (CBaseRecordFile::WriteFrame(frame, nTotalSize) == 0) {
        bool bCrossDay = false;
        if (keyFrame) {
            if (head->FrameType == RSIFrame) {
                m_ullLastIFrameOffSet = m_FileOffset;
                m_nLastIFrameNo = head->FrameNo;
            }
            m_ullEndTime = head->Time;
            RSFileFrameIndexItem frameIndex;
            memset(&frameIndex, 0, sizeof(frameIndex));
            frameIndex.Time = m_ullEndTime;
            frameIndex.Offset = m_FileOffset;
            frameIndex.OffsetRefIFrame = m_ullLastIFrameOffSet;
            m_vecFrameIndices.push_back(frameIndex);
            bCrossDay = CrossDay(m_ullEndTime);
        }
        m_FileOffset += nTotalSize;
        return bCrossDay ? 2 : 0;
    }else{
        return -1;
    }
}

/*         5  ：1、   RSFileHead 2、     RSFileHeadInfo（            ，I  V ） 3、   
4、        I  V      RSFileListHead， 5、         I  V */
int CRSPrivateRecordFile::WriteFileInfo()
{
	if (m_FileOffset == sizeof(RSFileHead) + sizeof(RSFileHeadInfo))
		return 0;

    //assert(m_FileOffset != sizeof(RSFileHead) + sizeof(RSFileHeadInfo));
    //assert((m_FileOffset & (RSFileDataAlign - 1)) == 0);

    int nRe = Seek(FIELD_OFFSET(RSFileHead, TailInfoOffset), SEEK_SET);
    if (nRe != 0)
        return -1;
    nRe = Write(&m_FileOffset, sizeof(m_FileOffset));
    if (nRe != 0)
        return -1;

    nRe = Seek(sizeof(RSFileHead), SEEK_SET);
    if (nRe != 0)
        return -1;

    RSFileHeadInfo fileHeadInfo;
    fileHeadInfo.BeginTime = m_ullBeginTime;
    fileHeadInfo.EndTime = m_ullEndTime;    
    nRe = Write(&fileHeadInfo, sizeof(fileHeadInfo));
    if (nRe != 0)
        return -1;

    nRe = Seek((int)m_FileOffset, SEEK_SET);
    if (nRe != 0)
        return -1;
     
    size_t frameIndicesCount = m_vecFrameIndices.size();
    uint32_t_RS frameIndicesSize = sizeof(RSFileFrameIndex) * static_cast<uint32_t_RS>(frameIndicesCount);
    RSFileListHead fileListHead;
    fileListHead.Tag = RSFileIndexListTagEx;//RSFileIndexListTag;
    fileListHead.ListHeadInfoSize = 0;
    fileListHead.ItemSize = sizeof(RSFileFrameIndex);
    fileListHead.ListSize = frameIndicesSize;
    nRe = Write(&fileListHead, sizeof(fileListHead));
    if (nRe != 0)
        return -1;

     
	if (frameIndicesSize) {
        RSFileFrameIndex* index = (RSFileFrameIndex*)(new char[frameIndicesSize]);
        for (size_t i = 0; i < frameIndicesCount; i++) {
            index[i].Offset = m_vecFrameIndices.at(i).Offset;
            index[i].Time = m_vecFrameIndices.at(i).Time;
        }
		nRe = Write(index, frameIndicesSize);
        delete[] index;

        if (nRe != 0)
            return -1;
    };

    nRe = Seek(FIELD_OFFSET(RSFileHead, Status), SEEK_SET);
    if (nRe != 0)
        return -1;

    UINT status = RSFileFull;
    size_t statusMemberSize = RTL_FIELD_SIZE(RSFileHead, Status);
    if (sizeof(status) != statusMemberSize)
        return -1;

    nRe = Write(&status, (int)statusMemberSize);
    if (nRe != 0)
        return -1;

    return 0;
}

