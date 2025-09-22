#include "motionsearch.h"
#include "mainthread.h"
#include "rs_securec.h"
#include "systimemanage.h"

namespace ipccommon
{
	namespace recordsearch
	{
		namespace smartmotion
		{
			static RS_S32 u64ToDateTime(RS_U64 u64Time, DateTime_t *pstRsTime)
			{
				struct tm trueTime = {0};
				long tmpTvSecc = 0;
				
				if (pstRsTime == NULL)
				{
					return -1;
				}
				tmpTvSecc = u64Time/1000000;
				gmtime_r(&tmpTvSecc, &trueTime);
				pstRsTime->year   = trueTime.tm_year;/*means  +1900-2000*/
				pstRsTime->month  = trueTime.tm_mon + 1;
				pstRsTime->day    = trueTime.tm_mday;
				pstRsTime->hour   = trueTime.tm_hour;
				pstRsTime->minute = trueTime.tm_min;
				pstRsTime->second = trueTime.tm_sec;
				return 0;
			}

			/*�Ѵ����ʱ��ṹ��ת������ֵ*/
			static RS_U64 DateTimetoU64(const DateTime_t &stRsTime)
			{
				//RS_U64 s32Time = 0;
				struct tm tmTime = {0};
				struct timeval tvTime = {0, 0};

				if(stRsTime.year > 1900)
				{
					tmTime.tm_year = stRsTime.year - 1900;	/* ��ݣ���ֵ����ʵ����ݼ�ȥ1900 */
				}
				else if (stRsTime.year > 100)
				{
					tmTime.tm_year = stRsTime.year; /*��ִ���100��С��1900*/
				}
				else {
					tmTime.tm_year = stRsTime.year +100;
				}

				tmTime.tm_mon  = stRsTime.month - 1;	/* �·ݣ���һ�¿�ʼ��0����һ�£� - ȡֵ����Ϊ[0,11] */
				tmTime.tm_mday = stRsTime.day;
				tmTime.tm_hour = stRsTime.hour;
				tmTime.tm_min  = stRsTime.minute;
				tmTime.tm_sec  = stRsTime.second;

				tvTime.tv_sec = mktime(&tmTime);

				return tvTime.tv_sec;
			}
			
			RS_VOID motionSearch::Init()
			{
				if(!m_binit && NULL != CRecordManage::Instance())
				{
					m_pRecordThread  = CRecordManage::Instance()->GetRecordThreadPtr();
					if(m_pRecordThread)
					{
						//m_MDStateRngBuf.pMDStateInfo = (MDStateInfo_S *)memalign(8,MAX_RNGBUF_NUM*sizeof(MDStateInfo_S));
						//m_MDStateRngBuf.FreeCnt = MAX_RNGBUF_NUM;
						
#ifndef USE_IOSERVICE_POOL	
						MotionSearchService::async_call(std::bind(&motionSearch::go, this));
#else
						IoSThreadPool::async_call(std::bind(&motionSearch::go, this));
#endif	
						m_binit = true;
					}
				}

			}

			RS_VOID motionSearch::deInit()
			{
				if(!m_binit)
				{
					m_binit = false;
					/*if (m_MDStateRngBuf.pMDStateInfo)
				    {
				        free(m_MDStateRngBuf.pMDStateInfo);
				        m_MDStateRngBuf.pMDStateInfo = nullptr;
				    }*/
					close();
				}
			}

			RS_VOID motionSearch::areBitDump(const RS_VOID* p, RS_S32 len)
			{
				if(p == nullptr || len > 512)return;
				const RS_U8* data = static_cast<const RS_U8*>(p);
				RS_S8 lnbuf[64] = {0};
				RS_S32 lnofs = 0;
				for(RS_S32 i=0; i<len; i++)
				{
					if((i & 0xf) == 0)
					{
						rs_sprintf_s(lnbuf, sizeof(lnbuf), "%03X:", i);
						lnofs = 4;
					}
					rs_snprintf_s(lnbuf + lnofs , sizeof(lnbuf + lnofs), sizeof(lnbuf + lnofs) - 1, " %02X", data[i]);
					lnofs += 3;
					if((i & 0xf) == 0xf || i == len - 1)
					{
						DEBUG("%s\n", lnbuf);
					}
				}
			}


			RS_VOID motionSearch::deSmartRegion(const std::list<unsigned int>& lstSmartRegion, mo_area_t& stArea)
			{
				int cnt = 0;
                u8_t pSmartRegion[RFS_MO_BIT_SIZE] = {};
                rs_memset_s(stArea.bit, sizeof(stArea.bit), 0, sizeof(stArea.bit));
                for (BOOST_AUTO(ptr, lstSmartRegion.begin()); ptr != lstSmartRegion.end(); ptr++)
                {
                    for (int i = 0; i < 4; i++)
                    {
                        if (cnt < RFS_MO_BIT_SIZE)
						{
                            pSmartRegion[cnt]=(( (*ptr) >> (8*i) ) & 0xff);
                            cnt++;
                        }
                    }
                }
                rs_memcpy_s(stArea.bit, sizeof(stArea.bit), &pSmartRegion, sizeof(stArea.bit));
                areBitDump(stArea.bit, sizeof(stArea.bit));
			}
			
			RS_VOID motionSearch::WriteMDStateToMdRngBuf(const ALARM_INFO_S* alarmInfo, bool Is_next_event)
			{
				if(nullptr == alarmInfo)
				{
					//DEBUG_INFO(("Fail to write Ipc MD state info\n"));
					return ;
				}

				#if 0
				MotionSearchLock lock(m_mdRngBuflock);
				if(m_MDStateRngBuf.FreeCnt > 0 && m_MDStateRngBuf.FreeCnt  <= MAX_RNGBUF_NUM)
				{
					MDStateInfo_S stMDStateInfo = {};
			        stMDStateInfo.ChnId =  alarmInfo->MotionSearchAlarm.ChnId;
			        for(unsigned char i = 0; i < 18; i++)
			        {
			            stMDStateInfo.MDState[i] = alarmInfo->MotionSearchAlarm.MDState[i];
			        }
			        rs_memcpy_s(&stMDStateInfo.MDtime, sizeof(stMDStateInfo.MDtime), &alarmInfo->MotionSearchAlarm.MDtime, sizeof(stMDStateInfo.MDtime));

					rs_memcpy_s(&(m_MDStateRngBuf.pMDStateInfo[m_MDStateRngBuf.WriteIndex]),\
								sizeof(m_MDStateRngBuf.pMDStateInfo[m_MDStateRngBuf.WriteIndex]),\
								&stMDStateInfo,\
								sizeof(m_MDStateRngBuf.pMDStateInfo[m_MDStateRngBuf.WriteIndex]));
					m_MDStateRngBuf.WriteIndex = (m_MDStateRngBuf.WriteIndex + 1) % MAX_RNGBUF_NUM;
					m_MDStateRngBuf.FreeCnt--;
					m_MDStateRngBuf.UsedCnt++;				
					return 0;
				}
				return -1;
				#else
			#if 0
				CDEBUG(DBG_COLOR_BLUE, "[%d][%d][%d]-[%d][%d][%d]", \
				alarmInfo->MotionSearchAlarm.MDtime.year, alarmInfo->MotionSearchAlarm.MDtime.month, alarmInfo->MotionSearchAlarm.MDtime.day,\
				alarmInfo->MotionSearchAlarm.MDtime.hour, alarmInfo->MotionSearchAlarm.MDtime.minute, alarmInfo->MotionSearchAlarm.MDtime.second);
			#endif
				MDStateInfo_S stMDStateInfo = {};
				stMDStateInfo.ChnId =  alarmInfo->MotionSearchAlarm.ChnId;
				stMDStateInfo.is_new_event = Is_next_event;
				for(unsigned char i = 0; i < 18; i++)
				{
					stMDStateInfo.MDState[i] = alarmInfo->MotionSearchAlarm.MDState[i];
				}
				rs_memcpy_s(&stMDStateInfo.MDtime, sizeof(stMDStateInfo.MDtime), &alarmInfo->MotionSearchAlarm.MDtime, sizeof(stMDStateInfo.MDtime));
				do
				{
					MotionSearchLock lock(m_mdRngBuflock);
					m_stMdStateAlarm.push(stMDStateInfo);
				}while(0);
				#endif
			}

			RS_VOID motionSearch::Addsmdpoint(MDStateInfo_S& alarmInfo, int ret)
			{
				DEBUG("ret = %d", ret);
				if (ret < 0)
				{
					return ;
				}
				DateTime_t st_curtime{};
				TimeTypeSwitch(&alarmInfo.MDtime, &st_curtime);
			#if 0
				DEBUG("1111[%d][%d][%d]-[%d][%d][%d]", \
					alarmInfo.MDtime.year, alarmInfo.MDtime.month, alarmInfo.MDtime.day,\
					alarmInfo.MDtime.hour, alarmInfo.MDtime.minute, alarmInfo.MDtime.second);
				DEBUG("st_curtime[%d][%d][%d]-[%d][%d][%d]", \
					st_curtime.year, st_curtime.month, st_curtime.day,\
					st_curtime.hour, st_curtime.minute, st_curtime.second);
			#endif
				auto curItime = DateTimetoU64(st_curtime);
				for (int i=1; i<=ret; i++)
				{
					curItime += 1;
					U64ToDateTime(curItime*1000000, &st_curtime);
					TimeTypeSwitch(&st_curtime, &alarmInfo.MDtime);					
					WriteMoBit(alarmInfo.ChnId, &alarmInfo.MDtime,alarmInfo.MDState);
				}
	
			}

			RS_S32 motionSearch::ModifySMDtime(MDStateInfo_S* alarmInfo)
			{
				DateTime_t st_curtime{};
				TimeTypeSwitch(&(alarmInfo->MDtime), &st_curtime);
				auto curItime = DateTimetoU64(st_curtime);
				RS_U64 tmp_curIframe = 0;
				RS_U64 tmp_preIframe = 0;
				do
				{
					MotionSearchLock lock(m_mdIframeTMlock);
					tmp_curIframe =  Tm_curtIframe;
					tmp_preIframe = Tm_preIframe;
				}while(0);
				
				//��ǰSMDʱ�����I֡ʱ��
				if(tmp_curIframe == curItime || tmp_preIframe == curItime)
				{
					return 0;
				}
				//DEBUG("Tm_curtIframe:%llu, curItime:%llu, Tm_preIframe:%llu", tmp_curIframe, curItime, tmp_preIframe);
				//��ǰ��smdʱ���д¼��I֡ʱ���������˳��ȴ�
				if(tmp_curIframe < curItime)
				{
					//DEBUG("[%d][%d][%d]-[%d][%d][%d]", \
					//alarmInfo->MDtime.year, alarmInfo->MDtime.month, alarmInfo->MDtime.day,\
					//alarmInfo->MDtime.hour, alarmInfo->MDtime.minute, alarmInfo->MDtime.second);
					return -1;
				}
				
				//���smd�¼���ʱ������������I֮֡�䣬��smd�Ŀ�ʼ֡ƫ�Ƶ�I֡��				
				if (tmp_curIframe > curItime && tmp_preIframe < curItime)
				{
					_date_time_t_ st_mdytime{};
					U64ToDateTime(tmp_preIframe*1000000, &st_mdytime);
					TimeTypeSwitch(&st_mdytime, &(alarmInfo->MDtime));
					return (RS_S32)curItime - tmp_preIframe;
				}

				return 0;
			}

			RS_VOID motionSearch::GetrecIframeTime(RS_U64 time)
			{
				//DEBUG(" Iframe time [%llu]", time/1000000);
				MotionSearchLock lock(m_mdIframeTMlock);
				Tm_preIframe = Tm_curtIframe;
				Tm_curtIframe = time/1000000;
				if (Tm_preIframe == 0 || (Tm_curtIframe - Tm_preIframe > 10))
				{
					m_bframeTmok = false;
					Tm_preIframe = Tm_curtIframe;					
					return;
				}		
				m_bframeTmok = true;
				
			}

			RS_S32 motionSearch::HandleSMDevnet(MDStateInfo_S& alarmInfo)
			{

				if(alarmInfo.is_new_event)
				{
					//DEBUG("m_stMdStateAlarm new_event");
					int ret = ModifySMDtime(&alarmInfo);	
					return ret;
				}else{
					return 0;
				}

				return 0;
			}


			RS_S32 	motionSearch::WriteMoBit(RS_S32 chn,     record_time_t *time, RS_U32 *pStateBuf)
			{
				if(time == nullptr && pStateBuf == nullptr)return -1;
			 	return m_pRecordThread->WriteMoBit(chn, time, pStateBuf);
			}

			RS_VOID	motionSearch::WriteMdRngBufToRfs()
			{
				//int Readex = 0, itmpRet = 0;;
				//record_time_t tTime = {};
				//MotionSearchLock lock(m_mdRngBuflock);
				long long tt = 0;
				if(!m_stMdStateAlarm.empty())
				{
					std::queue<MDStateInfo_S> write;
					do
					{
						MotionSearchLock lock(m_mdRngBuflock);
						
						while(m_stMdStateAlarm.size() > 0)
						{
							if(m_bframeTmok)
								write.push(m_stMdStateAlarm.front());
							m_stMdStateAlarm.pop();
						}
					}
					while(0);

					//DEBUG("[%s]<%d>[--writeMobit:%d-----]\n",__func__,__LINE__,write.size());
					while(write.size()>0)
					{
						MDStateInfo_S& stValue =  write.front();
						int ret = HandleSMDevnet(stValue);
						//retС��0��ʾ��ǰsmdʱ�������I֡ʱ������ret����0��ʾ�ڵ�ǰI֡����һI֡ʱ��֮�䣬С��0��ʾ����һI֡ʱ����
						if (ret < 0)
						{
							if(tt == 0)
							{
								tt = SysTimeManage::GetClockMonotonicMsec();
							}
							else
							{
								if(SysTimeManage::GetClockMonotonicMsec()-tt>10*1000)
								{
									tt = 0;
									WriteMoBit(stValue.ChnId, &stValue.MDtime, stValue.MDState);
									write.pop();
									continue;
								}
							}
							mSleep(200);
							continue;							
						}
						else if (ret > 0)
						{
							WriteMoBit(stValue.ChnId, &stValue.MDtime, stValue.MDState);
							Addsmdpoint(stValue, ret);
						}
						else{
							WriteMoBit(stValue.ChnId, &stValue.MDtime, stValue.MDState);
						}

						tt = 0;
						write.pop();
					}

				}
				#if 0
				if((m_MDStateRngBuf.UsedCnt > 0) && (m_MDStateRngBuf.UsedCnt <= MAX_RNGBUF_NUM))
				{
					while (m_MDStateRngBuf.UsedCnt > 0)
					{
						Readex= m_MDStateRngBuf.ReadIndex;
						tTime = m_MDStateRngBuf.pMDStateInfo[Readex].MDtime;
		                itmpRet = WriteMoBit(m_MDStateRngBuf.pMDStateInfo[Readex].ChnId,
		                                        &tTime,
												m_MDStateRngBuf.pMDStateInfo[Readex].MDState);

						m_MDStateRngBuf.ReadIndex++;
						m_MDStateRngBuf.ReadIndex %= MAX_RNGBUF_NUM;
						m_MDStateRngBuf.FreeCnt++;
						m_MDStateRngBuf.UsedCnt--;
					}
				}
				else if(m_MDStateRngBuf.UsedCnt > MAX_RNGBUF_NUM)
				{
					m_MDStateRngBuf.UsedCnt = 0;
				}
				#endif
			}
		}
	}
}
