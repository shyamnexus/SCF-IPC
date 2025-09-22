#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include "RSFrame.h"
#include "rfsframe.h"
#include "rfs.h"
#include "commondef.h"
#include "recordthread.h"
#include "rs_securec.h"
#include "commonthread.h"

class RfsFrameInterfaceSub : public RfsFrameInterface
{
private:
	typedef long long int64;
	typedef unsigned char uchar;
	typedef unsigned int uint;
	typedef unsigned short ushort;
	typedef unsigned long long uint64;

	static const uint ALIGN_SIZE = 4096;//4K
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) || defined(_SDK_SC30KD_64M_) 
    static const uint INITIAL_BUF_SIZE = (256<<10);//256K
#elif defined(_SDK_SC338Q_64M_) || defined(__PLATFORM_MTK_SSC327DE__)
	static const uint INITIAL_BUF_SIZE = (512<<10);//512K
#else
	static const uint INITIAL_BUF_SIZE = (1024<<10);//1M
#endif

#if defined(_SDK_SC335X_16M_) || defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_MTK_SSC327DE__)
	static const uint MAX_FRAME_SIZE = 1048576;//1M
#else
	static const uint MAX_FRAME_SIZE = 4194304;//4M
#endif
	//static const uint MAX_PARA_CHN_NUM = 32;//128;//4K

	enum FrameProcE {
		FrameProc_none,
		FrameProc_search,
		FrameProc_seek,
		FrameProc_end,
		FramePro_err
	};
		
    struct RecInputS{
        rec_input_t input;
        uchar chnbitadr[(MAX_CHN_NUM*2 + 7) >> 3];
        RecInputS(){
            rs_memset_s(&input, sizeof(input), 0, sizeof(input));
            rs_memset_s(chnbitadr, sizeof(chnbitadr), 0, sizeof(chnbitadr));
            input.chnbitaddr = (char* )chnbitadr;
            input.chncount = MAX_CHN_NUM*2;
        }
    };
private:
	int mHandle;
	int mFd;

	int mChn;
#ifdef _SUPPORT_NOPLUGIN_
    record_time_t mReqStartDt, mReqEndDt;
#endif
	record_time_t mStartTime, mEndTime;
    unsigned int mRecordType, mStreamType;
	int mFrameInterval;
	int mFileType;
    unsigned int mSearchChn;
	SearchInfo mSearchInfo;
	output_event_t mCurEvent;
	output_event_t mLastEvent;
	RSFrameHead mFrameHead;
	unsigned int mframeNO;
	uint mRunProc;
    bool mFirstReadData;

	char *mpDataBuf;
	uint mDataBufLen;
	uint mDataStart, mDataEnd;
	bool mseekPoint;
	bool mchangeEvent;
	bool mNextEventIPFrame;
    bool mbFirstIframe;
    bool m_bEncryptFrame;

    bool mPicFlag;
    int mReSearch;
    pic_output_info_t mPicOutputEvent;
    int mReadPicID;
    char *mpPicBuf;
    record_time_t mLastTime;
    unsigned long long mOldPicTime;
	u64_t mCurFmTime;
    uint mCurFrameNo;
	EventIndexS mCurEventIndex;
    bool mIsANRDownload;
    unsigned char m_stopgetframe;

    static modCommon::Mutex _vecLock;   
    static std::vector<RfsFrameInterfaceSub*> g_tmpRfshandleSubptr;

    void DecryptFrame(RSFrameHead *pHd);
    void FixFrameHeadSize(RSFrameHead *pHd);
	int getNextFrame(FrameS &frame);
    int getNextPic(FrameS &frame);
	bool creatBuf();
	int expendBuf(uint frameLen);
    int readData(uint readLen = 0);
	int changeToNextEvent();
	bool validFrame(void *pFrameHead) const;
	inline void setBit(void *addr, int nr) const;
	int seek(record_time_t &time);
	void stop();
    static void u64ToRecTime(uint64 _time, record_time_t &time);
 	uint64 recTimeToU64(const record_time_t &time);
    s32_t printraw(s32_t chn, char *buf, s32_t len, s32_t offset);
    void vodTimeToRecTime(const RecordTimeS &vodTime, record_time_t &recTime);

	int compareRecordTime(record_time_t &stSrcTime, record_time_t &stDesTime)
	{
		stSrcTime.reserved = 0;
		stDesTime.reserved = 0;

		if (stSrcTime.datetime == stDesTime.datetime)
			return 0;
		else
			return (stSrcTime.datetime > stDesTime.datetime) ? 1 : -1;
	}
	
public:
	RfsFrameInterfaceSub();
	~RfsFrameInterfaceSub();
    static void getFrameprocessStop();
    void enableEncryption(bool yes);
    void setStopframeFlag(unsigned char fint) { m_stopgetframe= fint;};
	virtual int start(RfsEvent event, RecordTimeS &startTime, RecordTimeS &endTime);
    virtual int start(RfsEventIndexS &event, RecordTimeS &startTime, RecordTimeS &endTime);
    virtual int start(const SearchInfo &info);
    virtual int start(int handle, const SearchInfo &info);

     
    virtual int start(const SearchPeriodInfo &info);

    virtual int getFrame(FrameS &frame, bool lastIFrame = false, bool needRSOFrame = false);
	virtual int seek(RecordTimeS &time);
    virtual void setStat(int interval);
    static void printFrame(RSFrameHead &rsHead);
    virtual int continueSearch();
	virtual int aveBitrate();
	virtual bool readEventChang();

    //virtual void printFrame(FrameS &frame);
    //void printFrame(FrameS &frame);
	virtual void release();
	
#ifdef _SUPPORT_NOPLUGIN_
	virtual bool get_timeline_info(timeline_info& timeline);
	virtual void seek(unsigned long long time);
#endif
};
