#pragma once

#include "rfs.h"
#include "rs_securec.h"
#include "commontype.h"
#include "commondef.h"
#include "commonenum.h"
#include "commondebug.h"

#include "mainthread.h"
#include "recordthread.h"
#include "recordmanage.h"
#include "systimemanage.h"

#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif
#include <boost/function.hpp>
#include <boost/asio/steady_timer.hpp>


#ifndef MIN
#define MIN(a,b)  ((a) > (b) ? (b) : (a))
#endif

#ifndef MAX
#define MAX(a,b)  ((a) < (b) ? (b) : (a))
#endif


namespace ipccommon
{
	namespace recordcapturer
	{
		namespace sdcapturer
		{
			#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC335X__)
			#define MAX_CAPTURE_RES 		RES_720P
			#else 
			#define MAX_CAPTURE_RES 		RES_1080P
			#endif
			
			#define RECORD_THREAD_RUNNING 	2
			#define RECORD_THREAD_STOPPED 	1

			typedef struct 
			{
				RS_S32 dataLen;
				pic_data_info_t picInfo;
			}block_pic_info_t;

			typedef struct
			{
				RS_S8 *picBuf;
				RS_S32 writeIdx;
				RS_S32 readIdx;
				
				RS_S32 blockNr;
				RS_S32 blockLen;
				block_pic_info_t *blockPicInfo;
			}pic_buf_t;

			typedef enum __STOPCAPTYPE_E
			{
				STOP_CHN_NORMAL = 0,
				STOP_CHN_CHANGE = 1,
				STOP_CHN_CLOSE,
				STOP_VIDEO_LOSS,
				STOP_CAPTURE,
				STOP_CHN_NOT_GROUP,
				STOP_SCHEDULE,
				STOP_ALL_TYPE
			}StopCapture_E;


			class hddCapturer
			{
#ifndef USE_IOSERVICE_POOL
			struct _hddcapturer_service_;
			typedef ho::net_service2<_hddcapturer_service_> HddCapturerService;
#endif

			typedef boost::function<RS_VOID()> 																				process_release_cb;
			typedef boost::function<RS_S32(RS_S32, pic_info_t*, RS_U8*, RS_BOOL)> 											process_pic_write_to_cb;
			typedef boost::function<RS_S32(RS_S32 chn, RS_U32 type, pic_info_t *pic, RS_S8 **pic_buf, RS_U8 streamType)>	process_snap_pic_cb;

			typedef struct _auto_capture_parm_
			{
				std::vector<int>			chnNormalTimeInterval;
				std::vector<int>			chnAlarmTimeInterval;
				std::vector<unsigned int>	chnCaptureType;
				
				_auto_capture_parm_(int max_chn):chnNormalTimeInterval(max_chn, 0),chnAlarmTimeInterval(max_chn, 0),chnCaptureType(max_chn, 0)
				{
				}
			}auto_capture_parm;


			public:
			    static hddCapturer* Instance(){static hddCapturer obj;return &obj;}
			public:
			    RS_VOID Init();
			    RS_VOID EnableAutoCapture();
			    RS_VOID DisableAutoCapture();
			    RS_VOID DisableAutoCaptureSync();
			    RS_VOID ManualCapture(RS_S32 chn);
			    RS_VOID runAutoCapture(RS_S32 chn);
				RS_VOID stopAutoCapture(RS_S32 chn);
				RS_VOID cleanPicBuf(int chn);
			public:
#ifndef USE_IOSERVICE_POOL	
			    hddCapturer():m_binit(false),m_stop(false),\
			    m_timer(HddCapturerService::get_io_service()),\
			    m_pMainThread(nullptr),m_pRecordThread(nullptr),\
			    m_pCRecordManage(nullptr),m_snapframnum(0),m_CaptureThreadState(RECORD_THREAD_STOPPED),\
			    m_s32CapCtrlFg(MAX_CHN_NUM, STOP_ALL_TYPE),m_pstAutoCapturehandle(nullptr),m_pstManualCapturehandle(nullptr)
#else
			    hddCapturer():m_binit(false),m_stop(false),\
			    m_timer(IoSThreadPool::get_io_service()),\
			    m_pMainThread(nullptr),m_pRecordThread(nullptr),\
			    m_pCRecordManage(nullptr),m_snapframnum(0),m_CaptureThreadState(RECORD_THREAD_STOPPED),\
			    m_s32CapCtrlFg(MAX_CHN_NUM, STOP_ALL_TYPE),m_pstAutoCapturehandle(nullptr),m_pstManualCapturehandle(nullptr)
#endif
			    {
			    	for(int i = 0;i<MAX_CHN_NUM; i++)
			    	{
						m_PicFlash[i] = RS_FALSE;
					}
			    	m_ptrManualCaplock = boost::make_shared<ho::mutex>();
			    	pthread_mutex_init(&m_PicBuffLock, NULL);
			    }
			    ~hddCapturer()
			    {
			    	m_ptrManualCaplock.reset();
					pthread_mutex_destroy(&m_PicBuffLock);
				}
			private:
				RS_VOID initAutoCapture();
			    RS_VOID upCaptureEna();
			    RS_S32  WritePicToFile();	
				RS_VOID updateAutoCapture(const auto_capture_parm& parm);
			    RS_S32  WritePicToBuf(RS_S32 chn, pic_info_t *pPicInfo, RS_U8 *buf, RS_BOOL flushFlag);
			    RS_VOID FreePicBuf(int chn);
			    RS_S32  CreatPicBuf();
				RS_S32 CheckCaptureParam(RS_S32 chn, auto_capture_parm& parm);
				RS_S32 SnapFromVencForHDD(RS_S32 chn, RS_U32 type, pic_info_t *pic, RS_S8 **pic_buf, RS_U8 streamType);
				RS_VOID  ReleaseAutoCapture();
				RS_VOID  ReleaseManualCapture();
			private:
			    void start_timer()
				{
					upCaptureEna();
					WritePicToFile();
					m_timer.expires_after(boost::asio::chrono::seconds(1));
					m_timer.async_wait(std::bind(&hddCapturer::on_timer, this));
				}

				void on_timer()
				{
					if(!m_stop)
					{
						return start_timer();
					}
					m_timer.cancel();
					DisableAutoCapture();
					for(int chn=0; chn < MAX_CHN_NUM; chn++)
					{
						FreePicBuf(chn);
					}
					m_binit = false;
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
				struct manual_capture_to_handle
				{
					int 							s32chn;
					unsigned char* 					ptmppic;
					boost::shared_ptr<ho::mutex>	ptrlock;
					process_pic_write_to_cb			process_pic_write;
					process_snap_pic_cb				process_snap_pic;
					process_release_cb				process_release;
					
					manual_capture_to_handle( 			const int 								&_chn,   				\
														const boost::shared_ptr<ho::mutex>		&_ptrlock,				\
														const process_pic_write_to_cb 			&_process_pic_write_to,	\
														const process_snap_pic_cb				&_process_snap_pic,		\
														const process_release_cb				&_process_release):		\
														s32chn(_chn),											\
														ptmppic(nullptr),										\
														ptrlock(_ptrlock),										\
														process_pic_write(_process_pic_write_to),				\
														process_snap_pic(_process_snap_pic),					\
														process_release(_process_release)
					{
						ptmppic = (unsigned char *)memalign(512, PICTURE_WRITE_BUFFER);
#ifndef USE_IOSERVICE_POOL	
						HddCapturerService::async_call(std::bind(&manual_capture_to_handle::go, this));
#else
						IoSThreadPool::async_call(std::bind(&manual_capture_to_handle::go, this));
#endif
					}
												
					~manual_capture_to_handle()
					{
						if(ptmppic)
						{
							free(ptmppic);
						}
						
						if(ptrlock)
						{
							ptrlock->unlock();
						}
					}


					void go()
					{
						pic_info_t picInfo = {};
					    RS_S32 retval = process_snap_pic(s32chn, PIC_MANUAL, &picInfo, (RS_S8 **)&ptmppic, 0);
						if (0 == retval)
						{
							for(RS_S32 i = s32chn; i < MAX_CHN_NUM; i++)
							{
								picInfo.chn = i;
								process_pic_write(i, &picInfo, ptmppic, RS_TRUE);
							}
						}
						else
						{
							DEBUG("ManualCapture SnapFromVdec failed ...");
						}
						end();
					}

					void end()
					{
						process_release();
						delete this;
					}
					
				};
			private:
				struct auto_capture_to_handle
			    {
					typedef struct _chn_parm_
			    	{
						int                    					vtype;
						boost::shared_ptr<ho::mutex>	        ptrChnEnablelock;
						int                    					chnCaptureControl;
						int 									chntimeTemp;
						unsigned long long     					chnCaptureStime;

					    _chn_parm_() : vtype(0),chnCaptureControl(0),chntimeTemp(0),chnCaptureStime(0)
			            {
			                ptrChnEnablelock.reset();
			            }

					}chn_parm;
						
					boost::asio::steady_timer 		handle_timer;
					std::vector<chn_parm>			chnparm;
					ho::mutex						fglock;
					bool							bclose;
					bool							bstop;
					bool							brun;
			        int                             TimeInterval;
			        unsigned long long              lastFrametime;
				    unsigned long long              osTime;
					

			        char*                           ptmppic;
					auto_capture_parm				chnCaptureParm;
					process_release_cb				process_release;
					process_pic_write_to_cb			process_pic_write;
					process_snap_pic_cb				process_snap_pic;

					auto_capture_to_handle(				boost::asio::io_service &_ios,					\
														const process_release_cb		&_process_release,		\
														const process_pic_write_to_cb 	&_process_pic_write_to,	\
														const process_snap_pic_cb		&_process_snap_pic		\
														):												\
						handle_timer(_ios),																\
						bclose(false),		\
						bstop(false),   	\
						brun(false),		\
			            TimeInterval(0),	\
			            lastFrametime(0),	\
			            osTime(0),          \
			            ptmppic(nullptr),	\
			            chnCaptureParm(MAX_CHN_NUM),		\
			            process_release(_process_release),			\
			            process_pic_write(_process_pic_write_to),	\
			            process_snap_pic(_process_snap_pic)
					{
			            ptmppic = (RS_S8 *)memalign(512, PICTURE_WRITE_BUFFER);
						for(int chn = 0; chn < MAX_CHN_NUM; ++chn)
						{
							chnCaptureParm.chnAlarmTimeInterval[chn] = 2;
							chnCaptureParm.chnCaptureType[chn] = 0;
							chnCaptureParm.chnNormalTimeInterval[chn] = 2;
							chn_parm parm;
							parm.ptrChnEnablelock = boost::make_shared<ho::mutex>();
							chnparm.insert(chnparm.end(), parm);
						}

#ifndef USE_IOSERVICE_POOL	
			            HddCapturerService::async_call(std::bind(&auto_capture_to_handle::go, this));
#else
			           	IoSThreadPool::async_call(std::bind(&auto_capture_to_handle::go, this));
#endif
					}

					~auto_capture_to_handle()
					{
			            if(ptmppic)
			            {
							free(ptmppic);
			            }
						chnparm.clear();
					}


					void up_capture(const auto_capture_parm& parm)
					{
						if(is_run())
						{
							std::for_each(chnparm.begin(), chnparm.end(), [](chn_parm &ptr){ ptr.ptrChnEnablelock->lock(); });
							chnCaptureParm.chnNormalTimeInterval = parm.chnNormalTimeInterval;
							chnCaptureParm.chnAlarmTimeInterval = parm.chnAlarmTimeInterval;
							chnCaptureParm.chnCaptureType = parm.chnCaptureType;
							std::for_each(chnparm.begin(), chnparm.end(), [](chn_parm &ptr){ ptr.ptrChnEnablelock->unlock(); });
						}
					}


					void start_timer()
					{
						if(MAX_CHN_NUM > 1)
						{
							handle_timer.expires_after(boost::asio::chrono::milliseconds(100));
						}
						else
						{
							handle_timer.expires_after(boost::asio::chrono::milliseconds(200));
						}
						handle_timer.async_wait(std::bind(&auto_capture_to_handle::on_timer, this));
					}

			        void on_timer()
					{
						if(!is_end())
						{
							if(is_stop())
							{
								return start_timer();
							}
							
			                if(is_run())
			                {
			                	for (int chn = 0; chn < MAX_CHN_NUM; chn++)
			            		{
				                	if(is_interval(chn))
				                	{
				                    	handle(chn);
				                	}
			                	}
			                }
			                return start_timer();
						}
						handle_timer.cancel();
						process_release();
						bclose = false;
						delete this;
					}

					bool is_stop()
			        {
			        	ho::lock_guard lock(fglock);
						return bstop;
					}

					bool is_run()
			        {
			        	ho::lock_guard lock(fglock);
						return brun;
					}

					bool is_end()
					{
						ho::lock_guard lock(fglock);
			            return bclose;
					}

			        int enablechn(int chn)
			        {
			            if (chn >= MAX_CHN_NUM)
			            {
			                DEBUG("invalid chn%d", chn);
			                return -1;
			            }
			            
			            ho::lock_guard lock(*(chnparm[chn].ptrChnEnablelock));
			            if (chnparm[chn].chnCaptureControl == RCT_STARTSUCC)
			            {
			                DEBUG("chn:%d had already started\n ", chn);
			                return 0;
			            }

			            chnparm[chn].chnCaptureControl = RCT_STARTSUCC;
			            chnparm[chn].chnCaptureStime = (unsigned long long)SysTimeManage::GetClockMonotonicSec() * 1000000000ULL + (RS_U64)chn * 200000000;
			            return 0;
			        }

			        int disablechn(int chn)
			        {
			            if (chn >= MAX_CHN_NUM)
			            {
			                DEBUG("invalid chn%d", chn);
			                return -1;
			            }
			            
			            ho::lock_guard lock(*(chnparm[chn].ptrChnEnablelock));
			            if (chnparm[chn].chnCaptureControl == RCT_IDLE)
			            {
			                DEBUG("chn:%d had already stopped", chn);
			                return 0;
			            }

			            chnparm[chn].chnCaptureControl = RCT_IDLE;
			            return 0;
			        }

					bool is_allchndisable()
			        {
			        	for(int chn = 0; chn < MAX_CHN_NUM; ++chn)
						{
							ho::lock_guard lock(*(chnparm[chn].ptrChnEnablelock));
							if (chnparm[chn].chnCaptureControl != RCT_IDLE)
							{
								return false;
							}
			        	}
						return true;
					}

			        bool is_interval(int chn)
			        {
			            ho::lock_guard lock(*(chnparm[chn].ptrChnEnablelock));
			            if (chnparm[chn].chnCaptureControl == 0)
			            {
			                return false;
			            }

			            chnparm[chn].vtype = chnCaptureParm.chnCaptureType[chn];

			            TimeInterval = 0;
			            if (chnparm[chn].vtype & PIC_NORMAL)
			            {
			                TimeInterval = chnCaptureParm.chnNormalTimeInterval[chn];
			            }

			            if (chnparm[chn].vtype & PIC_IOALARM || chnparm[chn].vtype & PIC_MDALARM || chnparm[chn].vtype & PIC_PIRALARM || chnparm[chn].vtype & PIC_SOUND_ALARM)
			            {
			                if (TimeInterval == 0)
			                {
			                    TimeInterval = chnCaptureParm.chnAlarmTimeInterval[chn];
			                }
			                else
			                {
			                    TimeInterval = MIN(TimeInterval, chnCaptureParm.chnAlarmTimeInterval[chn]);
			                }
			            }
						unsigned int tmpOstime{};
						if(!SysTimeManage::GetClockMonotonicSec(tmpOstime))
						{
							return false;
						}
                        osTime = tmpOstime * 1000000000ULL;
			            if ((osTime + 100000000) - chnparm[chn].chnCaptureStime < TimeInterval*1000000000ULL)
			            {
			                return false;
			            }

			            if (chnparm[chn].chntimeTemp < MAX(chnCaptureParm.chnNormalTimeInterval[chn], chnCaptureParm.chnAlarmTimeInterval[chn]))
			            {
			                if(chnCaptureParm.chnNormalTimeInterval[chn] > chnCaptureParm.chnAlarmTimeInterval[chn])
			                {
			                    chnparm[chn].vtype &= ~PIC_NORMAL;
			                }
			                else
			                {
			                    chnparm[chn].vtype &= ~PIC_ALL_ALARM;
			                }
			            }
			            else
			            {
			                chnparm[chn].chntimeTemp = 0;
			            }
			            chnparm[chn].chntimeTemp += TimeInterval;
			            return true;
			        }

			        bool handle(int chn)
			        {
			            ho::lock_guard lock(*(chnparm[chn].ptrChnEnablelock));
			            if(0 != chnparm[chn].vtype)
			            {
			                RS_BOOL    flushFlag = RS_FALSE;
			                pic_info_t picInfo = {};
							int retval = process_snap_pic(chn, chnparm[chn].vtype, &picInfo, (char **)&ptmppic, 0);
			                if (0 == retval)
			                {
			                    if (osTime - lastFrametime >= TIMEINTERVAL*1000000000ULL)
			                    {
			                        flushFlag = RS_TRUE;
			                    }
			                    else
			                    {
			                        flushFlag = RS_FALSE;
			                    }
			                    picInfo.chn = chn;
								process_pic_write(chn, &picInfo, (unsigned char*)ptmppic, flushFlag);
			                    chnparm[chn].chnCaptureStime = osTime;
								if(flushFlag)
			                    	lastFrametime = osTime;
			                }
			                else
			                {
			                    return false;
			                }

			            }

			            return true;
			        }

					void go()
					{
						return start_timer();
					}

					void start()
					{
						ho::lock_guard lock(fglock);
						bstop = false;		
					}

					void stop()
					{
						ho::lock_guard lock(fglock);
						bstop = true;		
					}
					
					void close()
					{
						ho::lock_guard lock(fglock);
						bclose = true;		
					}	

					void run(bool _b)
					{
						ho::lock_guard lock(fglock);
						brun = _b;
					}	
				};
			private:
				bool								m_binit;
			    bool                            	m_stop;
				ho::mutex							m_pstThreadStatelock;
				ho::mutex							m_pstAutoCapturelock;
				boost::shared_ptr<ho::mutex> 		m_ptrManualCaplock;
			    boost::asio::steady_timer			m_timer;
			    struct auto_capture_to_handle*  	m_pstAutoCapturehandle;
				struct manual_capture_to_handle*	m_pstManualCapturehandle;

				MainThread*							m_pMainThread;
				CRecordThread*						m_pRecordThread;
				CRecordManage*						m_pCRecordManage;
				
				ho::mutex							m_snapchnlock;
				RS_U32								m_snapframnum;
				pic_buf_t 							m_PicBuffer[MAX_CHN_NUM]{};
				
				RS_BOOL 							m_PicFlash[MAX_CHN_NUM];
				RS_S32 								m_CaptureThreadState;
				std::vector<StopCapture_E> 			m_s32CapCtrlFg;
				pthread_mutex_t 					m_PicBuffLock;
			};
		}
	}
}


typedef ipccommon::recordcapturer::sdcapturer::hddCapturer SdCapturer;

