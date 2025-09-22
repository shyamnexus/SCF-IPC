#ifdef _SUPPORT_OSD_TWINKLE_
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include "commonenum.h"
//#include "comm_funcs.h"
#include "netlib.h"
#include "alarmlist.h"
#include "osd_twinkle.h"
#include "commonthread.h"
#include "rs_securec.h"
#include "json_param_manage.h"

Osd_Twinkle::Osd_Twinkle():_u32ReadIndex(0), _u32ReadPos(0),_fgexit(false)
{
	_subscribeType[SUBS_IO] = 1;
}

Osd_Twinkle::~Osd_Twinkle()
{
	_fgexit = true;
}

bool Osd_Twinkle::Start()
{
	DEBUG("\033[1;31;40m<%s>(%d) ___OSD_Twinkle Start  \033[0m\n", __func__, __LINE__);
	if(0 > CreateDetachedThread(OSD_Twinkle_Thread, this))
	{
		return false;
	}
	return true;	
}

bool Osd_Twinkle::CreateAlarmReadId()
{
	if (_alarmSessionId.empty())
    {
    	_alarmSessionId = newEventManage::instance().CreateSid(); 
    	newEventManage::instance().subscribe(_alarmSessionId, _u32ReadIndex, _u32ReadPos, _subscribeType, NO_SNAP, false, 60);
	}
	return true;
}

bool Osd_Twinkle::ReleaseAlarmReadId()
{
	newEventManage::instance().release(_alarmSessionId);
	return true;
}

bool Osd_Twinkle::GetAlarmInfo(ALARM_INFO_S &tAlarmInfo)
{
	int ret = 0;
	std::vector<std::shared_ptr<newAlarmBase>> eventV = newEventManage::instance().takeAlarm(_alarmSessionId, _u32ReadIndex, _u32ReadPos, ret, 1000, true);
	if (ret == -1) 
	{
		_u32ReadIndex = 0;
		newEventManage::instance().subscribe(_alarmSessionId, _u32ReadIndex, _u32ReadPos, _subscribeType, NO_SNAP, false, 60);
	}
	if (!eventV.empty())
    {
    	std::shared_ptr<newAlarmBase> AlarmBase = eventV[0];
		if (AlarmBase->getAlarmType() != ALARMEVENT)
		{
			return false;
		}
		std::shared_ptr<newAlarmEvent> newAlarmEventInfo =  std::dynamic_pointer_cast<newAlarmEvent>(AlarmBase);
		tAlarmInfo = *(newAlarmEventInfo->getEventInfo());
    	return true;
	}
	return false;
}

void* Osd_Twinkle::OSD_Twinkle_Thread(void* pContext)
{   
	DEBUG("\033[1;31;40m<%s>(%d) ___OSD_Twinkle thread_run_cb  \033[0m\n", __func__, __LINE__);
	bool bling = RS_FALSE, bStatus = RS_FALSE;
	Osd_Twinkle *pOsd_Twinkle = (Osd_Twinkle *)pContext;
	ALARM_INFO_S tAlarmInfo{};
	VENC_OSD_ATTR_S stOSDAttr; 
	int enStreamType = 0;
	time_t almStartTime = 0;
	
	prctl(PR_SET_NAME, (unsigned long)"Osd_Twinkle_ThreadRun", 0,0,0);	
	CFG_PARAM_E osd_param_s[1] = {CFG_PARAM_OSD};
	pOsd_Twinkle->osd_ApiUseFlag.MutLock();
	rs_memcpy_s(&stOSDAttr, sizeof(VENC_OSD_ATTR_S), CIntfMedia::Instance()->GetVencOsdCfg(), sizeof(VENC_OSD_ATTR_S));
	stOSDAttr.astVeStreamOsdAttr[0][OSD_CHN_PLATE][enStreamType].bEnable = RS_TRUE;
	CIntfMedia::Instance()->SetVencOsdCfg(stOSDAttr);
	CIntfMedia::Instance()->TakeEffectParam(osd_param_s, 0);
	pOsd_Twinkle->osd_ApiUseFlag.UnMutLock();

	if(pOsd_Twinkle->GetAlarmReadId().empty())
	{
		pOsd_Twinkle->CreateAlarmReadId();
	}
			
	while(!pOsd_Twinkle->_fgexit)
	{
        const IpcSysJsonPara::IOParam_t* pstIOParam = NULL;
		GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);

		do
		{			
			//DEBUG("\033[1;31;40m<%s>(%d) ___fire[%d]__IoAlarm[%d]__  \033[0m\n", __func__, __LINE__, pstIOParam->FlameDetection, pstIOParam->IoAlarmSet);
			if((pstIOParam->FlameDetection == 0) || (pstIOParam->AlarmSetting == 0 ))
			{
				bStatus = RS_FALSE;
				break;
			}

			rs_memset_s(&tAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
			if(!pOsd_Twinkle->GetAlarmInfo(tAlarmInfo))
			{	 
				break;
			}

			if(IO_ALARM_E == tAlarmInfo.AlarmType)
			{
				if(tAlarmInfo.GeneralAlarm.s32Status == ALARM_STOP)
				{
					almStartTime = 0;
					bling = RS_FALSE;
					bStatus = RS_FALSE; 
					pOsd_Twinkle->osd_ApiUseFlag.MutLock();
					rs_memcpy_s(&stOSDAttr, sizeof(VENC_OSD_ATTR_S), CIntfMedia::Instance()->GetVencOsdCfg(), sizeof(VENC_OSD_ATTR_S));
					for(enStreamType = 0; enStreamType != MENC_TYPE_BUTT; enStreamType++)
					{
						stOSDAttr.astVeStreamOsdAttr[0][OSD_CHN_PLATE][enStreamType].bEnable = RS_FALSE;
					}
					CIntfMedia::Instance()->SetVencOsdCfg(stOSDAttr);
					CIntfMedia::Instance()->TakeEffectParam(osd_param_s, 0);
					pOsd_Twinkle->osd_ApiUseFlag.UnMutLock();
				}
				else
				{
					bStatus = RS_TRUE; 
					bling = RS_TRUE;
				}
			}		
		}while(0);

		if(bStatus == RS_TRUE)
		{
		
			if(0 == almStartTime)	almStartTime=time(NULL);
			if((int)(time(NULL)-almStartTime) >= 1)
			{
				pOsd_Twinkle->osd_ApiUseFlag.MutLock();
				rs_memcpy_s(&stOSDAttr, sizeof(VENC_OSD_ATTR_S), CIntfMedia::Instance()->GetVencOsdCfg(), sizeof(VENC_OSD_ATTR_S));
				if(bling)
				{
					for(enStreamType = 0; enStreamType != 5; enStreamType++)
					{
						stOSDAttr.astVeStreamOsdAttr[0][OSD_CHN_PLATE][enStreamType].bEnable = RS_TRUE;
					}
					bling = RS_FALSE;
				}
				else
				{
					for(enStreamType = 0; enStreamType != 5; enStreamType++)
					{
						stOSDAttr.astVeStreamOsdAttr[0][OSD_CHN_PLATE][enStreamType].bEnable = RS_FALSE;
					}
					bling = RS_TRUE;
				}
				
				CIntfMedia::Instance()->SetVencOsdCfg(stOSDAttr);
				CIntfMedia::Instance()->TakeEffectParam(osd_param_s, 0);
				pOsd_Twinkle->osd_ApiUseFlag.UnMutLock();
				almStartTime = 0;
			}
		}
		else
		{
			pOsd_Twinkle->osd_ApiUseFlag.MutLock();
			rs_memcpy_s(&stOSDAttr, sizeof(VENC_OSD_ATTR_S), CIntfMedia::Instance()->GetVencOsdCfg(), sizeof(VENC_OSD_ATTR_S));
			stOSDAttr.astVeStreamOsdAttr[0][OSD_CHN_PLATE][enStreamType].bEnable = RS_FALSE;
			CIntfMedia::Instance()->SetVencOsdCfg(stOSDAttr);
			CIntfMedia::Instance()->TakeEffectParam(osd_param_s, 0);
			pOsd_Twinkle->osd_ApiUseFlag.UnMutLock();
			almStartTime = 0;

		}
		mSleep(50);
	}

	pOsd_Twinkle->ReleaseAlarmReadId();
	DEBUG("Osd_Twinkle_ThreadRun exit!");
	return NULL;
}
#endif
 