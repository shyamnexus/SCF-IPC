#include "ainetsession.h"

#ifdef _SUPPORT_INT_V3_
#include "exception.h"
#ifndef __PLATFORM_NT9856X__
#include "aidbengine.h"
#endif
#include "aifilemanager.h"
#include "mainthread.h"
#include "featurecalculator.h"
#include "ai_http_intf.h"
#include "statisticsmanager.h"
#include "snapmanager.h"
#include "usermanage.h"
#include "httpapi_session.h"
#include "json_param_manage.h"
#include "acsdbengine.h"

SGMap<uint32_t, AINetSession *> AINetSession::mSessions;
hl::mutex AINetSession::mSessionLocker;

SGMap<std::string, AINetSession *> AINetSession::mSessionsApi;
hl::mutex AINetSession::mSessionLockerApi;

#if 0
static void printJson(const hl::json::Value&in)
{
	rapidjson::StringBuffer buffer;
	rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
	in.Accept(writer);
	std::cout << buffer.GetString() << std::endl;
}
#endif

void AINetSession::initAiApiBindInfo(std::vector<ApiInfo>& aivec)
{
	aivec.push_back(ApiInfo("AI/FDGroup/Add", OT_AddGroup));
	aivec.push_back(ApiInfo("AI/FDGroup/Modify", OT_ModifyGroup));
	aivec.push_back(ApiInfo("AI/FDGroup/Remove", OT_DeleteGroup));
	aivec.push_back(ApiInfo("AI/FDGroup/Get", OT_GetGroup));
	aivec.push_back(ApiInfo("AI/FDGroup/Change", OT_ChangeFacesGroup));
	aivec.push_back(ApiInfo("AI/Faces/Add", OT_AddFaces));
	aivec.push_back(ApiInfo("AI/Faces/Modify", OT_ModifyFaces));
	aivec.push_back(ApiInfo("AI/Faces/Remove", OT_DeleteFaces));
	aivec.push_back(ApiInfo("AI/ExtraFaces/Add", OT_AddExtraFaces));
	aivec.push_back(ApiInfo("AI/ExtraFaces/Remove", OT_DeleteExtraFaces));
	aivec.push_back(ApiInfo("AI/ExtraFaces/Get", OT_GetExtraFaces));
	aivec.push_back(ApiInfo("AI/ExtraFaces/GetById", OT_GetExtraFaceById));
	aivec.push_back(ApiInfo("AI/AddedFaces/Search", OT_SearchDBFaces));
	aivec.push_back(ApiInfo("AI/AddedFaces/GetByIndex", OT_GetDBFaces));
	aivec.push_back(ApiInfo("AI/AddedFaces/GetById", OT_GetDBFacesById));
	aivec.push_back(ApiInfo("AI/AddedFaces/GetId", OT_GetDBFacesId));
	aivec.push_back(ApiInfo("AI/SnapedFaces/Search", OT_SearchSnapedFaces));
	aivec.push_back(ApiInfo("AI/SnapedFaces/GetByIndex", OT_GetSnapedFaces));
	aivec.push_back(ApiInfo("AI/SnapedFaces/GetById", OT_GetSnapedFacesById));
	aivec.push_back(ApiInfo("AI/SnapedFaces/StopSearch", OT_StopSearchSnapedFaces));
	aivec.push_back(ApiInfo("AI/CompareFaces/Add", OT_AddCompareFaces));
	aivec.push_back(ApiInfo("AI/SnapedObjects/Search", OT_SearchSnapedObjects));
	aivec.push_back(ApiInfo("AI/SnapedObjects/GetByIndex", OT_GetSnapedObjects));
	aivec.push_back(ApiInfo("AI/SnapedObjects/GetById", OT_GetSnapedObjectsById));
	aivec.push_back(ApiInfo("AI/SnapedObjects/StopSearch", OT_StopSearchSnapedObjects));
	aivec.push_back(ApiInfo("AI/FaceStatistics/Search", OT_SearchFaceStatistics));
	aivec.push_back(ApiInfo("AI/FaceStatistics/Get", OT_GetFaceStatistics));
	aivec.push_back(ApiInfo("AI/ObjectStatistics/Get", OT_GetObjectStatistics));
	aivec.push_back(ApiInfo("AI/SnapedFeaturesId/Get", OT_GetSnapedFeatruresId));
	aivec.push_back(ApiInfo("AI/FilterSnapedFaces/Get", OT_FilterSnapedFaces));
	aivec.push_back(ApiInfo("AI/MatchAddedFaces/Get", OT_MatchAddedFaces));
	aivec.push_back(ApiInfo("AI/CCStatistics/Search", OT_GetCCStatistics));
	aivec.push_back(ApiInfo("AI/HeatMapStatistics/Search", OT_GetHeatMapStatistics));
	aivec.push_back(ApiInfo("AI/ImagesFeature/Get", OT_GetImagesFeature));
	aivec.push_back(ApiInfo("AI/PlateGroup/Add", OT_AddPlateGroup));
	aivec.push_back(ApiInfo("AI/PlateGroup/Modify", OT_ModifyPlateGroup));
	aivec.push_back(ApiInfo("AI/PlateGroup/Remove", OT_DeletePlateGroup));
	aivec.push_back(ApiInfo("AI/PlateGroup/Get", OT_GetPlateGroup));
    aivec.push_back(ApiInfo("AI/Plates/Add", OT_AddPlates));
    aivec.push_back(ApiInfo("AI/Plates/Modify", OT_ModifyPlates));
    aivec.push_back(ApiInfo("AI/Plates/Remove", OT_DeletePlates));
    aivec.push_back(ApiInfo("AI/Plates/ChangeGroup", OT_ChangePlatesGroup));
    aivec.push_back(ApiInfo("AI/AddedPlates/GetCount", OT_GetDBPlateCount));
	aivec.push_back(ApiInfo("AI/AddedPlates/GetId", OT_GetDBPlatesId));
	aivec.push_back(ApiInfo("AI/AddedPlates/GetById", OT_GetDBPlatesById));
    aivec.push_back(ApiInfo("AI/SnapedObjects/SearchPlate", OT_SearchSnapedPlates));
    aivec.push_back(ApiInfo("AI/Access/ReadCard", OT_ReadCardAccess));
    aivec.push_back(ApiInfo("AI/Access/GenerateQR", OT_GenerateAccess));
    aivec.push_back(ApiInfo("AI/Access/Add", OT_AddAccess));
    aivec.push_back(ApiInfo("AI/Access/Modify", OT_ModifyAccess));
	aivec.push_back(ApiInfo("AI/Access/Remove", OT_DeleteAccess));
	aivec.push_back(ApiInfo("AI/Access/GetByFilter", OT_GetDBAccessByFilter));
	aivec.push_back(ApiInfo("AI/Access/GetById", OT_GetDBAccessById));
}


void AINetSession::InitApi()
{
	web::http_ai &phttpAi = web::http_ai::instance();

	std::vector<ApiInfo> aivec;
    initAiApiBindInfo(aivec);
	
	for (unsigned int i = 0; i != aivec.size(); ++i)
 	{
        MsgHandlerCbFunc_t f1 = std::bind(AINetSession::sessionNotifyApi,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, aivec[i].opt);
		const char *ptr = aivec[i].url.c_str();
	    phttpAi.RegisterDataLink(ptr, f1, aivec[i].size);

        MsgCloseCbFunc_t f2 = std::bind(AINetSession::replySendFinishedApi,std::placeholders::_1, std::placeholders::_2, 0);
	    phttpAi.RegisterDataLinkClose(ptr, f2);
 	}
}

void AINetSession::sessionNotifyApi(const hl::http::server::connection_ptr& conn, const rapidjson::Value &dat,
                                			const std::string& session_id, const std::string& user_id, const std::string& token, int optType)
{
    AINetSession *pAns = createSession(session_id, token);
    NetReqInfo *pReq = new NetReqInfo;
    pReq->conn = conn;
    pReq->doc.CopyFrom(dat, pReq->doc.GetAllocator());
    pReq->optType = optType;
	pReq->bhttpOpt = true;
	pReq->user_id = user_id;
    
    if (optType == OT_StopSearchSnapedFaces || optType == OT_StopSearchSnapedObjects)
    {
        SGVector<int> egs(pAns->engines(pReq->doc));
        
        for (int i = 0; i < egs.size(); i++)
        {
            AIFileManager *pFm = egs[i] ? pAns->m_pFmEng1 : pAns->m_pFmEng0;
            pFm->stopSearch();
        }
    }

    pAns->addTask(pReq);
}

#if 0
void AINetSession::sessionNotify(boost::shared_ptr<void> vid, const rapidjson::Value &dat, const char *cid, int optType)
{
    msgmustinfo_s *pMsg = (msgmustinfo_s *)vid.get();

    uint32_t sid = pMsg->uid;
    AINetSession *pAns = createSession(sid);
    NetReqInfo *pReq = new NetReqInfo;
    pReq->vid = vid;
    pReq->doc.CopyFrom(dat, pReq->doc.GetAllocator());
    pReq->optType = optType;
	pReq->bhttpOpt = false;

    if (optType == OT_StopSearchSnapedFaces || optType == OT_StopSearchSnapedObjects)
    {
        SGVector<int> egs(pAns->engines(pReq->doc));
        
        for (int i = 0; i < egs.size(); i++)
        {
            AIFileManager *pFm = egs[i] ? pAns->m_pFmEng1 : pAns->m_pFmEng0;
            pFm->stopSearch();
        }
    }

    pAns->addTask(pReq);
}
#endif

void AINetSession::replySendFinishedApi(const std::string& session_id, const std::string& token, uint32_t flag)
{
	AINetSession *pAns = session(session_id);
	
    if (!pAns)
    {
        return;
	}
	
    pthread_mutex_lock(&pAns->mSendLocker);
    
    if (flag == 0)
    {
        pAns->m_bClosed = true;
        pAns->m_pFmEng0->stopSearch();
        pAns->m_pFmEng1->stopSearch();
    }

    pthread_cond_signal(&pAns->mSendFinished);
    pthread_mutex_unlock(&pAns->mSendLocker);

    if (flag == 0)
    {
        closeSession(session_id);
    }
}

void AINetSession::replySendFinished(uint32_t sid, uint32_t flag)
{
    AINetSession *pAns = session(sid);
    
    if (!pAns)
    {
        return;
    }

    pthread_mutex_lock(&pAns->mSendLocker);
    
    if (flag == 0)
    {
        pAns->m_bClosed = true;
        pAns->m_pFmEng0->stopSearch();
        pAns->m_pFmEng1->stopSearch();
    }

    pthread_cond_signal(&pAns->mSendFinished);
    pthread_mutex_unlock(&pAns->mSendLocker);

    if (flag == 0)
    {
        closeSession(sid);
    }
}


void AINetSession::AIExpiredNotify_CB(const std::string& session_id, const std::string& token)
{
    DEBUG("Func: %s line %d AI net session eixt!\n", __func__,__LINE__);
    replySendFinishedApi(session_id, token, 0);
}

AINetSession *AINetSession::createSession(const std::string& session_id, const std::string& token)
{
    hl::mutex::scoped_lock lm(mSessionLockerApi);
    AINetSession *s = mSessionsApi.value(session_id, NULL);
    
    if (s)
    {
        return s;
    }

    s = new AINetSession(session_id);
    mSessionsApi.insert(session_id, s);

    hl::expiration::notify_id nid;
    hl::expiration::get(web::login::get_scope(), session_id, nid, HL_STRAND_BIND(AINetSession::AIExpiredNotify_CB, session_id, token));

    DEBUG("%s, %d, mSession.size():%d @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n",
           __FUNCTION__, __LINE__, mSessionsApi.size());

    return s;
}

AINetSession *AINetSession::createSession(uint32_t sid)
{
    hl::mutex::scoped_lock lm(mSessionLocker);
    AINetSession *s = mSessions.value(sid, NULL);
    
    if (s)
    {
        return s;
    }

    s = new AINetSession(sid);
    mSessions.insert(sid, s);
    return s;
}

void AINetSession::closeSession(const std::string& session_id)
{
    mSessionLockerApi.lock();
	
    AINetSession *s = mSessionsApi.take(session_id);
    
    /*if (s)
    {
        SessionDeleter::destroy(s);
    }*/

    if (s)
    {
      ApiSessionManage::instanc()->AddMsgTask(s);
    }

    mSessionLockerApi.unlock();
}

void AINetSession::closeSession(uint32_t sid)
{
    mSessionLocker.lock();

    AINetSession *s = mSessions.take(sid);
    
    /*if (s)
    {
        SessionDeleter::destroy(s);
    }*/

    mSessionLocker.unlock();
}

AINetSession *AINetSession::session(const std::string& session_id)
{
    mSessionLockerApi.lock();
    AINetSession *s = mSessionsApi.value(session_id, NULL);
    mSessionLockerApi.unlock();

    return s;
}

AINetSession *AINetSession::session(uint32_t sid)
{
    mSessionLocker.lock();
    AINetSession *s = mSessions.value(sid, NULL);
    mSessionLocker.unlock();

    return s;
}

AINetSession::AINetSession(std::string uuid) : mStrId(uuid), m_bClosed(false)
{
    pthread_mutex_init(&mSendLocker, NULL);
    pthread_cond_init(&mSendFinished, NULL);
	
    m_pDB = AIDBEngine::self();
    m_pACSDB = ACSDBEngine::self();
    m_pFmEng0 = new AIFileManager;
    m_pFmEng1 = new AIFileManager;
}

AINetSession::AINetSession(uint32_t uuid)
	: mSId(uuid), m_bClosed(false)
{
	pthread_mutex_init(&mSendLocker, NULL);
	pthread_cond_init(&mSendFinished, NULL);

	m_pDB = AIDBEngine::self();
    m_pACSDB = ACSDBEngine::self();
	m_pFmEng0 = new AIFileManager;
	m_pFmEng1 = new AIFileManager;
}	

AINetSession::AINetSession()
{
    pthread_mutex_init(&mSendLocker, NULL);
	pthread_cond_init(&mSendFinished, NULL);

    m_pDB = AIDBEngine::self();
    m_pACSDB = ACSDBEngine::self();
    m_pFmEng0 = new AIFileManager;
    m_pFmEng1 = new AIFileManager;
}

AINetSession::~AINetSession()
{
    DEBUG("AINetSession::~AINetSession called!!!");
    wait();

    if (m_pFmEng0)
        delete m_pFmEng0;
    if (m_pFmEng1)
        delete m_pFmEng1;

}

AiTools::SDocument AINetSession::groupOperationApi(rapidjson::Value &dat, int detectType, int optType, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("Group"))
    {
        rapidjson::Value &ga = dat["Group"];
        
        if (!ga.IsArray())
        {
            doc->AddMember("Result", "jsonformat_error", doc->GetAllocator());
            return doc;
        }

        rapidjson::Value results(rapidjson::kArrayType);
        SGVector<SharedDLGroup> newGrps;
        SGVector<SharedDLGroup> oldGrps;
        
		int Reqtime = 40;
		while(1)
        {
			if (detectType == DLDT_Face)
			{
				oldGrps = m_pDB->getFaceGroupConfigs(0x1 << DLDT_Face, false, false);
			}
			else
			{
				oldGrps = m_pDB->getPlateGroupConfigs(false);
			}
			if (Reqtime == 0 && oldGrps.size() == 0)
			{
				break;
			}
			else if (oldGrps.size() == 0)
			{
				Reqtime--;
				usleep(100*1000);
			}
			else
			{ 
				break;
			}
        }

        SGVector<SharedDLGroup> grps(AiTools::toGroups(ga));
        int oldGrps_flag = 0;
        
        if (optType != ADOT_Delete)
        {
			for	(int i = 0; i < grps.size() - 1; i++)	
			{
				for(int j = i + 1; j < grps.size(); j++)
				{
					if(strcmp(grps[i]->Name, grps[j]->Name) == 0)
					{
                        doc->AddMember("result", "failed", doc->GetAllocator());
                        doc->AddMember("reason", "The group name already exists, please modify", doc->GetAllocator());
                        doc->AddMember("error_code", "group_name_error", doc->GetAllocator());
                        return doc;
                    }
				}
			}
			
            for (int i = 0; i < grps.size(); i++)	
            {
            	int k = 0;
                for (int j = 0; j < oldGrps.size(); j++)
                {                    
                    if ((strncmp(grps[i]->Name, oldGrps[j]->Name, sizeof(grps[i]->Name)) == 0))
                    {
                    	if(++k < 2)
							continue;
                        doc->AddMember("result", "failed", doc->GetAllocator());
                        doc->AddMember("reason", "The group name already exists, please modify", doc->GetAllocator());
                        doc->AddMember("error_code", "group_name_error", doc->GetAllocator());
                        return doc;
                    }
                }
            }
            for (int j = 0; j < oldGrps.size(); j++)
            {                    
                if (grps[0]->Id == oldGrps[j]->Id)
                {
                	oldGrps_flag = j;
                	break;
                }
            }
        }

        if (detectType == DLDT_Face)
        {
            for (int i = 0; i < grps.size(); i++)
            {
                int rc = AORT_DB_EXEC_FAILED;
                
                switch (optType)
                {
                    case ADOT_Add:
                    {
                        grps[i]->bCanDel = true;
                        rc = m_pDB->addFaceGroup(*grps[i], true);
                        if (rc == AORT_SUCCESS)
	                    {
	                        newGrps.append(grps[i]);
						}
                        break;
                    }
                    case ADOT_Modify:
                    {
                    	
		            	if((oldGrps.size() > i) && (0 == memcmp((void *)grps[i].get(), (void *)oldGrps[i+oldGrps_flag].get(), sizeof(DLGroupConfig))))
		            	{
							rc = AORT_SUCCESS;
		            	}
						else if(oldGrps.size() <= i)
                        {
                            
                            doc->AddMember("Result", "failed", doc->GetAllocator());
                            return doc;
                        }
		            	else
		            	{
                        	rc = m_pDB->modifyFaceGroup(*grps[i], true);
                        }
                        break;
                    }
                    case ADOT_Delete:
                    {
                    	rc = m_pDB->deleteFaceGroup(*grps[i], true);
                        break;
                    }
                    default:
                    	break;
                }
                
                results.PushBack(rc, doc->GetAllocator());
            }
        }
        else
        {
            SGVector<int> rcs(grps.size(), AORT_DB_EXEC_FAILED);
            SGVector<DLGroupConfig> plateGrps(grps.size());
            SGVector<RS_U32> platesId(grps.size());
            SGVector<bool> vecModify(grps.size(), true);
            
            for (int i = 0; i < grps.size(); i++)
            {
                if (optType == ADOT_Add)
                {
                    grps[i]->bCanDel = true;
			    }
				else if (optType == ADOT_Modify)
				{
					
					if ((oldGrps.size() > i) && (0 == memcmp((void *)grps[i].get(), (void *)oldGrps[i+oldGrps_flag].get(), sizeof(DLGroupConfig))))
					{
						vecModify[i] = false;
						rcs[i] = AORT_SUCCESS;
					}
				    else if(oldGrps.size() <= i)
				    {
				        
				        doc->AddMember("Result", "failed", doc->GetAllocator());
				        return doc;
				    }

				}
                plateGrps[i] = *grps[i];
                platesId[i] = plateGrps[i].Id;
            }
  
            switch (optType)
            {
                case ADOT_Add:
                {
                    rcs = m_pDB->addPlateGroups(plateGrps.data(), plateGrps.size(), true);
                    break;
                }
                case ADOT_Modify:
                {
                	bool bModify = false;
					for(int i = 0; i < vecModify.size(); i++)
					{
						if(vecModify[i])
							bModify = true;
					}
                	if (bModify)
	            	{
						rcs = m_pDB->modifyPlateGroups(plateGrps.data(), plateGrps.size(), true);
	            	}
                    break;
                }
                case ADOT_Delete:
                    rcs = m_pDB->deletePlateGroups(platesId.data(), platesId.size(), true);
                    break;
                default:
                	break;
            }

            for (int i = 0; i < grps.size(); i++)
            {
                *grps[i] = plateGrps[i];
                results.PushBack(rcs[i], doc->GetAllocator());
                
                if (optType == ADOT_Add && rcs[i] == AORT_SUCCESS)
                {
                    newGrps.append(grps[i]);
				}
            }
        }

        doc->AddMember("Result", results, doc->GetAllocator());
        
        if (optType == ADOT_Add)
        {
            AiTools::toJson(*doc, *doc, newGrps);
            doc->cache(newGrps);
        }
    }

    return doc;
}

AiTools::SDocument AINetSession::MobilegroupOperationApi(rapidjson::Value &dat, int detectType, int optType, std::string user_id, rs_api::RsApi_Result_E& stresult, std::string& streason)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("Group"))
    {
        rapidjson::Value &ga = dat["Group"];
        
        if (!ga.IsArray())
        {
            doc->AddMember("Result", AORT_INVALID_FORMAT, doc->GetAllocator());
            return doc;
        }

        rapidjson::Value results(rapidjson::kArrayType);
        SGVector<SharedDLGroup> newGrps;
        SGVector<SharedDLGroup> oldGrps;
        
		int Reqtime = 40;
		while(1)
        {
			if (detectType == DLDT_Face)
			{
				oldGrps = m_pDB->getFaceGroupConfigs(0x1 << DLDT_Face, false, false);
			}
			else
			{
				oldGrps = m_pDB->getPlateGroupConfigs(false);
			}
			if (Reqtime == 0 && oldGrps.size() == 0)
			{
				break;
			}
			else if (oldGrps.size() == 0)
			{
				Reqtime--;
				usleep(100*1000);
			}
			else
			{ 
				break;
			}
        }

        SGVector<SharedDLGroup> grps(AiTools::toGroups(ga));
        
        if (optType != ADOT_Delete)
        {
			for	(int i = 0; i < grps.size() - 1; i++)	
			{
				for(int j = i + 1; j < grps.size(); j++)
				{
					if(strcmp(grps[i]->Name, grps[j]->Name) == 0)
					{
                        stresult = rs_api::RAR_GroupNameError;
                        streason = "The group name already exists, please modify";
                        return doc;
                    }
				}
			}
			
             if(optType == ADOT_Modify)
            {
                for (int i = 0; i < grps.size(); i++)	
                {
                    int k = 0;
                    for (int j = 0; j < oldGrps.size(); j++)
                    {               
                        if ((strncmp(grps[i]->Name, oldGrps[j]->Name, sizeof(grps[i]->Name)) == 0))
                        {
                            if(++k < 2)
                                continue;
                            stresult = rs_api::RAR_GroupNameError;
                            streason = "The group name already exists, please modify";
                            return doc;
                        }
                    }
                }
            }
            else if(optType == ADOT_Add)
            {
                for (int i = 0; i < grps.size(); i++)	
                {
                    for (int j = 0; j < oldGrps.size(); j++)
                    {               
                        if ((strncmp(grps[i]->Name, oldGrps[j]->Name, sizeof(grps[i]->Name)) == 0))
                        {
                            stresult = rs_api::RAR_GroupNameError;
                            streason = "The group name already exists, please modify";
                            return doc;
                        }
                    }
                }
            }
        }

        if (detectType == DLDT_Face)
        {
            for (int i = 0; i < grps.size(); i++)
            {
                int rc = AORT_DB_EXEC_FAILED;
                
                switch (optType)
                {
                    case ADOT_Add:
                    {
                        grps[i]->bCanDel = true;
                        rc = m_pDB->addFaceGroup(*grps[i], true);
                        if (rc == AORT_SUCCESS)
	                    {
	                        newGrps.append(grps[i]);
						}
                        break;
                    }
                    case ADOT_Modify:
                    {
                    	
		            	if((oldGrps.size() > i) && (0 == memcmp((void *)grps[i].get(), (void *)oldGrps[i].get(), sizeof(DLGroupConfig))))
		            	{
							rc = AORT_SUCCESS;
		            	}
						else if(oldGrps.size() <= i)
                        {
                            
                            doc->AddMember("Result", "failed", doc->GetAllocator());
                            return doc;
                        }
		            	else
		            	{
                        	rc = m_pDB->modifyFaceGroup(*grps[i], true);
                        }
                        break;
                    }
                    case ADOT_Delete:
                    {
                    	rc = m_pDB->deleteFaceGroup(*grps[i], true);
                        break;
                    }
                    default:
                    	break;
                }
                
                results.PushBack(rc, doc->GetAllocator());
            }
        }
        else
        {
            SGVector<int> rcs(grps.size(), AORT_DB_EXEC_FAILED);
            SGVector<DLGroupConfig> plateGrps(grps.size());
            SGVector<RS_U32> platesId(grps.size());
            SGVector<bool> vecModify(grps.size(), true);
            
            for (int i = 0; i < grps.size(); i++)
            {
                if (optType == ADOT_Add)
                {
                    grps[i]->bCanDel = true;
			    }
				else if (optType == ADOT_Modify)
				{
					
					if ((oldGrps.size() > i) && (0 == memcmp((void *)&plateGrps[i], (void *)oldGrps[i].get(), sizeof(DLGroupConfig))))
					{
						vecModify[i] = false;
						rcs[i] = AORT_SUCCESS;
					}
				    else if(oldGrps.size() <= i)
				    {
				        
				        doc->AddMember("Result", "failed", doc->GetAllocator());
				        return doc;
				    }

				}
                plateGrps[i] = *grps[i];
                platesId[i] = plateGrps[i].Id;
            }
  
            switch (optType)
            {
                case ADOT_Add:
                {
                    rcs = m_pDB->addPlateGroups(plateGrps.data(), plateGrps.size(), true);
                    break;
                }
                case ADOT_Modify:
                {
                	bool bModify = false;
					for(int i = 0; i < vecModify.size(); i++)
					{
						if(vecModify[i])
							bModify = true;
					}
                	if (bModify)
	            	{
						rcs = m_pDB->modifyPlateGroups(plateGrps.data(), plateGrps.size(), true);
	            	}
                    break;
                }
                case ADOT_Delete:
                    rcs = m_pDB->deletePlateGroups(platesId.data(), platesId.size(), true);
                    break;
                default:
                	break;
            }

            for (int i = 0; i < grps.size(); i++)
            {
                *grps[i] = plateGrps[i];
                results.PushBack(rcs[i], doc->GetAllocator());
                
                if (optType == ADOT_Add && rcs[i] == AORT_SUCCESS)
                {
                    newGrps.append(grps[i]);
				}
            }
        }

        doc->AddMember("Result", results, doc->GetAllocator());
        
        if (optType == ADOT_Add)
        {
            AiTools::toJson(*doc, *doc, newGrps);
            doc->cache(newGrps);
        }
    }

    return doc;
}

AiTools::SDocument AINetSession::groupOperation(rapidjson::Value &dat, int optType, std::string user_id)
{
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("Group"))
    {
        rapidjson::Value &ga = dat["Group"];
        
        if (!ga.IsArray())
        {
            doc->AddMember("Result", "jsonformat_error", doc->GetAllocator());
            return doc;
        }

        rapidjson::Value results(rapidjson::kArrayType);
        SGVector<SharedDLGroup> newGrps;
        SGVector<SharedDLGroup> grps(AiTools::toGroups(ga));

        for (int i = 0; i < grps.size(); i++)
        {
            int rc = AORT_DB_EXEC_FAILED;
            
            switch (optType)
            {
	            case ADOT_Add:
	                grps[i]->bCanDel = true;
	                rc = m_pDB->addFaceGroup(*grps[i], true);
	                break;
	            case ADOT_Modify:
	                rc = m_pDB->modifyFaceGroup(*grps[i], true);
	                break;
	            case ADOT_Delete:
	                rc = m_pDB->deleteFaceGroup(*grps[i], true);
	                break;
	            default:
	            	break;
            }
            
            results.PushBack(rc, doc->GetAllocator());
            
            if (optType == ADOT_Add)
            {
                if (rc == AORT_SUCCESS)
                {
                    newGrps.append(grps[i]);
				}
            }
        }

        doc->AddMember("Result", results, doc->GetAllocator());
        
        if (optType == ADOT_Add)
        {
            AiTools::toJson(*doc, *doc, newGrps);
            doc->cache(newGrps);
        }
    }

    return doc;
}

AiTools::SDocument AINetSession::getGroupsId(rapidjson::Value &dat, int detectType, std::string user_id)
{
    AiTools::SDocument doc(createDocument(dat));

    quint32 typeFlags = AiTools::toUInt(dat, "TypeFlags", 0x0);
    bool bWithInternal = AiTools::toUInt(dat, "WithInternal", true);

    SGVector<SharedDLGroup> grps;
    if (detectType == DLDT_Face)
        grps = m_pDB->getFaceGroupConfigs(typeFlags, false, bWithInternal);
    else
        grps = m_pDB->getPlateGroupConfigs();

    rapidjson::Value jsGrps(rapidjson::kArrayType);
    for (int i = 0; i < grps.size(); i++)
        jsGrps.PushBack(int64_t(grps[i]->Id), doc->GetAllocator());

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("GroupsId", jsGrps, doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::getGroups(rapidjson::Value &dat, int detectType, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    quint32 typeFlags = AiTools::toUInt(dat, "TypeFlags", 0x0);
    bool bDefault = AiTools::toUInt(dat, "DefaultVal", false);
    bool bWithInternal = AiTools::toUInt(dat, "WithInternal", true);
    bool bSimpleInfo = AiTools::toUInt(dat, "SimpleInfo", false);

	SGVector<SharedDLGroup> grps;

	if (detectType == DLDT_Face)
	{
	    if(m_pDB)
            grps = m_pDB->getFaceGroupConfigs(typeFlags, bDefault, bWithInternal);
    }
    else if (detectType == DLDT_Plate)
    {
        if(m_pDB)
        	grps = m_pDB->getPlateGroupConfigs(bDefault);
    }
	
    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", grps.size(), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    rapidjson::Value controlsObj(rapidjson::kObjectType);
    rapidjson::Value columnObj(rapidjson::kObjectType);
    columnObj.AddMember("delete", true, doc->GetAllocator());
    columnObj.AddMember("edit", true, doc->GetAllocator());
    columnObj.AddMember("enable_Enabled", true, doc->GetAllocator());
    columnObj.AddMember("enable_EnableAlarm", true, doc->GetAllocator());
    columnObj.AddMember("policy", true, doc->GetAllocator());
    if (detectType == DLDT_Face) {
        columnObj.AddMember("similarity", true, doc->GetAllocator());
    } else if (detectType == DLDT_Plate){
        columnObj.AddMember("fault_tolerant", true, doc->GetAllocator());
    }
    columnObj.AddMember("alarm", true, doc->GetAllocator());
    columnObj.AddMember("alarm_schedule", true, doc->GetAllocator());
    columnObj.AddMember("alarm_channel", true, doc->GetAllocator());
    controlsObj.AddMember("column", columnObj, doc->GetAllocator());
    controlsObj.AddMember("addGroupBtn", true, doc->GetAllocator());
    controlsObj.AddMember("isCanModifyGroupName", true, doc->GetAllocator());
    controlsObj.AddMember("show_tilte_pre", true, doc->GetAllocator());
    doc->AddMember("controls", controlsObj, doc->GetAllocator());
if (GetMaxChnNum() > 1)
    doc->AddMember("support_copy", "true", doc->GetAllocator());
else
    doc->AddMember("support_copy", "false", doc->GetAllocator());


    AiTools::toJson(*doc, *doc, grps, bSimpleInfo);
    doc->cache(grps);

    return doc;
}

AiTools::SDocument AINetSession::searchDBFaces(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("FaceInfo"))
    {
        rapidjson::Value &fa = dat["FaceInfo"];
        SGList<FaceInfo> faces(AiTools::toFaces(fa));
        
        if (faces.size())
        {
            AIFaceCntInfo rc = m_pFmEng0->searchDbFaces(faces.first());
            quint32 fCount = rc.FaceInfoCnt >= 0 ? rc.FaceInfoCnt : 0;
            doc->AddMember("Result", rc.FaceInfoCnt > 0 ? 0 : rc.FaceInfoCnt, doc->GetAllocator());
            doc->AddMember("Count", fCount, doc->GetAllocator());
            doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());
        }
    }

    return doc;
}

AiTools::SDocument AINetSession::getDBFacesId(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));
	
    SGVector<qint64> grps;
    
    if (dat.HasMember("GrpId"))
    {
        const rapidjson::Value &ga = dat["GrpId"];
        
        if (ga.IsArray() && ga.Size() > 0)
        {
            grps.resize(ga.Size());
            
            for (rapidjson::SizeType i = 0; i < ga.Size(); i++)
            {
                grps[i] = ga[i].GetInt64();
			}
        }
    }

    SGVector<RS_S64> facesId(m_pDB->getDBFacesId(grps));

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", facesId.size(), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    rapidjson::Value ids(rapidjson::kArrayType);
    
    for (int i = 0; i < facesId.size(); i++)
    {
    	ids.PushBack((int64_t)facesId[i], doc->GetAllocator());
	}
	
    doc->AddMember("FaceIds", ids, doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::getDBFaces(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 start = AiTools::toUInt(dat, "StartIndex", 0);
    RS_U32 count = AiTools::toUInt(dat, "Count", 1);
    bool bSimple = AiTools::toUInt(dat, "SimpleInfo", false);
    bool bNeedMD5 = AiTools::toUInt(dat, "NeedMD5", false);
    bool bWithImg = bSimple ? false : AiTools::toUInt(dat, "WithImage", false);
    bool bWithFeature = bSimple ? false : AiTools::toUInt(dat, "WithFeature", false);

    SGList<FaceInfo> faces(m_pFmEng0->getDbFaces(start, count, bSimple, bWithImg, bWithFeature));
    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", faces.size(), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    AiTools::toJson(*doc, *doc, faces, bSimple, bNeedMD5);
    doc->cache(faces);

    return doc;
}

AiTools::SDocument AINetSession::getDBFacesById(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    bool bSimple = AiTools::toUInt(dat, "SimpleInfo", false);
    bool bWithImg = AiTools::toUInt(dat, "WithImage", false);
    bool bWithFeature = AiTools::toUInt(dat, "WithFeature", false);
    bool bNeedMD5 = AiTools::toUInt(dat, "NeedMD5", false);

    SGVector<RS_S64> ids;
    
    if (dat.HasMember("FacesId"))
    {
        const rapidjson::Value &fIds = dat["FacesId"];
        
        if (fIds.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < fIds.Size(); i++)
            {
                if (fIds[i].IsInt64())
                {
                   ids.append(fIds[i].GetInt64());
				}
			}
        }
    }

    std::vector<std::string> md5s;
    
    if (dat.HasMember("FacesMD5"))
    {
        const rapidjson::Value &fMd5 = dat["FacesMD5"];
        
        if (fMd5.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < fMd5.Size(); i++)
            {
	    if (fMd5[i].IsString())
                md5s.push_back(fMd5[i].GetString());
			}
        }
    }

    if (ids.size() || md5s.size())
    {
        int cout = md5s.size() > 0 ? md5s.size() : ids.size();
        SGList<FaceInfo> faces(m_pDB->getFaces(ids, md5s, 0, cout, bSimple, bWithImg, bWithFeature));
        
        doc->AddMember("Result", 0, doc->GetAllocator());
        doc->AddMember("Count", faces.size(), doc->GetAllocator());
        doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

        AiTools::toJson(*doc, *doc, faces, bNeedMD5);
        doc->cache(faces);
    }

    return doc;
}

AiTools::SDocument AINetSession::getExtraFaces(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_S64 faceId = AiTools::toUInt64(dat, "FaceId", -1);
    bool bWithImg = AiTools::toUInt(dat, "WithImage", false);
    bool bWithFeature = AiTools::toUInt(dat, "WithFeature", false);

    if (faceId >= 0)
    {
        SGList<ExtraFaceInfo> faces(m_pDB->getExtraFaces(faceId, bWithImg, bWithFeature));
        doc->AddMember("Result", 0, doc->GetAllocator());
        doc->AddMember("Count", faces.size(), doc->GetAllocator());
        doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

        AiTools::toJson(*doc, *doc, faces);
        doc->cache(faces);
    }

    return doc;
}

AiTools::SDocument AINetSession::getExtraFaceById(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_S64 id = AiTools::toUInt64(dat, "Id", -1);
    bool bWithImg = AiTools::toUInt(dat, "WithImage", false);
    bool bWithFeature = AiTools::toUInt(dat, "WithFeature", false);

    if (id >= 0)
    {
        SGList<ExtraFaceInfo> faces;
        faces.append(ExtraFaceInfo());

        bool bOk = m_pDB->getExtraFace(id, faces.first(), bWithImg, bWithFeature);
        int rc = bOk ? AORT_SUCCESS : AORT_DB_EXEC_FAILED;
        doc->AddMember("Result", rc, doc->GetAllocator());
        doc->AddMember("Count", bOk ? 1 : 0, doc->GetAllocator());
        doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

        if (bOk)
        {
            AiTools::toJson(*doc, *doc, faces);
            doc->cache(faces);
        }
    }

    return doc;
}

AiTools::SDocument AINetSession::searchSnapedFaces(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    record_time_t start = AiTools::toRecTime(dat, "StartTime");
    record_time_t end = AiTools::toRecTime(dat, "EndTime");
    RS_S32 simlarity = AiTools::toInt(dat, "Similarity", -1);
    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    RS_U32 sortType = AiTools::toUInt(dat, "SortType", 0);
    SGVector<qint64> alarmGrps;
	
    if (dat.HasMember("AlarmGroup"))
    {
        const rapidjson::Value &ga = dat["AlarmGroup"];
        
        if (ga.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < ga.Size(); i++)
            {
            	if(ga[i].IsInt())
                	alarmGrps.append(ga[i].GetInt64());
			}
        }
    }

    int chnCnt = MAX_CHN_NUM;
    SGBitArray chnFlags;
    
    if (dat.HasMember("Chn"))
    {
        const rapidjson::Value &ca = dat["Chn"];
        
        if (ca.IsArray())
        {
            chnFlags.fill(chnCnt);
            
            for (rapidjson::SizeType i = 0; i < ca.Size(); i++)
            {
                chnFlags.setBit(ca[i].GetUint());
			}
        }
    }
    
    if (chnFlags.isEmpty())
    {
        chnFlags.fill(chnCnt, true);
	}

    SGList<FeatureInfo> features;
    
    if (dat.HasMember("FaceInfo"))
    {
        rapidjson::Value &fa = dat["FaceInfo"];
        features = AiTools::toFeatures(fa);
    }

	AIFaceSearchAttr fAttr;
	rs_memset_s(&fAttr, sizeof(fAttr), 0, sizeof(fAttr));
	fAttr.bValid = 1;
	
	SGVector<int> gender;
	
    if (dat.HasMember("Gender"))//Sex
    {
        const rapidjson::Value &gd = dat["Gender"];
        
        if (gd.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < gd.Size(); i++)
            {
				if (gd[i].IsInt())
				{
                	gender.append(gd[i].GetInt());
				}
            }
			
			if (gender.size() < GD_Max)
			{
				for (int j = 0; j < gender.size(); j++)
				{
					if (gender[j])
					{
						sg_set_bit((uchar *)&fAttr.GenderFlags, GD_Female);
					}
					else
					{
						sg_set_bit((uchar *)&fAttr.GenderFlags, GD_Male);
					}
				}
			} 
			else 
			{
				for (int j = 0; j < gender.size(); j++)
				{
 					sg_set_bit((uchar *)&fAttr.GenderFlags, gender[j]);
				}				
			}
        }
    }	

	SGVector<int> age;
	
    if (dat.HasMember("fAttrAge"))//Age
    {
        const rapidjson::Value &ag = dat["fAttrAge"];
        
        if (ag.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < ag.Size(); i++)
            {
				if (ag[i].IsInt())
				{
                	age.append(ag[i].GetInt());
				}
            }
        }
    }

	int ageRange[AG_Count][2] = { {0, 17}, {18, 25}, {26, 30}, {31, 35}, {36, 40}, {41, 50}, {51, 127}, {-1, 0} };
    int ageGrpCnt = 0;
    
    for (int i = 0; i < age.size(); i++)
    {
        fAttr.MinAge[ageGrpCnt] = ageRange[age[i]][0];
        fAttr.MaxAge[ageGrpCnt] = ageRange[age[i]][1];
        ageGrpCnt++;
    }
    
	fAttr.AgeGrpCnt = ageGrpCnt;
	
	SGVector<int> beauty;
	
    if (dat.HasMember("Beauty"))
    {
        const rapidjson::Value &bt = dat["Beauty"];
        
        if (bt.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < bt.Size(); i++)
            {
				if (bt[i].IsInt())
				{
                	beauty.append(bt[i].GetInt());
				}
            }
        }
    }
    
   	int beautyRange[BG_Count][2] = { {0, 9}, {10, 29}, {30, 69}, {70, 89}, {90, 100 } };
    int beautyGrpCnt = 0;
    
    for (int i = 0; i < beauty.size(); i++)
    {
        fAttr.MinBeauty[beautyGrpCnt] = beautyRange[beauty[i]][0];
        fAttr.MaxBeauty[beautyGrpCnt] = beautyRange[beauty[i]][1];
        beautyGrpCnt++;
    }
    
	fAttr.BeautyGrpCnt = beautyGrpCnt;

	SGVector<int> expression;
	
    if (dat.HasMember("Expression"))
    {
        const rapidjson::Value &es = dat["Expression"];
        
        if (es.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < es.Size(); i++)
            {
				if (es[i].IsInt())
				{
					expression.append(es[i].GetInt());
				}
            }
			
			if (expression.size())
			{
				for (int j = 0; j < expression.size(); j++)
				{
					sg_set_bit((uchar *)&fAttr.ExpressionFlags, expression[j]);
				}
			}
        }
    }

	SGVector<int> glasstype;
	
    if (dat.HasMember("GlassesType"))
    {
        const rapidjson::Value &gt = dat["GlassesType"];
        
        if (gt.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < gt.Size(); i++)
            {
				if (gt[i].IsInt())
				{
                	glasstype.append(gt[i].GetInt());
				}
            }

			 
			if (glasstype.size())
			{
				
				if(glasstype.contains(1))
				{
					fAttr.GlassFlags = 0xff;
					sg_clear_bit((uchar *)&fAttr.GlassFlags, GT_None);
				}

				
				if(glasstype.contains(0))
				{
					sg_set_bit((uchar *)&fAttr.GlassFlags, GT_None);
				}
			}
        }
    }
	
	SGVector<int> mouthmask;
	
    if (dat.HasMember("MouthMask"))
    {
        const rapidjson::Value &mm = dat["MouthMask"];
        
        if (mm.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < mm.Size(); i++)
            {
				if (mm[i].IsInt())
				{
                	mouthmask.append(mm[i].GetInt());
				}
            }
			
			if (mouthmask.size())
			{
				for (int j = 0; j < mouthmask.size(); j++)
				{
					sg_set_bit((uchar *)&fAttr.MouthMaskFlags, mouthmask[j]);
				}
			}
        }
    }

	SGVector<int> race;
	
    if (dat.HasMember("Race"))
    {
        const rapidjson::Value &ra = dat["Race"];
        
        if (ra.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < ra.Size(); i++)
            {
				if (ra[i].IsInt())
				{
					race.append(ra[i].GetInt());
				}
            }
			
			if (race.size())
			{
				for (int j = 0; j < race.size(); j++)
				{
					sg_set_bit((uchar *)&fAttr.RaceFlags, race[j]);
				}
			}
        }
    }
	
    AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
    AICount_t rc = pFm->searchSnapedFaces(start, end, alarmGrps, chnFlags, fAttr, features, simlarity, true, sortType);

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", rc.ResultCnt, doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::getSnapedFaces(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    RS_U32 start = AiTools::toUInt(dat, "StartIndex", 0);
    RS_U32 count = AiTools::toUInt(dat, "Count", 1);
    bool bMatchedFaces = AiTools::toUInt(dat, "MatchedFaces", 0);
    bool bSimple = AiTools::toUInt(dat, "SimpleInfo", false);
    bool bNeedTime = AiTools::toUInt(dat, "NeedTime", false);
    bool bWithFaceImg = bSimple ? false : AiTools::toUInt(dat, "WithFaceImage", true);
    bool bWithBodyImg = bSimple ? false : AiTools::toUInt(dat, "WithBodyImage", false);
    bool bWithBgImg = bSimple ? false : AiTools::toUInt(dat, "WithBackgroud", false);
    bool bWithFeature = bSimple ? false : AiTools::toUInt(dat, "WithFeature", false);

    AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
    
    SnapedFaceResult result = pFm->getSnapedFaces(start, count, bWithFaceImg, bWithBodyImg, bWithBgImg, bWithFeature);
                                                  
    SGList<SAISnapedFaceInfo> &faces = result.Faces;

    for (int i = 0; i < faces.size(); i++)
    {
        SnapedFaceInfo &fc = *faces[i];
        
        if (!bMatchedFaces)
        {
            fc.Similarity = -1;
            fc.MatchedId = -1;
        }
    }

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("TotalCount", result.TotalCount, doc->GetAllocator());
    doc->AddMember("Count", faces.size(), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    AiTools::toJson(*doc, *doc, faces, bSimple, bNeedTime);
    doc->cache(faces);

    if(start + count >= pFm->cacheSize())
	{
		pFm->releaseCache();
		DEBUG("m_MallocTrim(0)!!!");
		malloc_trim(0);
	}

    return doc;
}

AiTools::SDocument AINetSession::getSnapedFacesById(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    bool bWithFaceImg = AiTools::toUInt(dat, "WithFaceImage", true);
    bool bWithBodyImg = AiTools::toUInt(dat, "WithBodyImage", false);
    bool bWithBgImg = AiTools::toUInt(dat, "WithBackgroud", false);
    bool bWithFeature = AiTools::toUInt(dat, "WithFeature", false);

    SGVector<AIDiskId_t> ids;
    
    if (dat.HasMember("UUIds"))
    {
        const rapidjson::Value &uuids = dat["UUIds"];
        
        if (uuids.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < uuids.Size(); i++)
            {
            	AIDiskId_t id;
				if (AiTools::toDiskId(id, uuids[i]))
                {
                	ids.append(id);
				}
			}
        }
    }

    if (ids.size())
    {
        AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
        
        SGList<SAISnapedFaceInfo> faces(pFm->getSnapedFaces(ids, bWithFaceImg, bWithBodyImg, bWithBgImg, bWithFeature));
        
        for (int i = 0; i < faces.size(); i++)
        {
            SnapedFaceInfo &fc = *faces[i];
            fc.Similarity = -1;
            fc.MatchedId = -1;
        }

        doc->AddMember("Result", 0, doc->GetAllocator());
        doc->AddMember("Count", faces.size(), doc->GetAllocator());
        doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

        AiTools::toJson(*doc, *doc, faces);
        doc->cache(faces);
    }

    return doc;
}

AiTools::SDocument AINetSession::getSnapedFeaturesId(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    RS_U32 start = AiTools::toUInt(dat, "StartIndex", 0);
    RS_U32 count = AiTools::toUInt(dat, "Count", 1);

    AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
    SGVector<AIFeatureID> ftInfos = pFm->getSnapedFeaturesId(start, count);

	rapidjson::Value uuids(rapidjson::kArrayType);
	
	for (int i = 0; i < ftInfos.size(); i++)
	{
		SharedCArray sid(AiTools::base64Encode(&ftInfos[i], sizeof(AIDiskId_t)));
		doc->pushBack(uuids, sid);
	}
	
    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("UUIds", uuids, doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::filterSnapedFaces(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    RS_U32 interval = AiTools::toUInt(dat, "MinInterval", 0);
    RS_U32 similarity = AiTools::toUInt(dat, "Similarity", 70);

    AIFeatureID f;
    SGVector<AIFeatureID> ftIdxs;
    
    if (dat.HasMember("Filter") && dat.HasMember("FtIdSet"))
    {
        const rapidjson::Value &filter = dat["Filter"];
        const rapidjson::Value &idSet = dat["FtIdSet"];

        if (filter.IsObject() && idSet.IsObject())
        {
            auto it_uuid = filter.FindMember("UUId");
            
            if (it_uuid != filter.MemberEnd())
            {
                AiTools::toFeatureID(f, it_uuid->value);
			}
			
            if (idSet.HasMember("UUIds"))
            {
                const rapidjson::Value &uuids = idSet["UUIds"];
                
                if (uuids.IsArray())
                {
                    ftIdxs.resize(uuids.Size());
                    
                    for (rapidjson::SizeType i = 0; i < uuids.Size(); i++)
                    {
                        AiTools::toFeatureID(ftIdxs[i], uuids[i]);
					}
                }
            }
        }
    }

    rapidjson::Value uuids(rapidjson::kArrayType);
    rapidjson::Value counting(rapidjson::kArrayType);

    if (ftIdxs.size())
    {
        AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
        
        SGVector<AIFilterInfo> matchedIds(pFm->filterSnapedFaces(f, ftIdxs, interval, similarity));
        
        for (int i = 0; i < matchedIds.size(); i++)
        {
        	SharedCArray sid(AiTools::base64Encode(&matchedIds[i].Id, sizeof(AIDiskId_t)));
			doc->pushBack(uuids, sid);
            counting.PushBack(matchedIds[i].bValid, doc->GetAllocator());
        }
    }

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", uuids.Size(), doc->GetAllocator());
    doc->AddMember("MatchedIds", uuids, doc->GetAllocator());
    doc->AddMember("Counting", counting, doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::matchedAddedFaces(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    RS_U32 similarity = AiTools::toUInt(dat, "Similarity", 70);

    SGVector<qint64> grps;
    
    if (dat.HasMember("GrpIds"))
    {
        const rapidjson::Value &grpIds = dat["GrpIds"];
        
        if (grpIds.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < grpIds.Size(); i++)
            {
                if (grpIds[i].IsInt64())
                {
                	grps.append(grpIds[i].GetInt64());
				}
			}
        }
    }

    SGVector<AIDiskId_t> snapIds;
    
    if (dat.HasMember("UUIds"))
    {
        const rapidjson::Value &uuids = dat["UUIds"];
        
        if (uuids.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < uuids.Size(); i++)
            {
                AIDiskId_t id;
                
                if (AiTools::toDiskId(id, uuids[i]))
				{
                    snapIds.append(id);
                }
            }
        }
    }

    rapidjson::Value faceIds(rapidjson::kArrayType);
    
    if (snapIds.size())
    {
        AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
        SGVector<qint64> matchedIds(pFm->matchAddedFaces(grps, snapIds, similarity));

        for (int i = 0; i < matchedIds.size(); i++)
        {
            faceIds.PushBack((int64_t)matchedIds[i], doc->GetAllocator());
		}
    }

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("FaceIds", faceIds, doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::stopSearch(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    int rc = AORT_SUCCESS;
    
    SGVector<int> egs(engines(dat));
    
    if (egs.isEmpty())
    {
        rc = AORT_NOT_EXIST;
    }
    else
    {
        for (int i = 0; i < egs.size(); i++)
        {
            if (egs[i])
            {
                m_pFmEng1->releaseCache();
			}
            else
            {
            	m_pFmEng0->releaseCache();
			}
        }
    }

    doc->AddMember("Result", rc, doc->GetAllocator());

    return doc;
}

SGVector<int> AINetSession::engines(rapidjson::Value &dat) const
{
    SGVector<int> egs;
    
    if (dat.HasMember("Engine"))
    {
        const rapidjson::Value &engine = dat["Engine"];
        
        if (engine.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < engine.Size(); i++)
            {
                egs.append(engine[i].GetUint());
			}
        }
        else if (engine.IsUint())
        {
            egs.append(engine.GetUint());
        }
    }

    return egs;
}

AiTools::SDocument AINetSession::addCompareFaces(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("FaceInfo"))
    {
        bool bWithImg = AiTools::toUInt(dat, "WithImage", false);
        bool bWithFeature = AiTools::toUInt(dat, "WithFeature", true);

        rapidjson::Value &fa = dat["FaceInfo"];
        SGList<FaceInfo> faces(AiTools::toFaces(fa));

        rapidjson::Value results(rapidjson::kArrayType);

        RS_S64 grpId = m_pDB->getInternalGroupId(DLDT_Face);

        SGVector<int> ftRes;

        ftRes = FeatureCalculator::calcFeatures(faces);

        for (int i = 0; i < faces.size(); i++)
        {
            faces[i].GrpId = grpId;
            int rc = AORT_DB_EXEC_FAILED;
            
            if (ftRes[i] == FCS_Success)
            {
                rc = m_pDB->addInternalFace(faces[i], true, true);
            }
            else
            {
                rc = ftRes[i] == FCS_NoFeature ? AORT_CALC_FEATURE_FAILED
                                               : AORT_NO_USABLE_IPC;
            }

            if (!bWithImg)
            {
                faces[i].Image.clear();
			}
			
            if (!bWithFeature)
            {
                faces[i].Feature.clear();
			}

            results.PushBack(rc, doc->GetAllocator());
        }
        
        doc->AddMember("Result", results, doc->GetAllocator());
        doc->AddMember("Count", faces.size(), doc->GetAllocator());
        doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

        AiTools::toJson(*doc, *doc, faces);
        doc->cache(faces);
    }

    return doc;
}

AiTools::SDocument AINetSession::searchSnapedObjects(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    record_time_t start = AiTools::toRecTime(dat, "StartTime");
    record_time_t end = AiTools::toRecTime(dat, "EndTime");
    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);

    int chnCnt = MAX_CHN_NUM;
    SGBitArray chnFlags;
    
    if (dat.HasMember("Chn"))
    {
        const rapidjson::Value &ca = dat["Chn"];
        
        if (ca.IsArray())
        {
            chnFlags.fill(chnCnt);
            
            for (rapidjson::SizeType i = 0; i < ca.Size(); i++)
            {
                chnFlags.setBit(ca[i].GetUint());
			}
        }
    }
    
    if (chnFlags.isEmpty())
    {
        chnFlags.fill(chnCnt, true);
	}

    SGVector<int> types;
    
    if (dat.HasMember("Type"))
    {
        const rapidjson::Value &tp = dat["Type"];
        
        if (tp.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < tp.Size(); i++)
            {
                types.append(tp[i].GetInt());
			}
        }
    }

    if (dat.HasMember("MultiType"))
    {
        const rapidjson::Value &multitype = dat["MultiType"];
        
        if (multitype.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < multitype.Size(); i++)
            {
                if (multitype[i].IsString())
                {
                    std::string multitypeString = multitype[i].GetString();
                    if (multitypeString == "all")
                    {
                        types.append(23);   
                    }
                }
            }
        }
    }

    AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
    AICount_t rc = pFm->searchSnapedObjects(start, end, chnFlags, types);

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", (rc.ResultCnt > 0 ?  rc.ResultCnt : 0), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::getSnapedObjects(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    RS_U32 start = AiTools::toUInt(dat, "StartIndex", 0);
    RS_U32 count = AiTools::toUInt(dat, "Count", 1);
    bool bSimple = AiTools::toUInt(dat, "SimpleInfo", false);
    bool bWithObjImg = bSimple ? false : AiTools::toUInt(dat, "WithObjectImage", false);
    bool bWithBgImg = bSimple ? false : AiTools::toUInt(dat, "WithBackgroud", false);

    AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
    SnapedObjResult result = pFm->getSnapedObjects(start, count, bWithObjImg, bWithBgImg);
    SGList<SAISnapedObjInfo> &objects = result.Objects;

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("TotalCount", result.TotalCount, doc->GetAllocator());
    doc->AddMember("Count", objects.size(), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    AiTools::toJson(*doc, *doc, objects, bSimple);
    doc->cache(objects);

    return doc;
}

AiTools::SDocument AINetSession::getSnapedObjectsById(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    bool bWithObjImg = AiTools::toUInt(dat, "WithObjectImage", false);
    bool bWithBgImg = AiTools::toUInt(dat, "WithBackgroud", false);

    SGVector<AIDiskId_t> ids;
    
    if (dat.HasMember("UUIds"))
    {
        const rapidjson::Value &uuids = dat["UUIds"];
        
        if (uuids.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < uuids.Size(); i++)
            {
				AIDiskId_t id;
				
                if (AiTools::toDiskId(id, uuids[i]))
                {
                    ids.append(id);
				}
			}
        }
    }

    if (ids.size())
    {
        AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
        SGList<SAISnapedObjInfo> objs(pFm->getSnapedObjects(ids, bWithObjImg, bWithBgImg));

        doc->AddMember("Result", 0, doc->GetAllocator());
        doc->AddMember("Count", objs.size(), doc->GetAllocator());
        doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

        AiTools::toJson(*doc, *doc, objs);
        doc->cache(objs);
    }

    return doc;
}

AiTools::SDocument AINetSession::searchFaceStatistics(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    record_time_t start = AiTools::toRecTime(dat, "StartTime");
    record_time_t end = AiTools::toRecTime(dat, "EndTime");
    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);

    AILogSearchReq req;
    req.StartTime = AiTools::recTimeToTime_t(start);
    req.EndTime = AiTools::recTimeToTime_t(end);

    if (dat.HasMember("Group")) 
	{
        const rapidjson::Value &ga = dat["Group"];
        
        if (ga.IsArray() && ga.Size() > 0) 
		{
            req.Groups.resize(ga.Size());
            
            for (rapidjson::SizeType i = 0; i < ga.Size(); i++)
            {
                req.Groups[i] = ga[i].GetInt64();
			}
        }
    }

    int chnCnt = MAX_CHN_NUM;
    
    if (dat.HasMember("Chn"))
	{
        const rapidjson::Value &ca = dat["Chn"];
        
        if (ca.IsArray()) 
		{
            req.ChnFlags.fill(chnCnt);
            
            for (rapidjson::SizeType i = 0; i < ca.Size(); i++)
            {
            	req.ChnFlags.setBit(ca[i].GetUint());
			}
        }
    }

    if (req.ChnFlags.allCleared())
    {
        req.ChnFlags = SGBitArray();
	}
	
    AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
    int rc = pFm->searchLog(req);
	
    doc->AddMember("Result", rc > 0 ? 0 : rc, doc->GetAllocator());
    doc->AddMember("Count", rc >= 0 ? rc : 0, doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::getFaceStatistics(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);
    RS_U32 start = AiTools::toUInt(dat, "StartIndex", 0);
    RS_U32 count = AiTools::toUInt(dat, "Count", 1);

    AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
    SGList<AILogInfo> logs(pFm->getLogs(start, count));

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", logs.size(), doc->GetAllocator());

    rapidjson::Value infos(rapidjson::kArrayType);
    
    for (int i = 0; i < logs.size(); i++) 
	{
        rapidjson::Value lg(rapidjson::kObjectType);
        lg.AddMember("Group", (int64_t)logs[i].Grp, doc->GetAllocator());
        lg.AddMember("Chn", (int64_t)logs[i].Chn, doc->GetAllocator());

		lg.AddMember("StrChn", "CH1", doc->GetAllocator());
        lg.AddMember("Time", (int64_t)logs[i].Time, doc->GetAllocator());
        infos.PushBack(lg, doc->GetAllocator());
    }

    doc->AddMember("Statistics", infos, doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::getObjectStatistics(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);

    SGVector<qint64> startSecs;
    
    if (dat.HasMember("TimePoints"))
    {
        const rapidjson::Value &tps = dat["TimePoints"];
        
        if (tps.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < tps.Size(); i++)
            {
                const rapidjson::Value &tp = tps[i];
                
                if (!tp.IsString())
                {
                    break;
				}
				
                record_time_t dt = AiTools::toRecTime(tp);
                startSecs.append(AiTools::recTimeToTime_t(dt));
            }
        }
    }

    rapidjson::Value objCnt(rapidjson::kArrayType);
    int rc = AORT_SUCCESS;

    if (startSecs.size() >= 2)
    {
        int chnCnt = MAX_CHN_NUM;
        SGBitArray chnFlags;
        
        if (dat.HasMember("Chn"))
        {
            const rapidjson::Value &ca = dat["Chn"];
            
            if (ca.IsArray())
            {
                chnFlags.fill(chnCnt);
                
                for (rapidjson::SizeType i = 0; i < ca.Size(); i++)
                {
                    chnFlags.setBit(ca[i].GetUint());
				}
            }
        }

        if (chnFlags.isEmpty())
        {
            chnFlags.fill(chnCnt, true);
		}

        quint32 typeFlags = 0x0;
        
        if (dat.HasMember("Type"))
        {
            const rapidjson::Value &tp = dat["Type"];
            
            if (tp.IsArray())
            {
                for (rapidjson::SizeType i = 0; i < tp.Size(); i++)
                {
                    int type = tp[i].GetInt();
                    
                    if (type >= 0 && type < 32)
                    {
                        sg_set_bit(&typeFlags, type);
					}
                }
            }
        }

        AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
        SGVector<int> overview(pFm->getLogOverview(startSecs, chnFlags, typeFlags));

        for (int i = 0; i < overview.size(); i++)
        {
            objCnt.PushBack(overview[i], doc->GetAllocator());
		}
    }
    else
    {
        rc = AORT_INVALID_PARAM;
    }

	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

    doc->AddMember("Result", rc, doc->GetAllocator());
    doc->AddMember("ObjectCount", objCnt, doc->GetAllocator());
    doc->AddMember("DateFormat", 0, doc->GetAllocator());
    doc->AddMember("DeviceName", std::string(pstKeyParam->DeviceName), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::getCcStatistics(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    int chn = AiTools::toInt(dat, "chn", -1);
    record_time_t dt = AiTools::toRecTime(dat, "date");

    SGStringList reports, detects;
    reports << "day" << "week" << "month" << "year";
    detects << "motion" << "human" << "vehicle";

    int reportOpt[] = { CCRT_DailyReport, CCRT_WeekReport, CCRT_MonthReport, CCRT_YearReport };
    int detectOpt[] = { CCOT_Motion, CCOT_Human, CCOT_Vehicle };

    SGByteArray sReportType, sDetectType;
    AiTools::toByteArray(dat, "reportType", sReportType);
    AiTools::toByteArray(dat, "detectType", sDetectType);

    int reportType = reports.indexOf(sReportType.constData());
    int detectType = detects.indexOf(sDetectType.constData());

    bool bOk = false;
    StatisticsManager *pSm = StatisticsManager::self();
    
    if (pSm && chn >= 0 && reportType >= 0 && detectType >= 0 && dt.datetime != 0)
    {
        reportType = reportOpt[reportType];
        detectType = detectOpt[detectType];

        CCReportInfo info;
        bOk = pSm->getCcReport(chn, 
        					   SGDateTime(SGDate(dt.year + 2000, dt.month, dt.day), SGTime(dt.hour, dt.minute, dt.second)),
                               reportType, detectType, info);

        rapidjson::Value inCount(rapidjson::kArrayType);
        rapidjson::Value outCount(rapidjson::kArrayType);

        if (bOk)
        {
            for (int i = 0; i < info.Count; i++)
            {
                inCount.PushBack(info.Num[i][CCCT_CrossIn], doc->GetAllocator());
                outCount.PushBack(info.Num[i][CCCT_CrossOut], doc->GetAllocator());
            }
        }

        doc->AddMember("inCount", inCount, doc->GetAllocator());
        doc->AddMember("outCount", outCount, doc->GetAllocator());
    }

    if (dat.HasMember("reportType"))
    {
        doc->AddMember("reportType", dat["reportType"], doc->GetAllocator());
	}

    if (dat.HasMember("detectType"))
    {
        doc->AddMember("detectType", dat["detectType"], doc->GetAllocator());
	}

    const char *sret = bOk ? "success" : "failed";
    doc->AddMember("result", rapidjson::StringRef(sret), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::getHeatMapStatistics(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    int chn = AiTools::toInt(dat, "chn", -1);
    int startHour = AiTools::toUInt(dat, "startHour", 0);
    int endHour = AiTools::toUInt(dat, "endHour", 23);
    bool bGetSpaceMap = AiTools::toUInt(dat, "getSpaceMap", false);
    record_time_t dt = AiTools::toRecTime(dat, "date");

    SGStringList reports, detects;
    reports << "day" << "week" << "month" << "year";
    detects << "motion" << "face";

    int reportOpt[] = { HMRT_DailyReport, HMRT_WeekReport, HMRT_MonthReport, HMRT_YearReport };
    int detectOpt[] = { HMOT_Motion, HMOT_Face };

    SGByteArray sReportType, sDetectType;
    AiTools::toByteArray(dat, "reportType", sReportType);
    AiTools::toByteArray(dat, "detectType", sDetectType);

    int reportType = reports.indexOf(sReportType.constData());
    int detectType = detects.indexOf(sDetectType.constData());

    bool bOk = false;
    StatisticsManager *pSm = StatisticsManager::self();
    
    if (pSm && chn >= 0 && reportType >= 0 && detectType >= 0 && dt.datetime != 0)
    {
        reportType = reportOpt[reportType];
        detectType = detectOpt[detectType];

        SGVector<char> report;
        bOk = pSm->getHeatMapReport(chn, SGDate(dt.year + 2000, dt.month, dt.day),
                                    startHour, endHour, reportType, detectType,
                                    bGetSpaceMap, report);
                                    
        HeatMapReportInfo *pInfo = (HeatMapReportInfo *)report.constData();
        
        if (bOk)
        {
            if (bGetSpaceMap)
            {
                doc->AddMember("heatMapWidth", pInfo->MapWidth, doc->GetAllocator());
                doc->AddMember("heatMapHeight", pInfo->MapHeight, doc->GetAllocator());

                rapidjson::Value spaceMap(rapidjson::kArrayType);
                
                for (uint bi = 0; bi < pInfo->SpaceMapBytes; bi++)
                {
                	spaceMap.PushBack(uint(pInfo->Data[bi]), doc->GetAllocator());
				}

                doc->AddMember("spaceHeatMap", spaceMap, doc->GetAllocator());

                SharedCArray bgImg;
                SnapBuffer buf;
                
                if (SnapManager::GetImage(buf, chn, 640, 480))
                {
                    bgImg = AiTools::base64Encode(buf.constData(), buf.size());
				}

                doc->addMember(*doc, "background", bgImg);
            }
            else
            {
                rapidjson::Value timeMap(rapidjson::kArrayType);
                
                for (int i = 0; i < pInfo->Count; i++)
                {
                    timeMap.PushBack(pInfo->TimeHeatMap[i], doc->GetAllocator());
				}

                doc->AddMember("timeHeatMap", timeMap, doc->GetAllocator());
            }
        }
    }

    if (dat.HasMember("reportType"))
    {
        doc->AddMember("reportType", dat["reportType"], doc->GetAllocator());
	}

    if (dat.HasMember("detectType"))
    {
        doc->AddMember("detectType", dat["detectType"], doc->GetAllocator());
	}
	
    if (dat.HasMember("getSpaceMap"))
    {
    	doc->AddMember("isSpaceMap", dat["getSpaceMap"], doc->GetAllocator());
	}
	
    const char *sret = bOk ? "success" : "failed";
    doc->AddMember("result", rapidjson::StringRef(sret), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::createDocument(rapidjson::Value &dat)
{
    AiTools::SDocument doc(boost::make_shared<AiTools::Document>());
    
    if (!dat.IsObject())
    {
        return doc;
	}
	
    if (dat.HasMember("MsgId"))
    {
    	doc->AddMember("MsgId", dat["MsgId"], doc->GetAllocator());
	}
	
    return doc;
}

void AINetSession::dump(const char *func, int line, const rapidjson::Value &dat)
{
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buf);
    dat.Accept(writer);
}

AiTools::SDocument AINetSession::facesOperation(rapidjson::Value &dat, int optType, std::string user_id)
{
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("FaceInfo"))
    {
        RS_S64 grpId = AiTools::toInt64(dat, "Group", -1);
        rapidjson::Value &fa = dat["FaceInfo"];
        SGList<FaceInfo> faces(AiTools::toFaces(fa));

		doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());
        doc->AddMember("Count", faces.size(), doc->GetAllocator());
        rapidjson::Value results(rapidjson::kArrayType);
        rapidjson::Value ids(rapidjson::kArrayType);
        rapidjson::Value md5s(rapidjson::kArrayType);

        SGVector<int> ftRes;
        
		if (optType == ADOT_Add || optType == ADOT_Modify)
		{
			ftRes = FeatureCalculator::calcFeatures(faces);
		}

        for (int i = 0; i < faces.size(); i++)
        {
            int rc = AORT_DB_EXEC_FAILED;
            
            switch (optType)
	        {
	            case ADOT_Add:
	            {
	                if (ftRes[i] == FCS_Success)
	                {
	                    rc = m_pDB->addFace(faces[i], true);
	                }
	                else if (ftRes[i] == FCS_CalcFormat)
	                {
	                    rc = AORT_INVALID_FORMAT;
	                }
	                else if (ftRes[i] == FCS_CalcRes)
	                {
	                    rc = AORT_INVALID_RES;
	                }
	                else if (ftRes[i] == FCS_CalcMem)
	                {
	                    rc = AORT_INVALID_MEM;
	                }
	                else
	                {
	                    rc = ftRes[i] == FCS_NoFeature ? AORT_CALC_FEATURE_FAILED
	                                                   : AORT_NO_USABLE_IPC;
	                }
	                break;
	            }
	            case ADOT_Modify:
	            {
	                if (ftRes[i] == FCS_Success)
	                {
	                    rc = m_pDB->modifyFace(faces[i], true);
	                }
	                else
	                {
	                    rc = ftRes[i] == FCS_NoFeature ? AORT_CALC_FEATURE_FAILED
	                                                   : AORT_NO_USABLE_IPC;
	                }
	                break;
	            }
	            case ADOT_Delete:
	            {
	                rc = m_pDB->deleteFace(faces[i], true);
	                break;
	            }
	            case ADOT_Move:
	            {
	                if (grpId >= 0)
	                {
	                    rc = m_pDB->changeFaceGroup(faces[i], grpId, true);
					}
	                break;
	            }
	            default:
	            	break;
	        }

            RS_U64 id = rc == AORT_SUCCESS ? faces[i].Id : -1;
            rapidjson::Value md5(rapidjson::kStringType);
            
            if (rc == AORT_SUCCESS && faces[i].MD5.size())
            {
                md5.SetString(faces[i].MD5.constData(), doc->GetAllocator());
            }
            else
            {
            	md5.SetString("", doc->GetAllocator());
            }

            results.PushBack(rc, doc->GetAllocator());
            ids.PushBack((int64_t)id, doc->GetAllocator());
            md5s.PushBack(md5, doc->GetAllocator());
        }
        
        doc->AddMember("Result", results, doc->GetAllocator());
        doc->AddMember("Id", ids, doc->GetAllocator());
        doc->AddMember("MD5", md5s, doc->GetAllocator());
    }

    return doc;
}

AiTools::SDocument AINetSession::facesOperationApi(rapidjson::Value &dat, int optType, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("FaceInfo"))
    {
        RS_S64 grpId = AiTools::toInt64(dat, "Group", -1);
        rapidjson::Value &fa = dat["FaceInfo"];
        SGList<FaceInfo> faces(AiTools::toFaces(fa));
        doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());
        doc->AddMember("Count", faces.size(), doc->GetAllocator());
        rapidjson::Value results(rapidjson::kArrayType);
        rapidjson::Value ids(rapidjson::kArrayType);
        rapidjson::Value md5s(rapidjson::kArrayType);

        SGVector<int> ftRes;
		if (optType == ADOT_Add || optType == ADOT_Modify)
		{
			ftRes = FeatureCalculator::calcFeatures(faces);
		}
		/*    "Image1" "Feature"，        "Image1" "Feature"（           ），    "Image1"      "Feature"，     "Image1" 
   		    "Image1" "Feature"     。*/
        if (optType == ADOT_Modify) {
            for (int i = 0; i < faces.size() && i < ftRes.size(); i++) 
            {
                if (faces[i].Image.isEmpty() && faces[i].Id >= 0)
                    ftRes[i] = FCS_Success;
            }
        }

        for (int i = 0; i < faces.size(); i++)
        {
            int rc = AORT_DB_EXEC_FAILED;
            
            switch (optType)
            {
	            case ADOT_Add:
	            {
	                if (ftRes[i] == FCS_Success)
	                {
	                    rc = m_pDB->addFace(faces[i], true);
	                }
	                else if (ftRes[i] == FCS_CalcFormat)
	                {
	                    rc = AORT_INVALID_FORMAT;
	                }
	                else if (ftRes[i] == FCS_CalcRes)
	                {
	                    rc = AORT_INVALID_RES;
	                }
	                else if (ftRes[i] == FCS_CalcMem)
	                {
	                    rc = AORT_INVALID_MEM;
	                }
	                else
	                {
	                    rc = ftRes[i] == FCS_NoFeature ? AORT_CALC_FEATURE_FAILED
	                                                   : AORT_NO_USABLE_IPC;
	                }
	            }
	                break;
	            case ADOT_Modify:
	           	{
	                if (ftRes[i] == FCS_Success)
	                {
	                    rc = m_pDB->modifyFace(faces[i], true);
	                }
	                else
	                {
	                    rc = ftRes[i] == FCS_NoFeature ? AORT_CALC_FEATURE_FAILED
	                                                   : AORT_NO_USABLE_IPC;
	                }
	            }
	            	break;
	            case ADOT_Delete:
	            {
	                rc = m_pDB->deleteFace(faces[i], true);
	            }
	            	break;
	            case ADOT_Move:
	            {
	            	if (grpId >= 0)
	                {
	                    rc = m_pDB->changeFaceGroup(faces[i], grpId, true);
					}
	            }
	            	break;
	            default:
	            	break;
            }

            RS_U64 id = rc == AORT_SUCCESS ? faces[i].Id : -1;
            rapidjson::Value md5(rapidjson::kStringType);
            
            if (rc == AORT_SUCCESS && faces[i].MD5.size())
            {
                md5.SetString(faces[i].MD5.constData(), doc->GetAllocator());
            }
            else
            {
            	md5.SetString("", doc->GetAllocator());
			}
			
            results.PushBack(rc, doc->GetAllocator());
            ids.PushBack((int64_t)id, doc->GetAllocator());
            md5s.PushBack(md5, doc->GetAllocator());
        }
        
        doc->AddMember("Result", results, doc->GetAllocator());
        doc->AddMember("Id", ids, doc->GetAllocator());
        doc->AddMember("MD5", md5s, doc->GetAllocator());
    }

    return doc;
}

AiTools::SDocument AINetSession::extraFacesOperation(rapidjson::Value &dat, int optType, std::string user_id)
{
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("ExtFaceInfo"))
    {
        rapidjson::Value &efa = dat["ExtFaceInfo"];
        SGList<ExtraFaceInfo> faces(AiTools::toExtraFaces(efa));

		doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());
        doc->AddMember("Count", faces.size(), doc->GetAllocator());
        rapidjson::Value results(rapidjson::kArrayType);
        rapidjson::Value ids(rapidjson::kArrayType);

        for (int i = 0; i < faces.size(); i++)
        {
            int rc = AORT_DB_EXEC_FAILED;
            
            switch (optType)
            {
	            case ADOT_Add:
	                rc = m_pDB->addExtraFaceImage(faces[i], true);
	                break;
	            case ADOT_Delete:
	                rc = m_pDB->deleteExtraFaceImage(faces[i], true);
	                break;
	            default:
	            	break;
            }

            RS_U64 id = rc == AORT_SUCCESS ? faces[i].Id : -1;
            results.PushBack(rc, doc->GetAllocator());
            ids.PushBack((int64_t)id, doc->GetAllocator());
        }
        
        doc->AddMember("Result", results, doc->GetAllocator());
        doc->AddMember("Id", ids, doc->GetAllocator());
    }

    return doc;
}

AiTools::SDocument AINetSession::extraFacesOperationApi(rapidjson::Value &dat, int optType, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("ExtFaceInfo"))
    {
        rapidjson::Value &efa = dat["ExtFaceInfo"];
        SGList<ExtraFaceInfo> faces(AiTools::toExtraFaces(efa));
		doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());
        doc->AddMember("Count", faces.size(), doc->GetAllocator());
        rapidjson::Value results(rapidjson::kArrayType);
        rapidjson::Value ids(rapidjson::kArrayType);

        for (int i = 0; i < faces.size(); i++)
        {
            int rc = AORT_DB_EXEC_FAILED;
            
            switch (optType)
            {
	            case ADOT_Add:
	                rc = m_pDB->addExtraFaceImage(faces[i], true);
	                break;
	            case ADOT_Delete:
	                rc = m_pDB->deleteExtraFaceImage(faces[i], true);
	                break;
	            default:
	            	break;
            }

            RS_U64 id = rc == AORT_SUCCESS ? faces[i].Id : -1;
            results.PushBack(rc, doc->GetAllocator());
            ids.PushBack((int64_t)id, doc->GetAllocator());
        }
        
        doc->AddMember("Result", results, doc->GetAllocator());
        doc->AddMember("Id", ids, doc->GetAllocator());
    }

    return doc;
}

AiTools::SDocument AINetSession::platesOperationApi(rapidjson::Value &dat, int optType, string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("PlateInfo"))
    {
        RS_S64 grpId = AiTools::toInt64(dat, "Group", -1);
        rapidjson::Value &pla = dat["PlateInfo"];
        SGList<PlateInfo> plates(AiTools::toPlates(pla));

        doc->AddMember("Count", plates.size(), doc->GetAllocator());
        rapidjson::Value results(rapidjson::kArrayType);

        SGVector<int> rcs(plates.size(), AORT_DB_EXEC_FAILED);
        
        switch (optType)
        {
            case ADOT_Add:
            {
            	rcs = m_pDB->addPlates(plates, true);
                break;
            }
            case ADOT_Modify:
            {
            	rcs = m_pDB->modifyPlates(plates, true);
                break;
            }
            case ADOT_Delete:
            {
                rcs = m_pDB->deletePlates(plates, true);
                break;
			}
            case ADOT_Move:
            {
                if (grpId >= 0)
                {
                    SGVector<SGByteArray> platesId;
                    
                    for (int i = 0; i < plates.size(); i++)
                    {
                    	platesId.append(plates[i].Id);
                    }

                    rcs = m_pDB->changePlatesGroup(platesId, grpId, true);
                }
                
                break;
            }
            default:
            	break;
        }

        for (int i = 0; i < rcs.size(); i++)
        {
            results.PushBack(rcs[i], doc->GetAllocator());
		}
		
        doc->AddMember("Result", results, doc->GetAllocator());
    }

    return doc;
}

AiTools::SDocument AINetSession::getDBPlatesCount(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("PlateInfo"))
    {
        rapidjson::Value &pla = dat["PlateInfo"];
        SGList<PlateInfo> plates(AiTools::toPlates(pla));
        
        if (plates.size())
        {
            int plateCnt = m_pDB->getDBPlateCount(plates.first());
            doc->AddMember("Result", plateCnt >= 0 ? 0 : plateCnt, doc->GetAllocator());
            doc->AddMember("Count", plateCnt >= 0 ? plateCnt : 0, doc->GetAllocator());
        }
    }

    return doc;
}

AiTools::SDocument AINetSession::getDBPlatesId(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));
    SGVector<SGByteArray> platesId;
    SGList<PlateInfo> cond;
    
    if (dat.HasMember("PlateInfo"))
    {
        rapidjson::Value &pla = dat["PlateInfo"];
        cond = AiTools::toPlates(pla);
    }

    if (cond.size() > 0)
    {
        platesId = m_pDB->getDBPlatesId(cond.first());
    }
    else
    {
        SGVector<RS_U32> grps;
        
        if (dat.HasMember("GrpId"))
        {
            const rapidjson::Value &ga = dat["GrpId"];
            
            if (ga.IsArray() && ga.Size() > 0)
            {
                grps.resize(ga.Size());
                
                for (rapidjson::SizeType i = 0; i < ga.Size(); i++)
                {
                    grps[i] = ga[i].GetInt64();
				}
            }
        }

        if (grps.size() > 0)
        {
            platesId = m_pDB->getDBPlatesId(grps);
		}
    }

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", platesId.size(), doc->GetAllocator());

    rapidjson::Value ids(rapidjson::kArrayType);
    
    for (int i = 0; i < platesId.size(); i++)
    {
        ids.PushBack(rapidjson::StringRef(AiTools::toCStr(platesId[i])), doc->GetAllocator());
	}
	
    doc->AddMember("PlatesId", ids, doc->GetAllocator());
    doc->cache(platesId);

    return doc;

}

AiTools::SDocument AINetSession::getDBPlatesById(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    SGVector<SGByteArray> platesId;
    
    if (dat.HasMember("PlatesId"))
    {
        const rapidjson::Value &jIds = dat["PlatesId"];
        
        if (jIds.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < jIds.Size(); i++)
            {
                SGByteArray id;
                AiTools::toByteArray(jIds[i], id);
                
                if (id.size() > 0)
                {
                    platesId.append(id);
				}
            }
        }
    }

    if (platesId.size())
    {
        SGList<PlateInfo> plates(m_pDB->getDBPlates(platesId, 0, platesId.size()));
        doc->AddMember("Result", 0, doc->GetAllocator());
        doc->AddMember("Count", plates.size(), doc->GetAllocator());
        AiTools::toJson(*doc, *doc, plates);
        doc->cache(plates);
    }
	
    return doc;
}

AiTools::SDocument AINetSession::searchSnapedPlates(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    record_time_t start = AiTools::toRecTime(dat, "StartTime");
    record_time_t end = AiTools::toRecTime(dat, "EndTime");
    RS_U32 maxErrCharCnt = AiTools::toUInt(dat, "MaxErrorCharCnt", 3);
    RS_U32 sortType = AiTools::toUInt(dat, "SortType", 0);
    RS_U32 engineId = AiTools::toUInt(dat, "Engine", 0);

    SGVector<qint64> alarmGrps;
    
    if (dat.HasMember("AlarmGroup"))
    {
        const rapidjson::Value &ga = dat["AlarmGroup"];
        
        if (ga.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < ga.Size(); i++)
            {
            	if(ga[i].IsInt())
                	alarmGrps.append(ga[i].GetInt64());
			}
        }
    }

    int chnCnt = MAX_CHN_NUM;
    SGBitArray chnFlags;
    
    if (dat.HasMember("Chn"))
    {
        const rapidjson::Value &ca = dat["Chn"];
        
        if (ca.IsArray())
        {
            chnFlags.fill(chnCnt);
            
            for (rapidjson::SizeType i = 0; i < ca.Size(); i++)
            {
                chnFlags.setBit(ca[i].GetUint());
			}
        }
    }

    if (chnFlags.isEmpty())
    {
        chnFlags.fill(chnCnt, true);
	}
	
    SGVector<SGByteArray> platesId;
    
    if (dat.HasMember("PlatesId"))
    {
        const rapidjson::Value &jIds = dat["PlatesId"];
        
        if (jIds.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < jIds.Size(); i++)
            {
                SGByteArray id;
                AiTools::toByteArray(jIds[i], id);
                
                if (id.size() > 0)
                {
                    platesId.append(id);
				}
            }
        }
    }

    AIFileManager *pFm = engineId ? m_pFmEng1 : m_pFmEng0;
    AICount_t rc = pFm->searchSnapedPlates(start, end, alarmGrps, chnFlags, platesId, maxErrCharCnt, sortType);

    doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", (rc.ResultCnt > 0 ?  rc.ResultCnt : 0), doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::accessOperationApi(rapidjson::Value &dat, int optType, string user_id)
{
	HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    if (dat.HasMember("AccessInfo"))
    {
        rapidjson::Value &pla = dat["AccessInfo"];
		bool forcemodifyimage = false;
        SGList<ACSUserInfo> acs(AiTools::toACS(pla,forcemodifyimage));

        doc->AddMember("Count", acs.size(), doc->GetAllocator());
        rapidjson::Value results(rapidjson::kArrayType);

        int rcs = AORT_DB_EXEC_FAILED;

        for (int userIndex = 0; userIndex < acs.size(); userIndex++)
        {
			switch (optType)
			{
				case ADOT_Add:
				{
	                rcs = m_pACSDB->addUser(acs[userIndex], true, true);
					if (rcs == 0)
	                {
	                    int cardSize = acs[userIndex].Cards.size();
	                    for (int cardIndex = 0; cardIndex < cardSize; cardIndex++)
	                    {
	                        acs[userIndex].Cards[cardIndex].UserId = acs[userIndex].Id; 
	                        rcs = m_pACSDB->addCard(acs[userIndex].Cards[cardIndex]);
	                        if (rcs != 0)
	                        {
	                            break;
	                        }
	                    }
	                }
					break;
				}
				case ADOT_Modify:
				{
					rcs = m_pACSDB->modifyUser(acs[userIndex], true, forcemodifyimage);
					if (rcs == 0)
					{
						int cardSize = acs[userIndex].Cards.size();
						for (int cardIndex = 0; cardIndex < cardSize; cardIndex++)
						{
                            acs[userIndex].Cards[cardIndex].UserId = acs[userIndex].Id;
							if(acs[userIndex].Cards[cardIndex].Id != -1)
							{
								rcs = m_pACSDB->modifyCard(acs[userIndex].Cards[cardIndex]);
								if (rcs != 0)
		                        {
		                            break;
		                        }
							}
							else
							{
								rcs = m_pACSDB->addCard(acs[userIndex].Cards[cardIndex]);
								if (rcs != 0)
		                        {
		                            break;
		                        }
							}
						}
					}
					break;
				}
				case ADOT_Delete:
				{
					rcs = m_pACSDB->deleteUser(acs[userIndex], true);
					break;
				}
	
				default:
					break;
			}
        }

        results.PushBack(rcs, doc->GetAllocator());
		
        doc->AddMember("Result", results, doc->GetAllocator());
    }

    return doc;
}

AiTools::SDocument AINetSession::getDBAccessByFilter(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
	mini_http::printJson(dat);
    AiTools::SDocument doc(createDocument(dat));

//    SGVector<SGByteArray> AccessId;
	AcsDBSearchReq cont{};
	cont.PhotoState = -1;
	cont.CardState = -1;
	cont.Gender = -1;

    if (dat.HasMember("CredentialStatus"))
    {
        const rapidjson::Value &jcss = dat["CredentialStatus"];
        
        if (jcss.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < jcss.Size(); i++)
            {
                SGByteArray cs;
                AiTools::toByteArray(jcss[i], cs);
                
                if (cs.size() > 0)
                {
                	if(!strncmp(cs.constData(),"credential_not_added",strlen(cs.constData())))
                	{
						cont.PhotoState = 0;
						cont.CardState = 0;
                	}
					else if(!strncmp(cs.constData(),"face_added",strlen(cs.constData())))
                	{
						cont.PhotoState = 1;
						cont.CardState = -1;
                	}
					else if(!strncmp(cs.constData(),"face_not_added",strlen(cs.constData())))
                	{
						cont.PhotoState = 0;
						cont.CardState = -1;
                	}
					else if(!strncmp(cs.constData(),"card_added",strlen(cs.constData())))
                	{
                		cont.PhotoState = -1;
						cont.CardState = 1;
                	}
					else if(!strncmp(cs.constData(),"card_no_added",strlen(cs.constData())))
                	{
                		cont.PhotoState = -1;
						cont.CardState = 0;
                	}
					else if(!strncmp(cs.constData(),"all",strlen(cs.constData())))
                	{
                		cont.PhotoState = -1;
						cont.CardState = -1;
                	}
				}
            }
        }
    }

	if (dat.HasMember("PersonType"))
    {
        const rapidjson::Value &jpts = dat["PersonType"];
        
        if (jpts.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < jpts.Size(); i++)
            {
                SGByteArray pt;
                AiTools::toByteArray(jpts[i], pt);
                
                if (pt.size() > 0)
                {
                    if (pt.size() > 0)
	                {
	                	if(!strncmp(pt.constData(),"administrator",strlen(pt.constData())))
	                	{
							cont.RoleFlags = 1;
	                	}
						else if(!strncmp(pt.constData(),"normal",strlen(pt.constData())))
	                	{
							cont.RoleFlags = 2;
	                	}
						else if(!strncmp(pt.constData(),"visitor",strlen(pt.constData())))
	                	{
							cont.RoleFlags = 3;
	                	}
						else if(!strncmp(pt.constData(),"blockList_user",strlen(pt.constData())))
	                	{
	                		cont.RoleFlags = 4;
	                	}
						else if(!strncmp(pt.constData(),"custom_user",strlen(pt.constData())))
	                	{
	                		cont.RoleFlags = 5;
	                	}
						else if(!strncmp(pt.constData(),"all",strlen(pt.constData())))
	                	{
	                		cont.RoleFlags = 0;
	                	}
					}
				}
            }
        }
    }

	if (dat.HasMember("UserID"))
    {
        const rapidjson::Value &juIds = dat["UserID"];

		if (juIds.IsString())
        {
			SGByteArray uuid;
            AiTools::toByteArray(juIds, uuid);

            if (uuid.size() > 0)
            {
                cont.Uuid = uuid;
			}
		}
    }

	if (dat.HasMember("Name"))
    {
        const rapidjson::Value &juIds = dat["Name"];

        if (juIds.IsString())
        {
			SGByteArray name;
            AiTools::toByteArray(juIds, name);

            if (name.size() > 0)
            {
                cont.Name = name;
			}
        }
    }

	if (dat.HasMember("CardNo"))
    {
        const rapidjson::Value &juIds = dat["CardNo"];

        if (juIds.IsString())
        {
            SGByteArray cardno;
            AiTools::toByteArray(juIds, cardno);

            if (cardno.size() > 0)
            {
                cont.CardId = cardno;
			}
        }
    }

	RS_U32 start = AiTools::toUInt(dat, "StartIndex", 0);
    RS_U32 count = AiTools::toUInt(dat, "Count", 1);
    bool bSimple = AiTools::toUInt(dat, "SimpleInfo", false);
	bool bWithImg = bSimple ? false : AiTools::toUInt(dat, "WithImage", false);
    bool bWithFeature = bSimple ? false : AiTools::toUInt(dat, "WithFeature", false);

	count = m_pACSDB->self()->getDBUserCount(cont,false);
	SGList<ACSUserInfo> acsinfo(m_pACSDB->self()->getUsers(cont,start,count,false,bSimple,bWithImg,bWithFeature));

	doc->AddMember("Result", 0, doc->GetAllocator());
    doc->AddMember("Count", acsinfo.size(), doc->GetAllocator());
    doc->AddMember("channel_max", GetMaxChnNum(), doc->GetAllocator());

    AiTools::toJson(*doc, *doc, acsinfo, bSimple);

	doc->cache(acsinfo);
	
    return doc;
}

AiTools::SDocument AINetSession::getDBAccessById(rapidjson::Value &dat, std::string user_id)
{
	HTTP_API_CALL_DBG
	mini_http::printJson(dat);
    AiTools::SDocument doc(createDocument(dat));

	bool bSimple = AiTools::toUInt(dat, "SimpleInfo", false);
	bool bWithImg = AiTools::toUInt(dat, "WithImage", false);
	bool bWithFeature = AiTools::toUInt(dat, "WithFeature", false);
    
    SGVector<int64_t> ids;
	
    if (dat.HasMember("Id"))
    {
        const rapidjson::Value &uIds = dat["Id"];
        
        if (uIds.IsArray())
        {
            for (rapidjson::SizeType i = 0; i < uIds.Size(); i++)
            {
                if (uIds[i].IsInt64())
                {
                   ids.append(uIds[i].GetInt64());
				}
			}
        }

		if (ids.size())
	    {
	        int cout = ids.size();
	        SGList<ACSUserInfo> acsinfo(m_pACSDB->self()->getUsers(ids, 0, cout, bSimple, bWithImg, bWithFeature));
	        
	        doc->AddMember("Result", 0, doc->GetAllocator());
	        doc->AddMember("Count", acsinfo.size(), doc->GetAllocator());
	        doc->AddMember("channel_max", MAX_CHN_NUM, doc->GetAllocator());

	        AiTools::toJson(*doc, *doc, acsinfo);
			doc->cache(acsinfo);
	    }
    }
	
    return doc;
}

AiTools::SDocument AINetSession::accessReadCardApi(rapidjson::Value &dat, std::string user_id)
{
    HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    doc->AddMember("CardNo", "112233", doc->GetAllocator());
    doc->AddMember("Result", 0, doc->GetAllocator());

    return doc;
}

AiTools::SDocument AINetSession::accessGenerateApi(rapidjson::Value &dat, std::string user_id)
{
    HTTP_API_CALL_DBG
    AiTools::SDocument doc(createDocument(dat));

    mini_http::printJson(dat);
    if (dat.HasMember("Id") && dat["Id"].IsInt64())
    {
        int64_t id = dat["Id"].GetInt64();
        SGByteArray qrcode = m_pACSDB->createUserQRCode(id);
        if (qrcode.isEmpty())
        {
            doc->AddMember("Result", "generate_error", doc->GetAllocator());
        }
        else
        {
            doc->AddMember("QRCode", rapidjson::StringRef(AiTools::toCStr(qrcode)), doc->GetAllocator());
            doc->AddMember("Result", 0, doc->GetAllocator());
        }
    }
    else
    {
        doc->AddMember("Result", "param_error", doc->GetAllocator());
    }
    return doc;
}

int AINetSession::processTask(TaskQueue::Task *t)
{
    pthread_mutex_lock(&mSendLocker);
    
    if (m_bClosed)
    {
        pthread_mutex_unlock(&mSendLocker);
        return 0;
    }
    
    pthread_mutex_unlock(&mSendLocker);

    NetReqInfo *pReq = static_cast<NetReqInfo *>(t);

    AiTools::SDocument doc;

    if (m_pDB || m_pACSDB) 
	{
		if(	!UserManage::judgeAuthority(atoi(pReq->user_id.c_str()), UserManage::UA_Param) && \
			(pReq->optType == OT_AddGroup || pReq->optType == OT_ModifyGroup || pReq->optType == OT_DeleteGroup || \
			pReq->optType == OT_AddFaces || pReq->optType == OT_ModifyFaces || pReq->optType == OT_DeleteFaces || \
			pReq->optType == OT_ChangeFacesGroup || pReq->optType == OT_AddExtraFaces || pReq->optType == OT_DeleteExtraFaces || \
			pReq->optType == OT_AddPlateGroup || pReq->optType == OT_ModifyPlateGroup || pReq->optType == OT_DeletePlateGroup || \
			pReq->optType == OT_AddPlates || pReq->optType == OT_ModifyPlates || pReq->optType == OT_DeletePlates || \
			pReq->optType == OT_ChangePlatesGroup || pReq->optType == OT_SearchDBFaces || pReq->optType == OT_SearchFaceStatistics || \
            pReq->optType == OT_GetObjectStatistics || pReq->optType == OT_GetDBPlatesId || pReq->optType == OT_GetDBPlatesById || \
            pReq->optType == OT_GetDBAccessByFilter || pReq->optType == OT_ModifyAccess || pReq->optType == OT_DeleteAccess || \
            pReq->optType == OT_ReadCardAccess || pReq->optType == OT_GenerateAccess || pReq->optType == OT_AddAccess))
		{
			doc = createDocument(pReq->doc);
			doc->AddMember("result", "failed", doc->GetAllocator());
		    doc->AddMember("reason", "No permission!", doc->GetAllocator());
		    doc->AddMember("error_code", "no_permission", doc->GetAllocator());
		    goto LABEL;
		}
		
        if (pReq->bhttpOpt)
        {
            switch (pReq->optType)
	        {
		        case OT_AddGroup:
		            doc = groupOperationApi(pReq->doc, DLDT_Face, ADOT_Add, pReq->user_id);
		            break;
		        case OT_ModifyGroup:
		            doc = groupOperationApi(pReq->doc, DLDT_Face, ADOT_Modify, pReq->user_id);
		            break;
		        case OT_DeleteGroup:
		            doc = groupOperationApi(pReq->doc, DLDT_Face, ADOT_Delete, pReq->user_id);
		            break;
		        case OT_GetGroup:
					doc = getGroups(pReq->doc, DLDT_Face, pReq->user_id);
		            break;
		        case OT_AddFaces:
		            doc = facesOperationApi(pReq->doc, ADOT_Add, pReq->user_id);
		            break;
		        case OT_ModifyFaces:
		            doc = facesOperationApi(pReq->doc, ADOT_Modify, pReq->user_id);
		            break;
		        case OT_DeleteFaces:
		            doc = facesOperationApi(pReq->doc, ADOT_Delete, pReq->user_id);
		            break;
		        case OT_ChangeFacesGroup:
		            doc = facesOperationApi(pReq->doc, ADOT_Move, pReq->user_id);
		            break;
		        case OT_AddExtraFaces:
		            doc = extraFacesOperationApi(pReq->doc, ADOT_Add, pReq->user_id);
		            break;
		        case OT_DeleteExtraFaces:
		            doc = extraFacesOperationApi(pReq->doc, ADOT_Delete, pReq->user_id);
		            break;
		        case OT_SearchDBFaces:
		            doc = searchDBFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetDBFaces:
		            doc = getDBFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetDBFacesById:
	            	doc = getDBFacesById(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetExtraFaces:
		            doc = getExtraFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetExtraFaceById:
		            doc = getExtraFaceById(pReq->doc, pReq->user_id);
		            break;
	            case OT_AddPlateGroup:
	                doc = groupOperationApi(pReq->doc, DLDT_Plate, ADOT_Add, pReq->user_id);
	                break;
	            case OT_ModifyPlateGroup:
	                doc = groupOperationApi(pReq->doc, DLDT_Plate, ADOT_Modify, pReq->user_id);
	                break;
	            case OT_DeletePlateGroup:
	                doc = groupOperationApi(pReq->doc, DLDT_Plate, ADOT_Delete, pReq->user_id);
	                break;
	            case OT_GetPlateGroup:
	                doc = getGroups(pReq->doc, DLDT_Plate, pReq->user_id);
	                break;
	            case OT_AddPlates:
	                doc = platesOperationApi(pReq->doc, ADOT_Add, pReq->user_id);
	                break;
	            case OT_ModifyPlates:
	                doc = platesOperationApi(pReq->doc, ADOT_Modify, pReq->user_id);
	                break;
	            case OT_DeletePlates:
	                doc = platesOperationApi(pReq->doc, ADOT_Delete, pReq->user_id);
	                break;
	            case OT_ChangePlatesGroup:
	                doc = platesOperationApi(pReq->doc, ADOT_Move, pReq->user_id);
	                break;
	            case OT_GetDBPlateCount:
	                doc = getDBPlatesCount(pReq->doc, pReq->user_id);
	                break;
	            case OT_GetDBPlatesId:
	                doc = getDBPlatesId(pReq->doc, pReq->user_id);
	                break;
	            case OT_GetDBPlatesById:
	                doc = getDBPlatesById(pReq->doc, pReq->user_id);
	                break;
		        case OT_SearchSnapedFaces:
		            doc = searchSnapedFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedFaces:
		            doc = getSnapedFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedFacesById:
		            doc = getSnapedFacesById(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedFeatruresId:
		            doc = getSnapedFeaturesId(pReq->doc, pReq->user_id);
		            break;
		        case OT_FilterSnapedFaces:
		            doc = filterSnapedFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_MatchAddedFaces:
		            doc = matchedAddedFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_AddCompareFaces:
		            doc = addCompareFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_SearchSnapedObjects:
		            doc = searchSnapedObjects(pReq->doc, pReq->user_id);
		            break;
	            case OT_SearchSnapedPlates:
	                doc = searchSnapedPlates(pReq->doc, pReq->user_id);
	                break;
		        case OT_GetSnapedObjects:
		            doc = getSnapedObjects(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedObjectsById:
		            doc = getSnapedObjectsById(pReq->doc, pReq->user_id);
		            break;
		        case OT_SearchFaceStatistics:
		            doc = searchFaceStatistics(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetFaceStatistics:
		            doc = getFaceStatistics(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetObjectStatistics:
		            doc = getObjectStatistics(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetDBFacesId:
		            doc = getDBFacesId(pReq->doc, pReq->user_id);
		            break;
		        case OT_StopSearchSnapedFaces:
		        case OT_StopSearchSnapedObjects:
		            doc = stopSearch(pReq->doc,pReq->user_id);
		            break;
				case OT_GetCCStatistics:
	            	doc = getCcStatistics(pReq->doc, pReq->user_id);
	            	break;
	        	case OT_GetHeatMapStatistics:
	            	doc = getHeatMapStatistics(pReq->doc, pReq->user_id);
	            	break;
                    case OT_GetDBAccessByFilter:
                    doc = getDBAccessByFilter(pReq->doc, pReq->user_id);
                    break;
				case OT_GetDBAccessById:
                    doc = getDBAccessById(pReq->doc, pReq->user_id);
                    break;
				case OT_ModifyAccess:
					doc = accessOperationApi(pReq->doc, ADOT_Modify, pReq->user_id);
					break;
				case OT_DeleteAccess:
					doc = accessOperationApi(pReq->doc, ADOT_Delete, pReq->user_id);
					break;
                case OT_AddAccess:
                    doc = accessOperationApi(pReq->doc, ADOT_Add, pReq->user_id);
                    break;
                case OT_ReadCardAccess:
                    doc = accessReadCardApi(pReq->doc, pReq->user_id);
                    break;
                case OT_GenerateAccess:
                    doc = accessGenerateApi(pReq->doc, pReq->user_id);
                    break;
		        default:
		            rapidjson::Value v;
		            doc = createDocument(v);
		    }
        }
        else
        {
	        switch (pReq->optType)
		    {
		        case OT_AddGroup:
		            doc = groupOperation(pReq->doc, ADOT_Add, pReq->user_id);
		            break;
		        case OT_ModifyGroup:
		            doc = groupOperation(pReq->doc, ADOT_Modify, pReq->user_id);
		            break;
		        case OT_DeleteGroup:
		            doc = groupOperation(pReq->doc, ADOT_Delete, pReq->user_id);
		            break;
		        case OT_GetGroup:
					doc = getGroups(pReq->doc, DLDT_Face, pReq->user_id);
		            break;
		        case OT_AddFaces:
		            doc = facesOperation(pReq->doc, ADOT_Add, pReq->user_id);
		            break;
		        case OT_ModifyFaces:
		            doc = facesOperation(pReq->doc, ADOT_Modify, pReq->user_id);
		            break;
		        case OT_DeleteFaces:
		            doc = facesOperation(pReq->doc, ADOT_Delete, pReq->user_id);
		            break;
		        case OT_ChangeFacesGroup:
		            doc = facesOperation(pReq->doc, ADOT_Move, pReq->user_id);
		            break;
		        case OT_AddExtraFaces:
		            doc = extraFacesOperation(pReq->doc, ADOT_Add, pReq->user_id);
		            break;
		        case OT_DeleteExtraFaces:
		            doc = extraFacesOperation(pReq->doc, ADOT_Delete, pReq->user_id);
		            break;
		        case OT_SearchDBFaces:
		            doc = searchDBFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetDBFaces:
		            doc = getDBFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetDBFacesById:
	            	doc = getDBFacesById(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetExtraFaces:
		            doc = getExtraFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetExtraFaceById:
		            doc = getExtraFaceById(pReq->doc, pReq->user_id);
		            break;
		        case OT_SearchSnapedFaces:
		            doc = searchSnapedFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedFaces:
		            doc = getSnapedFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedFacesById:
		            doc = getSnapedFacesById(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedFeatruresId:
		            doc = getSnapedFeaturesId(pReq->doc, pReq->user_id);
		            break;
		        case OT_FilterSnapedFaces:
		            doc = filterSnapedFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_MatchAddedFaces:
		            doc = matchedAddedFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_AddCompareFaces:
		            doc = addCompareFaces(pReq->doc, pReq->user_id);
		            break;
		        case OT_SearchSnapedObjects:
		            doc = searchSnapedObjects(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedObjects:
		            doc = getSnapedObjects(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetSnapedObjectsById:
		            doc = getSnapedObjectsById(pReq->doc, pReq->user_id);
		            break;
		        case OT_SearchFaceStatistics:
		            doc = searchFaceStatistics(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetFaceStatistics:
		            doc = getFaceStatistics(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetObjectStatistics:
		            doc = getObjectStatistics(pReq->doc, pReq->user_id);
		            break;
		        case OT_GetDBFacesId:
		            doc = getDBFacesId(pReq->doc, pReq->user_id);
		            break;
		        case OT_StopSearchSnapedFaces:
		        case OT_StopSearchSnapedObjects:
		            doc = stopSearch(pReq->doc, pReq->user_id);
		            break;
				case OT_GetCCStatistics:
		        	doc = getCcStatistics(pReq->doc, pReq->user_id);
		        	break;
		    	case OT_GetHeatMapStatistics:
		        	doc = getHeatMapStatistics(pReq->doc, pReq->user_id);
		        	break;
		        default:
		            rapidjson::Value v;
		            doc = createDocument(v);
		    }
		}
    } 
	else 
	{
        doc = createDocument(pReq->doc);
        doc->AddMember("Result", AORT_NO_DB, doc->GetAllocator());
    }
LABEL:
    pthread_mutex_lock(&mSendLocker);
    
    if (m_bClosed)
    {
        pthread_mutex_unlock(&mSendLocker);
        return 0;
    }
	
	if (pReq->bhttpOpt)
	{
	    web::http_ai &phttpAi = web::http_ai::instance();
	    phttpAi.LinkWriteNotify(pReq->conn, *doc);
	    pthread_mutex_unlock(&mSendLocker);
	}

    return 0;
}


void AINetSession::getAIJson(int type, hl::json::document &rsApiDocRec, hl::json::document &rsApiRes, std::string user_id)
{
    
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    rsApiDocRec.Accept(writer);
    std::string data = buffer.GetString();
    rapidjson::Document document;
    document.Parse(data.c_str(), data.size());
    rapidjson::Value &dat = document;

    
    AiTools::SDocument doc;
    switch (type)
    {
	    case OT_GetGroup:
			doc = getGroups(dat, DLDT_Face, user_id);
	        break;
	    case OT_AddFaces:
	        doc = facesOperationApi(dat, ADOT_Add, user_id);
	        break;
	    case OT_ModifyFaces:
            doc = facesOperationApi(dat, ADOT_Modify, user_id);
            break;
        case OT_DeleteFaces:
            doc = facesOperationApi(dat, ADOT_Delete, user_id);
            break;
        case OT_ChangeFacesGroup:
            doc = facesOperationApi(dat, ADOT_Move, user_id);
            break;
        case OT_AddExtraFaces:
            doc = extraFacesOperationApi(dat, ADOT_Add, user_id);
            break;
        case OT_DeleteExtraFaces:
            doc = extraFacesOperationApi(dat, ADOT_Delete, user_id);
            break;
        case OT_SearchDBFaces:
            doc = searchDBFaces(dat, user_id);
            break;
        case OT_GetDBFaces:
            doc = getDBFaces(dat, user_id);
            break;
        case OT_GetDBFacesById:
            doc = getDBFacesById(dat, user_id);
            break;
        case OT_GetExtraFaces:
            doc = getExtraFaces(dat, user_id);
            break;
        case OT_GetExtraFaceById:
            doc = getExtraFaceById(dat, user_id);
            break;
        case OT_GetPlateGroup:
            doc = getGroups(dat, DLDT_Plate, user_id);
            break;
        case OT_AddPlates:
            doc = platesOperationApi(dat, ADOT_Add, user_id);
            break;
        case OT_ModifyPlates:
            doc = platesOperationApi(dat, ADOT_Modify, user_id);
            break;
        case OT_DeletePlates:
            doc = platesOperationApi(dat, ADOT_Delete, user_id);
            break;
        case OT_ChangePlatesGroup:
            doc = platesOperationApi(dat, ADOT_Move, user_id);
            break;
        case OT_GetDBPlateCount:
            doc = getDBPlatesCount(dat, user_id);
            break;
        case OT_GetDBPlatesId:
            doc = getDBPlatesId(dat, user_id);
            break;
        case OT_GetDBPlatesById:
            doc = getDBPlatesById(dat, user_id);
            break;
        case OT_SearchSnapedFaces:
            doc = searchSnapedFaces(dat, user_id);
            break;
        case OT_GetSnapedFaces:
            doc = getSnapedFaces(dat, user_id);
            break;
        case OT_GetSnapedFacesById:
            doc = getSnapedFacesById(dat, user_id);
            break;
        case OT_GetSnapedFeatruresId:
            doc = getSnapedFeaturesId(dat, user_id);
            break;
        case OT_FilterSnapedFaces:
            doc = filterSnapedFaces(dat, user_id);
            break;
        case OT_MatchAddedFaces:
            doc = matchedAddedFaces(dat, user_id);
            break;
        case OT_AddCompareFaces:
            doc = addCompareFaces(dat, user_id);
            break;
        case OT_SearchSnapedObjects:
            doc = searchSnapedObjects(dat, user_id);
            break;
        case OT_SearchSnapedPlates:
            doc = searchSnapedPlates(dat, user_id);
            break;
        case OT_GetSnapedObjects:
            doc = getSnapedObjects(dat, user_id);
            break;
        case OT_GetSnapedObjectsById:
            doc = getSnapedObjectsById(dat, user_id);
            break;
        case OT_SearchFaceStatistics:
            doc = searchFaceStatistics(dat, user_id);
            break;
        case OT_GetFaceStatistics:
            doc = getFaceStatistics(dat, user_id);
            break;
        case OT_GetObjectStatistics:
            doc = getObjectStatistics(dat, user_id);
            break;
        case OT_GetDBFacesId:
            doc = getDBFacesId(dat, user_id);
            break;
        case OT_StopSearchSnapedFaces:
        case OT_StopSearchSnapedObjects:
            doc = stopSearch(dat,user_id);
            break;
        case OT_GetCCStatistics:
            doc = getCcStatistics(dat, user_id);
            break;
        case OT_GetHeatMapStatistics:
            doc = getHeatMapStatistics(dat, user_id);
            break;
        case OT_GetFaceGrpsId:
	        doc = getGroupsId(dat, DLDT_Face, user_id);
            break;
        case OT_GetPlateGrpsId:
            doc = getGroupsId(dat,  DLDT_Plate, user_id);
            break;
        default:
            rapidjson::Value v;
            doc = createDocument(v);
    }

    
    hl::json::Value &v = *doc;
    rapidjson::StringBuffer buffer2;
    rapidjson::Writer<rapidjson::StringBuffer> writer2(buffer2);
    v.Accept(writer2);
    data = buffer2.GetString();
    rsApiRes.Parse((char *)data.c_str(), data.size());
}

void AINetSession::getAIJsonGroup(int type, hl::json::document &rsApiDocRec, hl::json::document &rsApiRes, std::string user_id, rs_api::RsApi_Result_E& stresult, std::string& streason)
{
    
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    rsApiDocRec.Accept(writer);
    std::string data = buffer.GetString();
    rapidjson::Document document;
    document.Parse(data.c_str(), data.size());
    rapidjson::Value &dat = document;

    
    AiTools::SDocument doc;
    switch (type)
    {
        case OT_AddGroup:
	        doc = MobilegroupOperationApi(dat, DLDT_Face, ADOT_Add, user_id, stresult, streason);
	        break;
	    case OT_ModifyGroup:
	        doc = MobilegroupOperationApi(dat, DLDT_Face, ADOT_Modify, user_id, stresult, streason);
	        break;
	    case OT_DeleteGroup:
	        doc = MobilegroupOperationApi(dat, DLDT_Face, ADOT_Delete, user_id, stresult, streason);
	        break;
        case OT_AddPlateGroup:
            doc = MobilegroupOperationApi(dat, DLDT_Plate, ADOT_Add, user_id, stresult, streason);
            break;
        case OT_ModifyPlateGroup:
            doc = MobilegroupOperationApi(dat, DLDT_Plate, ADOT_Modify, user_id, stresult, streason);
            break;
        case OT_DeletePlateGroup:
            doc = MobilegroupOperationApi(dat, DLDT_Plate, ADOT_Delete, user_id, stresult, streason);
            break;
        default:
            rapidjson::Value v;
            doc = createDocument(v);
    }

    
    hl::json::Value &v = *doc;
    rapidjson::StringBuffer buffer2;
    rapidjson::Writer<rapidjson::StringBuffer> writer2(buffer2);
    v.Accept(writer2);
    data = buffer2.GetString();
    rsApiRes.Parse((char *)data.c_str(), data.size());
}

#endif

