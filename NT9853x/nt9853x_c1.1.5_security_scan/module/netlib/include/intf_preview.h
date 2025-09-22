/**
 * Zhong caiwang <caiwang213@gmail.com>
 * Apr 2011-04-16
 *
 * Preview relevant interface defines.
 */

#ifndef __INTF_PREVIEW_H__
#define __INTF_PREVIEW_H__
#include "exception.h"
#include <semaphore.h>

#define  MAX_FRAME_SIZE_64      (1024*64)
#define  MAX_FRAME_SIZE_128     (1024*128)
#define  MAX_FRAME_SIZE_256     (1024*256)
#define  MAX_FRAME_SIZE_512     (1024*512)
#define  MAX_FRAME_SIZE_640     (1024*640)
#define  MAX_FRAME_SIZE_896     (1024*896)

typedef enum 
{
	STREAM_TYPE_MAIN  = 0,
	STREAM_TYPE_SUB,
	STREAM_TYPE_MOBILE,
	STREAM_TYPE_DUALTALK,
    STREAM_TYPE_ZEROCH = 4, /*0??????*/
    STREAM_TYPE_REPORT,
    STREAM_TYPE_FOURTH,
    STREAM_TYPE_PVIEWMAX
}STREAMTYPE_E;

#define MODE_PURE_FRAME  0x1
#define MODE_STORE_FRAME 0x2

typedef struct  tag_FRAMETYPE_S
{  
	FRAMETYPE_E enFrameType;
	U32         u32FrameLen;
	BOOL        bIsHasFrame;  /* if 1,has frame,else no */
	S8          *ps8Buffer;
	UINT FrameNo;
}FRAMEINFO_S;

typedef enum
{
	AENC_G711A = 0,
	AENC_TAIL
}AENCTYPE_E;

typedef enum
{
	VENC_H264 = 0,
	VENC_H265,
	VENC_MPEG4,
	VENC_JPEG,
	VENC_TAIL
}VENCTYPE_E;
typedef struct tag_AUDIOATTR_S
{
	AENCTYPE_E encType;
	U32        bitRate;//kbps
	U32        u32SampleRate;//
}AUDIOATTR_S;
typedef struct tag_VIDEOATTR_S
{
	VENCTYPE_E encType;
	U32      bitRate;//kbps
	U32      u32Width;
	U32      u32Height;
	BYTE     fFrameRate;
}VIDEOATTR_S;
typedef struct tag_STREAMINFO_S
{
	VIDEOATTR_S videoAttr;
	AUDIOATTR_S audioAttr;
}STREAMINFO_S;

typedef void (*PrevNotify_F)(void *puserHandle, bool flag);
typedef struct tag_QuerPrev
{
  int ch;
  int streamType;
  PrevNotify_F notfCB;
  void *puserHandle;
} RS_QuerPrev_S;

class IPreview
{
	public:
		IPreview() { }
		virtual ~IPreview() { }

	public: 

		/**
		 * @remarks ?????
		 * @return  ????0,????-1 
		 */

		virtual S32 GetStreamInfo(S32 s32ChnNO, STREAMTYPE_E enStreamType, STREAMINFO_S *si)
		{
			SHOW_NOT_IMPLE_FUNC;
			return -1;
		}

		virtual BOOL  StreamIsExist(  S32 s32ChnNO, STREAMTYPE_E enStreamType)
		{
			SHOW_NOT_IMPLE_FUNC;
			return 0;
			throw Exception(__FUNCTION__);
		}

		virtual bool GetChPreviewAuth(  S32 s32ChnNO,S8* UserName)
		{
			SHOW_NOT_IMPLE_FUNC;
			return true;
			throw Exception(__FUNCTION__);
		}

// 		virtual void *RequestReader(  Preview_Param_S &pps)
// 		{
// 			SHOW_NOT_IMPLE_FUNC;
// 			throw Exception(__FUNCTION__);
// 			return NULL;
// 		}

		/*****************
		  return value:
		   0: get frame success
          -1: no frame get ,please wait and get next time;
		 *****************/
		virtual int GetRealFrame(void *preadid, FRAMEINFO_S *dataInfo)
		{
			SHOW_NOT_IMPLE_FUNC;
			throw Exception(__FUNCTION__);
			return 0;
		}
		virtual void ReleaseReader(  void *rid)
		{
			SHOW_NOT_IMPLE_FUNC;
			throw Exception(__FUNCTION__);
			return ;
		}
		
	    /**
	     * ����ǰ��Ԥ����
	      return val:
	         true: actiave preview success;
	         false: actiave preview failed;
	     * **/
	    virtual bool ActiaveChPreview(  S32 s32ChnNO, STREAMTYPE_E tp)
		{
			SHOW_NOT_IMPLE_FUNC;
			return true;
			throw Exception(__FUNCTION__);
		}
		virtual bool asyncQuerPrev(RS_QuerPrev_S &qs)
	    {
	       return true;
	    }
		virtual void PrevClosedNotify(int ch ,int stp)
		{
			SHOW_NOT_IMPLE_FUNC;
		}

		/**
		force I frame;
		return val:
		0: success,
		other: faled,
		**/
		virtual	int RequestIFrame(int ch, STREAMTYPE_E stp)
		{
			SHOW_NOT_IMPLE_FUNC;
			return -1;
		}
};

#endif
