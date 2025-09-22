
#ifndef _VDA_H_
#define _VDA_H_

#include "intf_vda.h"

class CVda;

typedef struct rsINT_VDA_THREAD_S
{
	RS_BOOL bThreadRun;
	pthread_t pthreadID;
	CVda *pCVda;
}INT_VDA_THREAD_S;

class CVda
{
	public:
		static CVda* Instance();

		 
		virtual RS_S32 RS_VDA_Create_Process(RS_U32 u32SmartFuncCode);

		 	
		virtual RS_S32 RS_VDA_ParaSynMd();

		virtual RS_S32 RS_VDA_ParaSynPir();
		virtual RS_S32 RS_VDA_ParaSynFl();

		virtual RS_S32 RS_VDA_ParaSynOd();	

		 	
		virtual RS_S32 RS_VDA_AlarmState();	

		 
		virtual RS_S32 RS_VDA_Result();

		 
		virtual RS_S32 RS_VDA_Release(RS_U32 u32SmartFuncCode);
		
		 
		virtual RS_VOID RS_VDA_VideoConvert(RS_VIDEO_FRAME_INFO_S *pRsVideoFrame, Int_VIDEO_FRAME_S *pIntVideoFrame);
		virtual RS_S32 INT_VDA_GetImage_Thread_Create(RS_U32 u32SmartFuncCode);
		virtual RS_S32 INT_VDA_GetImage_Thread_Destroy(RS_U32 u32SmartFuncCode);
	
	private: 
		static RS_VOID* INT_VDA_GetImage_Thread_Process(RS_VOID* pAgr);
		static RS_VOID* RS_VDA_AlarmState_Thread_Process(RS_VOID* pAgr);

	public:
		RS_BOOL m_IvpDetectRun;
		RS_VIDEO_FRAME_INFO_S m_stFrameInfo;
	private:   

		CVda();
		~CVda();

	private:
		
		static CVda* m_pInstance;	
		INT_VDA_THREAD_S m_stVdaAlarmThread;
		//RS_VIDEO_FRAME_INFO_S m_stFrameInfo;
		VDA_GET_VPSS_FRAME_PARAM_S m_stVdaGetVpssFrameParam;	
		INT_VDA_THREAD_S m_stVdaGetImageThread;					
		CIntfVda* m_pIntfVda;
		Int_VIDEO_FRAME_S	  m_stIntVideoFrame;
		 
		MD_IO_PARAM_S m_Md_IO_Para;
		MD_IO_PARAM_S m_Pir_IO_Para;
		MD_IO_PARAM_S m_Fl_IO_Para;
		OD_IO_PARAM_S m_Od_IO_Para; 
		MS_IO_PARAM_S m_Ms_IO_Para; 
		
		pthread_mutex_t m_mutexGetImg;							
};

#endif
