#if 0
#include "intf_page_adapter.h"
#include "mainthread.h"
#include "hddmanage.h"
#include "recordthread.h"
#include "netinterface.h"
#include "intf_preview.h"
#include "rsstringlist.h"
#include "huili.h"
#include "sensor_list.h"
#include "systimemanage.h"
#include "filemanage.h"
#include "log.h"
#include "recordmanage.h"
#include "lightsiren_manager.h"
#include "speakermanage.h"
#ifdef _SUPPORT_UPNP_
	#include "intf_upnp.h"
#endif
#include "rsapplyparams.h"

#ifdef _SUPPORT_NETHDD_
	#include "nasmanage.h"
#endif
#if defined(_SUPPORT_INT_V3_)
#include "aidbengine.h"
#include "int_analyse.h"
#endif
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudcontroller.h"
#endif
#if defined(__PLATFORM_AX620__)
#include "cmder.h"
#endif
#include "rsapplyparams.h"

namespace intf_buff
{
    enum HandleRet_E
    {
        H_SUCCESS = 1,
        H_FAILED = 0
    };

    typedef struct
    {
        boost::shared_ptr<void> vid;
        AiTools::SDocument jv;
        int result;
        string msgtype;
        boost::function<void(bool)> WriteRespcb;
    }NetMsgRespond_S;	
    
    typedef ho::mutex respond_mutex;
    typedef ho::lock_guard respond_lock;

    std::list<NetMsgRespond_S> m_ltNetRespond;
    respond_mutex m_stRespondLock;

#ifdef USE_IOSERVICE_POOL
	IpaTimer m_ipatimer;
#else
	typedef ho::net_service2<NetMsgRespond_S> respond_worker;
	struct adapter_pthread;
	typedef ho::net_service2<adapter_pthread> async_worker;
#endif

    void respond(bool yes)
    {
        DEBUG("send msg to remote client result:%d \n", yes);
    }

    static void respondResult(bool yes, int *v)
    {
        *v = yes;
        DEBUG("send msg to remote client result:%d \n", yes);
    }

	static void printJson(const hl::json::Value&in)
	{
		rapidjson::StringBuffer buffer;
		rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
		in.Accept(writer);
		//std::cout << Printformat(buffer.GetString()) << std::endl;
		std::cout << "\e[1;31m" << buffer.GetString() << "\e[0m" << std::endl;
	}
	
#if 0
	void writeJsonToFile(const hl::json::Value&in)
	{
		rapidjson::StringBuffer buffer;
		rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
		in.Accept(writer);

		FILE *fp = NULL;
		fp = fopen("/mnt/json.txt", "a+");
		if(fp == NULL)
		{
			DEBUG("file open fail\n");
			return ;
		}

		fwrite(buffer.GetString(), 1, buffer.GetLength(), fp);
		DEBUG("------- DateLong = %d\n",buffer.GetLength());

		fclose(fp);

	}
#endif

     
    RSMap<uint32_t, NormalJasonSession *> NormalJasonSession::m_mpSession;
    hl::mutex NormalJasonSession::m_mtSessionCtrl;

    void NormalJasonSession::initJasonSession()
    {
        std::map<std::string, int> mptmpVal;
        
        mptmpVal.insert(std::make_pair("PIC_getPicture", OT_DownloadPic));
        //mptmpVal.insert(std::make_pair("getFtpUpgradeInfo", OT_FtpUpgradeInfo));
        
	#if defined(_SUPPORT_INT_V3_) && defined(__PLATFORM_MTK_SSC339G__)
        mptmpVal.insert(std::make_pair("AI_getImagesFeature", OT_IntImageFeature));
	#endif
		
        for (std::map<std::string, int>::iterator cltmpIter = mptmpVal.begin(); cltmpIter!=mptmpVal.end(); cltmpIter++)
        {
            netMsgHandlerCbFunc_t ftmpLinkFunc = std::bind(NormalJasonSession::sessionNotify, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, cltmpIter->second);
            MainThread::Instance()->GetMediaServer()->RegisterNewDataLinkHandler(cltmpIter->first.c_str(), ftmpLinkFunc);
            netMsgCloseCbFunc_t ftmpLinkCloseFunc = std::bind(NormalJasonSession::replySendFinished, std::placeholders::_1, 0);
            MainThread::Instance()->GetMediaServer()->RegisterNewDataLinkClose(cltmpIter->first.c_str(), ftmpLinkCloseFunc);
        }
    }

    void NormalJasonSession::sessionNotify(boost::shared_ptr<void> spMsg, const hl::json::Value &jvDat, const char *, int iType)
    {
        msgmustinfo_s *psttmpMsg = (msgmustinfo_s *)spMsg.get();
        
        if (NULL == psttmpMsg)
        {
        	return;
		}
		
        DEBUG("[%s-%d] type=%d\n", __FUNCTION__, __LINE__, iType);
        DEBUG("[%s-%d] seq=%d uid=%d msgType=%s\n", __FUNCTION__, __LINE__, psttmpMsg->seq, psttmpMsg->uid, psttmpMsg->msgType.c_str());

        uint32_t u32tmpSid = psttmpMsg->uid;
        NormalJasonSession *pcltmpSession = createSession(u32tmpSid);
        SessionReqInfo_S *psttmpReq = new SessionReqInfo_S;
        psttmpReq->spMsg = spMsg;
        psttmpReq->clDom.CopyFrom(jvDat, psttmpReq->clDom.GetAllocator());
        psttmpReq->iType = iType;
        pcltmpSession->addTask(psttmpReq);
    }

    void NormalJasonSession::replySendFinished(uint32_t u32Sid, uint32_t u32Flag)
    {
        NormalJasonSession *pcltmpSession = getSession(u32Sid);
        
        if (!pcltmpSession)
        {
        	return;
		}
		
        pthread_mutex_lock(&pcltmpSession->m_mtReplyCtrl);
        
        if (0 == u32Flag)
        {
            DEBUG("[%s-%d] Exit session\n", __FUNCTION__, __LINE__);
            pcltmpSession->m_bEixtSession = true;
        }
        
        pthread_cond_signal(&pcltmpSession->m_cdReplyFinished);
        pthread_mutex_unlock(&pcltmpSession->m_mtReplyCtrl);

        if (0 == u32Flag)
        {
            closeSession(u32Sid);
		}
    }

    NormalJasonSession *NormalJasonSession::createSession(uint32_t u32Sid)
    {
        hl::mutex::scoped_lock mttmpLock(m_mtSessionCtrl);
        NormalJasonSession *pcltmpSession = m_mpSession.value(u32Sid, NULL);
        
        if (pcltmpSession)
        {
            return pcltmpSession;
		}
		
        pcltmpSession = new NormalJasonSession(u32Sid);
        m_mpSession.insert(u32Sid, pcltmpSession);
        DEBUG("[%s-%d] Create new session, size=%d\n", __FUNCTION__, __LINE__, m_mpSession.size());
        return pcltmpSession;
    }

    void NormalJasonSession::closeSession(uint32_t u32Sid)
    {
        hl::mutex::scoped_lock mttmpLock(m_mtSessionCtrl);
        NormalJasonSession *pcltmpSession = m_mpSession.take(u32Sid);
        
        if (pcltmpSession)
        {
            delete pcltmpSession;
        }

        DEBUG("[%s-%d] Remove session, size=%d\n", __FUNCTION__, __LINE__, m_mpSession.size());
    }

    NormalJasonSession *NormalJasonSession::getSession(uint32_t u32Sid)
    {
        hl::mutex::scoped_lock mttmpLock(m_mtSessionCtrl);
        NormalJasonSession *pcltmpSession = m_mpSession.value(u32Sid, NULL);
        return pcltmpSession;
    }

    NormalJasonSession::NormalJasonSession(uint32_t u32Sid)
        : m_u32Sid(u32Sid), m_bEixtSession(false)
    {
        pthread_mutex_init(&m_mtReplyCtrl, NULL);
        pthread_cond_init(&m_cdReplyFinished, NULL);
    }

	NormalJasonSession::~NormalJasonSession()
	{
	}

    AiTools::SDocument NormalJasonSession::createDocument(hl::json::Value &jvDat)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        
        if (!jvDat.IsObject())
        {
        	return spcltmpDom;
		}
		
        if (jvDat.HasMember("MsgId"))
        {
        	spcltmpDom->AddMember("MsgId", jvDat["MsgId"], spcltmpDom->GetAllocator());
		}
		
        return spcltmpDom;
    }

    int NormalJasonSession::processTask(TaskQueue::Task *pstTask)
    {
        pthread_mutex_lock(&m_mtReplyCtrl);
        
        if (m_bEixtSession)
        {
            pthread_mutex_unlock(&m_mtReplyCtrl);
            return true;
        }
        
        pthread_mutex_unlock(&m_mtReplyCtrl);

        AiTools::SDocument spcltmpDom;
        SessionReqInfo_S *psttmpReq = static_cast<SessionReqInfo_S *>(pstTask);
        
        switch (psttmpReq->iType)
        {
            case OT_DownloadPic:
                spcltmpDom = searchPictureForNet(psttmpReq->clDom);
                break;
            case OT_IntImageFeature:
	            #if defined(_SUPPORT_INT_V3_) && (defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__))
	                spcltmpDom = getImagesFeature(psttmpReq->clDom);
				#endif
                break;
			case OT_UserSoundRecord:
				break;
            default:
                break;
        }

        pthread_mutex_lock(&m_mtReplyCtrl);
        
        if (m_bEixtSession)
        {
            pthread_mutex_unlock(&m_mtReplyCtrl);
            return true;
        }

        int itmpRet = MainThread::Instance()->GetMediaServer()->NewLinkWriteNotify(psttmpReq->spMsg, *spcltmpDom, std::bind(NormalJasonSession::replySendFinished, std::placeholders::_1, std::placeholders::_2));
        DEBUG("[%s-%d] Reply Result:%d\n", __FUNCTION__, __LINE__, itmpRet);
        pthread_cond_wait(&m_cdReplyFinished, &m_mtReplyCtrl);
        pthread_mutex_unlock(&m_mtReplyCtrl);
        return true;
    }

    AiTools::SDocument NormalJasonSession::searchPictureForNet(hl::json::Value &jvDat)
    {
		enum __record_type_e_
		{
			RTE_ALL = 0,
			RTE_NORMAL,
			RTE_ALARM,
			RTE_MOTION,
			RTE_IO,
			RTE_PEA = 5,
			RTE_PEALINE,
			RTE_AVD,
			RTE_OSC,
			RTE_INTELLIGENT,
			RTE_SENSOR = 10,
			RTE_PEAAREA,
			RTE_OCC,
			RTE_NETBREAK,
			RTE_HD,
			RTE_FD = 15,
			RTE_PCC,
			RTE_MOTIONANDIO,
			RTE_PIR,
			RTE_ALARMASSEMBLE,
			RTE_SOUND = 20,
			RTE_MANUAL,
		};

        AiTools::SDocument spcltmpDom(createDocument(jvDat));
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

        RS_BOOL btmpHasHdd = RS_FALSE;

		if(NULL == CFileManage::Instance())
		{
			DEBUG("m_pFileManager error!\n");
			spcltmpDom->AddMember("Result", 1, cltmpAltor);
			return spcltmpDom;
		}

        unsigned int u32CurHddState[MAX_REC_HDD_NUM]{};
        CHddManage::Instance()->GetHddState((HDD_STATE_E *)u32CurHddState);

        for (int i = 0; i < MAX_REC_HDD_NUM; i++)
        {
            if ((HDDS_OK == u32CurHddState[i]) || (HDDS_FULL == u32CurHddState[i]) ||
                (HDDS_RDONLY == u32CurHddState[i]))
            {
                btmpHasHdd = RS_TRUE;
                break;
            }
        }

        if (btmpHasHdd == RS_FALSE)
        {
            spcltmpDom->AddMember("Result", 1, cltmpAltor);
            return spcltmpDom;
        }

        FSM_SEARCH_TYPE_S sttmpSearchType;
        rs_memset_s(&sttmpSearchType, sizeof(sttmpSearchType), 0, sizeof(sttmpSearchType));

        if (jvDat.HasMember("Channel"))
        {
            const hl::json::Value &jvtmpVal = jvDat["Channel"];
            
            if (jvtmpVal.IsArray())
            {
                for (RS_U32 i = 0; i < jvtmpVal.Size(); i++)
                {
                    RS_S32 itmpChn = jvtmpVal[i].GetInt();
                    
                    if (itmpChn < MAX_CHN_NUM)
                    {
                    	SET_BIT_UNINT(&sttmpSearchType.u32Channel, itmpChn);
					}
                }
            }
        }

		sttmpSearchType.u32RecordType = 0;
        RS_S32 itmpSearchType = AiTools::toUInt64(jvDat, "TypeBits", 0);

        for (RS_S32 i = 0; i < 32; i++)
		{
		    if (0 != (itmpSearchType & (static_cast<U32>(1) << i)))
			{
			    switch(i)
				{
					case RTE_NORMAL:
						sttmpSearchType.u32RecordType |= PIC_NORMAL;
						break;
					case RTE_MOTION:
						sttmpSearchType.u32RecordType |= PIC_MDALARM;
						break;
					case RTE_IO:
						sttmpSearchType.u32RecordType |= PIC_IOALARM;
						break;
					case RTE_PIR:
						sttmpSearchType.u32RecordType |= PIC_PIRALARM;
						break;
					case RTE_SOUND:
						sttmpSearchType.u32RecordType |= PIC_SOUND_ALARM;
						break;
					case RTE_MANUAL:
						sttmpSearchType.u32RecordType |= PIC_MANUAL;
						break;
					default:
						break;
			    }
			}
		}

	#ifdef _UI_5_0_
		sttmpSearchType.stStart =  AiTools::toRsTime(jvDat, "StartTime");
		sttmpSearchType.stEnd =  AiTools::toRsTime(jvDat, "EndTime");
	#else
        AiTools::time_tToRsTime(AiTools::toUInt64(jvDat, "StartTime", 0), sttmpSearchType.stStart);
        AiTools::time_tToRsTime(AiTools::toUInt64(jvDat, "EndTime", 0), sttmpSearchType.stEnd);
	#endif

        RS_S32 itmpShFd = CFileManage::Instance()->FSM_StartTimeSearch(&sttmpSearchType, RFS_DATA_TYPE_PIC);
        
        if(itmpShFd < 0)
        {
        	DEBUG("FSM_StartTimeSearch failed.");
            spcltmpDom->AddMember("Result", 1, cltmpAltor);
            return spcltmpDom;
        }

        pic_output_info_t sttmpPicInfo;
        rs_memset_s(&sttmpPicInfo, sizeof(sttmpPicInfo), 0, sizeof(sttmpPicInfo));
        
        if (RS_FAILURE == CFileManage::Instance()->FSM_GetTimeSearchEvent(itmpShFd, 0, &sttmpPicInfo, RFS_DATA_TYPE_PIC))
        {
        	DEBUG("FSM_GetTimeSearchEvent failed.");
            spcltmpDom->AddMember("Result", 1, cltmpAltor);
            CFileManage::Instance()->FSM_StopRecSearch(itmpShFd);
            return spcltmpDom;
        }

        RS_S32 s32tmpRdFd = rfs_read_start(0);
        
        if (s32tmpRdFd < 0)
        {
        	DEBUG("rfs_read_start failed.");
            spcltmpDom->AddMember("Result", 1, cltmpAltor);
            return spcltmpDom;
        }

        hl::json::Value cltmpVal1(hl::json::kArrayType);
        RS_S32 itmpPicStIndex = AiTools::toUInt64(jvDat, "PicStartIndex", 0);
        RS_S32 itmpPicEdIndex = AiTools::toUInt64(jvDat, "PicEndIndex", 0);
        RS_S32 itmpPicWidth = AiTools::toUInt64(jvDat, "PicWidth", 0);
        RS_S32 itmpPicHeight = AiTools::toUInt64(jvDat, "PicHeight", 0);
        RS_S32 itmpSort = AiTools::toUInt64(jvDat, "PicSort", 0);
        RS_U8 *pucDataBuf = (RS_U8 *)memalign(512, PICTURE_WRITE_BUFFER);
        SGVector<RS_S8> vttmpDataBuf(PICTURE_WRITE_BUFFER, 0);

        for (RS_S32 i = itmpPicStIndex; i < sttmpPicInfo.pic_nums && i < itmpPicEdIndex; i++)
        {
            RS_S32 s32tmpOffset;
            RS_S32 itmpIndex = i;
            
            if (itmpSort)
            {
                itmpIndex = sttmpPicInfo.pic_nums - 1 - i;
            }

            output_pic_t &sttmpOutPicInfo = sttmpPicInfo.pic_buf[itmpIndex];
            
            if (rfs_read_pic_for_backup(s32tmpRdFd, &sttmpOutPicInfo, pucDataBuf, PICTURE_WRITE_BUFFER, &s32tmpOffset) <= 0)
            {
                continue;
            }

            RSFrameHead *psttmpFrameHead = (RSFrameHead *)(pucDataBuf + s32tmpOffset);
            RS_U8 *puctmpFrameData = pucDataBuf + s32tmpOffset + sizeof(RSFrameHead);
            
            if (RSFrameTag != psttmpFrameHead->FrameTag)
            {
                continue;
            }

            RS_S32 itmpPicBytes = 0;
            RS_S8 *pctmpPicBuf = vttmpDataBuf.data();
            
            if (0 != itmpPicWidth && 0 != itmpPicHeight)
            {
            	#if 0
            	 
                if (!ScaleImage(psttmpFrameHead, puctmpFrameData, itmpPicWidth,
                                itmpPicHeight, pctmpPicBuf, itmpPicBytes))
				#endif
				SHOW_NOT_IMPLE_FUNC;
                continue;
            }
            else
            {
                rs_memcpy_s(pctmpPicBuf, psttmpFrameHead->FrameSize, puctmpFrameData, psttmpFrameHead->FrameSize);
                itmpPicBytes = psttmpFrameHead->FrameSize;
            }

            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("Channel", sttmpOutPicInfo.chn, cltmpAltor);

            {
                hl::json::Value cltmpVal3(hl::json::kArrayType);
                cltmpVal3.PushBack(sttmpOutPicInfo.time.year, cltmpAltor);
                cltmpVal3.PushBack(sttmpOutPicInfo.time.month, cltmpAltor);
                cltmpVal3.PushBack(sttmpOutPicInfo.time.day, cltmpAltor);
                cltmpVal3.PushBack(sttmpOutPicInfo.time.hour, cltmpAltor);
                cltmpVal3.PushBack(sttmpOutPicInfo.time.minute, cltmpAltor);
                cltmpVal3.PushBack(sttmpOutPicInfo.time.second, cltmpAltor);
                cltmpVal2.AddMember("Time", cltmpVal3, cltmpAltor);
            }

            {
                SharedCArray vttmpImgEnc = AiTools::base64Encode(pctmpPicBuf, itmpPicBytes);
                spcltmpDom->addMember(cltmpVal2, "Image", vttmpImgEnc);
            }

            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }

        rfs_read_stop(s32tmpRdFd);
        CFileManage::Instance()->FSM_StopRecSearch(itmpShFd);
        free(pucDataBuf);

        spcltmpDom->AddMember("Result", 0, cltmpAltor);
        spcltmpDom->AddMember("Picture", cltmpVal1, cltmpAltor);
        spcltmpDom->AddMember("Count", sttmpPicInfo.pic_nums, cltmpAltor);

        return spcltmpDom;
    }

    /////////////////////////////////////////////////////////////////////////
    /////////////////////////////////////////////////////////////////////////
     
    NormalJason::NormalJason()
    {
    }

    NormalJason::~NormalJason()
    {
    }

    void NormalJason::initJason()
    {
        std::map<std::string, netMsgHandlerCbFunc_t> mptmpHandlerCbFunc;

        if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
        {
        	mptmpHandlerCbFunc.insert(std::make_pair("defaultImageControlInfo", defaultImageControlInfoHandle));
			mptmpHandlerCbFunc.insert(std::make_pair("getImageControlInfo", getImageControlInfoHandle));
       		mptmpHandlerCbFunc.insert(std::make_pair("setImageControlInfo", setImageControlInfoHandle));
        }
        
        mptmpHandlerCbFunc.insert(std::make_pair("getParamIntInfo", getParamIntInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getMotionInfo", getMotionInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setMotionInfo", setMotionInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getPirInfo", getPirInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setPirInfo", setPirInfoHandle));
        
		#if 0
        mptmpHandlerCbFunc.insert(std::make_pair("getAbnormalInfo", getAbnormalInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setAbnormalInfo", setAbnormalInfoHandle));
		#endif
		
        mptmpHandlerCbFunc.insert(std::make_pair("getAlarmoutInfo", getIoOutputStatusHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getIoInfo", getIoInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setIoInfo", setIoInfoHandle));
		
	#if defined(_SUPPORT_NETWORK_P2PPUSH_) && defined(_SUPPORT_RSPUSH_)
		mptmpHandlerCbFunc.insert(std::make_pair("getPushStatusInfo",getPushStatusInfo));
		mptmpHandlerCbFunc.insert(std::make_pair("setPushStatusInfo",setPushStatusInfo));
	#endif

#ifdef _SUPPORT_INT_V3_
        mptmpHandlerCbFunc.insert(std::make_pair("getPerimeterLineInfo", getPerimeterLineInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setPerimeterLineInfo", setPerimeterLineInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getPerimeterZoneInfo", getPerimeterZoneInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setPerimeterZoneInfo", setPerimeterZoneInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getGoodsLostLegacyInfo", getGoodsLostLegacyInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setGoodsLostLegacyInfo", setGoodsLostLegacyInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getPedestrianInfo", getPedestrianInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setPedestrianInfo", setPedestrianInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getFaceInfo", getFaceInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setFaceInfo", setFaceInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getCrossCountInfo", getCrossCountInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setCrossCountInfo", setCrossCountInfoHandle));
    #if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
        mptmpHandlerCbFunc.insert(std::make_pair("getCrowdAreaInfo", getCrowdAreaInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setCrowdAreaInfo", setCrowdAreaInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getCrowdQueInfo", getCrowdQueInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setCrowdQueInfo", setCrowdQueInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getLicensePlateInfo", getLicensePlateInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setLicensePlateInfo", setLicensePlateInfoHandle));
    
    #endif
        mptmpHandlerCbFunc.insert(std::make_pair("cleanIntelligentAnalysisData", cleanIntelligentAnalysisDataHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getHeatMapInfo", getHeatMapInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setHeatMapInfo", setHeatMapInfoHandle));
#endif
		
        mptmpHandlerCbFunc.insert(std::make_pair("getSoundInfo", getSoundInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setSoundInfo", setSoundInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("getAudioCtrlInfo", getAudioCtrlInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setAudioCtrlInfo", setAudioCtrlInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getODInfo", getODInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setODInfo", setODInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("getFtpInfo", getFtpInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setFtpInfo", setFtpInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("getFtpUpgradeInfo", getFtpUpgradeInfoHandle));
		
        mptmpHandlerCbFunc.insert(std::make_pair("defaultScheduleInfo", defaultScheduleInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("getScheduleInfo", getScheduleInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setScheduleInfo", setScheduleInfoHandle));
        
    #ifdef _SUPPORT_AUDIODETECTION_
    	mptmpHandlerCbFunc.insert(std::make_pair("getRSDInfo", getRSDInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setRSDInfo", setRSDInfoHandle));
    #endif
	
	#if defined(_SUPPORT_INT_V3_) && (defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__))
		mptmpHandlerCbFunc.insert(std::make_pair("AI_getImagesFeature", getImagesFeature));
	#endif
		
		mptmpHandlerCbFunc.insert(std::make_pair("getHddInfo", getHddInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setHddInfo", setHddInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("HDD_TestNetHdd", testHddInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("HDD_FormatHdd", formatHddHandle));
		
	#ifdef _SUPPORT_DDNS_
		mptmpHandlerCbFunc.insert(std::make_pair("getDdnsInfo", getDdnsInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setDdnsInfo", setDdnsInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("DDNS_TestInfo", DDNSTestInfoHandle));
	#endif
		
		mptmpHandlerCbFunc.insert(std::make_pair("getMulticastInfo", getMulticastInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setMulticastInfo", setMulticastInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("getOnvif", getOnvifHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setOnvif", setOnvifHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("getStreamInfo", getStreamInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setStreamInfo", setStreamInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("getpirSchedule", getpirScheduleInfoHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setpirSchedule", setpirScheduleInfoHandle));
		
		mptmpHandlerCbFunc.insert(std::make_pair("getBasicInfo", getBasicInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setBasicInfo", setBasicInfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getVideoControl", getVideoControlHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setVideoControl", setVideoControlHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getEventInfo", getEventInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setEventInfo", setEventInfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getRECInfo", getRECInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setRECInfo", setRECInfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getMotionZone", getMotionZoneHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setMotionZone", setMotionZoneHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("LOG_getlogInfo", getlogInfoHandle));

	#ifdef _SUPPORT_NETWORK_WIFI_
		mptmpHandlerCbFunc.insert(std::make_pair("getWifiList", getWifiListHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setWifiInfo", setWifiInfoHandle));
	#endif

		mptmpHandlerCbFunc.insert(std::make_pair("getNetworkConfig", getNetworkGeneralInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setNetworkConfig", setNetworkGeneralInfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getGB28181ConfigInfo", getNetworkGB28181InfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setGB28181ConfigInfo", setNetworkGB28181InfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getMofangConfigInfo", getNetworkMofangInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setMofangConfigInfo", setNetworkMofangInfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getLiveConfig", getLiveConfigInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setLiveConfig", setLiveConfigInfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getFunctionConfig", getFunctionInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setFunctionConfig", setFunctionInfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getDeterrenceZone", getDeterrenceZoneHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setDeterrenceZone", setDeterrenceZoneHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("PresetName", PresetNameHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setPrivacyMode", setPrivacyModeHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setTraceMode", setTraceModeHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getCameraBaseInfo", getCameraBaseInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setCameraBaseInfo", setCameraBaseInfoHandle));
		
		mptmpHandlerCbFunc.insert(std::make_pair("getAlarmAudio", getAlarmAudioHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setAlarmAudio", setAlarmAudioHandle));
		
		mptmpHandlerCbFunc.insert(std::make_pair("VoicePrompts", setVoicePromptsHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("SetIoAlarmStateChg", SetIoAlarmStateChgHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setANRInfo", setANRInfoHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("getANRTimeInfo", getANRTimeInfoHandle));

		mptmpHandlerCbFunc.insert(std::make_pair("getPushSubscribe", getPushSubscribeHandle));
        mptmpHandlerCbFunc.insert(std::make_pair("setPushSubscribe", setPushSubscribeHandle));

	#ifdef _SUPPORT_NETWORK_IEEE8021X_
		mptmpHandlerCbFunc.insert(std::make_pair("getIeee8021x",getIeee8021xHandle));
		mptmpHandlerCbFunc.insert(std::make_pair("setIeee8021x",setIeee8021xHandle));
	#endif	
		
        for (std::map<std::string, netMsgHandlerCbFunc_t>::iterator cltmpIter = mptmpHandlerCbFunc.begin();
                cltmpIter!=mptmpHandlerCbFunc.end(); cltmpIter++)
        {
            MainThread::Instance()->GetMediaServer()->RegisterNetMsgHandler(cltmpIter->first.c_str(), cltmpIter->second);
		}
    }

    int NormalJason::cloudVideoCnt(int iChn)
    {
    	return 0;
    }
	
    void NormalJason::getParamIntInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        hl::json::Value cltmpVal1(hl::json::kArrayType);
		//const IpcSysJsonPara::PerimeterLineParam_t* pstPELPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PerimeterLineParam_t>(IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
		const IpcSysJsonPara::PerimeterLineParam_t* pstPELPara = NULL;
		GetStructPtrM(pstPELPara, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
		//const IpcSysJsonPara::PerimeterParam_t* pstPEAPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PerimeterParam_t>(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
		const IpcSysJsonPara::PerimeterParam_t* pstPEAPara = NULL;
		GetStructPtrM(pstPEAPara, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
		//const IpcSysJsonPara::OscParam_t* pstOSCPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OscParam_t>(IpcSysJsonPara::TYPE_ALARM_OSC);
		const IpcSysJsonPara::OscParam_t* pstOSCPara = NULL;
		GetStructPtrM(pstOSCPara, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);
		//const IpcSysJsonPara::PDFDCCParam_t* pstPDPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_PD);
		const IpcSysJsonPara::PDFDCCParam_t* pstPDPara = NULL;
		GetStructPtrM(pstPDPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
		//const IpcSysJsonPara::PDFDCCParam_t* pstFDPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_FD);
		const IpcSysJsonPara::PDFDCCParam_t* pstFDPara = NULL;
		GetStructPtrM(pstFDPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
		//const IpcSysJsonPara::PDFDCCParam_t* pstCCPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_CC);
		const IpcSysJsonPara::PDFDCCParam_t* pstCCPara = NULL;
		GetStructPtrM(pstCCPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("Channel", i, cltmpAltor);

            RS_S32 itmpSwitch = 0;
			itmpSwitch += pstPELPara->ChnSwitch ? 1 << 0 : 0;//INT_PID;
			itmpSwitch += pstPEAPara->ChnSwitch ? 1 << 1 : 0;//INT_LCD;
			itmpSwitch += pstOSCPara->ChnSwitch ? 1 << 2 : 0;//INT_SOD;
			itmpSwitch += pstPDPara->ChnSwitch  ? 1 << 3 : 0;//INT_PD;
			itmpSwitch += pstFDPara->ChnSwitch  ? 1 << 4 : 0;//INT_FD;
			itmpSwitch += pstCCPara->ChnSwitch  ? 1 << 5 : 0;//INT_CC;
            cltmpVal2.AddMember("FunSwitchDisplay", itmpSwitch, cltmpAltor);

            RS_S32 itmpCldVideoCnt = cloudVideoCnt(i);
            cltmpVal2.AddMember("CloudVideoIsUsed", itmpCldVideoCnt, cltmpAltor);
            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }

        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getParamIntInfo", NULL};
        m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::getMotionInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        hl::json::Value cltmpVal1(hl::json::kArrayType);

    	//const IpcSysJsonPara::MotionParam_t* pstMotion = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionParam_t>(IpcSysJsonPara::TYPE_ALARM_MOTION);
		const IpcSysJsonPara::MotionParam_t* pstMotion = NULL;
		GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
	        hl::json::Value cltmpVal2(hl::json::kObjectType);
	        cltmpVal2.AddMember("Channel", i, cltmpAltor);

	        cltmpVal2.AddMember("ChnSwitch", pstMotion->MotionSwitch, cltmpAltor);
	        cltmpVal2.AddMember("Sensitivity", pstMotion->Sensitivity, cltmpAltor);
	        cltmpVal2.AddMember("AlarmOutTime", pstMotion->AlarmOutTime, cltmpAltor);
	        cltmpVal2.AddMember("RecordDelayTime", pstMotion->RecordDelayTime, cltmpAltor);
	        cltmpVal2.AddMember("SendEmail", pstMotion->EmailLink, cltmpAltor);
	        cltmpVal2.AddMember("Record", pstMotion->RecordSwitch, cltmpAltor);
	        cltmpVal2.AddMember("FtpLink", pstMotion->FtpUploadSwitch, cltmpAltor);

			cltmpVal2.AddMember("PushSwitch", pstMotion->PushSwitch, cltmpAltor);
			cltmpVal2.AddMember("LightLinkage", pstMotion->LightLinkage, cltmpAltor);
			#if 1	// ipc use "CloudNotify" instead of "CloudPicUpload"
			cltmpVal2.AddMember("CloudNotify", pstMotion->CloudSwitch, cltmpAltor);
			cltmpVal2.AddMember("CloudPicUpload", 0, cltmpAltor);
			#else
			cltmpVal2.AddMember("CloudPicUpload", pstMotion->CloudSwitch, cltmpAltor);
			#endif
			cltmpVal2.AddMember("CloudVideoUpload", 0, cltmpAltor);
			#if 0
			cltmpVal2.AddMember("SMDswitch", pstMotion->SMDswitch, cltmpAltor);
            #endif
			if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
			{
				cltmpVal2.AddMember("MbRow", MOTION_VBLOCK / 2, cltmpAltor);
				cltmpVal2.AddMember("MbCol", MOTION_HBLOCK / 2, cltmpAltor);

			}
			else
			{
				cltmpVal2.AddMember("MbRow", MOTION_VBLOCK, cltmpAltor);
				cltmpVal2.AddMember("MbCol", MOTION_HBLOCK, cltmpAltor);
			}

			{
				#if 0	// ipc use "AlarmOut" instead of "AlarmOutManager"
				hl::json::Value cltmpVal3(hl::json::kArrayType);
				for (RS_S32 j = 0; j < 3; j++)
					cltmpVal3.PushBack(pstMotion->AlarmOutManager[j],cltmpAltor);

				cltmpVal2.AddMember("AlarmOutManager", cltmpVal3, cltmpAltor);
				#else
				cltmpVal2.AddMember("AlarmOut", pstMotion->AlarmOutManager, cltmpAltor);
				cltmpVal2.AddMember("AlarmOutManager", 0, cltmpAltor);
				#endif
			}

			{
				hl::json::Value cltmpVal3(hl::json::kArrayType);
				for (RS_U32 j = 0; j < sizeof(pstMotion->RegionSetting); j++)
					cltmpVal3.PushBack(pstMotion->RegionSetting[j], cltmpAltor);
				cltmpVal2.AddMember("BlockRegion", cltmpVal3, cltmpAltor);
			}

			{
				hl::json::Value cltmpVal3(hl::json::kObjectType);
				cltmpVal3.AddMember("MotionNum", 0, cltmpAltor);
				cltmpVal3.AddMember("Sensitivities", 0, cltmpAltor);
				cltmpVal3.AddMember("RectMaxNum", 1, cltmpAltor);
				hl::json::Value cltmpVal4(hl::json::kArrayType);
				for(RS_S32 j = 0; j < 1; j++)
				{
					hl::json::Value cltmpVal5(hl::json::kObjectType);
					cltmpVal5.AddMember("x", 0, cltmpAltor);
					cltmpVal5.AddMember("y", 0, cltmpAltor);
					cltmpVal5.AddMember("w", 0, cltmpAltor);
					cltmpVal5.AddMember("h", 0, cltmpAltor);
					cltmpVal4.PushBack(cltmpVal5, cltmpAltor);
				}
				cltmpVal3.AddMember("Rect", cltmpVal4, cltmpAltor);
				cltmpVal2.AddMember("RectRegion", cltmpVal3, cltmpAltor);
			}

	        cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
	    }
        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getMotionInfo", NULL};
        m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::setMotionInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if (!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setMotionInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

		IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM], stMotionParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
		rs_memcpy_s(stMotionParamBp, sizeof(stMotionParam), stMotionParam, sizeof(stMotionParam));

        if(in.HasMember("Channel"))
        {
            hl::json::document cltmpDomSplit;
            cltmpDomSplit.SetArray();
            cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());

            for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
            {
                RS_S32 itmpChn = -1;
                const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
                if (cltmpVal1.HasMember("Channel")
                        && cltmpVal1["Channel"].IsInt())
                    itmpChn = cltmpVal1["Channel"].GetInt();

                if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
                    continue;

                if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt())
                   stMotionParam[itmpChn].MotionSwitch  = cltmpVal1["ChnSwitch"].GetInt();

                if (cltmpVal1.HasMember("Sensitivity") && cltmpVal1["Sensitivity"].IsInt())
                     stMotionParam[itmpChn].Sensitivity = cltmpVal1["Sensitivity"].GetInt();

                if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
                    stMotionParam[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();

                if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
                    stMotionParam[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();

                if (cltmpVal1.HasMember("SendEmail") && cltmpVal1["SendEmail"].IsInt())
					stMotionParam[itmpChn].EmailLink = cltmpVal1["SendEmail"].GetInt();

                if (cltmpVal1.HasMember("FtpLink") && cltmpVal1["FtpLink"].IsInt())
					stMotionParam[itmpChn].FtpUploadSwitch = cltmpVal1["FtpLink"].GetInt();

                if (cltmpVal1.HasMember("Record") && cltmpVal1["Record"].IsInt())
					stMotionParam[itmpChn].RecordSwitch = cltmpVal1["Record"].GetInt();

                if (cltmpVal1.HasMember("PushSwitch") && cltmpVal1["PushSwitch"].IsInt())
					stMotionParam[itmpChn].PushSwitch = cltmpVal1["PushSwitch"].GetInt();

                if (cltmpVal1.HasMember("LightLinkage") && cltmpVal1["LightLinkage"].IsInt())
					stMotionParam[itmpChn].LightLinkage = cltmpVal1["LightLinkage"].GetInt();
				#if 0
                if (cltmpVal1.HasMember("SMDswitch") && cltmpVal1["SMDswitch"].IsInt())
					stMotionParam[itmpChn].SMDswitch = cltmpVal1["SMDswitch"].GetInt();
				#endif
				#if 1	// ipc use "CloudNotify" instead of "CloudPicUpload"
				if (cltmpVal1.HasMember("CloudNotify") && cltmpVal1["CloudNotify"].IsInt())
					stMotionParam[itmpChn].CloudSwitch = cltmpVal1["CloudNotify"].GetInt();
				#else
				if (cltmpVal1.HasMember("CloudPicUpload") && cltmpVal1["CloudPicUpload"].IsInt())
					stMotionParam[itmpChn].CloudSwitch = cltmpVal1["CloudPicUpload"].GetInt();
				#endif

			    if (cltmpVal1.HasMember("BlockRegion"))
                {
                    const hl::json::Value &cltmpVal2 = cltmpVal1["BlockRegion"];
                    if (cltmpVal2.IsArray())
                    {
                        for (RS_U32 j = 0;(j < sizeof(stMotionParam[itmpChn].RegionSetting))&& (j < cltmpVal2.Size());j++)
                        {
                            if (cltmpVal2[j].IsInt())
                                stMotionParam[itmpChn].RegionSetting[j] = cltmpVal2[j].GetInt();
                        }
                    }
                }

				#if 1	// ipc use "AlarmOut" instead of "AlarmOutManager"
				if (cltmpVal1.HasMember("AlarmOut") && cltmpVal1["AlarmOut"].IsInt())
					stMotionParam[itmpChn].AlarmOutManager = cltmpVal1["AlarmOut"].GetInt();
				#else
				if (cltmpVal1.HasMember("AlarmOutManager"))
				{
					const hl::json::Value &cltmpVal2 = cltmpVal1["AlarmOutManager"];
					if (cltmpVal2.IsArray())
					{
						for (RS_U32 j = 0; j < 3; j++)
						{
							if (cltmpVal2[j].IsInt())
								stMotionParam[itmpChn].AlarmOutManager[j] = cltmpVal2[j].GetInt();
						}
					}
				}
				#endif
            }
        }

        if (0 != memcmp(stMotionParamBp, stMotionParam,sizeof(stMotionParam)))
        {
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParamBp, stMotionParam);
        }

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setMotionInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::getPirInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        hl::json::Value cltmpVal1(hl::json::kArrayType);

    	//const IpcSysJsonPara::MotionPirParam_t* pstMotionPir = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionPirParam_t>(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
		const IpcSysJsonPara::MotionPirParam_t* pstMotionPir = NULL;
		GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
	        hl::json::Value cltmpVal2(hl::json::kObjectType);
	        cltmpVal2.AddMember("Channel", i, cltmpAltor);

	        cltmpVal2.AddMember("ChnSwitch", pstMotionPir->MotionPirSwitch, cltmpAltor);
	        cltmpVal2.AddMember("Sensitivity", pstMotionPir->Sensitivity, cltmpAltor);
	        cltmpVal2.AddMember("AlarmOutTime", pstMotionPir->AlarmOutTime, cltmpAltor);
	        cltmpVal2.AddMember("RecordDelayTime", pstMotionPir->RecordDelayTime, cltmpAltor);

	        cltmpVal2.AddMember("SendEmail", pstMotionPir->EmailLink, cltmpAltor);
	        cltmpVal2.AddMember("Record", pstMotionPir->RecordSwitch, cltmpAltor);
	        cltmpVal2.AddMember("FtpLink", pstMotionPir->FtpUploadSwitch, cltmpAltor);
			#if 1	// ipc use "CloudNotify" instead of "CloudPicUpload"
			cltmpVal2.AddMember("CloudNotify", pstMotionPir->CloudSwitch, cltmpAltor);
			cltmpVal2.AddMember("CloudPicUpload", 0, cltmpAltor);
			#else
			cltmpVal2.AddMember("CloudPicUpload", pstMotionPir->CloudSwitch, cltmpAltor);
			#endif
			cltmpVal2.AddMember("CloudVideoUpload", 0, cltmpAltor);
			cltmpVal2.AddMember("PushSwitch", pstMotionPir->PushSwitch, cltmpAltor);
			cltmpVal2.AddMember("LightLinkage", pstMotionPir->LightLinkage, cltmpAltor);

			if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
			{
				cltmpVal2.AddMember("MbRow", MOTION_VBLOCK / 2, cltmpAltor);
				cltmpVal2.AddMember("MbCol", MOTION_HBLOCK / 2, cltmpAltor);

			}
			else
			{
				cltmpVal2.AddMember("MbRow", MOTION_VBLOCK, cltmpAltor);
				cltmpVal2.AddMember("MbCol", MOTION_HBLOCK, cltmpAltor);
			}

			{
				#if 0	// ipc use "AlarmOut" instead of "AlarmOutManager"
				hl::json::Value cltmpVal3(hl::json::kArrayType);
				for (RS_S32 j = 0; j < 3; j++)
					cltmpVal3.PushBack(pstMotionPir->AlarmOutManager[j],cltmpAltor);

				cltmpVal2.AddMember("AlarmOutManager", cltmpVal3, cltmpAltor);
				#else
				cltmpVal2.AddMember("AlarmOut", pstMotionPir->AlarmOutManager, cltmpAltor);
				cltmpVal2.AddMember("AlarmOutManager", 0, cltmpAltor);
				#endif
			}

			{
				hl::json::Value cltmpVal3(hl::json::kArrayType);
				for (RS_U32 j = 0;j < sizeof(pstMotionPir->RegionSetting);j++)
					cltmpVal3.PushBack(pstMotionPir->RegionSetting[j],cltmpAltor);

				cltmpVal2.AddMember("BlockRegion", cltmpVal3, cltmpAltor);
			}

			{
				hl::json::Value cltmpVal3(hl::json::kObjectType);
				cltmpVal3.AddMember("MotionNum", 0, cltmpAltor);
				cltmpVal3.AddMember("Sensitivities", 0, cltmpAltor);
				cltmpVal3.AddMember("RectMaxNum", 1, cltmpAltor);
				hl::json::Value cltmpVal4(hl::json::kArrayType);
				for(RS_S32 j = 0; j < 1; j++)
				{
					hl::json::Value cltmpVal5(hl::json::kObjectType);
					cltmpVal5.AddMember("x", 0, cltmpAltor);
					cltmpVal5.AddMember("y", 0, cltmpAltor);
					cltmpVal5.AddMember("w", 0, cltmpAltor);
					cltmpVal5.AddMember("h", 0, cltmpAltor);
					cltmpVal4.PushBack(cltmpVal5, cltmpAltor);
				}
				cltmpVal3.AddMember("Rect", cltmpVal4, cltmpAltor);
				cltmpVal2.AddMember("RectRegion", cltmpVal3, cltmpAltor);
			}

	        cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
	    }

        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getPirInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::setPirInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if (!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setPirInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

		IpcSysJsonPara::MotionPirParam_t stMotionPirParam[MAX_CHN_NUM], stMotionPirParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stMotionPirParam);
		rs_memcpy_s(stMotionPirParamBp,sizeof(stMotionPirParam), stMotionPirParam,sizeof(stMotionPirParam));

        if(in.HasMember("Channel"))
        {
            hl::json::document cltmpDomSplit;
            cltmpDomSplit.SetArray();
            cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());

            for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
            {
                RS_S32 itmpChn = -1;
                const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
                if (cltmpVal1.HasMember("Channel")
                        && cltmpVal1["Channel"].IsInt())
                    itmpChn = cltmpVal1["Channel"].GetInt();

                if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
                    continue;

                if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt())
                   stMotionPirParam[itmpChn].MotionPirSwitch  = cltmpVal1["ChnSwitch"].GetInt();

                if (cltmpVal1.HasMember("Sensitivity") && cltmpVal1["Sensitivity"].IsInt())
                     stMotionPirParam[itmpChn].Sensitivity = cltmpVal1["Sensitivity"].GetInt();

                if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
                    stMotionPirParam[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();

                if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
                    stMotionPirParam[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();

                if (cltmpVal1.HasMember("SendEmail") && cltmpVal1["SendEmail"].IsInt())
					stMotionPirParam[itmpChn].EmailLink = cltmpVal1["SendEmail"].GetInt();

                if (cltmpVal1.HasMember("FtpLink") && cltmpVal1["FtpLink"].IsInt())
					stMotionPirParam[itmpChn].FtpUploadSwitch = cltmpVal1["FtpLink"].GetInt();

                if (cltmpVal1.HasMember("Record") && cltmpVal1["Record"].IsInt())
					stMotionPirParam[itmpChn].RecordSwitch = cltmpVal1["Record"].GetInt();

                if (cltmpVal1.HasMember("PushSwitch") && cltmpVal1["PushSwitch"].IsInt())
					stMotionPirParam[itmpChn].PushSwitch = cltmpVal1["PushSwitch"].GetInt();

                if (cltmpVal1.HasMember("LightLinkage") && cltmpVal1["LightLinkage"].IsInt())
					stMotionPirParam[itmpChn].LightLinkage = cltmpVal1["LightLinkage"].GetInt();

				#if 1	// ipc use "CloudNotify" instead of "CloudPicUpload"
				if (cltmpVal1.HasMember("CloudNotify") && cltmpVal1["CloudNotify"].IsInt())
					stMotionPirParam[itmpChn].CloudSwitch = cltmpVal1["CloudNotify"].GetInt();
				#else
				if (cltmpVal1.HasMember("CloudPicUpload") && cltmpVal1["CloudPicUpload"].IsInt())
					stMotionPirParam[itmpChn].CloudSwitch = cltmpVal1["CloudPicUpload"].GetInt();
				#endif

			    if (cltmpVal1.HasMember("BlockRegion"))
                {
                    const hl::json::Value &cltmpVal2 = cltmpVal1["BlockRegion"];
                    if (cltmpVal2.IsArray())
                    {
                        for (RS_U32 j = 0;(j < sizeof(stMotionPirParam[itmpChn].RegionSetting))&& (j < cltmpVal2.Size());j++)
                        {
                            if (cltmpVal2[j].IsInt())
                                stMotionPirParam[itmpChn].RegionSetting[j] = cltmpVal2[j].GetInt();
                        }
                    }
                }

				#if 1	// ipc use "AlarmOut" instead of "AlarmOutManager"
                if (cltmpVal1.HasMember("AlarmOut") && cltmpVal1["AlarmOut"].IsInt())
					stMotionPirParam[itmpChn].AlarmOutManager = cltmpVal1["AlarmOut"].GetInt();
				#else
				if (cltmpVal1.HasMember("AlarmOutManager"))
                {
                    const hl::json::Value &cltmpVal2 = cltmpVal1["AlarmOutManager"];
                    if (cltmpVal2.IsArray())
                    {
                        for (RS_U32 j = 0; j < 3; j++)
                        {
                            if (cltmpVal2[j].IsInt())
                                stMotionPirParam[itmpChn].AlarmOutManager[j] = cltmpVal2[j].GetInt();
                        }
                    }
                }
				#endif
            }
        }

        if(0 != memcmp(stMotionPirParamBp, stMotionPirParam, sizeof(stMotionPirParam)))
        {
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stMotionPirParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stMotionPirParamBp, stMotionPirParam);
        }

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setPirInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::getAbnormalInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
    }

    void NormalJason::setAbnormalInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
    }

    void NormalJason::getIoOutputStatusHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        hl::json::Value cltmpVal1(hl::json::kArrayType);

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("Channel", i, cltmpAltor);
            cltmpVal2.AddMember("Status", AlarmIO::Instance()->GetCurOutputState(), cltmpAltor);
            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }

        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getAlarmoutInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::getIoInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::IOParam_t *pstIOParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::IOParam_t>(IpcSysJsonPara::TYPE_ALARM_IO);
		const IpcSysJsonPara::IOParam_t* pstIOParam = NULL;
		GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("Channel", i, cltmpAltor);

            {
                hl::json::Value cltmpVal3(hl::json::kArrayType);
                for (RS_S32 j = 0; j < 1; j++)
                {
                    hl::json::Value cltmpVal4(hl::json::kObjectType);
                    cltmpVal4.AddMember("IoAlarmSet", pstIOParam->IoAlarmSet, cltmpAltor);
					cltmpVal4.AddMember("AlarmSettings", pstIOParam->AlarmSetting, cltmpAltor);
                    cltmpVal4.AddMember("AlarmOutTime", pstIOParam->AlarmOutTime, cltmpAltor);
                    cltmpVal4.AddMember("RecordDelayTime", pstIOParam->RecordDelayTime, cltmpAltor);
                    cltmpVal4.AddMember("Record", pstIOParam->RecordSwitch, cltmpAltor);

					#if 1	// ipc use "CloudNotify" instead of "CloudPicUpload"
					cltmpVal4.AddMember("CloudNotify", pstIOParam->CloudSwitch, cltmpAltor);
					cltmpVal4.AddMember("CloudPicUpload", 0, cltmpAltor);
					#else
					cltmpVal4.AddMember("CloudPicUpload", pstIOParam->CloudSwitch, cltmpAltor);
					#endif
					cltmpVal4.AddMember("CloudVideoUpload", 0, cltmpAltor);

                    {
                        RS_S32 itmpVal = 0;
						if(pstIOParam->EmailLink)
							SET_BIT_UNINT(&itmpVal, 1);
						if(pstIOParam->FtpUploadSwitch)
							SET_BIT_UNINT(&itmpVal, 4);		
						if(pstIOParam->PushSwitch)
							SET_BIT_UNINT(&itmpVal, 8);
                        cltmpVal4.AddMember("LinkFlag", itmpVal, cltmpAltor);
                    }

					{
						// ipc use "AlarmOut" instead of "AlarmOutManager"
						cltmpVal4.AddMember("AlarmOut", pstIOParam->AlarmOutManager, cltmpAltor);
						cltmpVal4.AddMember("AlarmOutManager", 0, cltmpAltor);
					}
                    cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
                }
                cltmpVal2.AddMember("Io", cltmpVal3, cltmpAltor);
            }

            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }
        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getIoInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::setIoInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if (!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setIoInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

		IpcSysJsonPara::IOParam_t stIOParam[MAX_ALARMIO_GROUPNUM], stIOParamBp[MAX_ALARMIO_GROUPNUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam);
		rs_memcpy_s(stIOParamBp, sizeof(stIOParam), stIOParam, sizeof(stIOParam));

        if (in.HasMember("Channel"))
        {
            hl::json::document cltmpDomSplit;
            cltmpDomSplit.SetArray();
            cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());

            for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
            {
                RS_S32 itmpChn = -1;
                const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];

                if (cltmpVal1.HasMember("Channel")
                        && cltmpVal1["Channel"].IsInt())
                    itmpChn = cltmpVal1["Channel"].GetInt();

                if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
                    continue;

                if (cltmpVal1.HasMember("Io"))
                {
                    const hl::json::Value &cltmpVal2 = cltmpVal1["Io"];
                    if (cltmpVal2.IsArray())
                    {
                        for (RS_U32 j = 0; j < cltmpVal2.Size() && j < 1; j++)
                        {
                            const hl::json::Value &cltmpVal3 = cltmpVal2[j];
                            if (cltmpVal3.IsObject())
                            {
                                if (cltmpVal3.HasMember("IoAlarmSet")
                                        && cltmpVal3["IoAlarmSet"].IsInt())
                                    stIOParam[itmpChn].IoAlarmSet = cltmpVal3["IoAlarmSet"].GetInt();

								if (cltmpVal3.HasMember("AlarmSettings")
                                        && cltmpVal3["AlarmSettings"].IsInt())
                                    stIOParam[itmpChn].AlarmSetting = cltmpVal3["AlarmSetting"].GetInt();

                                if (cltmpVal3.HasMember("AlarmOutTime")
                                        && cltmpVal3["AlarmOutTime"].IsInt())
                                    stIOParam[itmpChn].AlarmOutTime = cltmpVal3["AlarmOutTime"].GetInt();

                                if (cltmpVal3.HasMember("RecordDelayTime")
                                        && cltmpVal3["RecordDelayTime"].IsInt())
                                    stIOParam[itmpChn].RecordDelayTime = cltmpVal3["RecordDelayTime"].GetInt();

								if (cltmpVal3.HasMember("Record")
										&& cltmpVal3["Record"].IsInt())
									stIOParam[itmpChn].RecordSwitch = cltmpVal3["Record"].GetInt();

								#if 1	// ipc use "CloudNotify" instead of "CloudPicUpload"
								if (cltmpVal3.HasMember("CloudNotify") && cltmpVal3["CloudNotify"].IsInt())
									stIOParam[itmpChn].CloudSwitch = cltmpVal3["CloudNotify"].GetInt();
								#else
								if (cltmpVal3.HasMember("CloudPicUpload") && cltmpVal3["CloudPicUpload"].IsInt())
									stIOParam[itmpChn].CloudSwitch = cltmpVal3["CloudPicUpload"].GetInt();
								#endif

                                if (cltmpVal3.HasMember("LinkFlag")
                                        && cltmpVal3["LinkFlag"].IsInt())
                                {
                                    RS_S32 itmpVal = cltmpVal3["LinkFlag"].GetInt();

                                    if (CHK_BIT(&itmpVal, 1))
                                    {
                                        stIOParam[itmpChn].EmailLink = 1;
                                    }
                                    else
                                    {
                                        stIOParam[itmpChn].EmailLink = 0;
                                    }

                                    if (CHK_BIT(&itmpVal, 4))	
                                    {
                                  		stIOParam[itmpChn].FtpUploadSwitch = 1;
                                    }
                                    else
                                    {
                                        stIOParam[itmpChn].FtpUploadSwitch = 0;
                                    }

                                    if (CHK_BIT_UNINT(&itmpVal, 8))
									{
										stIOParam[itmpChn].PushSwitch = 1;
									}
                                    else
                                    {
										stIOParam[itmpChn].PushSwitch = 1;
                                    }
                                }

								// ipc use "AlarmOut" instead of "AlarmOutManager"
								if (cltmpVal3.HasMember("AlarmOut") && cltmpVal3["AlarmOut"].IsInt())
									stIOParam[itmpChn].AlarmOutManager = cltmpVal3["AlarmOut"].GetInt();

                            }
                        }
                    }
                }
            }
        }

        if (0 != memcmp(stIOParam, stIOParamBp, sizeof(stIOParam)))
        {
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, true);
        }

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setIoInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::getSoundInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::SoundDetectionParam_t* pstSDParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SoundDetectionParam_t>(IpcSysJsonPara::TYPE_SOUND_DETECTION);
		const IpcSysJsonPara::SoundDetectionParam_t* pstSDParam = NULL;
		GetStructPtrM(pstSDParam, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);
		
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("Channel", i, cltmpAltor);

            cltmpVal2.AddMember("AudioAlarmSwitch", pstSDParam->AudioAlarmSwitch, cltmpAltor);
            cltmpVal2.AddMember("RiseSwitch", pstSDParam->RiseSwitch, cltmpAltor);
            cltmpVal2.AddMember("SoundIntensity", pstSDParam->SoundIntensity, cltmpAltor);
            cltmpVal2.AddMember("RiseSensitivity", pstSDParam->RiseSensitivity, cltmpAltor);
            cltmpVal2.AddMember("DeclineSensitivity", pstSDParam->DeclineSensitivity, cltmpAltor);
            cltmpVal2.AddMember("DeclineSwitch", pstSDParam->DeclineSwitch, cltmpAltor);

            cltmpVal2.AddMember("EmailLink", pstSDParam->EmailLink, cltmpAltor);
            cltmpVal2.AddMember("RecordSwitch",  pstSDParam->RecordSwitch, cltmpAltor);
            cltmpVal2.AddMember("AlarmOutTime", pstSDParam->AlarmOutTime, cltmpAltor);
            cltmpVal2.AddMember("RecordDelayTime", pstSDParam->RecordDelayTime, cltmpAltor);

            cltmpVal2.AddMember("FtpUploadSwitch", pstSDParam->FtpUploadSwitch, cltmpAltor);

            cltmpVal2.AddMember("BuzzerMooTime", 0, cltmpAltor);
            cltmpVal2.AddMember("ShowMessage",  0, cltmpAltor);
            cltmpVal2.AddMember("FullScreen", 0, cltmpAltor);

            cltmpVal2.AddMember("FtpVideoLink", 0, cltmpAltor);
            cltmpVal2.AddMember("CloudPicUpload",  0, cltmpAltor);
            cltmpVal2.AddMember("CloudVideoUpload", 0, cltmpAltor);
            cltmpVal2.AddMember("PushSwitch", 0, cltmpAltor);
			cltmpVal2.AddMember("RecordChannel", 0, cltmpAltor);

            cltmpVal2.AddMember("AudioInputEnable", pstSDParam->AudioInputEnable, cltmpAltor);
			cltmpVal2.AddMember("AlarmOut", pstSDParam->AlarmOut, cltmpAltor);
			cltmpVal2.AddMember("AlarmOutManager", 0, cltmpAltor);

            {
				RS_U8 u8SdEventScheduleValue[8][48] = {0};
                pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_EVT_SD, u8SdEventScheduleValue, 0);
            
                hl::json::Value cltmpVal3(hl::json::kArrayType);
                for (RS_S32 j = 0; j < 8; j++)
                {
                    hl::json::Value cltmpVal4(hl::json::kArrayType);
                    
                    for (RS_S32 k = 0; k < 48; k++)
                    {
                        cltmpVal4.PushBack(u8SdEventScheduleValue[j][k], cltmpAltor);
                    }
                    
                    cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
                }
                cltmpVal2.AddMember("TimeSchedule", cltmpVal3, cltmpAltor);
            }

            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }

        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getSoundInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::setSoundInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if (!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setSoundInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

		IpcSysJsonPara::SoundDetectionParam_t stSoundParam[MAX_CHN_NUM], stSoundParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundParam);
		rs_memcpy_s(stSoundParamBp,sizeof(stSoundParam), stSoundParam,sizeof(stSoundParam));

        if (in.HasMember("Channel"))
        {
            hl::json::document cltmpDomSplit;
            cltmpDomSplit.SetArray();
            cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
            
            for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
            {
                RS_S32 itmpChn = -1;
                const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
                
                if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
                {
                    itmpChn = cltmpVal1["Channel"].GetInt();
				}
				
                if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
                {
                    continue;
				}

                if (cltmpVal1.HasMember("AudioAlarmSwitch") && cltmpVal1["AudioAlarmSwitch"].IsInt())
                {
                	stSoundParam[itmpChn].AudioAlarmSwitch = cltmpVal1["AudioAlarmSwitch"].GetInt();
				}
				
                if (cltmpVal1.HasMember("RiseSwitch") && cltmpVal1["RiseSwitch"].IsInt())
                {
                	stSoundParam[itmpChn].RiseSwitch = cltmpVal1["RiseSwitch"].GetInt();
				}
				
                if (cltmpVal1.HasMember("SoundIntensity") && cltmpVal1["SoundIntensity"].IsInt())
                {
                	stSoundParam[itmpChn].SoundIntensity = cltmpVal1["SoundIntensity"].GetInt();
				}
				
                if (cltmpVal1.HasMember("RiseSensitivity") && cltmpVal1["RiseSensitivity"].IsInt())
                {
                	stSoundParam[itmpChn].RiseSensitivity = cltmpVal1["RiseSensitivity"].GetInt();
				}
				
                if (cltmpVal1.HasMember("DeclineSensitivity") && cltmpVal1["DeclineSensitivity"].IsInt())
                {
                	stSoundParam[itmpChn].DeclineSensitivity = cltmpVal1["DeclineSensitivity"].GetInt();
				}
				
                if (cltmpVal1.HasMember("DeclineSwitch") && cltmpVal1["DeclineSwitch"].IsInt())
                {
                	stSoundParam[itmpChn].DeclineSwitch = cltmpVal1["DeclineSwitch"].GetInt();
				}
				
                if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
                {
                	stSoundParam[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();
				}
				
                if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
                {
                	stSoundParam[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();
				}
				
                if (cltmpVal1.HasMember("EmailLink") && cltmpVal1["EmailLink"].IsInt())
                {
                	stSoundParam[itmpChn].EmailLink = cltmpVal1["EmailLink"].GetInt();
				}
				
                if (cltmpVal1.HasMember("FtpUploadSwitch") && cltmpVal1["FtpUploadSwitch"].IsInt())
                {
                	stSoundParam[itmpChn].FtpUploadSwitch = cltmpVal1["FtpUploadSwitch"].GetInt();
				}

                if (cltmpVal1.HasMember("RecordSwitch") && cltmpVal1["RecordSwitch"].IsInt())
                {
                	stSoundParam[itmpChn].RecordSwitch = cltmpVal1["RecordSwitch"].GetInt();
				}
				
                if (cltmpVal1.HasMember("AlarmOut") && cltmpVal1["AlarmOut"].IsInt())
                {
                	stSoundParam[itmpChn].AlarmOut = cltmpVal1["AlarmOut"].GetInt();
				}
				
				if (cltmpVal1.HasMember("AudioInputEnable") && cltmpVal1["AudioInputEnable"].IsInt())
                {
                	stSoundParam[itmpChn].AudioInputEnable = cltmpVal1["AudioInputEnable"].GetInt();
                }
                
                if (cltmpVal1.HasMember("TimeSchedule"))
                {
                    const hl::json::Value &cltmpVal2 = cltmpVal1["TimeSchedule"];
                    
                    if (cltmpVal2.IsArray())
                    {
                    	RS_U8 u8SdEventScheduleValue[8][48] = {0};
                    	
                        RS_U32 uitmpLen1 = cltmpVal2.Size();
                        for (RS_U32 j = 0; j < uitmpLen1 && j < 8; j++)
                        {
                            const hl::json::Value &cltmpVal3 = cltmpVal2[j];
                            if (cltmpVal3.IsArray())
                            {
                                RS_U32 uitmpLen2 = cltmpVal3.Size();
                                for (RS_U32 k = 0; k < uitmpLen2 && k < 48; k++)
                                {
                                    if (cltmpVal3[k].IsInt())
                                    {
                                        u8SdEventScheduleValue[j][k] = cltmpVal3[k].GetInt();
                                    }
                                }
                            }
                        }

                        pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_EVT_SD, u8SdEventScheduleValue, 0);
                    }
                }
            }
        }

        if (0 != memcmp(stSoundParam, stSoundParamBp, sizeof(stSoundParam)))
        {
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundParamBp, stSoundParam);
        }

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setSoundInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

	void NormalJason::getAudioCtrlInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		std::vector<int> vttmpChn;
		if (in.IsObject() && in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				const hl::json::Value &cltmpVal = cltmpDomSplit[0];
				if (cltmpVal.HasMember("Channel")
						&& cltmpVal["Channel"].IsInt())
					vttmpChn.push_back(cltmpVal["Channel"].GetInt());
			}
		}

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);
		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			if (vttmpChn.size())
			{
				bool btmpFind = false;
				for (unsigned int j = 0; j < vttmpChn.size(); j++)
				{
					if (i == vttmpChn[j])
					{
						btmpFind = true;
						break;
					}
				}

				if (false == btmpFind)
					continue;
			}

			//const IpcSysJsonPara::VolumeParam_t *pstVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
			const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
			GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
			
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			cltmpVal2.AddMember("Enable", pstVolume->AudioSwitch, cltmpAltor);
			cltmpVal2.AddMember("OutputVolume", pstVolume->LineOutVolume, cltmpAltor);
			cltmpVal2.AddMember("InputVolume", pstVolume->MicInVolume, cltmpAltor);
			cltmpVal2.AddMember("CodeType", pstVolume->Audiotype, cltmpAltor);
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getAudioCtrlInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setAudioCtrlInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setAudioCtrlInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		IpcSysJsonPara::VolumeParam_t pstVolume,pstVolumeBp; 
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, pstVolume);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, pstVolumeBp);

		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				int itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
					itmpChn = cltmpVal1["Channel"].GetInt();

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
					continue;

				if (cltmpVal1.HasMember("Enable") && cltmpVal1["Enable"].IsInt())
					pstVolume.AudioSwitch = cltmpVal1["Enable"].GetInt();

				if (cltmpVal1.HasMember("OutputVolume") && cltmpVal1["OutputVolume"].IsInt())
					pstVolume.LineOutVolume = cltmpVal1["OutputVolume"].GetInt();

				if (cltmpVal1.HasMember("InputVolume") && cltmpVal1["InputVolume"].IsInt())
					pstVolume.MicInVolume = cltmpVal1["InputVolume"].GetInt();

				if (cltmpVal1.HasMember("CodeType") && cltmpVal1["CodeType"].IsInt())
					pstVolume.Audiotype = cltmpVal1["CodeType"].GetInt();
			}
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, pstVolume, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &pstVolumeBp, &pstVolume);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, RS_TRUE, "setAudioCtrlInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

    void NormalJason::getODInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::ODParam_t* pstOdParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ODParam_t>(IpcSysJsonPara::TYPE_ALARM_OD);
		const IpcSysJsonPara::ODParam_t* pstOdParam = NULL;
		GetStructPtrM(pstOdParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("Channel", i, cltmpAltor);

            cltmpVal2.AddMember("ODSwitch", pstOdParam->ODSwitch, cltmpAltor);
            cltmpVal2.AddMember("Sensitivity", pstOdParam->Sensitivity, cltmpAltor);
            cltmpVal2.AddMember("LatchTime", pstOdParam->AlarmOutTime, cltmpAltor);
            cltmpVal2.AddMember("RecordDelayTime", pstOdParam->RecordDelayTime, cltmpAltor);

            cltmpVal2.AddMember("BuzzerMooTime", 0, cltmpAltor);
            cltmpVal2.AddMember("ShowMessage", 0, cltmpAltor);
            cltmpVal2.AddMember("FullScreen", 0, cltmpAltor);

            cltmpVal2.AddMember("EmailLink", pstOdParam->EmailLink, cltmpAltor);
            cltmpVal2.AddMember("RecordSwitch", pstOdParam->RecordSwitch, cltmpAltor);
            cltmpVal2.AddMember("FtpLink", pstOdParam->FtpUploadSwitch, cltmpAltor);
            cltmpVal2.AddMember("SendToFTP", pstOdParam->FtpUploadSwitch, cltmpAltor);

            cltmpVal2.AddMember("FtpVideoLink", 0, cltmpAltor);

            cltmpVal2.AddMember("CloudPicUpload", pstOdParam->CloudSwitch, cltmpAltor);
            cltmpVal2.AddMember("CloudVideoUpload", 0, cltmpAltor);

            cltmpVal2.AddMember("PushSwitch", pstOdParam->PushSwitch, cltmpAltor);
			cltmpVal2.AddMember("RecordChannel", 0, cltmpAltor);

			{
                #if 0   // ipc use "AlarmOut" instead of "AlarmOutManager"
				hl::json::Value cltmpVal3(hl::json::kArrayType);
				for (RS_S32 j = 0; j < 3; j++)
					cltmpVal3.PushBack(pstOdParam->AlarmOutManager[j],cltmpAltor);

				cltmpVal2.AddMember("AlarmOutManager", cltmpVal3, cltmpAltor);
                #else
				cltmpVal2.AddMember("Alarmout", pstOdParam->AlarmOutManager, cltmpAltor);
				cltmpVal2.AddMember("AlarmOutManager", 0, cltmpAltor);
                #endif
			}

            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }

        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getODInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::setODInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if (!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setODInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

		IpcSysJsonPara::ODParam_t stOdParam[MAX_CHN_NUM], stOdParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, stOdParam);
		rs_memcpy_s(stOdParamBp, sizeof(stOdParam), stOdParam, sizeof(stOdParam));

        if (in.HasMember("Channel"))
        {
            hl::json::document cltmpDomSplit;
            cltmpDomSplit.SetArray();
            cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());

            for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
            {
                RS_S32 itmpChn = -1;
                const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
                if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
                    itmpChn = cltmpVal1["Channel"].GetInt();

                if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
                    continue;

                if (cltmpVal1.HasMember("ODSwitch") && cltmpVal1["ODSwitch"].IsInt())
                    stOdParam[itmpChn].ODSwitch = cltmpVal1["ODSwitch"].GetInt();

                if (cltmpVal1.HasMember("Sensitivity") && cltmpVal1["Sensitivity"].IsInt())
                    stOdParam[itmpChn].Sensitivity = 6 - cltmpVal1["Sensitivity"].GetInt();

                if (cltmpVal1.HasMember("LatchTime") && cltmpVal1["LatchTime"].IsInt())
                    stOdParam[itmpChn].AlarmOutTime = cltmpVal1["LatchTime"].GetInt();

                if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
                    stOdParam[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();

                if (cltmpVal1.HasMember("EmailLink") && cltmpVal1["EmailLink"].IsInt())
                    stOdParam[itmpChn].EmailLink = cltmpVal1["EmailLink"].GetInt();

                if (cltmpVal1.HasMember("FtpLink") && cltmpVal1["FtpLink"].IsInt())
                    stOdParam[itmpChn].FtpUploadSwitch = cltmpVal1["FtpLink"].GetInt();

                if (cltmpVal1.HasMember("SendToFTP") && cltmpVal1["SendToFTP"].IsInt())
                    stOdParam[itmpChn].FtpUploadSwitch = cltmpVal1["SendToFTP"].GetInt();

                if (cltmpVal1.HasMember("CloudPicUpload") && cltmpVal1["CloudPicUpload"].IsInt())
                    stOdParam[itmpChn].CloudSwitch = cltmpVal1["CloudPicUpload"].GetInt();

                if (cltmpVal1.HasMember("PushSwitch") && cltmpVal1["PushSwitch"].IsInt())
                    stOdParam[itmpChn].PushSwitch = cltmpVal1["PushSwitch"].GetInt();

                if (cltmpVal1.HasMember("RecordSwitch") && cltmpVal1["RecordSwitch"].IsInt())
                    stOdParam[itmpChn].RecordSwitch = cltmpVal1["RecordSwitch"].GetInt();

				if (cltmpVal1.HasMember("Alarmout") && cltmpVal1["Alarmout"].IsInt())
                    stOdParam[itmpChn].AlarmOutManager = cltmpVal1["Alarmout"].GetInt();
            }
        }

        if (0 != memcmp(stOdParam, stOdParamBp, sizeof(stOdParam)))
        {
    		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, stOdParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OD, stOdParamBp, stOdParam);
        }

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setODInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::setIpcParamHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
    }

    void NormalJason::getIpcParamHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
    }

    void NormalJason::defaultScheduleInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        DEBUG("OK");
		#if 0 //hdp
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

		IpcSysJsonPara::ScheduleParam_t stScheduleParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE, stScheduleParam);

        hl::json::Value cltmpVal1(hl::json::kArrayType);
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("Channel", i, cltmpAltor);

			std::string ScheduleType;
			BOOST_AUTO(itr1, in.FindMember("scheduleType"));
			if(itr1 != in.MemberEnd() && itr1->value.IsString())
			{
				ScheduleType = itr1->value.GetString();
			}

			DEBUG("\e[1;31m scheduleType = %s \e[0m", ScheduleType.c_str());

			if(in.HasMember("scheduleType") && !ScheduleType.empty())
			{
				hl::json::Value cltmpVal3_sche(hl::json::kArrayType);
				if("RecordType" == ScheduleType || "CaptureType" == ScheduleType)
				{
					cltmpVal3_sche.PushBack("Normal", cltmpAltor);
					cltmpVal3_sche.PushBack("Motion", cltmpAltor);
					if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
					{
						cltmpVal3_sche.PushBack("IO", cltmpAltor);
					}
					if(pIpcJParmManage().getFuncSwitch()->PirEnable && \
						(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_SWANN &&\
						pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_LOREX))
					{
						cltmpVal3_sche.PushBack("Pir", cltmpAltor);
					}
					if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
					{
						cltmpVal3_sche.PushBack("SoundDetection", cltmpAltor);
					}
				}
				else if("EventType" == ScheduleType)
				{
					if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
					{
						cltmpVal3_sche.PushBack("IO", cltmpAltor);
					}
				}
				else if("SmartRecordType" == ScheduleType)
				{
					cltmpVal3_sche.PushBack("Smart", cltmpAltor);
				}
				cltmpVal2.AddMember("Type", cltmpVal3_sche, cltmpAltor);
			}

            hl::json::Value cltmpVal3_type(hl::json::kObjectType);
			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("RecordType" == ScheduleType))
			{
				/* Normal RecordType */
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);

					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							SET_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 0); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 0),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Normal", cltmpVal4_sche, cltmpAltor);
				}

				/* Motion RecordType */
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 1); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 1),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Motion", cltmpVal4_sche, cltmpAltor);
				}

				/* Io RecordType */
				if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 2); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 2),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("IO", cltmpVal4_sche, cltmpAltor);
				}

				/* Pir RecordType */
				if(pIpcJParmManage().getFuncSwitch()->PirEnable)
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 7); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 7),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Pir", cltmpVal4_sche, cltmpAltor);
				}

				/* SoundDetection RecordType */
				if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.ScheduleExt[i][j][k], 6); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.ScheduleExt[i][j][k], 6),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("SoundDetection", cltmpVal4_sche, cltmpAltor);
				}
			}

			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("EventType" == ScheduleType))
			{
				/* Io EventType */
				if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							SET_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 18); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 18),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("IO", cltmpVal4_sche, cltmpAltor);
				}
			}

			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("CaptureType" == ScheduleType))
			{
				/* Normal CaptureType */
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 24); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 24),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Normal", cltmpVal4_sche, cltmpAltor);
				}

				/* Motion CaptureType */
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SWANN)
							{
								SET_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 25); 
							}
							else
							{
								CLR_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 25); 
							}
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 25),
										   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Motion", cltmpVal4_sche, cltmpAltor);
				}

				/* Io CaptureType */
				if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 26); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 26),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("IO", cltmpVal4_sche, cltmpAltor);
				}

				/* Pir CaptureType */
				if(pIpcJParmManage().getFuncSwitch()->PirEnable)
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 31); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.Schedule[i][j][k], 31),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Pir", cltmpVal4_sche, cltmpAltor);
				}

				/* SoundDetection CaptrueType */
				if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.ScheduleExt[i][j][k], 30); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.ScheduleExt[i][j][k], 30),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("SoundDetection", cltmpVal4_sche, cltmpAltor);
				}
			}

			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("SmartRecordType" == ScheduleType))
			{
				/* Smart RecordType */
				{
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							CLR_BIT_UNINT(&stScheduleParam.ScheduleExt[i][j][k], 0); 
							cltmpVal5.PushBack(CHK_BIT_UNINT(&stScheduleParam.ScheduleExt[i][j][k], 0),
											   cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Smart", cltmpVal4_sche, cltmpAltor);
				}
			}

			cltmpVal2.AddMember("typeData", cltmpVal3_type, cltmpAltor);
            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }

        spcltmpDom->AddMember("result", 1, cltmpAltor);
        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE, stScheduleParam, true);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "defaultScheduleInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		#endif
    }

    void NormalJason::getScheduleInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        DEBUG("OK");
		#if 0 //hdp
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

		const IpcSysJsonPara::ScheduleParam_t *pstScheduleParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ScheduleParam_t>(IpcSysJsonPara::TYPE_SCHEDULE);

        hl::json::Value cltmpVal1(hl::json::kArrayType);
        for (int i = 0; i < MAX_CHN_NUM; i++)
        {
            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("Channel", i, cltmpAltor);

			std::string ScheduleType;
			BOOST_AUTO(itr1, in.FindMember("scheduleType"));
			if(itr1 != in.MemberEnd() && itr1->value.IsString())
			{
				ScheduleType = itr1->value.GetString();
			}

			if(in.HasMember("scheduleType") && !ScheduleType.empty())
			{
				hl::json::Value cltmpVal3_sche(hl::json::kArrayType);
				if("RecordType" == ScheduleType || "CaptureType" == ScheduleType)
				{
					cltmpVal3_sche.PushBack("Normal", cltmpAltor);
					cltmpVal3_sche.PushBack("Motion", cltmpAltor);
					if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
					{
						cltmpVal3_sche.PushBack("IO", cltmpAltor);
					}
					if(pIpcJParmManage().getFuncSwitch()->PirEnable && \
						(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_SWANN &&\
						pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_LOREX))
					{
						cltmpVal3_sche.PushBack("Pir", cltmpAltor);
					}
					if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
					{
						cltmpVal3_sche.PushBack("SoundDetection", cltmpAltor);
					}
					if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SAMSUNG)
					{
						cltmpVal3_sche.PushBack("Human", cltmpAltor);
					}
				}
				else if("EventType" == ScheduleType)
				{
					if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
					{
						cltmpVal3_sche.PushBack("IO", cltmpAltor);
					}

					if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag || pIpcJParmManage().getFuncSwitch()->SMDFloodLightFlag)
					{
						cltmpVal3_sche.PushBack("FloodLight", cltmpAltor);
					}
				}
				else if("SmartRecordType" == ScheduleType)
				{
					cltmpVal3_sche.PushBack("Smart", cltmpAltor);
				}
				else if("ReportedType" == ScheduleType)
				{
					cltmpVal3_sche.PushBack("Motion", cltmpAltor);
					cltmpVal3_sche.PushBack("Audio", cltmpAltor);
				}
				cltmpVal2.AddMember("Type", cltmpVal3_sche, cltmpAltor);
			}

            hl::json::Value cltmpVal3_type(hl::json::kObjectType);
			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("RecordType" == ScheduleType))
			{
				/* Normal RecordType */
				{
					RS_U8 u8NormalRecordSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_NORMAL, u8NormalRecordSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);

					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8NormalRecordSchedule[j][k],cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Normal", cltmpVal4_sche, cltmpAltor);
				}

				/* Motion RecordType */
				{
					RS_U8 u8MotionRecordSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_MOTION, u8MotionRecordSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8MotionRecordSchedule[j][k], cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Motion", cltmpVal4_sche, cltmpAltor);
				}

				/* Io RecordType */
				if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
				{
					RS_U8 u8IoRecordSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_IO, u8IoRecordSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8IoRecordSchedule[j][k], cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("IO", cltmpVal4_sche, cltmpAltor);
				}

				/* Pir RecordType */
				if(pIpcJParmManage().getFuncSwitch()->PirEnable)
				{
					RS_U8 u8PirRecordSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_PIR, u8PirRecordSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8PirRecordSchedule[j][k],cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Pir", cltmpVal4_sche, cltmpAltor);
				}

				/* SoundDetection RecordType */
				if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
				{
					RS_U8 u8SoundDetectionRecordSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_SD, u8SoundDetectionRecordSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8SoundDetectionRecordSchedule[j][k],cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("SoundDetection", cltmpVal4_sche, cltmpAltor);
				}

				if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SAMSUNG)
				{
					RS_U8 u8HumanRecordSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_SD, u8HumanRecordSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(CHK_BIT_UNINT(&pstScheduleParam->ScheduleExt[i][j][k], 1),cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Human", cltmpVal4_sche, cltmpAltor);
				}
			}

			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("EventType" == ScheduleType))
			{
				/* Io EventType */
				if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
				{
					RS_U8 u8IoEventSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_EVT_IO, u8IoEventSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8IoEventSchedule[j][k],cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("IO", cltmpVal4_sche, cltmpAltor);
				}

				if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag || pIpcJParmManage().getFuncSwitch()->SMDFloodLightFlag)
				{
					
					RS_U8 u8FloodLightSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_MOTION, u8FloodLightSchedule);
					
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8FloodLightSchedule[j][k],cltmpAltor);
						}
						
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("FloodLight", cltmpVal4_sche, cltmpAltor);
				}
			}

			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("CaptureType" == ScheduleType))
			{
				/* Normal CaptureType */
				{
					RS_U8 u8NormalCaptureSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_CAP_NORMAL, u8NormalCaptureSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8NormalCaptureSchedule[j][k], cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Normal", cltmpVal4_sche, cltmpAltor);
				}

				/* Motion CaptureType */
				{
					RS_U8 u8MotionCaptureSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_CAP_MOTION, u8MotionCaptureSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8MotionCaptureSchedule[j][k], cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Motion", cltmpVal4_sche, cltmpAltor);
				}

				/* Io CaptureType */
				if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
				{
					RS_U8 u8IoCaptureSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_CAP_IO, u8IoCaptureSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8IoCaptureSchedule[j][k], cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("IO", cltmpVal4_sche, cltmpAltor);
				}

				/* Pir CaptureType */
				if(pIpcJParmManage().getFuncSwitch()->PirEnable)
				{
					RS_U8 u8PirCaptureSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_CAP_PIR, u8PirCaptureSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8PirCaptureSchedule[j][k], cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Pir", cltmpVal4_sche, cltmpAltor);
				}

				/* SoundDetection CaptrueType */
				if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
				{
					RS_U8 u8SoundDetectionCaptureSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_CAP_SD, u8SoundDetectionCaptureSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8SoundDetectionCaptureSchedule[j][k],cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("SoundDetection", cltmpVal4_sche, cltmpAltor);
				}
			}

			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("SmartRecordType" == ScheduleType))
			{
				/* Smart RecordType */
				{
					RS_U8 u8SmartCaptureSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_SMART, u8SmartCaptureSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							cltmpVal5.PushBack(u8SmartCaptureSchedule[j][k], cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Smart", cltmpVal4_sche, cltmpAltor);
				}
			}

			if(in.HasMember("scheduleType") && !ScheduleType.empty() && ("ReportedType" == ScheduleType))
			{
				/* ReportedType */
				if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
				{
					RS_U8 u8SDNoticeAndEmailSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_ELM_SD, u8SDNoticeAndEmailSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							//cltmpVal5.PushBack(CHK_BIT_UNINT(&pstScheduleParam->ScheduleExt[i][j][k], 22),cltmpAltor);
							cltmpVal5.PushBack(u8SDNoticeAndEmailSchedule[j][k], cltmpAltor);
							
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Audio", cltmpVal4_sche, cltmpAltor);
				}
				
				{
					RS_U8 u8MDNoticeAndEmailSchedule[8][48] = {0};
					pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_ELM_MOTION, u8MDNoticeAndEmailSchedule);
					hl::json::Value cltmpVal4_sche(hl::json::kArrayType);
					for (int j = 0; j < 7; j++)
					{
						hl::json::Value cltmpVal5(hl::json::kArrayType);
						for (int k = 0; k < 48; k++)
						{
							//cltmpVal5.PushBack(CHK_BIT_UNINT(&pstScheduleParam->Schedule[i][j][k], 17),cltmpAltor);
							cltmpVal5.PushBack(u8MDNoticeAndEmailSchedule[j][k], cltmpAltor);
						}
						cltmpVal4_sche.PushBack(cltmpVal5, cltmpAltor);
					}
					cltmpVal3_type.AddMember("Motion", cltmpVal4_sche, cltmpAltor);
				}
			}
			cltmpVal2.AddMember("typeData", cltmpVal3_type, cltmpAltor);
            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }

        spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getScheduleInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		#endif
    }
	
	void analysisScheduleJson(const hl::json::Value &cltmpVal3, std::vector<std::vector<RS_U8>> &vScheduleTable)
	{
	    if (cltmpVal3.IsArray())
	    {
	        unsigned int uitmpLen1 = cltmpVal3.Size();
	        for (unsigned int j = 0; j < uitmpLen1 && j < 7;j++)
	        {
	        	std::vector<RS_U8> vdataTable(48);
	            const hl::json::Value &cltmpVal4 = cltmpVal3[j];
	            if (cltmpVal4.IsArray())
	            {
	                unsigned int uitmpLen2 = cltmpVal4.Size();
	                for (unsigned int k = 0; k < uitmpLen2 && k < 48; k++)
	                {
	                    if (cltmpVal4[k].IsInt())
	                    {
	                    	vdataTable[k] = cltmpVal4[k].GetInt() == 1 ? 1:0;
	                    }
	                }
	            }
				vScheduleTable.push_back(vdataTable);
	        }
	    }
	}
	
	void analysisScheduleJson(const hl::json::Value &cltmpVal3, RS_U32 u32Schedule[8][48], RS_S32 s32ScheduleBit)
    {
        if (cltmpVal3.IsArray())
        {
            unsigned int uitmpLen1 = cltmpVal3.Size();
            for (unsigned int j = 0; j < uitmpLen1 && j < 7;j++)
            {
                const hl::json::Value &cltmpVal4 = cltmpVal3[j];
                if (cltmpVal4.IsArray())
                {
                    unsigned int uitmpLen2 = cltmpVal4.Size();
                    for (unsigned int k = 0; k < uitmpLen2 && k < 48; k++)
                    {
                        if (cltmpVal4[k].IsInt())
                        {
                        	if(cltmpVal4[k].GetInt())
                        	{
								SET_BIT_UNINT(&u32Schedule[j][k], s32ScheduleBit);
                        	}
                        	else
                        	{
								CLR_BIT_UNINT(&u32Schedule[j][k], s32ScheduleBit);
                        	}
                        }
                    }
                }
            }
        }
	}

    void NormalJason::setScheduleInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
		#if 0 //hdp
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if (!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setScheduleInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }
		RS_U8 u8Schedule[8][48] = {0};
		std::map<JsonScheduleType, std::vector<std::vector<RS_U8>>> jsonScheduleTableMap;
		IpcSysJsonPara::ScheduleParam_t stScheduleParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE, stScheduleParam);

		std::string ScheduleType;
		BOOST_AUTO(itr1, in.FindMember("scheduleType"));
		if(itr1 != in.MemberEnd() && itr1->value.IsString())
		{
			ScheduleType = itr1->value.GetString();
		}

        if (in.HasMember("Channel"))
        {
            hl::json::document cltmpDomSplit;
            cltmpDomSplit.SetArray();
            cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
            for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
            {
                int itmpChn = -1;
                const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
                if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
                {
                    itmpChn = cltmpVal1["Channel"].GetInt();
                }

				if (cltmpVal1.HasMember("typeData") && !ScheduleType.empty() && ("RecordType" == ScheduleType))
                {
                    const hl::json::Value &cltmpVal2 = cltmpVal1["typeData"];
                    if (cltmpVal2.HasMember("Normal"))
                    {
						std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Normal"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_REC_NORMAL, verScheduleTable));
                    }

                    if (cltmpVal2.HasMember("Motion"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Motion"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_REC_MOTION, verScheduleTable));
                    }

                    if (cltmpVal2.HasMember("IO"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["IO"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_REC_IO, verScheduleTable));                    
                    }

                    if (cltmpVal2.HasMember("Pir"))
                    {
                        std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Pir"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_REC_PIR, verScheduleTable));                       
                    }


                    if (cltmpVal2.HasMember("SoundDetection"))
                    {
						std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["SoundDetection"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_REC_SD, verScheduleTable));
						//analysisScheduleJson(cltmpVal2["SoundDetection"], stScheduleParam.ScheduleExt[itmpChn], 6);       
                    }

					if (cltmpVal2.HasMember("Human"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Human"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_REC_PD, verScheduleTable));
                    }
				}

                if (cltmpVal1.HasMember("typeData") && !ScheduleType.empty() && ("EventType" == ScheduleType))
				{
                    const hl::json::Value &cltmpVal2 = cltmpVal1["typeData"];
                    if (cltmpVal2.HasMember("IO"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["IO"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_EVT_IO, verScheduleTable));
                    }
					
                    if (cltmpVal2.HasMember("FloodLight"))
					{
						std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["FloodLight"], verScheduleTable);

                        
						for(RS_S32 i = JST_FLT_MOTION; i <= JST_FLT_QD; i++)
						{
							jsonScheduleTableMap.insert(std::make_pair((JsonScheduleType)i, verScheduleTable));
						}
						
						//UI5.0
						for(RS_S32 i = JST_SRN_MOTION; i <= JST_SRN_QD; i++)
						{
							jsonScheduleTableMap.insert(std::make_pair((JsonScheduleType)i, verScheduleTable));
						}
                    }
				}

                if (cltmpVal1.HasMember("typeData") && !ScheduleType.empty() && ("CaptureType" == ScheduleType))
				{
					const hl::json::Value &cltmpVal2 = cltmpVal1["typeData"];
                    if (cltmpVal2.HasMember("Normal"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Normal"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_CAP_NORMAL, verScheduleTable));
                    }

                    if (cltmpVal2.HasMember("Motion"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Motion"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_CAP_MOTION, verScheduleTable));
                    }

                    if (cltmpVal2.HasMember("IO"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["IO"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_CAP_IO, verScheduleTable));
                    }

                    if (cltmpVal2.HasMember("Pir"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Pir"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_CAP_PIR, verScheduleTable));
                    }

                    if (cltmpVal2.HasMember("SoundDetection"))
                    {
                    	std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["SoundDetection"], verScheduleTable);
						jsonScheduleTableMap.insert(std::make_pair(JST_CAP_SD, verScheduleTable));
                    }
                }

				if (cltmpVal1.HasMember("typeData") && !ScheduleType.empty() && ("SmartRecordType" == ScheduleType))
				{
                    const hl::json::Value &cltmpVal2 = cltmpVal1["typeData"];
                    if (cltmpVal2.HasMember("Smart"))
                    {                  
						analysisScheduleJson(cltmpVal2["Smart"], stScheduleParam.ScheduleExt[itmpChn], 0);
                    }
				}

				if(cltmpVal1.HasMember("typeData") && !ScheduleType.empty() && ("ReportedType" == ScheduleType))
				{
                    const hl::json::Value &cltmpVal2 = cltmpVal1["typeData"];
					if (cltmpVal2.HasMember("Motion"))
					{
						std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Motion"], verScheduleTable);
						analysisScheduleJson(cltmpVal2["Motion"], stScheduleParam.Schedule[itmpChn], 17);
						jsonScheduleTableMap.insert(std::make_pair(JST_ELM_MOTION, verScheduleTable));
					}

					if (cltmpVal2.HasMember("Audio"))
					{
						std::vector<std::vector<RS_U8>> verScheduleTable;
                        analysisScheduleJson(cltmpVal2["Audio"], verScheduleTable);
						analysisScheduleJson(cltmpVal2["Audio"], stScheduleParam.ScheduleExt[itmpChn], 22);
						jsonScheduleTableMap.insert(std::make_pair(JST_ELM_SD, verScheduleTable));
					}
				}
            }
        }

		if(!jsonScheduleTableMap.empty())
		{	
			for(std::map<JsonScheduleType, std::vector<std::vector<RS_U8>>>::iterator iter = jsonScheduleTableMap.begin(); iter != jsonScheduleTableMap.end(); ++iter)
			{
				rs_memset_s(u8Schedule, sizeof(u8Schedule), 0, sizeof(u8Schedule));
				if(!iter->second.empty())
				{
					const std::vector<std::vector<RS_U8>>& v1 = iter->second;
					for(unsigned int i = 0; i < v1.size(); ++i)
					{
						for(unsigned int j = 0; j < v1[i].size(); ++j)
						{
							u8Schedule[i][j] = v1[i][j];
						}
					}
				}
				pIpcJParmManage().SetScheduleParameter(iter->first, u8Schedule, true);
			}
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE, stScheduleParam, true);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setScheduleInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		#endif
    }

#if defined(XVR_SUPPORT_WIRELESS)
    void NormalJason::getChannelConfigInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& , const char *s)
    {

    }
    void NormalJason::setChannelConfigInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in , const char *s)
    {

    }
#endif

    void NormalJason::getPushSubscribeHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
   		int pushNotificationMax, pushNotificationMin;
        pushNotificationMax = 30;
        pushNotificationMin = 1;
    	AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        if (!in.IsObject()) {
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getPushSubscribe", NULL};
            m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

		//const IpcSysJsonPara::PushMsgParam_t* pstPushMsgParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PushMsgParam_t>(IpcSysJsonPara::TYPE_PUSHMSGPARAM);
		const IpcSysJsonPara::PushMsgParam_t* pstPushMsgParam = NULL;
		GetStructPtrM(pstPushMsgParam, IpcSysJsonPara::PushMsgParam_t, IpcSysJsonPara::TYPE_PUSHMSGPARAM);
        rapidjson::Value hddAlarm(rapidjson::kObjectType);
        hddAlarm.AddMember("Enabled", pstPushMsgParam->hddPush, cltmpAltor);
        hddAlarm.AddMember("Type", pstPushMsgParam->hddPushSub, cltmpAltor);
        spcltmpDom->AddMember("HddAlarm", hddAlarm, cltmpAltor);

		rapidjson::Value notification(rapidjson::kObjectType);
		notification.AddMember("notification_interval_swtich", pstPushMsgParam->pushNotificationSwitch, cltmpAltor);
		notification.AddMember("notification_interval", pstPushMsgParam->pushNotification, cltmpAltor);
		notification.AddMember("notification_interval_max", pushNotificationMax, cltmpAltor);
		notification.AddMember("notification_interval_min", pushNotificationMin, cltmpAltor);
		spcltmpDom->AddMember("Notification", notification, cltmpAltor);

        rapidjson::Value ioChns(rapidjson::kArrayType);
        rapidjson::Value moChns(rapidjson::kArrayType);
        rapidjson::Value pirChns(rapidjson::kArrayType);
        rapidjson::Value lowPowerChns(rapidjson::kArrayType);
        rapidjson::Value smartChns(rapidjson::kArrayType);

		ioChns.PushBack(pstPushMsgParam->ioAlarm, cltmpAltor);
		moChns.PushBack(pstPushMsgParam->motionAlarm, cltmpAltor);
		pirChns.PushBack(pstPushMsgParam->pirAlarm, cltmpAltor);
		smartChns.PushBack(pstPushMsgParam->smartAlarm, cltmpAltor);

		rapidjson::Value vioAlarm(rapidjson::kObjectType);
		rapidjson::Value vmoAlarm(rapidjson::kObjectType);
		rapidjson::Value vpirAlarm(rapidjson::kObjectType);
		rapidjson::Value vsmartAlarm(rapidjson::kObjectType);

		vioAlarm.AddMember("ChnFlags", ioChns, cltmpAltor);
		vmoAlarm.AddMember("ChnFlags", moChns, cltmpAltor);
		vpirAlarm.AddMember("ChnFlags", pirChns, cltmpAltor);
		vsmartAlarm.AddMember("ChnFlags", smartChns, cltmpAltor);
		
		spcltmpDom->AddMember("MotionAlarm", vmoAlarm, cltmpAltor);
		if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
		{
			spcltmpDom->AddMember("IOAlarm", vioAlarm, cltmpAltor);
		}
		if(pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
		{
			spcltmpDom->AddMember("PIRAlarm", vpirAlarm, cltmpAltor);
		}
		#ifdef _SUPPORT_INT_V3_
		spcltmpDom->AddMember("SmartAlarm", vsmartAlarm, cltmpAltor);
		#endif
		printJson(*spcltmpDom);
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getPushSubscribe", NULL};
        m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::setPushSubscribeHandle(boost::shared_ptr<void> p, const hl::json::Value &in, const char *s)
    {
    	AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if (!in.IsObject()) {
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setPushSubscribe", NULL};
            m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }
		printJson(in);
        IpcSysJsonPara::PushMsgParam_t stPushMsgParam[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PUSHMSGPARAM, stPushMsgParam);

        if (in.HasMember("HddAlarm")) {
            const rapidjson::Value &hddAlarm = in["HddAlarm"];
            if (hddAlarm.IsObject()) {
                stPushMsgParam->hddPush = AiTools::toUInt(hddAlarm, "Enabled", 0);
                stPushMsgParam->hddPushSub = AiTools::toUInt(hddAlarm, "Type", 0);
            }
        }

		if (in.HasMember("Notification")) {
			const rapidjson::Value &Notification = in["Notification"];
			if (Notification.IsObject()) {
				stPushMsgParam->pushNotification = AiTools::toUInt(Notification, "notification_interval", 5);
				stPushMsgParam->pushNotificationSwitch = Notification["notification_interval_switch"].GetBool();
			}
		}

		if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
		{
	        if (in.HasMember("IOAlarm")) {
	            const rapidjson::Value &vioAlarm = in["IOAlarm"];
	            if (vioAlarm.IsObject()) {
	                if (vioAlarm.HasMember("ChnFlags")) {
	                    const rapidjson::Value &chns = vioAlarm["ChnFlags"];
	                    if (chns.IsArray()) {
	                        for (rapidjson::SizeType i = 0; i < chns.Size(); i++)
	                            stPushMsgParam->ioAlarm = chns[i].GetUint();
	                    }
	                }
	            }
	        }
		}

        if (in.HasMember("MotionAlarm")) {
            const rapidjson::Value &vmoAlarm = in["MotionAlarm"];
            if (vmoAlarm.IsObject()) {
                if (vmoAlarm.HasMember("ChnFlags")) {
                    const rapidjson::Value &chns = vmoAlarm["ChnFlags"];
                    if (chns.IsArray()) {
                        for (rapidjson::SizeType i = 0; i < chns.Size(); i++)
                            stPushMsgParam->motionAlarm = chns[i].GetUint();
                    }
                }
            }
        }

		if(pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
		{
	        if (in.HasMember("PIRAlarm")) {
	            const rapidjson::Value &vpirAlarm = in["PIRAlarm"];
	            if (vpirAlarm.IsObject()) {
	                if (vpirAlarm.HasMember("ChnFlags")) {
	                    const rapidjson::Value &chns = vpirAlarm["ChnFlags"];
	                    if (chns.IsArray()) {
	                        for (rapidjson::SizeType i = 0; i < chns.Size(); i++)
	                            stPushMsgParam->pirAlarm = chns[i].GetUint();
	                    }
	                }
	            }
	        }
		}

		#ifdef _SUPPORT_INT_V3_
        if (in.HasMember("SmartAlarm")) {
            const rapidjson::Value &vsmartAlarm = in["SmartAlarm"];
            if (vsmartAlarm.IsObject()) {
                if (vsmartAlarm.HasMember("ChnFlags")) {
                    const rapidjson::Value &chns = vsmartAlarm["ChnFlags"];
                    if (chns.IsArray()) {
                        for (rapidjson::SizeType i = 0; i < chns.Size(); i++)
                            stPushMsgParam->smartAlarm = chns[i].GetUint();
                    }
                }
            }
        }
		#endif
		
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PUSHMSGPARAM, stPushMsgParam, true);
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setPushSubscribe", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

	void NormalJason::getFtpInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

		//const IpcSysJsonPara::NewFtpParam_t *pstFtpParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewFtpParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		const IpcSysJsonPara::NewFtpParam_t* pstFtpParam = NULL;
		GetStructPtrM(pstFtpParam, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

		std::string ftpIpAddr = pstFtpParam->FtpServer;
        std::string ftpLoginName = pstFtpParam->FtpLoginName;
        std::string ftpLoginPwd = pstFtpParam->FtpLoginPwd;
        std::string picFilePath = pstFtpParam->FilePath;

        spcltmpDom->AddMember("CertPem", "", cltmpAltor);
        spcltmpDom->AddMember("CertPwd", "", cltmpAltor);
        spcltmpDom->AddMember("EncMode", 0, cltmpAltor);
        spcltmpDom->AddMember("UseFtp", pstFtpParam->FtpSwitch, cltmpAltor);
        spcltmpDom->AddMember("FtpIpAddr", ftpIpAddr, cltmpAltor);
        spcltmpDom->AddMember("FtpPort", pstFtpParam->FtpPort, cltmpAltor);
        spcltmpDom->AddMember("FtpLoginName", ftpLoginName, cltmpAltor);
        spcltmpDom->AddMember("FtpLoginPwd", ftpLoginPwd, cltmpAltor);
        spcltmpDom->AddMember("PicResolution", 0, cltmpAltor);
        spcltmpDom->AddMember("PicQulity", 0, cltmpAltor);
        spcltmpDom->AddMember("VideoStreamType", pstFtpParam->VideoStreamType, cltmpAltor);
        spcltmpDom->AddMember("MaxPackInterval", pstFtpParam->TimeInterval, cltmpAltor);
        spcltmpDom->AddMember("FilePath", picFilePath, cltmpAltor);
        spcltmpDom->AddMember("EnNormalVideo", 0, cltmpAltor);
        spcltmpDom->AddMember("PrivateKey", "", cltmpAltor);
        spcltmpDom->AddMember("PrivateKeyPwd", "", cltmpAltor);
        spcltmpDom->AddMember("SendFileSize", 0x7fff, cltmpAltor);
        spcltmpDom->AddMember("ReqTypeMask", pstFtpParam->ReqTypeMask, cltmpAltor);
		spcltmpDom->AddMember("NormalVideoSwitch", pstFtpParam->VideoSwitch, cltmpAltor);
		spcltmpDom->AddMember("PicResolutionIndex", 0, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getFtpInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

	void NormalJason::setFtpInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if(!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setFtpInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

		IpcSysJsonPara::NewFtpParam_t stFtpParam, stFtpParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, stFtpParam);
		rs_memcpy_s(&stFtpParamBp,  sizeof(IpcSysJsonPara::NewFtpParam_t), &stFtpParam,  sizeof(IpcSysJsonPara::NewFtpParam_t));

        BOOST_AUTO(itr, in.FindMember("UseFtp"));
        if(itr != in.MemberEnd() && itr->value.IsInt())
        {
            stFtpParam.FtpSwitch = itr->value.GetInt();
        }

        BOOST_AUTO(itr1, in.FindMember("FtpIpAddr"));
        if(itr1 != in.MemberEnd() && itr1->value.IsString())
        {
			std::string ftpIpAddr = itr1->value.GetString();
            rs_strncpy_s(stFtpParam.FtpServer, sizeof(stFtpParam.FtpServer), ftpIpAddr.c_str(), sizeof(stFtpParam.FtpServer)-1);
        }

        BOOST_AUTO(itr2, in.FindMember("FtpPort"));
        if(itr2 != in.MemberEnd() && itr2->value.IsInt())
        {
            stFtpParam.FtpPort = itr2->value.GetInt();
        }

        BOOST_AUTO(itr3, in.FindMember("FtpLoginName"));
        if(itr3 != in.MemberEnd() && itr3->value.IsString())
        {
			std::string ftpLoginName = itr3->value.GetString();
            rs_strncpy_s(stFtpParam.FtpLoginName, sizeof(stFtpParam.FtpLoginName), ftpLoginName.c_str(), sizeof(stFtpParam.FtpLoginName)-1);
        }

        BOOST_AUTO(itr4, in.FindMember("FtpLoginPwd"));
        if(itr4 != in.MemberEnd() && itr4->value.IsString())
        {
            std::string ftpLoginPwd = itr4->value.GetString();
            rs_strncpy_s(stFtpParam.FtpLoginPwd, sizeof(stFtpParam.FtpLoginPwd), ftpLoginPwd.c_str(), sizeof(stFtpParam.FtpLoginPwd)-1);
        }

        BOOST_AUTO(itr7, in.FindMember("VideoStreamType"));
        if(itr7 != in.MemberEnd() && itr7->value.IsInt())
        {
            stFtpParam.VideoStreamType = itr7->value.GetInt();
        }

        BOOST_AUTO(itr8, in.FindMember("MaxPackInterval"));
        if(itr8 != in.MemberEnd() && itr8->value.IsInt())
        {
        	stFtpParam.TimeInterval = itr8->value.GetInt();
        }

        BOOST_AUTO(itr9, in.FindMember("FilePath"));
        if(itr9 != in.MemberEnd() && itr9->value.IsString())
        {
            std::string picFilePath = itr9->value.GetString();
            rs_strncpy_s(stFtpParam.FilePath, sizeof(stFtpParam.FilePath), picFilePath.c_str(), sizeof(stFtpParam.FilePath)-1);
        }

        BOOST_AUTO(itr10, in.FindMember("NormalVideoSwitch"));
		if(itr10 != in.MemberEnd() && itr10->value.IsInt())
		{
			stFtpParam.VideoSwitch = itr10->value.GetInt();
		}

        BOOST_AUTO(itr11, in.FindMember("ReqTypeMask"));
		if(itr11 != in.MemberEnd() && itr11->value.IsInt())
		{
			stFtpParam.ReqTypeMask = itr11->value.GetInt();
		}

		//const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = NULL;
		GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		//const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
		GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		//const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewEmailParam_t>(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = NULL;
		GetStructPtrM(pstEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		//const IpcSysJsonPara::RtspParam_t *pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
		const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
		GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
		//const IpcSysJsonPara::MulticastParam_t* pstMulticast = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
		const IpcSysJsonPara::MulticastParam_t* pstMulticast = NULL;
		GetStructPtrM(pstMulticast, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

        std::vector<RS_U32> vu32Port;
        RS_BOOL bPortConflict = RS_FALSE;

        vu32Port.push_back(stFtpParam.FtpPort);
        vu32Port.push_back(pstNetGenParam->ClientPort);
        vu32Port.push_back(pstNetGenParam->WebPort);
        vu32Port.push_back(pstNetGenParam->MobilePort);
        vu32Port.push_back(pstHttpsParam->HttpsPort);
        vu32Port.push_back(pstRtspParam->RtspPort);
        vu32Port.push_back(pstEmailParam->Port);
        vu32Port.push_back(pstMulticast->MainMulticastPort);
        vu32Port.push_back(pstMulticast->SubMulticastPort);
        vu32Port.push_back(pstMulticast->MobileMulticastPort);
        vu32Port.push_back(pstMulticast->AudioMulticastPort);
        vu32Port.push_back(pstMulticast->MetadataMulticastPort);
        vu32Port.push_back(ONVIF_ALARM_PORT);

        if(vu32Port.size() > 1)
        {
            std::sort(vu32Port.begin(), vu32Port.end());
            std::vector<RS_U32>::iterator iter = vu32Port.begin();
            do
            {
                if((iter + 1 != vu32Port.end()) && (*iter == *(iter + 1)))
                {
                    bPortConflict = RS_TRUE;
                    break;
                }
            }
            while(++iter != vu32Port.end());
        }

        if(!VALID_PORT(stFtpParam.FtpPort) || (bPortConflict == RS_TRUE))
		{
        	DEBUG("network port error or conflict ...");
            respond_lock lock(m_stRespondLock);
    		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setFtpInfo", NULL};
    		m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

        if (0 != memcmp(&stFtpParamBp, &stFtpParam,sizeof(stFtpParam)))
        {
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, stFtpParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, &stFtpParamBp, &stFtpParam);
        }

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setFtpInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }
	
	void NormalJason::getFtpUpgradeInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        spcltmpDom->SetObject();
        hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

		//const IpcSysJsonPara::FtpUpgradeParam_t *pstFtpUpgrade = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FtpUpgradeParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
		const IpcSysJsonPara::FtpUpgradeParam_t* pstFtpUpgrade = NULL;
		GetStructPtrM(pstFtpUpgrade, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
		const IpcSysJsonPara::FuncSwitch_t* pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

		std::string ftpIpAddr = pstFtpUpgrade->FtpAddr;
        std::string ftpLoginName = pstFtpUpgrade->UserName;
        std::string ftpLoginPwd = pstFtpUpgrade->UserPwd;
        std::string ftpPath = pstFtpUpgrade->FtpPath;
		std::string appVersion = pstFuncSwitch->AppVersion;
		RS_U16 ftpPort = pstFtpUpgrade->FtpPort;


        spcltmpDom->AddMember("FtpIpAddr", ftpIpAddr, cltmpAltor);
        spcltmpDom->AddMember("FtpLoginName", ftpLoginName, cltmpAltor);
        spcltmpDom->AddMember("FtpLoginPwd", ftpLoginPwd, cltmpAltor);
        spcltmpDom->AddMember("FtpPath", ftpPath, cltmpAltor);
		spcltmpDom->AddMember("FtpPort", ftpPort, cltmpAltor);
		spcltmpDom->AddMember("AppVersion", appVersion, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getFtpUpgradeInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

	static RS_U32 HddOverWriteIndexToTime(RS_U32 u32Index)
	{
		RS_U32 u32OverWritePeriod = 0;
		switch(u32Index)
		{
			case 0:
			default:
				u32OverWritePeriod = 0;
				break;
			case 1:
				u32OverWritePeriod = 0;
				break;
			case 2:
				u32OverWritePeriod = 1 * 24; 
				break;
			case 3:
				u32OverWritePeriod = 3 * 24; 
				break;
			case 4:
				u32OverWritePeriod = 7 * 24;
				break;
			case 5:
				u32OverWritePeriod = 14 * 24;
				break;
			case 6:
				u32OverWritePeriod = 30 * 24;
				break;
			case 7:
				u32OverWritePeriod = 90 * 24;
				break;
		}

		return u32OverWritePeriod;
	}

	static void setNetHddParam(boost::shared_ptr<void> p, const hl::json::Value& dat, const char *s)
	{
		DEBUG("OK");

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		enum ModeOption{ OP_Add, OP_SET, OP_DEL, };

		IpcSysJsonPara::NASDeviceInfo_t stDeviceParam, stDeviceParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam);
		rs_memcpy_s(&stDeviceParamBp, sizeof(IpcSysJsonPara::NASDeviceInfo_t), &stDeviceParam, sizeof(IpcSysJsonPara::NASDeviceInfo_t));

		if(dat.HasMember("NetHddParam"))
		{
			hl::json::document hddInfos;
			hddInfos.SetArray();
			hddInfos.CopyFrom(dat["NetHddParam"], hddInfos.GetAllocator());

			for(uint i = 0; i < hddInfos.Size(); i++)
			{
				if(!hddInfos[i].HasMember("Mode"))
					continue;

				 
				int mode = hddInfos[i]["Mode"].GetInt();

				DEBUG("hdd mode value:%d \n", mode);
				if(mode != OP_Add && !hddInfos[i].HasMember("HddIndex"))
					continue;

				switch (mode) {
				case OP_Add:
					{
						bool bCanAdd = false;
						IpcSysJsonPara::NetworkHddInfo_t netHddParam;
						rs_memset_s(&netHddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t), 0, sizeof(IpcSysJsonPara::NetworkHddInfo_t));

						if(hddInfos[i].HasMember("MountType"))
							netHddParam.MountType = hddInfos[i]["MountType"].GetInt();

						if(hddInfos[i].HasMember("MountSize"))
							netHddParam.MountSize = hddInfos[i]["MountSize"].GetInt();

						if(hddInfos[i].HasMember("UserName"))
						{
							rs_strncpy_s(netHddParam.UserName, sizeof(netHddParam.UserName), hddInfos[i]["UserName"].GetString(), sizeof(netHddParam.UserName)-1);
						}
						if(hddInfos[i].HasMember("Password"))
						{
							rs_strncpy_s(netHddParam.Password, sizeof(netHddParam.Password), hddInfos[i]["Password"].GetString(), sizeof(netHddParam.Password)-1);
						}
						if(hddInfos[i].HasMember("MountDir"))
						{
							rs_strncpy_s(netHddParam.MountDir, sizeof(netHddParam.MountDir), hddInfos[i]["MountDir"].GetString(), sizeof(netHddParam.MountDir)-1);
						}
						if(hddInfos[i].HasMember("MountIP")){
							RSStringList strParts = RSString(hddInfos[i]["MountIP"].GetString()).split(".");
							for (int i = 0; i < strParts.size(); i++)
								netHddParam.MountIP[i] = (RS_U8)(strParts[i].toUInt());
						}
						#if 0
						DEBUG("\e[1;33m MountType = %d\e[0m", netHddParam.MountType);
						DEBUG("\e[1;33m MountSize = %d\e[0m", netHddParam.MountSize);
						DEBUG("\e[1;33m UserName = %s\e[0m", netHddParam.UserName);
						DEBUG("\e[1;33m Password = %s\e[0m", netHddParam.Password);
						DEBUG("\e[1;33m MountDir = %s\e[0m", netHddParam.MountDir);
						DEBUG("\e[1;33m MountIP = %d:%d:%d:%d\e[0m", netHddParam.MountIP[0], netHddParam.MountIP[1], \
						netHddParam.MountIP[2], netHddParam.MountIP[3]);
						#endif
						for(int n = 0; n < MAX_NETHDD_NR; n++)
						{
							DEBUG("m_pstSysParm->HddManage.NetHddInfo[%d].Enable :%d\n", n ,
								   stDeviceParam.NetHddInfo[n].Enable);

							if(stDeviceParam.NetHddInfo[n].Enable)
								continue;

							bCanAdd = true;
							rs_memcpy_s(&stDeviceParam.NetHddInfo[n], sizeof(IpcSysJsonPara::NetworkHddInfo_t), &netHddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t));
							stDeviceParam.NetHddInfo[n].Enable = 1;
							break;
						}
						if(!bCanAdd)
							DEBUG("Add network disk hard disk failure, the number exceeds the limit!!!\n");

						break;
					}
				case OP_SET:
					{
						if(!hddInfos[i].HasMember("HddIndex"))
							break;

						int hddIndex = hddInfos[i]["HddIndex"].GetInt() - 1;
						DEBUG("\e[1;36m hddIndex = %d/%d\e[0m", hddIndex, i);
						if(hddIndex < 0 || hddIndex >= MAX_NETHDD_NR)
							break;

						IpcSysJsonPara::NetworkHddInfo_t &netHddParam = stDeviceParam.NetHddInfo[hddIndex];
						if(hddInfos[i].HasMember("MountType"))
							netHddParam.MountType = hddInfos[i]["MountType"].GetInt();

						if(hddInfos[i].HasMember("MountSize"))
							netHddParam.MountSize = hddInfos[i]["MountSize"].GetInt();

						if(hddInfos[i].HasMember("UserName"))
						{
							rs_strncpy_s(netHddParam.UserName, sizeof(netHddParam.UserName), hddInfos[i]["UserName"].GetString(), sizeof(netHddParam.UserName)-1);
						}
						if(hddInfos[i].HasMember("Password"))
						{
							rs_strncpy_s(netHddParam.Password, sizeof(netHddParam.Password), hddInfos[i]["Password"].GetString(), sizeof(netHddParam.Password)-1);
						}
						if(hddInfos[i].HasMember("MountDir"))
						{
							rs_strncpy_s(netHddParam.MountDir, sizeof(netHddParam.MountDir), hddInfos[i]["MountDir"].GetString(), sizeof(netHddParam.MountDir)-1);
						}
						if(hddInfos[i].HasMember("MountIP")){
							in_addr_t addr = inet_addr(hddInfos[i]["MountIP"].GetString());
							rs_memcpy_s(netHddParam.MountIP, sizeof(netHddParam.MountIP), &addr, sizeof(netHddParam.MountIP));
						}
						#if 0
						DEBUG("\e[1;32m MountType = %d\e[0m", netHddParam.MountType);
						DEBUG("\e[1;32m MountSize = %d\e[0m", netHddParam.MountSize);
						DEBUG("\e[1;32m UserName = %s\e[0m", netHddParam.UserName);
						DEBUG("\e[1;32m Password = %s\e[0m", netHddParam.Password);
						DEBUG("\e[1;32m MountDir = %s\e[0m", netHddParam.MountDir);
						DEBUG("\e[1;32m MountIP = %d:%d:%d:%d\e[0m", netHddParam.MountIP[0], netHddParam.MountIP[1], \
						netHddParam.MountIP[2], netHddParam.MountIP[3]);
						#endif
						break;
					}
				case OP_DEL:
					{
						if(!hddInfos[i].HasMember("HddIndex"))
							break;

						int hddIndex = hddInfos[i]["HddIndex"].GetInt() - 1;
						if(hddIndex < 0 || hddIndex >= MAX_NETHDD_NR)
							break;

						rs_memset_s(&stDeviceParam.NetHddInfo[hddIndex], sizeof(IpcSysJsonPara::NetworkHddInfo_t), 0, sizeof(IpcSysJsonPara::NetworkHddInfo_t));
						break;
					}
				default:
					break;
				}
			}
		}

		/* check param same or not */
		for(int m = 0; m < MAX_NETHDD_NR; m++){
			bool IPSame = false;
			bool dirSame = true;

			if(!stDeviceParam.NetHddInfo[m].Enable)
				continue;

			for(int n = m + 1; n < MAX_NETHDD_NR; n++){
				if(stDeviceParam.NetHddInfo[n].Enable && stDeviceParam.NetHddInfo[m].Enable){

					IPSame = !memcmp(&stDeviceParam.NetHddInfo[m].MountIP,
									 &stDeviceParam.NetHddInfo[n].MountIP,
									 sizeof(stDeviceParam.NetHddInfo[m].MountIP));

					RSStringList pNodes = RSString(stDeviceParam.NetHddInfo[m].MountDir).split("/");
					RSStringList sNodes = RSString(stDeviceParam.NetHddInfo[n].MountDir).split("/");

					DEBUG("%d:%d  ipsame:%d \n", m, n, IPSame);

					for(int i = 0; i < rsMin(pNodes.size(), sNodes.size()); i++){
						if(pNodes[i] != sNodes[i]){
							dirSame = false;
							break;
						}
					}
				}

				if(IPSame && dirSame)
				{
					DEBUG("IPSame && dirSame error!\n");
                    respond_lock lock(m_stRespondLock);
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setHddInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return;
				}
			}
		}

		if(memcmp(&stDeviceParam, &stDeviceParamBp, sizeof(IpcSysJsonPara::NASDeviceInfo_t)) != 0)
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NAS_DEVICE, &stDeviceParamBp, &stDeviceParam);
		}

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setHddInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void setNoramlHddParm(boost::shared_ptr<void> p, const hl::json::Value& dat, const char *s)
	{
		DEBUG("OK");

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		enum ModeOption{ OP_Add, OP_SET, OP_DEL, };

		IpcSysJsonPara::StorageDevParam_t stStorageParam, stStorageParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, stStorageParam);
		rs_memcpy_s(&stStorageParamBp, sizeof(IpcSysJsonPara::StorageDevParam_t), &stStorageParam, sizeof(IpcSysJsonPara::StorageDevParam_t));

		if(dat.HasMember("OverWrite"))
			stStorageParam.OverWriteSwitch = dat["OverWrite"].GetInt();

		if(dat.HasMember("OverWritePeriod"))
			stStorageParam.OverWritePeriod = HddOverWriteIndexToTime(dat["OverWrite"].GetInt());

		if(memcmp(&stStorageParam, &stStorageParamBp, sizeof(IpcSysJsonPara::StorageDevParam_t)) != 0)
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, stStorageParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STORAGE_DEVICE, &stStorageParamBp, &stStorageParamBp);
		}

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setHddInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void deleteHddParam(boost::shared_ptr<void> p, const hl::json::Value& dat, const char *s)
	{
		DEBUG("OK");

		IpcSysJsonPara::NASDeviceInfo_t stDeviceParam, stDeviceParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam);
		rs_memcpy_s(&stDeviceParamBp, sizeof(IpcSysJsonPara::NASDeviceInfo_t), &stDeviceParam, sizeof(IpcSysJsonPara::NASDeviceInfo_t));

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		#if defined(_SUPPORT_NETHDD_)

		if(dat.HasMember("DeleteHddParam"))
		{
			hl::json::document hddInfos;
			hddInfos.SetObject();
			hddInfos.CopyFrom(dat["DeleteHddParam"], hddInfos.GetAllocator());

			if(hddInfos.HasMember("HddType"))
			{
				int hddIndex = hddInfos["HddIndex"].GetInt() - 1;
				if(hddIndex >= 0 && hddIndex < MAX_NETHDD_NR)
				{
					rs_memset_s(&stDeviceParam.NetHddInfo[hddIndex], sizeof(IpcSysJsonPara::NetworkHddInfo_t), 0, sizeof(IpcSysJsonPara::NetworkHddInfo_t));
				}
			}
		}
		#endif

		if(memcmp(&stDeviceParam, &stDeviceParamBp, sizeof(IpcSysJsonPara::NASDeviceInfo_t)) != 0)
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stDeviceParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NAS_DEVICE, &stDeviceParamBp, &stDeviceParam);
		}

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setHddInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getHddInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		enum _HDD_TYPE_E
		{
			HDD_NONE = 0,
			HDD_NORMAL,
			HDD_ESATA,
			HDD_SD,
			HDD_USB,
			HDD_NETWORK,
			HDD_RAID,
			HDD_TYPE_ALL
		};

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		 if(CHddManage::Instance()->GetFormatFlag())
		{
			DEBUG("Disk is being formating, please wait ....");
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getHddInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

	    hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();
		hl::json::Value hddInfoList(hl::json::kArrayType);

		//const IpcSysJsonPara::StorageDevParam_t* pStorageDev = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::StorageDevParam_t>(IpcSysJsonPara::TYPE_STORAGE_DEVICE);
		const IpcSysJsonPara::StorageDevParam_t* pStorageDev = NULL;
		GetStructPtrM(pStorageDev, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
		#if defined(_SUPPORT_NETHDD_)
		//const IpcSysJsonPara::NASDeviceInfo_t *pstNASDev = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NASDeviceInfo_t>(IpcSysJsonPara::TYPE_NAS_DEVICE);
		const IpcSysJsonPara::NASDeviceInfo_t* pstNASDev = NULL;
		GetStructPtrM(pstNASDev, IpcSysJsonPara::NASDeviceInfo_t, IpcSysJsonPara::TYPE_NAS_DEVICE);
		#endif
		spcltmpDom->AddMember("OverWrite", pStorageDev->OverWriteSwitch, allocator);
		spcltmpDom->AddMember("ESataRecEnable", 0, allocator);
		spcltmpDom->AddMember("OverWritePeriod", pStorageDev->OverWritePeriod, allocator);

		RS_U64 u64TotalSize = 0, u64FreeSpace = 0, u64FreeTime = 0, u64TotalTime = 0;
		RS_S32 s32Active = -1;

		HDD_STATE_E enState = HDDS_NONE;

		for(RS_S32 i = 0; i < CHddManage::Instance()->GetMaxHddNum(); i++)
		{
			CHddManage::Instance()->GetHddStateInfo(i, &enState, &u64TotalSize, &u64TotalTime, &u64FreeSpace, &u64FreeTime, &s32Active);

			if(enState == HDDS_NONE)
			{
				continue;
			}

			hl::json::Value hddInfo(hl::json::kObjectType);
			hddInfo.SetObject();

			hddInfo.AddMember("HddIndex",	  i,		allocator);
			hddInfo.AddMember("HddState",	  enState,	allocator);
			hddInfo.AddMember("HddInRecord",	s32Active,	allocator);
			#ifdef _UI_5_0_
			hddInfo.AddMember("HddTotalSize", (uint64_t)u64TotalSize >> 20, allocator);	
			hddInfo.AddMember("HddFreeSize",  (uint64_t)u64FreeSpace >> 20,  allocator);
			hddInfo.AddMember("HddTotalRecordTime",	(uint64_t)u64TotalTime,  allocator);	
			hddInfo.AddMember("HddFreeRecordTime",	(uint64_t)u64FreeTime,  allocator);
			#else
			hddInfo.AddMember("HddTotalSize", (uint64_t)u64TotalSize >> 10, allocator);	
			hddInfo.AddMember("HddFreeSize",  (uint64_t)u64FreeSpace >> 10,  allocator);
			hddInfo.AddMember("HddTotalRecordTime",	(uint64_t)u64TotalTime/3600,  allocator);	
			hddInfo.AddMember("HddFreeRecordTime",	(uint64_t)u64FreeTime/3600,  allocator);
			#endif

			hddInfo.AddMember("CanFormat", 1, allocator);
			if(i < MAX_HDD_NUM)
			{
				hddInfo.AddMember("HddType", (RS_S32)HDD_SD, allocator);
				hddInfo.AddMember("CanEdit", 0, allocator);
				hddInfo.AddMember("CanDelete", 0, allocator);
			}
			#if defined(_SUPPORT_NETHDD_)
			else
			{
				hddInfo.AddMember("HddType", (RS_S32)HDD_NETWORK, allocator);
				hddInfo.AddMember("CanEdit", 1, allocator);
				hddInfo.AddMember("CanDelete", 1, allocator);

				const IpcSysJsonPara::NetworkHddInfo_t &netHddParm = pstNASDev->NetHddInfo[i-1];

				if(!netHddParm.Enable)
					continue;

				hl::json::Value hddParam(hl::json::kObjectType);
				hddParam.SetObject();

				char addr[32] = { 0 };
				rs_sprintf_s(addr, sizeof(addr), "%d.%d.%d.%d", netHddParm.MountIP[0], netHddParm.MountIP[1],
												netHddParm.MountIP[2], netHddParm.MountIP[3]);

				hddParam.AddMember("HddIndex",	  i,		allocator);
				hddParam.AddMember("Enable",	netHddParm.Enable,	  allocator);
				hddParam.AddMember("MountType", netHddParm.MountType, allocator);
				hddParam.AddMember("UserName",	std::string(netHddParm.UserName), allocator);
				hddParam.AddMember("Password",	std::string(netHddParm.Password), allocator);
				hddParam.AddMember("MountIP",	std::string(addr), allocator);
				hddParam.AddMember("MountDir",	std::string(netHddParm.MountDir), allocator);
				hddParam.AddMember("MountSize", netHddParm.MountSize, allocator);
				hddInfo.AddMember("NetHddParam", hddParam, allocator);
			}
			#endif
			hddInfoList.PushBack(hddInfo, allocator);
		}

		spcltmpDom->AddMember("HddInfos", hddInfoList, allocator);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getHddInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setHddInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		#ifdef _SUPPORT_NETHDD_
		if(in.HasMember("NetHddParam"))
		{
			return setNetHddParam(p, in, s);
		}

		if(in.HasMember("DeleteHddParam"))
		{
			return deleteHddParam(p, in, s);
		}
		#endif

		return setNoramlHddParm(p, in, s);
	}

	void NormalJason::testHddInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		#if defined(_SUPPORT_NETHDD_)
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		hl::json::document hddInfos;
		hddInfos.SetArray();
		hddInfos.CopyFrom(in["TestHddParam"], hddInfos.GetAllocator());

		IpcSysJsonPara::NetworkHddInfo_t hddParam;
		rs_memset_s(&hddParam, sizeof(IpcSysJsonPara::NetworkHddInfo_t), 0, sizeof(IpcSysJsonPara::NetworkHddInfo_t));

		if(hddInfos.HasMember("Enable"))
			hddParam.Enable = hddInfos["Enable"].GetInt();

		if(hddInfos.HasMember("MountType"))
			hddParam.MountType = hddInfos["MountType"].GetInt();

		if(hddInfos.HasMember("MountSize"))
			hddParam.MountSize = hddInfos["MountSize"].GetInt();

		if(hddInfos.HasMember("UserName"))
		{
			rs_strncpy_s(hddParam.UserName, sizeof(hddParam.UserName), hddInfos["UserName"].GetString(), sizeof(hddParam.UserName)-1);
		}
		if(hddInfos.HasMember("Password"))
		{
			rs_strncpy_s(hddParam.Password, sizeof(hddParam.Password), hddInfos["Password"].GetString(), sizeof(hddParam.Password)-1);
		}
		if(hddInfos.HasMember("MountDir"))
		{
			rs_strncpy_s(hddParam.MountDir, sizeof(hddParam.MountDir), hddInfos["MountDir"].GetString(), sizeof(hddParam.MountDir)-1);
		}
		if(hddInfos.HasMember("MountIP"))
		{
			RSStringList strParts = RSString(hddInfos["MountIP"].GetString()).split(".");
			for (int i = 0; i < strParts.size(); i++)
				hddParam.MountIP[i] = (RS_U8)(strParts[i].toUInt());
		}

		int result = NasManage::Instance()->NasTest(&hddParam) == 1? 1 : 0;
		spcltmpDom->AddMember("result", result, spcltmpDom->GetAllocator());

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, result, "HDD_TestNetHdd", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		#endif
	}

	static void *formatHddThread(void *param)
	{
		prctl(PR_SET_NAME, (unsigned long)"formatHddThread", 0,0,0);
		HDD_FORMAT_PARAM_S* pstFormatHdd = (HDD_FORMAT_PARAM_S*)param;
		MainThread* pMainThread = (MainThread*)pstFormatHdd->data;
		CHddManage::Instance()->FormatHddThreadBody(pstFormatHdd);
		return NULL;
	}

	static void formatHddresult(boost::shared_ptr<void> p, boost::shared_ptr<HDD_FORMAT_PARAM_S> param)
	{
		DEBUG("OK");

		HDD_FORMAT_PARAM_S *pstFormatHdd = param.get();

		if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE ||\
		   CHddManage::Instance()->GetFormatFlag() == RS_TRUE ||\
		   CRecordManage::Instance() == NULL)
        {
            AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
            spcltmpDom->SetObject();
            spcltmpDom->AddMember("process", 0, spcltmpDom->GetAllocator());
            spcltmpDom->AddMember("status", 2, spcltmpDom->GetAllocator());
            respond_lock lock(m_stRespondLock);
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "HDD_FormatHdd", NULL};
            m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

		CHddManage::Instance()->SetFormatFlag(RS_TRUE);
		MainThread::Instance()->StopRecordThread();
	#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
		CloudController::block();
	#endif

#if defined(_SUPPORT_INT_V3_) 
		if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
		{
			if(AIDBEngine::self() != NULL)
			{
				AIDBEngine::self()->stop();
			}
		}
#endif

		CreateDetachedThread(intf_buff::formatHddThread, (void *)pstFormatHdd);

		int formatProcess = 0;
		while (pstFormatHdd->State != HDD_FORMAT_STATE_COMPLETED)
		{
			AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
			spcltmpDom->SetObject();
			if(formatProcess < 96)
			{
				formatProcess += 6;
				spcltmpDom->AddMember("process", formatProcess, spcltmpDom->GetAllocator());
				spcltmpDom->AddMember("status", 1, spcltmpDom->GetAllocator());
                respond_lock lock(m_stRespondLock);
				NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "HDD_FormatHdd", NULL};
				m_ltNetRespond.push_back(sttmpNetRes);
			}

			DEBUG("sd card formating please wait...\n");
			mSleep(500);
		}

		RS_S32 s32Index;
		for(s32Index = 0; s32Index < CHddManage::Instance()->GetMaxHddNum(); s32Index++)
		{
			if(CHK_BIT_UNINT(&pstFormatHdd->HddBitmap, s32Index)) break;
		}

		if(pstFormatHdd->Result[s32Index] == HFR_OK)
		{
			DEBUG("Hdd format OK!\n");
		}
		else
		{
			DEBUG("Hdd format failed, ret = %d paramIndex:%d!\n", pstFormatHdd->Result[s32Index], s32Index);
		}

		if(pIpcJParmManage().getFuncSwitch()->LogEnable)
		{
			IpcLog_t stLog{};
			stLog.MainType = LOG_STORAGE;
			stLog.SubType = STOR_FORMAT;
			stLog.Operation = STORAGE_FORMAT;
			stLog.LogInfo.StorageLog.HddID = pstFormatHdd->HddBitmap;
			stLog.LogInfo.StorageLog.Result = (pstFormatHdd->Result[s32Index] == HFR_OK) ? 0 : -1;
			Log::Instance()->WriteLog(stLog);
		}

		CHddManage::Instance()->InitHddManage();
		CRecordManage::Instance()->ResetHdd();
		CHddManage::Instance()->SetFormatFlag(RS_FALSE);
		MainThread::Instance()->StartRecordThread();

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		spcltmpDom->AddMember("process", 100, spcltmpDom->GetAllocator());
		spcltmpDom->AddMember("status", pstFormatHdd->Result[s32Index] == HFR_OK? 0 : 2, spcltmpDom->GetAllocator());

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "HDD_FormatHdd", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::formatHddHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		hl::json::document hddInfos;
		hddInfos.SetArray();
		hddInfos.CopyFrom(in["FormatHdd"], hddInfos.GetAllocator());

		HDD_FORMAT_PARAM_S stHDDFormat;
		rs_memset_s(&stHDDFormat, sizeof(HDD_FORMAT_PARAM_S), 0, sizeof(HDD_FORMAT_PARAM_S));
		stHDDFormat.UserInfo = NULL;
		stHDDFormat.State = HDD_FORMAT_STATE_FORMATTING;
		if(hddInfos.HasMember("HddIndex") && hddInfos.HasMember("HddType"))
		{
			stHDDFormat.HddBitmap = 0x1 << hddInfos["HddIndex"].GetInt();
			stHDDFormat.HddType = (RS_U8)hddInfos["HddType"].GetInt();
		}
		else
		{
			stHDDFormat.HddBitmap = 0x1 << 0;
			stHDDFormat.HddType = 3;	//HDD_SD
		}

		stHDDFormat.data = (RS_VOID*)MainThread::Instance();

		boost::shared_ptr<HDD_FORMAT_PARAM_S> param(boost::make_shared<HDD_FORMAT_PARAM_S>());
		rs_memcpy_s(param.get(), sizeof(HDD_FORMAT_PARAM_S), &stHDDFormat, sizeof(HDD_FORMAT_PARAM_S));
	#ifdef USE_IOSERVICE_POOL
		IoSThreadPool::async_call(std::bind(formatHddresult, p, param));
	#else
		async_worker::async_call(std::bind(formatHddresult, p, param));
	#endif
	}

#ifdef _SUPPORT_DDNS_
	void NormalJason::getDdnsInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

		//const IpcSysJsonPara::DdnsParam_t* pstDdns = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DdnsParam_t>(IpcSysJsonPara::TYPE_NETWORK_DDNS);
		const IpcSysJsonPara::DdnsParam_t* pstDdns = NULL;
		GetStructPtrM(pstDdns, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);
		//const IpcSysJsonPara::KeyParam_t* pstkeyParam =	pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pstkeyParam = NULL;
		GetStructPtrM(pstkeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);	
		//const IpcSysJsonPara::P2PParam_t* pstP2PParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::P2PParam_t>(IpcSysJsonPara::TYPE_NETWORK_P2P);
		const IpcSysJsonPara::P2PParam_t* pstP2PParam = NULL;
		GetStructPtrM(pstP2PParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);

		std::string hostName;
		std::string userName;
		std::string userPW;

		if(pstDdns->ServerAddr[0] == URMETDDNS2)
		{
			hostName = "URMET";
			userName = "URMET";
			userPW   = "URMET";
		}
		else
		{
			hostName = pstDdns->HostName;
			userName = pstDdns->UserName;
			userPW   = pstDdns->Password;
		}

		spcltmpDom->AddMember("HostName", hostName, cltmpAltor);
		spcltmpDom->AddMember("UserName", userName, cltmpAltor);
		spcltmpDom->AddMember("UserPW", userPW, cltmpAltor);

		std::string ddnsId;
		if(pstDdns->ServerAddr[0] == URMETDDNS2)
		{
			ddnsId = pstkeyParam->ServiceID;
		}
		else
		{
			ddnsId = pstkeyParam->ServiceIDEx;
		}

		spcltmpDom->AddMember("DDNSID", ddnsId, cltmpAltor);

		std::string p2pKeyID = pstP2PParam->Uid;
		spcltmpDom->AddMember("P2pKeyID", p2pKeyID, cltmpAltor);

		spcltmpDom->AddMember("DDNSUseFlag", pstDdns->DDNSUseFlag, cltmpAltor);
		spcltmpDom->AddMember("extendDDNS", pstDdns->extendDDNS, cltmpAltor);
		spcltmpDom->AddMember("ServerAddr", pstDdns->ServerAddr[0], cltmpAltor);
		spcltmpDom->AddMember("UseDDNS", pstDdns->DdnsSwitch, cltmpAltor);
		spcltmpDom->AddMember("StructSize", sizeof(RSNet_DDNSSet_t), cltmpAltor);
		spcltmpDom->AddMember("CommaxUseLoginFlag", pstDdns->CommaxUseLoginFlag, cltmpAltor);
		spcltmpDom->AddMember("IpType", 0, cltmpAltor);
		spcltmpDom->AddMember("Url", 0, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getDdnsInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setDdnsInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if(!in.IsObject())
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setDdnsInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::DdnsParam_t stDdnsParam, stDdnsParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_DDNS, stDdnsParam);
		rs_memcpy_s(&stDdnsParamBp, sizeof(IpcSysJsonPara::DdnsParam_t), &stDdnsParam, sizeof(IpcSysJsonPara::DdnsParam_t));

		BOOST_AUTO(itr, in.FindMember("HostName"));
		if(itr != in.MemberEnd() && itr->value.IsString())
		{
			std::string hostName = itr->value.GetString();
			rs_memcpy_s(stDdnsParam.HostName, sizeof(stDdnsParam.HostName), hostName.c_str(), sizeof(stDdnsParam.HostName));
		}

		BOOST_AUTO(itr1, in.FindMember("UserName"));
		if(itr1 != in.MemberEnd() && itr1->value.IsString())
		{
			std::string userName = itr1->value.GetString();
			rs_memcpy_s(stDdnsParam.UserName, sizeof(stDdnsParam.UserName), userName.c_str(), sizeof(stDdnsParam.UserName));
		}

		BOOST_AUTO(itr2, in.FindMember("UserPW"));
		if(itr2 != in.MemberEnd() && itr2->value.IsString())
		{
			std::string userPW = itr2->value.GetString();
			rs_memcpy_s(stDdnsParam.Password, sizeof(stDdnsParam.Password), userPW.c_str(), sizeof(stDdnsParam.Password));
		}

		BOOST_AUTO(itr3, in.FindMember("DDNSUseFlag"));
		if(itr3 != in.MemberEnd() && itr3->value.IsInt())
		{
			stDdnsParam.DDNSUseFlag = itr3->value.GetInt();
		}

		BOOST_AUTO(itr4,in.FindMember("extendDDNS"));
		if(itr4 != in.MemberEnd() && itr4->value.IsInt())
		{
			stDdnsParam.extendDDNS = itr4->value.GetInt();
		}

		BOOST_AUTO(itr5, in.FindMember("ServerAddr"));
		if(itr5 != in.MemberEnd() && itr5->value.IsInt())
		{
			stDdnsParam.ServerAddr[0] = itr5->value.GetInt();
		}

		BOOST_AUTO(itr6, in.FindMember("UseDDNS"));
		if(itr6 != in.MemberEnd() && itr6->value.IsInt())
		{
			stDdnsParam.DdnsSwitch = itr6->value.GetInt();
		}

		BOOST_AUTO(itr7, in.FindMember("CommaxUseLoginFlag"));
		if(itr7 != in.MemberEnd() && itr7->value.IsInt())
		{
			stDdnsParam.CommaxUseLoginFlag = itr7->value.GetInt();
		}

		if (0 != memcmp(&stDdnsParamBp, &stDdnsParam, sizeof(IpcSysJsonPara::DdnsParam_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_DDNS, stDdnsParam, true);
		}

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setDdnsInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::DDNSTestInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		RS_S32 s32RetVal = NetInterface::Instance()->GetParamAdapter()->m_pRsPrivate->DDNSTest();
		spcltmpDom->AddMember("RetMsg", "", spcltmpDom->GetAllocator());
		spcltmpDom->AddMember("RetVal", s32RetVal, spcltmpDom->GetAllocator());

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "DDNS_TestInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
#endif

	void NormalJason::getLiveConfigInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
	    hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

		//const IpcSysJsonPara::OSDParam_t (*pstOsdParam)[MAX_OSD_NUM] = (const IpcSysJsonPara::OSDParam_t (*)[MAX_OSD_NUM])pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OSDParam_t>(IpcSysJsonPara::TYPE_LIVE_OSD);
		const IpcSysJsonPara::OSDParam_t (*pstOsdParam)[MAX_OSD_NUM] = NULL;
		GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
		//const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pstSysGenParam = NULL;
		GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		//const IpcSysJsonPara::CameraParam_t *pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
		GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

	    hl::json::Value cltmpVal1(hl::json::kArrayType);
	    for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
	    {
	        hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("ChannelMask", i, cltmpAltor);

#ifdef SUPPORT_MULITEDITABLE_OSD
			{
				hl::json::Value cltmpVal3(hl::json::kArrayType);
		        RS_S32 s32OsdNameNum = 0;
				for(RS_S32 s32Type = OSD_CHN_NAME; (s32Type < OSD_CHN_GPS) && (s32OsdNameNum < EDITABLE_OSD_NUM); s32Type++)
				{
                    hl::json::Value cltmpVal4(hl::json::kObjectType);
					if(s32Type == OSD_CHN_ALARM)	continue;	// skip OSD_CHN_ALARM

					cltmpVal4.AddMember("id", s32OsdNameNum, cltmpAltor);
					cltmpVal4.AddMember("show", (pstOsdParam[i][s32Type].OSDSwitch == SWITCH_ON) ? 1 : 0, cltmpAltor);
					cltmpVal4.AddMember("text", std::string(pstOsdParam[i][s32Type].Content), cltmpAltor);
					{
                        hl::json::Value cltmpVal5(hl::json::kObjectType);
                        cltmpVal5.AddMember("x", pstOsdParam[i][s32Type].Rect.X, cltmpAltor);
                        cltmpVal5.AddMember("y", pstOsdParam[i][s32Type].Rect.Y, cltmpAltor);
                        cltmpVal4.AddMember("pos", cltmpVal5, cltmpAltor);
					}

					cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					s32OsdNameNum++;
				}
				cltmpVal2.AddMember("osd_nameArr", cltmpVal3, cltmpAltor);
			}

            /* unused param */
			{
                cltmpVal2.AddMember("ChnNamePosX", 0, cltmpAltor);
                cltmpVal2.AddMember("ChnNamePosY", 0, cltmpAltor);
                cltmpVal2.AddMember("ChnNamePosX2", 0, cltmpAltor);
                cltmpVal2.AddMember("ChnNamePosY2", 0, cltmpAltor);
                cltmpVal2.AddMember("ShowChnNameFlag", 0, cltmpAltor);
                cltmpVal2.AddMember("ShowChnNameFlag2", 0, cltmpAltor);
                cltmpVal2.AddMember("ChnName", "", cltmpAltor);
                cltmpVal2.AddMember("ChnName2", "", cltmpAltor);
                cltmpVal2.AddMember("ChnName2Enable", 0, cltmpAltor);
			}
#else
            {
                cltmpVal2.AddMember("ChnNamePosX", pstOsdParam[i][OSD_CHN_NAME].Rect.X, cltmpAltor);
                cltmpVal2.AddMember("ChnNamePosY", pstOsdParam[i][OSD_CHN_NAME].Rect.Y, cltmpAltor);
                cltmpVal2.AddMember("ChnNamePosX2", pstOsdParam[i][OSD_CHN_NAME1].Rect.X, cltmpAltor);
                cltmpVal2.AddMember("ChnNamePosY2", pstOsdParam[i][OSD_CHN_NAME1].Rect.Y, cltmpAltor);
                cltmpVal2.AddMember("ShowChnNameFlag", pstOsdParam[i][OSD_CHN_NAME].OSDSwitch, cltmpAltor);
                cltmpVal2.AddMember("ShowChnNameFlag2", pstOsdParam[i][OSD_CHN_NAME1].OSDSwitch, cltmpAltor);
                cltmpVal2.AddMember("ChnName", std::string(pstOsdParam[i][OSD_CHN_NAME].Content), cltmpAltor);
                cltmpVal2.AddMember("ChnName2", std::string(pstOsdParam[i][OSD_CHN_NAME1].Content), cltmpAltor);
                cltmpVal2.AddMember("ChnName2Enable", 0, cltmpAltor);
            }
#endif

			cltmpVal2.AddMember("FlickerCtrl", pstCamera->FlickerCtrl, cltmpAltor);
			cltmpVal2.AddMember("Transparent", pstOsdParam[i][OSD_PREVIEW_TIME].Alpha, cltmpAltor);
			cltmpVal2.AddMember("DateTimePos_X", pstOsdParam[i][OSD_PREVIEW_TIME].Rect.X, cltmpAltor);
			cltmpVal2.AddMember("DateTimePos_Y", pstOsdParam[i][OSD_PREVIEW_TIME].Rect.Y, cltmpAltor);
			cltmpVal2.AddMember("PreviewTimeFlag", (pstOsdParam[i][OSD_PREVIEW_TIME].OSDSwitch == SWITCH_ON) ? 1 : 0, cltmpAltor);
			cltmpVal2.AddMember("TimeMode", pstSysGenParam->TimeMode, cltmpAltor);
			cltmpVal2.AddMember("DateMode", pstSysGenParam->DateMode, cltmpAltor);
			cltmpVal2.AddMember("WaterMark", ((pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_SWANN) ? \
											pstSysGenParam->WatermarkSwitch : 0), cltmpAltor);
			cltmpVal2.AddMember("WaterMaskPosX", pstOsdParam[i][OSD_CHN_PIC].Rect.X, cltmpAltor);
			cltmpVal2.AddMember("WaterMaskPosY", pstOsdParam[i][OSD_CHN_PIC].Rect.Y, cltmpAltor);

            /* unused param */
            {
                cltmpVal2.AddMember("Covert", 0, cltmpAltor);
                cltmpVal2.AddMember("DisplayRule", 0, cltmpAltor);
                cltmpVal2.AddMember("RecTimeFlag", 0, cltmpAltor);
                cltmpVal2.AddMember("AHD_QESwitch", 0, cltmpAltor);
                cltmpVal2.AddMember("NewOsdLenEnable", 0, cltmpAltor);
                cltmpVal2.AddMember("NewChNameStrlen", 0, cltmpAltor);
                cltmpVal2.AddMember("NewNameFlag", 0, cltmpAltor);
                cltmpVal2.AddMember("NewChName", "", cltmpAltor);
                cltmpVal2.AddMember("Protocol", 0, cltmpAltor);
                cltmpVal2.AddMember("ShowLiveFpsFlag", 0, cltmpAltor);
                cltmpVal2.AddMember("ShowCarNumFlag", 0, cltmpAltor);
                cltmpVal2.AddMember("ShowGPSFlag", 0, cltmpAltor);
                cltmpVal2.AddMember("ShowSpeedFlag", 0, cltmpAltor);
                cltmpVal2.AddMember("MulitRowOsdPosX", 0, cltmpAltor);
                cltmpVal2.AddMember("MulitRowOsdPosY", 0, cltmpAltor);
                cltmpVal2.AddMember("DateTimePosX", 0, cltmpAltor);
                cltmpVal2.AddMember("DateTimePosY", 0, cltmpAltor);
                {
                    hl::json::Value cltmpVal3(hl::json::kArrayType);
                    for(RS_S32 j = 0; j < 11; j++)
                        cltmpVal3.PushBack("", cltmpAltor);
                    cltmpVal2.AddMember("MulitRowOsdContent", cltmpVal3, cltmpAltor);
                }
                cltmpVal2.AddMember("ShowMulitRowOsdEnable", 0, cltmpAltor);
                cltmpVal2.AddMember("ShowMulitRowOsdFlag", 0, cltmpAltor);
                cltmpVal2.AddMember("TypeAlignment", 0, cltmpAltor);
                cltmpVal2.AddMember("FontSize", 0, cltmpAltor);
                {
                    hl::json::Value cltmpVal3(hl::json::kArrayType);
                    for(RS_S32 j = 0; j < 9; j++)
                        cltmpVal3.PushBack("", cltmpAltor);
                    cltmpVal2.AddMember("MulitRowOsdContent2", cltmpVal3, cltmpAltor);
                }
                cltmpVal2.AddMember("fgAlpha", 0, cltmpAltor);
                cltmpVal2.AddMember("ShowDateTimeFlag", 0, cltmpAltor);
                {
                    hl::json::Value cltmpVal3(hl::json::kArrayType);
                    for(RS_S32 j = 0; j < 4; j++)
                    {
                        hl::json::Value cltmpVal4(hl::json::kArrayType);
                        for(RS_S32 k = 0; k < 4; k++)
                            cltmpVal4.PushBack(0x0, cltmpAltor);
                        cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
                    }
                    cltmpVal2.AddMember("ColorArr", cltmpVal3, cltmpAltor);
                }
            }

			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
	    }

	    spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getLiveConfig", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setLiveConfigInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
	    AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

		IpcSysJsonPara::OSDParam_t stOsdPram[MAX_CHN_NUM][MAX_OSD_NUM];
		IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM], stCameraBp[MAX_CHN_NUM];
		IpcSysJsonPara::CameraParam_t stCameraNight[MAX_CHN_NUM], stCameraNightBp[MAX_CHN_NUM];
		IpcSysJsonPara::MainStreamParam_t stMainStream[MAX_CHN_NUM], stMainStreamBp[MAX_CHN_NUM];
		IpcSysJsonPara::SubStreamParam_t stSubStream[MAX_CHN_NUM];
		IpcSysJsonPara::MobileStreamParam_t stMobileStream[MAX_CHN_NUM];
		IpcSysJsonPara::SysGeneralParam_t stSysGenParam;

		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdPram);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNight);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStream);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStream);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam);

		rs_memcpy_s(stCameraBp, sizeof(stCamera), stCamera, sizeof(stCamera));
		rs_memcpy_s(stCameraNightBp, sizeof(stCameraNight), stCameraNight, sizeof(stCameraNight));
		rs_memcpy_s(stMainStreamBp, sizeof(stMainStream), stMainStream, sizeof(stMainStream));

	    if(in.HasMember("Channel"))
	    {
	        hl::json::document cltmpDomSplit;
	        cltmpDomSplit.SetArray();
	        cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
	        for (RS_U32 i = 0; i < cltmpDomSplit.Size() && i < MAX_CHN_NUM; ++i)
	        {
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				if(cltmpVal1.HasMember("ChannelMask") && cltmpVal1["ChannelMask"].IsInt())
                    itmpChn = cltmpVal1["ChannelMask"].GetInt();

#ifdef SUPPORT_MULITEDITABLE_OSD
                if(cltmpVal1.HasMember("osd_nameArr"))
                {
                    hl::json::document cltmpDomSplit1;
                    cltmpDomSplit1.SetArray();
                    cltmpDomSplit1.CopyFrom(cltmpVal1["osd_nameArr"], cltmpDomSplit1.GetAllocator());
                    for(RS_U32 j = 0; j < cltmpDomSplit1.Size(); ++j)
                    {
                        RS_U32 itmpID = 0xff;
                        const hl::json::Value &cltmpVal2 = cltmpDomSplit1[j];
                        if(cltmpVal2.HasMember("id") && cltmpVal2["id"].IsInt())
                            itmpID = cltmpVal2["id"].GetInt();

                        if(itmpID == cltmpDomSplit1.Size() - 1)
                        {
                            itmpID += 2;
                        }
                        else
                        {
                            itmpID += 1;
                        }

                        if(cltmpVal2.HasMember("show") && cltmpVal2["show"].IsInt())
                            stOsdPram[itmpChn][itmpID].OSDSwitch = cltmpVal2["show"].GetInt();

                        if(cltmpVal2.HasMember("text") && cltmpVal2["text"].IsString())
                        {
                            std::string name = cltmpVal2["text"].GetString();
                            rs_sprintf_s(stOsdPram[itmpChn][itmpID].Content,  sizeof(stOsdPram[itmpChn][itmpID].Content), "%s", name.c_str());
                        }

                        if(cltmpVal2.HasMember("pos"))
                        {
                            const hl::json::Value &cltmpVal3 = cltmpVal2["pos"];
                            if(cltmpVal3.HasMember("x") && cltmpVal3["x"].IsInt())
                                stOsdPram[itmpChn][itmpID].Rect.X = cltmpVal3["x"].GetInt();
                            if(cltmpVal3.HasMember("y") && cltmpVal3["y"].IsInt())
                                stOsdPram[itmpChn][itmpID].Rect.Y = cltmpVal3["y"].GetInt();
                        }
                    }
                }
#else
                if(cltmpVal1.HasMember("ChnNamePosX") && cltmpVal1["ChnNamePosX"].IsInt())
                    stOsdPram[itmpChn][OSD_CHN_NAME].Rect.X = cltmpVal1["ChnNamePosX"].GetInt();

                if(cltmpVal1.HasMember("ChnNamePosY") && cltmpVal1["ChnNamePosY"].IsInt())
                    stOsdPram[itmpChn][OSD_CHN_NAME].Rect.Y = cltmpVal1["ChnNamePosY"].GetInt();

                if(cltmpVal1.HasMember("ChnNamePosX2") && cltmpVal1["ChnNamePosX2"].IsInt())
                    stOsdPram[itmpChn][OSD_CHN_NAME1].Rect.X = cltmpVal1["ChnNamePosX2"].GetInt();

                if(cltmpVal1.HasMember("ChnNamePosY2") && cltmpVal1["ChnNamePosY2"].IsInt())
                    stOsdPram[itmpChn][OSD_CHN_NAME1].Rect.Y = cltmpVal1["ChnNamePosY2"].GetInt();

                if(cltmpVal1.HasMember("ShowChnNameFlag") && cltmpVal1["ShowChnNameFlag"].IsInt())
                    stOsdPram[itmpChn][OSD_CHN_NAME].OSDSwitch = cltmpVal1["ShowChnNameFlag"].GetInt();

                if(cltmpVal1.HasMember("ShowChnNameFlag2") && cltmpVal1["ShowChnNameFlag2"].IsInt())
                    stOsdPram[itmpChn][OSD_CHN_NAME1].OSDSwitch = cltmpVal1["ShowChnNameFlag2"].GetInt();

                if(cltmpVal1.HasMember("ChnName") && cltmpVal1["ChnName"].IsString())
                {
                    std::string name = cltmpVal1["ChnName"].GetString();
                    rs_sprintf_s(stOsdPram[itmpChn][OSD_CHN_NAME].Content, sizeof(stOsdPram[itmpChn][OSD_CHN_NAME].Content), "%s", name.c_str());
                }

                if(cltmpVal1.HasMember("ChnName2") && cltmpVal1["ChnName2"].IsString())
                {
                    std::string name = cltmpVal1["ChnName2"].GetString();
                    rs_sprintf_s(stOsdPram[itmpChn][OSD_CHN_NAME1].Content, sizeof(stOsdPram[itmpChn][OSD_CHN_NAME1].Content), "%s", name.c_str());
                }
#endif
                if(cltmpVal1.HasMember("FlickerCtrl") && cltmpVal1["FlickerCtrl"].IsInt())
                    stCamera[itmpChn].FlickerCtrl = cltmpVal1["FlickerCtrl"].GetInt();

                if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_OPTIMUS || \
                    pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable == RS_TRUE)
                {
                    if(cltmpVal1.HasMember("FlickerCtrl") && cltmpVal1["FlickerCtrl"].IsInt())
                        stCamera[itmpChn].FlickerCtrl = cltmpVal1["FlickerCtrl"].GetInt();

                    stCameraNight[itmpChn].FlickerCtrl = stCamera[itmpChn].FlickerCtrl;
                }
                else
                {
                    if(cltmpVal1.HasMember("FlickerCtrl") && cltmpVal1["FlickerCtrl"].IsInt())
                        stCamera[itmpChn].FlickerCtrl = cltmpVal1["FlickerCtrl"].GetInt();
                }

                if(cltmpVal1.HasMember("Transparent") && cltmpVal1["Transparent"].IsInt())
                    stOsdPram[itmpChn][OSD_PREVIEW_TIME].Alpha = cltmpVal1["Transparent"].GetInt();

                if(cltmpVal1.HasMember("DateTimePos_X") && cltmpVal1["DateTimePos_X"].IsInt())
                    stOsdPram[itmpChn][OSD_PREVIEW_TIME].Rect.X = cltmpVal1["DateTimePos_X"].GetInt();

                if(cltmpVal1.HasMember("DateTimePos_Y") && cltmpVal1["DateTimePos_Y"].IsInt())
                    stOsdPram[itmpChn][OSD_PREVIEW_TIME].Rect.Y = cltmpVal1["DateTimePos_Y"].GetInt();

                if(cltmpVal1.HasMember("PreviewTimeFlag") && cltmpVal1["PreviewTimeFlag"].IsInt())
                    stOsdPram[itmpChn][OSD_PREVIEW_TIME].OSDSwitch = cltmpVal1["PreviewTimeFlag"].GetInt();

                if(cltmpVal1.HasMember("TimeMode") && cltmpVal1["TimeMode"].IsInt())
                    stSysGenParam.TimeMode = cltmpVal1["TimeMode"].GetInt();

                if(cltmpVal1.HasMember("DateMode") && cltmpVal1["DateMode"].IsInt())
                    stSysGenParam.DateMode = cltmpVal1["DateMode"].GetInt();

                if(cltmpVal1.HasMember("WaterMark") && cltmpVal1["WaterMark"].IsInt())
                {
                    if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_SWANN)
                        stSysGenParam.DateMode = cltmpVal1["WaterMark"].GetInt();
                }

                if(cltmpVal1.HasMember("WaterMaskPosX") && cltmpVal1["WaterMaskPosX"].IsInt())
                    stOsdPram[itmpChn][OSD_CHN_PIC].Rect.X = cltmpVal1["WaterMaskPosX"].GetInt();

                if(cltmpVal1.HasMember("WaterMaskPosY") && cltmpVal1["WaterMaskPosY"].IsInt())
                    stOsdPram[itmpChn][OSD_CHN_PIC].Rect.Y = cltmpVal1["WaterMaskPosY"].GetInt();
	        }
	    }

        if(stCamera->FlickerCtrl != stCameraBp->FlickerCtrl)
        {
            if(stCamera->FlickerCtrl == 0)/*50Hz*/
            {
                 
                if(stMainStream[0].Fps > 25)
                {
                     
                    if(stMainStream[0].IFrameInterval == stMainStream[0].Fps)
                    {
                        stMainStream[0].IFrameInterval = 25;
                    }

                    stMainStream[0].Fps = 25;
                    for(RS_S32 idx = 0; idx < 8; idx++)
                    {
                        if(stMainStream[0].RoiParam[idx].ROIBgFrameRate > 25)
                        {
                            stMainStream[0].RoiParam[idx].ROIBgFrameRate = 25;
                        }
                    }
                }

                if(stSubStream[0].Fps > 25)
                {
                     
                    if(stSubStream[0].IFrameInterval == stSubStream[0].Fps)
                    {
                        stSubStream[0].IFrameInterval = 25;
                    }

                    stSubStream[0].Fps = 25;
                    for(RS_S32 idx = 0; idx < 8; idx++)
                    {
                        if(stSubStream[0].RoiParam[idx].ROIBgFrameRate > 25)
                        {
                            stSubStream[0].RoiParam[idx].ROIBgFrameRate = 25;
                        }
                    }
                }

                if(stMobileStream[0].Fps > 25)
                {
                     
                    if(stMobileStream[0].IFrameInterval == stMobileStream[0].Fps)
                    {
                        stMobileStream[0].IFrameInterval = 25;
                    }

                    stMobileStream[0].Fps = 25;
                    for(RS_S32 idx = 0; idx < 8; idx++)
                    {
                        if(stMobileStream[0].RoiParam[idx].ROIBgFrameRate > 25)
                        {
                            stMobileStream[0].RoiParam[idx].ROIBgFrameRate = 25;
                        }
                    }
                }
            }
            else if(stCamera->FlickerCtrl == 1)/*60Hz*/
            {
                if(stMainStream[0].Fps == 25)
                {
                    stMainStream[0].Fps = 30;
                    if(stMainStream[0].IFrameInterval == 25)
                    {
                        stMainStream[0].IFrameInterval = 30;
                    }

                    for(RS_S32 idx = 0; idx < 8; idx++)
                    {
                        if(stMainStream[0].RoiParam[idx].ROIBgFrameRate == 25)
                        {
                            stMainStream[0].RoiParam[idx].ROIBgFrameRate = 30;
                        }
                    }
                }

                if(stSubStream[0].Fps == 25)
                {
                    stSubStream[0].Fps = 30;
                    if(stSubStream[0].IFrameInterval == 25)
                    {
                        stSubStream[0].IFrameInterval = 30;
                    }

                    for(RS_S32 idx = 0; idx < 8; idx++)
                    {
                        if(stSubStream[0].RoiParam[idx].ROIBgFrameRate == 25)
                        {
                            stSubStream[0].RoiParam[idx].ROIBgFrameRate = 30;
                        }
                    }
                }

                if(stMobileStream[0].Fps == 25)
                {
                    stMobileStream[0].Fps = 30;
                    if(stMobileStream[0].IFrameInterval == 25)
                    {
                        stMobileStream[0].IFrameInterval = 30;
                    }

                    for(RS_S32 idx = 0;idx < 8;idx++)
                    {
                        if(stMobileStream[0].RoiParam[idx].ROIBgFrameRate == 25)
                        {
                            stMobileStream[0].RoiParam[idx].ROIBgFrameRate = 30;
                        }
                    }
                }
            }
        }

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdPram, false);
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, false);
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream, false);
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStream, false);
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStream, true);

        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamBp, stMainStream);

        if((pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_ZIP) && \
            (0 != memcmp(stMainStreamBp, stMainStream, sizeof(stMainStream))))
            MainThread::Instance()->SetCgiFileParam();

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setLiveConfig", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getNetworkGeneralInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

	    hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();

		//const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
		GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		//const IpcSysJsonPara::SysGeneralParam_t* pstSysGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pstSysGeneralParam = NULL;
		GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		//const IpcSysJsonPara::NewWifiParam_t* pstNewWifiParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewWifiParam_t>(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
		const IpcSysJsonPara::NewWifiParam_t* pstNewWifiParam = NULL;
		GetStructPtrM(pstNewWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
		//const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
		GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

		RS_S8 s8StrTmp[32] = {0};
		spcltmpDom->AddMember("NetworkMode", pstNetGeneral->NetworkMode, allocator);

		if(CHK_BIT(&pstNetGeneral->NetworkMode, PPPOE) || CHK_BIT(&pstNetGeneral->NetworkMode, DHCP))
		{
			RS_U8 u8IpAddr [4] = {0};
			RS_U8 u8NetMask [4] = {0};
			RS_U8 u8GateWay [4] = {0};
			if(-1 != NetInterface::Instance()->GetNetworkState(NULL, NULL, u8IpAddr, u8NetMask, NULL, "ppp0"))
			{
				rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
				rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", u8IpAddr[0], u8IpAddr[1], u8IpAddr[2], u8IpAddr[3]);
				std::string ipAddr = s8StrTmp;
				spcltmpDom->AddMember("IPAddress", ipAddr, allocator);
				rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
				rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", u8NetMask[0], u8NetMask[1], u8NetMask[2], u8NetMask[3]);
				std::string netMask = s8StrTmp;
				spcltmpDom->AddMember("NetMask", netMask, allocator);
			}
			else
			{
				rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
				rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", pstNetGeneral->IPAddr[0], pstNetGeneral->IPAddr[1], \
										pstNetGeneral->IPAddr[2], pstNetGeneral->IPAddr[3]);
				std::string ipAddr = s8StrTmp;
				spcltmpDom->AddMember("IPAddress", ipAddr, allocator);
				rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
				rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", pstNetGeneral->Netmask[0], pstNetGeneral->Netmask[1], \
										pstNetGeneral->Netmask[2], pstNetGeneral->Netmask[3]);
				std::string netMask = s8StrTmp;
				spcltmpDom->AddMember("NetMask", netMask, allocator);
			}
			if(CHK_BIT(&pstNetGeneral->NetworkMode, DHCP) && (-1 != GetGateWayFromFile(u8GateWay, "eth0")))
			{
				rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
				rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", u8GateWay[0], u8GateWay[1], u8GateWay[2], u8GateWay[3]);
				std::string gateWay = s8StrTmp;
				spcltmpDom->AddMember("GateWay", gateWay, allocator);
			}
			else
			{
				rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
				rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", pstNetGeneral->Gateway[0], pstNetGeneral->Gateway[1], \
										pstNetGeneral->Gateway[2], pstNetGeneral->Gateway[3]);
				std::string gateWay = s8StrTmp;
				spcltmpDom->AddMember("GateWay", gateWay, allocator);
			}
		}

		spcltmpDom->AddMember("ClientIntPort", pstNetGeneral->ClientPort, allocator);
		spcltmpDom->AddMember("WebIntPort", pstNetGeneral->WebPort, allocator);
		spcltmpDom->AddMember("MobileIntPort", pstNetGeneral->MobilePort, allocator);	// hik pri pro

		rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
		rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", pstNetGeneral->Dns1[0], pstNetGeneral->Dns1[1], \
								pstNetGeneral->Dns1[2], pstNetGeneral->Dns1[3]);
		std::string dns1 = s8StrTmp;
		spcltmpDom->AddMember("Dns1", dns1, allocator);

		rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
		rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", pstNetGeneral->Dns2[0], pstNetGeneral->Dns2[1], \
								pstNetGeneral->Dns2[2], pstNetGeneral->Dns2[3]);
		std::string dns2 = s8StrTmp;
		spcltmpDom->AddMember("Dns2", dns2, allocator);

		std::string PPPOEuser = pstNetGeneral->PPPOEuser;
		spcltmpDom->AddMember("PPPOEuser", PPPOEuser, allocator);
		std::string PassWord = pstNetGeneral->Password;
		spcltmpDom->AddMember("PassWord", PassWord, allocator);

		spcltmpDom->AddMember("APN", "", allocator);
		spcltmpDom->AddMember("DialCode", "", allocator);
		spcltmpDom->AddMember("User3G", "", allocator);
		spcltmpDom->AddMember("Pwd3G", "", allocator);

		spcltmpDom->AddMember("EnableWIFI", (CHK_BIT(&pstNetGeneral->NetworkMode, WIFI) ? 1 : 0), allocator);
		std::string wirelessUser = pstNewWifiParam->ssid;
		spcltmpDom->AddMember("WirelessUser", wirelessUser, allocator);
		std::string wirelessPwd = pstNewWifiParam->pwd;
		spcltmpDom->AddMember("WirelessPwd", wirelessPwd, allocator);

		rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
		if(CHK_BIT(&pstNetGeneral->NetworkMode, WIFI))
		{
			RS_U8 u8IpAddr [4] = {0};
			if(-1 != NetInterface::Instance()->GetNetworkState(NULL, NULL, u8IpAddr, NULL, NULL, "wlan0"))
			{
				rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", u8IpAddr[0], u8IpAddr[1], u8IpAddr[2], u8IpAddr[3]);
			}
			else
			{
				rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%03d.%03d.%03d.%03d", pstNetGeneral->IPAddr[0], pstNetGeneral->IPAddr[1], \
										pstNetGeneral->IPAddr[2], pstNetGeneral->IPAddr[3]);
			}
		}
		std::string wifiIPAddr = s8StrTmp;
		spcltmpDom->AddMember("WifiIPAddr", wifiIPAddr, allocator);
		spcltmpDom->AddMember("WifiStatus", 0, allocator);
#ifdef _SUPPORT_UPNP_
		spcltmpDom->AddMember("ExternIP", Intf_UPnP::Instance()->checkExternIPAdrress(), allocator);
#endif
		spcltmpDom->AddMember("EnableDHCP", (CHK_BIT(&pstNetGeneral->NetworkMode, DHCP) ? 1 : 0), allocator);
		spcltmpDom->AddMember("EnablePPPOE", (CHK_BIT(&pstNetGeneral->NetworkMode, PPPOE) ? 1 : 0), allocator);
		spcltmpDom->AddMember("SwitchMode", 0, allocator);
		spcltmpDom->AddMember("Enable3G", 0, allocator);
		spcltmpDom->AddMember("P2Pswitch", (pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0) ? 1 : 0, allocator);

		rs_memset_s(s8StrTmp, sizeof(s8StrTmp), 0, sizeof(s8StrTmp));
		rs_sprintf_s(s8StrTmp, sizeof(s8StrTmp), "%02X-%02X-%02X-%02X-%02X-%02X", \
							(pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF), \
							(pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF), \
							(pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));
		std::string ethMAC = s8StrTmp;
		spcltmpDom->AddMember("EthMAC", ethMAC, allocator);

#ifdef _SUPPORT_UPNP_
		spcltmpDom->AddMember("EnableUPnP", pstNetGeneral->UseUPNP, allocator);
		spcltmpDom->AddMember("AutoUPnP", pstNetGeneral->u8UPnPAuto, allocator);	// auto UPnP strategy

		if(pstNetGeneral->u8UPnPAuto)
		{
			spcltmpDom->AddMember("ClientExtPort", Intf_UPnP::Instance()->checkExternClientPort(), allocator);
			spcltmpDom->AddMember("WebExtPort", Intf_UPnP::Instance()->checkExternWebPort(), allocator);
			//spcltmpDom->AddMember("MobileExtPort", MainThread::Instance()->m_u16httpsPortEx, allocator);
			//spcltmpDom->AddMember("HttpsExtPort", MainThread::Instance()->m_u16RtspPortEx, allocator);
		}
		else
		{
			spcltmpDom->AddMember("ClientPortEx", pstNetGeneral->u16ClientPortEx, allocator);
			spcltmpDom->AddMember("WebPortEx", pstNetGeneral->u16WebPortEx, allocator);
			//spcltmpDom->AddMember("HttpsPortEx", pstNetGeneral->u16httpsPortEx, allocator);
			//spcltmpDom->AddMember("RtspPortEx", pstNetGeneral->u16RtspPortEx, allocator);
		}
#endif

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getNetworkConfig", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setNetworkGeneralInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        if(!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setNetworkConfig", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

#if 0
		IpcSysJsonPara::NetGeneralParam_t stNetGenParam, stNetGenParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGenParam);
		rs_memcpy_s(&stNetGenParamBp, sizeof(stNetGenParam), &stNetGenParam, sizeof(stNetGenParam));

		IpcSysJsonPara::Net3GParam_t stNet3GParam, stNet3GParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, stNet3GParam);
		rs_memcpy_s(&stNet3GParamBp,  sizeof(stNet3GParam),  &stNet3GParam,  sizeof(stNet3GParam));

		IpcSysJsonPara::KeyParam_t stKeyParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);

		IpcSysJsonPara::NewWifiParam_t stNewWifiParam, stNewWifiParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stNewWifiParam);
		rs_memcpy_s(&stNewWifiParamBp,  sizeof(stNewWifiParam),  &stNewWifiParam,  sizeof(stNewWifiParam));
        BOOST_AUTO(itr, in.FindMember("NetworkMode"));
        if(itr != in.MemberEnd() && itr->value.IsInt())
        {
            stNetGenParam.NetworkMode = itr->value.GetInt();
        }

        BOOST_AUTO(itr1, in.FindMember("IPAddress"));
        if(itr1 != in.MemberEnd() && itr1->value.IsString())
        {
			std::string ftpIpAddr = itr1->value.GetString();
            rs_strncpy_s(stFtpParam.FtpServer, ftpIpAddr.c_str(), sizeof(stFtpParam.FtpServer));
        }

        BOOST_AUTO(itr2, in.FindMember("FtpPort"));
        if(itr2 != in.MemberEnd() && itr2->value.IsInt())
        {
            stFtpParam.FtpPort = itr2->value.GetInt();
        }

        BOOST_AUTO(itr3, in.FindMember("FtpLoginName"));
        if(itr3 != in.MemberEnd() && itr3->value.IsString())
        {
			std::string ftpLoginName = itr3->value.GetString();
            rs_strncpy_s(stFtpParam.FtpLoginName, ftpLoginName.c_str(), sizeof(stFtpParam.FtpLoginName));
        }

        BOOST_AUTO(itr4, in.FindMember("FtpLoginPwd"));
        if(itr4 != in.MemberEnd() && itr4->value.IsString())
        {
            std::string ftpLoginPwd = itr4->value.GetString();
            rs_strncpy_s(stFtpParam.FtpLoginPwd, ftpLoginPwd.c_str(), sizeof(stFtpParam.FtpLoginPwd));
        }

        BOOST_AUTO(itr7, in.FindMember("VideoStreamType"));
        if(itr7 != in.MemberEnd() && itr7->value.IsInt())
        {
            stFtpParam.VideoStreamType = itr7->value.GetInt();
        }

        BOOST_AUTO(itr8, in.FindMember("MaxPackInterval"));
        if(itr8 != in.MemberEnd() && itr8->value.IsInt())
        {
        	stFtpParam.TimeInterval = itr8->value.GetInt();
        }

        BOOST_AUTO(itr9, in.FindMember("FilePath"));
        if(itr9 != in.MemberEnd() && itr9->value.IsString())
        {
            std::string picFilePath = itr9->value.GetString();
            rs_strncpy_s(stFtpParam.FilePath, picFilePath.c_str(), sizeof(stFtpParam.FilePath));
        }

        BOOST_AUTO(itr10, in.FindMember("NormalVideoSwitch"));
		if(itr10 != in.MemberEnd() && itr10->value.IsInt())
		{
			stFtpParam.VideoSwitch = itr10->value.GetInt();
		}

        BOOST_AUTO(itr11, in.FindMember("ReqTypeMask"));
		if(itr11 != in.MemberEnd() && itr11->value.IsInt())
		{
			stFtpParam.ReqTypeMask = itr11->value.GetInt();
		}
        if(0 != memcmp(&stNetGenParamBp, &stNetGenParam, sizeof(stNetGenParam)))
        {
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGenParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &stNetGenParamBp, &stNetGenParam);
        }
#endif

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setNetworkConfig", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

	void NormalJason::getNetworkGB28181InfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		#if 0 //hdp
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();

		const IpcSysJsonPara::NewGB28181Param_t* pstGB28181Param = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewGB28181Param_t>(IpcSysJsonPara::TYPE_NETWORK_GB28181_NEW);

		spcltmpDom->AddMember("EnableFlag", pstGB28181Param->enableflag, allocator);

		spcltmpDom->AddMember("LocalPort", pstGB28181Param->local_port, allocator);

		std::string serverID = pstGB28181Param->server_id;
		spcltmpDom->AddMember("ServerID", serverID, allocator);

		std::string serverIP = pstGB28181Param->server_ip;
		spcltmpDom->AddMember("ServerIP", serverIP, allocator);

		spcltmpDom->AddMember("ServerPort", pstGB28181Param->server_port, allocator);
		spcltmpDom->AddMember("HeartbeatTime", pstGB28181Param->heartbeatTime, allocator);
		spcltmpDom->AddMember("TransProtocol", pstGB28181Param->transprotocol, allocator);

		std::string deviceID = pstGB28181Param->device_id;
		spcltmpDom->AddMember("DeviceID", deviceID, allocator);
		std::string passwd = pstGB28181Param->pwd;
		spcltmpDom->AddMember("Passwd", passwd, allocator);
		spcltmpDom->AddMember("AlarmID", "", allocator);
		spcltmpDom->AddMember("ChannelNvrID", "", allocator);

		const IpcSysJsonPara::MojingParam_t * pstMojingParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MojingParam_t> (IpcSysJsonPara::TYPE_NETWORK_MOJING);
		std::string FirmwareVer = pstMojingParam->firmwareVer;
		spcltmpDom->AddMember("FirmwareVer", FirmwareVer, allocator);
		std::string FirmwareMD5 = pstMojingParam->firmwareMD5;
		spcltmpDom->AddMember("FirmwareMD5", FirmwareMD5, allocator);
		std::string SoftwareVer = pstMojingParam->softwareVer;
		spcltmpDom->AddMember("SoftwareVer", SoftwareVer, allocator);
		std::string SoftwareMD5 = pstMojingParam->softwareMD5;
		spcltmpDom->AddMember("SoftwareMD5", SoftwareMD5, allocator);
		std::string Host = pstMojingParam->host;
		spcltmpDom->AddMember("MojingHost", Host, allocator);
		spcltmpDom->AddMember("MojingPort", pstMojingParam->port, allocator);
		spcltmpDom->AddMember("SslEnable", pstMojingParam->sslEnable, allocator);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getGB28181ConfigInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		#endif
	}

	void NormalJason::setNetworkGB28181InfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		#if 0 //hdp
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if(!in.IsObject())
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setGB28181ConfigInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::NewGB28181Param_t stGB28181Param, stGB28181ParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GB28181_NEW, stGB28181Param);
		rs_memcpy_s(&stGB28181ParamBp, sizeof(NewGB28181Param_t), &stGB28181Param, sizeof(NewGB28181Param_t));

		IpcSysJsonPara::MojingParam_t stMojingParam, stMojingParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MOJING, stMojingParam);
		rs_memcpy_s(&stMojingParamBp, sizeof(MojingParam_t), &stMojingParam, sizeof(MojingParam_t));

		BOOST_AUTO(itr, in.FindMember("ServerPort"));
		if(itr != in.MemberEnd() && itr->value.IsInt())
		{
			stGB28181Param.server_port = itr->value.GetInt();
		}

		BOOST_AUTO(itr1, in.FindMember("LocalPort"));
		if(itr1 != in.MemberEnd() && itr1->value.IsInt())
		{
			stGB28181Param.local_port = itr1->value.GetInt();
		}

		BOOST_AUTO(itr2, in.FindMember("HeartbeatTime"));
		if(itr2 != in.MemberEnd() && itr2->value.IsInt())
		{
			stGB28181Param.heartbeatTime = itr2->value.GetInt();
		}

		BOOST_AUTO(itr3, in.FindMember("ServerIP"));
		if(itr3 != in.MemberEnd() && itr3->value.IsString())
		{
			std::string serverIP = itr3->value.GetString();
			rs_strncpy_s(stGB28181Param.server_ip, sizeof(stGB28181Param.server_ip), serverIP.c_str(), sizeof(stGB28181Param.server_ip)-1);
		}

		BOOST_AUTO(itr4, in.FindMember("ServerID"));
		if(itr4 != in.MemberEnd() && itr4->value.IsString())
		{
			std::string serverID = itr4->value.GetString();
			rs_strncpy_s(stGB28181Param.server_id, sizeof(stGB28181Param.server_id), serverID.c_str(), sizeof(stGB28181Param.server_id)-1);
		}

		BOOST_AUTO(itr5, in.FindMember("DeviceID"));
		if(itr5 != in.MemberEnd() && itr5->value.IsString())
		{
			std::string deviceID = itr5->value.GetString();
			rs_strncpy_s(stGB28181Param.device_id, sizeof(stGB28181Param.device_id), deviceID.c_str(), sizeof(stGB28181Param.device_id)-1);
		}

		BOOST_AUTO(itr6, in.FindMember("Passwd"));
		if(itr6 != in.MemberEnd() && itr6->value.IsString())
		{
			std::string passwd = itr6->value.GetString();
			rs_strncpy_s(stGB28181Param.pwd, sizeof(stGB28181Param.pwd), passwd.c_str(), sizeof(stGB28181Param.pwd)-1);
		}

		BOOST_AUTO(itr7, in.FindMember("EnableFlag"));
		if(itr7 != in.MemberEnd() && itr7->value.IsInt())
		{
			stGB28181Param.enableflag = itr7->value.GetInt();
		}

		BOOST_AUTO(itr8, in.FindMember("TransProtocol"));
		if(itr8 != in.MemberEnd() && itr8->value.IsInt())
		{
			stGB28181Param.transprotocol = itr8->value.GetInt();
		}
#if 0
		BOOST_AUTO(itr9, in.FindMember("FirmwareVer"));
		if(itr9 != in.MemberEnd() && itr9->value.IsString())
		{
			std::string FirmwareVer = itr9->value.GetString();
			rs_strncpy_s(stMojingParam.firmwareVer, FirmwareVer.c_str(), sizeof(stMojingParam.firmwareVer));
		}
		BOOST_AUTO(itr10, in.FindMember("FirmwareMD5"));
		if(itr10 != in.MemberEnd() && itr10->value.IsString())
		{
			std::string FirmwareMD5 = itr10->value.GetString();
			rs_strncpy_s(stMojingParam.firmwareMD5, FirmwareMD5.c_str(), sizeof(stMojingParam.firmwareMD5));
		}

		BOOST_AUTO(itr11, in.FindMember("SoftwareVer"));
		if(itr11 != in.MemberEnd() && itr11->value.IsString())
		{
			std::string SoftwareVer = itr11->value.GetString();
			rs_strncpy_s(stMojingParam.softwareVer, SoftwareVer.c_str(), sizeof(stMojingParam.softwareVer));
		}

		BOOST_AUTO(itr12, in.FindMember("SoftwareMD5"));
		if(itr12 != in.MemberEnd() && itr12->value.IsString())
		{
			std::string SoftwareMD5 = itr12->value.GetString();
			rs_strncpy_s(stMojingParam.softwareMD5, SoftwareMD5.c_str(), sizeof(stMojingParam.softwareMD5));
		}
#endif
		BOOST_AUTO(itr13, in.FindMember("MojingHost"));
		if(itr13 != in.MemberEnd() && itr13->value.IsString())
		{
			std::string Host = itr13->value.GetString();
			rs_strncpy_s(stMojingParam.host, sizeof(stMojingParam.host), Host.c_str(), sizeof(stMojingParam.host)-1);
		}

		BOOST_AUTO(itr14, in.FindMember("MojingPort"));
		if(itr14 != in.MemberEnd() && itr14->value.IsInt())
		{
			stMojingParam.port= itr14->value.GetInt();
		}

		BOOST_AUTO(itr15, in.FindMember("SslEnable"));
		if(itr15 != in.MemberEnd() && itr15->value.IsInt())
		{
			stMojingParam.sslEnable= itr15->value.GetInt();
		}
		if(0 != memcmp(&stGB28181ParamBp, &stGB28181Param, sizeof(NewGB28181Param_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GB28181_NEW, stGB28181Param, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GB28181_NEW, &stGB28181ParamBp, &stGB28181Param);
		}

		if(0 != memcmp(&stMojingParamBp, &stMojingParam, sizeof(MojingParam_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MOJING, stMojingParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_MOJING, &stMojingParamBp, &stMojingParam);
		}

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setGB28181ConfigInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		#endif
	}

	void NormalJason::getNetworkMofangInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		#if 0 //hdp
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();

		const IpcSysJsonPara::MofangParam_t* pstMofangParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MofangParam_t>(IpcSysJsonPara::TYPE_NETWORK_MOFANG);

		std::string Pin = pstMofangParam->pin;
		spcltmpDom->AddMember("MofangPin", Pin, allocator);

		std::string Key = pstMofangParam->key;
		spcltmpDom->AddMember("MofangKey", Key, allocator);

		std::string Sn = pstMofangParam->sn;
		spcltmpDom->AddMember("MofangSn", Sn, allocator);

		//std::string Version = pstMofangParam->version;
		spcltmpDom->AddMember("MofangVersion", "1010", allocator);

		std::string Host = pstMofangParam->host;
		spcltmpDom->AddMember("MofangHost", Host, allocator);

		spcltmpDom->AddMember("MofangPort", pstMofangParam->port, allocator);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getMofangConfigInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		#endif
	}

	void NormalJason::setNetworkMofangInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		#if 0 //hdp
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if(!in.IsObject())
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setMofangConfigInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::MofangParam_t stMofangParam, stMofangParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MOFANG, stMofangParam);
		rs_memcpy_s(&stMofangParamBp, sizeof(MofangParam_t), &stMofangParam, sizeof(MofangParam_t));

		BOOST_AUTO(itr, in.FindMember("MofangPin"));
		if(itr != in.MemberEnd() && itr->value.IsString())
		{
			std::string Pin = itr->value.GetString();
			rs_strncpy_s(stMofangParam.pin, sizeof(stMofangParam.pin), Pin.c_str(), sizeof(stMofangParam.pin)-1);
		}

		BOOST_AUTO(itr1, in.FindMember("MofangKey"));
		if(itr1 != in.MemberEnd() && itr1->value.IsString())
		{
			std::string Key = itr1->value.GetString();
			rs_strncpy_s(stMofangParam.key, sizeof(stMofangParam.key), Key.c_str(), sizeof(stMofangParam.key)-1);
		}

		BOOST_AUTO(itr2, in.FindMember("MofangSn"));
		if(itr2 != in.MemberEnd() && itr2->value.IsString())
		{
			std::string Sn = itr2->value.GetString();
			rs_strncpy_s(stMofangParam.sn, sizeof(stMofangParam.sn), Sn.c_str(), sizeof(stMofangParam.sn)-1);
		}
/*
		BOOST_AUTO(itr3, in.FindMember("Version"));
		if(itr3 != in.MemberEnd() && itr3->value.IsString())
		{
			std::string Version = itr3->value.GetString();
			rs_strncpy_s(stMofangParam.version, Version.c_str(), sizeof(stMofangParam.version));
		}
*/
		BOOST_AUTO(itr4, in.FindMember("MofangHost"));
		if(itr4 != in.MemberEnd() && itr4->value.IsString())
		{
			std::string Host = itr4->value.GetString();
			rs_strncpy_s(stMofangParam.host, sizeof(stMofangParam.host), Host.c_str(), sizeof(stMofangParam.host)-1);
		}

		BOOST_AUTO(itr5, in.FindMember("MofangPort"));
		if(itr5 != in.MemberEnd() && itr5->value.IsInt())
		{
			stMofangParam.port = itr5->value.GetInt();
		}

		if(0 != memcmp(&stMofangParamBp, &stMofangParam, sizeof(MofangParam_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MOFANG, stMofangParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_MOFANG, &stMofangParamBp, &stMofangParam);
		}

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setMofangConfigInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		#endif
	}

	static void logTimeValuetoJosn(LogTimeVal_t &time, hl::json::Value *value, AiTools::SDocument doc)
	{
		hl::json::document::AllocatorType &allocaType = doc->GetAllocator();

		value->AddMember("week", time.week, allocaType);
		value->AddMember("second", time.second, allocaType);
		value->AddMember("minute", time.minute, allocaType);
		value->AddMember("hour", time.hour, allocaType);
		value->AddMember("day", time.day, allocaType);
		value->AddMember("month", time.month, allocaType);
		value->AddMember("year", time.year, allocaType);
	}

	static void jsonValuetoLogTime(LogTimeVal_t &time, hl::json::Value *value)
	{
		if(value->HasMember("week") && (*value)["week"].IsInt())
			time.week = (*value)["week"].GetInt();

		if(value->HasMember("second") && (*value)["second"].IsInt())
			time.second = (*value)["second"].GetInt();

		if(value->HasMember("minute") && (*value)["minute"].IsInt())
			time.minute = (*value)["minute"].GetInt();

		if(value->HasMember("hour") && (*value)["hour"].IsInt())
			time.hour = (*value)["hour"].GetInt();

		if(value->HasMember("day") && (*value)["day"].IsInt())
			time.day = (*value)["day"].GetInt();

		if(value->HasMember("month") && (*value)["month"].IsInt())
			time.month = (*value)["month"].GetInt();

		if(value->HasMember("year") && (*value)["year"].IsInt()){
			time.year = (*value)["year"].GetInt();
		}
	}

	static RSString diskIDToString(RS_S32 hddID)
	{
		RS_S32 s32HddID = 0;
		
		for(; s32HddID < MAX_REC_HDD_NUM; s32HddID++)
		{
			if(s32HddID == hddID)
			{
				break;
			}
		}
		
		if(s32HddID > 0)
		{
			return RSString("No.%1N").arg(s32HddID);
		}
		else
		{
			return "SD";
		}
	}

	static void getlogInfo(boost::shared_ptr<void> p, boost::shared_ptr<LogSearchInput_t> param)
	{
		#define LOGPAGEITEMCNT	500

		RS_S32 s32RespondCallBackValue = -1;

		LogSearchPara_t stLogSearchParam;
		rs_memset_s(&stLogSearchParam, sizeof(LogSearchPara_t), 0, sizeof(LogSearchPara_t));
		rs_memcpy_s(&stLogSearchParam.Input, sizeof(LogSearchInput_t), param.get(), sizeof(LogSearchInput_t));
		Log::Instance()->SearchLog(&stLogSearchParam);

		if(MainThread::Instance()->m_bHuiLiTime == RS_TRUE)
		{
			IpcLog_t* pstLogInfo = stLogSearchParam.Output.pLog;
			
			for(RS_S32 i = 0;i < stLogSearchParam.Output.TotalNum; i++)
			{
				pstLogInfo->time.time.year = pstLogInfo->time.time.year - 620;
				MiladiToShamsi(&pstLogInfo->time.time.month, &pstLogInfo->time.time.day, (RS_U8 *)&pstLogInfo->time.time.year);
				pstLogInfo++;
			}
		}

		stLogSearchParam.Output.StructSize = sizeof(IpcLog_t);

		boost::function<void(bool)> f1 = std::bind(intf_buff::respondResult, std::placeholders::_1, &s32RespondCallBackValue);

		for(RS_S32 send = 0; send < stLogSearchParam.Output.TotalNum;)
		{
			AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
			spcltmpDom->SetObject();
			hl::json::document::AllocatorType &allocaType = spcltmpDom->GetAllocator();

			hl::json::Value logArray(hl::json::kArrayType);
			
			for(RS_S32 i = send; i < stLogSearchParam.Output.TotalNum; ++i)
			{
				IpcLog_t &stLog = stLogSearchParam.Output.pLog[i];
				hl::json::Value logValue(hl::json::kObjectType);
				hl::json::Value subLogValue(hl::json::kObjectType);
				hl::json::Value timeValue(hl::json::kObjectType);
				hl::json::Value subTimeValue(hl::json::kObjectType);

				logTimeValuetoJosn(stLog.time.time, &subTimeValue, spcltmpDom);
				timeValue.AddMember("time", subTimeValue, allocaType);
				timeValue.AddMember("timeVal", (uint64_t)stLog.time.timeVal, allocaType);
				logValue.AddMember("time", timeValue, allocaType);
				logValue.AddMember("MainType", stLog.MainType, allocaType);
				logValue.AddMember("SubType", stLog.SubType, allocaType);
				logValue.AddMember("Operation", stLog.Operation, allocaType);

				switch(stLog.MainType)
				{
					case LOG_SYSTEM:
					{
						hl::json::Value systemDst(hl::json::kObjectType);
						hl::json::Value systemSrc(hl::json::kObjectType);
						logTimeValuetoJosn(stLog.LogInfo.SystemLog.TimeDst, &systemDst, spcltmpDom);
						logTimeValuetoJosn(stLog.LogInfo.SystemLog.TimeSrc, &systemSrc, spcltmpDom);

						subLogValue.AddMember("TimeDst", systemDst, allocaType);
						subLogValue.AddMember("TimeSrc", systemSrc, allocaType);
						subLogValue.AddMember("UserName", std::string(stLog.LogInfo.SystemLog.UserName), allocaType);
						subLogValue.AddMember("IPaddr", std::string(stLog.LogInfo.SystemLog.IPaddr), allocaType);
						break;
					}
					case LOG_CONFIG:
					{
						subLogValue.AddMember("UserName", std::string(stLog.LogInfo.ConfigLog.UserName), allocaType);
						subLogValue.AddMember("IPaddr", std::string(stLog.LogInfo.ConfigLog.IPaddr), allocaType);
						//subLogValue.AddMember("ChnID", stLog.LogInfo.ConfigLog.ChnID, allocaType);
						break;
					}
					case LOG_ALARM:
					{
						subLogValue.AddMember("ChnID", stLog.LogInfo.AlarmLog.ChnID, allocaType);
						subLogValue.AddMember("Record", stLog.LogInfo.AlarmLog.Record, allocaType);
						break;
					}
					case LOG_USER_LOCAL:
					{
						subLogValue.AddMember("UserName", std::string(stLog.LogInfo.UserLog.UserName), allocaType);
						subLogValue.AddMember("DstUser", std::string(stLog.LogInfo.UserLog.DstUser), allocaType);
						subLogValue.AddMember("IPaddr", std::string(stLog.LogInfo.UserLog.IPaddr), allocaType);
						break;
					}
					case LOG_RECORD:
					{
						hl::json::Value sRecordTime(hl::json::kObjectType);
						logTimeValuetoJosn(stLog.LogInfo.RecordLog.StartTime, &sRecordTime, spcltmpDom);
						subLogValue.AddMember("StartTime", sRecordTime, allocaType);

						hl::json::Value eRecordTime(hl::json::kObjectType);
						eRecordTime.AddMember("second", stLog.LogInfo.RecordLog.EndTime[5], allocaType);
						eRecordTime.AddMember("minute", stLog.LogInfo.RecordLog.EndTime[4], allocaType);
						eRecordTime.AddMember("hour", stLog.LogInfo.RecordLog.EndTime[3], allocaType);
						eRecordTime.AddMember("day", stLog.LogInfo.RecordLog.EndTime[2], allocaType);
						eRecordTime.AddMember("month", stLog.LogInfo.RecordLog.EndTime[1], allocaType);
						eRecordTime.AddMember("year", stLog.LogInfo.RecordLog.EndTime[0], allocaType);
						subLogValue.AddMember("EndTime", eRecordTime, allocaType);

						subLogValue.AddMember("UserName", std::string(stLog.LogInfo.RecordLog.UserName), allocaType);
						subLogValue.AddMember("ChnID", stLog.LogInfo.RecordLog.ChnID, allocaType);
						subLogValue.AddMember("RecordSize", stLog.LogInfo.RecordLog.RecordSize, allocaType);
						subLogValue.AddMember("IPaddrS", std::string(stLog.LogInfo.RecordLog.IPaddr), allocaType);
						break;
					}
					case LOG_STORAGE:
					{
						subLogValue.AddMember("UserName", std::string(stLog.LogInfo.StorageLog.UserName), allocaType);
						subLogValue.AddMember("HddID", std::string(diskIDToString(stLog.LogInfo.StorageLog.HddID).toUtf8().data()), allocaType);
						subLogValue.AddMember("SeriorNo", std::string(stLog.LogInfo.StorageLog.SeriorNo), allocaType);
						subLogValue.AddMember("Result", stLog.LogInfo.StorageLog.Result, allocaType);
						subLogValue.AddMember("IPaddr", std::string(stLog.LogInfo.StorageLog.IPaddr), allocaType);
						break;
					}
					case LOG_NETWORK:
					{
						subLogValue.AddMember("IPaddr", std::string(stLog.LogInfo.NetworkLog.IPaddr), allocaType);
						subLogValue.AddMember("UserName", std::string(stLog.LogInfo.NetworkLog.UserName), allocaType);
						subLogValue.AddMember("ChnID", stLog.LogInfo.NetworkLog.ChnID, allocaType);
						subLogValue.AddMember("Record", stLog.LogInfo.NetworkLog.Record, allocaType);
						break;
					}
					default:
						break;
				}

				logValue.AddMember("SubInfo", subLogValue, allocaType);
				logArray.PushBack(logValue, allocaType);
				send++;
				
				if(send % LOGPAGEITEMCNT == 0)
				{
					break;
				}
			}

			spcltmpDom->AddMember("logInfo", logArray, allocaType);
			spcltmpDom->AddMember("Total", stLogSearchParam.Output.TotalNum, allocaType);
			
			if(send % LOGPAGEITEMCNT != 0 || send == stLogSearchParam.Output.TotalNum)
			{
				spcltmpDom->AddMember("SendOver", 1, allocaType);
			}
			
            respond_lock lock(m_stRespondLock);
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "LOG_getlogInfo", f1};
            m_ltNetRespond.push_back(sttmpNetRes);

            while(s32RespondCallBackValue == -1)
            {
            	DEBUG("Waitting ...");
                mSleep(500);
            }
            
			s32RespondCallBackValue = -1;
		}

		Log::Instance()->ReleaseLog((RS_S8 *)&stLogSearchParam.Output);

		if(stLogSearchParam.Output.TotalNum == 0)
		{
			hl::json::Value logArray(hl::json::kArrayType);
			AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
			spcltmpDom->SetObject();
			hl::json::document::AllocatorType &allocaType = spcltmpDom->GetAllocator();

			spcltmpDom->AddMember("logInfo", logArray, allocaType);
			spcltmpDom->AddMember("Total", 0, allocaType);
			spcltmpDom->AddMember("SendOver", 1, allocaType);

            respond_lock lock(m_stRespondLock);
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "LOG_getlogInfo", f1};
            m_ltNetRespond.push_back(sttmpNetRes);
		}
	}

	void NormalJason::getlogInfoHandle(boost::shared_ptr<void> p, const hl::json::Value &in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if(!in.HasMember("StartTime") || !in.HasMember("EndTime") || !in.HasMember("MainType") || !in.HasMember("SubType"))
		{
            respond_lock lock(m_stRespondLock);
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "LOG_getlogInfo", NULL};
            m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		boost::shared_ptr<LogSearchInput_t> param(boost::make_shared<LogSearchInput_t>());
		hl::json::document startTime;
		startTime.SetObject();
		startTime.CopyFrom(in["StartTime"], startTime.GetAllocator());

		hl::json::document endTime;
		endTime.SetObject();
		endTime.CopyFrom(in["EndTime"], startTime.GetAllocator());

		param->MainType =(LogMainType_E)in["MainType"].GetInt();
		param->SubType =in["SubType"].GetInt();

		if(startTime.HasMember("time"))
		{
			hl::json::document timeValue;
			timeValue.SetObject();
			timeValue.CopyFrom(startTime["time"], timeValue.GetAllocator());
			jsonValuetoLogTime(param->Start.time, &timeValue);
		}

		if(endTime.HasMember("time"))
		{
			hl::json::document timeValue;
			timeValue.SetObject();
			timeValue.CopyFrom(endTime["time"], timeValue.GetAllocator());
			jsonValuetoLogTime(param->End.time, &timeValue);
		}

	#ifdef USE_IOSERVICE_POOL
		IoSThreadPool::async_call(std::bind(getlogInfo, p, param));
	#else
		async_worker::async_call(std::bind(getlogInfo, p, param));
	#endif
	}

	void NormalJason::getMulticastInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();
		//const IpcSysJsonPara::MulticastParam_t* pstMulticast = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
		const IpcSysJsonPara::MulticastParam_t* pstMulticast = NULL;
		GetStructPtrM(pstMulticast, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

		spcltmpDom->AddMember("Multicast", pstMulticast->MulticastSwitch, allocator);
		spcltmpDom->AddMember("MainMulticastAddr", std::string(pstMulticast->MainMulticastAddr), allocator);
		spcltmpDom->AddMember("MainMulticastPort", pstMulticast->MainMulticastPort, allocator);
		if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_QTECH)
		{
			spcltmpDom->AddMember("SubMulticast", pstMulticast->SubMulticastwitch, allocator);
			spcltmpDom->AddMember("SubMulticastAddr", pstMulticast->SubMulticastAddr, allocator);
			spcltmpDom->AddMember("SubMulticastPort", pstMulticast->SubMulticastPort, allocator);
		}

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getMulticastInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setMulticastInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setMulticastInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::MulticastParam_t stMulticastParam, stMulticastParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam);
		rs_memcpy_s(&stMulticastParamBp, sizeof(stMulticastParam), &stMulticastParam, sizeof(stMulticastParam));

		BOOST_AUTO(itr, in.FindMember("Multicast"));
		if(itr != in.MemberEnd() && itr->value.IsInt())
		{
		   stMulticastParam.MulticastSwitch= itr->value.GetInt();
		}

		BOOST_AUTO(itr1, in.FindMember("MainMulticastAddr"));
		if(itr1 != in.MemberEnd() && itr1->value.IsString())
		{
		   std::string spcltmMulticastAddr = itr1->value.GetString();
		   rs_strncpy_s(stMulticastParam.MainMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr), spcltmMulticastAddr.c_str(), sizeof(stMulticastParam.MainMulticastAddr)-1);
		}

		BOOST_AUTO(itr2, in.FindMember("MainMulticastPort"));
		if(itr2 != in.MemberEnd() && itr2->value.IsInt())
		{
		   stMulticastParam.MainMulticastPort = itr2->value.GetInt();
		}
		if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_QTECH)
		{
			BOOST_AUTO(itr3, in.FindMember("SubMulticast"));
			if(itr3 != in.MemberEnd() && itr3->value.IsInt())
			{
			   stMulticastParam.SubMulticastwitch = itr3->value.GetInt();
			}

			BOOST_AUTO(itr4, in.FindMember("SubMulticastAddr"));
			if(itr4 != in.MemberEnd() && itr4->value.IsString())
			{
				std::string spcltmSubMulticastAddr = itr4->value.GetString();
				rs_strncpy_s(stMulticastParam.SubMulticastAddr, sizeof(stMulticastParam.SubMulticastAddr), spcltmSubMulticastAddr.c_str(), sizeof(stMulticastParam.SubMulticastAddr)-1);

			}

			BOOST_AUTO(itr5, in.FindMember("SubMulticastPort"));
			if(itr5 != in.MemberEnd() && itr5->value.IsInt())
			{
			   stMulticastParam.SubMulticastPort = itr5->value.GetInt();
			}
		}

		if(0 != memcmp(&stMulticastParamBp, &stMulticastParam, sizeof(stMulticastParam)))
		{
		    rs_strncpy_s(stMulticastParam.MobileMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr), stMulticastParam.MainMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr)-1);
			rs_strncpy_s(stMulticastParam.AudioMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr), stMulticastParam.MainMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr)-1);
			rs_strncpy_s(stMulticastParam.MetadataMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr), stMulticastParam.MainMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr)-1);

			if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_QTECH)
			{
				rs_strncpy_s(stMulticastParam.SubMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr), stMulticastParam.MainMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr)-1);
				stMulticastParam.SubMulticastPort = stMulticastParam.MainMulticastPort + 2;
			}

			stMulticastParam.MobileMulticastPort = stMulticastParam.MainMulticastPort + 4;
			stMulticastParam.AudioMulticastPort = stMulticastParam.MainMulticastPort + 8;
			stMulticastParam.MetadataMulticastPort = stMulticastParam.MainMulticastPort + 12;


    		//const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    		const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = NULL;
			GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    		//const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
    		const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
			GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
    		//const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewEmailParam_t>(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
    		const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = NULL;
			GetStructPtrM(pstEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
    		//const IpcSysJsonPara::RtspParam_t *pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
    		const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
			GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
    		//const IpcSysJsonPara::NewFtpParam_t* pstFtp =  pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewFtpParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
    		const IpcSysJsonPara::NewFtpParam_t* pstFtp = NULL;
			GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

            std::vector<RS_U32> vu32Port;
            RS_BOOL bPortConflict = RS_FALSE;

            vu32Port.push_back(stMulticastParam.MainMulticastPort);
            vu32Port.push_back(stMulticastParam.SubMulticastPort);
            vu32Port.push_back(stMulticastParam.MobileMulticastPort);
            vu32Port.push_back(stMulticastParam.AudioMulticastPort);
            vu32Port.push_back(stMulticastParam.MetadataMulticastPort);
            vu32Port.push_back(pstNetGenParam->ClientPort);
            vu32Port.push_back(pstNetGenParam->WebPort);
            vu32Port.push_back(pstNetGenParam->MobilePort);
            vu32Port.push_back(pstHttpsParam->HttpsPort);
            vu32Port.push_back(pstRtspParam->RtspPort);
            vu32Port.push_back(pstEmailParam->Port);
            vu32Port.push_back(pstFtp->FtpPort);
            vu32Port.push_back(ONVIF_ALARM_PORT);

            if(vu32Port.size() > 1)
            {
                std::sort(vu32Port.begin(), vu32Port.end());
                std::vector<RS_U32>::iterator iter = vu32Port.begin();
                do
                {
                    if((iter + 1 != vu32Port.end()) && (*iter == *(iter + 1)))
                    {
                        bPortConflict = RS_TRUE;
                        break;
                    }
                }
                while(++iter != vu32Port.end());
            }

            if(!VALID_PORT(stMulticastParam.MainMulticastPort) || !VALID_PORT(stMulticastParam.SubMulticastPort) || \
            !VALID_PORT(stMulticastParam.MobileMulticastPort) || !VALID_PORT(stMulticastParam.AudioMulticastPort) || \
            !VALID_PORT(stMulticastParam.MetadataMulticastPort) || (bPortConflict == RS_TRUE))
    		{
            	DEBUG("network port error or conflict ...");
                respond_lock lock(m_stRespondLock);
        		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setMulticastInfo", NULL};
        		m_ltNetRespond.push_back(sttmpNetRes);
    			return;
    		}

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &stMulticastParamBp, &stMulticastParam);
		}

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setMulticastInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getOnvifHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();

		//const IpcSysJsonPara::OnvifParam_t *pstOnvifSet = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OnvifParam_t>(IpcSysJsonPara::TYPE_NETWORK_ONVIF);
		const IpcSysJsonPara::OnvifParam_t* pstOnvifSet = NULL;
		GetStructPtrM(pstOnvifSet, IpcSysJsonPara::OnvifParam_t, IpcSysJsonPara::TYPE_NETWORK_ONVIF);
		spcltmpDom->AddMember("OnvifSwitch", pstOnvifSet->OnvifSwitch, allocator);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getOnvif", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setOnvifHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

		if (!in.IsObject())
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setOnvif", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::OnvifParam_t stOnvifSetParam = {0};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifSetParam);

		BOOST_AUTO(itr, in.FindMember("OnvifSwitch"));
		if(itr != in.MemberEnd() && itr->value.IsInt())
		{
		   stOnvifSetParam.OnvifSwitch = itr->value.GetInt();
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifSetParam, true);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setOnvif", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getpirScheduleInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		#if 0
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);
		const IpcSysJsonPara::PirScheduleParam_t* pPirScheduleParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PirScheduleParam_t>(IpcSysJsonPara::TYPE_PIR_SCHEDULE_SET);
		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			{
				hl::json::Value cltmpVal3(hl::json::kArrayType);
				for (int j = 0; j < 8; j++)
				{
					hl::json::Value cltmpVal4(hl::json::kArrayType);
					for (int k = 0; k < 48; k++)
					{
						cltmpVal4.PushBack(pPirScheduleParam->TimeSchedule[i][j][k],
										   cltmpAltor);
					}

					cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
				}

				cltmpVal2.AddMember("TimeSchedule", cltmpVal3, cltmpAltor);
			}
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		#endif
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getpirSchedule", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setpirScheduleInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setpirScheduleInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		#if 0
		IpcSysJsonPara::PirScheduleParam_t PirScheduleParam[MAX_CHN_NUM], PirScheduleParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, PirScheduleParam);
		rs_memcpy_s(PirScheduleParamBp, sizeof(PirScheduleParam), PirScheduleParam, sizeof(PirScheduleParam));
		if (in.HasMember("Channel"))
		{
			 hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				int itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				if (cltmpVal1.HasMember("Channel")
						&& cltmpVal1["Channel"].IsInt())
					itmpChn = cltmpVal1["Channel"].GetInt();

				if (-1 == itmpChn || itmpChn > MAX_CHN_NUM)
					continue;

				if (cltmpVal1.HasMember("TimeSchedule"))
				{
					const hl::json::Value &cltmpVal2 = cltmpVal1["TimeSchedule"];
					if (cltmpVal2.IsArray())
					{
						unsigned int uitmpLen1 = cltmpVal2.Size();
						for (unsigned int j = 0;j < uitmpLen1 && j < 8;j++)
						{
							const hl::json::Value &cltmpVal3 = cltmpVal2[j];
							if (cltmpVal3.IsArray())
							{
								unsigned int uitmpLen2 = cltmpVal3.Size();
								for (unsigned int k = 0;k < uitmpLen2 && k < 48;k++)
								{
									if (cltmpVal3[k].IsInt())
									{
										PirScheduleParam->TimeSchedule[i][j][k]
												= cltmpVal3[k].GetInt();
									}
								}
							}
						}
					}
				}
			}
		}
		if(0 != memcmp(PirScheduleParam, PirScheduleParamBp, sizeof(PirScheduleParam)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PIR_SCHEDULE_SET, PirScheduleParam, true);
		}
		#endif
        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setpirScheduleInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
		
	}

	void NormalJason::getBasicInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
	    spcltmpDom->SetObject();
	    hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		
		std::string CurTimeStr;	
		std::string DeviceName;
		std::string AppVersion;
		
		RS_S8 TimeZoneRange[32] = {0,};
		RS_S8 s8CurTime[64] = {0,};

		//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
		GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		//const IpcSysJsonPara::NtpParam_t* pNtpParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NtpParam_t>(IpcSysJsonPara::TYPE_SYSTEM_NTP);
		const IpcSysJsonPara::NtpParam_t* pNtpParam = NULL;
		GetStructPtrM(pNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
		//const IpcSysJsonPara::DstParam_t* pDstParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DstParam_t>(IpcSysJsonPara::TYPE_SYSTEM_DST);
		const IpcSysJsonPara::DstParam_t* pDstParam = NULL;
		GetStructPtrM(pDstParam, IpcSysJsonPara::DstParam_t, IpcSysJsonPara::TYPE_SYSTEM_DST);
		//const IpcSysJsonPara::SysGeneralParam_t* pSysGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pSysGeneralParam = NULL;
		GetStructPtrM(pSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);

		DeviceName = pKeyParam->DeviceName;
		spcltmpDom->AddMember("DeviceName", DeviceName, cltmpAltor);
		
		DateTime_t stCurTime = SysTimeManage::GetSysTime();
		rs_sprintf_s(s8CurTime, sizeof(s8CurTime), "%04d-%02d-%02d %02d:%02d:%02d",stCurTime.year, stCurTime.month, stCurTime.day, stCurTime.hour, stCurTime.minute, stCurTime.second);
		CurTimeStr = s8CurTime;
		spcltmpDom->AddMember("DataTime", CurTimeStr, cltmpAltor);
			
	    hl::json::Value cltmpVal1(hl::json::kArrayType);
		for(RS_S32 i = 0; i < 34; i++)
		{	
			GetGMTTimeZoneStr((i - 14), TimeZoneRange, sizeof(TimeZoneRange));
			cltmpVal1.PushBack(hl::json::Value(TimeZoneRange, cltmpAltor).Move(), cltmpAltor);
			rs_memset_s(TimeZoneRange, sizeof(TimeZoneRange), 0, sizeof(TimeZoneRange));	
		}
		spcltmpDom->AddMember("TimeZoneRange", cltmpVal1, cltmpAltor);
		spcltmpDom->AddMember("selectTimeZone", pNtpParam->TimeZone, cltmpAltor);
		spcltmpDom->AddMember("DST", pDstParam->DstSwitch, cltmpAltor);
		
		RS_S32 s32LEDStatus = 0;
		if(pSysGeneralParam->SystremLightSwitch == 0)
		{
			s32LEDStatus = 1;
		}
		else
		{
			s32LEDStatus = 0;
		}
		
		spcltmpDom->AddMember("LEDStatus", s32LEDStatus, cltmpAltor);
		AppVersion = pIpcJParmManage().getFuncSwitch()->AppVersion;
		spcltmpDom->AddMember("FirmwareVersion", AppVersion, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getBasicInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setBasicInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
	    AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setBasicInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}	
		std::string DeviceName;
		ReadOnlyparam_t stReadOnlyParam;
		IpcSysJsonPara::KeyParam_t keyParam, keyParambp;
		IpcSysJsonPara::DstParam_t DstParam, dstParambp;
		IpcSysJsonPara::NtpParam_t NtpParam, ntpParambp;
		IpcSysJsonPara::SysGeneralParam_t stSysGeneralParam, stSysGeneralParambp;
		IpcSysJsonPara::OSDParam_t OsdPram[MAX_CHN_NUM][MAX_OSD_NUM], OsdPrambp[MAX_CHN_NUM][MAX_OSD_NUM];
		
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, keyParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, DstParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, NtpParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, NtpParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram);
		pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);

		rs_memcpy_s(&keyParambp, sizeof(IpcSysJsonPara::KeyParam_t), &keyParam, sizeof(IpcSysJsonPara::KeyParam_t));
		rs_memcpy_s(&dstParambp, sizeof(IpcSysJsonPara::DstParam_t), &DstParam, sizeof(IpcSysJsonPara::DstParam_t));
		rs_memcpy_s(&ntpParambp, sizeof(IpcSysJsonPara::NtpParam_t), &NtpParam, sizeof(IpcSysJsonPara::NtpParam_t));
		rs_memcpy_s(&stSysGeneralParambp, sizeof(IpcSysJsonPara::SysGeneralParam_t), &stSysGeneralParam, sizeof(IpcSysJsonPara::SysGeneralParam_t));
		rs_memcpy_s(&OsdPrambp, sizeof(OsdPrambp), &OsdPram, sizeof(OsdPrambp));
		
		BOOST_AUTO(itr, in.FindMember("DeviceName"));	
		if(itr != in.MemberEnd() && itr->value.IsString())
		{
			DeviceName = itr->value.GetString();
			if(0 != strncmp(keyParam.DeviceName , DeviceName.c_str(), sizeof(keyParam.DeviceName)))
			{
				if(strlen(DeviceName.c_str()) < sizeof(keyParam.DeviceName))
				{	
					rs_memset_s(keyParam.DeviceName, sizeof(keyParam.DeviceName), 0, sizeof(keyParam.DeviceName));
					rs_strncpy_s(keyParam.DeviceName, sizeof(keyParam.DeviceName), DeviceName.c_str(), sizeof(keyParam.DeviceName)-1);
					rs_memset_s(OsdPram[0][OSD_CHN_NAME].Content, sizeof(OsdPram[0][OSD_CHN_NAME].Content), 0, sizeof(OsdPram[0][OSD_CHN_NAME].Content));
					rs_strncpy_s(OsdPram[0][OSD_CHN_NAME].Content, sizeof(OsdPram[0][OSD_CHN_NAME].Content), DeviceName.c_str(), sizeof(OsdPram[0][OSD_CHN_NAME].Content)-1);
				}
			}
		}
		
		if(in.HasMember("selectTimeZone") && in["selectTimeZone"].IsInt())
		{
			if(NtpParam.TimeZone != in["selectTimeZone"].GetInt())
			{
				NtpParam.TimeZone = in["selectTimeZone"].GetInt();
			}
		}
		
		if(in.HasMember("DST") && in["DST"].IsInt())
		{
			if(DstParam.DstSwitch != in["DST"].GetInt())
			{
				DstParam.DstSwitch = in["DST"].GetInt();
			}
		}
		
		if(in.HasMember("LEDStatus") && in["LEDStatus"].IsInt())
		{
			int s32LEDStatus = in["LEDStatus"].GetInt();
			if(s32LEDStatus)
			{
				stSysGeneralParam.SystremLightSwitch = 0;
			}
			else 
			{	
				stSysGeneralParam.SystremLightSwitch = 1;
			}
		}


		if((0 != memcmp(&stSysGeneralParam, &stSysGeneralParambp, sizeof(IpcSysJsonPara::SysGeneralParam_t))))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam, true);
		}

		if((0 != memcmp(&NtpParam, &ntpParambp, sizeof(IpcSysJsonPara::NtpParam_t))))
		{	
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, NtpParam, true);
			DateTime_t stDatetime = {0};
			ChangeSystemTimeAndZone(NtpParam.TimeZone, stDatetime);
            stDateTime += 2000;
			SysTimeManage::SetSysTime(&stDateTime);
		}
	
		if((0 != memcmp(&DstParam, &dstParambp, sizeof(IpcSysJsonPara::DstParam_t))))
		{		
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, DstParam, true);		
			sleep(1);
		}

		if((0 != memcmp(&keyParam, &keyParambp, sizeof(IpcSysJsonPara::KeyParam_t))) || (0 != memcmp(&OsdPram, &OsdPrambp, sizeof(OsdPram))))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, (RS_VOID *)-1, (RS_VOID *)-1);

			if(0 != strncmp(stReadOnlyParam.DeviceName, keyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName)))
			{
				rs_memset_s(stReadOnlyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName), 0, sizeof(stReadOnlyParam.DeviceName));
				rs_strncpy_s(stReadOnlyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName), keyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName)-1);				
				pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam);
			}

			MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
			SET_JSON_PARAME_CB(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, keyParam, RS_TRUE, MainThread::blocked_restart_callback);
			while(MainThread::Instance()->m_bBlockedRestart)    mSleep(10);

			ALARM_INFO_S alarmInfo;
			rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
			alarmInfo.AlarmType = DEVNAME_CHANGE_E;
			AlarmList::Instance()->WriteAlarmIntoList(&alarmInfo);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setBasicInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);	
	}

	void NormalJason::getVideoControlHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
	   	AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
	    spcltmpDom->SetObject();
	    hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
			
		//const IpcSysJsonPara::OSDParam_t (*pOsdParam)[MAX_OSD_NUM] = (const IpcSysJsonPara::OSDParam_t (*)[MAX_OSD_NUM])pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OSDParam_t>(IpcSysJsonPara::TYPE_LIVE_OSD);
		const IpcSysJsonPara::OSDParam_t (*pOsdParam)[MAX_OSD_NUM] = NULL;
		GetStructPtrArrayM(pOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
		//const IpcSysJsonPara::CameraParam_t *pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);	
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		//const IpcSysJsonPara::ColorParam_t *pColorParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ColorParam_t>(IpcSysJsonPara::TYPE_RECORD_COLOR);	
		const IpcSysJsonPara::ColorParam_t* pColorParam = NULL;
		GetStructPtrM(pColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);
		//const IpcSysJsonPara::VolumeParam_t* pVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
		const IpcSysJsonPara::VolumeParam_t* pVolume = NULL;
		GetStructPtrM(pVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

		hl::json::Value cltmpVal1(hl::json::kArrayType);
		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			if(pCamera->IRCutMode == 0)
			{
				cltmpVal2.AddMember("NightView", 1, cltmpAltor);
			}
			else if(pCamera->IRCutMode == 1)
			{		
				cltmpVal2.AddMember("NightView", 0, cltmpAltor);
			}
			else
			{		
				cltmpVal2.AddMember("NightView", 0, cltmpAltor);
			}
					
			cltmpVal2.AddMember("ShowTime", pOsdParam[i][OSD_PREVIEW_TIME].OSDSwitch, cltmpAltor);
			cltmpVal2.AddMember("ShowCameraName", pOsdParam[i][OSD_PREVIEW_TIME].OSDSwitch, cltmpAltor);		
			cltmpVal2.AddMember("WDR", pCamera->DwdrMode, cltmpAltor);
			hl::json::Value cltmpVal3(hl::json::kObjectType);
			{
				cltmpVal3.AddMember("Range", 10, cltmpAltor);
				cltmpVal3.AddMember("Bright", BrightnessLlevelConversion(pColorParam->Bright, RS_FALSE), cltmpAltor);
			}	
			cltmpVal2.AddMember("Brightness", cltmpVal3, cltmpAltor);
			if(pCamera->Flip == 0 && pCamera->Rotate == 0 && pCamera->Mirror == 0)
			{
				cltmpVal2.AddMember("FlipAndRotate", 0, cltmpAltor);
			}
			else if(pCamera->Flip == 1 && pCamera->Rotate == 0 && pCamera->Mirror == 0)
			{
				cltmpVal2.AddMember("FlipAndRotate", 1, cltmpAltor);
			}
			else if(pCamera->Flip == 0 && pCamera->Rotate == 2 && pCamera->Mirror == 0)
			{
				cltmpVal2.AddMember("FlipAndRotate", 2, cltmpAltor);
			}
			else if(pCamera->Flip == 0 && pCamera->Rotate == 0 && pCamera->Mirror == 1)
			{
				cltmpVal2.AddMember("FlipAndRotate", 3, cltmpAltor);
			}
			else
			{
				cltmpVal2.AddMember("FlipAndRotate", 0, cltmpAltor);
			}
					
			hl::json::Value cltmpVal4(hl::json::kObjectType);
			{
				cltmpVal4.AddMember("AiRange", 10, cltmpAltor);
				cltmpVal4.AddMember("AiVolume", pVolume->MicInVolume, cltmpAltor);
				cltmpVal4.AddMember("AoRange", 10, cltmpAltor);
				cltmpVal4.AddMember("AoVolume", pVolume->LineOutVolume, cltmpAltor);
			}
			cltmpVal2.AddMember("Audio", cltmpVal4, cltmpAltor);
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getVideoControl", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setVideoControlHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
	    AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setVideoControl", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::OSDParam_t 		stOsdPram[MAX_CHN_NUM][MAX_OSD_NUM];
		IpcSysJsonPara::CameraParam_t  	stCamera[MAX_CHN_NUM], stCameraBp[MAX_CHN_NUM];
		IpcSysJsonPara::ColorParam_t 	stColorParam[MAX_CHN_NUM], stColorParamBp[MAX_CHN_NUM];	
		IpcSysJsonPara::VolumeParam_t 	stVolumeParam[MAX_CHN_NUM], stVolumeParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdPram);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam);	
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
		rs_memcpy_s(stCameraBp, sizeof(IpcSysJsonPara::CameraParam_t), stCamera, sizeof(IpcSysJsonPara::CameraParam_t));
		rs_memcpy_s(stColorParamBp, sizeof(IpcSysJsonPara::ColorParam_t), stColorParam, sizeof(IpcSysJsonPara::ColorParam_t));
		rs_memcpy_s(stVolumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), stVolumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));
			
		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
				
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				int itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
			
				if (-1 == itmpChn || itmpChn > MAX_CHN_NUM)
				{
					continue;
				}

				if (cltmpVal1.HasMember("NightView") && cltmpVal1["NightView"].IsInt())
				{
					if(cltmpVal1["NightView"].GetInt() == 0)
					{
						stCamera[itmpChn].IRCutMode = 1;
					}
					else if(cltmpVal1["NightView"].GetInt() == 1)
					{
						stCamera[itmpChn].IRCutMode = 0;
					}
					else
					{
						stCamera[itmpChn].IRCutMode = 0;
					}
				}			
				if (cltmpVal1.HasMember("ShowTime") && cltmpVal1["ShowTime"].IsInt())
				{
					stOsdPram[itmpChn][OSD_PREVIEW_TIME].OSDSwitch = cltmpVal1["ShowTime"].GetInt();
					stOsdPram[itmpChn][OSD_PREVIEW_TIME].OSDType   = OSD_PREVIEW_TIME;
				}					
				if (cltmpVal1.HasMember("WDR") && cltmpVal1["WDR"].IsInt())
				{
					stCamera[itmpChn].DwdrMode = cltmpVal1["WDR"].GetInt();
					
					if(stCamera[itmpChn].DwdrMode == 1)
					{
						stCamera[itmpChn].DwdrStrength = 0xff;
					}
					else
					{
						stCamera[itmpChn].DwdrStrength = 0x80;
					}
				}		
				if(cltmpVal1.HasMember("Brightness"))
				{					
					const hl::json::Value &cltmpVal2 = cltmpVal1["Brightness"];				
					if(cltmpVal2.HasMember("Bright") && cltmpVal2["Bright"].IsInt())
					{
						stColorParam[itmpChn].Bright = BrightnessLlevelConversion(cltmpVal2["Bright"].GetInt(), RS_TRUE);
					}
				}
				if(cltmpVal1.HasMember("FlipAndRotate") && cltmpVal1["FlipAndRotate"].IsInt())
				{
					switch(cltmpVal1["FlipAndRotate"].GetInt())
					{
						case 0:
							stCamera[itmpChn].Rotate = 0;
							stCamera[itmpChn].Flip = 0;
							stCamera[itmpChn].Mirror = 0;
							break;
						case 1:
							stCamera[itmpChn].Rotate = 0;
							stCamera[itmpChn].Flip = 1;
							stCamera[itmpChn].Mirror = 0;
							break;
						case 2:
							stCamera[itmpChn].Rotate = 2;
							stCamera[itmpChn].Flip = 0;
							stCamera[itmpChn].Mirror = 0;
							break;
						case 3:
							stCamera[itmpChn].Rotate = 0;
							stCamera[itmpChn].Flip = 0;
							stCamera[itmpChn].Mirror = 1;
							break;
						default:
							stCamera[itmpChn].Rotate = 0;
							stCamera[itmpChn].Flip = 0;
							stCamera[itmpChn].Mirror = 0;
							break;
					}
				}
					
				if(cltmpVal1.HasMember("Audio"))
				{	
					const hl::json::Value &cltmpVal3 = cltmpVal1["Audio"]; 			
					if(cltmpVal3.HasMember("AiVolume") && cltmpVal3["AiVolume"].IsInt())
					{
						stVolumeParam[itmpChn].MicInVolume = cltmpVal3["AiVolume"].GetInt();
					}			
					if(cltmpVal3.HasMember("AoVolume") && cltmpVal3["AoVolume"].IsInt())
					{
						stVolumeParam[itmpChn].LineOutVolume = cltmpVal3["AoVolume"].GetInt();
					}
				}
			}
		}	
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdPram, false);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, false);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam, true);
			
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraBp, stCamera);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParamBp, stVolumeParam);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam, stColorParamBp);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setVideoControl", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getEventInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
	    spcltmpDom->SetObject();
	    hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);
		
		//const IpcSysJsonPara::FloodLightParam_t* pstFloodLight = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FloodLightParam_t>(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		const IpcSysJsonPara::FloodLightParam_t* pstFloodLight = NULL;
		GetStructPtrM(pstFloodLight, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		//const IpcSysJsonPara::PreviewCtrl_t* pstPreviewCtrl = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PreviewCtrl_t>(IpcSysJsonPara::TYPE_PREVIEW_CTRL);
		const IpcSysJsonPara::PreviewCtrl_t* pstPreviewCtrl = NULL;
		GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
		//const IpcSysJsonPara::VolumeParam_t* pstVolumeParm = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
		const IpcSysJsonPara::VolumeParam_t* pstVolumeParm = NULL;
		GetStructPtrM(pstVolumeParm, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
		//const IpcSysJsonPara::MotionParam_t* pstMotionParam	= pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionParam_t>(IpcSysJsonPara::TYPE_ALARM_MOTION);	
		const IpcSysJsonPara::MotionParam_t* pstMotionParam = NULL;
		GetStructPtrM(pstMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
		//const IpcSysJsonPara::SoundDetectionParam_t* pstSoundParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SoundDetectionParam_t>(IpcSysJsonPara::TYPE_SOUND_DETECTION);
		const IpcSysJsonPara::SoundDetectionParam_t* pstSoundParam = NULL;
		GetStructPtrM(pstSoundParam, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);

		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);	
			cltmpVal2.AddMember("MotionDetection", 		pstMotionParam->MotionSwitch, cltmpAltor);
			cltmpVal2.AddMember("MotionDetectionLink", 	pstMotionParam->LightLinkage, cltmpAltor);
			cltmpVal2.AddMember("MotionSensitivity", 	7 - pstMotionParam->Sensitivity, cltmpAltor);
			cltmpVal2.AddMember("MotionSensitivityRange",  5, cltmpAltor);
			
			if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
			{
				cltmpVal2.AddMember("AudioSensitivityRange", 4, cltmpAltor);
				cltmpVal2.AddMember("AudioDetection", pstSoundParam->AudioAlarmSwitch, cltmpAltor);
				cltmpVal2.AddMember("AudioDetectionLinkAlarm", pstSoundParam->AlarmAudioLink, cltmpAltor);
				switch(pstSoundParam->SoundIntensity)
				{
					case 68:
					{
						cltmpVal2.AddMember("AudioSensitivity", 1, cltmpAltor);
					}
					break;
					case 47:
					{
						cltmpVal2.AddMember("AudioSensitivity", 2, cltmpAltor);
					}
					break;
					case 37:
					{
						cltmpVal2.AddMember("AudioSensitivity", 3, cltmpAltor);
					}
					break;
					case 27:
					{
						cltmpVal2.AddMember("AudioSensitivity", 4, cltmpAltor);
					}
					break;
					default	:
					{
						cltmpVal2.AddMember("AudioSensitivity", 2, cltmpAltor);
					}
					break;
				}
			}

			if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
			{
				cltmpVal2.AddMember("WarningDeterrenceSwitch", pstFloodLight->DeterrenceSwitch, cltmpAltor); 	
				hl::json::Value cltmpVal3(hl::json::kObjectType);
				cltmpVal3.AddMember("LightSwitch", pstFloodLight->FloodLightSwitch, cltmpAltor); 
				/*LightLevelSensitivity*/
				hl::json::Value cltmpVal7(hl::json::kObjectType);
				{
					cltmpVal7.AddMember("SensitivityRange", 4, cltmpAltor);
					cltmpVal7.AddMember("Sensitivity", pstFloodLight->Sensitivity%2 == 0 ? pstFloodLight->Sensitivity/2 : (pstFloodLight->Sensitivity/2) +1, cltmpAltor);
				}
				cltmpVal3.AddMember("LightSensitivity", cltmpVal7, cltmpAltor); 
				/*LightLevel*/
				hl::json::Value cltmpVal4(hl::json::kObjectType);
				{
					cltmpVal4.AddMember("LevelRange", 5, cltmpAltor);
					cltmpVal4.AddMember("Level", pstPreviewCtrl->FloodLightValue%20 == 0 ? pstPreviewCtrl->FloodLightValue/20 : (pstPreviewCtrl->FloodLightValue/20) + 1, cltmpAltor);
				}
				cltmpVal3.AddMember("LightLevel", cltmpVal4, cltmpAltor);
				/*Durration*/
				hl::json::Value cltmpVal5(hl::json::kObjectType);
				{
					cltmpVal5.AddMember("LightDurationMinRange", 5, cltmpAltor);
					cltmpVal5.AddMember("LightDurationMaxRange", 180, cltmpAltor);
					cltmpVal5.AddMember("LightDuration", pstFloodLight->BrightTime, cltmpAltor);
					cltmpVal5.AddMember("SirenDurationMinRange", 5, cltmpAltor);
					cltmpVal5.AddMember("SirenDurationMaxRange", 180, cltmpAltor);
					cltmpVal5.AddMember("SirenDuration", pstFloodLight->SirenTime, cltmpAltor);
				}
				cltmpVal3.AddMember("Duration", cltmpVal5, cltmpAltor);
				//cltmpVal3.AddMember("LightColorImageSwitch", pstFloodLight->ColorImageCtrl, cltmpAltor);
				cltmpVal3.AddMember("LightDeterrenceMode", pstFloodLight->FloodLightMode == 0 ? 0:1, cltmpAltor);
				cltmpVal3.AddMember("SirenSwitch", pstFloodLight->SirenSwitch, cltmpAltor);
				/*SirenLevel*/
				hl::json::Value cltmpVal6(hl::json::kObjectType);
				{
					cltmpVal6.AddMember("SirenRange", 5, cltmpAltor);			
					cltmpVal6.AddMember("Level", pstVolumeParm->SirenVolume%2 == 0 ? pstVolumeParm->SirenVolume/2 : (pstVolumeParm->SirenVolume/2) + 1, cltmpAltor);
				}
				cltmpVal3.AddMember("SirenLevel", cltmpVal6, cltmpAltor);
				cltmpVal2.AddMember("WarningDeterrence", cltmpVal3, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getEventInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setEventInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
	    AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setEventInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM], stMotionParamBp[MAX_CHN_NUM];		
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
		rs_memcpy_s(&stMotionParamBp, sizeof(stMotionParam), &stMotionParam, sizeof(stMotionParam));

		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				int itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
		
				if (-1 == itmpChn || itmpChn > MAX_CHN_NUM)
				{
					continue;
				}

				if (cltmpVal1.HasMember("MotionDetection") && cltmpVal1["MotionDetection"].IsInt())
				{
					stMotionParam[itmpChn].MotionSwitch = cltmpVal1["MotionDetection"].GetInt();
				}
				if (cltmpVal1.HasMember("MotionSensitivity") && cltmpVal1["MotionSensitivity"].IsInt())
				{
					stMotionParam[itmpChn].Sensitivity = 7 - cltmpVal1["MotionSensitivity"].GetInt();
				}

				if(cltmpVal1.HasMember("MotionDetectionLink") && cltmpVal1["MotionDetectionLink"].IsInt())
				{
					stMotionParam[itmpChn].LightLinkage = cltmpVal1["MotionDetectionLink"].GetInt();
				}
				/*SoundDetectionEnable*/
				if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
				{
					IpcSysJsonPara::SoundDetectionParam_t stSoundParam[MAX_CHN_NUM],stSoundParamBp[MAX_CHN_NUM];
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundParam);
					rs_memcpy_s(&stSoundParamBp,sizeof(stSoundParam),&stSoundParam,sizeof(stSoundParam));
					
					if (cltmpVal1.HasMember("AudioDetection") && cltmpVal1["AudioDetection"].IsInt())
					{
						stSoundParam[itmpChn].AudioAlarmSwitch = cltmpVal1["AudioDetection"].GetInt();
						if(stSoundParam[itmpChn].AudioAlarmSwitch)
						{
							stSoundParam[itmpChn].EmailLink = RS_TRUE;
							stSoundParam[itmpChn].RiseSwitch = RS_TRUE;
						}
						else
						{
							stSoundParam[itmpChn].EmailLink = RS_FALSE;
							stSoundParam[itmpChn].RiseSwitch = RS_FALSE;
							stSoundParam[itmpChn].DeclineSwitch = RS_FALSE;
						}
					}
					if (cltmpVal1.HasMember("AudioSensitivity") && cltmpVal1["AudioSensitivity"].IsInt())
					{
						stSoundParam[itmpChn].RiseSensitivity = 100;
						switch(cltmpVal1["AudioSensitivity"].GetInt())
						{
							case 1:
							{
								stSoundParam[itmpChn].DeclineSensitivity = 30;
								stSoundParam[itmpChn].SoundIntensity = 68;
								break;
							}
							case 2:	
							{
								stSoundParam[itmpChn].DeclineSensitivity = 50;
								stSoundParam[itmpChn].SoundIntensity = 47;
								break;
							}
							case 3:	
							{
								stSoundParam[itmpChn].DeclineSensitivity = 75;
								stSoundParam[itmpChn].SoundIntensity = 37;
								break;
							}
							case 4:	
							{
								stSoundParam[itmpChn].DeclineSensitivity = 100;
								stSoundParam[itmpChn].SoundIntensity = 27;
								break;
							}
							default:break;
						}
					}
					if (cltmpVal1.HasMember("AudioDetectionLinkAlarm") && cltmpVal1["AudioDetectionLinkAlarm"].IsInt())
					{
						stSoundParam[itmpChn].AlarmAudioLink = cltmpVal1["AudioDetectionLinkAlarm"].GetInt();
					}

					if(0 != memcmp(&stSoundParam, &stSoundParamBp, sizeof(stSoundParam)))
					{
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundParam, false);
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SOUND_DETECTION, &stSoundParamBp, &stSoundParam); 
					}
				}

				/*FloodLightFlag*/
				if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
				{
					IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl,stPreviewCtrlBk; 
					IpcSysJsonPara::VolumeParam_t stVolumeParam, stVolumeParamBp;
					IpcSysJsonPara::FloodLightParam_t stFloodLightParam,stFloodLightParamBk;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
					rs_memcpy_s(&stPreviewCtrlBk, sizeof(IpcSysJsonPara::PreviewCtrl_t), &stPreviewCtrl, sizeof(IpcSysJsonPara::PreviewCtrl_t));
					rs_memcpy_s(&stVolumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), &stVolumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));
					rs_memcpy_s(&stFloodLightParamBk, sizeof(IpcSysJsonPara::FloodLightParam_t), &stFloodLightParam, sizeof(IpcSysJsonPara::FloodLightParam_t));
					
					if(cltmpVal1.HasMember("WarningDeterrenceSwitch") && cltmpVal1["WarningDeterrenceSwitch"].IsInt())
					{
						stFloodLightParam.DeterrenceSwitch = cltmpVal1["WarningDeterrenceSwitch"].GetInt();
					}
					
					if (cltmpVal1.HasMember("WarningDeterrence"))
					{
						hl::json::document cltmpDomSplit1;
						cltmpDomSplit1.SetArray();
						cltmpDomSplit1.CopyFrom(cltmpVal1["WarningDeterrence"], cltmpDomSplit1.GetAllocator());
						const hl::json::Value &cltmpVal2 = cltmpDomSplit1;

						
						if(cltmpVal2.HasMember("LightSensitivity"))
						{
							hl::json::document cltmpDomSplit2;
							cltmpDomSplit2.SetArray();
							cltmpDomSplit2.CopyFrom(cltmpVal2["LightSensitivity"], cltmpDomSplit2.GetAllocator());
							BOOST_AUTO(iter_preset2, cltmpDomSplit2.FindMember("Sensitivity"));
							if(iter_preset2 != in.MemberEnd() && iter_preset2->value.IsInt())
							{
								stFloodLightParam.Sensitivity = iter_preset2->value.GetInt() * 2;
							}
						}

						if(cltmpVal2.HasMember("LightLevel"))
						{
							hl::json::document cltmpDomSplit2;
							cltmpDomSplit2.SetArray();
							cltmpDomSplit2.CopyFrom(cltmpVal2["LightLevel"], cltmpDomSplit2.GetAllocator());
							BOOST_AUTO(iter_preset3, cltmpDomSplit2.FindMember("Level"));
							if(iter_preset3 != in.MemberEnd() && iter_preset3->value.IsInt())
							{
								stPreviewCtrl.FloodLightValue = iter_preset3->value.GetInt() * 20;
							}

						}

						if(cltmpVal2.HasMember("SirenLevel"))
						{
							hl::json::document cltmpDomSplit2;
							cltmpDomSplit2.SetArray();
							cltmpDomSplit2.CopyFrom(cltmpVal2["SirenLevel"], cltmpDomSplit2.GetAllocator());
							BOOST_AUTO(iter_preset10, cltmpDomSplit2.FindMember("Level"));
							if(iter_preset10 != in.MemberEnd() && iter_preset10->value.IsInt())
							{
								stVolumeParam.SirenVolume = iter_preset10->value.GetInt() * 2;
							}
						}

						if(cltmpVal2.HasMember("Duration"))
						{
							hl::json::document cltmpDomSplit2;
							cltmpDomSplit2.SetArray();
							cltmpDomSplit2.CopyFrom(cltmpVal2["Duration"], cltmpDomSplit2.GetAllocator());
							BOOST_AUTO(iter_preset4, cltmpDomSplit2.FindMember("LightDuration"));
							if(iter_preset4 != in.MemberEnd() && iter_preset4->value.IsInt())
							{
								stFloodLightParam.BrightTime = iter_preset4->value.GetInt();
							}
							
							BOOST_AUTO(iter_preset5, cltmpDomSplit2.FindMember("SirenDuration"));
							if(iter_preset5 != in.MemberEnd() && iter_preset5->value.IsInt())
							{
								stFloodLightParam.SirenTime = iter_preset5->value.GetInt();
							}
						}
						
						/*BOOST_AUTO(iter_preset6, cltmpDomSplit1.FindMember("LightColorImageSwitch"));
						if(iter_preset6 != in.MemberEnd() && iter_preset6->value.IsInt())
						{
							stFloodLightParam.ColorImageCtrl = iter_preset6->value.GetInt();
						}*/
						
						BOOST_AUTO(iter_preset7, cltmpDomSplit1.FindMember("LightSwitch"));
						if(iter_preset7 != in.MemberEnd() && iter_preset7->value.IsInt())
						{
							stFloodLightParam.FloodLightSwitch = iter_preset7->value.GetInt();
						}

						BOOST_AUTO(iter_preset8, cltmpDomSplit1.FindMember("LightDeterrenceMode"));
						if(iter_preset8 != in.MemberEnd() && iter_preset8->value.IsInt())
						{
							int mode = iter_preset8->value.GetInt();
							if(mode == 0)
							{
								stFloodLightParam.FloodLightMode = 0;
								stFloodLightParam.ColorImageCtrl = SWITCH_ON;
							}
							else if(mode == 1)
							{
								stFloodLightParam.FloodLightMode = 1;
								stFloodLightParam.StrobeFrequency = 1;
								stFloodLightParam.ColorImageCtrl = SWITCH_OFF;
							}
						}

						BOOST_AUTO(iter_preset9, cltmpDomSplit1.FindMember("SirenSwitch"));
						if(iter_preset9 != in.MemberEnd() && iter_preset9->value.IsInt())
						{
							stFloodLightParam.SirenSwitch = iter_preset9->value.GetInt();
						}

						
						if(0 != memcmp(&stPreviewCtrl, &stPreviewCtrlBk, sizeof(IpcSysJsonPara::PreviewCtrl_t)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, &stPreviewCtrlBk, &stPreviewCtrl);
						}
						if(0 != memcmp(&stVolumeParam, &stVolumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
						}
						if(0 != memcmp(&stFloodLightParam, &stFloodLightParamBk, sizeof(IpcSysJsonPara::FloodLightParam_t)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &stFloodLightParamBk, &stFloodLightParam);
						}	
					}
					
					if((pIpcJParmManage().getFuncSwitch()->FloodLightFlag) || \
						(pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable) || \
						(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag))
					{
						LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_MAX);
					}
				}
			}
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, &stMotionParamBp, &stMotionParam);	
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setEventInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getRECInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
	    spcltmpDom->SetObject();
		if(!pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getRECInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
	
	    hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);
		//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
		const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
		GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);	
		//const IpcSysJsonPara::StorageDevParam_t* pStorageDev = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::StorageDevParam_t>(IpcSysJsonPara::TYPE_STORAGE_DEVICE);
		const IpcSysJsonPara::StorageDevParam_t* pStorageDev = NULL;
		GetStructPtrM(pStorageDev, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);	

		for(RS_S32 i = 0; i < MAX_HDD_NUM; i++)
		{
			HDD_STATE_E enState = HDDS_NONE;
			RS_S32 active = 0;
			RS_U64 TotalSize = 0,TotalTime = 0, FreeSpace = 0, FreeTime = 0;
			if(CHddManage::Instance()->GetHddStateInfo(i, &enState, &TotalSize, &TotalTime,&FreeSpace, &FreeTime, &active))
			{
				hl::json::Value cltmpVal2(hl::json::kObjectType);

				cltmpVal2.AddMember("HddNo", i, cltmpAltor);
				cltmpVal2.AddMember("HddType", 2, cltmpAltor);
				cltmpVal2.AddMember("HddState", enState, cltmpAltor);
				
				if (HDDS_OK == enState || HDDS_FULL == enState || HDDS_RDONLY == enState /*|| HDDS_LIMITS == enState*/)
				{
					cltmpVal2.AddMember("HddTotalSize", (uint64_t)TotalSize / 1024, cltmpAltor);
					cltmpVal2.AddMember("HddFreeSize", (uint64_t)FreeSpace / 1024, cltmpAltor);
				}
				else
				{
					cltmpVal2.AddMember("HddTotalSize", 0, cltmpAltor);
					cltmpVal2.AddMember("HddFreeSize", 0, cltmpAltor);
				}
				cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
			}
		}
		spcltmpDom->AddMember("Hdd", cltmpVal1, cltmpAltor);
		spcltmpDom->AddMember("OverWriteSwitch", pStorageDev->OverWriteSwitch, cltmpAltor);
		hl::json::Value cltmpVal3(hl::json::kObjectType);
		{
			hl::json::Value cltmpVal4(hl::json::kArrayType);
			for(RS_S32 j = 0; j < SensorConfig::Instance()->checkSensorCfg(0)->availableResSize[0]; j++)
			{
				RS_S8 s8Resolution[16] = {0,};
				Size_t size;
				rs_memset_s(&size, sizeof(Size_t), 0, sizeof(Size_t));
				Resolution_E res = (Resolution_E)SensorConfig::Instance()->checkSensorCfg(0)->availableResIndex[0][j];
				GetImageSize(res, &size);
				rs_sprintf_s(s8Resolution, sizeof(s8Resolution), "%d * %d", size.w, size.h);
				cltmpVal4.PushBack(hl::json::Value(s8Resolution, cltmpAltor).Move(), cltmpAltor);
				if(res == pMainStream->Resolution)
				{
					cltmpVal3.AddMember("Selected", j, cltmpAltor);
				}
			}
			cltmpVal3.AddMember("Range", cltmpVal4, cltmpAltor);
			spcltmpDom->AddMember("Resolution", cltmpVal3, cltmpAltor);
		}
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getRECInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setRECInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		printJson(in);
	    AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if(!pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getRECInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setRECInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::MainStreamParam_t stMainStreamParam,stMainStreamParamBp;
		IpcSysJsonPara::StorageDevParam_t storageDevParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);	
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, storageDevParam);
		rs_memcpy_s(&stMainStreamParamBp, sizeof(stMainStreamParam), &stMainStreamParam, sizeof(stMainStreamParam));
		
		if(in.HasMember("OverWriteSwitch") && in["OverWriteSwitch"].IsInt())
		{
			storageDevParam.OverWriteSwitch = in["OverWriteSwitch"].GetInt();
		}
		if(in.HasMember("Resolution"))
		{
			const hl::json::Value &cltmpVal1 = in["Resolution"]; 			
			if(cltmpVal1.HasMember("Selected") && cltmpVal1["Selected"].IsInt())
			{
				stMainStreamParam.Resolution = SensorConfig::Instance()->checkSensorCfg(0)->availableResIndex[0][cltmpVal1["Selected"].GetInt()];
			}			
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, storageDevParam, false);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN,&stMainStreamParamBp,&stMainStreamParam);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STORAGE_DEVICE, &storageDevParam, &storageDevParam);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setRECInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getMotionZoneHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
	    spcltmpDom->SetObject();
	    hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		//const IpcSysJsonPara::MotionParam_t* pstMotionParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionParam_t>(IpcSysJsonPara::TYPE_ALARM_MOTION);
		const IpcSysJsonPara::MotionParam_t* pstMotionParam = NULL;
		GetStructPtrM(pstMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);	

		spcltmpDom->AddMember("Uwidth", 704, cltmpAltor);	
		spcltmpDom->AddMember("Uheight", 480, cltmpAltor); //576

		hl::json::Value cltmpVal1(hl::json::kArrayType);
		for(RS_U8 i = 0; i < MAX_CHN_NUM; ++i)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			cltmpVal2.AddMember("Mode", pstMotionParam->MotionZoneMode, cltmpAltor);
			cltmpVal2.AddMember("MaxRegionNum",pstMotionParam->MotionZoneMaxRegionNum, cltmpAltor);

			hl::json::Value cltmpVal3(hl::json::kArrayType);
			{
				for(RS_U8 j = 0; j < pstMotionParam->MotionZoneMaxRegionNum; ++j)
				{
					hl::json::Value cltmpVal4(hl::json::kObjectType);
					
					cltmpVal4.AddMember("x", pstMotionParam->MotionZoneCoordinates[j][0], cltmpAltor);
					cltmpVal4.AddMember("y", pstMotionParam->MotionZoneCoordinates[j][1], cltmpAltor);
					cltmpVal4.AddMember("w", pstMotionParam->MotionZoneCoordinates[j][2], cltmpAltor);
					cltmpVal4.AddMember("h", pstMotionParam->MotionZoneCoordinates[j][3], cltmpAltor);
					cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
				}	
				cltmpVal2.AddMember("RectRegion", cltmpVal3, cltmpAltor);
			}	
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}

		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getMotionZone", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setMotionZoneHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
	    AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setMotionZone", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::MotionParam_t stMotionParam,stMotionParamBp;		
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
		rs_memcpy_s(&stMotionParamBp, sizeof(IpcSysJsonPara::MotionParam_t), &stMotionParam, sizeof(IpcSysJsonPara::MotionParam_t));
		
		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U8 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
			
				if (-1 == itmpChn || itmpChn > MAX_CHN_NUM)
				{
					continue;
				}
				if (cltmpVal1.HasMember("Mode") && cltmpVal1["Mode"].IsInt())
				{
					stMotionParam.MotionZoneMode = cltmpVal1["Mode"].GetInt();
				}
				if (cltmpVal1.HasMember("RectRegion"))
				{
					RS_S8	s8RegionSetting[36][44] = {0}; //36 x 44 
					rs_memset_s(&stMotionParam.RegionSetting, sizeof(stMotionParam.RegionSetting), 0, sizeof(stMotionParam.RegionSetting));
					hl::json::document cltmpDomSplit1;
					cltmpDomSplit1.SetArray();
					cltmpDomSplit1.CopyFrom(cltmpVal1["RectRegion"], cltmpDomSplit1.GetAllocator());
					for(RS_U8 j = 0; j < cltmpDomSplit1.Size(); ++j)
					{		
						const hl::json::Value &cltmpVal2 = cltmpDomSplit1[j];
						if(cltmpVal2.HasMember("x") && cltmpVal2["x"].IsInt())
						{
							stMotionParam.MotionZoneCoordinates[j][0] = cltmpVal2["x"].GetInt();
						}
						if(cltmpVal2.HasMember("y") && cltmpVal2["y"].IsInt())
						{
							stMotionParam.MotionZoneCoordinates[j][1] = cltmpVal2["y"].GetInt();
						}
						if(cltmpVal2.HasMember("w") && cltmpVal2["w"].IsInt())
						{
							stMotionParam.MotionZoneCoordinates[j][2] = cltmpVal2["w"].GetInt();
						}
						if(cltmpVal2.HasMember("h") && cltmpVal2["h"].IsInt())
						{
							stMotionParam.MotionZoneCoordinates[j][3] = cltmpVal2["h"].GetInt();
						}	
						ExchangeMotionZone(	s8RegionSetting,stMotionParam.MotionZoneCoordinates[j][0],\
						 					stMotionParam.MotionZoneCoordinates[j][1],\
											stMotionParam.MotionZoneCoordinates[j][2],\
											stMotionParam.MotionZoneCoordinates[j][3]);

					}

					for(RS_U8 j = 0; j < 30; ++j)
					{
						for(RS_U8 i = 0; i < 44; ++i)
						{	
							if(s8RegionSetting[j][i])
							{
								stMotionParam.RegionSetting[((j * 44) + i)/8] |= (0x01 << (((j * 44) + i)%8));
							}
						}
					}
				}
			}
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, &stMotionParamBp, &stMotionParam);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setMotionZone", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

#ifdef _SUPPORT_NETWORK_WIFI_
	void NormalJason::getWifiListHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
	    spcltmpDom->SetObject();
	    hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
        if(MainThread::Instance()->m_pCRsWpaCtrlAdapter == NULL)
        {
            respond_lock lock(m_stRespondLock);
        	NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getWifiList", NULL};
        	m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

        if(MainThread::Instance()->m_pCRsWpaCtrlAdapter->GetWifiInitStatus() == RS_FALSE)
        {
            MainThread::Instance()->m_pCRsWpaCtrlAdapter->StartWpaModule(RS_FALSE);
        }

        Routpeat_t *pstRoutpeat = new Routpeat_t[100];

        RS_S32 s32GetSize = MainThread::Instance()->m_pCRsWpaCtrlAdapter->GetWifiRouterStation((RS_S8 *)pstRoutpeat, sizeof(Routpeat_t)*100);
        if(s32GetSize < 0)
        {
            delete []pstRoutpeat;
            pstRoutpeat = NULL;
            respond_lock lock(m_stRespondLock);
        	NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getWifiList", NULL};
        	m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }
		sleep(2);

        hl::json::Value cltmpVal1(hl::json::kArrayType);
        for(RS_S32 i = 0; i < (RS_S32)(s32GetSize / sizeof(Routpeat_t)); i++)
        {
            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("ssid", std::string(pstRoutpeat[i].ssid), cltmpAltor);
            cltmpVal2.AddMember("mac", std::string(pstRoutpeat[i].mac), cltmpAltor);
            cltmpVal2.AddMember("security", std::string(pstRoutpeat[i].security), cltmpAltor);
            cltmpVal2.AddMember("rssi", pstRoutpeat[i].rssi, cltmpAltor);
            cltmpVal2.AddMember("pskValue", std::string(pstRoutpeat[i].pskValue), cltmpAltor);
            cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
        }

        delete []pstRoutpeat;
        pstRoutpeat = NULL;

        spcltmpDom->AddMember("wifi", cltmpVal1, cltmpAltor);
        MainThread::Instance()->m_isWifiConfigJoin = RS_TRUE;

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getWifiList", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setWifiInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
	    AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject() || (MainThread::Instance()->m_pCRsWpaCtrlAdapter == NULL))
		{
            respond_lock lock(m_stRespondLock);
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setWifiInfo", NULL};
            m_ltNetRespond.push_back(sttmpNetRes);
			return;
    	}

        Routpeat_t stRoutpeat = {0};
		if(in.HasMember("ssid") && in["ssid"].IsString())
        {
            std::string ssid = in["ssid"].GetString();
            rs_sprintf_s(stRoutpeat.ssid, sizeof(stRoutpeat.ssid), "%s", ssid.c_str());
        }
		if(in.HasMember("pskValue") && in["pskValue"].IsString())
        {
            std::string pskValue = in["pskValue"].GetString();
            rs_sprintf_s(stRoutpeat.pskValue, sizeof(stRoutpeat.pskValue), "%s", pskValue.c_str());
       	}

		if(in.HasMember("security") && in["security"].IsString())
        {
            std::string security = in["security"].GetString();
            rs_sprintf_s(stRoutpeat.security, sizeof(stRoutpeat.security), "%s", security.c_str());
        }

		if(in.HasMember("mac") && in["mac"].IsString())
        {
            std::string mac = in["mac"].GetString();
            rs_sprintf_s(stRoutpeat.mac, sizeof(stRoutpeat.mac), "%s", mac.c_str());
        }

		if(in.HasMember("rssi") && in["rssi"].IsInt())
        {
            stRoutpeat.rssi = in["rssi"].GetInt();
        }

        if(MainThread::Instance()->m_pCRsWpaCtrlAdapter->InitWifiRouterStation(&stRoutpeat) > 0)
        {
            respond_lock lock(m_stRespondLock);
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setWifiInfo", NULL};
            m_ltNetRespond.push_back(sttmpNetRes);
        }
        else
        {
            respond_lock lock(m_stRespondLock);
            NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setWifiInfo", NULL};
            m_ltNetRespond.push_back(sttmpNetRes);
        }
	}
#endif

	void NormalJason::getFunctionInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		ReadOnlyparam_t stReadOnlyparam ={0};

		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

	#ifdef _UI_5_0_      
		if(!pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam))
	#endif
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getFunctionConfig", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		spcltmpDom->AddMember("SDCardFunc", stReadOnlyparam.FunctionParam.SDCardFunc, cltmpAltor);
		spcltmpDom->AddMember("ReSetButtonFunc", stReadOnlyparam.FunctionParam.ReSetButtonFunc, cltmpAltor);
		spcltmpDom->AddMember("AudioInFunc", stReadOnlyparam.FunctionParam.AudioInFunc, cltmpAltor);
		spcltmpDom->AddMember("AudioOutFunc", stReadOnlyparam.FunctionParam.AudioOutFunc, cltmpAltor);
		spcltmpDom->AddMember("AFFunc", stReadOnlyparam.FunctionParam.AFFunc, cltmpAltor);
		spcltmpDom->AddMember("IRISFunc", stReadOnlyparam.FunctionParam.IRISFunc, cltmpAltor);
		spcltmpDom->AddMember("RockerFunc", stReadOnlyparam.FunctionParam.RockerFunc, cltmpAltor);
		spcltmpDom->AddMember("LED1TypeFunc", stReadOnlyparam.FunctionParam.LED1TypeFunc, cltmpAltor);
		spcltmpDom->AddMember("LED2TypeFunc", stReadOnlyparam.FunctionParam.LED2TypeFunc, cltmpAltor);
		spcltmpDom->AddMember("WhiteLightTypeFunc", stReadOnlyparam.FunctionParam.WhiteLightTypeFunc, cltmpAltor);

		spcltmpDom->AddMember("Box485Func", stReadOnlyparam.FunctionParam.Box485Func, cltmpAltor);
		spcltmpDom->AddMember("IRCutFunc", stReadOnlyparam.FunctionParam.IRCutFunc, cltmpAltor);
		spcltmpDom->AddMember("PirFunc", stReadOnlyparam.FunctionParam.PirFunc, cltmpAltor);
		spcltmpDom->AddMember("WhiteLightFunc", stReadOnlyparam.FunctionParam.WhiteLightFunc, cltmpAltor);
		spcltmpDom->AddMember("DFFunc", stReadOnlyparam.FunctionParam.DFFunc, cltmpAltor);
		spcltmpDom->AddMember("IOAlarmOutFunc", stReadOnlyparam.FunctionParam.IOAlarmOutFunc, cltmpAltor);
		spcltmpDom->AddMember("IOAlarmInFunc", stReadOnlyparam.FunctionParam.IOAlarmInFunc, cltmpAltor);
		spcltmpDom->AddMember("LEDFunc", stReadOnlyparam.FunctionParam.LEDFunc, cltmpAltor);
		spcltmpDom->AddMember("PhotosensoFunc", stReadOnlyparam.FunctionParam.PhotosensoFunc, cltmpAltor);
		spcltmpDom->AddMember("LenFactoryFunc", stReadOnlyparam.FunctionParam.LenFactoryFunc, cltmpAltor);
		spcltmpDom->AddMember("LenTypeFunc", stReadOnlyparam.FunctionParam.LenTypeFunc, cltmpAltor);

		spcltmpDom->AddMember("WarmLight2TypeFunc", stReadOnlyparam.FunctionParam.WarmLight2TypeFunc, cltmpAltor);
		spcltmpDom->AddMember("WarmLightTypeFunc", stReadOnlyparam.FunctionParam.WarmLightTypeFunc, cltmpAltor);

		
		if(stReadOnlyparam.FunctionParam.WarmLight2TypeFunc > 0 && stReadOnlyparam.FunctionParam.WarmLight2TypeFunc <= 4)
		{
			if(stReadOnlyparam.FunctionParam.WarmLightFunc == 1)
			{
				spcltmpDom->AddMember("WarmLightFunc", 2, cltmpAltor);
			}
			else
			{
				spcltmpDom->AddMember("WarmLightFunc", stReadOnlyparam.FunctionParam.WarmLightFunc, cltmpAltor);
			}
		}
		else
		{
			spcltmpDom->AddMember("WarmLightFunc", stReadOnlyparam.FunctionParam.WarmLightFunc, cltmpAltor);
		}

		spcltmpDom->AddMember("EnforcerLightFunc", stReadOnlyparam.FunctionParam.EnforcerLightFunc, cltmpAltor);
        spcltmpDom->AddMember("EnforcerLightTypeFunc", stReadOnlyparam.FunctionParam.EnforcerLightMode, cltmpAltor);
		
		spcltmpDom->AddMember("WifiFunc", stReadOnlyparam.FunctionParam.WifiFunc, cltmpAltor);
		spcltmpDom->AddMember("LensModeFunc", stReadOnlyparam.FunctionParam.LensModeFunc, cltmpAltor);
		spcltmpDom->AddMember("SensorTypeFunc", stReadOnlyparam.FunctionParam.SensorTypeFunc, cltmpAltor);
		spcltmpDom->AddMember("OrderPwmNumFunc", /*stReadOnlyparam.FunctionParam.OrderPwmNumFunc*/0, cltmpAltor);

        RS_U32 u32SensorList[4] = {0};
        if(ProductType::Instance()->GetProductTypeInfo()->SensorIDConfirm == 0)
        {
            ipccommon::sensor::filelist::instance().checkSensorSupport("/mnt/sensor_configs", u32SensorList);
        }

        hl::json::Value cltmpVal(hl::json::kArrayType);
        for(RS_S32 i = 0; i < 4; ++i)
        {
            cltmpVal.PushBack(u32SensorList[i], cltmpAltor);
        }
		spcltmpDom->AddMember("SensorList", cltmpVal, cltmpAltor);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getFunctionConfig", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setFunctionInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
#if defined(_RSPRIVATE_SET_)	
		
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

#ifdef _UI_5_0_      
		if(!in.IsObject())
#endif
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p,spcltmpDom,0,"setFunctionConfig",NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		ReadOnlyparam_t stReadOnlyParam = {0};
		if(!pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam))
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p,spcltmpDom,0,"setFunctionConfig",NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		//printJson(in);

		if(in.HasMember("SDCardFunc") && in["SDCardFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.SDCardFunc = in["SDCardFunc"].GetInt();
		}
		if(in.HasMember("ReSetButtonFunc") && in["ReSetButtonFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.ReSetButtonFunc = in["ReSetButtonFunc"].GetInt();
		}
		if(in.HasMember("AudioInFunc") && in["AudioInFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.AudioInFunc = in["AudioInFunc"].GetInt();
		}
		if(in.HasMember("AudioOutFunc") && in["AudioOutFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.AudioOutFunc = in["AudioOutFunc"].GetInt();
		}
		if(in.HasMember("AFFunc") && in["AFFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.AFFunc = in["AFFunc"].GetInt();
		}
		if(in.HasMember("IRISFunc") && in["IRISFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.IRISFunc = in["IRISFunc"].GetInt();
		}
		if(in.HasMember("RockerFunc") && in["RockerFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.RockerFunc = in["RockerFunc"].GetInt();
		}
		if(in.HasMember("LED1TypeFunc") && in["LED1TypeFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.LED1TypeFunc = in["LED1TypeFunc"].GetInt();
		}
		if(in.HasMember("LED2TypeFunc") && in["LED2TypeFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.LED2TypeFunc = in["LED2TypeFunc"].GetInt();
		}
		if(in.HasMember("WhiteLightTypeFunc") && in["WhiteLightTypeFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.WhiteLightTypeFunc = in["WhiteLightTypeFunc"].GetInt();
		}
		if(in.HasMember("Box485Func") && in["Box485Func"].IsInt())
		{
			stReadOnlyParam.FunctionParam.Box485Func = in["Box485Func"].GetInt();
		}
		if(in.HasMember("IRCutFunc") && in["IRCutFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.IRCutFunc = in["IRCutFunc"].GetInt();
		}
		if(in.HasMember("PirFunc") && in["PirFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.PirFunc = in["PirFunc"].GetInt();
		}
		if(in.HasMember("WhiteLightFunc") && in["WhiteLightFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.WhiteLightFunc = in["WhiteLightFunc"].GetInt();
		}
		if(in.HasMember("DFFunc") && in["DFFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.DFFunc = in["DFFunc"].GetInt();
		}
		if(in.HasMember("IOAlarmOutFunc") && in["IOAlarmOutFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.IOAlarmOutFunc = in["IOAlarmOutFunc"].GetInt();
		}
		if(in.HasMember("IOAlarmInFunc") && in["IOAlarmInFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.IOAlarmInFunc = in["IOAlarmInFunc"].GetInt();
		}
		if(in.HasMember("LEDFunc") && in["LEDFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.LEDFunc = in["LEDFunc"].GetInt();
		}
		if(in.HasMember("PhotosensoFunc") && in["PhotosensoFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.PhotosensoFunc = in["PhotosensoFunc"].GetInt();
		}
		if(in.HasMember("LenFactoryFunc") && in["LenFactoryFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.LenFactoryFunc = in["LenFactoryFunc"].GetInt();
		}
		
		if(in.HasMember("LenTypeFunc") && in["LenTypeFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.LenTypeFunc = in["LenTypeFunc"].GetInt();
		}

		if(in.HasMember("WarmLightFunc") && in["WarmLightFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.WarmLightFunc = in["WarmLightFunc"].GetInt();
			if(stReadOnlyParam.FunctionParam.WarmLightFunc == 2)
			{
				stReadOnlyParam.FunctionParam.WarmLightFunc == 1;
			}

			if(in.HasMember("WarmLightTypeFunc") && in["WarmLightTypeFunc"].IsInt())
			{
				stReadOnlyParam.FunctionParam.WarmLightTypeFunc = in["WarmLightTypeFunc"].GetInt();
			}
			
	        if(in.HasMember("WarmLight2TypeFunc") && in["WarmLight2TypeFunc"].IsInt())
	        {
	            stReadOnlyParam.FunctionParam.WarmLight2TypeFunc = in["WarmLight2TypeFunc"].GetInt();
	        }
			else
			{
				stReadOnlyParam.FunctionParam.WarmLight2TypeFunc = 0xf;
			}
		}

        if(in.HasMember("EnforcerLightFunc") && in["EnforcerLightFunc"].IsInt())
        {
            stReadOnlyParam.FunctionParam.EnforcerLightFunc = in["EnforcerLightFunc"].GetInt();
        }

		if(in.HasMember("EnforcerLightTypeFunc") && in["EnforcerLightTypeFunc"].IsInt())
        {
            stReadOnlyParam.FunctionParam.EnforcerLightMode = in["EnforcerLightTypeFunc"].GetInt();
        }
				
		if(in.HasMember("WifiFunc") && in["WifiFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.WifiFunc = in["WifiFunc"].GetInt();
		}
		if(in.HasMember("LensModeFunc") && in["LensModeFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.LensModeFunc = in["LensModeFunc"].GetInt();
		}
		if(in.HasMember("SensorTypeFunc") && in["SensorTypeFunc"].IsInt())
		{
			stReadOnlyParam.FunctionParam.SensorTypeFunc = in["SensorTypeFunc"].GetInt();
		}
		if((in.HasMember("OrderPwmNumFunc") && in["OrderPwmNumFunc"].IsInt()) && \
    		((in.HasMember("LED1TypeFunc") && in["LED1TypeFunc"].IsInt()) || \
    		(in.HasMember("LED2TypeFunc") && in["LED2TypeFunc"].IsInt()) || \
    		(in.HasMember("WarmLightTypeFunc") && in["WarmLightTypeFunc"].IsInt()) || \
    		(in.HasMember("WarmLight2TypeFunc") && in["WarmLight2TypeFunc"].IsInt()) ||
    		(in.HasMember("EnforcerLightFunc") && in["EnforcerLightFunc"].IsInt()) || \
    		(in.HasMember("WhiteLightTypeFunc") && in["WhiteLightTypeFunc"].IsInt())))//
		{
			stReadOnlyParam.FunctionParam.OrderPwmNumFunc = 1;
		}
		else
		{
			if(pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable || (in.HasMember("WarmLight2TypeFunc") && in["WarmLight2TypeFunc"].IsInt()) || (in.HasMember("WarmLightTypeFunc") && in["WarmLightTypeFunc"].IsInt()))
			{
				stReadOnlyParam.FunctionParam.OrderPwmNumFunc = 1;
			}
			else
			{
				stReadOnlyParam.FunctionParam.OrderPwmNumFunc = 0;
			}
		}

		stReadOnlyParam.FunctionParam.UseFuncFlag = FUNCTION_USE_MAGIC;

        std::vector<RS_U8> vu8Type;
        RS_BOOL bTypeConflict = RS_FALSE;

        if(stReadOnlyParam.FunctionParam.WarmLightFunc)
        {
            vu8Type.push_back(stReadOnlyParam.FunctionParam.WarmLightTypeFunc);
            if(stReadOnlyParam.FunctionParam.WarmLight2TypeFunc > 0 && stReadOnlyParam.FunctionParam.WarmLight2TypeFunc <= 4)
            {
                vu8Type.push_back(stReadOnlyParam.FunctionParam.WarmLight2TypeFunc);
            }
        }
        if(stReadOnlyParam.FunctionParam.LEDFunc)
        {
            vu8Type.push_back(stReadOnlyParam.FunctionParam.LED1TypeFunc);
            if(stReadOnlyParam.FunctionParam.LEDFunc == 2)
            {
                vu8Type.push_back(stReadOnlyParam.FunctionParam.LED2TypeFunc);
            }
        }
        if(stReadOnlyParam.FunctionParam.WhiteLightFunc)
        {
            vu8Type.push_back(stReadOnlyParam.FunctionParam.WhiteLightTypeFunc);
        }

        if(vu8Type.size() > 1)
        {
            std::sort(vu8Type.begin(), vu8Type.end());
            std::vector<RS_U8>::iterator iter = vu8Type.begin();
            do
            {
                if((iter + 1 != vu8Type.end()) && (*iter == *(iter + 1)))
                {
                    bTypeConflict = RS_TRUE;
                    break;
                }
                iter++;
            }
            while(iter != vu8Type.end());
        }

        if(bTypeConflict == RS_TRUE)
		{
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p,spcltmpDom,0,"setFunctionConfig",NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}


        if(ProductType::Instance()->ParseHardwareFunctionParam((const RS_VOID *)&stReadOnlyParam.FunctionParam))
        {
            pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam);
            {
                respond_lock lock(m_stRespondLock);
                NetMsgRespond_S sttmpNetRes = {p,spcltmpDom,1,"setFunctionConfig",NULL};
                m_ltNetRespond.push_back(sttmpNetRes);
            }
			DEBUG("ReBoot*[%s]*<%d>*Reset after setting function code\n", __func__, __LINE__);
            MainThread::Instance()->DelayRebootSystem(5);
        }
        else
        {
            respond_lock lock(m_stRespondLock);
            NetMsgRespond_S sttmpNetRes = {p,spcltmpDom,0,"setFunctionConfig",NULL};
            m_ltNetRespond.push_back(sttmpNetRes);
        }
#endif		
	}

#if defined(_SUPPORT_NETWORK_P2PPUSH_) && defined(_SUPPORT_RSPUSH_)
    void NormalJason::getPushStatusInfo(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
    	AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
    	spcltmpDom->SetObject();
    	hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
    	hl::json::Value cltmpVal2(hl::json::kObjectType);
    	//const IpcSysJsonPara::PushInfoParam_t* pPushInfoParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PushInfoParam_t>(IpcSysJsonPara::TYPE_NETWORK_PUSH);
    	const IpcSysJsonPara::PushInfoParam_t* pPushInfoParam = NULL;
		GetStructPtrM(pPushInfoParam, IpcSysJsonPara::PushInfoParam_t, IpcSysJsonPara::TYPE_NETWORK_PUSH);
    	spcltmpDom->AddMember("pushSwitch", pPushInfoParam->pushswitch ? 1:0, cltmpAltor);
        respond_lock lock(m_stRespondLock);
    	NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,1, "getPushStatusInfo", NULL};
    	m_ltNetRespond.push_back(sttmpNetRes);
    }

    void NormalJason::setPushStatusInfo(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
    {
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
    	if (!in.IsObject())
    	{
            respond_lock lock(m_stRespondLock);
    		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,0, "setPushStatusInfo", NULL};
    		m_ltNetRespond.push_back(sttmpNetRes);
    	}
    	IpcSysJsonPara::PushInfoParam_t PushInfoParam[MAX_PUSH_NUM];
    	rs_memset_s(PushInfoParam, sizeof(PushInfoParam), 0, sizeof(PushInfoParam));
    	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, PushInfoParam);
    	BOOST_AUTO(itr_switch, in.FindMember("pushSwitch"));
    	if(itr_switch != in.MemberEnd() && itr_switch->value.IsInt())
    	{
    		for(RS_U32 i = 0;i < MAX_PUSH_NUM; i++)
			{
				PushInfoParam[i].pushswitch = itr_switch->value.GetInt() == 1 ? true:false;
			}
    	}
    	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, PushInfoParam, true);
        respond_lock lock(m_stRespondLock);
    	NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,1, "setPushStatusInfo", NULL};
    	m_ltNetRespond.push_back(sttmpNetRes);
    }
#endif

	void NormalJason::getDeterrenceZoneHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
#if 0	
		if(IpcParameter::Instance()->m_pFuncSwitch->HanwhaHomeCamraPTZEnable)
		{
	//		CVerticalHorizon* pVerticalHorizon = CVerticalHorizon::Instance();
	//		pVerticalHorizon->RS_VH_HomePosition();
		}
#endif		
		//const IpcSysJsonPara::FloodLightParam_t* pstFloodLight = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FloodLightParam_t>(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		const IpcSysJsonPara::FloodLightParam_t* pstFloodLight = NULL;
		GetStructPtrM(pstFloodLight, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
	
		spcltmpDom->AddMember("Uwidth", 704, cltmpAltor);	
		spcltmpDom->AddMember("Uheight", 480, cltmpAltor); //576
	
		hl::json::Value cltmpVal1(hl::json::kArrayType);
		for(int i = 0; i < MAX_CHN_NUM; i++)
		{	
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			cltmpVal2.AddMember("Mode", pstFloodLight->DeterrenceZoneMode, cltmpAltor);
			cltmpVal2.AddMember("MaxRegionNum",pstFloodLight->DeterrenceZoneMaxRegionNum, cltmpAltor);
	
			hl::json::Value cltmpVal3(hl::json::kArrayType);
			{
				for(int j = 0; j < pstFloodLight->DeterrenceZoneMaxRegionNum; j++)
				{
					hl::json::Value cltmpVal4(hl::json::kObjectType);
					
					cltmpVal4.AddMember("x", pstFloodLight->DeterrenceZoneCoordinates[j][0], cltmpAltor);
					cltmpVal4.AddMember("y", pstFloodLight->DeterrenceZoneCoordinates[j][1], cltmpAltor);
					cltmpVal4.AddMember("w", pstFloodLight->DeterrenceZoneCoordinates[j][2], cltmpAltor);
					cltmpVal4.AddMember("h", pstFloodLight->DeterrenceZoneCoordinates[j][3], cltmpAltor);
					cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
				}	
				cltmpVal2.AddMember("RectRegion", cltmpVal3, cltmpAltor);
			}	
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
			
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
	
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getDeterrenceZone", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	
	void NormalJason::setDeterrenceZoneHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		//printJson(in);
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setDeterrenceZone", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::FloodLightParam_t stFloodLightParam,stFloodLightParamBk;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
		rs_memcpy_s(&stFloodLightParamBk,sizeof(IpcSysJsonPara::FloodLightParam_t),&stFloodLightParam,sizeof(IpcSysJsonPara::FloodLightParam_t));
		
		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
				
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				int itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
			
				if (-1 == itmpChn || itmpChn > MAX_CHN_NUM)
				{
					continue;
				}
				if (cltmpVal1.HasMember("Mode") && cltmpVal1["Mode"].IsInt())
				{
					stFloodLightParam.DeterrenceZoneMode = cltmpVal1["Mode"].GetInt();
				}
				if (cltmpVal1.HasMember("RectRegion"))
				{
					RS_S8	s8RegionSetting[36][44] = {0}; //36 x 44 
					rs_memset_s(&stFloodLightParam.RegionSetting , sizeof(stFloodLightParam.RegionSetting), 0, sizeof(stFloodLightParam.RegionSetting));
					hl::json::document cltmpDomSplit1;
					cltmpDomSplit1.SetArray();
					cltmpDomSplit1.CopyFrom(cltmpVal1["RectRegion"], cltmpDomSplit1.GetAllocator());
					for(unsigned int j = 0; j < cltmpDomSplit1.Size(); ++j)
					{		
						const hl::json::Value &cltmpVal2 = cltmpDomSplit1[j];
						if(cltmpVal2.HasMember("x") && cltmpVal2["x"].IsInt())
						{
							stFloodLightParam.DeterrenceZoneCoordinates[j][0] = cltmpVal2["x"].GetInt();
						}
						if(cltmpVal2.HasMember("y") && cltmpVal2["y"].IsInt())
						{
							stFloodLightParam.DeterrenceZoneCoordinates[j][1] = cltmpVal2["y"].GetInt();
						}
						if(cltmpVal2.HasMember("w") && cltmpVal2["w"].IsInt())
						{
							stFloodLightParam.DeterrenceZoneCoordinates[j][2] = cltmpVal2["w"].GetInt();
						}
						if(cltmpVal2.HasMember("h") && cltmpVal2["h"].IsInt())
						{
							stFloodLightParam.DeterrenceZoneCoordinates[j][3] = cltmpVal2["h"].GetInt();
						}	
						ExchangeMotionZone( s8RegionSetting,
						 					stFloodLightParam.DeterrenceZoneCoordinates[j][0],\
						 					stFloodLightParam.DeterrenceZoneCoordinates[j][1],\
											stFloodLightParam.DeterrenceZoneCoordinates[j][2],\
											stFloodLightParam.DeterrenceZoneCoordinates[j][3]);
	
					}
	
					for(unsigned int j = 0; j < 30; ++j)
					{
						for(unsigned int i = 0; i < 44; ++i)
						{	
							if(s8RegionSetting[j][i])
							{
								stFloodLightParam.RegionSetting[((j * 44) + i)/8] |= (0x01 << (((j * 44) + i)%8));
							}
						}
					}
				}
			}
		}
		
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &stFloodLightParamBk,&stFloodLightParam);
	
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setDeterrenceZone", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::PresetNameHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		//printJson(in);
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "PresetName", NULL};

		if (!in.IsObject())
		{
			goto FAILED;
		}
		else
		{
			IpcSysJsonPara::PresetInfoParam_t PresetInfoParam;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PRESET_INFO_PARAM, PresetInfoParam);
			for(RS_S32 i = 0; i < 4; ++i)
			{				
				RS_S8 s8MemberName[16] = {0,};
				rs_sprintf_s(s8MemberName, sizeof(s8MemberName), "preset%d", i + 1);
				
				BOOST_AUTO(iter_preset1, in.FindMember(s8MemberName));
				if(iter_preset1 != in.MemberEnd() && iter_preset1->value.IsString())
				{
					if(iter_preset1->value.IsNull())
					{
						rs_memset_s(PresetInfoParam.m_SetpreName[i], sizeof(PresetInfoParam.m_SetpreName[i]), 0, sizeof(PresetInfoParam.m_SetpreName[i]));
					}
					else
					{
						std::string str = iter_preset1->value.GetString();		
						rs_strncpy_s(PresetInfoParam.m_SetpreName[i], 64, str.c_str(), 64-1);
					}
				}
				else
				{
					goto FAILED;
				}

			}
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PRESET_INFO_PARAM, PresetInfoParam, true);		
		}
		
		ALARM_INFO_S alarmInfo;
		rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
		alarmInfo.AlarmType = PRESET_NAME_E;
		AlarmList::Instance()->WriteAlarmIntoList(&alarmInfo);

		sttmpNetRes.result = 1;
		m_ltNetRespond.push_back(sttmpNetRes);
		return;

		FAILED:
		{
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "PresetName", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
		}
	}

	void NormalJason::setPrivacyModeHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		//printJson(in);
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,0, "setPrivacyMode", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		if (in.HasMember("channelInfo"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["channelInfo"], cltmpDomSplit.GetAllocator());
			
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				const hl::json::Value &cltmpVal = cltmpDomSplit[i];
				if (cltmpVal.HasMember("privacyMode") && cltmpVal["privacyMode"].IsString())
				{	
					IpcSysJsonPara::PresetInfoParam_t stPresetInfoParam;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PRESET_INFO_PARAM, stPresetInfoParam);	
					if(!strcmp("On",cltmpVal["privacyMode"].GetString()))
					{
						stPresetInfoParam.PrivacyModeSwitch  = RS_TRUE;	
					}
					else
					{
						stPresetInfoParam.PrivacyModeSwitch  = RS_FALSE;
					}				
	
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PRESET_INFO_PARAM, stPresetInfoParam, true); 
				}
			}
		}
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,1, "setPrivacyMode", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setTraceModeHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		//printJson(in);
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,0, "setTraceMode", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		if (in.HasMember("channelInfo"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["channelInfo"], cltmpDomSplit.GetAllocator());
			
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				const hl::json::Value &cltmpVal = cltmpDomSplit[i];
				if (cltmpVal.HasMember("TraceMode") && cltmpVal["TraceMode"].IsString())
				{
					IpcSysJsonPara::PresetInfoParam_t stPresetInfoParam;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PRESET_INFO_PARAM, stPresetInfoParam);
					if(!strcmp("On",cltmpVal["TraceMode"].GetString()))
					{
						if(!stPresetInfoParam.PrivacyModeSwitch)
						{
							stPresetInfoParam.TraceModeSwitch  = RS_TRUE;
						}
					}
					else
					{
						stPresetInfoParam.TraceModeSwitch  = RS_FALSE;
					}
	
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PRESET_INFO_PARAM, stPresetInfoParam, true);
				}
			}
		}
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,1, "setTraceMode", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);	
	}

	void NormalJason::getCameraBaseInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		 
#if 0	
		std::string DeviceName;
		std::string Password;
		
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
			
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::UserParam_t* pUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
		DeviceName = pstKeyParam->DeviceName;//pstKeyParam->DeviceName2;
		Password = pUserParam->Password;
		
		spcltmpDom->AddMember("CameraName", DeviceName, cltmpAltor);
		spcltmpDom->AddMember("CameraPassword", Password, cltmpAltor);
#endif
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,1, "getCameraBaseInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setCameraBaseInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		//printJson(in);
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,0, "setCameraBaseInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		else
		{
			IpcSysJsonPara::KeyParam_t pstKeyParam;
			ReadOnlyparam_t stReadOnlyParam;
			IpcSysJsonPara::UserParam_t userParam[MAX_USER_NUM],userParamBp[MAX_USER_NUM];
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, pstKeyParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam);
			pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
			rs_memcpy_s(userParamBp, sizeof(userParam), userParam, sizeof(userParam));
			


			BOOST_AUTO(iter_CameraName, in.FindMember("CameraName"));
			if(iter_CameraName != in.MemberEnd() && iter_CameraName->value.IsString())
			{
				std::string str = iter_CameraName->value.GetString();
				rs_memset_s(pstKeyParam.DeviceName, sizeof(pstKeyParam.DeviceName), 0, sizeof(pstKeyParam.DeviceName));	
				rs_strncpy_s(pstKeyParam.DeviceName, sizeof(pstKeyParam.DeviceName), str.c_str(), sizeof(pstKeyParam.DeviceName)-1);	
			}
			else
			{
				respond_lock lock(m_stRespondLock);
				NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,0, "setCameraBaseInfo", NULL};
				m_ltNetRespond.push_back(sttmpNetRes);
			}

			BOOST_AUTO(iter_CameraPassword, in.FindMember("CameraPassword"));
			if(iter_CameraPassword != in.MemberEnd() && iter_CameraPassword->value.IsString())
			{
				std::string str = iter_CameraPassword->value.GetString();		
				rs_memcpy_s(userParam[0].Password, sizeof(userParam[0].Password), str.c_str(), str.size()+1);	
				rs_memcpy_s(userParam[0].PwdConfirm, sizeof(userParam[0].PwdConfirm), str.c_str(), str.size()+1);
			}
			else
			{
				respond_lock lock(m_stRespondLock);
				NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,0, "setCameraBaseInfo", NULL};
				m_ltNetRespond.push_back(sttmpNetRes);
			}

			if(0 != memcmp(&userParam[0], &userParamBp[0], sizeof(IpcSysJsonPara::UserParam_t)))
			{
				IpcSysJsonPara::RtspParam_t stRtspParam,stRtspParamBp;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam);
				rs_memcpy_s(&stRtspParamBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtspParam, sizeof(IpcSysJsonPara::RtspParam_t));
				rs_memcpy_s(stRtspParam.RtspUserName, sizeof(stRtspParam.RtspUserName), userParam[0].UserName, sizeof(stRtspParam.RtspUserName));
				rs_memcpy_s(stRtspParam.RtspPassword, sizeof(stRtspParam.RtspPassword), userParam[0].Password, sizeof(stRtspParam.RtspPassword));
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam, false); 
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspParam, &stRtspParam);
			}
						
			if(0 != memcmp(userParam[0].Password, userParamBp[0].Password, sizeof(userParam[0].Password)))
			{
				userParam[0].stLastModifyPasswd = SysTimeManage::GetSysTime();
                userParam[0].stLastModifyPasswd.year -= 2000;
				//pthread_mutex_lock(&MainThread::Instance()->m_ModifyPasswordLock);
				//MainThread::Instance()->m_bNeedModifyPassword = RS_FALSE;
				//pthread_mutex_unlock(&MainThread::Instance()->m_ModifyPasswordLock);
			}

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &userParamBp, &userParam);
			MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
			SET_JSON_PARAME_CB(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, pstKeyParam, RS_TRUE, MainThread::blocked_restart_callback);
			
			while(MainThread::Instance()->m_bBlockedRestart)
			{
				usleep(100);
			}

			if(0 != strncmp(stReadOnlyParam.DeviceName, pstKeyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName)))
			{
				rs_memcpy_s(stReadOnlyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName), pstKeyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName));
				pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam);
			}

			ALARM_INFO_S alarmInfo;
			rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
			alarmInfo.AlarmType = DEVNAME_CHANGE_E;	
			AlarmList::Instance()->WriteAlarmIntoList(&alarmInfo);
		}
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom,1, "setCameraBaseInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setUserAudioHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		//printJson(in);
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setUserAudio", NULL};
		
		int i = 0;
		RS_BOOL isOuttime = RS_FALSE;
		char *pbase64 = nullptr;
			

		IpcSysJsonPara::CustomRecordParm_t CustomRecordParm,CustomRecordParmBak;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CUSTOM_RECORD, CustomRecordParm);
		rs_memcpy_s(&CustomRecordParmBak, sizeof(IpcSysJsonPara::CustomRecordParm_t), &CustomRecordParm, sizeof(IpcSysJsonPara::CustomRecordParm_t));
		if (in.IsObject() && !isOuttime)
		{	
			if (in.HasMember("Audio"))
			{
				hl::json::document cltmpDomSplit;
				cltmpDomSplit.CopyFrom(in["Audio"], cltmpDomSplit.GetAllocator());
				const hl::json::Value &cltmpVal1 = cltmpDomSplit;
				if (cltmpVal1.HasMember("operation") && cltmpVal1["operation"].IsString())
				{
					if (cltmpVal1.HasMember("name") && cltmpVal1["name"].IsString())
					{		
						std::string operation = cltmpVal1["operation"].GetString();
						std::string name = cltmpVal1["name"].GetString();
						if(operation == "add")
						{		
							for(i = 0; i < MAX_AUDIOLIST_NUM && (CustomRecordParm.AudioListIndex[i] !=	0) ; ++i);
	
	
							if(i >= MAX_AUDIOLIST_NUM - 1 /*|| i == MAX_AUDIOLIST_NUM - 1 ? (CustomRecordParm.AudioListIndex[i] ==	0) ? 1:0:0*/)
							{	
								DEBUG("\033[1;33m [%s]<%d> too manay add!!\033[0;39m\n",__func__,__LINE__);
								sttmpNetRes.result = 0;
								m_ltNetRespond.push_back(sttmpNetRes);	
							}
							else
							{
								const hl::json::Value &cltmpVal2 = cltmpVal1["AudioData"];						
								if (cltmpVal2.HasMember("base64code"))
								{
									std::string base64code = cltmpVal2["base64code"].GetString();
									int base64len = base64code.length();						
									int buffSize = 700 * 1024;
									DEBUG("\033[1;33m [%s]<%d> base64code %d \033[0;39m\n",__func__,__LINE__,base64len);
									if(base64len != 0 && base64len < 700*1024)
									{
										pbase64 = (char *)malloc(buffSize);
										if(pbase64 != nullptr)
										{
											CustomRecordParm.CurMaxConfigAudioid ++;
											CustomRecordParm.AudioListIndex[i] = CustomRecordParm.CurMaxConfigAudioid;
											rs_memset_s(CustomRecordParm.AudioName[i], sizeof(CustomRecordParm.AudioName[i]), 0, sizeof(CustomRecordParm.AudioName[i]));
											/*if(strlen(name.c_str()) + 1 < sizeof(CustomRecordParm.AudioName[i]))
												rs_strncpy_s(CustomRecordParm.AudioName[i], name.c_str(), strlen(name.c_str()));
	*/
											
											DEBUG("\033[1;33m [%s]<%d> add name = %s \033[0;39m\n",__func__,__LINE__,CustomRecordParm.AudioName[i]);
										}		
									}
								}
							}
						}
						else
						{
							const hl::json::Value &cltmpVal4 = cltmpVal1["id"];
							if (cltmpVal4.IsInt())
							{
								int tid = cltmpVal4.GetInt();
								
								for(i = 0; i < MAX_AUDIOLIST_NUM && (CustomRecordParm.AudioListIndex[i] !=	tid) ; ++i);
								
	
								if(i < MAX_AUDIOLIST_NUM - 1 || i == MAX_AUDIOLIST_NUM - 1 ? (CustomRecordParm.AudioListIndex[i] ==  tid) ? 1:0:0)
								{
									if(operation == "delete")
									{	
										if(CustomRecordParm.LinkAlarmid == CustomRecordParm.AudioListIndex[i])
										{
											CustomRecordParm.LinkAlarmid = 1;
										}
	
										CustomRecordParm.Playlist[i] = 0;
										CustomRecordParm.AudioListIndex[i] = 0;
										rs_memset_s(CustomRecordParm.AudioName[i], sizeof(CustomRecordParm.AudioName[i]), 0, sizeof(CustomRecordParm.AudioName[i]));
										
									}
									else if(operation == "changename")
									{	/*
										rs_memset_s(CustomRecordParm.AudioName[i], 0, sizeof(CustomRecordParm.AudioName[i]));
										if(strlen(name.c_str()) + 1 < sizeof(CustomRecordParm.AudioName[i]))
										{
											rs_strncpy_s(CustomRecordParm.AudioName[i], name.c_str(), strlen(name.c_str())); 
										}*/
									}
								}
							}
						}
					}
				}
	
			}
		}
		
		if(pbase64 != nullptr)
				free(pbase64);
	
		if(0 != memcmp(&CustomRecordParmBak,&CustomRecordParm,sizeof(IpcSysJsonPara::CustomRecordParm_t)))
		{
			MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
			SET_JSON_PARAME_CB(pIpcJParmManage(), IpcSysJsonPara::TYPE_CUSTOM_RECORD, CustomRecordParm, RS_TRUE, MainThread::Instance()->blocked_restart_callback);
		}
		
		ALARM_INFO_S alarmInfo;
		rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
		alarmInfo.AlarmType = HANW_CUS_AUDIOINFO_E;
		AlarmList::Instance()->WriteAlarmIntoList(&alarmInfo);
		sttmpNetRes.result = 1;
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	
	void NormalJason::setLullabyAudioHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		int ret = 0;
		bool alarmflag = true;
		IpcSysJsonPara::CustomRecordParm_t CustomRecordParm;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CUSTOM_RECORD, CustomRecordParm);
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		
		if (in.IsObject())
		{
			BOOST_AUTO(iter_AudioID, in.FindMember("id"));
			if(iter_AudioID != in.MemberEnd() && iter_AudioID->value.IsInt())
			{		
				int i = 0;
				int tid = iter_AudioID->value.GetInt();
				DEBUG("\033[1;33m [%s]<%d> --Configmusic------\033[0;39m\n",__func__,__LINE__);
				DEBUG("\033[1;33m [%s]<%d> --tid:%d------\033[0;39m\n",__func__,__LINE__,tid);
	
				if(tid > 0)
				{
					DEBUG("\033[1;33m [%s]<%d> --------\033[0;39m\n",__func__,__LINE__);
					ret = 1;
					CustomRecordParm.LinkAlarmid = tid;
					for(i = 0; i < MAX_AUDIOLIST_NUM && (CustomRecordParm.AudioListIndex[i] !=	tid) ; ++i);
					
					if(i < MAX_AUDIOLIST_NUM - 1 || i == MAX_AUDIOLIST_NUM - 1 ? (CustomRecordParm.AudioListIndex[i] ==  tid) ? 1:0:0)
					{
						CustomRecordParm.Playlist[i] = CustomRecordParm.Playlist[i] == 0 ? tid : 0;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CUSTOM_RECORD, CustomRecordParm, true);
					}
				}
				else if(tid == 0)
				{
					if(MainThread::Instance()->m_bDualTalkDecOpen == RS_FALSE)
					{
						BOOST_AUTO(iter_PlaydisEnable, in.FindMember("audioAction"));
						if(iter_PlaydisEnable != in.MemberEnd() && iter_PlaydisEnable->value.IsInt())
						{
							if(iter_PlaydisEnable->value.GetInt()  == 0 ? 0:1)
							{				
								DEBUG("\033[1;33m [%s]<%d> --set and play i:%d------\033[0;39m\n",__func__,__LINE__,i);
								
								ret = 1;
							}
							else
							{
								DEBUG("\033[1;33m [%s]<%d> --stop all muss------\033[0;39m\n",__func__,__LINE__);
								ret = 1;
								alarmflag = false;
							}
						}
					}
				}		
			}
		}
	
		if(alarmflag)
		{
			ALARM_INFO_S alarmInfo;
			rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
			alarmInfo.AlarmType = HANW_CUS_AUDIOINFO_E;
			AlarmList::Instance()->WriteAlarmIntoList(&alarmInfo);
		}
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, ret, "setLullabyAudio", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getAlarmAudioHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("\e[1;35m [%s]<%d>[--getAlarmAudioHandle-----]\033[0m\n",__func__,__LINE__);
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &allocaType = spcltmpDom->GetAllocator();

		char music[3][32] = {"Alarm-Siren","Bien-Bebe","Little-Star"}; 
		
		//const IpcSysJsonPara::SoundDetectionParam_t* pSoundDetectionParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SoundDetectionParam_t>(IpcSysJsonPara::TYPE_SOUND_DETECTION);
		const IpcSysJsonPara::SoundDetectionParam_t* pSoundDetectionParam = NULL;
		GetStructPtrM(pSoundDetectionParam, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);
		//const IpcSysJsonPara::VolumeParam_t* pVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
		const IpcSysJsonPara::VolumeParam_t* pVolume = NULL;
		GetStructPtrM(pVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

		hl::json::Value cltmpVal3(hl::json::kArrayType);
		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("channel", i, allocaType);
		
			hl::json::Value cltmpVal1(hl::json::kArrayType);	
			for(int j = 0; j < 3; ++j)
			{	
				string str = music[j];
				hl::json::Value cltmpVal2(hl::json::kObjectType);
				cltmpVal2.AddMember("name", str, allocaType);
				cltmpVal2.AddMember("type", j < 1 ? "WarningAlarm":"LullabyMusic", allocaType);
				if(0 == strcmp(music[j], pSoundDetectionParam->AlarmAudioName))
				{
					cltmpVal2.AddMember("buse", 1, allocaType);
				}
				else
				{
					cltmpVal2.AddMember("buse", 0, allocaType);
				}
				cltmpVal1.PushBack(cltmpVal2, allocaType);	
				//json_list.push_back(cltmpVal2);
			}	
			cltmpVal2.AddMember("AlarmListInfo", cltmpVal1, allocaType);
				
			cltmpVal2.AddMember("Volume", pVolume->LineOutVolume * 10, allocaType);
			cltmpVal2.AddMember("PlayTime", 30, allocaType);
			
			cltmpVal3.PushBack(cltmpVal2, allocaType);
			
		}

		spcltmpDom->AddMember("channelInfo", cltmpVal3, allocaType);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getAlarmAudio", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	
	void NormalJason::setAlarmAudioHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		int ret = 0;
		IpcSysJsonPara::SoundDetectionParam_t SoundDetectionParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, SoundDetectionParam);
		
		if (in.IsObject() && in.HasMember("channelInfo"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["channelInfo"], cltmpDomSplit.GetAllocator());
			
			for (unsigned int i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				BOOST_AUTO(iter_alarmname, cltmpVal1.FindMember("AlarmName"));
				
				if(iter_alarmname != cltmpVal1.MemberEnd() && iter_alarmname->value.IsString())
				{
					ret = 1;
				}
			}
		}
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, ret, "setAlarmAudio", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	
	void NormalJason::SetIoAlarmStateChgHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject() || (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum))
		{
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "SetIoAlarmStateChg", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		BOOL bStatus = RS_FALSE;
		int chn = -1;

		IpcSysJsonPara::IOParam_t stIOParam[MAX_ALARMIO_GROUPNUM], stIOParamBp[MAX_ALARMIO_GROUPNUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam);
		rs_memcpy_s(stIOParamBp, sizeof(stIOParam), stIOParam, sizeof(stIOParam));
		
		BOOST_AUTO(itr1, in.FindMember("chn"));
		if(itr1 != in.MemberEnd() && itr1->value.IsInt())
		{
			 chn = itr1->value.GetInt();
		}

		BOOST_AUTO(itr2, in.FindMember("IoAlarmState"));
		
		if(itr2 != in.MemberEnd() && itr2->value.IsInt())
		{
			bStatus = itr2->value.GetInt();
			stIOParam[chn].IoAlarmSet = bStatus ? 2 : 0;
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_IO, stIOParamBp, stIOParam);

		 
		if((pIpcJParmManage().getFuncSwitch()->FloodLightFlag) || \
			(pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) || \
			(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag))
		{
			LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_IO_E);
		}
		
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "SetIoAlarmStateChg", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);

	}

#if 1//chnstream
	void NormalJason::defaultImageControlInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        
        if (!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "defaultImageControlInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

        printJson(in);

        int result = 0;

        if(in.HasMember("Channel"))
        {
            hl::json::document cltmpDomSplit;
            cltmpDomSplit.SetArray();
            cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());

            for (RS_U32 chn = 0; chn < cltmpDomSplit.Size(); ++chn)
            {
                RS_S32 s32Chn = -1;
                const hl::json::Value &valChannelInfo = cltmpDomSplit[chn];
                
                if (valChannelInfo.HasMember("Channel") && valChannelInfo["Channel"].IsInt())
               	{
                    s32Chn = valChannelInfo["Channel"].GetInt();
				}
				
                if (-1 == s32Chn || s32Chn >= MAX_CHN_NUM)
                {
                    continue;
                }

                if (valChannelInfo.HasMember("default") && valChannelInfo["default"].IsInt())
                {
                    if(valChannelInfo["default"].GetInt())
                    {
						IpcSysJsonPara::CameraParam_t  Camera[MAX_CHN_NUM], CameraBp[MAX_CHN_NUM];
						rs_memset_s(Camera , sizeof(Camera), 0 , sizeof(Camera));
						rs_memset_s(CameraBp , sizeof(CameraBp), 0 , sizeof(CameraBp));
						
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraBp);
						pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Camera);
						Camera[MAX_CHN_NUM-1].FlickerCtrl = CameraBp[MAX_CHN_NUM-1].FlickerCtrl;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Camera, true);
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraBp, Camera);

						if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
						{
							IpcSysJsonPara::PreviewCtrl_t PreviewCtrl[MAX_CHN_NUM], PreviewCtrlBp[MAX_CHN_NUM];
							rs_memset_s(PreviewCtrl, sizeof(PreviewCtrl), 0, sizeof(PreviewCtrl));
							rs_memset_s(PreviewCtrlBp, sizeof(PreviewCtrlBp), 0, sizeof(PreviewCtrlBp));
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrlBp);
							PreviewCtrl[0].FloodLightValue = 100;
							PreviewCtrl[0].SupplementLightValue = 100;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrlBp, PreviewCtrl);
							
							
							std::vector<unsigned int> DefaultScheduleVec;
							pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_IMAGE, DefaultScheduleVec);
							pIpcJParmManage().DefaultScheduleParameter(DefaultScheduleVec, 0);
						}
						
						result = 1;
                    }
                }
            }
        }

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, result, "defaultImageControlInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	
	void NormalJason::getImageControlInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value arrChannel(hl::json::kArrayType);
		
		const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
		//const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
		GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		//const IpcSysJsonPara::CameraParam_t* pstCameraNight = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);
		const IpcSysJsonPara::CameraParam_t* pstCameraNight = NULL;
		GetStructPtrM(pstCameraNight, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);
		//const IpcSysJsonPara::PreviewCtrl_t* pstPreviewCtrl = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PreviewCtrl_t>(IpcSysJsonPara::TYPE_PREVIEW_CTRL);
		const IpcSysJsonPara::PreviewCtrl_t* pstPreviewCtrl = NULL;
		GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
		const char *s8WeekDay[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
		
		for (RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            bool isWDRorDWDR = (cpstFuncSwitch->IECustomer == CUSTOMER_LOREX || \
                                cpstFuncSwitch->IECustomer == CUSTOMER_HD_PRO_NORMAL || \
                                cpstFuncSwitch->IECustomer == CUSTOMER_BNI || \
                                SensorConfig::Instance()->checkSensorCfg(chn)->bNeedSetViWdr) ? true : false;	//true:use wdr, false:use dwdr

			hl::json::Value objChannelInfo(hl::json::kObjectType);
			
			objChannelInfo.AddMember("Channel", chn, cltmpAltor);
			if(pstCamera->ImageSetting != 3)
			{
				objChannelInfo.AddMember("image_setting", pstCamera->ImageSetting, cltmpAltor);
			}
			objChannelInfo.AddMember("camera_param_mode", pstCamera->CameraParamMode - 1, cltmpAltor);
			
			 
			{
				objChannelInfo.AddMember("white_light", pstCamera->WhiteLight, cltmpAltor);
				objChannelInfo.AddMember("light_distance", pstPreviewCtrl->SupplementLightValue, cltmpAltor);

				RS_U8 u8FLTNormalScheduleValue[8][48] = {0};
				pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8FLTNormalScheduleValue, 0);

				hl::json::Value arrWhiteLightSchedule(hl::json::kArrayType);
				hl::json::Value objWeekDay(hl::json::kObjectType);
				hl::json::Value arrWeekDay(hl::json::kArrayType);
				
				for (int i = 0; i != 7; i++) 
				{
					hl::json::Value objWeekInfo(hl::json::kObjectType);
					hl::json::Value arrTimeData(hl::json::kArrayType);
					
					for (int j = 0; j < 48; j++)
					{
						arrTimeData.PushBack(u8FLTNormalScheduleValue[i][j], cltmpAltor);
					}

					objWeekInfo.AddMember("day", rapidjson::GenericStringRef<char>(s8WeekDay[i]), cltmpAltor);
					objWeekInfo.AddMember("time", arrTimeData, cltmpAltor);
					arrWeekDay.PushBack(objWeekInfo, cltmpAltor);
					
				}
				
				objWeekDay.AddMember("week", arrWeekDay, cltmpAltor);
				arrWhiteLightSchedule.PushBack(objWeekDay, cltmpAltor);
				objChannelInfo.AddMember("whitelight_schedule", arrWhiteLightSchedule, cltmpAltor);
			}
			
			 
			{
				objChannelInfo.AddMember("ir_cut_mode", pstCamera->IRCutMode, cltmpAltor);
				objChannelInfo.AddMember("ir_cut_delay", pstCamera->IRCutDelay, cltmpAltor);
				objChannelInfo.AddMember("irled_type", pIpcJParmManage().getFuncSwitch()->LEDType, cltmpAltor);
				objChannelInfo.AddMember("low_beam_light", pstCamera->IRLEDStrength, cltmpAltor);
				objChannelInfo.AddMember("high_beam_light", pstCamera->IRLEDStrengthEx, cltmpAltor);

				switch(pstCamera->LEDEnable)
				{
					case 2: 	objChannelInfo.AddMember("ir_led", 2, cltmpAltor); 	break;	//Auto
					case 4: 	objChannelInfo.AddMember("ir_led", 0, cltmpAltor); 	break;	//OFF
					default:	objChannelInfo.AddMember("ir_led", 3, cltmpAltor); 	break;	//Manual
				}
			
				RS_U8 u8IRCutScheduleValue[8][48] = {0};
				pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8IRCutScheduleValue, 0);

				hl::json::Value arrIRCutSchedule(hl::json::kArrayType);
				hl::json::Value objWeekDay(hl::json::kObjectType);
				hl::json::Value arrWeekDay(hl::json::kArrayType);
				
				for (int i = 0; i != 7; i++) 
				{
					hl::json::Value objWeekInfo(hl::json::kObjectType);
					hl::json::Value arrTimeData(hl::json::kArrayType);
					
					for (int j = 0; j < 48; j++) 
					{
						arrTimeData.PushBack(u8IRCutScheduleValue[i][j], cltmpAltor);
					}

					objWeekInfo.AddMember("day", rapidjson::GenericStringRef<char>(s8WeekDay[i]), cltmpAltor);
					objWeekInfo.AddMember("time", arrTimeData, cltmpAltor);
					arrWeekDay.PushBack(objWeekInfo, cltmpAltor);
					
				}
				
				objWeekDay.AddMember("week", arrWeekDay, cltmpAltor);
				arrIRCutSchedule.PushBack(objWeekDay, cltmpAltor);
				objChannelInfo.AddMember("ircut_schedule", arrIRCutSchedule, cltmpAltor);
			}
#if 0
			 
			{
				RS_U8 u8ImageSettingScheduleValue[8][48] = {0};
				pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_IMAGE_SET, u8ImageSettingScheduleValue);

				hl::json::Value arrImageSettingSchedule(hl::json::kArrayType);
				hl::json::Value objWeekDay(hl::json::kObjectType);
				hl::json::Value arrWeekDay(hl::json::kArrayType);
				
				for (int i = 0; i != 7; i++) 
				{
					hl::json::Value objWeekInfo(hl::json::kObjectType);
					hl::json::Value arrTimeData(hl::json::kArrayType);
					
					for (int j = 0; j < 48; j++) 
					{
						arrTimeData.PushBack(u8ImageSettingScheduleValue[i][j], cltmpAltor);
					}

					objWeekInfo.AddMember("day", rapidjson::GenericStringRef<char>(s8WeekDay[i]), cltmpAltor);
					objWeekInfo.AddMember("time", arrTimeData, cltmpAltor);
					arrWeekDay.PushBack(objWeekInfo, cltmpAltor);
					
				}
				
				objWeekDay.AddMember("week", arrWeekDay, cltmpAltor);
				arrImageSettingSchedule.PushBack(objWeekDay, cltmpAltor);
				objChannelInfo.AddMember("image_setting_schedule", arrImageSettingSchedule, cltmpAltor);
			}
#endif
			 
		#if 0
			if(cpstFuncSwitch->BlackWhiteColorEnable && \
			  ((cpstFuncSwitch->SupportFullColorMode == RS_FALSE) || ((cpstFuncSwitch->SupportFullColorMode) && \
			   (pstCamera->ImageSetting == 1 || pstCamera->ImageSetting == 3))))
			{
				if(pstCameraNight->Flip && pstCameraNight->Mirror)
				{
					objChannelInfo.AddMember("mirror_mode", 3, cltmpAltor);
				}
				else if(pstCameraNight->Flip)
				{
					objChannelInfo.AddMember("mirror_mode", 1, cltmpAltor);
				}
				else if(pstCameraNight->Mirror)
				{
					objChannelInfo.AddMember("mirror_mode", 2, cltmpAltor);
				}
				else
				{
					objChannelInfo.AddMember("mirror_mode", 0, cltmpAltor);
				}

				if(pstCameraNight->Rotate == 0 || pstCameraNight->Rotate == 2)
				{
					objChannelInfo.AddMember("corridor_mode", 0, cltmpAltor);
				}
				else
				{
					objChannelInfo.AddMember("corridor_mode", 1, cltmpAltor);
				}

				if(pstCameraNight->Rotate == 0 || pstCameraNight->Rotate == 1)
				{
					objChannelInfo.AddMember("angle_rotation", 0, cltmpAltor);
				}
				else
				{
					objChannelInfo.AddMember("angle_rotation", 2, cltmpAltor);
				}

				RS_U8 BackLight_Value = 3;
				
				if(pstCameraNight->BackLightSwitch == 1 && pstCameraNight->DwdrMode == 0 && pstCameraNight->HLCSwitch == 0)
				{
					BackLight_Value = 2;
				}
				else if(pstCameraNight->DwdrMode == 1 &&  pstCameraNight->HLCSwitch == 0 && pstCameraNight->BackLightSwitch == 0)
				{
					BackLight_Value = 0;
				}
				else if(pstCameraNight->HLCSwitch == 1 && pstCameraNight->BackLightSwitch == 0  && pstCameraNight->DwdrMode == 0 )
				{
					BackLight_Value  = 1;
				}
				else
				{
					BackLight_Value = 3;
				}

				objChannelInfo.AddMember("back_light", BackLight_Value > 1 ? BackLight_Value - 1 : BackLight_Value, cltmpAltor);
				objChannelInfo.AddMember("hlc_strength", pstCameraNight->HLCStrength, cltmpAltor);
				objChannelInfo.AddMember("wdr_or_dwdr", isWDRorDWDR, cltmpAltor);
				objChannelInfo.AddMember("wdr_coefficeient", pstCameraNight->DwdrStrength, cltmpAltor);
				objChannelInfo.AddMember("blc_level_type", pIpcJParmManage().getFuncSwitch()->BLCSliderEnable, cltmpAltor);
				objChannelInfo.AddMember("blc_level", pstCameraNight->BackLightLevelBp, cltmpAltor);
				objChannelInfo.AddMember("denoising", pstCameraNight->R3dnrMode, cltmpAltor);
				objChannelInfo.AddMember("denoising_level", pstCameraNight->R3dnrThreshTarget, cltmpAltor);
				objChannelInfo.AddMember("back_light_area", pstCameraNight->BackLightZone, cltmpAltor);
				objChannelInfo.AddMember("agc_mode", pIpcJParmManage().getFuncSwitch()->AGCSliderEnable, cltmpAltor);
				objChannelInfo.AddMember("gain", pstCameraNight->GainControlMode, cltmpAltor);
				objChannelInfo.AddMember("white_balance", pstCameraNight->WBMode, cltmpAltor);
				objChannelInfo.AddMember("red_tuning", pstCameraNight->Rgain, cltmpAltor);
				objChannelInfo.AddMember("green_tuning", pstCameraNight->Ggain, cltmpAltor);
				objChannelInfo.AddMember("blue_tuning", pstCameraNight->Bgain, cltmpAltor);
				objChannelInfo.AddMember("flickercrtl", pstCameraNight->FlickerCtrl, cltmpAltor);
				objChannelInfo.AddMember("exposure_mode", pstCameraNight->ShutterMode, cltmpAltor);
				objChannelInfo.AddMember("shutter_limit", pstCameraNight->ShutterSpeed, cltmpAltor);
				objChannelInfo.AddMember("defog_mode", pstCameraNight->DefogMode, cltmpAltor);
				objChannelInfo.AddMember("defogging_level", pstCameraNight->DefogStrength, cltmpAltor);
			}
			else
		#endif
			{
				if(pstCamera->Flip && pstCamera->Mirror)
				{
					objChannelInfo.AddMember("mirror_mode", 3, cltmpAltor);
				}
				else if(pstCamera->Flip)
				{
					objChannelInfo.AddMember("mirror_mode", 1, cltmpAltor);
				}
				else if(pstCamera->Mirror)
				{
					objChannelInfo.AddMember("mirror_mode", 2, cltmpAltor);
				}
				else
				{
					objChannelInfo.AddMember("mirror_mode", 0, cltmpAltor);
				}

				if(pstCamera->Rotate == 0 || pstCamera->Rotate == 2)
				{
					objChannelInfo.AddMember("corridor_mode", 0, cltmpAltor);
				}
				else
				{
					objChannelInfo.AddMember("corridor_mode", 1, cltmpAltor);
				}

				if(pstCamera->Rotate == 0 || pstCamera->Rotate == 1)
				{
					objChannelInfo.AddMember("angle_rotation", 0, cltmpAltor);
				}
				else
				{
					objChannelInfo.AddMember("angle_rotation", 2, cltmpAltor);
				}

				RS_U8 BackLight_Value = 3;
				
				if(pstCamera->BackLightSwitch == 1 && pstCamera->DwdrMode == 0 && pstCamera->HLCSwitch == 0)
				{
					BackLight_Value = 2;
				}
				else if(pstCamera->DwdrMode == 1 &&  pstCamera->HLCSwitch == 0 && pstCamera->BackLightSwitch == 0)
				{
					BackLight_Value = 0;
				}
				else if(pstCamera->HLCSwitch == 1 && pstCamera->BackLightSwitch == 0  && pstCamera->DwdrMode == 0 )
				{
					BackLight_Value  = 1;
				}
				else
				{
					BackLight_Value = 3;
				}

				objChannelInfo.AddMember("back_light", BackLight_Value, cltmpAltor);
				objChannelInfo.AddMember("hlc_strength", pstCamera->HLCStrength, cltmpAltor);
				objChannelInfo.AddMember("wdr_or_dwdr", isWDRorDWDR, cltmpAltor);
				objChannelInfo.AddMember("wdr_coefficeient", pstCamera->DwdrStrength, cltmpAltor);
				objChannelInfo.AddMember("blc_level_type", pIpcJParmManage().getFuncSwitch()->BLCSliderEnable, cltmpAltor);
				objChannelInfo.AddMember("blc_level", pstCamera->BackLightLevelBp, cltmpAltor);
				objChannelInfo.AddMember("denoising", pstCamera->R3dnrMode, cltmpAltor);
				objChannelInfo.AddMember("denoising_level", pstCamera->R3dnrThreshTarget, cltmpAltor);
				objChannelInfo.AddMember("back_light_area", pstCamera->BackLightZone, cltmpAltor);
				objChannelInfo.AddMember("agc_mode", pIpcJParmManage().getFuncSwitch()->AGCSliderEnable, cltmpAltor);
				objChannelInfo.AddMember("gain", pstCamera->GainControlMode, cltmpAltor);
				objChannelInfo.AddMember("white_balance", pstCamera->WBMode, cltmpAltor);
				objChannelInfo.AddMember("red_tuning", pstCamera->Rgain, cltmpAltor);
				objChannelInfo.AddMember("green_tuning", pstCamera->Ggain, cltmpAltor);
				objChannelInfo.AddMember("blue_tuning", pstCamera->Bgain, cltmpAltor);
				objChannelInfo.AddMember("flickercrtl", pstCamera->FlickerCtrl, cltmpAltor);
				objChannelInfo.AddMember("exposure_mode", pstCamera->ShutterMode, cltmpAltor);
				objChannelInfo.AddMember("shutter_limit", pstCamera->ShutterSpeed, cltmpAltor);
				objChannelInfo.AddMember("defog_mode", pstCamera->DefogMode, cltmpAltor);
				objChannelInfo.AddMember("defogging_level", pstCamera->DefogStrength, cltmpAltor);
			}
			
			arrChannel.PushBack(objChannelInfo, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", arrChannel, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getImageControlInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
    
	void NormalJason::setImageControlInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
        AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
        
        if (!in.IsObject())
        {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setImageControlInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
            return;
        }

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
		RS_BOOL isSupportCorridor = RS_FALSE;	

	#if defined(__PLATFORM_NT9852X__)
		isSupportCorridor = RS_TRUE;
	#endif

		IpcSysJsonPara::CameraParam_t  stCamera[MAX_CHN_NUM], stCameraBp[MAX_CHN_NUM];
		IpcSysJsonPara::CameraParam_t  stCameraNight[MAX_CHN_NUM], stCameraNightBp[MAX_CHN_NUM];
		IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
		rs_memset_s(stCamera, sizeof(stCamera), 0, sizeof(stCamera));
		rs_memset_s(stCameraBp, sizeof(stCameraBp), 0, sizeof(stCameraBp));
		rs_memset_s(stCameraNight, sizeof(stCameraNight), 0, sizeof(stCameraNight));
		rs_memset_s(stCameraNightBp, sizeof(stCameraNightBp), 0, sizeof(stCameraNightBp));
		rs_memset_s(stPreviewCtrl, sizeof(stPreviewCtrl), 0, sizeof(stPreviewCtrl));
		rs_memset_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), 0, sizeof(stPreviewCtrlBp));
			
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNight);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
		rs_memcpy_s(stCameraBp, sizeof(stCamera), stCamera, sizeof(stCamera));
		rs_memcpy_s(stCameraNightBp, sizeof(stCameraNight), stCameraNight, sizeof(stCameraNight));
		rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrl), stPreviewCtrl, sizeof(stPreviewCtrl));

        if(in.HasMember("Channel"))
        {
            hl::json::document cltmpDomSplit;
            cltmpDomSplit.SetArray();
            cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());

            for (RS_U32 chn = 0; chn < cltmpDomSplit.Size(); ++chn)
            {
                RS_S32 s32Chn = -1;
                const hl::json::Value &valChannelInfo = cltmpDomSplit[chn];
                
                if (valChannelInfo.HasMember("Channel") && valChannelInfo["Channel"].IsInt())
               	{
                    s32Chn = valChannelInfo["Channel"].GetInt();
				}
				
                if (-1 == s32Chn || s32Chn >= MAX_CHN_NUM)
                {
                    continue;
                }

                RS_BOOL isWDRorDWDR = (cpstFuncSwitch->IECustomer == CUSTOMER_LOREX || \
                                        cpstFuncSwitch->IECustomer == CUSTOMER_HD_PRO_NORMAL || \
                                        cpstFuncSwitch->IECustomer == CUSTOMER_BNI || \
                                        SensorConfig::Instance()->checkSensorCfg(s32Chn)->bNeedSetViWdr) ? RS_TRUE : RS_FALSE;	//true:use wdr, false:use dwdr

                if (valChannelInfo.HasMember("image_setting") && valChannelInfo["image_setting"].IsInt())
                {
                	#if !defined(__PLATFORM_AX620__)
                    stCamera[s32Chn].ImageSetting = valChannelInfo["image_setting"].GetInt();
					#endif
                }
				
      			if(stCamera[s32Chn].ImageSetting == 0)	
                {
					if(valChannelInfo.HasMember("white_light") && valChannelInfo["white_light"].IsInt())
	                {
	                    stCamera[s32Chn].WhiteLight = valChannelInfo["white_light"].GetInt();
	                }

	                if((stCamera[s32Chn].WhiteLight == 1) && \
	                	valChannelInfo.HasMember("light_distance") && valChannelInfo["light_distance"].IsInt())	
	                {
						stPreviewCtrl[s32Chn].SupplementLightValue = valChannelInfo["light_distance"].GetInt();
	                }
					else if((stCamera[s32Chn].WhiteLight == 2) && \
							(valChannelInfo.HasMember("whitelight_schedule") && valChannelInfo["whitelight_schedule"].IsArray()))
					{
						const hl::json::Value &valScheduleInfo = valChannelInfo["whitelight_schedule"];

						for(unsigned int n = 0; n < valScheduleInfo.Size(); n++)
						{
							const hl::json::Value &objWeekInfo = valScheduleInfo[n];

							if(objWeekInfo.IsObject())
							{
								if(objWeekInfo.HasMember("week") && objWeekInfo["week"].IsArray())
								{
									RS_U8 u8FLTNormalScheduleValue[8][48] = {0};
									
									const hl::json::Value &arrWeekInfo = objWeekInfo["week"];
									
									for(int i = 0; i < 7; i++)
									{
										const hl::json::Value &valWeekInfo = arrWeekInfo[i];
										
										if(valWeekInfo.IsObject())
										{
											const hl::json::Value &valDayInfo = valWeekInfo["time"];
									
											if(valDayInfo.IsArray())
											{
												for(int j = 0; j < 48; j++)
												{
													u8FLTNormalScheduleValue[i][j] = valDayInfo[j].GetInt();
												}
											}
										}
									}
									
									pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_FLT_NORMAL, u8FLTNormalScheduleValue, 0);
								}
							}
						}
					}
                }
                else if(stCamera[s32Chn].ImageSetting == 1 || stCamera[s32Chn].ImageSetting == 3)	
                {
					if(valChannelInfo.HasMember("ir_cut_mode") && valChannelInfo["ir_cut_mode"].IsInt())
	                {
	                    stCamera[s32Chn].IRCutMode = valChannelInfo["ir_cut_mode"].GetInt();
						if (pIpcJParmManage().getFuncSwitch()->HidenGPIOAuto == RS_TRUE && stCamera[s32Chn].IRCutMode == 0)
						{
							stCamera[s32Chn].IRCutMode = 3;
						}
	                }

	                if(stCamera[s32Chn].IRCutMode != 1)
	                {
						/*if(valChannelInfo.HasMember("ir_cut_delay") && valChannelInfo["ir_cut_delay"].IsInt())
		                {
		                    stCamera[s32Chn].IRCutDelay = valChannelInfo["ir_cut_delay"].GetInt();
		                }*/

		                if(valChannelInfo.HasMember("ir_led") && valChannelInfo["ir_led"].IsInt())
		                {
		                    RS_U8 u8LEDEnable = valChannelInfo["ir_led"].GetInt();

		                    switch(u8LEDEnable)
		                    {
								case 0:		stCamera[s32Chn].LEDEnable = 4;		break;		//Off
								case 1:		stCamera[s32Chn].LEDEnable = 1;		break;		//On
								case 2:		stCamera[s32Chn].LEDEnable = 2;		break;		//Auto
								case 3:		stCamera[s32Chn].LEDEnable = 5;		break;		//Manual
								default:										break;
		                    }

		                    if(stCamera[s32Chn].LEDEnable == 1)
		                    {
								stCamera[s32Chn].LEDEnable = 5;	
		                    }
		                }

		                if(stCamera[s32Chn].LEDEnable == 5)
		                {
							if(valChannelInfo.HasMember("low_beam_light") && valChannelInfo["low_beam_light"].IsInt())
							{
								stCamera[s32Chn].IRLEDStrength = valChannelInfo["low_beam_light"].GetInt();
							}

							if(valChannelInfo.HasMember("high_beam_light") && valChannelInfo["high_beam_light"].IsInt())
							{
								stCamera[s32Chn].IRLEDStrengthEx = valChannelInfo["high_beam_light"].GetInt();
							}
		                }

						
						if((stCamera[s32Chn].IRCutMode == 5) && \
		                	valChannelInfo.HasMember("ircut_schedule") && valChannelInfo["ircut_schedule"].IsArray())
			            {
							const hl::json::Value &valScheduleInfo = valChannelInfo["ircut_schedule"];

							for(unsigned int n = 0; n < valScheduleInfo.Size(); n++)
							{
								const hl::json::Value &objWeekInfo = valScheduleInfo[n];

								if(objWeekInfo.IsObject())
								{
									if(objWeekInfo.HasMember("week") && objWeekInfo["week"].IsArray())
									{
										RS_U8 u8IRCutScheduleValue[8][48] = {0};
										
										const hl::json::Value &arrWeekInfo = objWeekInfo["week"];
										
										for(int i = 0; i < 7; i++)
										{
											const hl::json::Value &valWeekInfo = arrWeekInfo[i];
											
											if(valWeekInfo.IsObject())
											{
												const hl::json::Value &valDayInfo = valWeekInfo["time"];
										
												if(valDayInfo.IsArray())
												{
													for(int j = 0; j < 48; j++)
													{
														u8IRCutScheduleValue[i][j] = valDayInfo[j].GetInt();
													}
												}
											}
										}
										
										pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8IRCutScheduleValue, 0);
									}
								}
							}
						}
	                }
				}

				 
				if(valChannelInfo.HasMember("mirror_mode") && valChannelInfo["mirror_mode"].IsInt())
				{
					RS_U8 u8Mirror = valChannelInfo["mirror_mode"].GetInt();

					if(u8Mirror == 1)//VerticalMirroring
					{
						stCamera[s32Chn].Flip = 1;
						stCamera[s32Chn].Mirror = 0;
					}
					else if(u8Mirror == 2)//HorizontalMirroring
					{
						stCamera[s32Chn].Mirror = 1;
						stCamera[s32Chn].Flip   = 0;
					}
					else if(u8Mirror == 3)//All
					{
						stCamera[s32Chn].Mirror = 1;
						stCamera[s32Chn].Flip   = 1;
					}
					else
					{
						stCamera[s32Chn].Mirror = 0;
						stCamera[s32Chn].Flip   = 0;
					}
				}

				RS_U8 u8CorridorMode = 0, u8AngleRotationMode = 0;

				if(isSupportCorridor && \
					(valChannelInfo.HasMember("corridor_mode") && valChannelInfo["corridor_mode"].IsInt()))
				{
					u8CorridorMode = valChannelInfo["corridor_mode"].GetInt();
				}

				if(valChannelInfo.HasMember("angle_rotation") && valChannelInfo["angle_rotation"].IsInt())
				{
					u8AngleRotationMode = valChannelInfo["angle_rotation"].GetInt();
				}

				if((u8CorridorMode == 1 && u8AngleRotationMode == 2) || (u8CorridorMode == 0 && u8AngleRotationMode == 1)) //
				{
					stCamera[s32Chn].Rotate = 1;
				}
				else if((u8CorridorMode == 1 && u8AngleRotationMode == 2) || (u8CorridorMode == 0 && u8AngleRotationMode == 3)) //
				{
					stCamera[s32Chn].Rotate = 3;
				}
				else if(u8CorridorMode == 0 && u8AngleRotationMode == 2)
				{
					stCamera[s32Chn].Rotate = 2;
				}
				else
				{
					stCamera[s32Chn].Rotate = 0;
				}

				 
                {
                	if(valChannelInfo.HasMember("back_light") && valChannelInfo["back_light"].IsInt())
					{
						RS_U8 u8BackLight = valChannelInfo["back_light"].GetInt();

						if(u8BackLight == 0)	//wdr
						{
							stCamera[s32Chn].DwdrMode = 1;
							stCamera[s32Chn].HLCSwitch = 0;
							stCamera[s32Chn].BackLightSwitch = 0;

							
							if(valChannelInfo.HasMember("wdr_coefficeient") && valChannelInfo["wdr_coefficeient"].IsInt())
							{
								stCamera[s32Chn].DwdrStrength = valChannelInfo["wdr_coefficeient"].GetInt();
							}
						}
						else if(cpstFuncSwitch->HLCEnable && u8BackLight == 1)	//hlc
						{
							stCamera[s32Chn].HLCSwitch = 1;
							stCamera[s32Chn].DwdrMode = 0;
							stCamera[s32Chn].BackLightSwitch = 0;

							if(valChannelInfo.HasMember("hlc_strength") && valChannelInfo["hlc_strength"].IsInt())
							{
								stCamera[s32Chn].HLCStrength = valChannelInfo["hlc_strength"].GetInt();
							}
						}
						else if(u8BackLight == 2)	
						{
							stCamera[s32Chn].BackLightSwitch = 1;
							stCamera[s32Chn].DwdrMode = 0;
							stCamera[s32Chn].HLCSwitch = 0;

							if(valChannelInfo.HasMember("blc_level") && valChannelInfo["blc_level"].IsInt())
							{
								stCamera[s32Chn].BackLightLevel = valChannelInfo["blc_level"].GetInt();
								stCamera[s32Chn].BackLightLevelBp = valChannelInfo["blc_level"].GetInt();
							}

							 
							if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SWANN)
							{
								stCamera[s32Chn].BackLightMode = 1;	
							}
							else
							{
								if(valChannelInfo.HasMember("back_light_area") && valChannelInfo["back_light_area"].IsInt())
								{
									stCamera[s32Chn].BackLightZone = valChannelInfo["back_light_area"].GetInt();

									switch(stCamera[s32Chn].BackLightZone)
									{
										case 0:		stCamera[s32Chn].BackLightMode = 2;		break;
										case 1:		stCamera[s32Chn].BackLightMode = 4;		break;
										case 2:		stCamera[s32Chn].BackLightMode = 3;		break;
										case 3:		stCamera[s32Chn].BackLightMode = 5;		break;
										case 4:
										default:	stCamera[s32Chn].BackLightMode = 6;		break;
									}
								}
							}
						}
						else	
						{
							stCamera[s32Chn].BackLightSwitch = 0;
							stCamera[s32Chn].DwdrMode = 0;
							stCamera[s32Chn].HLCSwitch = 0;
						}

						if(valChannelInfo.HasMember("denoising") && valChannelInfo["denoising"].IsInt())
						{
							stCamera[s32Chn].R3dnrMode = valChannelInfo["denoising"].GetInt();

							if((stCamera[s32Chn].R3dnrMode == 2) && \
								(valChannelInfo.HasMember("denoising_level") && valChannelInfo["denoising_level"].IsInt()))
							{
								stCamera[s32Chn].R3dnrThreshTarget = valChannelInfo["denoising_level"].GetInt();
							}
						}

						if(valChannelInfo.HasMember("gain") && valChannelInfo["gain"].IsInt())
						{
							stCamera[s32Chn].GainControlMode = valChannelInfo["gain"].GetInt();

							if(cpstFuncSwitch->AGCSliderEnable)
							{
								SET_BIT(&stCamera[s32Chn].NewParamUsedCheck, 1);
							}
							else
							{
								CLR_BIT(&stCamera[s32Chn].NewParamUsedCheck, 1);
							}
						}
						
						if(valChannelInfo.HasMember("white_balance") && valChannelInfo["white_balance"].IsInt())
						{
							stCamera[s32Chn].WBMode = valChannelInfo["white_balance"].GetInt();

							if(stCamera[s32Chn].WBMode == 1)
							{
								if(valChannelInfo.HasMember("red_tuning") && valChannelInfo["red_tuning"].IsInt())
								{
									stCamera[s32Chn].Rgain = valChannelInfo["red_tuning"].GetInt();
								}

								if(valChannelInfo.HasMember("green_tuning") && valChannelInfo["green_tuning"].IsInt())
								{
									stCamera[s32Chn].Ggain = valChannelInfo["green_tuning"].GetInt();
								}

								if(valChannelInfo.HasMember("blue_tuning") && valChannelInfo["blue_tuning"].IsInt())
								{
									stCamera[s32Chn].Bgain = valChannelInfo["blue_tuning"].GetInt();
								}
							}
						}

						if(valChannelInfo.HasMember("exposure_mode") && valChannelInfo["exposure_mode"].IsInt())
						{
							stCamera[s32Chn].ShutterMode = valChannelInfo["exposure_mode"].GetInt();
						}

						if(valChannelInfo.HasMember("shutter_limit") && valChannelInfo["shutter_limit"].IsInt())
						{
							int shuttervalue = valChannelInfo["shutter_limit"].GetInt();
							if(stCamera[s32Chn].ShutterMode == 1 && shuttervalue == 29)
							{
								if(stCamera[s32Chn].FlickerCtrl == 0)//50hz 1/100
									stCamera[s32Chn].ShutterSpeed = 7;
								else if(stCamera[s32Chn].FlickerCtrl == 1)//60hz 1/120							
									stCamera[s32Chn].ShutterSpeed = 8;
							}
							else
							{
								stCamera[s32Chn].ShutterSpeed = shuttervalue;
							}
						}

						if(valChannelInfo.HasMember("defog_mode") && valChannelInfo["defog_mode"].IsInt())
						{
							stCamera[s32Chn].DefogMode = valChannelInfo["defog_mode"].GetInt();

							if((stCamera[s32Chn].DefogMode == 2) && \
								valChannelInfo.HasMember("defogging_level") && valChannelInfo["defogging_level"].IsInt())
							{
								stCamera[s32Chn].DefogStrength = valChannelInfo["defogging_level"].GetInt();
							}
						}
					}
                }
                
                if(isWDRorDWDR && (stCamera[s32Chn].DwdrMode == 1) && \
                	((stCamera[s32Chn].ShutterSpeed == 0) || (stCamera[s32Chn].ShutterSpeed == 1) || (stCamera[s32Chn].ShutterSpeed == 2)))
                {
					stCamera[s32Chn].ShutterSpeed = stCamera[s32Chn].FlickerCtrl ? 4 : 3;
                }

				if(cpstFuncSwitch->BlackWhiteColorEnable)
				{
					stCamera[s32Chn].CameraParamMode = 1;
				}
            }
        }

		if(cpstFuncSwitch->SupportFullColorMode)
		{
			if((stCamera[0].ImageSetting == 0) && (stCamera[0].DwdrMode == 1) && \
				((stCamera[0].WhiteLight == 1) || (stCamera[0].WhiteLight == 2)))
			{
				 
				if(stCamera[0].WhiteLight != stCameraBp[0].WhiteLight)
				{
					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, please close WDR/DWDR!", spcltmpDom->GetAllocator());

					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setImageControlInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return;
				}

				 
				if(stCamera[0].DwdrMode != stCameraBp[0].DwdrMode)
				{
					stCamera[0].WhiteLight = 0;
				}
			}
			
			if(memcmp(stPreviewCtrlBp, stPreviewCtrl, sizeof(stPreviewCtrl)) != 0)
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, true);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);
			}
		}
		
		if(cpstFuncSwitch->BlackWhiteColorEnable)
		{
			rs_memcpy_s(stCameraNight, sizeof(stCameraNight), stCamera, sizeof(stCamera));
		}
		
        if (0 != memcmp(stCameraBp, stCamera,sizeof(stCamera)))
	    {
			MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraBp, stCamera, 1);
	    }
		
		if (cpstFuncSwitch->BlackWhiteColorEnable && (0 != memcmp(stCameraNightBp, stCameraNight,sizeof(stCameraNight))))
	    {
			MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraBp, stCamera, 1);
	    }

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setImageControlInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
    }

	static void GetMainStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		DEBUG("OK");
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::MainStreamParam_t* pstMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
		const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
		GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
		//const IpcSysJsonPara::CameraParam_t *pstCameraParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCameraParam = NULL;
		GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			cltmpVal2.AddMember("ChnSwitch", 1, cltmpAltor);
			cltmpVal2.AddMember("AudioSwitch", pstMainStream[i].AudioSwitch, cltmpAltor);
			cltmpVal2.AddMember("IFrameInterval", pstMainStream[i].IFrameInterval, cltmpAltor);
			cltmpVal2.AddMember("BitRateMode", pstMainStream[i].BitrateMode, cltmpAltor);
			cltmpVal2.AddMember("Bitrate", pstMainStream[i].Bitrate, cltmpAltor);
			cltmpVal2.AddMember("CustomBitrate", pstMainStream[i].CustomBitrate, cltmpAltor);
			cltmpVal2.AddMember("BitrateType", pstMainStream[i].BitrateType, cltmpAltor);
			cltmpVal2.AddMember("VideoQuality", pstMainStream[i].VideoQuality, cltmpAltor);
			cltmpVal2.AddMember("ProfileLevel", pstMainStream[i].ProfileLevel, cltmpAltor);
			
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_MAVERIK)
			{
				cltmpVal2.AddMember("HaveAudio", 0, cltmpAltor);
			}
			else
			{
				cltmpVal2.AddMember("HaveAudio", pIpcJParmManage().getFuncSwitch()->AudioShowFlag, cltmpAltor);
			}
			
			cltmpVal2.AddMember("UseJPEG", pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable, cltmpAltor);

			RS_U8 u8UseEncType = IPC_Reserve_e;
			RS_U8 u8VideoEncType = pstMainStream[i].VideoType;
			
		#ifdef _SUPPORT_CUSTOM_CONFIG_
			u8UseEncType = pIpcJParmManage().getFuncSwitch()->Func_Shield_H265 ? IPC_RS_H264_e : IPC_Reserve_e;
		#else
			u8UseEncType = IPC_Reserve_e;
		#endif
			
			if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
			{
				u8UseEncType = IPC_RS_H264_H265_plus_e;
				
				if(pstMainStream[i].UseVideoTypePlus == 1)
				{
					if(pstMainStream[i].VideoType == VT_H264)
					{
						u8VideoEncType = VT_H264_PLUS;
					}
					else if(pstMainStream[i].VideoType == VT_H265)
					{
						u8VideoEncType = VT_H265_PLUS;
					}
					else
					{
					   u8VideoEncType = VT_H264;
					}
				}
			}

			cltmpVal2.AddMember("VideoEncType", u8VideoEncType, cltmpAltor);
			cltmpVal2.AddMember("UsedEncType", u8UseEncType, cltmpAltor);

			hl::json::Value cltmpVal3(hl::json::kArrayType);
			RS_S32 s32ResolutionNum = SensorConfig::Instance()->checkSensorCfg(i)->availableResSize[0];
			RS_U8 u8FrameRate = 0;
			RS_S32 s32CurrIndex = 0;
			u8FrameRate = pstMainStream[i].Fps;
			
			for(RS_S32 j = 0; j < s32ResolutionNum; j++)
			{
				Size_t stSize;
				Resolution_E enResolution = (Resolution_E)SensorConfig::Instance()->checkSensorCfg(i)->availableResIndex[0][j];
				GetImageSize(enResolution, &stSize);

				RS_U8 u8MaxFps = 0;
				RS_S32 s32Format = 0;
				
				if(pstCameraParam->FlickerCtrl == 1 || \
					((pstCameraParam->FlickerCtrl == 2 || pstCameraParam->FlickerCtrl == 4) && \
						(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL || pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI)))
				{
					s32Format = 1;
				}
				else
				{
					s32Format = 0;
				}

				u8MaxFps = MainThread::Instance()->GetStreamMaxFps(MENC_TYPE_BIGSTREAM, s32Format, enResolution, 0);

				if(enResolution == pstMainStream[i].Resolution)
				{
					u8FrameRate = (u8FrameRate > u8MaxFps) ? u8MaxFps : u8FrameRate;
					s32CurrIndex = j;
				}

				RS_S32 s32Maxbitrate = 26;
				RS_U32 u32BitrateRange = 0;
				
				if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_SWANN && \
					(pIpcJParmManage().getFuncSwitch()->FishEyeEnable || pIpcJParmManage().getFuncSwitch()->IPC4KEnable))
				{
					s32Maxbitrate = 30;
				}
				else
				{
					SET_BIT_UNINT(&u32BitrateRange, 28);
				}

				for(RS_S32 k = 9; k < s32Maxbitrate; k++)
				{
					SET_BIT_UNINT(&u32BitrateRange, k);
				}

				hl::json::Value cltmpVal4(hl::json::kObjectType);
				cltmpVal4.AddMember("FrameRateMin", SensorConfig::Instance()->checkSensorCfg(i)->minFpsByRes[enResolution], cltmpAltor);
				cltmpVal4.AddMember("FrameRateMax", u8MaxFps, cltmpAltor);
				cltmpVal4.AddMember("ResolutionWidth", stSize.w, cltmpAltor);
				cltmpVal4.AddMember("ResolutionHight", stSize.h, cltmpAltor);
				cltmpVal4.AddMember("BitrateRange", u32BitrateRange, cltmpAltor);
				cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
			}

			cltmpVal2.AddMember("ResolutionIndex", s32CurrIndex, cltmpAltor);
			cltmpVal2.AddMember("FrameRate", u8FrameRate, cltmpAltor);
			cltmpVal2.AddMember("Range", cltmpVal3, cltmpAltor);

			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}

		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void GetSubStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		DEBUG("OK");
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();

		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::MainStreamParam_t* pstMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
		//const IpcSysJsonPara::SubStreamParam_t* pstSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
		const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
		GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);									
		const IpcSysJsonPara::SubStreamParam_t* pstSubStream = NULL;
		GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
		//const IpcSysJsonPara::CameraParam_t *pstCameraParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCameraParam = NULL;
		GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			{
				cltmpVal2.AddMember("ChnSwitch", 1, cltmpAltor);
			}

			cltmpVal2.AddMember("AudioSwitch", pstSubStream[i].AudioSwitch, cltmpAltor);
			cltmpVal2.AddMember("IFrameInterval", pstSubStream[i].IFrameInterval, cltmpAltor);
			cltmpVal2.AddMember("BitRateMode", pstSubStream[i].BitrateMode, cltmpAltor);
			cltmpVal2.AddMember("Bitrate", pstSubStream[i].Bitrate, cltmpAltor);
			cltmpVal2.AddMember("CustomBitrate", pstSubStream[i].CustomBitrate, cltmpAltor);
			cltmpVal2.AddMember("BitrateType", pstSubStream[i].BitrateType, cltmpAltor);
			cltmpVal2.AddMember("VideoQuality", pstSubStream[i].VideoQuality, cltmpAltor);
			cltmpVal2.AddMember("ProfileLevel", pstSubStream[i].ProfileLevel, cltmpAltor);
			
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_MAVERIK)
			{
				cltmpVal2.AddMember("HaveAudio", 0, cltmpAltor);
			}
			else
			{
				cltmpVal2.AddMember("HaveAudio", pIpcJParmManage().getFuncSwitch()->AudioShowFlag, cltmpAltor);
			}

			if(pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable)
			{
				cltmpVal2.AddMember("UseJPEG", pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable, cltmpAltor);
			}
			else
			{
				cltmpVal2.AddMember("UseJPEG", pIpcJParmManage().getFuncSwitch()->JPEGEnable, cltmpAltor);
			}

			RS_U8 u8UseEncType = IPC_Reserve_e;
			RS_U8 u8VideoEncType = pstSubStream[i].VideoType;
			
		#ifdef _SUPPORT_CUSTOM_CONFIG_
			u8UseEncType = pIpcJParmManage().getFuncSwitch()->Func_Shield_H265 ? IPC_RS_H264_e : IPC_Reserve_e;
		#else
			u8UseEncType = IPC_Reserve_e;
		#endif
		
			if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
			{
				u8UseEncType = IPC_RS_H264_H265_plus_e;
				
				if(pstSubStream[i].UseVideoTypePlus == 1)
				{
					if(pstSubStream[i].VideoType == VT_H264)
					{
						u8VideoEncType = VT_H264_PLUS;
					}
					else if(pstSubStream[i].VideoType == VT_H265)
					{
						u8VideoEncType = VT_H265_PLUS;
					}
					else
					{
					   u8VideoEncType = VT_H264;
					}
				}
			}

			cltmpVal2.AddMember("VideoEncType", u8VideoEncType, cltmpAltor);
			cltmpVal2.AddMember("UsedEncType", u8UseEncType, cltmpAltor);

			hl::json::Value cltmpVal3(hl::json::kArrayType);
			RS_S32 s32ResolutionNum = SensorConfig::Instance()->checkSensorCfg(i)->availableResSize[1];
			RS_U8 u8FrameRate = 0;
			RS_S32 s32CurrIndex = 0;

			u8FrameRate = pstSubStream[i].Fps;
		
			for(RS_S32 j = 0; j < s32ResolutionNum; j++)
			{
				Size_t stSize;
				
				Resolution_E enResolution = (Resolution_E)SensorConfig::Instance()->checkSensorCfg(i)->availableResIndex[1][j];
				GetImageSize(enResolution, &stSize);
			
				if(enResolution == RES_D1 && pstCameraParam->FlickerCtrl == 1)
				{
					stSize.h = 480; 
				}

				RS_U8 u8MaxFps = 0;
				RS_S32 s32Format = 0;
				
				if(pstCameraParam->FlickerCtrl == 1 || \
					((pstCameraParam->FlickerCtrl == 2 || pstCameraParam->FlickerCtrl == 4) && \
						(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL || pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI)))
				{
					s32Format = 1;
				}
				else
				{
					s32Format = 0;
				}

				u8MaxFps = MainThread::Instance()->GetStreamMaxFps(MENC_TYPE_SMALLSTREAM, s32Format, enResolution, 0);

				if(enResolution == pstSubStream[i].Resolution)
				{
					u8FrameRate = (u8FrameRate > u8MaxFps) ? u8MaxFps : u8FrameRate;
					s32CurrIndex = j;
				}

				RS_U32 u32BitrateRange = 0;
				
				for(RS_S32 k = 8; k < 23; k++)
				{

					SET_BIT_UNINT(&u32BitrateRange, k);
				}

				hl::json::Value cltmpVal4(hl::json::kObjectType);
				cltmpVal4.AddMember("FrameRateMin", SensorConfig::Instance()->checkSensorCfg(i)->minFpsByRes[enResolution], cltmpAltor);
				cltmpVal4.AddMember("FrameRateMax", u8MaxFps, cltmpAltor);
				cltmpVal4.AddMember("ResolutionWidth", stSize.w, cltmpAltor);
				cltmpVal4.AddMember("ResolutionHight", stSize.h, cltmpAltor);
				cltmpVal4.AddMember("BitrateRange", u32BitrateRange, cltmpAltor);
				cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
			}

			cltmpVal2.AddMember("ResolutionIndex", s32CurrIndex, cltmpAltor);
			cltmpVal2.AddMember("FrameRate", u8FrameRate, cltmpAltor);
			cltmpVal2.AddMember("Range", cltmpVal3, cltmpAltor);

			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}

		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void GetMobileStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		DEBUG("OK");
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::MainStreamParam_t* pstMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
		//const IpcSysJsonPara::MobileStreamParam_t* pstMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
		const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
		GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);									
		const IpcSysJsonPara::MobileStreamParam_t* pstMobileStream = NULL;
		GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
		//const IpcSysJsonPara::CameraParam_t *pstCameraParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCameraParam = NULL;
		GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			cltmpVal2.AddMember("ChnSwitch", pstMobileStream[i].VideoSwtich, cltmpAltor);
			cltmpVal2.AddMember("AudioSwitch", pstMobileStream[i].AudioSwitch, cltmpAltor);
			cltmpVal2.AddMember("IFrameInterval", pstMobileStream[i].IFrameInterval, cltmpAltor);
			cltmpVal2.AddMember("BitRateMode", pstMobileStream[i].BitrateMode, cltmpAltor);
			cltmpVal2.AddMember("Bitrate", pstMobileStream[i].Bitrate, cltmpAltor);
			cltmpVal2.AddMember("CustomBitrate", pstMobileStream[i].CustomBitrate, cltmpAltor);
			cltmpVal2.AddMember("BitrateType", pstMobileStream[i].BitrateType, cltmpAltor);
			cltmpVal2.AddMember("VideoQuality", pstMobileStream[i].VideoQuality, cltmpAltor);
			cltmpVal2.AddMember("ProfileLevel", pstMobileStream[i].ProfileLevel, cltmpAltor);
			
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_MAVERIK)
			{
				cltmpVal2.AddMember("HaveAudio", 0, cltmpAltor);
			}
			else
			{
				cltmpVal2.AddMember("HaveAudio", pIpcJParmManage().getFuncSwitch()->AudioShowFlag, cltmpAltor);
			}

			cltmpVal2.AddMember("UseJPEG", pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable, cltmpAltor);

			RS_U8 u8UseEncType = IPC_Reserve_e;
			RS_U8 u8VideoEncType = pstMobileStream[i].VideoType;
			
		#ifdef _SUPPORT_CUSTOM_CONFIG_
			u8UseEncType = pIpcJParmManage().getFuncSwitch()->Func_Shield_H265 ? IPC_RS_H264_e : IPC_Reserve_e;
		#else
			u8UseEncType = IPC_Reserve_e;
		#endif
		
			if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
			{
				u8UseEncType = IPC_RS_H264_H265_plus_e;
				
				if(pstMobileStream[i].UseVideoTypePlus == 1)
				{
					if(pstMobileStream[i].VideoType == VT_H264)
					{
						u8VideoEncType = VT_H264_PLUS;
					}
					else if(pstMobileStream[i].VideoType == VT_H265)
					{
						u8VideoEncType = VT_H265_PLUS;
					}
					else
					{
					   u8VideoEncType = VT_H264;
					}
				}
			}

			cltmpVal2.AddMember("VideoEncType", u8VideoEncType, cltmpAltor);
			cltmpVal2.AddMember("UsedEncType", u8UseEncType, cltmpAltor);

			hl::json::Value cltmpVal3(hl::json::kArrayType);
			RS_S32 s32ResolutionNum = SensorConfig::Instance()->checkSensorCfg(i)->availableResSize[2];
			RS_U8 u8FrameRate = 0;
			RS_S32 s32CurrIndex = 0;

			u8FrameRate = pstMobileStream[i].Fps;
			
			for(RS_S32 j = 0; j < s32ResolutionNum; j++)
			{
				Size_t stSize;
				
				Resolution_E enResolution = (Resolution_E)SensorConfig::Instance()->checkSensorCfg(i)->availableResIndex[2][j];
				GetImageSize(enResolution, &stSize);
				
				if(enResolution == RES_D1 && pstCameraParam->FlickerCtrl == 1)
				{
					stSize.h = 480; 
				}

				RS_U8 u8MaxFps = 0;
				RS_S32 s32Format = 0;
				
				if(pstCameraParam->FlickerCtrl == 1 || \
					((pstCameraParam->FlickerCtrl == 2 || pstCameraParam->FlickerCtrl == 4) && \
						(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL  || pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI)))
				{
					s32Format = 1;
				}
				else
				{
					s32Format = 0;
				}

				u8MaxFps = MainThread::Instance()->GetStreamMaxFps(MENC_TYPE_MOBILESTREAM, s32Format, enResolution, 0);

				if(enResolution == pstMobileStream[i].Resolution)
				{
					u8FrameRate = (u8FrameRate > u8MaxFps) ? u8MaxFps : u8FrameRate;
					s32CurrIndex = j;
				}

				RS_U32 u32BitrateRange = 0;
				
				for(RS_S32 k = 0; k < 20; k++)
				{
					SET_BIT_UNINT(&u32BitrateRange, k);
				}

				hl::json::Value cltmpVal4(hl::json::kObjectType);
				cltmpVal4.AddMember("FrameRateMin", SensorConfig::Instance()->checkSensorCfg(i)->minFpsByRes[enResolution], cltmpAltor);
				cltmpVal4.AddMember("FrameRateMax", u8MaxFps, cltmpAltor);
				cltmpVal4.AddMember("ResolutionWidth", stSize.w, cltmpAltor);
				cltmpVal4.AddMember("ResolutionHight", stSize.h, cltmpAltor);
				cltmpVal4.AddMember("BitrateRange", u32BitrateRange, cltmpAltor);
				cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
			}

			cltmpVal2.AddMember("ResolutionIndex", s32CurrIndex, cltmpAltor);
			cltmpVal2.AddMember("FrameRate", u8FrameRate, cltmpAltor);
			cltmpVal2.AddMember("Range", cltmpVal3, cltmpAltor);

			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}

		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void GetAlarmStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		DEBUG("OK");
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::MainStreamParam_t* pstAlarmStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_ALARM);
		const IpcSysJsonPara::MainStreamParam_t* pstAlarmStream = NULL;
		GetStructPtrM(pstAlarmStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_ALARM);
		//const IpcSysJsonPara::CameraParam_t *pstCameraParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCameraParam = NULL;
		GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			cltmpVal2.AddMember("ChnSwitch", 1, cltmpAltor);
			cltmpVal2.AddMember("AudioSwitch", pstAlarmStream[i].AudioSwitch, cltmpAltor);
			cltmpVal2.AddMember("IFrameInterval", pstAlarmStream[i].IFrameInterval, cltmpAltor);
			cltmpVal2.AddMember("BitRateMode", pstAlarmStream[i].BitrateMode, cltmpAltor);
			cltmpVal2.AddMember("Bitrate", pstAlarmStream[i].Bitrate, cltmpAltor);
			cltmpVal2.AddMember("CustomBitrate", pstAlarmStream[i].CustomBitrate, cltmpAltor);
			cltmpVal2.AddMember("BitrateType", pstAlarmStream[i].BitrateType, cltmpAltor);
			cltmpVal2.AddMember("VideoQuality", pstAlarmStream[i].VideoQuality, cltmpAltor);
			cltmpVal2.AddMember("ProfileLevel", pstAlarmStream[i].ProfileLevel, cltmpAltor);
			
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_MAVERIK)
			{
				cltmpVal2.AddMember("HaveAudio", 0, cltmpAltor);
			}
			else
			{
				cltmpVal2.AddMember("HaveAudio", pIpcJParmManage().getFuncSwitch()->AudioShowFlag, cltmpAltor);
			}
			
			cltmpVal2.AddMember("UseJPEG", pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable, cltmpAltor);

			RS_U8 u8UseEncType = IPC_Reserve_e;
			RS_U8 u8VideoEncType = pstAlarmStream[i].VideoType;
						
		#ifdef _SUPPORT_CUSTOM_CONFIG_
			u8UseEncType = pIpcJParmManage().getFuncSwitch()->Func_Shield_H265 ? IPC_RS_H264_e : IPC_Reserve_e;
		#else
			u8UseEncType = IPC_Reserve_e;
		#endif
			
			if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
			{
				u8UseEncType = IPC_RS_H264_H265_plus_e;
				
				if(pstAlarmStream[i].UseVideoTypePlus == 1)
				{
					if(pstAlarmStream[i].VideoType == VT_H264)
					{
						u8VideoEncType = VT_H264_PLUS;
					}
					else if(pstAlarmStream[i].VideoType == VT_H265)
					{
						u8VideoEncType = VT_H265_PLUS;
					}
					else
					{
					   u8VideoEncType = VT_H264;
					}
				}
			}

			cltmpVal2.AddMember("VideoEncType", u8VideoEncType, cltmpAltor);
			cltmpVal2.AddMember("UsedEncType", u8UseEncType, cltmpAltor);

			hl::json::Value cltmpVal3(hl::json::kArrayType);
			RS_S32 s32ResolutionNum = SensorConfig::Instance()->checkSensorCfg(i)->availableResSize[0];
			RS_U8 u8FrameRate = 0;
			RS_S32 s32CurrIndex = 0;

			u8FrameRate = pstAlarmStream[i].Fps;
			
			for(RS_S32 j = 0; j < s32ResolutionNum; j++)
			{
				Size_t stSize;
				Resolution_E enResolution = (Resolution_E)SensorConfig::Instance()->checkSensorCfg(i)->availableResIndex[0][j];
				GetImageSize(enResolution, &stSize);

				RS_U8 u8MaxFps = 0;
				RS_S32 s32Format = 0;
				
				if(pstCameraParam->FlickerCtrl == 1 || \
					((pstCameraParam->FlickerCtrl == 2 || pstCameraParam->FlickerCtrl == 4) && \
						(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL  || pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI)))
				{
					s32Format = 1;
				}
				else
				{
					s32Format = 0;
				}

				u8MaxFps = MainThread::Instance()->GetStreamMaxFps(MENC_TYPE_BIGSTREAM, s32Format, enResolution, 0);

				if(enResolution == pstAlarmStream[i].Resolution)
				{
					u8FrameRate = (u8FrameRate > u8MaxFps) ? u8MaxFps : u8FrameRate;
					s32CurrIndex = j;
				}

				RS_S32 s32Maxbitrate = 26;
				RS_U32 u32BitrateRange = 0;
				
				if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_SWANN && \
					(pIpcJParmManage().getFuncSwitch()->FishEyeEnable || pIpcJParmManage().getFuncSwitch()->IPC4KEnable))
				{
					s32Maxbitrate = 30;
				}
				else
				{
					SET_BIT_UNINT(&u32BitrateRange, 28);
				}

				for(RS_S32 k = 9; k < s32Maxbitrate; k++)
				{

					SET_BIT_UNINT(&u32BitrateRange, k);
				}

				hl::json::Value cltmpVal4(hl::json::kObjectType);
				cltmpVal4.AddMember("FrameRateMin", SensorConfig::Instance()->checkSensorCfg(i)->minFpsByRes[enResolution], cltmpAltor);
				cltmpVal4.AddMember("FrameRateMax", u8MaxFps, cltmpAltor);
				cltmpVal4.AddMember("ResolutionWidth", stSize.w, cltmpAltor);
				cltmpVal4.AddMember("ResolutionHight", stSize.h, cltmpAltor);
				cltmpVal4.AddMember("BitrateRange", u32BitrateRange, cltmpAltor);
				cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
			}

			cltmpVal2.AddMember("ResolutionIndex", s32CurrIndex, cltmpAltor);
			cltmpVal2.AddMember("FrameRate", u8FrameRate, cltmpAltor);
			cltmpVal2.AddMember("Range", cltmpVal3, cltmpAltor);

			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}

		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	#ifdef _SUPPORT_STREAM_FOURTH_
	static void GetFourthStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		DEBUG("OK");
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::MainStreamParam_t* pstMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
		const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
		GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);	
		//const IpcSysJsonPara::MobileStreamParam_t* pstFourthStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
		const IpcSysJsonPara::MobileStreamParam_t* pstFourthStream = NULL;
		GetStructPtrM(pstFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);	
		//const IpcSysJsonPara::CameraParam_t *pstCameraParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCameraParam = NULL;
		GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			cltmpVal2.AddMember("ChnSwitch", pstFourthStream[i].VideoSwtich, cltmpAltor);
			cltmpVal2.AddMember("AudioSwitch", pstFourthStream[i].AudioSwitch, cltmpAltor);
			cltmpVal2.AddMember("IFrameInterval", pstFourthStream[i].IFrameInterval, cltmpAltor);
			cltmpVal2.AddMember("BitRateMode", pstFourthStream[i].BitrateMode, cltmpAltor);
			cltmpVal2.AddMember("Bitrate", pstFourthStream[i].Bitrate, cltmpAltor);
			cltmpVal2.AddMember("CustomBitrate", pstFourthStream[i].CustomBitrate, cltmpAltor);
			cltmpVal2.AddMember("BitrateType", pstFourthStream[i].BitrateType, cltmpAltor);
			cltmpVal2.AddMember("VideoQuality", pstFourthStream[i].VideoQuality, cltmpAltor);
			cltmpVal2.AddMember("ProfileLevel", pstFourthStream[i].ProfileLevel, cltmpAltor);
			
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_MAVERIK)
			{
				cltmpVal2.AddMember("HaveAudio", 0, cltmpAltor);
			}
			else
			{
				cltmpVal2.AddMember("HaveAudio", pIpcJParmManage().getFuncSwitch()->AudioShowFlag, cltmpAltor);
			}

			cltmpVal2.AddMember("UseJPEG", pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable, cltmpAltor);

			RS_U8 u8UseEncType = IPC_Reserve_e;
			RS_U8 u8VideoEncType = pstFourthStream[i].VideoType;
			
		#ifdef _SUPPORT_CUSTOM_CONFIG_
			u8UseEncType = pIpcJParmManage().getFuncSwitch()->Func_Shield_H265 ? IPC_RS_H264_e : IPC_Reserve_e;
		#else
			u8UseEncType = IPC_Reserve_e;
		#endif
			
			if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
			{
				u8UseEncType = IPC_RS_H264_H265_plus_e;
				
				if(pstFourthStream[i].UseVideoTypePlus == 1)
				{
					if(pstFourthStream[i].VideoType == VT_H264)
					{
						u8VideoEncType = VT_H264_PLUS;
					}
					else if(pstFourthStream[i].VideoType == VT_H265)
					{
						u8VideoEncType = VT_H265_PLUS;
					}
					else
					{
					   u8VideoEncType = VT_H264;
					}
				}
			}

			cltmpVal2.AddMember("VideoEncType", u8VideoEncType, cltmpAltor);
			cltmpVal2.AddMember("UsedEncType", u8UseEncType, cltmpAltor);

			hl::json::Value cltmpVal3(hl::json::kArrayType);
			RS_S32 s32ResolutionNum = SensorConfig::Instance()->checkSensorCfg(i)->availableResSize[2];
			RS_U8 u8FrameRate = 0;
			RS_S32 s32CurrIndex = 0;

			u8FrameRate = pstFourthStream[i].Fps;

			for(RS_S32 j = 0; j < s32ResolutionNum; j++)
			{
				Size_t stSize;
				
				Resolution_E enResolution = (Resolution_E)SensorConfig::Instance()->checkSensorCfg(i)->availableResIndex[2][j];
				GetImageSize(enResolution, &stSize);
				
				if(enResolution == RES_D1 && pstCameraParam->FlickerCtrl == 1)
				{
					stSize.h = 480; 
				}

				RS_U8 u8MaxFps = 0;
				RS_S32 s32Format = 0;
				
				if(pstCameraParam->FlickerCtrl == 1 || \
					((pstCameraParam->FlickerCtrl == 2 || pstCameraParam->FlickerCtrl == 4) && \
						(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL  || pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI)))
				{
					s32Format = 1;
				}
				else
				{
					s32Format = 0;
				}

				u8MaxFps = MainThread::Instance()->GetStreamMaxFps(MENC_TYPE_FOURTHSTREAM, s32Format, enResolution);

				if(enResolution == pstFourthStream[i].Resolution)
				{
					u8FrameRate = (u8FrameRate > u8MaxFps) ? u8MaxFps : u8FrameRate;
					s32CurrIndex = j;
				}

				RS_U32 u32BitrateRange = 0;
				
				for(RS_S32 k = 0; k < 20; k++)
				{
					SET_BIT_UNINT(&u32BitrateRange, k);
				}

				hl::json::Value cltmpVal4(hl::json::kObjectType);
				cltmpVal4.AddMember("FrameRateMin", SensorConfig::Instance()->checkSensorCfg(i)->minFpsByRes[enResolution], cltmpAltor);
				cltmpVal4.AddMember("FrameRateMax", u8MaxFps, cltmpAltor);
				cltmpVal4.AddMember("ResolutionWidth", stSize.w, cltmpAltor);
				cltmpVal4.AddMember("ResolutionHight", stSize.h, cltmpAltor);
				cltmpVal4.AddMember("BitrateRange", u32BitrateRange, cltmpAltor);
				cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
			}

			cltmpVal2.AddMember("ResolutionIndex", s32CurrIndex, cltmpAltor);
			cltmpVal2.AddMember("FrameRate", u8FrameRate, cltmpAltor);
			cltmpVal2.AddMember("Range", cltmpVal3, cltmpAltor);

			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}

		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	#endif

	void NormalJason::getStreamInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		std::string StreamType;
		BOOST_AUTO(itr1, in.FindMember("StreamType"));
		
		if(itr1 != in.MemberEnd() && itr1->value.IsString())
		{
			StreamType = itr1->value.GetString();
		}

		if(in.HasMember("StreamType") && !StreamType.empty())
		{
			if("MainStream" == StreamType)
			{
				GetMainStreamInfo(p, in, s);
			}
			else if("SubStream" == StreamType)
			{
				GetSubStreamInfo(p, in, s);
			}
			else if("MobileStream" == StreamType)
			{
				GetMobileStreamInfo(p, in, s);
			}
			else if("AlarmStream" == StreamType)
			{
				GetAlarmStreamInfo(p, in, s);
			}
		#ifdef _SUPPORT_STREAM_FOURTH_
			else if("FourthStream" == StreamType)
			{
				GetFourthStreamInfo(p, in, s);
			}
		#endif
			else
			{
				goto FAILED;
			}
		}
		else
		{
			goto FAILED;
		}

		return;

	FAILED:
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void SetMainStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

		IpcSysJsonPara::MainStreamParam_t stMainStreamParam[MAX_CHN_NUM], stMainStreamParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
		rs_memcpy_s(stMainStreamParamBp, sizeof(IpcSysJsonPara::MainStreamParam_t)*MAX_CHN_NUM, stMainStreamParam, sizeof(IpcSysJsonPara::MainStreamParam_t)*MAX_CHN_NUM);

		IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);

		IpcSysJsonPara::VolumeParam_t stVolumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

		if(data.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(data["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size() && i < MAX_CHN_NUM; ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if(cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
				
				if(cltmpVal1.HasMember("AudioSwitch") && cltmpVal1["AudioSwitch"].IsInt())
				{
					stMainStreamParam[itmpChn].AudioSwitch = cltmpVal1["AudioSwitch"].GetInt();
				}
				
				if(cltmpVal1.HasMember("FrameRate") && cltmpVal1["FrameRate"].IsInt())
				{
					stMainStreamParam[itmpChn].Fps = cltmpVal1["FrameRate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("IFrameInterval") && cltmpVal1["IFrameInterval"].IsInt())
				{
					stMainStreamParam[itmpChn].IFrameInterval = cltmpVal1["IFrameInterval"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitRateMode") && cltmpVal1["BitRateMode"].IsInt())
				{
					stMainStreamParam[itmpChn].BitrateMode = cltmpVal1["BitRateMode"].GetInt();
				}
				
				if(cltmpVal1.HasMember("Bitrate") && cltmpVal1["Bitrate"].IsInt())
				{
					stMainStreamParam[itmpChn].Bitrate = cltmpVal1["Bitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("CustomBitrate") && cltmpVal1["CustomBitrate"].IsInt())
				{
					stMainStreamParam[itmpChn].CustomBitrate = cltmpVal1["CustomBitrate"].GetInt();
				}
				if(cltmpVal1.HasMember("BitrateType") && cltmpVal1["BitrateType"].IsInt())
				{
					stMainStreamParam[itmpChn].BitrateType = cltmpVal1["BitrateType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoQuality") && cltmpVal1["VideoQuality"].IsInt())
				{
					stMainStreamParam[itmpChn].VideoQuality = cltmpVal1["VideoQuality"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoEncType") && cltmpVal1["VideoEncType"].IsInt())
				{
					stMainStreamParam[itmpChn].VideoType = cltmpVal1["VideoEncType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("ProfileLevel") && cltmpVal1["ProfileLevel"].IsInt())
				{
					stMainStreamParam[itmpChn].ProfileLevel = cltmpVal1["ProfileLevel"].GetInt();
				}

				RS_S32 s32ResolutionIndex = 0;
				
				if(cltmpVal1.HasMember("ResolutionIndex") && cltmpVal1["ResolutionIndex"].IsInt())
				{
					s32ResolutionIndex = cltmpVal1["ResolutionIndex"].GetInt();
				}

				if(s32ResolutionIndex >= SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResSize[0])
				{
					s32ResolutionIndex = 2; 
				}

				stMainStreamParam[itmpChn].Resolution = SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResIndex[0][s32ResolutionIndex];

				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
					if(stMainStreamParam[itmpChn].VideoType ==VT_H264_PLUS || stMainStreamParam[itmpChn].VideoType == VT_H265_PLUS)
					{
					#if defined(_SDK_SC338Q_64M_) && defined(_SUPPORT_INT_V3_)
                        if(CIntelligent::Instance()->CheckAiSwitchValue(itmpChn) > 0)
						{
							return;
						}
                    #endif

                    	if(stMainStreamParam[itmpChn].VideoType ==VT_H264_PLUS)
						{
							stMainStreamParam[itmpChn].VideoType   = VT_H264;
							stMainStreamParam[itmpChn].UseVideoTypePlus=1;
						}
						else if(stMainStreamParam[itmpChn].VideoType==VT_H265_PLUS)
						{
							stMainStreamParam[itmpChn].VideoType   = VT_H265;
							stMainStreamParam[itmpChn].UseVideoTypePlus=1;
						}
						else
						{
							stMainStreamParam[itmpChn].UseVideoTypePlus=1;
						}
					}
					else
					{
						stMainStreamParam[itmpChn].UseVideoTypePlus=0;
					}
				}

				if (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_INFIOVA && stMainStreamParam[itmpChn].Fps > 20)
				{
					for(RS_S32 j = 0; j < 8; j++)
					{
						stMainStreamParam[itmpChn].RoiParam[j].ROIBgFrameRate = 20;
					}
				}

				NetInterface::Instance()->GetParamAdapter()->m_pRsPrivate->HandleAreaParamChanged(stMainStreamParam[itmpChn].Resolution);

				stAlarmStream[itmpChn].Resolution = stMainStreamParam[itmpChn].Resolution;
				stAlarmStream[itmpChn].VideoType = stMainStreamParam[itmpChn].VideoType;
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream, false);

				if(itmpChn == MAX_CHN_NUM - 1)
				{
					//const IpcSysJsonPara::SubStreamParam_t* pSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
					const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
					GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
					//const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
					const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;
					GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
				#ifdef _SUPPORT_STREAM_FOURTH_
					//const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
					const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = NULL;
					GetStructPtrM(pFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
				#endif
				
					if(stMainStreamParam[itmpChn].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
					{
						stVolumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
					}

					
					if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_VIPAKS)
					{
					#ifdef _SUPPORT_STREAM_FOURTH_
						if(stMainStreamParam[itmpChn].AudioSwitch == 0 && pSubStream->AudioSwitch == 0 && \
							pMobileStream->AudioSwitch == 0 && pFourthStream->AudioSwitch == 0 && stVolumeParam.AudioSwitch == 1)
					#else
						if(stMainStreamParam[itmpChn].AudioSwitch == 0 && pSubStream->AudioSwitch == 0 && \
							pMobileStream->AudioSwitch == 0 && stVolumeParam.AudioSwitch == 1)
					#endif
						{
							stVolumeParam.AudioSwitch = 0;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
						}
					}
				
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam, true);
					MainThread::Instance()->m_bCloseDualTalk = RS_TRUE;
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParamBp, stMainStreamParam);
					MainThread::Instance()->m_bCloseDualTalk = RS_FALSE;
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam, false);
				}
			}
		}
		else
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setStreamInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void SetSubStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

		IpcSysJsonPara::SubStreamParam_t stSubStreamParam[MAX_CHN_NUM], stSubStreamParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
		rs_memcpy_s(stSubStreamParamBp, sizeof(IpcSysJsonPara::SubStreamParam_t)*MAX_CHN_NUM, stSubStreamParam, sizeof(IpcSysJsonPara::SubStreamParam_t)*MAX_CHN_NUM);

		IpcSysJsonPara::VolumeParam_t stVolumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

		//const IpcSysJsonPara::CameraParam_t *pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
		GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		if(data.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(data["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size() && i < MAX_CHN_NUM; ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if(cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
			
				if(cltmpVal1.HasMember("AudioSwitch") && cltmpVal1["AudioSwitch"].IsInt())
				{
					stSubStreamParam[itmpChn].AudioSwitch = cltmpVal1["AudioSwitch"].GetInt();
				}
				
				if(cltmpVal1.HasMember("FrameRate") && cltmpVal1["FrameRate"].IsInt())
				{
					stSubStreamParam[itmpChn].Fps = cltmpVal1["FrameRate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("IFrameInterval") && cltmpVal1["IFrameInterval"].IsInt())
				{
					stSubStreamParam[itmpChn].IFrameInterval = cltmpVal1["IFrameInterval"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitRateMode") && cltmpVal1["BitRateMode"].IsInt())
				{
					stSubStreamParam[itmpChn].BitrateMode = cltmpVal1["BitRateMode"].GetInt();
				}
				
				if(cltmpVal1.HasMember("Bitrate") && cltmpVal1["Bitrate"].IsInt())
				{
					stSubStreamParam[itmpChn].Bitrate = cltmpVal1["Bitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("CustomBitrate") && cltmpVal1["CustomBitrate"].IsInt())
				{
					stSubStreamParam[itmpChn].CustomBitrate = cltmpVal1["CustomBitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitrateType") && cltmpVal1["BitrateType"].IsInt())
				{
					stSubStreamParam[itmpChn].BitrateType = cltmpVal1["BitrateType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoQuality") && cltmpVal1["VideoQuality"].IsInt())
				{
					stSubStreamParam[itmpChn].VideoQuality = cltmpVal1["VideoQuality"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoEncType") && cltmpVal1["VideoEncType"].IsInt())
				{
					stSubStreamParam[itmpChn].VideoType = cltmpVal1["VideoEncType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("ProfileLevel") && cltmpVal1["ProfileLevel"].IsInt())
				{
					stSubStreamParam[itmpChn].ProfileLevel = cltmpVal1["ProfileLevel"].GetInt();
				}

				RS_S32 s32ResolutionIndex = 0;
				
				if(cltmpVal1.HasMember("ResolutionIndex") && cltmpVal1["ResolutionIndex"].IsInt())
				{
					s32ResolutionIndex = cltmpVal1["ResolutionIndex"].GetInt();
				}

				if(s32ResolutionIndex >= SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResSize[1])
				{
					s32ResolutionIndex = 2; 
				}

				stSubStreamParam[itmpChn].Resolution = SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResIndex[1][s32ResolutionIndex];

				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
					if(stSubStreamParam[itmpChn].VideoType ==VT_H264_PLUS || stSubStreamParam[itmpChn].VideoType == VT_H265_PLUS)
					{
					#if defined(_SDK_SC338Q_64M_) && defined(_SUPPORT_INT_V3_)
                        if(CIntelligent::Instance()->CheckAiSwitchValue(itmpChn) > 0)
                        {
                            return;
                        }
                    #endif

						if(stSubStreamParam[itmpChn].VideoType ==VT_H264_PLUS)
						{
							stSubStreamParam[itmpChn].VideoType   = VT_H264;
							stSubStreamParam[itmpChn].UseVideoTypePlus=1;
						}
						else if(stSubStreamParam[itmpChn].VideoType==VT_H265_PLUS)
						{
							stSubStreamParam[itmpChn].VideoType   = VT_H265;
							stSubStreamParam[itmpChn].UseVideoTypePlus=1;
						}
						else
						{
							stSubStreamParam[itmpChn].UseVideoTypePlus=1;
						}
					}
					else
					{
						stSubStreamParam[itmpChn].UseVideoTypePlus=0;
					}
				}

				if(stSubStreamParam[itmpChn].Fps > SensorConfig::Instance()->checkSensorCfg(itmpChn)->maxFpsByRes[pstCamera->FlickerCtrl][stSubStreamParam[itmpChn].Resolution])
				{
					stSubStreamParam[itmpChn].Fps = SensorConfig::Instance()->checkSensorCfg(itmpChn)->maxFpsByRes[pstCamera->FlickerCtrl][stSubStreamParam[itmpChn].Resolution];
				}

				if (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_INFIOVA && stSubStreamParam[itmpChn].Fps > 20)
				{
					for(RS_S32 j = 0; j < 8; j++)
					{
						stSubStreamParam[itmpChn].RoiParam[j].ROIBgFrameRate = 20;
					}
				}

				if(itmpChn == MAX_CHN_NUM - 1)
				{
					//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
					const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
					GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);		
					//const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
					const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;
					GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
				#ifdef _SUPPORT_STREAM_FOURTH_
					//const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
					const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = NULL;
					GetStructPtrM(pFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
				#endif
				
					if(stSubStreamParam[itmpChn].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
					{
						stVolumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
					}

					
					if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_VIPAKS)
					{
					#ifdef _SUPPORT_STREAM_FOURTH_
						if(stSubStreamParam[itmpChn].AudioSwitch == 0 && pMainStream->AudioSwitch == 0 && \
							pMobileStream->AudioSwitch == 0 && pFourthStream->AudioSwitch == 0 && stVolumeParam.AudioSwitch == 1)
					#else
						if(stSubStreamParam[itmpChn].AudioSwitch == 0 && pMainStream->AudioSwitch == 0 && \
							pMobileStream->AudioSwitch == 0 && stVolumeParam.AudioSwitch == 1)
					#endif
						{
							stVolumeParam.AudioSwitch = 0;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
						}
					}

					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam, true);
					MainThread::Instance()->m_bCloseDualTalk = RS_TRUE;
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParamBp, stSubStreamParam);
					MainThread::Instance()->m_bCloseDualTalk = RS_FALSE;
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam, false);
				}
			}
		}
		else
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setStreamInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void SetMobileStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

		IpcSysJsonPara::MobileStreamParam_t stMobileStreamParam[MAX_CHN_NUM], stMobileStreamParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam);
		rs_memcpy_s(stMobileStreamParamBp, sizeof(IpcSysJsonPara::MobileStreamParam_t)*MAX_CHN_NUM, stMobileStreamParam, sizeof(IpcSysJsonPara::MobileStreamParam_t)*MAX_CHN_NUM);

		IpcSysJsonPara::VolumeParam_t stVolumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

		if(data.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(data["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size() && i < MAX_CHN_NUM; ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if(cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
				
				if(cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt())
				{
					stMobileStreamParam[itmpChn].VideoSwtich = cltmpVal1["ChnSwitch"].GetInt();
				}
				
				if(cltmpVal1.HasMember("AudioSwitch") && cltmpVal1["AudioSwitch"].IsInt())
				{
					stMobileStreamParam[itmpChn].AudioSwitch = cltmpVal1["AudioSwitch"].GetInt();
				}
				
				if(cltmpVal1.HasMember("FrameRate") && cltmpVal1["FrameRate"].IsInt())
				{
					stMobileStreamParam[itmpChn].Fps = cltmpVal1["FrameRate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("IFrameInterval") && cltmpVal1["IFrameInterval"].IsInt())
				{
					stMobileStreamParam[itmpChn].IFrameInterval = cltmpVal1["IFrameInterval"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitRateMode") && cltmpVal1["BitRateMode"].IsInt())
				{
					stMobileStreamParam[itmpChn].BitrateMode = cltmpVal1["BitRateMode"].GetInt();
				}
				
				if(cltmpVal1.HasMember("Bitrate") && cltmpVal1["Bitrate"].IsInt())
				{
					stMobileStreamParam[itmpChn].Bitrate = cltmpVal1["Bitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("CustomBitrate") && cltmpVal1["CustomBitrate"].IsInt())
				{
					stMobileStreamParam[itmpChn].CustomBitrate = cltmpVal1["CustomBitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitrateType") && cltmpVal1["BitrateType"].IsInt())
				{
					stMobileStreamParam[itmpChn].BitrateType = cltmpVal1["BitrateType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoQuality") && cltmpVal1["VideoQuality"].IsInt())
				{
					stMobileStreamParam[itmpChn].VideoQuality = cltmpVal1["VideoQuality"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoEncType") && cltmpVal1["VideoEncType"].IsInt())
				{
					stMobileStreamParam[itmpChn].VideoType = cltmpVal1["VideoEncType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("ProfileLevel") && cltmpVal1["ProfileLevel"].IsInt())
				{
					stMobileStreamParam[itmpChn].ProfileLevel = cltmpVal1["ProfileLevel"].GetInt();
				}

				RS_S32 s32ResolutionIndex = 0;
				
				if(cltmpVal1.HasMember("ResolutionIndex") && cltmpVal1["ResolutionIndex"].IsInt())
				{
					s32ResolutionIndex = cltmpVal1["ResolutionIndex"].GetInt();
				}

				if(s32ResolutionIndex >= SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResSize[2])
				{
					s32ResolutionIndex = 2; 
				}

				stMobileStreamParam[itmpChn].Resolution = SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResIndex[2][s32ResolutionIndex];

				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
					if(stMobileStreamParam[itmpChn].VideoType ==VT_H264_PLUS || stMobileStreamParam[itmpChn].VideoType == VT_H265_PLUS)
					{
					#if defined(_SDK_SC338Q_64M_) && defined(_SUPPORT_INT_V3_)
                        if(CIntelligent::Instance()->CheckAiSwitchValue(itmpChn) > 0)
                        {
                            return;
                        }
                    #endif

						if(stMobileStreamParam[itmpChn].VideoType ==VT_H264_PLUS)
						{
							stMobileStreamParam[itmpChn].VideoType	 = VT_H264;
							stMobileStreamParam[itmpChn].UseVideoTypePlus=1;
						}
						else if(stMobileStreamParam[itmpChn].VideoType==VT_H265_PLUS)
						{
							stMobileStreamParam[itmpChn].VideoType	 = VT_H265;
							stMobileStreamParam[itmpChn].UseVideoTypePlus=1;
						}
						else
						{
							stMobileStreamParam[itmpChn].UseVideoTypePlus=1;
						}
					}
					else
					{
						stMobileStreamParam[itmpChn].UseVideoTypePlus=0;
					}
				}

				if (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_INFIOVA && stMobileStreamParam[itmpChn].Fps > 20)
				{
					for(RS_S32 j = 0; j < 8; j++)
					{
						stMobileStreamParam[itmpChn].RoiParam[j].ROIBgFrameRate = 20;
					}
				}

				if(itmpChn == MAX_CHN_NUM - 1)
				{
					//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
					//const IpcSysJsonPara::SubStreamParam_t* pSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
					const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
					GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);									
					const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
					GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
				#ifdef _SUPPORT_STREAM_FOURTH_
					//const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
					const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = NULL;
					GetStructPtrM(pFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
				#endif
					
					if(stMobileStreamParam[itmpChn].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
					{
						stVolumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
					}

					
					if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_VIPAKS)
					{
					#ifdef _SUPPORT_STREAM_FOURTH_
						if(stMobileStreamParam[itmpChn].AudioSwitch == 0 && pMainStream->AudioSwitch == 0 && \
							pSubStream->AudioSwitch == 0 && pFourthStream->AudioSwitch == 0 && stVolumeParam.AudioSwitch == 1)
					#else
						if(stMobileStreamParam[itmpChn].AudioSwitch == 0 && pMainStream->AudioSwitch == 0 && \
							pSubStream->AudioSwitch == 0 && stVolumeParam.AudioSwitch == 1)
					#endif
						{
							stVolumeParam.AudioSwitch = 0;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
						}
					}

					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam, true);
					MainThread::Instance()->m_bCloseDualTalk = RS_TRUE;
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParamBp, stMobileStreamParam);
					MainThread::Instance()->m_bCloseDualTalk = RS_FALSE;
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam, false);
				}
			}
		}
		else
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setStreamInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	static void SetAlarmStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

		IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM], stAlarmStreamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);
		rs_memcpy_s(stAlarmStreamBp, sizeof(IpcSysJsonPara::MainStreamParam_t)*MAX_CHN_NUM, stAlarmStream, sizeof(IpcSysJsonPara::MainStreamParam_t)*MAX_CHN_NUM);

		IpcSysJsonPara::VolumeParam_t stVolumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

		if(data.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(data["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size() && i < MAX_CHN_NUM; ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if(cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
				
				if(cltmpVal1.HasMember("AudioSwitch") && cltmpVal1["AudioSwitch"].IsInt())
				{
					stAlarmStream[itmpChn].AudioSwitch = cltmpVal1["AudioSwitch"].GetInt();
				}
				
				if(cltmpVal1.HasMember("FrameRate") && cltmpVal1["FrameRate"].IsInt())
				{
					stAlarmStream[itmpChn].Fps = cltmpVal1["FrameRate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("IFrameInterval") && cltmpVal1["IFrameInterval"].IsInt())
				{
					stAlarmStream[itmpChn].IFrameInterval = cltmpVal1["IFrameInterval"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitRateMode") && cltmpVal1["BitRateMode"].IsInt())
				{
					stAlarmStream[itmpChn].BitrateMode = cltmpVal1["BitRateMode"].GetInt();
				}
				
				if(cltmpVal1.HasMember("Bitrate") && cltmpVal1["Bitrate"].IsInt())
				{
					stAlarmStream[itmpChn].Bitrate = cltmpVal1["Bitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("CustomBitrate") && cltmpVal1["CustomBitrate"].IsInt())
				{
					stAlarmStream[itmpChn].CustomBitrate = cltmpVal1["CustomBitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitrateType") && cltmpVal1["BitrateType"].IsInt())
				{
					stAlarmStream[itmpChn].BitrateType = cltmpVal1["BitrateType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoQuality") && cltmpVal1["VideoQuality"].IsInt())
				{
					stAlarmStream[itmpChn].VideoQuality = cltmpVal1["VideoQuality"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoEncType") && cltmpVal1["VideoEncType"].IsInt())
				{
					stAlarmStream[itmpChn].VideoType = cltmpVal1["VideoEncType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("ProfileLevel") && cltmpVal1["ProfileLevel"].IsInt())
				{
					stAlarmStream[itmpChn].ProfileLevel = cltmpVal1["ProfileLevel"].GetInt();
				}

				RS_S32 s32ResolutionIndex = 0;
				
				if(cltmpVal1.HasMember("ResolutionIndex") && cltmpVal1["ResolutionIndex"].IsInt())
				{
					s32ResolutionIndex = cltmpVal1["ResolutionIndex"].GetInt();
				}

				if(s32ResolutionIndex >= SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResSize[0])
				{
					s32ResolutionIndex = 2; 
				}

				stAlarmStream[itmpChn].Resolution = SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResIndex[0][s32ResolutionIndex];

				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
					if(stAlarmStream[itmpChn].VideoType ==VT_H264_PLUS || stAlarmStream[itmpChn].VideoType == VT_H265_PLUS)
					{
						if(stAlarmStream[itmpChn].VideoType ==VT_H264_PLUS)
						{
							stAlarmStream[itmpChn].VideoType   = VT_H264;
							stAlarmStream[itmpChn].UseVideoTypePlus=1;
						}
						else if(stAlarmStream[itmpChn].VideoType==VT_H265_PLUS)
						{
							stAlarmStream[itmpChn].VideoType   = VT_H265;
							stAlarmStream[itmpChn].UseVideoTypePlus=1;
						}
						else
						{
							stAlarmStream[itmpChn].UseVideoTypePlus=1;
						}
					}
					else
					{
						stAlarmStream[itmpChn].UseVideoTypePlus=0;
					}
				}

				NetInterface::Instance()->GetParamAdapter()->m_pRsPrivate->HandleAreaParamChanged(stAlarmStream[itmpChn].Resolution);

				if(itmpChn == MAX_CHN_NUM - 1)
				{
					//const IpcSysJsonPara::SubStreamParam_t* pSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
					const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
					GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
					//const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
					const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;
					GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);

					if(stAlarmStream[itmpChn].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
					{
						stVolumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
					}

					
					if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_VIPAKS)
					{
						if(stAlarmStream[itmpChn].AudioSwitch == 0 && pSubStream->AudioSwitch == 0 && \
							pMobileStream->AudioSwitch == 0 && stVolumeParam.AudioSwitch == 1)
						{
							stVolumeParam.AudioSwitch = 0;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
						}
					}

					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream, true);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream, false);
				}
			}
		}
		else
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setStreamInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	#ifdef _SUPPORT_STREAM_FOURTH_
	static void SetFourthStreamInfo(boost::shared_ptr<void> p, const hl::json::Value& data, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

		IpcSysJsonPara::MobileStreamParam_t stFourthStreamParam[MAX_CHN_NUM], stFourthStreamParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, stFourthStreamParam);
		rs_memcpy_s(stFourthStreamParamBp, sizeof(MobileStreamParam_t)*MAX_CHN_NUM, stFourthStreamParam, sizeof(MobileStreamParam_t)*MAX_CHN_NUM);

		IpcSysJsonPara::VolumeParam_t stVolumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

		if(data.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(data["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size() && i < MAX_CHN_NUM; ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if(cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
				
				if(cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt())
				{
					stFourthStreamParam[itmpChn].VideoSwtich = cltmpVal1["ChnSwitch"].GetInt();
				}
				
				if(cltmpVal1.HasMember("AudioSwitch") && cltmpVal1["AudioSwitch"].IsInt())
				{
					stFourthStreamParam[itmpChn].AudioSwitch = cltmpVal1["AudioSwitch"].GetInt();
				}
				
				if(cltmpVal1.HasMember("FrameRate") && cltmpVal1["FrameRate"].IsInt())
				{
					stFourthStreamParam[itmpChn].Fps = cltmpVal1["FrameRate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("IFrameInterval") && cltmpVal1["IFrameInterval"].IsInt())
				{
					stFourthStreamParam[itmpChn].IFrameInterval = cltmpVal1["IFrameInterval"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitRateMode") && cltmpVal1["BitRateMode"].IsInt())
				{
					stFourthStreamParam[itmpChn].BitrateMode = cltmpVal1["BitRateMode"].GetInt();
				}
				
				if(cltmpVal1.HasMember("Bitrate") && cltmpVal1["Bitrate"].IsInt())
				{
					stFourthStreamParam[itmpChn].Bitrate = cltmpVal1["Bitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("CustomBitrate") && cltmpVal1["CustomBitrate"].IsInt())
				{
					stFourthStreamParam[itmpChn].CustomBitrate = cltmpVal1["CustomBitrate"].GetInt();
				}
				
				if(cltmpVal1.HasMember("BitrateType") && cltmpVal1["BitrateType"].IsInt())
				{
					stFourthStreamParam[itmpChn].BitrateType = cltmpVal1["BitrateType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoQuality") && cltmpVal1["VideoQuality"].IsInt())
				{
					stFourthStreamParam[itmpChn].VideoQuality = cltmpVal1["VideoQuality"].GetInt();
				}
				
				if(cltmpVal1.HasMember("VideoEncType") && cltmpVal1["VideoEncType"].IsInt())
				{
					stFourthStreamParam[itmpChn].VideoType = cltmpVal1["VideoEncType"].GetInt();
				}
				
				if(cltmpVal1.HasMember("ProfileLevel") && cltmpVal1["ProfileLevel"].IsInt())
				{
					stFourthStreamParam[itmpChn].ProfileLevel = cltmpVal1["ProfileLevel"].GetInt();
				}

				RS_S32 s32ResolutionIndex = 0;
				
				if(cltmpVal1.HasMember("ResolutionIndex") && cltmpVal1["ResolutionIndex"].IsInt())
				{
					s32ResolutionIndex = cltmpVal1["ResolutionIndex"].GetInt();
				}

				if(s32ResolutionIndex >= SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResSize[2])
				{
					s32ResolutionIndex = 2; 
				}

				stFourthStreamParam[itmpChn].Resolution = SensorConfig::Instance()->checkSensorCfg(itmpChn)->availableResIndex[2][s32ResolutionIndex];

				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
					if(stFourthStreamParam[itmpChn].VideoType ==VT_H264_PLUS || stFourthStreamParam[itmpChn].VideoType == VT_H265_PLUS)
					{
					#if defined(_SDK_SC338Q_64M_) && defined(_SUPPORT_INT_V3_)
                        if(CIntelligent::Instance()->CheckAiSwitchValue(itmpChn) > 0)
                        {
                            return;
                        }
                    #endif

						if(stFourthStreamParam[itmpChn].VideoType ==VT_H264_PLUS)
						{
							stFourthStreamParam[itmpChn].VideoType	 = VT_H264;
							stFourthStreamParam[itmpChn].UseVideoTypePlus=1;
						}
						else if(stFourthStreamParam[itmpChn].VideoType==VT_H265_PLUS)
						{
							stFourthStreamParam[itmpChn].VideoType	 = VT_H265;
							stFourthStreamParam[itmpChn].UseVideoTypePlus=1;
						}
						else
						{
							stFourthStreamParam[itmpChn].UseVideoTypePlus=1;
						}
					}
					else
					{
						stFourthStreamParam[itmpChn].UseVideoTypePlus=0;
					}
				}

				if (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_INFIOVA && stFourthStreamParam[itmpChn].Fps > 20)
				{
					for(RS_S32 j = 0; j < 8; j++)
					{
						stFourthStreamParam[itmpChn].RoiParam[j].ROIBgFrameRate = 20;
					}
				}

				if(itmpChn == MAX_CHN_NUM - 1)
				{
					//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
					//const IpcSysJsonPara::SubStreamParam_t* pSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
					//const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
					const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
					GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);									
					const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
					GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
					const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;
					GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);

					if(stFourthStreamParam[itmpChn].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
					{
						stVolumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
					}

					
					if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_VIPAKS)
					{
						if(stFourthStreamParam[itmpChn].AudioSwitch == 0 && pMainStream->AudioSwitch == 0 && \
								pSubStream->AudioSwitch == 0 && pMobileStream->AudioSwitch == 0 && stVolumeParam.AudioSwitch == 1)
						{
							stVolumeParam.AudioSwitch = 0;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
						}
					}

					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, stFourthStreamParam, true);
					MainThread::Instance()->m_bCloseDualTalk = RS_TRUE;
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_FOURTH, stFourthStreamParamBp, stFourthStreamParam);
					MainThread::Instance()->m_bCloseDualTalk = RS_FALSE;
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, stFourthStreamParam, false);
				}
			}
		}
		else
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setStreamInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	#endif

	void NormalJason::setStreamInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		DEBUG("OK");

		if(in.IsObject())
		{
			std::string StreamType;
			BOOST_AUTO(itr1, in.FindMember("StreamType"));
			
			if(itr1 != in.MemberEnd() && itr1->value.IsString())
			{
				StreamType = itr1->value.GetString();
			}

			if(in.HasMember("StreamType") && !StreamType.empty())
			{
				if("MainStream" == StreamType)
				{
					SetMainStreamInfo(p, in, s);
				}
				else if("SubStream" == StreamType)
				{
					SetSubStreamInfo(p, in, s);
				}
				else if("MobileStream" == StreamType)
				{
					SetMobileStreamInfo(p, in, s);
				}
				else if("AlarmStream" == StreamType)
				{
					SetAlarmStreamInfo(p, in, s);
				}
			#ifdef _SUPPORT_STREAM_FOURTH_
				else if("FourthStream" == StreamType)
				{
					SetFourthStreamInfo(p, in, s);
				}
			#endif
				else
				{
					goto FAILED;
				}
			}
			else
			{
				goto FAILED;
			}

			return;
		}

	FAILED:
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setStreamInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
#endif

#ifdef _SUPPORT_INT_V3_
	void NormalJason::getPerimeterLineInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		const IpcSysJsonPara::PerimeterLineParam_t* pstPEAPara = NULL;
		GetStructPtrM(pstPEAPara, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("ChnSwitch", pstPEAPara->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("Sensitive",  ((pstPEAPara->Sensitive-1)/25), cltmpAltor);
				cltmpVal2.AddMember("DrawLineEnable", pstPEAPara->DrawLineEnable, cltmpAltor);

			#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
				cltmpVal2.AddMember("DetectVersion", pIpcJParmManage().getFuncSwitch()->SupportNewAIDetectType, cltmpAltor);
				cltmpVal2.AddMember("CheckPdVd", pstPEAPara->CheckPdVd, cltmpAltor);
        	#endif

				cltmpVal2.AddMember("RuleSwitch", pstPEAPara->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("NewRuleType",	pstPEAPara->RuleType, cltmpAltor);

				/* Pos */
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 rj = 0; rj < MAX_RULES_NUM * PEA_AREA_RULE_POINTS * 2; rj++)
					{
						hl::json::Value cltmpVal4(hl::json::kObjectType);

						if(rj < MAX_RULES_NUM * PEA_AREA_RULE_POINTS)
						{
							cltmpVal4.AddMember("x1", pstPEAPara->RuleLine[rj].StartX, cltmpAltor);
							cltmpVal4.AddMember("y1", pstPEAPara->RuleLine[rj].StartY, cltmpAltor);
							cltmpVal4.AddMember("x2", pstPEAPara->RuleLine[rj].EndX, cltmpAltor);
							cltmpVal4.AddMember("y2", pstPEAPara->RuleLine[rj].EndY, cltmpAltor);
						}
						else
						{
							cltmpVal4.AddMember("x1", 0, cltmpAltor);
							cltmpVal4.AddMember("y1", 0, cltmpAltor);
							cltmpVal4.AddMember("x2", 0, cltmpAltor);
							cltmpVal4.AddMember("y2", 0, cltmpAltor);
						}
						
						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}
					
					cltmpVal2.AddMember("RuleLine", cltmpVal3, cltmpAltor);
				}

				cltmpVal2.AddMember("RuleScene", pstPEAPara->Scene, cltmpAltor);
				cltmpVal2.AddMember("IVALines", pstPEAPara->IVALines, cltmpAltor);
				cltmpVal2.AddMember("AIChannel",  0, cltmpAltor);			
				cltmpVal2.AddMember("RuleType", 0, cltmpAltor);
				cltmpVal2.AddMember("LineTwoWay", 0, cltmpAltor);
				cltmpVal2.AddMember("IsSpot",  0, cltmpAltor);
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("AlarmOutTime", pstPEAPara->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("RecordDelayTime",pstPEAPara->RecordDelayTime, cltmpAltor);
				cltmpVal2.AddMember("AlarmOut", pstPEAPara->AlarmOutManager, cltmpAltor);
				cltmpVal2.AddMember("SendEmail", pstPEAPara->EmailLink, cltmpAltor);
				cltmpVal2.AddMember("Record", pstPEAPara->RecordSwitch, cltmpAltor);

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 aj = 0; aj < 3; aj++)
					{
						hl::json::Value cltmpVal4(hl::json::kArrayType);

						for(RS_S32 ak = 0; ak < 32; ak++)
						{
							cltmpVal4.PushBack(0, cltmpAltor);
						}
						
						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}
					
					cltmpVal2.AddMember("AlarmOutManagerEx", cltmpVal3, cltmpAltor);
				}

				cltmpVal2.AddMember("AlarmOutManager", 0, cltmpAltor);
				cltmpVal2.AddMember("sendToFTP", pstPEAPara->FtpUploadSwitch, cltmpAltor);
				cltmpVal2.AddMember("FullScreen", 0, cltmpAltor);
				cltmpVal2.AddMember("FtpPicLink", 0, cltmpAltor);
				cltmpVal2.AddMember("FtpVideoLink", 0, cltmpAltor);
				cltmpVal2.AddMember("BuzzerMooTime", 0, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel", 0, cltmpAltor);
				cltmpVal2.AddMember("ShowMessage", 1, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel_EX",  0, cltmpAltor);
				cltmpVal2.AddMember("PushSwitch", 0, cltmpAltor);
				cltmpVal2.AddMember("CloudPicUpload", 0, cltmpAltor);
				cltmpVal2.AddMember("CloudVideoUpload", 0, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getPerimeterLineInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setPerimeterLineInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setPerimeterLineInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::PerimeterLineParam_t stPEAPara[MAX_CHN_NUM], stPEAParaBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stPEAPara);
		rs_memcpy_s(stPEAParaBp, sizeof(IpcSysJsonPara::PerimeterLineParam_t), stPEAPara, sizeof(IpcSysJsonPara::PerimeterLineParam_t) * MAX_CHN_NUM);

		if(in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_S32 i = 0; i < (RS_S32)cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if(cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
				
				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}
				
				/* Channel Page */
				{
					if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stPEAPara[itmpChn].ChnSwitch = cltmpVal1["ChnSwitch"].GetInt();
					}
					#ifdef _SDK_SC338Q_64M_
					if(stPEAPara[itmpChn].ChnSwitch && judgeVirtualframeOpen(0))
					{
						return;
					}
					#endif
					if (cltmpVal1.HasMember("Sensitive") && cltmpVal1["Sensitive"].IsInt())
					{
						int sen = cltmpVal1["Sensitive"].GetInt();
						stPEAPara[itmpChn].Sensitive = (sen+1) * 25;
					}
					
					if (cltmpVal1.HasMember("DrawLineEnable") && cltmpVal1["DrawLineEnable"].IsInt())
					{
						stPEAPara[itmpChn].DrawLineEnable = cltmpVal1["DrawLineEnable"].GetInt();
					}
					
				#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
					if (cltmpVal1.HasMember("CheckPdVd") && cltmpVal1["CheckPdVd"].IsInt())
					{
						stPEAPara[itmpChn].CheckPdVd = cltmpVal1["CheckPdVd"].GetInt();
					}
				#endif

					if (cltmpVal1.HasMember("RuleSwitch") && cltmpVal1["RuleSwitch"].IsInt())
					{
						stPEAPara[itmpChn].RuleSwitch = cltmpVal1["RuleSwitch"].GetInt();
					}
					
					if (cltmpVal1.HasMember("NewRuleType") && cltmpVal1["NewRuleType"].IsInt())
					{
						stPEAPara[itmpChn].RuleType = cltmpVal1["NewRuleType"].GetInt();
					}
					
					/* Pos */
					if (cltmpVal1.HasMember("RuleLine"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["RuleLine"];
						
						if (cltmpVal2.IsArray())
						{
							for (RS_S32 rj = 0;
								(rj < (RS_S32)cltmpVal2.Size()) && (rj < (RS_S32)(sizeof(stPEAPara[itmpChn].RuleLine) / sizeof(Line_t)));
								rj++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[rj];
								
								if (cltmpVal3.IsObject())
								{
									if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
									{
									   stPEAPara[itmpChn].RuleLine[rj].StartX = cltmpVal3["x1"].GetInt();
									}
									
									if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
									{
										stPEAPara[itmpChn].RuleLine[rj].StartY = cltmpVal3["y1"].GetInt();
									}
									
									if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
									{
									   stPEAPara[itmpChn].RuleLine[rj].EndX = cltmpVal3["x2"].GetInt();
									}
									
									if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
									{
										stPEAPara[itmpChn].RuleLine[rj].EndY = cltmpVal3["y2"].GetInt();
									}
								}
							}
					   }
					}

					if (cltmpVal1.HasMember("RuleScene") && cltmpVal1["RuleScene"].IsInt())
					{
						stPEAPara[itmpChn].Scene = cltmpVal1["RuleScene"].GetInt();
					}
					
					if (cltmpVal1.HasMember("IVALines") && cltmpVal1["IVALines"].IsInt())
					{
						stPEAPara[itmpChn].IVALines = cltmpVal1["IVALines"].GetInt();
					}
				}
				
				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
					{
						stPEAPara[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();
					}
					
					if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
					{
						stPEAPara[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();
					}
					
					if (cltmpVal1.HasMember("AlarmOut") && cltmpVal1["AlarmOut"].IsInt())
					{
						stPEAPara[itmpChn].AlarmOutManager = cltmpVal1["AlarmOut"].GetInt();
					}
					
					if (cltmpVal1.HasMember("SendEmail") && cltmpVal1["SendEmail"].IsInt())
					{
						stPEAPara[itmpChn].EmailLink = cltmpVal1["SendEmail"].GetInt();
					}
					
					if (cltmpVal1.HasMember("Record") && cltmpVal1["Record"].IsInt())
					{
						stPEAPara[itmpChn].RecordSwitch = cltmpVal1["Record"].GetInt();
					}
					
					if (cltmpVal1.HasMember("sendToFTP") && cltmpVal1["sendToFTP"].IsInt())
					{
						stPEAPara[itmpChn].FtpUploadSwitch = cltmpVal1["sendToFTP"].GetInt();
					}
				}
			}
		}

		if(0 != memcmp(stPEAPara, stPEAParaBp, sizeof(stPEAPara)))
		{
			if((stPEAPara->ChnSwitch != stPEAParaBp->ChnSwitch) && (stPEAPara->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_LCD, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());
					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					respond_lock lock(m_stRespondLock);
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setPerimeterLineInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}

			SET_JSON_PARAME(pIpcJParmManage(),IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stPEAPara, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, &stPEAParaBp, &stPEAPara);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setPerimeterLineInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getPerimeterZoneInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		const IpcSysJsonPara::PerimeterParam_t* pstPEAPara = NULL;
		GetStructPtrM(pstPEAPara, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("ChnSwitch", pstPEAPara->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("Sensitive",  pstPEAPara->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("DrawLineEnable", pstPEAPara->DrawLineEnable, cltmpAltor);

			#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
				cltmpVal2.AddMember("DetectVersion", pIpcJParmManage().getFuncSwitch()->SupportNewAIDetectType, cltmpAltor);
				cltmpVal2.AddMember("CheckPdVd", pstPEAPara->CheckPdVd, cltmpAltor);
        	#endif
				
				cltmpVal2.AddMember("RuleSwitch", pstPEAPara->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("NewRuleType",	pstPEAPara->RuleType, cltmpAltor);

				/* Pos */
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 rj = 0; rj < MAX_RULES_NUM * PEA_AREA_RULE_POINTS * 2; rj++)
					{
						hl::json::Value cltmpVal4(hl::json::kObjectType);

						if(rj < 8)
						{
							cltmpVal4.AddMember("x1", pstPEAPara->RuleLine[(rj/2)*4 + rj%2].StartX, cltmpAltor);
							cltmpVal4.AddMember("y1", pstPEAPara->RuleLine[(rj/2)*4 + rj%2].StartY, cltmpAltor);
							cltmpVal4.AddMember("x2", pstPEAPara->RuleLine[(rj/2)*4 + rj%2].EndX, cltmpAltor);
							cltmpVal4.AddMember("y2", pstPEAPara->RuleLine[(rj/2)*4 + rj%2].EndY, cltmpAltor);
						}
						else
						{
							cltmpVal4.AddMember("x1", 0, cltmpAltor);
							cltmpVal4.AddMember("y1", 0, cltmpAltor);
							cltmpVal4.AddMember("x2", 0, cltmpAltor);
							cltmpVal4.AddMember("y2", 0, cltmpAltor);
						}
						
						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}
					
					cltmpVal2.AddMember("RuleLine", cltmpVal3, cltmpAltor);
				}

				cltmpVal2.AddMember("RuleType", 0, cltmpAltor);
				cltmpVal2.AddMember("LineTwoWay", 0, cltmpAltor);
				cltmpVal2.AddMember("IVALines", pstPEAPara->IVALines, cltmpAltor);
				cltmpVal2.AddMember("RuleScene", pstPEAPara->Scene, cltmpAltor);
				cltmpVal2.AddMember("AIChannel",  0, cltmpAltor);
				cltmpVal2.AddMember("IsSpot",  0, cltmpAltor);
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("AlarmOutTime", pstPEAPara->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("RecordDelayTime",pstPEAPara->RecordDelayTime, cltmpAltor);
				cltmpVal2.AddMember("AlarmOut", pstPEAPara->AlarmOutManager, cltmpAltor);
				cltmpVal2.AddMember("SendEmail", pstPEAPara->EmailLink, cltmpAltor);
				cltmpVal2.AddMember("Record", pstPEAPara->RecordSwitch, cltmpAltor);

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 aj = 0; aj < 3; aj++)
					{
						hl::json::Value cltmpVal4(hl::json::kArrayType);

						for(RS_S32 ak = 0; ak < 32; ak++)
						{
							cltmpVal4.PushBack(0, cltmpAltor);
						}
						
						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}
					
					cltmpVal2.AddMember("AlarmOutManagerEx", cltmpVal3, cltmpAltor);
				}
				
				cltmpVal2.AddMember("AlarmOutManager", 0, cltmpAltor);
				cltmpVal2.AddMember("BuzzerMooTime", 0, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel", 0, cltmpAltor);
				cltmpVal2.AddMember("ShowMessage", 1, cltmpAltor);
				cltmpVal2.AddMember("FullScreen", 0, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel_EX",  0, cltmpAltor);
				cltmpVal2.AddMember("PushSwitch", 0, cltmpAltor);
				cltmpVal2.AddMember("sendToFTP", pstPEAPara->FtpUploadSwitch, cltmpAltor);
				cltmpVal2.AddMember("FtpPicLink", 0, cltmpAltor);
				cltmpVal2.AddMember("FtpVideoLink", 0, cltmpAltor);
				cltmpVal2.AddMember("CloudPicUpload", 0, cltmpAltor);
				cltmpVal2.AddMember("CloudVideoUpload", 0, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getPerimeterZoneInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setPerimeterZoneInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setPerimeterZoneInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::PerimeterParam_t stPEAPara[MAX_CHN_NUM], stPEAParaBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPEAPara);
		rs_memcpy_s(stPEAParaBp, sizeof(IpcSysJsonPara::PerimeterParam_t), stPEAPara, sizeof(IpcSysJsonPara::PerimeterParam_t) * MAX_CHN_NUM);

		if(in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_S32 i = 0; i < (RS_S32)cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if(cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}
				
				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stPEAPara[itmpChn].ChnSwitch = cltmpVal1["ChnSwitch"].GetInt();
					}
					#ifdef _SDK_SC338Q_64M_
					if(stPEAPara[itmpChn].ChnSwitch && judgeVirtualframeOpen(0))
					{
						return;
					}
					#endif
					if (cltmpVal1.HasMember("Sensitive") && cltmpVal1["Sensitive"].IsInt())
					{
						stPEAPara[itmpChn].Sensitive = cltmpVal1["Sensitive"].GetInt();
					}
					
					if (cltmpVal1.HasMember("DrawLineEnable") && cltmpVal1["DrawLineEnable"].IsInt())
					{
						stPEAPara[itmpChn].DrawLineEnable = cltmpVal1["DrawLineEnable"].GetInt();
					}
					
				#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
					if (cltmpVal1.HasMember("CheckPdVd") && cltmpVal1["CheckPdVd"].IsInt())
					{
						stPEAPara[itmpChn].CheckPdVd = cltmpVal1["CheckPdVd"].GetInt();
					}
				#endif
					
					if (cltmpVal1.HasMember("RuleSwitch") && cltmpVal1["RuleSwitch"].IsInt())
					{
						stPEAPara[itmpChn].RuleSwitch = cltmpVal1["RuleSwitch"].GetInt();
					}
					
					if (cltmpVal1.HasMember("NewRuleType") && cltmpVal1["NewRuleType"].IsInt())
					{
						stPEAPara[itmpChn].RuleType = cltmpVal1["NewRuleType"].GetInt();
					}
					
					/* Pos */
					if (cltmpVal1.HasMember("RuleLine"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["RuleLine"];

						if (cltmpVal2.IsArray())
						{
							 
							for (RS_S32 rj = 0;
								(rj < (RS_S32)cltmpVal2.Size()) && (rj < (RS_S32)(sizeof(stPEAPara[itmpChn].RuleLine) / sizeof(Line_t)));
								rj++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[rj];
								if (cltmpVal3.IsObject() && rj < 8)
								{
									if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
									{
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].StartX = cltmpVal3["x1"].GetInt();
									}
									
									if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
									{
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].StartY = cltmpVal3["y1"].GetInt();
									}
									
									if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
									{
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndX = cltmpVal3["x2"].GetInt();
									}
									
									if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
									{
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndY = cltmpVal3["y2"].GetInt();
									}
									
									if(rj%2 != 0)
									{
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2 + 1].StartX = stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndX;
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2 + 1].StartY = stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndY;
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2 + 1].EndX = stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndX;
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2 + 1].EndY = stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndY;
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2 + 2].StartX = stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndX;
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2 + 2].StartY = stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndY;
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2 + 2].EndX = stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndX;
										stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2 + 2].EndY = stPEAPara[itmpChn].RuleLine[(rj/2)*4 + rj%2].EndY;
									}
									
								}
							}
						}
					}

					if (cltmpVal1.HasMember("RuleScene") && cltmpVal1["RuleScene"].IsInt())
					{
						stPEAPara[itmpChn].Scene = cltmpVal1["RuleScene"].GetInt();
					}
					
					if (cltmpVal1.HasMember("IVALines") && cltmpVal1["IVALines"].IsInt())
					{
						stPEAPara[itmpChn].IVALines = cltmpVal1["IVALines"].GetInt();
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
					{
						stPEAPara[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();
					}
					
					if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
					{
						stPEAPara[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();
					}
					
					if (cltmpVal1.HasMember("AlarmOut") && cltmpVal1["AlarmOut"].IsInt())
					{
						stPEAPara[itmpChn].AlarmOutManager = cltmpVal1["AlarmOut"].GetInt();
					}
					
					if (cltmpVal1.HasMember("SendEmail") && cltmpVal1["SendEmail"].IsInt())
					{
						stPEAPara[itmpChn].EmailLink = cltmpVal1["SendEmail"].GetInt();
					}
					
					if (cltmpVal1.HasMember("Record") && cltmpVal1["Record"].IsInt())
					{
						stPEAPara[itmpChn].RecordSwitch = cltmpVal1["Record"].GetInt();
					}
					
					if (cltmpVal1.HasMember("sendToFTP") && cltmpVal1["sendToFTP"].IsInt())
					{
						stPEAPara[itmpChn].FtpUploadSwitch = cltmpVal1["sendToFTP"].GetInt();
					}
				}
			}
		}

		if(0 != memcmp(stPEAPara, stPEAParaBp, sizeof(stPEAPara)))
		{
			if((stPEAPara->ChnSwitch != stPEAParaBp->ChnSwitch) && (stPEAPara->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_PID, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());

					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					respond_lock lock(m_stRespondLock);
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setPerimeterZoneInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPEAPara, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, &stPEAParaBp, &stPEAPara);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setPerimeterZoneInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getGoodsLostLegacyInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::OscParam_t* pstOSCPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OscParam_t>(IpcSysJsonPara::TYPE_ALARM_OSC);
		const IpcSysJsonPara::OscParam_t* pstOSCPara = NULL;
		GetStructPtrM(pstOSCPara, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Pos */
			{
				cltmpVal2.AddMember("ChnSwitch", pstOSCPara->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("Sensitive",  pstOSCPara->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("DrawLineEnable", pstOSCPara->DrawLineEnable, cltmpAltor);
				cltmpVal2.AddMember("RuleSwitch", pstOSCPara->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("NewRuleType",	pstOSCPara->RuleType, cltmpAltor);

				/* Pos */
				{ 
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 rj = 0; rj < MAX_RULES_NUM*OSC_RULE_POINTS; rj++)
					{ 
						hl::json::Value cltmpVal4(hl::json::kObjectType);
						if(rj < 8)
						{
							cltmpVal4.AddMember("x1", pstOSCPara->RuleRect[(rj/2)*4 + rj%2].StartX, cltmpAltor);
							cltmpVal4.AddMember("y1", pstOSCPara->RuleRect[(rj/2)*4 + rj%2].StartY, cltmpAltor);
							cltmpVal4.AddMember("x2", pstOSCPara->RuleRect[(rj/2)*4 + rj%2].EndX, cltmpAltor);
							cltmpVal4.AddMember("y2", pstOSCPara->RuleRect[(rj/2)*4 + rj%2].EndY, cltmpAltor);
						}
						else
						{
							cltmpVal4.AddMember("x1", 0, cltmpAltor);
							cltmpVal4.AddMember("y1", 0, cltmpAltor);
							cltmpVal4.AddMember("x2", 0, cltmpAltor);
							cltmpVal4.AddMember("y2", 0, cltmpAltor);
						}
					}
					
					cltmpVal2.AddMember("RuleLine", cltmpVal3, cltmpAltor);
				}

				cltmpVal2.AddMember("RuleType", 0, cltmpAltor);
				cltmpVal2.AddMember("RuleScene", pstOSCPara->Scene, cltmpAltor);
				cltmpVal2.AddMember("AIChannel",  0, cltmpAltor);
				cltmpVal2.AddMember("IsSpot",  0, cltmpAltor);
				cltmpVal2.AddMember("IVALines", pstOSCPara->IVALines, cltmpAltor);
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("AlarmOutTime", pstOSCPara->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("RecordDelayTime",pstOSCPara->RecordDelayTime, cltmpAltor);
				cltmpVal2.AddMember("AlarmOut", pstOSCPara->AlarmOutManager, cltmpAltor);
				cltmpVal2.AddMember("SendEmail", pstOSCPara->EmailLink, cltmpAltor);
				cltmpVal2.AddMember("Record", pstOSCPara->RecordSwitch, cltmpAltor);
				
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 mj = 0; mj < MAX_CHN_NUM; mj++)
					{
						int tmp = CHK_BIT_BYTE(&pstOSCPara->AlarmOutManager, mj);
						cltmpVal3.PushBack(tmp, cltmpAltor);
					}

					cltmpVal2.AddMember("AlarmOutManager", cltmpVal3, cltmpAltor);
				}

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 aj = 0; aj < 3; aj++)
					{
						hl::json::Value cltmpVal4(hl::json::kArrayType);
						
						for(RS_S32 ak = 0; ak < 32; ak++)
						{
							cltmpVal4.PushBack(0, cltmpAltor);
						}
						
						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}
					
					cltmpVal2.AddMember("AlarmOutManagerEx", cltmpVal3, cltmpAltor);
				}

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 rcj = 0; rcj < 8; rcj++)
					{
						cltmpVal3.PushBack(0, cltmpAltor);
					}
					
					cltmpVal2.AddMember("RecordChannel_EX",  cltmpVal3, cltmpAltor);
				}

				cltmpVal2.AddMember("BuzzerMooTime", 0, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel", 0, cltmpAltor);
				cltmpVal2.AddMember("ShowMessage", 1, cltmpAltor);
				cltmpVal2.AddMember("FullScreen", 0, cltmpAltor);
				cltmpVal2.AddMember("sendToFTP", pstOSCPara->FtpUploadSwitch, cltmpAltor);
				cltmpVal2.AddMember("FtpPicLink", 0, cltmpAltor);
				cltmpVal2.AddMember("FtpVideoLink", 0, cltmpAltor);
				cltmpVal2.AddMember("PushSwitch", 0, cltmpAltor);
				cltmpVal2.AddMember("DetonateTime", 0, cltmpAltor);
				cltmpVal2.AddMember("CloudPicUpload", 0, cltmpAltor);
				cltmpVal2.AddMember("CloudVideoUpload", 0, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getGoodsLostLegacyInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setGoodsLostLegacyInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setGoodsLostLegacyInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::OscParam_t stOSCPara[MAX_CHN_NUM], stOSCParaBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCPara);
		rs_memcpy_s(stOSCParaBp, sizeof(IpcSysJsonPara::OscParam_t), stOSCPara, sizeof(IpcSysJsonPara::OscParam_t) * MAX_CHN_NUM);

		if(in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_S32 i = 0; i < (RS_S32)cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];

				if(cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(itmpChn))
					{
						stOSCPara[itmpChn].ChnSwitch = cltmpVal1["ChnSwitch"].GetInt();
					}
					#ifdef _SDK_SC338Q_64M_
					if(stOSCPara[itmpChn].ChnSwitch && judgeVirtualframeOpen(itmpChn))
					{
						return;
					}
					#endif

					if (cltmpVal1.HasMember("Sensitive") && cltmpVal1["Sensitive"].IsInt())
					{
						stOSCPara[itmpChn].Sensitive = cltmpVal1["Sensitive"].GetInt();
					}

					if (cltmpVal1.HasMember("DrawLineEnable") && cltmpVal1["DrawLineEnable"].IsInt())
					{
						stOSCPara[itmpChn].DrawLineEnable = cltmpVal1["DrawLineEnable"].GetInt();
					}

					if (cltmpVal1.HasMember("RuleSwitch") && cltmpVal1["RuleSwitch"].IsInt())
					{
						stOSCPara[itmpChn].RuleSwitch = cltmpVal1["RuleSwitch"].GetInt();
					}

					if (cltmpVal1.HasMember("NewRuleType") && cltmpVal1["NewRuleType"].IsInt())
					{
						stOSCPara[itmpChn].RuleType = cltmpVal1["NewRuleType"].GetInt();
					}

					if (cltmpVal1.HasMember("RuleScene") && cltmpVal1["RuleScene"].IsInt())
					{
						stOSCPara[itmpChn].Scene = cltmpVal1["RuleScene"].GetInt();
					}

					/* Pos */
					if (cltmpVal1.HasMember("RuleLine"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["RuleLine"];
						
						if (cltmpVal2.IsArray())
						{
							for (RS_S32 rj = 0;
								(rj < (RS_S32)cltmpVal2.Size()) && (rj < (RS_S32)(sizeof(stOSCPara[itmpChn].RuleRect) / sizeof(Line_t)));
								rj++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[rj];
								
								if (cltmpVal3.IsObject() && rj < 8)
								{
									if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
									{
									   stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].StartX = cltmpVal3["x1"].GetInt();
									}

									if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
									{
									  stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].StartY = cltmpVal3["y1"].GetInt();
									}

									if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
									{
									   stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndX = cltmpVal3["x2"].GetInt();
									}

									if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
									{
									   stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndY = cltmpVal3["y2"].GetInt();
									}

									if(rj%2 != 0)
									{
										stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2 + 1].StartX = stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndX;
										stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2 + 1].StartY = stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndY;
										stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2 + 1].EndX = stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndX;
										stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2 + 1].EndY = stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndY;
										stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2 + 2].StartX = stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndX;
										stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2 + 2].StartY = stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndY;
										stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2 + 2].EndX = stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndX;
										stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2 + 2].EndY = stOSCPara[itmpChn].RuleRect[(rj/2)*4 + rj%2].EndY;
									}
								}
							}
					   }
					}

					if (cltmpVal1.HasMember("IVALines") && cltmpVal1["IVALines"].IsInt())
					{
						stOSCPara[itmpChn].IVALines = cltmpVal1["IVALines"].GetInt();
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
					{
						stOSCPara[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();
					}

					if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
					{
						stOSCPara[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();
					}
				
					if (cltmpVal1.HasMember("AlarmOut") && cltmpVal1["AlarmOut"].IsInt())
					{
						stOSCPara[itmpChn].AlarmOutManager = cltmpVal1["AlarmOut"].GetInt();
					}

					if (cltmpVal1.HasMember("SendEmail") && cltmpVal1["SendEmail"].IsInt())
					{
						stOSCPara[itmpChn].EmailLink = cltmpVal1["SendEmail"].GetInt();
					}

					if (cltmpVal1.HasMember("Record") && cltmpVal1["Record"].IsInt())
					{
						stOSCPara[itmpChn].RecordSwitch = cltmpVal1["Record"].GetInt();
					}

					if (cltmpVal1.HasMember("sendToFTP") && cltmpVal1["sendToFTP"].IsInt())
					{
						stOSCPara[itmpChn].FtpUploadSwitch = cltmpVal1["sendToFTP"].GetInt();
					}
				}
			}
		}

		if(0 != memcmp(stOSCPara, stOSCParaBp, sizeof(stOSCPara)))
		{
			if((stOSCPara->ChnSwitch != stOSCParaBp->ChnSwitch) && (stOSCPara->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_SOD, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());

					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					respond_lock lock(m_stRespondLock);
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setGoodsLostLegacyInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCPara, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC, &stOSCParaBp, &stOSCPara);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setGoodsLostLegacyInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getPedestrianInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::PDFDCCParam_t* pPDPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_PD);
		const IpcSysJsonPara::PDFDCCParam_t* pPDPara = NULL;
		GetStructPtrM(pPDPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("ChnSwitch", pPDPara->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("Sensitive", pPDPara->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("SnapModel", pPDPara->pdfd.SnapModel, cltmpAltor);
				cltmpVal2.AddMember("SnapFrameNum", pPDPara->pdfd.SnapFrameNum, cltmpAltor);
				cltmpVal2.AddMember("SnapInterval", pPDPara->SnapInterval, cltmpAltor);
				cltmpVal2.AddMember("MinPixel", pPDPara->pdfd.MinPixel, cltmpAltor);

			#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
				cltmpVal2.AddMember("MaxPixel", pPDPara->pdfd.MaxPixel, cltmpAltor);
            #endif

				cltmpVal2.AddMember("DetectVersion", pIpcJParmManage().getFuncSwitch()->SupportNewAIDetectType, cltmpAltor);
				cltmpVal2.AddMember("DetectType", pPDPara->pdfd.DetectType, cltmpAltor);
				cltmpVal2.AddMember("MotionDet", pPDPara->pdfd.MotionDet, cltmpAltor);
				cltmpVal2.AddMember("RuleScene",pPDPara->Scene, cltmpAltor);

				/* Pos */
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for (RS_U32 j = 0; j < 32; j++)
					{
						hl::json::Value cltmpVal4(hl::json::kObjectType);
						
						if (j <= 1)
						{
							cltmpVal4.AddMember("x1", pPDPara->RuleLine[j].StartX, cltmpAltor);
							cltmpVal4.AddMember("y1", pPDPara->RuleLine[j].StartY, cltmpAltor);
							cltmpVal4.AddMember("x2", pPDPara->RuleLine[j].EndX, cltmpAltor);
							cltmpVal4.AddMember("y2", pPDPara->RuleLine[j].EndY, cltmpAltor);
						}
						else
						{
							cltmpVal4.AddMember("x1", 0, cltmpAltor);
							cltmpVal4.AddMember("y1", 0, cltmpAltor);
							cltmpVal4.AddMember("x2", 0, cltmpAltor);
							cltmpVal4.AddMember("y2", 0, cltmpAltor);
						}

						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}
					
					cltmpVal2.AddMember("RuleLine", cltmpVal3, cltmpAltor);
				}
				
				cltmpVal2.AddMember("RuleSwitch", pPDPara->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("NewRuleType", pPDPara->RuleType, cltmpAltor);
				cltmpVal2.AddMember("IVALines", pPDPara->IVALines, cltmpAltor);
				cltmpVal2.AddMember("DrawLineEnable",  pPDPara->DrawLineEnable, cltmpAltor);
				cltmpVal2.AddMember("AIChannel", 0, cltmpAltor);
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("AlarmOutTime", pPDPara->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("RecordDelayTime",pPDPara->RecordDelayTime, cltmpAltor);

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					cltmpVal3.PushBack(pPDPara->AlarmOutManager,cltmpAltor);
					cltmpVal2.AddMember("AlarmOutManager", cltmpVal3, cltmpAltor);
				}
				
				cltmpVal2.AddMember("SendEmail", pPDPara->EmailLink, cltmpAltor);
				cltmpVal2.AddMember("Record",  pPDPara->RecordSwitch, cltmpAltor);
				cltmpVal2.AddMember("BuzzerMooTime", 0, cltmpAltor);
				cltmpVal2.AddMember("ShowMessage", 1, cltmpAltor);
				cltmpVal2.AddMember("FullScreen", 0, cltmpAltor);
				cltmpVal2.AddMember("FtpLink",	pPDPara->FtpUploadSwitch, cltmpAltor);
				cltmpVal2.AddMember("FtpVideoLink", 0, cltmpAltor);
				cltmpVal2.AddMember("CloudPicUpload", pPDPara->CloudSwitch, cltmpAltor);
				cltmpVal2.AddMember("CloudVideoUpload",  0, cltmpAltor);
				cltmpVal2.AddMember("PushSwitch",  pPDPara->PushSwitch, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel", 0, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel_EX", 0, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getPedestrianInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setPedestrianInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setPedestrianInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::PDFDCCParam_t stPDPara[MAX_CHN_NUM], stPDParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDPara);
		rs_memcpy_s(stPDParaOld, sizeof(IpcSysJsonPara::PDFDCCParam_t), stPDPara, MAX_CHN_NUM*sizeof(IpcSysJsonPara::PDFDCCParam_t));
		
		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stPDPara[itmpChn].ChnSwitch = cltmpVal1["ChnSwitch"].GetInt();
					}
					#ifdef _SDK_SC338Q_64M_
					if(stPDPara[itmpChn].ChnSwitch && judgeVirtualframeOpen(0))
					{
						return;
					}
					#endif

					if (cltmpVal1.HasMember("Sensitive") && cltmpVal1["Sensitive"].IsInt())
					{
						stPDPara[itmpChn].Sensitive = cltmpVal1["Sensitive"].GetInt();
					}

					if (cltmpVal1.HasMember("SnapModel") && cltmpVal1["SnapModel"].IsInt())
					{
						stPDPara[itmpChn].pdfd.SnapModel = cltmpVal1["SnapModel"].GetInt();
					}

					if (cltmpVal1.HasMember("SnapFrameNum") && cltmpVal1["SnapFrameNum"].IsInt())
					{
						stPDPara[itmpChn].pdfd.SnapFrameNum = cltmpVal1["SnapFrameNum"].GetInt();
					}

					if (cltmpVal1.HasMember("SnapInterval") && cltmpVal1["SnapInterval"].IsInt())
					{
						stPDPara[itmpChn].SnapInterval = cltmpVal1["SnapInterval"].GetInt();
					}

					if (cltmpVal1.HasMember("MinPixel") && cltmpVal1["MinPixel"].IsInt())
					{
						stPDPara[itmpChn].pdfd.MinPixel = cltmpVal1["MinPixel"].GetInt();
					}

				#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
					if (cltmpVal1.HasMember("MaxPixel") && cltmpVal1["MaxPixel"].IsInt())
					{
						stPDPara[itmpChn].pdfd.MaxPixel = cltmpVal1["MaxPixel"].GetInt();
					}
				#endif
					
					if (cltmpVal1.HasMember("DetectType") && cltmpVal1["DetectType"].IsInt())
					{
						stPDPara[itmpChn].pdfd.DetectType = cltmpVal1["DetectType"].GetInt();
					}

					if (cltmpVal1.HasMember("MotionDet") && cltmpVal1["MotionDet"].IsInt())
					{
						stPDPara[itmpChn].pdfd.MotionDet = cltmpVal1["MotionDet"].GetInt();
					}
					
					if (cltmpVal1.HasMember("RuleScene") && cltmpVal1["RuleScene"].IsInt())
					{
						stPDPara[itmpChn].Scene = cltmpVal1["RuleScene"].GetInt();
					}

					/* Pos */
					if (cltmpVal1.HasMember("RuleLine"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["RuleLine"];
						
						if (cltmpVal2.IsArray())
						{
							for (RS_U32 j = 0;
								 (j < cltmpVal2.Size())
									&& (j < sizeof(stPDPara[itmpChn].RuleLine) / sizeof(Line_t));
								 j++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[j];
								
								if (cltmpVal3.IsObject())
								{
                                    if(j <= 1)
                                    {
                                        if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
                                        {
                                            stPDPara[itmpChn].RuleLine[j].StartX = cltmpVal3["x1"].GetInt();
                                        }
    
                                        if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
                                        {
                                             stPDPara[itmpChn].RuleLine[j].StartY = cltmpVal3["y1"].GetInt();
                                        }
    
                                        if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
                                        {
                                             stPDPara[itmpChn].RuleLine[j].EndX = cltmpVal3["x2"].GetInt();
                                        }
    
                                        if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
                                        {
                                            stPDPara[itmpChn].RuleLine[j].EndY = cltmpVal3["y2"].GetInt();
                                        }

										if(j == 1)
										{
											stPDPara[itmpChn].RuleLine[j + 1].StartX = stPDPara[itmpChn].RuleLine[j].EndX;
											stPDPara[itmpChn].RuleLine[j + 1].StartY = stPDPara[itmpChn].RuleLine[j].EndY;
											stPDPara[itmpChn].RuleLine[j + 1].EndX = stPDPara[itmpChn].RuleLine[j].EndX;
											stPDPara[itmpChn].RuleLine[j + 1].EndY = stPDPara[itmpChn].RuleLine[j].EndY;
											stPDPara[itmpChn].RuleLine[j + 2].StartX = stPDPara[itmpChn].RuleLine[j].EndX;
											stPDPara[itmpChn].RuleLine[j + 2].StartY = stPDPara[itmpChn].RuleLine[j].EndY;
											stPDPara[itmpChn].RuleLine[j + 2].EndX = stPDPara[itmpChn].RuleLine[j].EndX;
											stPDPara[itmpChn].RuleLine[j + 2].EndY = stPDPara[itmpChn].RuleLine[j].EndY;
										}
                                    }
								}
							}
						}
					}

					if (cltmpVal1.HasMember("RuleSwitch") && cltmpVal1["RuleSwitch"].IsInt())
					{
						stPDPara[itmpChn].RuleSwitch = cltmpVal1["RuleSwitch"].GetInt();
					}

					if (cltmpVal1.HasMember("NewRuleType") && cltmpVal1["NewRuleType"].IsInt())
					{
						stPDPara[itmpChn].RuleType = cltmpVal1["NewRuleType"].GetInt();
					}

					if (cltmpVal1.HasMember("IVALines") && cltmpVal1["IVALines"].IsInt())
					{
						stPDPara[itmpChn].IVALines = cltmpVal1["IVALines"].GetInt();
					}

					if (cltmpVal1.HasMember("DrawLineEnable") && cltmpVal1["DrawLineEnable"].IsInt())
					{
						stPDPara[itmpChn].DrawLineEnable = cltmpVal1["DrawLineEnable"].GetInt();
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
					{
					   stPDPara[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();
					}

					if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
					{
						stPDPara[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();
					}

					if (cltmpVal1.HasMember("AlarmOutManager"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["AlarmOutManager"];
						
						if (cltmpVal2.IsArray())
						{
							for(RS_U32 i = 0;i < cltmpVal2.Size();i++)
							{
								if (cltmpVal2[i].IsInt())
								{
									if(i == 0)
									{
										stPDPara[itmpChn].AlarmOutManager = cltmpVal2[i].GetInt();
									}
								}
							}

						}
					}

					if (cltmpVal1.HasMember("SendEmail") && cltmpVal1["SendEmail"].IsInt())
					{
						stPDPara[itmpChn].EmailLink = cltmpVal1["SendEmail"].GetInt();
					}

					if (cltmpVal1.HasMember("Record") && cltmpVal1["Record"].IsInt())
					{
						stPDPara[itmpChn].RecordSwitch = cltmpVal1["Record"].GetInt();
					}

					if (cltmpVal1.HasMember("FtpLink") && cltmpVal1["FtpLink"].IsInt())
					{
						stPDPara[itmpChn].FtpUploadSwitch = cltmpVal1["FtpLink"].GetInt();
					}

					if (cltmpVal1.HasMember("CloudPicUpload") && cltmpVal1["CloudPicUpload"].IsInt())
					{
					   stPDPara[itmpChn].CloudSwitch = cltmpVal1["CloudPicUpload"].GetInt();
					}

					if (cltmpVal1.HasMember("PushSwitch") && cltmpVal1["PushSwitch"].IsInt())
					{
						stPDPara[itmpChn].PushSwitch = cltmpVal1["PushSwitch"].GetInt();
					}
				}
			}
		}

		if (0 != memcmp(stPDPara,stPDParaOld,sizeof(stPDPara)))
		{
			if((stPDPara->ChnSwitch != stPDParaOld->ChnSwitch) && (stPDPara->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_DLPD, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());

					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					respond_lock lock(m_stRespondLock);
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setPedestrianInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return ;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDPara, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD,&stPDParaOld,&stPDPara);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setPedestrianInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getFaceInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::PDFDCCParam_t* pFDPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_FD);
		const IpcSysJsonPara::PDFDCCParam_t* pFDPara = NULL;
		GetStructPtrM(pFDPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("ChnSwitch", pFDPara->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("DrawLineEnable", pFDPara->DrawLineEnable, cltmpAltor);
				cltmpVal2.AddMember("RuleKind", pFDPara->pdfd.RuleKind, cltmpAltor);
				cltmpVal2.AddMember("NewRuleType",pFDPara->RuleTypeAdd, cltmpAltor);
				cltmpVal2.AddMember("FaceEnhance", pFDPara->FaceEnhance , cltmpAltor);
				cltmpVal2.AddMember("MotionDet", pFDPara->pdfd.MotionDet, cltmpAltor);
				cltmpVal2.AddMember("RuleScene",pFDPara->Scene, cltmpAltor);
				cltmpVal2.AddMember("SnapModel", pFDPara->pdfd.SnapModel, cltmpAltor);
				cltmpVal2.AddMember("SnapInterval", pFDPara->SnapInterval, cltmpAltor);
				cltmpVal2.AddMember("SnapFrameNum", pFDPara->pdfd.SnapFrameNum, cltmpAltor);
				cltmpVal2.AddMember("FaceType", pFDPara->pdfd.FaceType, cltmpAltor);
				cltmpVal2.AddMember("RollRange", pFDPara->pdfd.RollRange, cltmpAltor);
				cltmpVal2.AddMember("PitchRange", pFDPara->pdfd.PitchRange, cltmpAltor);
				cltmpVal2.AddMember("YawRange", pFDPara->pdfd.YawRange, cltmpAltor);
				cltmpVal2.AddMember("BlurStage", pFDPara->pdfd.BlurStage, cltmpAltor);
				cltmpVal2.AddMember("FrontalRollRange", 30, cltmpAltor);
				cltmpVal2.AddMember("FrontalPitchRange", 30, cltmpAltor);
				cltmpVal2.AddMember("FrontalYawRange", 45, cltmpAltor);
				cltmpVal2.AddMember("FrontalBlurStage", 100, cltmpAltor);
				cltmpVal2.AddMember("MultiRollRange", 180, cltmpAltor);
				cltmpVal2.AddMember("MultiPitchRange", 180, cltmpAltor);
				cltmpVal2.AddMember("MultiYawRange", 180, cltmpAltor);
				cltmpVal2.AddMember("MultiBlurStage", 100, cltmpAltor);
				cltmpVal2.AddMember("MinPixel",pFDPara->pdfd.MinPixel, cltmpAltor);
				cltmpVal2.AddMember("PrivacyAgreement",pFDPara->PrivacyAgreement, cltmpAltor);

			#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
				cltmpVal2.AddMember("MaxPixel",pFDPara->pdfd.MaxPixel, cltmpAltor);
                if(CIntelligent::Instance()->IsChnSupportIntType(0, E_INT_CONTROL_FR))
				{
					cltmpVal2.AddMember("isEnableAttribute",pFDPara->pdfd.isEnableAttribute, cltmpAltor);
				}
			#endif

				/* Pos */
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);

					for (RS_U32 j = 0; j < 32; j++)
					{
						hl::json::Value cltmpVal4(hl::json::kObjectType);
						if (j <= 1)
						{
							cltmpVal4.AddMember("x1", pFDPara->RuleLine[j].StartX, cltmpAltor);
							cltmpVal4.AddMember("y1", pFDPara->RuleLine[j].StartY, cltmpAltor);
							cltmpVal4.AddMember("x2", pFDPara->RuleLine[j].EndX, cltmpAltor);
							cltmpVal4.AddMember("y2", pFDPara->RuleLine[j].EndY, cltmpAltor);
						}
						else if (j > 1 && j < 16)
						{
							cltmpVal4.AddMember("x1", 0, cltmpAltor);
							cltmpVal4.AddMember("y1", 0, cltmpAltor);
							cltmpVal4.AddMember("x2", 0, cltmpAltor);
							cltmpVal4.AddMember("y2", 0, cltmpAltor);
						}
						else if (j >= 16)
						{
						#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)  
							cltmpVal4.AddMember("Select", 0, cltmpAltor);
							cltmpVal4.AddMember("x1", pFDPara->RuleLine[j].StartX, cltmpAltor);
							cltmpVal4.AddMember("y1", pFDPara->RuleLine[j].StartY, cltmpAltor);
							cltmpVal4.AddMember("x2", pFDPara->RuleLine[j].EndX, cltmpAltor);
							cltmpVal4.AddMember("y2", pFDPara->RuleLine[j].EndY, cltmpAltor);
						#else
							cltmpVal4.AddMember("x1", 0, cltmpAltor);
							cltmpVal4.AddMember("y1", 0, cltmpAltor);
							cltmpVal4.AddMember("x2", 0, cltmpAltor);
							cltmpVal4.AddMember("y2", 0, cltmpAltor);
						#endif
						}

						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}
					
					cltmpVal2.AddMember("RuleLine", cltmpVal3, cltmpAltor);
				}

				cltmpVal2.AddMember("RuleSwitch", pFDPara->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("NewRuleType", pFDPara->RuleTypeAdd, cltmpAltor);
				cltmpVal2.AddMember("Sensitive", pFDPara->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("IVALines", pFDPara->IVALines, cltmpAltor);
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("AlarmOutTime", pFDPara->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("RecordDelayTime", pFDPara->RecordDelayTime, cltmpAltor);
				cltmpVal2.AddMember("AlarmOut", pFDPara->AlarmOutManager, cltmpAltor);
				cltmpVal2.AddMember("SendEmail", pFDPara->EmailLink, cltmpAltor);
				cltmpVal2.AddMember("Record", pFDPara->RecordSwitch, cltmpAltor);
				cltmpVal2.AddMember("BuzzerMooTime", 0, cltmpAltor);
				cltmpVal2.AddMember("ShowMessage", 1 , cltmpAltor);
				cltmpVal2.AddMember("FtpLink", pFDPara->FtpUploadSwitch, cltmpAltor);
				cltmpVal2.AddMember("CloudPicUpload", pFDPara->CloudSwitch, cltmpAltor);
				cltmpVal2.AddMember("CloudVideoUpload", 0, cltmpAltor);
				cltmpVal2.AddMember("PushSwitch", pFDPara->PushSwitch , cltmpAltor);			
				cltmpVal2.AddMember("RecordChannel", 0, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel_EX", 0, cltmpAltor);
			}

			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getFaceInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setFaceInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setFaceInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::PDFDCCParam_t stFDPara[MAX_CHN_NUM], stFDParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDPara);
		rs_memcpy_s(stFDParaOld, sizeof(IpcSysJsonPara::PDFDCCParam_t), stFDPara, MAX_CHN_NUM*sizeof(IpcSysJsonPara::PDFDCCParam_t));

		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stFDPara[itmpChn].ChnSwitch = cltmpVal1["ChnSwitch"].GetInt();
						if(stFDPara[itmpChn].ChnSwitch == RS_TRUE)
						{
							stFDPara[itmpChn].PrivacyAgreement = RS_TRUE;
						}	
					}
					#ifdef _SDK_SC338Q_64M_
					if(stFDPara[itmpChn].ChnSwitch && judgeVirtualframeOpen(0))
					{
						return;
					}
					#endif

					if (cltmpVal1.HasMember("PrivacyAgreement") && cltmpVal1["PrivacyAgreement"].IsInt())
					{
						stFDPara[itmpChn].PrivacyAgreement = cltmpVal1["PrivacyAgreement"].GetInt();
					}

					if (cltmpVal1.HasMember("DrawLineEnable") && cltmpVal1["DrawLineEnable"].IsInt())
					{
						stFDPara[itmpChn].DrawLineEnable = cltmpVal1["DrawLineEnable"].GetInt();
					}

					if (cltmpVal1.HasMember("RuleKind") && cltmpVal1["RuleKind"].IsInt())
					{
						stFDPara[itmpChn].pdfd.RuleKind = cltmpVal1["RuleKind"].GetInt();
					}

					if (cltmpVal1.HasMember("NewRuleType") && cltmpVal1["NewRuleType"].IsInt())
					{
						stFDPara[itmpChn].RuleTypeAdd = cltmpVal1["NewRuleType"].GetInt();
					}

					if (cltmpVal1.HasMember("FaceEnhance") && cltmpVal1["FaceEnhance"].IsInt())
					{
						stFDPara[itmpChn].FaceEnhance = cltmpVal1["FaceEnhance"].GetInt();
					}

					if (cltmpVal1.HasMember("MotionDet") && cltmpVal1["MotionDet"].IsInt())
					{
						stFDPara[itmpChn].pdfd.MotionDet = cltmpVal1["MotionDet"].GetInt();
					}

					if (cltmpVal1.HasMember("RuleScene") && cltmpVal1["RuleScene"].IsInt())
					{
						stFDPara[itmpChn].Scene = cltmpVal1["RuleScene"].GetInt();
					}

					if (cltmpVal1.HasMember("SnapModel") && cltmpVal1["SnapModel"].IsInt())
					{
						stFDPara[itmpChn].pdfd.SnapModel = cltmpVal1["SnapModel"].GetInt();
					}

					if (cltmpVal1.HasMember("SnapInterval") && cltmpVal1["SnapInterval"].IsInt())
					{
						stFDPara[itmpChn].SnapInterval = cltmpVal1["SnapInterval"].GetInt();
					}

					if (cltmpVal1.HasMember("SnapFrameNum") && cltmpVal1["SnapFrameNum"].IsInt())
					{
						stFDPara[itmpChn].pdfd.SnapFrameNum = cltmpVal1["SnapFrameNum"].GetInt();
					}

					if (cltmpVal1.HasMember("FaceType") && cltmpVal1["FaceType"].IsInt())
					{
						stFDPara[itmpChn].pdfd.FaceType = cltmpVal1["FaceType"].GetInt();
					}

					if (cltmpVal1.HasMember("RollRange") && cltmpVal1["RollRange"].IsInt())
					{
						stFDPara[itmpChn].pdfd.RollRange = cltmpVal1["RollRange"].GetInt();
					}

					if (cltmpVal1.HasMember("PitchRange") && cltmpVal1["PitchRange"].IsInt())
					{
						stFDPara[itmpChn].pdfd.PitchRange = cltmpVal1["PitchRange"].GetInt();
					}

					if (cltmpVal1.HasMember("YawRange") && cltmpVal1["YawRange"].IsInt())
					{
						stFDPara[itmpChn].pdfd.YawRange = cltmpVal1["YawRange"].GetInt();
					}

					if (cltmpVal1.HasMember("BlurStage") && cltmpVal1["BlurStage"].IsInt())
					{
						stFDPara[itmpChn].pdfd.BlurStage = cltmpVal1["BlurStage"].GetInt();
					}

					if (cltmpVal1.HasMember("MinPixel") && cltmpVal1["MinPixel"].IsInt())
					{
						stFDPara[itmpChn].pdfd.MinPixel = cltmpVal1["MinPixel"].GetInt();
					}

				#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
					if (cltmpVal1.HasMember("MaxPixel") && cltmpVal1["MaxPixel"].IsInt())
					{
						stFDPara[itmpChn].pdfd.MaxPixel = cltmpVal1["MaxPixel"].GetInt();
					}

                    if(CIntelligent::Instance()->IsChnSupportIntType(itmpChn, E_INT_CONTROL_FR))
					{
						if (cltmpVal1.HasMember("isEnableAttribute") && cltmpVal1["isEnableAttribute"].IsInt())
						{
							stFDPara[itmpChn].pdfd.isEnableAttribute = cltmpVal1["isEnableAttribute"].GetInt();
						}
					}
				#endif

					/* Pos */
					if (cltmpVal1.HasMember("RuleLine"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["RuleLine"];
						
						if (cltmpVal2.IsArray())
						{
							for (RS_U32 j = 0;
									(j < cltmpVal2.Size()) && (j < sizeof(stFDPara[itmpChn].RuleLine) / sizeof(Line_t));
									j++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[j];
								
								if (cltmpVal3.IsObject() && (j == 0 || j == 1 || j == 16))
								{
									if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
									{
										stFDPara[itmpChn].RuleLine[j].StartX = cltmpVal3["x1"].GetInt();
									}

									if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
									{
										stFDPara[itmpChn].RuleLine[j].StartY = cltmpVal3["y1"].GetInt();
									}

									if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
									{
										stFDPara[itmpChn].RuleLine[j].EndX = cltmpVal3["x2"].GetInt();
									}

									if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
									{
										stFDPara[itmpChn].RuleLine[j].EndY = cltmpVal3["y2"].GetInt();
									}
									
									if(j == 1)
									{
										stFDPara[itmpChn].RuleLine[j + 1].StartX = stFDPara[itmpChn].RuleLine[j].EndX;
										stFDPara[itmpChn].RuleLine[j + 1].StartY = stFDPara[itmpChn].RuleLine[j].EndY;
										stFDPara[itmpChn].RuleLine[j + 1].EndX = stFDPara[itmpChn].RuleLine[j].EndX;
										stFDPara[itmpChn].RuleLine[j + 1].EndY = stFDPara[itmpChn].RuleLine[j].EndY;
										stFDPara[itmpChn].RuleLine[j + 2].StartX = stFDPara[itmpChn].RuleLine[j].EndX;
										stFDPara[itmpChn].RuleLine[j + 2].StartY = stFDPara[itmpChn].RuleLine[j].EndY;
										stFDPara[itmpChn].RuleLine[j + 2].EndX = stFDPara[itmpChn].RuleLine[j].EndX;
										stFDPara[itmpChn].RuleLine[j + 2].EndY = stFDPara[itmpChn].RuleLine[j].EndY;
									}
								}
							}
						}
					}
					
					
					if (cltmpVal1.HasMember("RuleSwitch") && cltmpVal1["RuleSwitch"].IsInt())
					{
						stFDPara[itmpChn].RuleSwitch = cltmpVal1["RuleSwitch"].GetInt();
					}

					if (cltmpVal1.HasMember("NewRuleType") && cltmpVal1["NewRuleType"].IsInt())
					{
						stFDPara[itmpChn].RuleType = cltmpVal1["NewRuleType"].GetInt();
					}

					if (cltmpVal1.HasMember("Sensitive") && cltmpVal1["Sensitive"].IsInt())
					{
						stFDPara[itmpChn].Sensitive = cltmpVal1["Sensitive"].GetInt();
					}

					if (cltmpVal1.HasMember("IVALines") && cltmpVal1["IVALines"].IsInt())
					{
						stFDPara[itmpChn].IVALines = cltmpVal1["IVALines"].GetInt();
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
					{
						stFDPara[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();
					}

					if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
					{
						stFDPara[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();
					}

					if (cltmpVal1.HasMember("AlarmOut") && cltmpVal1["AlarmOut"].IsInt())
					{
						stFDPara[itmpChn].AlarmOutManager = cltmpVal1["AlarmOut"].GetInt();
					}

					if (cltmpVal1.HasMember("SendEmail") && cltmpVal1["SendEmail"].IsInt())
					{
						stFDPara[itmpChn].EmailLink = cltmpVal1["SendEmail"].GetInt();
					}

					if (cltmpVal1.HasMember("Record") && cltmpVal1["Record"].IsInt())
					{
						stFDPara[itmpChn].RecordSwitch = cltmpVal1["Record"].GetInt();
					}

					if (cltmpVal1.HasMember("FtpLink") && cltmpVal1["FtpLink"].IsInt())
					{
						stFDPara[itmpChn].FtpUploadSwitch = cltmpVal1["FtpLink"].GetInt();
					}

					if (cltmpVal1.HasMember("CloudPicUpload") && cltmpVal1["CloudPicUpload"].IsInt())
					{
						stFDPara[itmpChn].CloudSwitch = cltmpVal1["CloudPicUpload"].GetInt();
					}

					if (cltmpVal1.HasMember("PushSwitch") && cltmpVal1["PushSwitch"].IsInt())
					{
						stFDPara[itmpChn].PushSwitch = cltmpVal1["PushSwitch"].GetInt();
					}
				}
			}
		}

		if (0 != memcmp(stFDPara,stFDParaOld,sizeof(stFDPara)))
		{
			if((stFDPara->ChnSwitch != stFDParaOld->ChnSwitch) && (stFDPara->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_DLFD, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());
					
					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setFaceInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDPara, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, &stFDParaOld, &stFDPara);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setFaceInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getCrossCountInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::PDFDCCParam_t* pCcPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_CC);
		const IpcSysJsonPara::PDFDCCParam_t* pCcPara = NULL;
		GetStructPtrM(pCcPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("ChnSwitch", pCcPara->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("ShowChnAlarmFlag", pCcPara->ChnSwitch, cltmpAltor);	
				cltmpVal2.AddMember("SupportChnAlarmFlag", pCcPara->ChnSwitch, cltmpAltor); 
				cltmpVal2.AddMember("Sensitive", pCcPara->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("DrawLineEnable", pCcPara->DrawLineEnable, cltmpAltor);
				cltmpVal2.AddMember("DetectVersion", pIpcJParmManage().getFuncSwitch()->SupportNewAIDetectType, cltmpAltor);
				cltmpVal2.AddMember("CCRuleType", pCcPara->cc.CCRuleType, cltmpAltor);
				cltmpVal2.AddMember("AlarmNum", pCcPara->cc.AlarmNum, cltmpAltor);

				/* Time */
				{
					hl::json::Value cltmpVal3(hl::json::kObjectType);
					cltmpVal3.AddMember("Hour", pCcPara->cc.stStart.Hour, cltmpAltor);
					cltmpVal3.AddMember("Minute", pCcPara->cc.stStart.Minute, cltmpAltor);
					cltmpVal3.AddMember("Second", pCcPara->cc.stStart.Second, cltmpAltor);
					cltmpVal2.AddMember("StartTime", cltmpVal3, cltmpAltor);					
				}
				
				{
					hl::json::Value cltmpVal3(hl::json::kObjectType);
					cltmpVal3.AddMember("Hour", pCcPara->cc.stEnd.Hour, cltmpAltor);
					cltmpVal3.AddMember("Minute", pCcPara->cc.stEnd.Minute, cltmpAltor);
					cltmpVal3.AddMember("Second", pCcPara->cc.stEnd.Second, cltmpAltor);
					cltmpVal2.AddMember("EndTime", cltmpVal3, cltmpAltor);					
				}

				cltmpVal2.AddMember("RuleSwitch", pCcPara->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("NewRuleType", pCcPara->RuleTypeAdd, cltmpAltor);

				/* Pos */
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for (RS_U32 j = 0; j < 32; j++)
					{
						hl::json::Value cltmpVal4(hl::json::kObjectType);
						
						{
							cltmpVal4.AddMember("x1", pCcPara->RuleLine[j].StartX, cltmpAltor);
							cltmpVal4.AddMember("y1", pCcPara->RuleLine[j].StartY, cltmpAltor);
							cltmpVal4.AddMember("x2", pCcPara->RuleLine[j].EndX, cltmpAltor);
							cltmpVal4.AddMember("y2", pCcPara->RuleLine[j].EndY, cltmpAltor);
						}

						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}

					cltmpVal2.AddMember("RuleLine", cltmpVal3, cltmpAltor);
				}

				cltmpVal2.AddMember("IVALines", pCcPara->IVALines, cltmpAltor);
				cltmpVal2.AddMember("RuleScene",pCcPara->Scene, cltmpAltor);
				cltmpVal2.AddMember("SnapInterval", pCcPara->SnapInterval, cltmpAltor);
				cltmpVal2.AddMember("SnapModel", 0, cltmpAltor);
				cltmpVal2.AddMember("SnapFrameNum", 0, cltmpAltor);
				cltmpVal2.AddMember("DetectType", 0, cltmpAltor);
				cltmpVal2.AddMember("MotionDet", 0, cltmpAltor);
				cltmpVal2.AddMember("AIChannel", 0, cltmpAltor);
				cltmpVal2.AddMember("MinPixel", 0, cltmpAltor);
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("AlarmOutTime", pCcPara->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("RecordDelayTime",pCcPara->RecordDelayTime, cltmpAltor);
				cltmpVal2.AddMember("AlarmOut", pCcPara->AlarmOutManager, cltmpAltor);
				cltmpVal2.AddMember("SendEmail", pCcPara->EmailLink, cltmpAltor);
				cltmpVal2.AddMember("Record",  pCcPara->RecordSwitch, cltmpAltor);
				
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for(RS_S32 mj = 0; mj < MAX_CHN_NUM; mj++)
					{
						int tmp = CHK_BIT_BYTE(&pCcPara->AlarmOutManager, mj);
						cltmpVal3.PushBack(tmp, cltmpAltor);
					}

					cltmpVal2.AddMember("AlarmOutManager", cltmpVal3, cltmpAltor);
				}

				cltmpVal2.AddMember("BuzzerMooTime", 0, cltmpAltor);
				cltmpVal2.AddMember("ShowMessage", 1, cltmpAltor);
				cltmpVal2.AddMember("FullScreen", 0, cltmpAltor);
				cltmpVal2.AddMember("FtpLink",	pCcPara->FtpUploadSwitch, cltmpAltor);
				cltmpVal2.AddMember("FtpVideoLink", 0, cltmpAltor);
				cltmpVal2.AddMember("CloudPicUpload", pCcPara->CloudSwitch, cltmpAltor);
				cltmpVal2.AddMember("CloudVideoUpload",  0, cltmpAltor);
				cltmpVal2.AddMember("PushSwitch",  pCcPara->PushSwitch, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel", 0, cltmpAltor);
				cltmpVal2.AddMember("RecordChannel_EX", 0, cltmpAltor);
			}
		
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getCrossCountInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setCrossCountInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setCrossCountInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::PDFDCCParam_t stCcPara[MAX_CHN_NUM],stCcParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCcPara);
		rs_memcpy_s(stCcParaOld, sizeof(IpcSysJsonPara::PDFDCCParam_t), stCcPara, MAX_CHN_NUM*sizeof(IpcSysJsonPara::PDFDCCParam_t));

		IpcSysJsonPara::OSDParam_t stOsdPara[MAX_CHN_NUM][MAX_OSD_NUM], stOsdParaOld[MAX_CHN_NUM][MAX_OSD_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdPara);
		rs_memcpy_s(stOsdParaOld, sizeof(IpcSysJsonPara::OSDParam_t), stOsdPara, sizeof(IpcSysJsonPara::OSDParam_t));

		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stCcPara[itmpChn].ChnSwitch = cltmpVal1["ChnSwitch"].GetInt();
					}
					#ifdef _SDK_SC338Q_64M_
					if(stCcPara[itmpChn].ChnSwitch && judgeVirtualframeOpen(0))
					{
						return;
					}
					#endif

					if(cltmpVal1.HasMember("ShowChnAlarmFlag") && cltmpVal1["ShowChnAlarmFlag"].IsInt())	
					{
						stOsdPara[itmpChn][OSD_CHN_ALARM].OSDSwitch = cltmpVal1["ShowChnAlarmFlag"].GetInt();
					}

					if (cltmpVal1.HasMember("Sensitive") && cltmpVal1["Sensitive"].IsInt())
					{
						stCcPara[itmpChn].Sensitive = cltmpVal1["Sensitive"].GetInt();
					}

					if (cltmpVal1.HasMember("DrawLineEnable") && cltmpVal1["DrawLineEnable"].IsInt())
					{
						stCcPara[itmpChn].DrawLineEnable = cltmpVal1["DrawLineEnable"].GetInt();
					}

					if (cltmpVal1.HasMember("CCRuleType") && cltmpVal1["CCRuleType"].IsInt())
					{
						stCcPara[itmpChn].cc.CCRuleType = cltmpVal1["CCRuleType"].GetInt();
					}

					if (cltmpVal1.HasMember("AlarmNum") && cltmpVal1["AlarmNum"].IsInt())
					{
						stCcPara[itmpChn].cc.AlarmNum = cltmpVal1["AlarmNum"].GetInt();
					}

					/* Time */
					{
						if (cltmpVal1.HasMember("StartTime"))
						{
							const hl::json::Value &cltmpVal2 = cltmpVal1["StartTime"];
							
							if(cltmpVal2.IsObject())
							{
								if (cltmpVal2.HasMember("Hour") && cltmpVal2["Hour"].IsInt())
								{
									stCcPara[itmpChn].cc.stStart.Hour = cltmpVal2["Hour"].GetInt();
								}
								
								if (cltmpVal2.HasMember("Minute") && cltmpVal2["Minute"].IsInt())
								{
									stCcPara[itmpChn].cc.stStart.Minute = cltmpVal2["Minute"].GetInt();
								}
								
								if (cltmpVal2.HasMember("Second") && cltmpVal2["Second"].IsInt())
								{
									stCcPara[itmpChn].cc.stStart.Second = cltmpVal2["Second"].GetInt();
								}
							}
						}
						
						if (cltmpVal1.HasMember("EndTime"))
						{
							const hl::json::Value &cltmpVal2 = cltmpVal1["EndTime"];
							
							if(cltmpVal2.IsObject())
							{
								if (cltmpVal2.HasMember("Hour") && cltmpVal2["Hour"].IsInt())
								{
									stCcPara[itmpChn].cc.stEnd.Hour = cltmpVal2["Hour"].GetInt();
								}
								
								if (cltmpVal2.HasMember("Minute") && cltmpVal2["Minute"].IsInt())
								{
									stCcPara[itmpChn].cc.stEnd.Minute = cltmpVal2["Minute"].GetInt();
								}
								
								if (cltmpVal2.HasMember("Second") && cltmpVal2["Second"].IsInt())
								{
									stCcPara[itmpChn].cc.stEnd.Second = cltmpVal2["Second"].GetInt();
								}
							}
						}

						if (IsTimeSetInvalid(stCcPara[itmpChn].cc.stStart, stCcPara[itmpChn].cc.stEnd))  //CC start time < endtime
						{
							respond_lock lock(m_stRespondLock);
							NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setCrossCountInfo", NULL};
							m_ltNetRespond.push_back(sttmpNetRes);
							return;
						}
					}

					if (cltmpVal1.HasMember("RuleSwitch") && cltmpVal1["RuleSwitch"].IsInt())
					{
						stCcPara[itmpChn].RuleSwitch = cltmpVal1["RuleSwitch"].GetInt();
					}

					if (cltmpVal1.HasMember("NewRuleType") && cltmpVal1["NewRuleType"].IsInt())
					{
						stCcPara[itmpChn].RuleTypeAdd = cltmpVal1["NewRuleType"].GetInt();
					}

					/* Pos */
					if (cltmpVal1.HasMember("RuleLine"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["RuleLine"];
						
						if (cltmpVal2.IsArray())
						{
							for (RS_U32 j = 0;
								 (j < cltmpVal2.Size()) && (j < sizeof(stCcPara[itmpChn].RuleLine) / sizeof(Line_t));
								 j++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[j];
								
								if (cltmpVal3.IsObject())
								{
									if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
									{
										stCcPara[itmpChn].RuleLine[j].StartX = cltmpVal3["x1"].GetInt();
									}

									if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
									{
										stCcPara[itmpChn].RuleLine[j].StartY = cltmpVal3["y1"].GetInt();
									}

									if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
									{
										stCcPara[itmpChn].RuleLine[j].EndX = cltmpVal3["x2"].GetInt();
									}

									if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
									{
										stCcPara[itmpChn].RuleLine[j].EndY = cltmpVal3["y2"].GetInt();
									}
								}
							}
						}
					}

					if (cltmpVal1.HasMember("IVALines") && cltmpVal1["IVALines"].IsInt())
					{
						stCcPara[itmpChn].IVALines = cltmpVal1["IVALines"].GetInt();
					}
					
					if (cltmpVal1.HasMember("SnapInterval") && cltmpVal1["SnapInterval"].IsInt())
					{
						stCcPara[itmpChn].SnapInterval = cltmpVal1["SnapInterval"].GetInt();
					}

					if (cltmpVal1.HasMember("RuleScene") && cltmpVal1["RuleScene"].IsInt())
					{
						stCcPara[itmpChn].Scene = cltmpVal1["RuleScene"].GetInt();
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("AlarmOutTime") && cltmpVal1["AlarmOutTime"].IsInt())
					{
					   stCcPara[itmpChn].AlarmOutTime = cltmpVal1["AlarmOutTime"].GetInt();
					}

					if (cltmpVal1.HasMember("RecordDelayTime") && cltmpVal1["RecordDelayTime"].IsInt())
					{
						stCcPara[itmpChn].RecordDelayTime = cltmpVal1["RecordDelayTime"].GetInt();
					}

					if (cltmpVal1.HasMember("AlarmOut") && cltmpVal1["AlarmOut"].IsInt())
					{
						stCcPara[itmpChn].AlarmOutManager = cltmpVal1["AlarmOut"].GetInt();
					}

					if (cltmpVal1.HasMember("SendEmail") && cltmpVal1["SendEmail"].IsInt())
					{
						stCcPara[itmpChn].EmailLink = cltmpVal1["SendEmail"].GetInt();
					}

					if (cltmpVal1.HasMember("Record") && cltmpVal1["Record"].IsInt())
					{
						stCcPara[itmpChn].RecordSwitch = cltmpVal1["Record"].GetInt();
					}

					if (cltmpVal1.HasMember("FtpLink") && cltmpVal1["FtpLink"].IsInt())
					{
						stCcPara[itmpChn].FtpUploadSwitch = cltmpVal1["FtpLink"].GetInt();
					}

					if (cltmpVal1.HasMember("CloudPicUpload") && cltmpVal1["CloudPicUpload"].IsInt())
					{
					   stCcPara[itmpChn].CloudSwitch = cltmpVal1["CloudPicUpload"].GetInt();
					}

					if (cltmpVal1.HasMember("PushSwitch") && cltmpVal1["PushSwitch"].IsInt())
					{
						stCcPara[itmpChn].PushSwitch = cltmpVal1["PushSwitch"].GetInt();
					}
				}
			}
		}

		if (0 != memcmp(stCcPara, stCcParaOld, sizeof(stCcPara)))
		{
			if((stCcPara->ChnSwitch != stCcParaOld->ChnSwitch) && (stCcPara->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_CC, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());
					
					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setCrossCountInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return ;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCcPara, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, &stCcParaOld, &stCcPara);

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdPara, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD,&stOsdParaOld,&stOsdPara);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setCrossCountInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
	void NormalJason::getCrowdAreaInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::CDQDParam_t *pstCDParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CDQDParam_t>(IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
		const IpcSysJsonPara::CDQDParam_t* pstCDParam = NULL;
		GetStructPtrM(pstCDParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("switch", pstCDParam->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("sensitivity", pstCDParam->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("iva_lines", pstCDParam->IVALines, cltmpAltor);
				#ifdef _SUPPORT_URMETHTTP_
				cltmpVal2.AddMember("draw_line_enable", pstCDParam->DrawLineEnable, cltmpAltor);
				#endif
				cltmpVal2.AddMember("max_pixel", pstCDParam->MaxPixel, cltmpAltor);
				cltmpVal2.AddMember("min_pixel", pstCDParam->MinPixel, cltmpAltor);
				cltmpVal2.AddMember("max_detection_num", pstCDParam->MaxDetNum, cltmpAltor);
				cltmpVal2.AddMember("rule_switch", pstCDParam->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("rule_switch", pstCDParam->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("detection_range", pstCDParam->Scene, cltmpAltor);

				/* Pos */
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for (RS_U32 j = 0; j < 32; j+=2)
					{
						hl::json::Value cltmpVal4(hl::json::kObjectType);

						cltmpVal4.AddMember("x1", pstCDParam->RuleLine[j].x, cltmpAltor);
						cltmpVal4.AddMember("y1", pstCDParam->RuleLine[j].y, cltmpAltor);
						cltmpVal4.AddMember("x2", pstCDParam->RuleLine[j + 1].x, cltmpAltor);
						cltmpVal4.AddMember("y2", pstCDParam->RuleLine[j + 1].y, cltmpAltor);
						
						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}

					cltmpVal2.AddMember("rule_rect", cltmpVal3, cltmpAltor);
				}
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("alarm_out", pstCDParam->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("post_recording",pstCDParam->RecordDelayTime, cltmpAltor);

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					cltmpVal3.PushBack(pstCDParam->AlarmOutManager,cltmpAltor);
					cltmpVal2.AddMember("latch_time", cltmpVal3, cltmpAltor);
				}
				
				cltmpVal2.AddMember("send_email", pstCDParam->EmailLink, cltmpAltor);
				cltmpVal2.AddMember("record_enable",  pstCDParam->RecordSwitch, cltmpAltor);
				cltmpVal2.AddMember("ftp_picture_upload",  pstCDParam->FtpUploadSwitch, cltmpAltor);
				cltmpVal2.AddMember("picture_to_cloud", pstCDParam->CloudSwitch, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("channel_info", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getCrowdAreaInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setCrowdAreaInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setCrowdAreaInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::CDQDParam_t stCDParam[MAX_CHN_NUM] = {0};
		IpcSysJsonPara::CDQDParam_t stCDParamBp[MAX_CHN_NUM] = {0};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam);
		rs_memcpy_s(stCDParamBp, sizeof(stCDParam), stCDParam, sizeof(stCDParam));

		IpcSysJsonPara::OSDParam_t stOsdParam[MAX_CHN_NUM][MAX_OSD_NUM], stOsdParamBp[MAX_CHN_NUM][MAX_OSD_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam);
		rs_memcpy_s(stOsdParamBp, sizeof(stOsdParam), stOsdParam, sizeof(stOsdParam));
		
		if (in.HasMember("channel_info"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["channel_info"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("switch") && cltmpVal1["switch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stCDParam[itmpChn].ChnSwitch = cltmpVal1["switch"].GetInt();

						stOsdParam[itmpChn][OSD_CHN_ALARM].OSDSwitch = cltmpVal1["switch"].GetInt();
					}
					#ifdef _SDK_SC338Q_64M_
					if(stCDParam[itmpChn].ChnSwitch && judgeVirtualframeOpen(0))
					{
						return;
					}
					#endif

					if (cltmpVal1.HasMember("sensitivity") && cltmpVal1["sensitivity"].IsInt())
					{
						stCDParam[itmpChn].Sensitive = cltmpVal1["sensitivity"].GetInt();
					}

					if (cltmpVal1.HasMember("iva_lines") && cltmpVal1["iva_lines"].IsInt())
					{
						stCDParam[itmpChn].IVALines = cltmpVal1["iva_lines"].GetInt();
					}
					#ifdef _SUPPORT_URMETHTTP_
					if (cltmpVal1.HasMember("draw_line_enable") && cltmpVal1["draw_line_enable"].IsInt())
					{
						stCDParam[itmpChn].DrawLineEnable = cltmpVal1["draw_line_enable"].GetInt();
					}
					#endif
					if (cltmpVal1.HasMember("max_pixel") && cltmpVal1["max_pixel"].IsInt())
					{
						stCDParam[itmpChn].MaxPixel = cltmpVal1["max_pixel"].GetInt();
					}

					if (cltmpVal1.HasMember("min_pixel") && cltmpVal1["min_pixel"].IsInt())
					{
						stCDParam[itmpChn].MinPixel = cltmpVal1["min_pixel"].GetInt();
					}

					if (cltmpVal1.HasMember("max_detection_num") && cltmpVal1["max_detection_num"].IsInt())
					{
						stCDParam[itmpChn].MaxDetNum = cltmpVal1["max_detection_num"].GetInt();
					}

					if (cltmpVal1.HasMember("rule_switch") && cltmpVal1["rule_switch"].IsInt())
					{
						stCDParam[itmpChn].RuleSwitch = cltmpVal1["rule_switch"].GetInt();
					}

					if (cltmpVal1.HasMember("detection_range") && cltmpVal1["detection_range"].IsInt())
					{
						stCDParam[itmpChn].Scene = cltmpVal1["detection_range"].GetInt();
					}

					/* Pos */
					if (cltmpVal1.HasMember("rule_rect"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["rule_rect"];
						
						if (cltmpVal2.IsArray())
						{
							for (RS_U32 j = 0; (j < cltmpVal2.Size()) && (j < 16); j++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[j];
								
								if (cltmpVal3.IsObject())
								{
									if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
									{
										stCDParam[itmpChn].RuleLine[j * 2].x = cltmpVal3["x1"].GetInt();
									}

									if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
									{
										stCDParam[itmpChn].RuleLine[j * 2].y = cltmpVal3["y1"].GetInt();
									}

									if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
									{
										stCDParam[itmpChn].RuleLine[j * 2 + 1].x = cltmpVal3["x2"].GetInt();
									}

									if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
									{
										stCDParam[itmpChn].RuleLine[j * 2 + 1].y = cltmpVal3["y2"].GetInt();
									}
								}
							}
						}
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("latch_time") && cltmpVal1["latch_time"].IsInt())
					{
					   stCDParam[itmpChn].AlarmOutTime = cltmpVal1["latch_time"].GetInt();
					}

					if (cltmpVal1.HasMember("post_recording") && cltmpVal1["post_recording"].IsInt())
					{
						stCDParam[itmpChn].RecordDelayTime = cltmpVal1["post_recording"].GetInt();
					}

					if (cltmpVal1.HasMember("alarm_out"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["alarm_out"];
						
						if (cltmpVal2.IsArray())
						{
							for(RS_U32 i = 0;i < cltmpVal2.Size();i++)
							{
								if (cltmpVal2[i].IsInt())
								{
									if(i == 0)
									{
										stCDParam[itmpChn].AlarmOutManager = cltmpVal2[i].GetInt();
									}
								}
							}

						}
					}

					if (cltmpVal1.HasMember("send_email") && cltmpVal1["send_email"].IsInt())
					{
						stCDParam[itmpChn].EmailLink = cltmpVal1["send_email"].GetInt();
					}

					if (cltmpVal1.HasMember("record_enable") && cltmpVal1["record_enable"].IsInt())
					{
						stCDParam[itmpChn].RecordSwitch = cltmpVal1["record_enable"].GetInt();
					}

					if (cltmpVal1.HasMember("ftp_picture_upload") && cltmpVal1["ftp_picture_upload"].IsInt())
					{
						stCDParam[itmpChn].FtpUploadSwitch = cltmpVal1["ftp_picture_upload"].GetInt();
					}

					if (cltmpVal1.HasMember("picture_to_cloud") && cltmpVal1["picture_to_cloud"].IsInt())
					{
					   stCDParam[itmpChn].CloudSwitch = cltmpVal1["picture_to_cloud"].GetInt();
					}
				}
			}
		}

		if (0 != memcmp(stCDParam, stCDParamBp,sizeof(stCDParam)))
		{
			if((stCDParam->ChnSwitch != stCDParamBp->ChnSwitch) && (stCDParam->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_CD, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());

					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					respond_lock lock(m_stRespondLock);
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setCrowdAreaInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return ;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParamBp, stCDParam);

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, &stOsdParamBp, &stOsdParam);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setCrowdAreaInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	
	void NormalJason::getCrowdQueInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::CDQDParam_t *pstQDParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CDQDParam_t>(IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
		const IpcSysJsonPara::CDQDParam_t* pstQDParam = NULL;
		GetStructPtrM(pstQDParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
		
		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("switch", pstQDParam->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("sensitivity", pstQDParam->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("iva_lines", pstQDParam->IVALines, cltmpAltor);
				#ifdef _SUPPORT_URMETHTTP_
				cltmpVal2.AddMember("draw_line_enable", pstQDParam->DrawLineEnable, cltmpAltor);
				#endif
				cltmpVal2.AddMember("max_pixel", pstQDParam->MaxPixel, cltmpAltor);
				cltmpVal2.AddMember("min_pixel", pstQDParam->MinPixel, cltmpAltor);
				cltmpVal2.AddMember("max_detection_num", pstQDParam->MaxDetNum, cltmpAltor);
				cltmpVal2.AddMember("max_pro_time", pstQDParam->MaxProTime, cltmpAltor);
				cltmpVal2.AddMember("rule_switch", pstQDParam->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("detection_range", pstQDParam->Scene, cltmpAltor);

				/* Pos */
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for (RS_U32 j = 0; j < 32; j+=2)
					{
						hl::json::Value cltmpVal4(hl::json::kObjectType);

						cltmpVal4.AddMember("x1", pstQDParam->RuleLine[j].x, cltmpAltor);
						cltmpVal4.AddMember("y1", pstQDParam->RuleLine[j].y, cltmpAltor);
						cltmpVal4.AddMember("x2", pstQDParam->RuleLine[j + 1].x, cltmpAltor);
						cltmpVal4.AddMember("y2", pstQDParam->RuleLine[j + 1].y, cltmpAltor);
						
						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}

					cltmpVal2.AddMember("rule_rect", cltmpVal3, cltmpAltor);
				}
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("alarm_out", pstQDParam->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("post_recording",pstQDParam->RecordDelayTime, cltmpAltor);

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					cltmpVal3.PushBack(pstQDParam->AlarmOutManager,cltmpAltor);
					cltmpVal2.AddMember("latch_time", cltmpVal3, cltmpAltor);
				}
				
				cltmpVal2.AddMember("send_email", pstQDParam->EmailLink, cltmpAltor);
				cltmpVal2.AddMember("record_enable",  pstQDParam->RecordSwitch, cltmpAltor);
				cltmpVal2.AddMember("ftp_picture_upload",  pstQDParam->FtpUploadSwitch, cltmpAltor);
				cltmpVal2.AddMember("picture_to_cloud", pstQDParam->CloudSwitch, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("channel_info", cltmpVal1, cltmpAltor);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getCrowdQueInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setCrowdQueInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setCrowdQueInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::CDQDParam_t stQDParam[MAX_CHN_NUM] = {0};
		IpcSysJsonPara::CDQDParam_t stQDParamBp[MAX_CHN_NUM] = {0};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam);
		rs_memcpy_s(stQDParamBp, sizeof(stQDParam), stQDParam, sizeof(stQDParam));

		IpcSysJsonPara::OSDParam_t stOsdParam[MAX_CHN_NUM][MAX_OSD_NUM], stOsdParamBp[MAX_CHN_NUM][MAX_OSD_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam);
		rs_memcpy_s(stOsdParamBp, sizeof(stOsdParam), stOsdParam, sizeof(stOsdParam));
		
		if (in.HasMember("channel_info"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["channel_info"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("switch") && cltmpVal1["switch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stQDParam[itmpChn].ChnSwitch = cltmpVal1["switch"].GetInt();

						stOsdParam[itmpChn][OSD_CHN_ALARM].OSDSwitch = cltmpVal1["switch"].GetInt();
					}
					#ifdef _SDK_SC338Q_64M_
					if(stQDParam[itmpChn].ChnSwitch && judgeVirtualframeOpen(0))
					{
						return;
					}
					#endif

					if (cltmpVal1.HasMember("sensitivity") && cltmpVal1["sensitivity"].IsInt())
					{
						stQDParam[itmpChn].Sensitive = cltmpVal1["sensitivity"].GetInt();
					}

					if (cltmpVal1.HasMember("iva_lines") && cltmpVal1["iva_lines"].IsInt())
					{
						stQDParam[itmpChn].IVALines = cltmpVal1["iva_lines"].GetInt();
					}
					#ifdef _SUPPORT_URMETHTTP_
					if (cltmpVal1.HasMember("draw_line_enable") && cltmpVal1["draw_line_enable"].IsInt())
					{
						stQDParam[itmpChn].DrawLineEnable = cltmpVal1["draw_line_enable"].GetInt();
					}
					#endif
					if (cltmpVal1.HasMember("max_pixel") && cltmpVal1["max_pixel"].IsInt())
					{
						stQDParam[itmpChn].MaxPixel = cltmpVal1["max_pixel"].GetInt();
					}

					if (cltmpVal1.HasMember("min_pixel") && cltmpVal1["min_pixel"].IsInt())
					{
						stQDParam[itmpChn].MinPixel = cltmpVal1["min_pixel"].GetInt();
					}

					if (cltmpVal1.HasMember("max_detection_num") && cltmpVal1["max_detection_num"].IsInt())
					{
						stQDParam[itmpChn].MaxDetNum = cltmpVal1["max_detection_num"].GetInt();
					}

					if (cltmpVal1.HasMember("max_pro_time") && cltmpVal1["max_pro_time"].IsInt())
					{
						stQDParam[itmpChn].MaxProTime = cltmpVal1["max_pro_time"].GetInt();
					}

					if (cltmpVal1.HasMember("rule_switch") && cltmpVal1["rule_switch"].IsInt())
					{
						stQDParam[itmpChn].RuleSwitch = cltmpVal1["rule_switch"].GetInt();
					}

					if (cltmpVal1.HasMember("detection_range") && cltmpVal1["detection_range"].IsInt())
					{
						stQDParam[itmpChn].Scene = cltmpVal1["detection_range"].GetInt();
					}

					/* Pos */
					if (cltmpVal1.HasMember("rule_rect"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["rule_rect"];
						
						if (cltmpVal2.IsArray())
						{
							for (RS_U32 j = 0; (j < cltmpVal2.Size()) && (j < 16); j++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[j];
								
								if (cltmpVal3.IsObject())
								{
									if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
									{
										stQDParam[itmpChn].RuleLine[j * 2].x = cltmpVal3["x1"].GetInt();
									}

									if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
									{
										stQDParam[itmpChn].RuleLine[j * 2].y = cltmpVal3["y1"].GetInt();
									}

									if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
									{
										stQDParam[itmpChn].RuleLine[j * 2 + 1].x = cltmpVal3["x2"].GetInt();
									}

									if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
									{
										stQDParam[itmpChn].RuleLine[j * 2 + 1].y = cltmpVal3["y2"].GetInt();
									}
								}
							}
						}
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("latch_time") && cltmpVal1["latch_time"].IsInt())
					{
					   stQDParam[itmpChn].AlarmOutTime = cltmpVal1["latch_time"].GetInt();
					}

					if (cltmpVal1.HasMember("post_recording") && cltmpVal1["post_recording"].IsInt())
					{
						stQDParam[itmpChn].RecordDelayTime = cltmpVal1["post_recording"].GetInt();
					}

					if (cltmpVal1.HasMember("alarm_out"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["alarm_out"];
						
						if (cltmpVal2.IsArray())
						{
							for(RS_U32 i = 0;i < cltmpVal2.Size();i++)
							{
								if (cltmpVal2[i].IsInt())
								{
									if(i == 0)
									{
										stQDParam[itmpChn].AlarmOutManager = cltmpVal2[i].GetInt();
									}
								}
							}

						}
					}

					if (cltmpVal1.HasMember("send_email") && cltmpVal1["send_email"].IsInt())
					{
						stQDParam[itmpChn].EmailLink = cltmpVal1["send_email"].GetInt();
					}

					if (cltmpVal1.HasMember("record_enable") && cltmpVal1["record_enable"].IsInt())
					{
						stQDParam[itmpChn].RecordSwitch = cltmpVal1["record_enable"].GetInt();
					}

					if (cltmpVal1.HasMember("ftp_picture_upload") && cltmpVal1["ftp_picture_upload"].IsInt())
					{
						stQDParam[itmpChn].FtpUploadSwitch = cltmpVal1["ftp_picture_upload"].GetInt();
					}

					if (cltmpVal1.HasMember("picture_to_cloud") && cltmpVal1["picture_to_cloud"].IsInt())
					{
					   stQDParam[itmpChn].CloudSwitch = cltmpVal1["picture_to_cloud"].GetInt();
					}
				}
			}
		}

		if (0 != memcmp(stQDParam, stQDParamBp,sizeof(stQDParam)))
		{
			if((stQDParam->ChnSwitch != stQDParamBp->ChnSwitch) && (stQDParam->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_QD, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());

					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					respond_lock lock(m_stRespondLock);
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setCrowdQueInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return ;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParamBp, stQDParam);

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, &stOsdParamBp, &stOsdParam);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setCrowdQueInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)
	void NormalJason::getLicensePlateInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
        if(CIntelligent::Instance()->IsChnSupportIntType(0, E_INT_CONTROL_LPD))
		{
			return;
		}
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::LPDParam_t *pstLPDParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::LPDParam_t>(IpcSysJsonPara::TYPE_ALARM_LPD);
		const IpcSysJsonPara::LPDParam_t* pstLPDParam = NULL;
		GetStructPtrM(pstLPDParam, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("switch", pstLPDParam->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("sensitivity", pstLPDParam->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("iva_lines", pstLPDParam->DrawLineSwitch, cltmpAltor);
				cltmpVal2.AddMember("snap_mode", pstLPDParam->SnapModel, cltmpAltor);
				cltmpVal2.AddMember("snap_num", pstLPDParam->SnapFrameNum, cltmpAltor);
				cltmpVal2.AddMember("snap_frequency", pstLPDParam->SnapInterval, cltmpAltor);
				cltmpVal2.AddMember("max_pixel", pstLPDParam->MaxPixel, cltmpAltor);
				cltmpVal2.AddMember("min_pixel", pstLPDParam->MinPixel, cltmpAltor);
				cltmpVal2.AddMember("rule_switch", pstLPDParam->RuleSwitch, cltmpAltor);
				cltmpVal2.AddMember("detection_mode", pstLPDParam->DetectMode, cltmpAltor);
				cltmpVal2.AddMember("detection_range", pstLPDParam->DetectRange, cltmpAltor);
				cltmpVal2.AddMember("detection_type", pstLPDParam->DetectType, cltmpAltor);
				/* Pos */
				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					
					for (RS_U32 j = 0; j < 16; j+=2)
					{
						hl::json::Value cltmpVal4(hl::json::kObjectType);

						cltmpVal4.AddMember("x1", pstLPDParam->RuleLine[j].x, cltmpAltor);
						cltmpVal4.AddMember("y1", pstLPDParam->RuleLine[j].y, cltmpAltor);
						cltmpVal4.AddMember("x2", pstLPDParam->RuleLine[j + 1].x, cltmpAltor);
						cltmpVal4.AddMember("y2", pstLPDParam->RuleLine[j + 1].y, cltmpAltor);
						
						cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
					}

					cltmpVal2.AddMember("rule_rect", cltmpVal3, cltmpAltor);
				}
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("alarm_out", pstLPDParam->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("post_recording",pstLPDParam->RecordDelayTime, cltmpAltor);

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					cltmpVal3.PushBack(pstLPDParam->AlarmOutManager,cltmpAltor);
					cltmpVal2.AddMember("latch_time", cltmpVal3, cltmpAltor);
				}
				
				cltmpVal2.AddMember("send_email", pstLPDParam->EmailSwitch, cltmpAltor);
				cltmpVal2.AddMember("record_enable",  pstLPDParam->RecordSwitch, cltmpAltor);
				cltmpVal2.AddMember("ftp_picture_upload",  pstLPDParam->FtpPicSwitch, cltmpAltor);
				cltmpVal2.AddMember("picture_to_cloud", pstLPDParam->CloudPicSwitch, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("channel_info", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getLicensePlateInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setLicensePlateInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
        if(CIntelligent::Instance()->IsChnSupportIntType(0, E_INT_CONTROL_LPD))
		{
			return;
		}
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());

		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setLicensePlateInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM] = {0};
		IpcSysJsonPara::LPDParam_t stLPDParamBp[MAX_CHN_NUM] = {0};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
		rs_memcpy_s(stLPDParamBp, sizeof(stLPDParam), stLPDParam, sizeof(stLPDParam));

		if (in.HasMember("channel_info"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["channel_info"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("switch") && cltmpVal1["switch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stLPDParam[itmpChn].ChnSwitch = cltmpVal1["switch"].GetInt();
					}

					if (cltmpVal1.HasMember("sensitivity") && cltmpVal1["sensitivity"].IsInt())
					{
						stLPDParam[itmpChn].Sensitive = cltmpVal1["sensitivity"].GetInt();
					}

					if (cltmpVal1.HasMember("iva_lines") && cltmpVal1["iva_lines"].IsInt())
					{
						stLPDParam[itmpChn].DrawLineSwitch = cltmpVal1["iva_lines"].GetInt();
					}

					if (cltmpVal1.HasMember("snap_mode") && cltmpVal1["snap_mode"].IsInt())
					{
						stLPDParam[itmpChn].SnapModel = cltmpVal1["snap_mode"].GetInt();
					}

					if (cltmpVal1.HasMember("snap_num") && cltmpVal1["snap_num"].IsInt())
					{
						stLPDParam[itmpChn].SnapFrameNum = cltmpVal1["snap_num"].GetInt();
					}

					if (cltmpVal1.HasMember("snap_frequency") && cltmpVal1["snap_frequency"].IsInt())
					{
						stLPDParam[itmpChn].SnapInterval = cltmpVal1["snap_frequency"].GetInt();
					}

					if (cltmpVal1.HasMember("max_pixel") && cltmpVal1["max_pixel"].IsInt())
					{
						stLPDParam[itmpChn].MaxPixel = cltmpVal1["max_pixel"].GetInt();
					}

					if (cltmpVal1.HasMember("min_pixel") && cltmpVal1["min_pixel"].IsInt())
					{
						stLPDParam[itmpChn].MinPixel = cltmpVal1["min_pixel"].GetInt();
					}

					
					if (cltmpVal1.HasMember("rule_switch") && cltmpVal1["rule_switch"].IsInt())
					{
						stLPDParam[itmpChn].RuleSwitch = cltmpVal1["rule_switch"].GetInt();
					}

					if (cltmpVal1.HasMember("detection_mode") && cltmpVal1["detection_mode"].IsInt())
					{
						stLPDParam[itmpChn].DetectMode = cltmpVal1["detection_mode"].GetInt();
					}

					if (cltmpVal1.HasMember("detection_range") && cltmpVal1["detection_range"].IsInt())
					{
						stLPDParam[itmpChn].DetectRange = cltmpVal1["detection_range"].GetInt();
					}

					if (cltmpVal1.HasMember("detection_type") && cltmpVal1["detection_type"].IsInt())
					{
						stLPDParam[itmpChn].DetectType = cltmpVal1["detection_type"].GetInt();
					}

					/* Pos */
					if (cltmpVal1.HasMember("rule_rect"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["rule_rect"];
						
						if (cltmpVal2.IsArray())
						{
							for (RS_U32 j = 0; (j < cltmpVal2.Size()) && (j < 8); j++)
							{
								const hl::json::Value &cltmpVal3 = cltmpVal2[j];
								
								if (cltmpVal3.IsObject() && j <= 1)
								{
									if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
									{
										stLPDParam[itmpChn].RuleLine[j * 2].x = cltmpVal3["x1"].GetInt();
									}

									if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
									{
										stLPDParam[itmpChn].RuleLine[j * 2].y = cltmpVal3["y1"].GetInt();
									}

									if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
									{
										stLPDParam[itmpChn].RuleLine[j * 2 + 1].x = cltmpVal3["x2"].GetInt();
									}

									if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
									{
										stLPDParam[itmpChn].RuleLine[j * 2 + 1].y = cltmpVal3["y2"].GetInt();
									}

									if(j == 1)
									{
										stLPDParam[itmpChn].RuleLine[j * 2 + 2].x = stLPDParam[itmpChn].RuleLine[j * 2 + 1].x;
										stLPDParam[itmpChn].RuleLine[j * 2 + 2].y = stLPDParam[itmpChn].RuleLine[j * 2 + 1].y;
										stLPDParam[itmpChn].RuleLine[j * 2 + 3].x = stLPDParam[itmpChn].RuleLine[j * 2 + 1].x;
										stLPDParam[itmpChn].RuleLine[j * 2 + 3].y = stLPDParam[itmpChn].RuleLine[j * 2 + 1].y;
										stLPDParam[itmpChn].RuleLine[j * 2 + 4].x = stLPDParam[itmpChn].RuleLine[j * 2 + 1].x;
										stLPDParam[itmpChn].RuleLine[j * 2 + 4].y = stLPDParam[itmpChn].RuleLine[j * 2 + 1].y;
										stLPDParam[itmpChn].RuleLine[j * 2 + 5].x = stLPDParam[itmpChn].RuleLine[j * 2 + 1].x;
										stLPDParam[itmpChn].RuleLine[j * 2 + 5].y = stLPDParam[itmpChn].RuleLine[j * 2 + 1].y;
									}
								}
							}
						}
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("latch_time") && cltmpVal1["latch_time"].IsInt())
					{
					   stLPDParam[itmpChn].AlarmOutTime = cltmpVal1["latch_time"].GetInt();
					}

					if (cltmpVal1.HasMember("post_recording") && cltmpVal1["post_recording"].IsInt())
					{
						stLPDParam[itmpChn].RecordDelayTime = cltmpVal1["post_recording"].GetInt();
					}

					if (cltmpVal1.HasMember("alarm_out"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["alarm_out"];
						
						if (cltmpVal2.IsArray())
						{
							for(RS_U32 i = 0;i < cltmpVal2.Size();i++)
							{
								if (cltmpVal2[i].IsInt())
								{
									if(i == 0)
									{
										stLPDParam[itmpChn].AlarmOutManager = cltmpVal2[i].GetInt();
									}
								}
							}

						}
					}

					if (cltmpVal1.HasMember("send_email") && cltmpVal1["send_email"].IsInt())
					{
						stLPDParam[itmpChn].EmailSwitch = cltmpVal1["send_email"].GetInt();
					}

					if (cltmpVal1.HasMember("record_enable") && cltmpVal1["record_enable"].IsInt())
					{
						stLPDParam[itmpChn].RecordSwitch = cltmpVal1["record_enable"].GetInt();
					}

					if (cltmpVal1.HasMember("ftp_picture_upload") && cltmpVal1["ftp_picture_upload"].IsInt())
					{
						stLPDParam[itmpChn].FtpPicSwitch = cltmpVal1["ftp_picture_upload"].GetInt();
					}

					if (cltmpVal1.HasMember("picture_to_cloud") && cltmpVal1["picture_to_cloud"].IsInt())
					{
					   stLPDParam[itmpChn].CloudPicSwitch = cltmpVal1["picture_to_cloud"].GetInt();
					}
				}
			}
		}

		if (0 != memcmp(stLPDParam, stLPDParamBp,sizeof(stLPDParam)))
		{
			if((stLPDParam->ChnSwitch != stLPDParamBp->ChnSwitch) && (stLPDParam->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_LPD, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());

					hl::json::Value cltmpVal(hl::json::kArrayType);
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					respond_lock lock(m_stRespondLock);
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setLicensePlateInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return ;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParamBp, stLPDParam);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setLicensePlateInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
	#endif
#endif

	void NormalJason::cleanIntelligentAnalysisDataHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "cleanIntelligentAnalysisData", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}

		int itmpIntAnalysisType = -1;
		
		if (in.HasMember("IntAnalysisType") && in["IntAnalysisType"].IsInt())
		{
			itmpIntAnalysisType = in["IntAnalysisType"].GetInt();
		}
		
		/*if((itmpIntAnalysisType < ANALYSIS_CC) || (itmpIntAnalysisType >= ANALYSIS_MAX))
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "cleanIntelligentAnalysisData", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}*/
		
		SdkCp::ResetCcResult(0);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "cleanIntelligentAnalysisData", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::getHeatMapInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::HeatMapParam_t* pHeatMapPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HeatMapParam_t>(IpcSysJsonPara::TYPE_ALARM_HEATMAP);
		const IpcSysJsonPara::HeatMapParam_t* pHeatMapPara = NULL;
		GetStructPtrM(pHeatMapPara, IpcSysJsonPara::HeatMapParam_t, IpcSysJsonPara::TYPE_ALARM_HEATMAP);

		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);
			cltmpVal2.AddMember("ChnSwitch", pHeatMapPara->ChnSwitch, cltmpAltor);
			cltmpVal2.AddMember("RuleSwitch", pHeatMapPara->RuleSwitch, cltmpAltor);
			cltmpVal2.AddMember("RuleType", pHeatMapPara->RuleType, cltmpAltor);

			/* Pos */
			{
				hl::json::Value cltmpVal3(hl::json::kArrayType);
				
				for (RS_U32 j = 0; j < 32; j++)
				{
					hl::json::Value cltmpVal4(hl::json::kObjectType);
					
					if (j <= 1)
					{
						cltmpVal4.AddMember("x1", pHeatMapPara->RuleLine[j].StartX, cltmpAltor);
						cltmpVal4.AddMember("y1", pHeatMapPara->RuleLine[j].StartY, cltmpAltor);
						cltmpVal4.AddMember("x2", pHeatMapPara->RuleLine[j].EndX, cltmpAltor);
						cltmpVal4.AddMember("y2", pHeatMapPara->RuleLine[j].EndY, cltmpAltor);
					}
					else
					{
						cltmpVal4.AddMember("x1", 0, cltmpAltor);
						cltmpVal4.AddMember("y1", 0, cltmpAltor);
						cltmpVal4.AddMember("x2", 0, cltmpAltor);
						cltmpVal4.AddMember("y2", 0, cltmpAltor);
					}

					cltmpVal3.PushBack(cltmpVal4, cltmpAltor);
				}

				cltmpVal2.AddMember("RuleLine", cltmpVal3, cltmpAltor);
			}

			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("Channel", cltmpVal1, cltmpAltor);
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getHeatMapInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setHeatMapInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setHeatMapInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::HeatMapParam_t stHeatMapPara[MAX_CHN_NUM], stHeatMapParaBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHeatMapPara);
		rs_memcpy_s(stHeatMapParaBp, sizeof(IpcSysJsonPara::HeatMapParam_t), stHeatMapPara, MAX_CHN_NUM * sizeof(IpcSysJsonPara::HeatMapParam_t));

		if (in.HasMember("Channel"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["Channel"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				if (cltmpVal1.HasMember("ChnSwitch") && cltmpVal1["ChnSwitch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
				{
					stHeatMapPara[itmpChn].ChnSwitch = cltmpVal1["ChnSwitch"].GetInt();
				}

				if (cltmpVal1.HasMember("RuleSwitch") && cltmpVal1["RuleSwitch"].IsInt())

				{
					stHeatMapPara[itmpChn].RuleSwitch = cltmpVal1["RuleSwitch"].GetInt();
				}

				if (cltmpVal1.HasMember("RuleType") && cltmpVal1["RuleType"].IsInt())
				{
					stHeatMapPara[itmpChn].RuleType = cltmpVal1["RuleType"].GetInt();
				}

				/* Pos */
				if (cltmpVal1.HasMember("RuleLine"))
				{
					const hl::json::Value &cltmpVal2 = cltmpVal1["RuleLine"];
					
					if (cltmpVal2.IsArray())
					{
						for (RS_U32 j = 0; (j < cltmpVal2.Size()) && (j < 32); j++)
						{
							const hl::json::Value &cltmpVal3 = cltmpVal2[j];
							
							if (cltmpVal3.IsObject() && j <= 1)
							{
								if (cltmpVal3.HasMember("x1") && cltmpVal3["x1"].IsInt())
								{
									stHeatMapPara[itmpChn].RuleLine[j].StartX = cltmpVal3["x1"].GetInt();
								}

								if (cltmpVal3.HasMember("y1") && cltmpVal3["y1"].IsInt())
								{
									stHeatMapPara[itmpChn].RuleLine[j].StartY = cltmpVal3["y1"].GetInt();
								}

								if (cltmpVal3.HasMember("x2") && cltmpVal3["x2"].IsInt())
								{
									stHeatMapPara[itmpChn].RuleLine[j].EndX = cltmpVal3["x2"].GetInt();
								}

								if (cltmpVal3.HasMember("y2") && cltmpVal3["y2"].IsInt())
								{
									stHeatMapPara[itmpChn].RuleLine[j].EndY = cltmpVal3["y2"].GetInt();
								}

								if(j == 1)
								{
									stHeatMapPara[itmpChn].RuleLine[j + 1].StartX = stHeatMapPara[itmpChn].RuleLine[j].EndX;
									stHeatMapPara[itmpChn].RuleLine[j + 1].StartY = stHeatMapPara[itmpChn].RuleLine[j].EndY;
									stHeatMapPara[itmpChn].RuleLine[j + 1].EndX = stHeatMapPara[itmpChn].RuleLine[j].EndX;
									stHeatMapPara[itmpChn].RuleLine[j + 1].EndY = stHeatMapPara[itmpChn].RuleLine[j].EndY;
									stHeatMapPara[itmpChn].RuleLine[j + 2].StartX = stHeatMapPara[itmpChn].RuleLine[j].EndX;
									stHeatMapPara[itmpChn].RuleLine[j + 2].StartY = stHeatMapPara[itmpChn].RuleLine[j].EndY;
									stHeatMapPara[itmpChn].RuleLine[j + 2].EndX = stHeatMapPara[itmpChn].RuleLine[j].EndX;
									stHeatMapPara[itmpChn].RuleLine[j + 2].EndY = stHeatMapPara[itmpChn].RuleLine[j].EndY;
								}
							}
						}
					}
				}
			}
		}

		if (0 != memcmp(stHeatMapPara, stHeatMapParaBp, sizeof(stHeatMapPara)))
		{
			if((stHeatMapPara->ChnSwitch != stHeatMapParaBp->ChnSwitch) && (stHeatMapPara->ChnSwitch != 0))
			{
				std::map<int, std::vector<std::string>> mapMutualType;
				CIntelligent::Instance()->CheckMutualType(0, E_INT_CONTROL_HEATMAP, mapMutualType);
				if(mapMutualType.size())
				{
					DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");

					spcltmpDom->AddMember("error_code", "illegal_operation", spcltmpDom->GetAllocator());
					spcltmpDom->AddMember("reason", "Illegal Operation, aganist the intelligent mutual exclusion !", spcltmpDom->GetAllocator());
					
					hl::json::Value cltmpVal(hl::json::kArrayType);
					
					for(auto iter = mapMutualType[0].begin(); iter != mapMutualType[0].end(); iter++)
					{
						cltmpVal.PushBack(rapidjson::GenericStringRef<char>(iter->c_str()), spcltmpDom->GetAllocator());
					}
					
					spcltmpDom->AddMember("mutual_array", cltmpVal, spcltmpDom->GetAllocator());
					
					NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setHeatMapInfo", NULL};
					m_ltNetRespond.push_back(sttmpNetRes);
					return;
				}

			#ifdef _SUPPORT_INT_V3_
                CIntelligent::Instance()->HandleIntFps(0);
            #endif
			}
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHeatMapPara, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_HEATMAP, &stHeatMapParaBp, &stHeatMapPara);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setHeatMapInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
#endif

#ifdef _SUPPORT_AUDIODETECTION_
	void NormalJason::getRSDInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		if(!pIpcJParmManage().getFuncSwitch()->SupportRSD)
		{
			DEBUG("Un support RSD");
			return;
		}
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		hl::json::Value cltmpVal1(hl::json::kArrayType);

		//const IpcSysJsonPara::RSDParam_t *pstRSDParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RSDParam_t>(IpcSysJsonPara::TYPE_ALARM_RSD);
		const IpcSysJsonPara::RSDParam_t* pstRSDParam = NULL;
		GetStructPtrM(pstRSDParam, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			hl::json::Value cltmpVal2(hl::json::kObjectType);
			cltmpVal2.AddMember("Channel", i, cltmpAltor);

			/* Channel Page */
			{
				cltmpVal2.AddMember("switch", pstRSDParam->ChnSwitch, cltmpAltor);
				cltmpVal2.AddMember("sensitivity", pstRSDParam->Sensitive, cltmpAltor);
				cltmpVal2.AddMember("detection_type", pstRSDParam->DetectType, cltmpAltor);
			}

			/* Alarm Page */
			{
				cltmpVal2.AddMember("alarm_out", pstRSDParam->AlarmOutTime, cltmpAltor);
				cltmpVal2.AddMember("post_recording",pstRSDParam->RecordDelayTime, cltmpAltor);

				{
					hl::json::Value cltmpVal3(hl::json::kArrayType);
					cltmpVal3.PushBack(pstRSDParam->AlarmOutManager,cltmpAltor);
					cltmpVal2.AddMember("latch_time", cltmpVal3, cltmpAltor);
				}
				
				cltmpVal2.AddMember("send_email", pstRSDParam->EmailSwitch, cltmpAltor);
				cltmpVal2.AddMember("record_enable",  pstRSDParam->RecordSwitch, cltmpAltor);
				cltmpVal2.AddMember("ftp_picture_upload",  pstRSDParam->FtpPicSwitch, cltmpAltor);
				cltmpVal2.AddMember("picture_to_cloud", pstRSDParam->CloudPicSwitch, cltmpAltor);
			}
			
			cltmpVal1.PushBack(cltmpVal2, cltmpAltor);
		}
		
		spcltmpDom->AddMember("channel_info", cltmpVal1, cltmpAltor);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getRSDInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setRSDInfoHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		if(!pIpcJParmManage().getFuncSwitch()->SupportRSD)
		{
			DEBUG("Un support RSD");
			return;
		}
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setRSDInfo", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		
		IpcSysJsonPara::RSDParam_t stRSDParam[MAX_CHN_NUM] = {0};
		IpcSysJsonPara::RSDParam_t stRSDParamBp[MAX_CHN_NUM] = {0};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam);
		rs_memcpy_s(stRSDParamBp, sizeof(stRSDParam), stRSDParam, sizeof(stRSDParam));

		if (in.HasMember("channel_info"))
		{
			hl::json::document cltmpDomSplit;
			cltmpDomSplit.SetArray();
			cltmpDomSplit.CopyFrom(in["channel_info"], cltmpDomSplit.GetAllocator());
			
			for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
			{
				RS_S32 itmpChn = -1;
				const hl::json::Value &cltmpVal1 = cltmpDomSplit[i];
				
				if (cltmpVal1.HasMember("Channel") && cltmpVal1["Channel"].IsInt())
				{
					itmpChn = cltmpVal1["Channel"].GetInt();
				}

				if (-1 == itmpChn || itmpChn >= MAX_CHN_NUM)
				{
					continue;
				}

				/* Channel Page */
				{
					if (cltmpVal1.HasMember("switch") && cltmpVal1["switch"].IsInt() && !MainThread::Instance()->CheckAIFuncSchedule(0))
					{
						stRSDParam[itmpChn].ChnSwitch = cltmpVal1["switch"].GetInt();
					}

					if (cltmpVal1.HasMember("sensitivity") && cltmpVal1["sensitivity"].IsInt())
					{
						stRSDParam[itmpChn].Sensitive = cltmpVal1["sensitivity"].GetInt();
					}

					if (cltmpVal1.HasMember("detection_type") && cltmpVal1["detection_type"].IsInt())
					{
						stRSDParam[itmpChn].DetectType = cltmpVal1["detection_type"].GetInt();
					}
				}

				/* Alarm Page */
				{
					if (cltmpVal1.HasMember("latch_time") && cltmpVal1["latch_time"].IsInt())
					{
					   stRSDParam[itmpChn].AlarmOutTime = cltmpVal1["latch_time"].GetInt();
					}

					if (cltmpVal1.HasMember("post_recording") && cltmpVal1["post_recording"].IsInt())
					{
						stRSDParam[itmpChn].RecordDelayTime = cltmpVal1["post_recording"].GetInt();
					}

					if (cltmpVal1.HasMember("alarm_out"))
					{
						const hl::json::Value &cltmpVal2 = cltmpVal1["alarm_out"];
						
						if (cltmpVal2.IsArray())
						{
							for(RS_U32 i = 0;i < cltmpVal2.Size();i++)
							{
								if (cltmpVal2[i].IsInt())
								{
									if(i == 0)
									{
										stRSDParam[itmpChn].AlarmOutManager = cltmpVal2[i].GetInt();
									}
								}
							}

						}
					}

					if (cltmpVal1.HasMember("send_email") && cltmpVal1["send_email"].IsInt())
					{
						stRSDParam[itmpChn].EmailSwitch = cltmpVal1["send_email"].GetInt();
					}

					if (cltmpVal1.HasMember("record_enable") && cltmpVal1["record_enable"].IsInt())
					{
						stRSDParam[itmpChn].RecordSwitch = cltmpVal1["record_enable"].GetInt();
					}

					if (cltmpVal1.HasMember("ftp_picture_upload") && cltmpVal1["ftp_picture_upload"].IsInt())
					{
						stRSDParam[itmpChn].FtpPicSwitch = cltmpVal1["ftp_picture_upload"].GetInt();
					}

					if (cltmpVal1.HasMember("picture_to_cloud") && cltmpVal1["picture_to_cloud"].IsInt())
					{
					   stRSDParam[itmpChn].CloudPicSwitch = cltmpVal1["picture_to_cloud"].GetInt();
					}
				}
			}
		}

		if (0 != memcmp(stRSDParam, stRSDParamBp,sizeof(stRSDParam)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParamBp, stRSDParam);
		}

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setRSDInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
#endif

#if defined(_SUPPORT_INT_V3_) && (defined(__PLATFORM_NT9852X__) || \
	defined(__PLATFORM_MTK_SSC339G__))
    AiTools::SDocument NormalJasonSession::getImagesFeature(hl::json::Value &jvDat)
    {
        AiTools::SDocument spcltmpDom(createDocument(jvDat));
        hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();

	    if(!jvDat.IsObject() || !jvDat.HasMember("Images")/* || !IntManager::Instance()->check_alg_resource()*/)
	    {
        	DEBUG("image is NULL, or System can not allow analysis ...");
            spcltmpDom->AddMember("Result", 1, allocator);
            return spcltmpDom;
        }

	    hl::json::Value results(hl::json::kArrayType);
	    hl::json::Value features(hl::json::kArrayType);
	    RSList<SharedCArray> ftCaches;

	    const hl::json::Value &images = jvDat["Images"];
	    
	    for (rapidjson::SizeType i = 0; i < images.Size(); i++)
	    {
	        const hl::json::Value &img = images[i];
	        RS_S32 rc = FCRT_CalcFailed;
	        
	        if (img.IsString())
	        {
	            SharedCArray imgData;
	            AiTools::base64Decode(imgData, img.GetString(), img.GetStringLength());

	             
	            SharedCArray ft(AiTools::featureOfImage(imgData));
	            rc = ft.isEmpty() ? FCRT_NoFeature : FCRT_Success;
	            ftCaches.append(AiTools::base64Encode(ft.constData(), ft.size()));
	            SharedCArray &encFt = ftCaches.last();

	            if (encFt.isEmpty())
	            {
	                features.PushBack("", allocator);
	            }
	            else
	            {
                    features.PushBack(hl::json::Value().SetString(encFt.constData(), encFt.size(), allocator).Move(), allocator);
	            }
	        }
	        else
	        {
	            features.PushBack("", allocator);
	        }

	        results.PushBack(rc, allocator);
	    }

        spcltmpDom->AddMember("FeatureVersion", CSdkCp::Ai::GetModelVersion(SdkCp::FR_E), allocator);
	    spcltmpDom->AddMember("Results", results, allocator);
	    spcltmpDom->AddMember("Features", features, allocator);
        spcltmpDom->AddMember("Result", 0, allocator);

        return spcltmpDom;
	}

	void NormalJason::getImagesFeature(boost::shared_ptr<void> p, const hl::json::Value &in, const char *)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &allocator = spcltmpDom->GetAllocator();

	    if(!in.IsObject() || !in.HasMember("Images")/* || !IntManager::Instance()->check_alg_resource()*/)
	    {
            respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "AI_getImagesFeature", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
	        return;
	    }

	    hl::json::Value results(hl::json::kArrayType);
	    hl::json::Value features(hl::json::kArrayType);
	    RSList<SharedCArray> ftCaches;

	    const hl::json::Value &images = in["Images"];
	    
	    for (rapidjson::SizeType i = 0; i < images.Size(); i++)
	    {
	        const hl::json::Value &img = images[i];
	        RS_S32 rc = FCRT_CalcFailed;
	        
	        if (img.IsString())
	        {
	            SharedCArray imgData;
	            AiTools::base64Decode(imgData, img.GetString(), img.GetStringLength());

	             
	            SharedCArray ft(AiTools::featureOfImage(imgData));
	            rc = ft.isEmpty() ? FCRT_NoFeature : FCRT_Success;
	            ftCaches.append(AiTools::base64Encode(ft.constData(), ft.size()));
	            SharedCArray &encFt = ftCaches.last();

	            if (encFt.isEmpty())
	            {
	                features.PushBack("", allocator);
	            }
	            else
	            {
                    features.PushBack(hl::json::Value().SetString(encFt.constData(), encFt.size(), allocator).Move(), allocator);
	            }
	        }
	        else
	        {
	            features.PushBack("", allocator);
	        }

	        results.PushBack(rc, allocator);
	    }
	    
		spcltmpDom->AddMember("FeatureVersion", SdkCp::GetModelVersion(SdkCp::FR_E), allocator);
	    spcltmpDom->AddMember("Results", results, allocator);
	    spcltmpDom->AddMember("Features", features, allocator);

        respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "AI_getImagesFeature", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
#endif
 
	void GetDiskLastEventTime(unsigned int &starttime ,unsigned int &endtime) 
	{
		rec_input_t stRecInput = {0};
		rec_output_event_t output_event;
		record_time_t st_time = {0} , end_time = {0};
		DateTime_t EventStTime = {0}, EventEndTime = {0};
		rs_memset_s(&output_event, sizeof(output_event), 0, sizeof(output_event));
		RS_S32 handle;
		
		get_disk_time(st_time,end_time);
		stRecInput.record_type = REC_OFFLINEALARM;
		stRecInput.data_type	= RFS_DATA_TYPE_REC;
		stRecInput.search_type	= RFS_FIND_BY_EVENT;
		stRecInput.start_time = st_time;
		stRecInput.end_time = end_time;
		stRecInput.chncount = 1;
		RS_S8 chnaddr = 1;
		stRecInput.chnbitaddr = &chnaddr;
		handle = rfs_find_start(&stRecInput, &output_event);
		
		int num = output_event.event_nums ;
		if(num > 0)
		{
			EventStTime.year =  output_event.buf[num - 1].start_time.year;
			EventStTime.month =  output_event.buf[num - 1].start_time.month;
			EventStTime.day =  output_event.buf[num - 1].start_time.day;
			EventStTime.hour =  output_event.buf[num - 1].start_time.hour;
			EventStTime.minute =  output_event.buf[num - 1].start_time.minute;
			EventStTime.second =  output_event.buf[num - 1].start_time.second;
			starttime = DateTimeToU32(&EventStTime);

			EventEndTime.year =  output_event.buf[num - 1].end_time.year;
			EventEndTime.month =  output_event.buf[num - 1].end_time.month;
			EventEndTime.day =  output_event.buf[num - 1].end_time.day;
			EventEndTime.hour =  output_event.buf[num - 1].end_time.hour;
			EventEndTime.minute =  output_event.buf[num - 1].end_time.minute;
			EventEndTime.second =  output_event.buf[num - 1].end_time.second;
			endtime = DateTimeToU32(&EventEndTime);
		}
		DEBUG("\033[1m\033[36;40m<%s>(%d)     sttime:%d.%d.%d_%d:%d:%d    \033[0m\n", __func__, __LINE__,EventStTime.year,EventStTime.month,EventStTime.day, \
																											EventStTime.hour,EventStTime.minute,EventStTime.second);
		DEBUG("\033[1m\033[36;40m<%s>(%d)     endtime:%d.%d.%d_%d:%d:%d    \033[0m\n", __func__, __LINE__,EventEndTime.year,EventEndTime.month,EventEndTime.day, \
																											EventEndTime.hour,EventEndTime.minute,EventEndTime.second);
		rfs_find_stop(handle);
	}
	void NormalJason::getANRTimeInfoHandle(boost::shared_ptr<void> p, const hl::json::Value &in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		printJson(in);
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "getANRTimeInfoHandle", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}	
		if (in.HasMember("devFlag") && in["devFlag"].IsString())
		{
			CDEBUG(DBG_COLOR_RED, "123");
			string strdevFlag = in["devFlag"].GetString();
			for(auto it = MainThread::Instance()->m_veANRInfo.begin(); it != MainThread::Instance()->m_veANRInfo.end(); it++)
			{
				DEBUG("\e[1;35m [%s]<%d>[---it->dev_flag=%s----]\033[0m\n",__func__,__LINE__,it->dev_flag.c_str());
				if(0 == it->dev_flag.compare(strdevFlag))
				{
					DEBUG("\e[1;35m [%s]<%d>[-------]\033[0m\n",__func__,__LINE__);
					if(it->enable && (it->start_time == 0 || it->end_time == 0))
					{
						GetDiskLastEventTime(it->start_time,it->end_time); 
					}
					CDEBUG(DBG_COLOR_RED, "start_time %d end_time %d", it->start_time, it->end_time);
					spcltmpDom->AddMember("startTime", it->start_time, cltmpAltor);
					spcltmpDom->AddMember("endTime", it->end_time, cltmpAltor);
					if(it->start_time == 0 || it->end_time == 0)
					{
						spcltmpDom->AddMember("error", -1, cltmpAltor);
					}
					else
					{
						spcltmpDom->AddMember("error", 0, cltmpAltor);
					}
				}
			}
			spcltmpDom->AddMember("devFlag", strdevFlag, cltmpAltor);
		}
		else
		{
			spcltmpDom->AddMember("error", -1, cltmpAltor);
		}
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getANRTimeInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setANRInfoHandle(boost::shared_ptr<void> p, const hl::json::Value &in, const char *){
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		ANRInfo_t stANRInfo = {};
		printJson(in);
		DEBUG("\e[1;35m [%s]<%d>[-------]\033[0m\n",__func__,__LINE__);
		if (in.HasMember("enable") && in["enable"].IsInt())
		{
			DEBUG("\e[1;35m [%s]<%d>[-------]\033[0m\n",__func__,__LINE__);
			stANRInfo.enable = in["enable"].GetInt() == 0 ? false : true; 
		}
		if (in.HasMember("devFlag") && in["devFlag"].IsString())
		{
			DEBUG("\e[1;35m [%s]<%d>[-------]\033[0m\n",__func__,__LINE__);
			stANRInfo.dev_flag = in["devFlag"].GetString();
			
			DEBUG("\e[1;35m [%s]<%d>[---stANRInfo.dev_flag=%s----]\033[0m\n",__func__,__LINE__,stANRInfo.dev_flag.c_str());
			for(auto it = MainThread::Instance()->m_veANRInfo.begin(); it != MainThread::Instance()->m_veANRInfo.end(); it++)
			{
				DEBUG("\e[1;35m [%s]<%d>[---it->dev_flag=%s----]\033[0m\n",__func__,__LINE__,it->dev_flag.c_str());
				if(0 == it->dev_flag.compare(stANRInfo.dev_flag))
				{
					DEBUG("\e[1;35m [%s]<%d>[-------]\033[0m\n",__func__,__LINE__);
					it->enable = stANRInfo.enable;
				}			
			}
		}
		
		spcltmpDom->AddMember("enable", stANRInfo.enable ? 1:0, spcltmpDom->GetAllocator());
		spcltmpDom->AddMember("devFlag", stANRInfo.dev_flag , spcltmpDom->GetAllocator());
		spcltmpDom->AddMember("error", 0, spcltmpDom->GetAllocator());
		
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setANRInfo", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
#ifdef _SUPPORT_NETWORK_IEEE8021X_
	void NormalJason::getIeee8021xHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

		//const IpcSysJsonPara::NEW_IEEE8021XParam_t* pstIeee8021x = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NEW_IEEE8021XParam_t>(IpcSysJsonPara::TYPE_IEEE8021X);
		const IpcSysJsonPara::NEW_IEEE8021XParam_t* pstIeee8021x = NULL;
		GetStructPtrM(pstIeee8021x, IpcSysJsonPara::NEW_IEEE8021XParam_t, IpcSysJsonPara::TYPE_IEEE8021X);

		spcltmpDom->AddMember("Enable", pstIeee8021x->ieee8021x_switch, cltmpAltor);
		spcltmpDom->AddMember("Protocol", pstIeee8021x->auth_methods, cltmpAltor);

		hl::json::Value jsrtmpUsr;
		jsrtmpUsr.SetString(pstIeee8021x->user_name, strlen(pstIeee8021x->user_name), cltmpAltor);
		spcltmpDom->AddMember("User", jsrtmpUsr, cltmpAltor);

		hl::json::Value jsrtmpPwd;
		jsrtmpPwd.SetString(pstIeee8021x->password, strlen(pstIeee8021x->password), cltmpAltor);
		spcltmpDom->AddMember("Pwd", jsrtmpPwd, cltmpAltor);

		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "getIeee8021x", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void NormalJason::setIeee8021xHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		if (!in.IsObject())
		{
			NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 0, "setIeee8021x", NULL};
			m_ltNetRespond.push_back(sttmpNetRes);
			return;
		}
		IpcSysJsonPara::NEW_IEEE8021XParam_t pstIeee8021x, pstIeee8021xBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_IEEE8021X, pstIeee8021x);
		rs_memcpy_s(&pstIeee8021xBp, sizeof(pstIeee8021x), &pstIeee8021x, sizeof(pstIeee8021x));

		if (in.HasMember("Enable") && in["Enable"].IsInt())
			pstIeee8021x.ieee8021x_switch = in["Enable"].GetInt();

		if (in.HasMember("Protocol") && in["Protocol"].IsInt())
			pstIeee8021x.auth_methods = in["Protocol"].GetInt();

		if (in.HasMember("User") && in["User"].IsString())
			rs_strncpy_s(pstIeee8021x.user_name, sizeof(pstIeee8021x.user_name), in["User"].GetString(), sizeof(pstIeee8021x.user_name));

		if (in.HasMember("Pwd") && in["Pwd"].IsString())
			rs_strncpy_s(pstIeee8021x.password, sizeof(pstIeee8021x.user_name), in["Pwd"].GetString(), sizeof(pstIeee8021x.password));
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_IEEE8021X, &pstIeee8021xBp, &pstIeee8021x);
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, 1, "setIeee8021x", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}
#endif

#ifndef USE_IOSERVICE_POOL
    static void netMsgRespondBodyThread()
    {
        while(1)
        {
            for(std::list<NetMsgRespond_S>::iterator Itor = m_ltNetRespond.begin(); Itor != m_ltNetRespond.end();)
            {
                {
                    respond_lock lock(m_stRespondLock);
                    MainThread::Instance()->GetMediaServer()->netMsgWriteRespond(Itor->vid, *(Itor->jv), Itor->result, Itor->msgtype.c_str(), Itor->WriteRespcb);
                    Itor = m_ltNetRespond.erase(Itor);
                }
                ho::thread::sleep(10);
            }
            ho::thread::sleep(10);
        }
    }
#endif

	void NormalJason::setVoicePromptsHandle(boost::shared_ptr<void> p, const hl::json::Value& in, const char *s)
	{
		AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
		spcltmpDom->SetObject();
		hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();
		int ret = 0, empty_mem = 0, EndFlag = 0, itmpDecRet = DECODE_STATE_SUCCESS;
		CIntfMedia* m_pMedia = CIntfMedia::Instance();
		MainThread *pMainthread = MainThread::Instance();
		
		if (!in.IsObject())
		{
			respond_lock lock(m_stRespondLock);
			goto RESPOND;
		}
		
		if(MainThread::Instance()->m_bDualTalkDecOpen == RS_TRUE)
		{
			DEBUG("customerize voice and dualTalk are conflict!!!\n");
			goto RESPOND;
		}

		
		if(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag && \
		!CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, LightSiren_Manager::LSM_MAX))
		{
			DEBUG("^^^^^^^^^^^^^^^^^^customerize voice and alarm audio are conflict!!!\n");
			goto RESPOND;
		}

		if(PlayAudio::PlayCtrl::Instance()->GetMemCacheDataSize() > 150)
		{
			DEBUG("^^^^^^^^^^^^^^^^^^GetMemCacheDataSize() over 150; quit");
			mSleep(300); 
			goto RESPOND;
		}
		
        PlayAudio::PlayCtrl::Instance()->StopPlay();
    #if defined(__PLATFORM_AX620__)
        RS_S8 s8Cmd[128] = "tinymix -D 0 set 10 32 32";
        Cmder::system(s8Cmd);
    #else
        RS_ACODEC_VOL_CTRL astAcodecVolCtrl[2];
        
        astAcodecVolCtrl[0].bMute 			  = RS_FALSE;
        astAcodecVolCtrl[0].enAcodecVolDirect = ACODEC_VOLUME_DIRECT_IN;
        #ifdef __PLATFORM_NT9852X__
        astAcodecVolCtrl[0].s32Volume         = 8 * 10;
        #else
        astAcodecVolCtrl[0].s32Volume         = 7 * 10;
        #endif
        m_pMedia->ACodecVolCtrl(astAcodecVolCtrl[0]);
        
        astAcodecVolCtrl[1].bMute			  = RS_FALSE;
        astAcodecVolCtrl[1].enAcodecVolDirect = ACODEC_VOLUME_DIRECT_OUT;
        #ifdef __PLATFORM_NT9852X__
        astAcodecVolCtrl[1].s32Volume		  = 8 * 10;
        #else
        astAcodecVolCtrl[1].s32Volume		  = 7 * 10;
        #endif

        m_pMedia->ACodecVolCtrl(astAcodecVolCtrl[1]);
        m_pMedia->SetACodecVolVal(astAcodecVolCtrl);
    #ifndef __PLATFORM_NT9852X__
        m_pMedia->SetAoVolume(astAcodecVolCtrl[1].s32Volume, -1);
    #endif
    #endif
        unsigned char tfgMemData = 1;
        
        PlayAudio::PlayCtrl::StartPlay("", 1, tfgMemData);
        SpeakerManage::Instance()->Control(true);
		
		if(in.HasMember("Last") && in["Last"].IsInt())
		{
			EndFlag = in["Last"].GetInt();
		}
		
		if(in.HasMember("Voice") && in["Voice"].IsArray())
        {
			int i = 0, tadds = 0;
			unsigned char ttag[4] = {0x00, 0x01, 0xF0, 0x00};
			const hl::json::Value &voiceVal = in["Voice"]; 
			int datasize = voiceVal.Size();
			RSFrameHead tRsFHead = {0};
			RS_S32 tframelen = 480;
			RS_S32 tRsFrameLen = (tframelen+4)*2+(int)sizeof(RSFrameHead);			

		#ifdef __PLATFORM_NT9852X__
			tRsFHead.FrameTag = RSFrameTag;
			tRsFHead.FrameType = RSAFrame;
			tRsFHead.EncodeType = RSAudioEncodePCM;//RSAudioEncodeG711A;
			tRsFHead.FrameSize = 484*2;
			tRsFHead.AudioHead.SampleRate = 8000;
			tRsFHead.AudioHead.BitsPerSample = 16;
			tRsFHead.AudioHead.PackLen = 484;
		#else
			for(i=0;i<sizeof(RSFrameHead);i++)
			{
				((unsigned char*)(&tRsFHead))[i]=voiceVal[i].GetInt();
			}
			tRsFHead.AudioHead.SampleRate = 16000;
			tRsFHead.AudioHead.BitsPerSample = 16;
			tRsFHead.FrameSize = 484*2;
			tRsFHead.AudioHead.PackLen = 484;
		#endif

			if(tRsFHead.FrameTag != RSFrameTag)
			{
				CDEBUG(DBG_COLOR_RED, "Receive audio data is error: RSFrameTag!!!");
				goto RESPOND;
			}
			
			i = (int)sizeof(RSFrameHead);
			while(i<datasize)
			{
				unsigned char* pDatabuf = NULL;
				unsigned char* pTemp = NULL;
				unsigned int k = 0;

				pDatabuf = new unsigned char[tRsFrameLen];
				rs_memset_s(pDatabuf, tRsFrameLen, 0, tRsFrameLen);
				rs_memcpy_s(pDatabuf, sizeof(RSFrameHead), (void *)&tRsFHead, sizeof(RSFrameHead));
				
			#ifdef __PLATFORM_NT9852X__				
				unsigned int idx = 0, tfill = 0, fills = 2;							
				RS_U8 g711Buf[tframelen] = {0};

				pTemp = pDatabuf+sizeof(RSFrameHead);
				for(tfill=0;tfill<fills;tfill++)
				{
					short pcmResampleBuf[tframelen/2] = {0};

					i+=4;
					for(idx=0,k=i;idx<480;idx++,k++,i++)
					{
						if(i>=datasize)	break;
						g711Buf[idx] = voiceVal[k].GetInt();
					}

					G711toPcm28k(g711Buf, tframelen, pcmResampleBuf, sizeof(pcmResampleBuf));
					rs_memcpy_s(pTemp, 4, ttag, 4);
					pTemp+=4;
					rs_memcpy_s(pTemp, tframelen, pcmResampleBuf, tframelen);
					pTemp+=tframelen;
				}
				
			#else
				pTemp = pDatabuf + sizeof(RSFrameHead);
				for(k=0;k<968;k++,i++)
				{
					if(i>=datasize)	break;
					*(pTemp+k) = voiceVal[i].GetInt();
				}
				
				if(EndFlag)
				{
					*(pTemp+2) = 0xf0;
					*(pTemp+2+484) = 0xf0;
				}
			#endif

				//add to 
				if(false == PlayAudio::PlayCtrl::Instance()->AddAFrame2MemCache(pDatabuf, tRsFrameLen))				
				{
					delete [] pDatabuf;
					empty_mem++;
				}
				else
				{
					if(empty_mem != 0)
						empty_mem = 0;
				}

				tadds++;
				if(tadds>=10)
				{
					tadds = 0;
					mSleep(10);	
				}
			}	

			for(int i=0;i<10;i++)
			{
				if(PlayAudio::PlayCtrl::Instance()->GetMemCacheDataSize()>25)
				{
					CDEBUG(DBG_COLOR_RED, "cacae more then 25(%d)",PlayAudio::PlayCtrl::Instance()->GetMemCacheDataSize());
					mSleep(200);
				}
				else
				{
					break;
				}
			}
			ret = 1;
			spcltmpDom->AddMember("DecRet", itmpDecRet, cltmpAltor);
		}
RESPOND:
		respond_lock lock(m_stRespondLock);
		NetMsgRespond_S sttmpNetRes = {p, spcltmpDom, ret, "VoicePrompts", NULL};
		m_ltNetRespond.push_back(sttmpNetRes);
	}

	void register_all_handles()
	{
	#ifdef USE_IOSERVICE_POOL
		m_ipatimer.start_time();
	#else
        respond_worker::async_call(std::bind(netMsgRespondBodyThread));
	#endif

	     
	    NormalJasonSession::initJasonSession();

	     
	    NormalJason::initJason();
	    DEBUG(" OK ");
	}

#ifdef USE_IOSERVICE_POOL
	void IpaTimer::start_time()
	{
		handle_timer.expires_after(boost::asio::chrono::milliseconds(10));
		handle_timer.async_wait(std::bind(&IpaTimer::on_timer, this));
	}
	
	void IpaTimer::on_timer()
	{
	    for(std::list<NetMsgRespond_S>::iterator Itor = m_ltNetRespond.begin(); Itor != m_ltNetRespond.end();)
        {
            {
                respond_lock lock(m_stRespondLock);
                MainThread::Instance()->GetMediaServer()->netMsgWriteRespond(Itor->vid, *(Itor->jv), Itor->result, Itor->msgtype.c_str(), Itor->WriteRespcb);
                Itor = m_ltNetRespond.erase(Itor);
            }
            ho::thread::sleep(10);
        }

		start_time();
	}
#endif
}
#endif
