#include "hddCapturer.h"
#include "alarmmanage.h"
#ifdef _SUPPORT_SNAP_
#include "snapmanager.h"
#endif
#include "json_param_manage.h"

namespace ipccommon
{
	namespace recordcapturer
	{
		namespace sdcapturer
		{
			RS_VOID hddCapturer::Init()
			{
				if(!m_binit)
				{
					m_pMainThread = MainThread::Instance();
					if(m_pMainThread != nullptr)
					{
						m_pCRecordManage = CRecordManage::Instance();
						if(m_pCRecordManage != nullptr)
						{
							m_pRecordThread = m_pCRecordManage->GetRecordThreadPtr();
						}
					}

					if(m_pMainThread && m_pCRecordManage && m_pRecordThread)
					{
						m_binit = true;
					
						CreatPicBuf();
						
						initAutoCapture();

						EnableAutoCapture();

                    #ifndef USE_IOSERVICE_POOL
						HddCapturerService::async_call(std::bind(&hddCapturer::go, this));
                    #else
						IoSThreadPool::async_call(std::bind(&hddCapturer::go, this));
                    #endif	
					}
				}
			}

			RS_VOID hddCapturer::initAutoCapture()
			{		
				ho::lock_guard lock(m_pstAutoCapturelock);	
				if(m_binit)
				{
					if(nullptr == m_pstAutoCapturehandle)
					{
                    #ifndef USE_IOSERVICE_POOL
						m_pstAutoCapturehandle = new auto_capture_to_handle(HddCapturerService::get_io_service(),
														std::bind(&hddCapturer::ReleaseAutoCapture, this),
														std::bind(&hddCapturer::WritePicToBuf, this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4),
														std::bind(&hddCapturer::SnapFromVencForHDD, this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5));
                    #else
						m_pstAutoCapturehandle = new auto_capture_to_handle(IoSThreadPool::get_io_service(),
														std::bind(&hddCapturer::ReleaseAutoCapture, this),
														std::bind(&hddCapturer::WritePicToBuf, this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4),
														std::bind(&hddCapturer::SnapFromVencForHDD, this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5));
                    #endif
						if(m_pstAutoCapturehandle)
						{
							ho::lock_guard lock(m_pstThreadStatelock);	
							m_CaptureThreadState = RECORD_THREAD_RUNNING;
						}
					}
				}
			}

			RS_VOID hddCapturer::EnableAutoCapture()
			{
				ho::lock_guard lock(m_pstAutoCapturelock);
				if(m_binit && nullptr != m_pstAutoCapturehandle)
				{
					ho::lock_guard lock(m_pstThreadStatelock);
					if(m_CaptureThreadState != RECORD_THREAD_RUNNING)
					{
						m_pstAutoCapturehandle->start();	
						m_CaptureThreadState = RECORD_THREAD_RUNNING;
					}
				}
			}
			RS_VOID hddCapturer::DisableAutoCapture()
			{
				m_pstAutoCapturehandle->close();
			}

			RS_VOID hddCapturer::DisableAutoCaptureSync()
			{
				ho::lock_guard lock(m_pstAutoCapturelock);
				if(nullptr != m_pstAutoCapturehandle)
				{
					ho::lock_guard lock(m_pstThreadStatelock);
					if(m_CaptureThreadState != RECORD_THREAD_STOPPED)
					{
						m_pstAutoCapturehandle->stop();
						m_CaptureThreadState = RECORD_THREAD_STOPPED;
						std::for_each(m_s32CapCtrlFg.begin(), m_s32CapCtrlFg.end(), [](StopCapture_E &_e){ _e = STOP_ALL_TYPE; });
					}
					//while(m_CaptureThreadState != RECORD_THREAD_STOPPED){ho::thread::sleep(100);}
				}

			}

			RS_VOID hddCapturer::ManualCapture(RS_S32 chn)
			{
				if(m_binit)
				{	
					if(nullptr == m_pstManualCapturehandle)
					{
						m_ptrManualCaplock->lock();
#ifndef USE_IOSERVICE_POOL	
						m_pstManualCapturehandle = new manual_capture_to_handle(chn, m_ptrManualCaplock,
														std::bind(&hddCapturer::WritePicToBuf, this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4),
														std::bind(&hddCapturer::SnapFromVencForHDD, this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5),
														std::bind(&hddCapturer::ReleaseManualCapture, this));
#else
						m_pstManualCapturehandle = new manual_capture_to_handle(chn, m_ptrManualCaplock,
														std::bind(&hddCapturer::WritePicToBuf, this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4),
														std::bind(&hddCapturer::SnapFromVencForHDD, this, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5),
														std::bind(&hddCapturer::ReleaseManualCapture, this));
#endif
					}	
				}
			}
			
			RS_VOID hddCapturer::runAutoCapture(RS_S32 chn)
			{
				if(m_binit)
				{
					ho::lock_guard lock(m_pstAutoCapturelock);
					if(nullptr != m_pstAutoCapturehandle)
					{
						if(!m_pstAutoCapturehandle->is_end() && !m_pstAutoCapturehandle->is_stop())
						{
							if(!m_pstAutoCapturehandle->is_run())
							{
								m_pstAutoCapturehandle->run(true);
							}
							m_pstAutoCapturehandle->enablechn(chn);
						}		
					}
				}
			}

			RS_VOID hddCapturer::stopAutoCapture(RS_S32 chn)
			{ 
				if(m_binit)
				{
					ho::lock_guard lock(m_pstAutoCapturelock);
					if(nullptr != m_pstAutoCapturehandle)
					{
						m_pstAutoCapturehandle->disablechn(chn);
						if(m_pstAutoCapturehandle->is_allchndisable())
						{
							m_pstAutoCapturehandle->run(false);
						}
					}
				}
			}

			RS_S32 hddCapturer::CheckCaptureParam(RS_S32 chn, auto_capture_parm& parm)
			{
			    if (chn < 0 || chn >= MAX_CHN_NUM)
			    {
			        DEBUG("chn error\n");
			        return -1;
			    }

				const IpcSysJsonPara::CaptureParam_t* pCapturePara = NULL;
				GetStructPtrM(pCapturePara, IpcSysJsonPara::CaptureParam_t, IpcSysJsonPara::TYPE_RECORD_CAPTURE);

			    if (pCapturePara[chn].ChnSwitch != 1)
			    {
			        return -1;
			    }

			    switch(pCapturePara[chn].NormalCapInterval)
			    {
			        case 0:
			            parm.chnNormalTimeInterval[chn] = 5;/*5s*/
			            break;
			        case 1:
			            parm.chnNormalTimeInterval[chn] = 10;/*10s*/
			            break;
			        case 2:
			            parm.chnNormalTimeInterval[chn] = 30;/*30s*/
			            break;
			        case 3:
			            parm.chnNormalTimeInterval[chn] = 60;/*1m*/
			            break;
			        case 4:
			            parm.chnNormalTimeInterval[chn] = 600;/*10m*/
			            break;
			        case 5:
			            parm.chnNormalTimeInterval[chn] = 1800;/*30m*/
			            break;
			        case 6:
			            parm.chnNormalTimeInterval[chn] = 3600;/*1h*/
			            break;
			        default:
			            parm.chnNormalTimeInterval[chn] = 3600;
			            break;
			    }

			    switch(pCapturePara[chn].AlarmCapInterval)
			    {
			        case 0:
			            parm.chnAlarmTimeInterval[chn] = 5;/*5s*/
			            break;
			        case 1:
			            parm.chnAlarmTimeInterval[chn] = 10;/*10s*/
			            break;
			        case 2:
			            parm.chnAlarmTimeInterval[chn] = 30;/*30s*/
			            break;
			        case 3:
			            parm.chnAlarmTimeInterval[chn] = 60;/*1m*/
			            break;
			        case 4:
			            parm.chnAlarmTimeInterval[chn] = 600;/*10m*/
			            break;
			        case 5:
			            parm.chnAlarmTimeInterval[chn] = 1800;/*30m*/
			            break;
			        case 6:
			            parm.chnAlarmTimeInterval[chn] = 3600;/*1h*/
			            break;
			        default:
			            parm.chnAlarmTimeInterval[chn] = 3600;
			            break;
			    }

			    return 0;
			}

			RS_VOID hddCapturer::upCaptureEna()
			{
				auto_capture_parm parm(MAX_CHN_NUM);
			    StopCapture_E s32CapCtrlFlag[MAX_CHN_NUM] = {STOP_CHN_NORMAL};
				const IpcSysJsonPara::MotionParam_t* pMotionParam = NULL;
				GetStructPtrM(pMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
			    for (RS_S32 ch = 0; ch < MAX_CHN_NUM; ch++)
			    {
			        parm.chnCaptureType[ch] = 0;
			        if (0 != CheckCaptureParam(ch, parm))
			        {
			            s32CapCtrlFlag[ch] = STOP_CHN_CLOSE;
			            continue;
			        }

			        if (m_pCRecordManage->CheckRecordCondition() != RS_TRUE)
			        {
			            s32CapCtrlFlag[ch] = STOP_CAPTURE;
			            continue;
			        }

			        if (!m_pRecordThread->IsHddCanBeWrite())
			        {
			            s32CapCtrlFlag[ch] = STOP_CHN_NOT_GROUP;
			            continue;
			        }

			        if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_CAP_NORMAL, ch))
			        {
			            parm.chnCaptureType[ch] |= PIC_NORMAL;
			        }
			        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_CAP_MOTION, ch) && \
			            AlarmManage::Instance()->CheckInAlarm(ALARM_MOTION, ch))
			        {
			            parm.chnCaptureType[ch] |= PIC_MDALARM;
			        }
			        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_CAP_IO, ch))
			        {
			            for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum; s32Index++)
			            {
			                if (AlarmManage::Instance()->CheckInAlarm(ALARM_IO, s32Index))
			                {
			                    parm.chnCaptureType[ch] |= PIC_IOALARM;
			                    break;
			                }
			            }
			        }

			        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_CAP_MOTION, ch) && \
			            AlarmManage::Instance()->CheckInAlarm(ALARM_MOTION_PIR, ch))
			        {
			            parm.chnCaptureType[ch] |= PIC_MDALARM; 
			        }

			        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_CAP_NORMAL, ch) && \
			            AlarmManage::Instance()->CheckInAlarm(ALARM_SOUND_DETECTION, ch))
			        {
			            parm.chnCaptureType[ch] |= PIC_SOUND_ALARM;
			        }

			        if (parm.chnCaptureType[ch] == 0)
			        {
			            s32CapCtrlFlag[ch] = STOP_SCHEDULE;
			            continue;
			        }
                    
			    }
				for(int ch = 0;ch<MAX_CHN_NUM;ch++)
				{
					if(m_s32CapCtrlFg[ch] != s32CapCtrlFlag[ch])
			    	{
			    		if(s32CapCtrlFlag[ch] == STOP_CHN_CLOSE)
			    		{
							
							cleanPicBuf(ch);
							
						}
				        if (0 != s32CapCtrlFlag[ch])
				        {
							stopAutoCapture(ch);
				        }
				        else
				        {	
							runAutoCapture(ch);
				        }

						m_s32CapCtrlFg[ch] = s32CapCtrlFlag[ch];
			    	}
				}

				updateAutoCapture(parm);
			}

			RS_VOID hddCapturer::updateAutoCapture(const auto_capture_parm& parm)
			{
				if(m_binit)
				{
					ho::lock_guard lock(m_pstAutoCapturelock);
					if(m_pstAutoCapturehandle)
					{
						m_pstAutoCapturehandle->up_capture(parm);
					}
				}
			}

			RS_S32 hddCapturer::WritePicToBuf(RS_S32 chn, pic_info_t *pPicInfo, RS_U8 *buf, RS_BOOL flushFlag)
			{
				RS_S32 index = 0, picNr = 0, size = 0;
				RS_S8 *picBuf = nullptr;
				 
				pPicInfo->device_serial = NULL;

				size = pPicInfo->length;
				pthread_mutex_lock(&m_PicBuffLock);
			    if(flushFlag)
			    {
			        m_PicFlash[chn] = flushFlag;
				}

				if (size > m_PicBuffer[chn].blockLen)
				{
					DEBUG("pic too big");
					pthread_mutex_unlock(&m_PicBuffLock);
					return -1;
				}

				if (m_PicBuffer[chn].writeIdx - m_PicBuffer[chn].readIdx >= m_PicBuffer[chn].blockNr)
				{
					DEBUG("buf is full");
					pthread_mutex_unlock(&m_PicBuffLock);
					return -2;
				}

				for (RS_S32 i = m_PicBuffer[chn].writeIdx; i < m_PicBuffer[chn].blockNr + m_PicBuffer[chn].readIdx; i++)
				{
					index = i % m_PicBuffer[chn].blockNr;
					if (size > m_PicBuffer[chn].blockLen - m_PicBuffer[chn].blockPicInfo[index].dataLen
					|| m_PicBuffer[chn].blockPicInfo[index].picInfo.pic_count >= MAX_PIC_INFO_NR)
					{
						m_PicBuffer[chn].writeIdx++;
						continue;
					}

					picBuf = m_PicBuffer[chn].picBuf + index * m_PicBuffer[chn].blockLen
						+ m_PicBuffer[chn].blockPicInfo[index].dataLen;
					rs_memcpy_s(picBuf, size, buf, size);
					pPicInfo->offset = m_PicBuffer[chn].blockPicInfo[index].dataLen;
					picNr = m_PicBuffer[chn].blockPicInfo[index].picInfo.pic_count;
					m_PicBuffer[chn].blockPicInfo[index].picInfo.pic[picNr] = *pPicInfo;
					m_PicBuffer[chn].blockPicInfo[index].picInfo.pic_count++;
					m_PicBuffer[chn].blockPicInfo[index].dataLen += size;
					break;
				}
				if (m_PicBuffer[chn].writeIdx - m_PicBuffer[chn].readIdx >= m_PicBuffer[chn].blockNr)
				{
					DEBUG("buf is full");
					pthread_mutex_unlock(&m_PicBuffLock);
					return -2;
				}

				pthread_mutex_unlock(&m_PicBuffLock);
			    return 0;
			}

			RS_S32 hddCapturer::WritePicToFile()
			{
				if ((m_pCRecordManage->CheckRecordCondition() != RS_TRUE) || (!m_pRecordThread->IsHddCanBeWrite()))
				{
					return -1;
				}

				modCommon::AutoLock talock(CRecordManage::Instance()->GetrfsWrtMutex());
				RS_S32 ret = 0;
				RS_S8 *buf = nullptr;
				RS_S32 index = 0;
				RS_S32 WriteTime = 0;
				for(int chn = 0; chn <MAX_CHN_NUM; chn++)
				{
						pthread_mutex_lock(&m_PicBuffLock);
						
						if (m_PicFlash[chn])
						{
							
							m_PicFlash[chn] = RS_FALSE;
							for (RS_S32 i = m_PicBuffer[chn].readIdx; i < m_PicBuffer[chn].writeIdx + 1; i++)
							{
								if (i == m_PicBuffer[chn].readIdx + m_PicBuffer[chn].blockNr)
								{
									DEBUG("i=%d, ridx=%d, widx=%d\n", i, m_PicBuffer[chn].readIdx, m_PicBuffer[chn].writeIdx);
									break;
								}
								WriteTime++;
								index = i % m_PicBuffer[chn].blockNr;
								buf = m_PicBuffer[chn].picBuf + index * m_PicBuffer[chn].blockLen;

								if (m_PicBuffer[chn].blockPicInfo[index].dataLen)
								{
									ret = rfs_pic_write_start(DISK_GROUP_TYPE_RW, 0, buf, m_PicBuffer[chn].blockLen,
										m_PicBuffer[chn].blockPicInfo[index].dataLen, &m_PicBuffer[chn].blockPicInfo[index].picInfo);
									if (ret != m_PicBuffer[chn].blockPicInfo[index].dataLen)
									{
										if(ret >= 0)
										{
											DEBUG("error. retval=%d\n", ret);
										}
										else if(ret < 0)
										{
											DEBUG("hdd exception. retval=%d\n",  ret);
											m_pRecordThread->DiskExceptionHandler(ret);
											pthread_mutex_unlock(&m_PicBuffLock);
											return -1;
										}
									}
								}
								m_PicBuffer[chn].blockPicInfo[index].dataLen = 0;
								m_PicBuffer[chn].blockPicInfo[index].picInfo.pic_count = 0;
								if (i != m_PicBuffer[chn].writeIdx)
						        	m_PicBuffer[chn].readIdx++;
							}
						}
						else
						{
							if (m_PicBuffer[chn].writeIdx > m_PicBuffer[chn].readIdx)
							{
								
								WriteTime++;
								index = m_PicBuffer[chn].readIdx % m_PicBuffer[chn].blockNr;
								buf = m_PicBuffer[chn].picBuf + index * m_PicBuffer[chn].blockLen;
								ret = rfs_pic_write_start(DISK_GROUP_TYPE_RW, 0, buf, m_PicBuffer[chn].blockLen, 
									m_PicBuffer[chn].blockPicInfo[index].dataLen, &m_PicBuffer[chn].blockPicInfo[index].picInfo);
								if (ret != m_PicBuffer[chn].blockPicInfo[index].dataLen)
						        {
									if(ret >= 0)
									{
										DEBUG("error. retval=%d\n", ret);
									}
									else if(ret < 0)
									{
										DEBUG("hdd exception. retval=%d\n",  ret);
										m_pRecordThread->DiskExceptionHandler(ret);
										pthread_mutex_unlock(&m_PicBuffLock);
										return -1;
									}
						        }
						        m_PicBuffer[chn].blockPicInfo[index].dataLen = 0;
						        m_PicBuffer[chn].blockPicInfo[index].picInfo.pic_count = 0;
						        m_PicBuffer[chn].readIdx++;
							}
						}

					    pthread_mutex_unlock(&m_PicBuffLock);
				}
			    if (!WriteTime)
				{
			    	return -1;
				}
			    return 0;
			}

			RS_VOID hddCapturer::FreePicBuf(int chn)
			{
				pthread_mutex_lock(&m_PicBuffLock);
				if (m_PicBuffer[chn].picBuf)
				{
					free(m_PicBuffer[chn].picBuf);
			        m_PicBuffer[chn].picBuf = NULL;
				}

				for (RS_S32 i = 0; i < m_PicBuffer[chn].blockNr; i++)
				{
					if (m_PicBuffer[chn].blockPicInfo[i].picInfo.pic)
					{
						free(m_PicBuffer[chn].blockPicInfo[i].picInfo.pic);
			            m_PicBuffer[chn].blockPicInfo[i].picInfo.pic = NULL;
					}
				}

				if (m_PicBuffer[chn].blockPicInfo)
				{
					free(m_PicBuffer[chn].blockPicInfo);
			        m_PicBuffer[chn].blockPicInfo = NULL;
				}

				rs_memset_s(&m_PicBuffer[chn], sizeof(pic_buf_t), 0, sizeof(pic_buf_t));
				pthread_mutex_unlock(&m_PicBuffLock);
			}

			RS_VOID hddCapturer::cleanPicBuf(int chn)
			{
				
				pthread_mutex_lock(&m_PicBuffLock);
				m_PicFlash[chn] = RS_TRUE;
				pthread_mutex_unlock(&m_PicBuffLock);
				WritePicToFile();
				pthread_mutex_lock(&m_PicBuffLock);
				int index = 0;
				for (RS_S32 i = 0; i < SNAP_MAX_CACHE; i++)
				{
					m_PicBuffer[chn].blockPicInfo[i].dataLen = 0;
					m_PicBuffer[chn].blockPicInfo[i].picInfo.pic_count = 0;
				}
				m_PicBuffer[chn].readIdx = 0;
				m_PicBuffer[chn].writeIdx = 0;
				pthread_mutex_unlock(&m_PicBuffLock);
			}

			RS_S32 hddCapturer::CreatPicBuf()
			{
				for(int chn = 0;chn <MAX_CHN_NUM; chn++)
				{
					pthread_mutex_lock(&m_PicBuffLock);
					m_PicBuffer[chn].picBuf = (RS_S8 *)memalign(512, PICTURE_WRITE_BUFFER * SNAP_MAX_CACHE);
					if (m_PicBuffer[chn].picBuf == NULL)
					{
						DEBUG("malloc pic buf err\n");
						pthread_mutex_unlock(&m_PicBuffLock);
						return -1;
					}
					m_PicBuffer[chn].blockNr = SNAP_MAX_CACHE;
					m_PicBuffer[chn].blockLen = PICTURE_WRITE_BUFFER;
					m_PicBuffer[chn].readIdx = 0;
					m_PicBuffer[chn].writeIdx = 0;

					m_PicBuffer[chn].blockPicInfo = (block_pic_info_t *)malloc(SNAP_MAX_CACHE * sizeof(block_pic_info_t));
					if (m_PicBuffer[chn].blockPicInfo == NULL)
					{
						pthread_mutex_unlock(&m_PicBuffLock);
						FreePicBuf(chn);
						return -1;
					}
					rs_memset_s(m_PicBuffer[chn].blockPicInfo, SNAP_MAX_CACHE * sizeof(block_pic_info_t), 0, SNAP_MAX_CACHE * sizeof(block_pic_info_t));

					for (RS_S32 i = 0; i < SNAP_MAX_CACHE; i++)
					{
						m_PicBuffer[chn].blockPicInfo[i].picInfo.pic = (pic_info_t *)malloc(MAX_PIC_INFO_NR * sizeof(pic_info_t));
						if (m_PicBuffer[chn].blockPicInfo[i].picInfo.pic == NULL)
						{
							pthread_mutex_unlock(&m_PicBuffLock);
							FreePicBuf(chn);
							return -1;
						}
					}

					pthread_mutex_unlock(&m_PicBuffLock);
				}
				return 0;
			}

			RS_S32 hddCapturer::SnapFromVencForHDD(RS_S32 chn, RS_U32 type, pic_info_t *pic, RS_S8 **pic_buf, RS_U8 streamType)
			{
				if((chn > MAX_CHN_NUM) || (pic == nullptr) || (pic_buf == nullptr))
				{
					DEBUG("param  error!!");
				}
				else
				{
                #ifdef _SUPPORT_SNAP_
					ho::lock_guard lock(m_snapchnlock);
					Size_t size{};
					DateTime_t stTime{};
					RSFrameHead stFrameHead{};
					SnapBuffer buff;

                    
#ifdef _SUPPORT_THERMAL_
                    if (chn == 1)
                    {
                        size = GetImageSize(RES_720P);
                        
                    }
                    else
#endif
                    {
					    size = GetImageSize(MAX_CAPTURE_RES);
                    }
                    
					if (!SnapManager::GetImage(buff, stFrameHead, chn, size.w, size.h))
					{
                        CDEBUG(DBG_COLOR_RED, "[CH%d] GetSnap failed", chn + 1);
					}
					else
					{
						U64ToDateTime(stFrameHead.Time, &stTime);
						stFrameHead.FrameSize = buff.size();
						stFrameHead.FrameType = RSIFrame;
						stFrameHead.EncodeType = RSVideoEncodeJPEG;
						stFrameHead.VideoHead.Width = size.w;
						stFrameHead.VideoHead.Height = size.h;
						stFrameHead.Channel = chn;
						pic->length = stFrameHead.FrameSize + sizeof(RSFrameHead);
						if(pic->length <= PICTURE_WRITE_BUFFER)
						{
							rs_memcpy_s(*pic_buf, PICTURE_WRITE_BUFFER, &stFrameHead, sizeof(stFrameHead));
							rs_memcpy_s(*pic_buf + sizeof(stFrameHead), PICTURE_WRITE_BUFFER, buff.data(), buff.size());
							pic->chn = (RS_U8)chn;
							pic->pic_type = type;
							pic->use_flag = 0;
							pic->frame_no = m_snapframnum++;
							pic->time.year = stTime.year;
							pic->time.month = stTime.month;
							pic->time.day = stTime.day;
							pic->time.hour = stTime.hour;
							pic->time.minute = stTime.minute;
							pic->time.second = stTime.second;
							pic->time.reserved = 0;
							RSFrameHead *pPicHead = (RSFrameHead *)(*pic_buf);
							pPicHead->Time = stFrameHead.Time;
							pPicHead->Pts = pPicHead->Time;
							pPicHead->FrameNo = pic->frame_no;
							pPicHead->FrameTag = RSFrameTag;
							return 0;
						}
						else
						{
							CDEBUG(DBG_COLOR_RED, "[CH%d] Image too big, pic->length = %d", chn + 1, pic->length);
						}
					}
                #endif
				}
				return -1;
			}

			RS_VOID hddCapturer::ReleaseAutoCapture()
			{
				ho::lock_guard pstlock(m_pstAutoCapturelock);
				ho::lock_guard Threadlock(m_pstThreadStatelock);
				m_pstAutoCapturehandle = nullptr;
				m_CaptureThreadState = RECORD_THREAD_STOPPED;
				std::for_each(m_s32CapCtrlFg.begin(), m_s32CapCtrlFg.end(), [](StopCapture_E &_e){ _e = STOP_ALL_TYPE; });
			}

			RS_VOID hddCapturer::ReleaseManualCapture()
			{
				m_pstManualCapturehandle = nullptr;
			}
		}
	}
}


