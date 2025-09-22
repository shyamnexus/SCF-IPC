#ifndef _http_stream_intf_
#define _http_stream_intf_

typedef void (*rsnotifycb)(void* pcbData);                        
typedef struct _rsnotifyparam_
{    
	rsnotifycb pcb;
	void* pcbData;
}rsnotifyParam;

namespace http_stream2
{
	typedef enum _RTSTREAM_TYPE_E
	{
		RTTYPE_BIGSTREAM = 0,		
		RTTYPE_SMALLSTREAM = 1,		
		RTTYPE_MOBILESTREAM = 2,		
		RTTYPE_SNAP = 3,				
		RTTYPE_TALK = 4,				
		RTTYPE_VO = 5,            	
		RTTYPE_DECSTREAM = 6,		
		RTTYPE_SCALE = 7,			
	}RTSTREAM_TYPE_E;

	typedef struct _RTSTREAM_PARAM_
	{
		int s32ChnNO;
		RTSTREAM_TYPE_E sttype;
		int readID;
		int reserved;
	}RT_Stream_Param_t;

	typedef enum tag_FRAMETYPE_E
	{        
		RTFRAME_TYPE_I = 0,
		RTFRAME_TYPE_P,
		RTFRAME_TYPE_A,
		RTFRAME_TYPE_ALL,
		RTFRAME_TYPE_OTHERS
	}RTFRAMETYPE_E;

	typedef struct  tag_FRAMETYPE_S
	{  
		RTFRAMETYPE_E enFrameType;
		unsigned int         u32FrameLen;//frame datalen, frist init 0
		char          *ps8Buffer;//frame data buf, not NULL
	}RTFRAMEINFO_S;

 	int GetRtStreamReaderId(RT_Stream_Param_t &rp, rsnotifyParam &rsp);

	void ReleaseRtStreamReadId(RT_Stream_Param_t &rp);

	/**********************
    	return value:
	-1 : need wait;
	-2 : need close;
	 0 : a perfect frame;
	  **********************/
	int GetRtStreamFrame(RT_Stream_Param_t &rp, RTFRAMEINFO_S &rtinfo);
}

#endif
