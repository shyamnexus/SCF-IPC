#if defined(_SUPPORT_RTMP_)
#include<functional>
#include "rtmp_ipc_av.h"
#include "cmder.h"
#include "RSFrame.h"
#include "mainthread.h"
#include "netinterface.h"
#include "httpapi_session.h"
#include "sensormanage.h"
#include "rsapplyparams.h"
#include "json_param_manage.h"

using namespace std;
Rtmp_push_av::Rtmp_push_av()
{
	m_bRtmpState = 0;
	m_bRtmpTryConnCount = 0;
	m_refreshRtmp = 0;
	m_bRtmpStartType = 0;
	m_stopstream = 0;
}

Rtmp_push_av::~Rtmp_push_av()
{
	stopRtmp();
}

void Rtmp_push_av::openRtmp_cb(int res, int chn)
{
	m_bRtmpState = res;
}


//****************************************************//
// VLC: rtmp://172.18.1.240:1935/live/0_0_0023639CC8E0_
//									chn_stream_url_id
//****************************************************//

int Rtmp_push_av::startRtmp()
{
	bool audioEnable = false;
	m_bRtmpState = rtmp::RTMP_ERR_OK;

	const IpcSysJsonPara::Rtmp_t* stRtmp_t = NULL;
	GetStructPtrM(stRtmp_t, IpcSysJsonPara::Rtmp_t, IpcSysJsonPara::TYPE_NETWORK_RTMP);
	m_bRtmpStartType = stRtmp_t->stream_type;
	if(stRtmp_t->stream_type == 0)
	{
		const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
		GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
		audioEnable = pstMainStream->AudioSwitch;
	}
	else if(stRtmp_t->stream_type == 1)
	{
		const IpcSysJsonPara::SubStreamParam_t* pstSubStream = NULL;
		GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
		audioEnable = pstSubStream->AudioSwitch;
	}

#if (MAX_CHN_NUM > 1)
	int j = 0;
	for (; j < MAX_CHN_NUM; j++)
	{
		if (CHK_BIT(&stRtmp_t->rtmp_channel, j))
			break;
	}	
	rtmp::start_conduct(j, stRtmp_t->stream_type, stRtmp_t->server_address, audioEnable, std::bind(&Rtmp_push_av::openRtmp_cb,this,std::placeholders::_1,0), CACERT_PATH);
#else
	rtmp::start_conduct(0, stRtmp_t->stream_type, stRtmp_t->server_address, audioEnable, std::bind(&Rtmp_push_av::openRtmp_cb,this,std::placeholders::_1,0), CACERT_PATH);
#endif
	return 0;
}


int Rtmp_push_av::stopRtmp()
{
	if(m_bRtmpState)
	{
#if (MAX_CHN_NUM > 1)		
		rtmp::stop_conduct(m_stopstream, m_bRtmpStartType);
#else
		rtmp::stop_conduct(0, m_bRtmpStartType);
#endif	
		
		m_bRtmpState = 0;
	}
	
	return 0;
}

void Rtmp_push_av::reStartRtmp()
{
	stopRtmp();
	startRtmp();
}

void Rtmp_push_av::RtmpControl()
{
	MainThread *pCMainthread = MainThread::Instance();

	const IpcSysJsonPara::Rtmp_t* stRtmp_t = NULL;
	GetStructPtrM(stRtmp_t, IpcSysJsonPara::Rtmp_t, IpcSysJsonPara::TYPE_NETWORK_RTMP);
	int rtmp_chn = 0;
#if (MAX_CHN_NUM > 1)	
	for (; rtmp_chn < MAX_CHN_NUM; rtmp_chn++)
	{
		if (CHK_BIT(&stRtmp_t->rtmp_channel, rtmp_chn))
			break;
	}	
#endif

	if(m_refreshRtmp == 1)
	{		
		stopRtmp();
		m_bRtmpState = 0;
		m_bRtmpTryConnCount= 0;
		m_refreshRtmp = 0;	
	}

	if (m_bRtmpState == rtmp::RTMP_ERR_REACH_SERVER) 
	{
		if (m_bRtmpTryConnCount < 20)
		{
			m_bRtmpTryConnCount++;
		}
		else
		{
			return;
		}
	}
	
	if (m_bRtmpState != rtmp::RTMP_ERR_OK && m_bRtmpState !=rtmp::RTMP_ERR_AUDIOAND_VIDEO_TYPE && m_bRtmpState !=rtmp::RTMP_ERR_URL)
	{
		if (stRtmp_t->rtmp_switch == RS_TRUE)
		{
			if ( stRtmp_t->stream_type == 0)
			{
				IpcSysJsonPara::MainStreamParam_t Smainstream[MAX_CHN_NUM],SmainstreamBp[MAX_CHN_NUM];
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream);
				rs_memcpy_s(SmainstreamBp,sizeof(Smainstream),Smainstream,sizeof(Smainstream)); 		

				if(Smainstream[rtmp_chn].VideoType != VT_H264 && Smainstream[rtmp_chn].VideoType != VT_H264_PLUS)
				{
					Smainstream[rtmp_chn].VideoType = VT_H264;
					Smainstream[rtmp_chn].UseVideoTypePlus = 0;
					#ifdef _SDK_NT98525_
					if(Smainstream[rtmp_chn].Resolution == RES_WQHD_5M)
					{
						std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(rtmp_chn, MENC_TYPE_BIGSTREAM);
						Smainstream[rtmp_chn].Resolution = vResList[vResList.size() - 2];
					}
					#endif
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream, false);
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, SmainstreamBp, Smainstream);

					std::vector<std::string> vesubsUrl;
					auto iter_supApi =  ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(mini_http::AST_MainStreamConfig);
					if(iter_supApi !=  ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
					{
						std::string subsUrl = iter_supApi->second + "Get";
						vesubsUrl.push_back(subsUrl);
					}
					ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);
				}		
			}
			else if (stRtmp_t->stream_type == 1)
			{
				IpcSysJsonPara::SubStreamParam_t Ssubstream[MAX_CHN_NUM],SsubstreamBp[MAX_CHN_NUM];
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, Ssubstream);
				rs_memcpy_s(SsubstreamBp,sizeof(Ssubstream),Ssubstream,sizeof(Ssubstream));
				if(Ssubstream[rtmp_chn].VideoType != VT_H264 && Ssubstream[rtmp_chn].VideoType != VT_H264_PLUS)
				{
					Ssubstream[rtmp_chn].VideoType = VT_H264;
					Ssubstream[rtmp_chn].UseVideoTypePlus = 0;
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, Ssubstream, false);
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, SsubstreamBp, Ssubstream);

					std::vector<std::string> vesubsUrl;
					auto iter_supApi =  ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(mini_http::AST_SubStreamConfig);
					if(iter_supApi !=  ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
					{
						std::string subsUrl = iter_supApi->second + "Get";
						vesubsUrl.push_back(subsUrl);
					}
					ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);
				}
			}		
			startRtmp();
		}
	}

}

#endif


