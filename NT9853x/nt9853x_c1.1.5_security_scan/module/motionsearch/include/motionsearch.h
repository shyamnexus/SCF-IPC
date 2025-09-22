#pragma once

#include "rfs.h"
#include "alarmlist.h"
#include "recordthread.h"
#include "recordmanage.h"

#include <queue>
#include <list>
#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif
#include <boost/asio/steady_timer.hpp>


namespace ipccommon
{
	namespace recordsearch
	{
		namespace smartmotion
		{	
			// #define MAX_CHNRNGBUF_NUM  (4*MAX_CHN_NUM)
			// #define MAX_RNGBUF_NUM     (256*MAX_CHNRNGBUF_NUM)

			 
			typedef struct _MDStateInfo_S_
			{
				RS_S32 ChnId;
				bool is_new_event;
				RS_U32 MDState[18];
				record_time_t MDtime;
			}MDStateInfo_S;
			
			typedef struct _MDStateRngBuf_S
			{
				RS_S32 WriteIndex;
				RS_S32 ReadIndex;
				RS_S32 FreeCnt;    
				RS_S32 UsedCnt;   
				MDStateInfo_S *pMDStateInfo;
			}MDStateRngBuf_S;
		
			class motionSearch
			{
				
#ifndef USE_IOSERVICE_POOL
				struct _motionsearch_service_;
				typedef ho::net_service2<_motionsearch_service_> MotionSearchService;
#endif
				typedef ho::mutex   		MotionSearchMutex;
				typedef ho::lock_guard   	MotionSearchLock;
				
				public:
					static motionSearch* Instance(){static motionSearch obj;return &obj;}
				public:
					RS_VOID Init();
					RS_VOID deInit();	
					RS_VOID deSmartRegion(const std::list<unsigned int>& lstSmartRegion, mo_area_t& stArea);	
					RS_VOID	WriteMDStateToMdRngBuf(const ALARM_INFO_S* alarmInfo, bool Is_next_event = RS_FALSE);
					RS_VOID GetrecIframeTime(RS_U64 time);
				public:
#ifndef USE_IOSERVICE_POOL	
					motionSearch():m_timer(MotionSearchService::get_io_service()),m_binit(false),m_stop(false),m_bframeTmok(false),Tm_preIframe(0),Tm_curtIframe(0),\
								m_pRecordThread(nullptr)/*,m_MDStateRngBuf({})*/
#else
					motionSearch():m_timer(IoSThreadPool::get_io_service()),m_binit(false),m_stop(false),m_bframeTmok(false),Tm_preIframe(0),Tm_curtIframe(0),\
								m_pRecordThread(nullptr)/*,m_MDStateRngBuf({})*/
#endif
					{}
					~motionSearch()
					{}

				private:
					RS_S32 HandleSMDevnet(MDStateInfo_S& alarmInfo);
					RS_VOID Addsmdpoint(MDStateInfo_S& alarmInfo, int ret);
					RS_S32 ModifySMDtime(MDStateInfo_S* alarmInfo);
					RS_VOID areBitDump(const RS_VOID* p, RS_S32 len);
					RS_S32 	WriteMoBit(RS_S32 chn, record_time_t *time, RS_U32 *pStateBuf);
					RS_VOID	WriteMdRngBufToRfs();
				private:
					void start_timer()
				   	{
				   		WriteMdRngBufToRfs();
					   	m_timer.expires_after(boost::asio::chrono::seconds(1));
						m_timer.async_wait(std::bind(&motionSearch::on_timer, this));
				 	}
					
				   void on_timer()
				   {
					   if(!m_stop)
					   {
						   return start_timer();
					   }
					   m_timer.cancel();
					   m_binit = false;
					   m_stop = false;	   
					   delete this;
				   }
				
				   void go()
				   {
					   start_timer();
				   }
				
				   void close()
				   {
					   m_stop = true;
				   }
					
				private:			
					boost::asio::steady_timer			m_timer;		
					bool								m_binit;
					bool 								m_stop;
					CRecordThread*						m_pRecordThread;
					//MDStateRngBuf_S 					m_MDStateRngBuf;
					MotionSearchMutex					m_mdRngBuflock;
					MotionSearchMutex					m_mdIframeTMlock;
					bool 								m_bframeTmok;
					std::queue<MDStateInfo_S>			m_stMdStateAlarm;
					ULONGLONG Tm_preIframe;
					ULONGLONG Tm_curtIframe;
					
			};
		}
	}
}

typedef ipccommon::recordsearch::smartmotion::motionSearch MotionSearch;


