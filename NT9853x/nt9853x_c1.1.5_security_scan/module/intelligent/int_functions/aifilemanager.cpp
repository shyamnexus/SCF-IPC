#include "aifilemanager.h"

#ifdef _SUPPORT_INT_V3_
#include "aidbengine.h"
#include "filemanage.h"
#include "facealarmmanager.h"
#include "mainthread.h"
#include "sgdatetime.h"
#include "rs_securec.h"

AIFileManager *AIFileManager::selector()
{
    if (!m_pSelector)
    {
        m_pSelector = new AIFileManager;
	}
	
    return m_pSelector;
}

AIFileManager *AIFileManager::playback()
{
    if (!m_pPlayback)
    {
        m_pPlayback = new AIFileManager;
	}
	
    return m_pPlayback;
}

AIFileManager *AIFileManager::m_pSelector = NULL;
AIFileManager *AIFileManager::m_pPlayback = NULL;

AIFileManager::AIFileManager() : m_bNeedStop(false)
{
    m_pMt = MainThread::Instance();
    m_pDb = AIDBEngine::self();

    mLogSearchCond.StartTime = 0;
    mLogSearchCond.EndTime = 0;
}

void AIFileManager::searchSnapedFaces(const SGVector<char> &msg)
{
}

qint64 AIFileManager::searchLog(const AILogSearchReq &req)
{
    mLogSearchCond = req;
    return m_pDb->getLogCount(req);
}

AIFaceReportInfo AIFileManager::searchFaceReport(const AISnapSearchReq &req)
{
    return m_pDb->getFaceReport(req);
}

SGList<AILogInfo> AIFileManager::getLogs(int start, int count)
{
    return m_pDb->getFaceLogs(mLogSearchCond, start, count);
}

SGVector<int> AIFileManager::getLogOverview(const SGVector<qint64> &startSecs, const SGBitArray &chns, quint32 typeFlags)
{
    return m_pDb->getLogOverview(startSecs, chns, typeFlags);
}

void AIFileManager::stopSearch()
{
    m_bNeedStop = true;
}

SGVector<AIFilterInfo> AIFileManager::filterSnapedFaces(const AIFeatureID &filter, const SGVector<AIFeatureID> &ftIdxs,
                                                        		quint32 intervalSecs, quint32 similarity)
{
    SGVector<AIFilterInfo> result;

    if (similarity < 0 || ftIdxs.isEmpty())
    {
        return result;
	}
	
    SAISnapedFaceInfo ffc = boost::make_shared<SnapedFaceInfo>();
    ffc->Id = filter;
    m_pDb->getSnapFeature(filter, ffc);

    SnapedFeatureInfo filterFt;
    filterFt.Id = ffc->Id;
    filterFt.FtVersion = ffc->FtVersion;
    filterFt.Feature = ffc->Feature;

    if (filterFt.Feature.isEmpty())
    {
        return result;
	}
	
    RS_U64 lastAppearSecs = 0;
    int ftPerPageCnt = 1000;
    int ftPageCnt = (ftIdxs.size() + ftPerPageCnt - 1) / ftPerPageCnt;

    for (int ftPi = 0; ftPi < ftPageCnt; ftPi++)
    {
        if (m_bNeedStop)
        {
            break;
		}
		
        int ftStart = ftPi * ftPerPageCnt;
        int ftEnd = ftStart + ftPerPageCnt;
        
        if (ftEnd > ftIdxs.size())
        {
            ftEnd = ftIdxs.size();
		}
		
        SGVector<AIDiskId_t> fIds;
        
        for (int fti = ftStart; fti < ftEnd; fti++)
        {
            fIds.append(ftIdxs[fti]);
        }
        
        SGList<SAISnapedFaceInfo> sfaces(getSnapedFaces(fIds, false, false, false, true));

        int faceCnt = sfaces.size();
        
        for (int si = 0; si < faceCnt; si++)
        {
            SAISnapedFaceInfo &fc = sfaces[si];
            float percent = 0;
            
            if (fc->Id == filterFt.Id)
            {
                percent = 100;
            }
            else
            {
            	percent = featureCompare(filterFt, fc->Feature, fc->FtVersion);
			}
			
            if (percent >= similarity)
            {
                int diffSecs = fc->StartTime - lastAppearSecs;
                AIFilterInfo af;
                af.Id = fc->Id;
                
                if (diffSecs < int(intervalSecs))
                {
                    af.bValid = false;
                }
                else
                {
                    lastAppearSecs = fc->StartTime;
                    af.bValid = true;
                }

                result.append(af);
            }
        }
    }

    return result;
}
														
float AIFileManager::featureCompare(const FeatureInfo &info, const SharedCArray &feature, RS_U32 ftVersion)
{
	const SharedCArray &ft2 = info.Feature;
	int ftBytes = ft2.size() - sizeof(ftVersion);

	if (ftBytes != 512 * sizeof(float))
	{
		return 0;
	}
	
	float s1 = 0;
	
	if (info.FtVersion == ftVersion)
	{
		RS_FLOAT *pFt1 = (RS_FLOAT *)(feature.constData() + sizeof(ftVersion));
		RS_FLOAT *pFt2 = (RS_FLOAT *)(ft2.constData() + sizeof(ftVersion));
		int ftDim = ftBytes / sizeof(float);
		
		s1 = FaceAlarmManager::FaceRecogComPare(pFt1, ftDim, pFt2, ftDim);
	}

	const SGList<FeatureInfo> &extInfo = info.ExtraInfo;
	
	if (extInfo.isEmpty())
	{
		return s1;
	}
	
	for (int i = 0; i < extInfo.size(); i++)
	{
		float s2 = featureCompare(extInfo[i], feature, ftVersion);
		
		if (s2 > s1)
		{
			s1 = s2;
		}
	}

	return s1;
}

float AIFileManager::featureCompare(const SnapedFeatureInfo &info, const SharedCArray &feature, RS_U32 ftVersion)
{
	const SharedCArray &ft2 = info.Feature;
	int ftBytes = ft2.size() - sizeof(ftVersion);

	if (ftBytes != 512 * sizeof(float))
	{
		return 0;
	}
	
	float s1 = 0;
	
	if (info.FtVersion == ftVersion)
	{
		RS_FLOAT *pFt1 = (RS_FLOAT *)(feature.constData() + sizeof(ftVersion));
		RS_FLOAT *pFt2 = (RS_FLOAT *)(ft2.constData() + sizeof(ftVersion));
		int ftDim = ftBytes / sizeof(float);
		
		s1 = FaceAlarmManager::FaceRecogComPare(pFt1, ftDim, pFt2, ftDim);
	}

	return s1;
}

AIFaceCntInfo AIFileManager::searchDbFaces(const FaceInfo &cond)
{
    mDBSearchCond = cond;
    return m_pDb->getFaceCount(cond, false, true);
}

SGMap<RS_S64, RS_U32> AIFileManager::cacheDbFacesFeature(const SGVector<qint64> &ids, FILE *fp)
{
    SGMap<RS_S64, RS_U32> idsPos;
    int dbPerPageCnt = 1000;
    int dbPageCnt = (ids.size() + dbPerPageCnt - 1) / dbPerPageCnt;

    for (int ftPi = 0; ftPi < dbPageCnt; ftPi++)
    {
        int start = ftPi * dbPerPageCnt;
        SGList<FeatureInfo> dbFts(m_pDb->getFaceFeatures(ids, start, dbPerPageCnt));
        
        for (int fti = 0; fti < dbFts.size(); fti++)
        {
            const FeatureInfo &info = dbFts[fti];
            long pos = ftell(fp);
            idsPos.insert(info.Id, pos);

            FaceFtHeader hd;
            hd.FaceId = info.Id;
            hd.FtBytes = info.Feature.size();
            
            fwrite(&hd, sizeof(hd), 1, fp);

            if (info.Feature.size() > 0)
            {
                fwrite(info.Feature.constData(), info.Feature.size(), 1, fp);
			}
			
            const SGList<FeatureInfo> &extFts = info.ExtraInfo;
            
            for (int efti = 0; efti < extFts.size(); efti++)
            {
                const FeatureInfo &extInfo = extFts[efti];
                
                FaceFtHeader extHd;
                extHd.FaceId = (extInfo.Id << 32) | info.Id;
                extHd.FtBytes = extInfo.Feature.size();
                
                fwrite(&extHd, sizeof(extHd), 1, fp);

                if (extInfo.Feature.size() > 0)
                {
                    fwrite(extInfo.Feature.constData(), extInfo.Feature.size(), 1, fp);
				}
            }
        }
    }

    return idsPos;
}

SGList<FeatureInfo> AIFileManager::getDbFeatureFormCache(const SGMap<RS_S64, RS_U32> &ftPos, FILE *fp, 
 																	const SGVector<qint64> &faceIds, int start, int count)
{
    SGList<FeatureInfo> featues;

    int end = start + count;
    end = end <= faceIds.size() ? end : faceIds.size();

    for (int fi = start; fi < end; fi++)
    {
        qint64 faceId = faceIds[fi];
        int pos = ftPos.value(faceId);
        
        if (fseek(fp, pos, SEEK_SET) < 0)
        {
            break;
		}
		
        FaceFtHeader hd;
        
        if (fread(&hd, sizeof(hd), 1, fp) <= 0)
        {
            break;
		}
		
        if (hd.FaceId != (uint64_t)faceId)
        {
            break;
		}
		
        FeatureInfo info;
        info.Id = faceId;

        if (hd.FtBytes > 0)
        {
            info.Feature.resize(hd.FtBytes);
            fread(info.Feature.data(), info.Feature.size(), 1, fp);
        }
        else
        {
            info.FtVersion = NULL_AI_MODEL_VERSION;
        }

        if (info.Feature.size() >= sizeof(uint32_t))
        {
            info.FtVersion = *((uint32_t *)info.Feature.constData());
        }
        else
        {
        	info.FtVersion = NULL_AI_MODEL_VERSION;
		}
		
        while (1)
        {
            FaceFtHeader extHd;
            
            if (fread(&extHd, sizeof(extHd), 1, fp) <= 0)
            {
                break;
			}
			
            if ((extHd.FaceId & 0xffffffff) != (uint64_t)faceId)
            {
            	break;
			}
			
            FeatureInfo extInfo;
            extInfo.Id = extHd.FaceId >> 32;

            if (extHd.FtBytes > 0)
            {
                extInfo.Feature.resize(extHd.FtBytes);
                fread(extInfo.Feature.data(), extInfo.Feature.size(), 1, fp);
            }

            if (extInfo.Feature.size() >= sizeof(uint32_t))
            {
                extInfo.FtVersion = *((uint32_t *)extInfo.Feature.constData());
            }
            else
            {
                extInfo.FtVersion = NULL_AI_MODEL_VERSION;
			}
			
            info.ExtraInfo.append(extInfo);
        }

        featues.append(info);
    }

    return featues;
}

SGVector<qint64> AIFileManager::matchAddedFaces(const SGVector<qint64> &grps, SGVector<AIDiskId_t> &snapIds, int similarity)
{
    SGVector<qint64> matchedIds(snapIds.size(), -1);
    
    if (snapIds.isEmpty())
    {
    	return matchedIds;
	}
	
    SGVector<qint64> validGrp(grps);
    
    if (validGrp.isEmpty())
    {
        SGVector<SharedDLGroup> grpCfgs(m_pDb->getFaceGroupConfigs(0x1 << DLDT_Face, false, false));
        
        for (int i = 0; i < grpCfgs.size(); i++)
        {
            if ((grpCfgs[i]->Policy != DLDP_Unknown) && (grpCfgs[i]->Policy != DLDP_Internal))
            {
                validGrp.append(grpCfgs[i]->Id);
			}
        }
    }

    SGVector<qint64> dbIds(m_pDb->getDBFacesId(validGrp));
    
    if (dbIds.isEmpty())
    {
        return matchedIds;
	}
	
    int dbPerPageCnt = 1000;
    int dbPageCnt = (dbIds.size() + dbPerPageCnt - 1) / dbPerPageCnt;

    SGByteArray cacheFileName;
    SGString fName;
    fName.sprintf("/log/0/__db_ft_%d.cache", (int)(intptr_t)(&dbPerPageCnt));
    cacheFileName = fName.toUtf8();

    FILE *fp = fopen(cacheFileName.constData(), "w+");
    
    if (!fp)
    {
    	DEBUG("fopen(%s) failed: %s", cacheFileName.constData(), strerror(errno));
        return matchedIds;
    }

    SGMap<RS_S64, RS_U32> faceFtPos(cacheDbFacesFeature(dbIds, fp));
    SGVector<AIFeatureID> snapFts;
    
    snapFts = snapIds;

    SGVector<float> similaritys(snapFts.size(), 0);
    int snapPerPageCnt = 1000;
    int snapPageCnt = (snapFts.size() + snapPerPageCnt - 1) / snapPerPageCnt;

    for (int sftPi = 0; sftPi < snapPageCnt; sftPi++)
    {
        int sftStart = sftPi * snapPerPageCnt;
        int sftEnd = sftStart + snapPerPageCnt;
        
        if (sftEnd > snapFts.size())
        {
            sftEnd = snapFts.size();
		}
		
        SGList<SAISnapedFaceInfo> sfaces;
        SGVector<AIFeatureID> curFtIds;
        
        for (int i = sftStart; i < sftEnd; i++)
        {
            SAISnapedFaceInfo sfc = boost::make_shared<SnapedFaceInfo>();
            
            sfc->Id = snapFts[i];
            sfc->MatchedId = -1;
            sfc->Similarity = 0;
            sfaces.append(sfc);
            curFtIds.append(snapFts[i]);
        }

        m_pDb->getSnapsFeature(curFtIds, sfaces);

        for (int sfi = 0; sfi < sfaces.size(); sfi++)
        {
            int sftIdx = sftStart + sfi;
            const SAISnapedFaceInfo &sfc = sfaces[sfi];

            for (int ftPi = 0; ftPi < dbPageCnt; ftPi++)
            {
                if (m_bNeedStop)
                {
                    break;
				}
				
                int start = ftPi * dbPerPageCnt;
                SGList<FeatureInfo> dbFts(getDbFeatureFormCache(faceFtPos, fp, dbIds,start, dbPerPageCnt));

                for (int dft = 0; dft < dbFts.size(); dft++)
                {
                    float s = featureCompare(dbFts[dft], sfc->Feature, sfc->FtVersion);
                    
                    if (s >= similaritys[sftIdx])
                    {
                        matchedIds[sftIdx] = dbFts[dft].Id;
                        similaritys[sftIdx] = s;
                    }
                }
            }
        }
    }

    for (int si = 0; si < similaritys.size(); si++)
    {
        if (similaritys[si] < similarity)
        {
            matchedIds[si] = -1;
		}
    }

    return matchedIds;
}

AICount_t AIFileManager::searchSnapedFaces(const record_time_t &start, const record_time_t &end,
                                           			const SGVector<qint64> &grps, const SGBitArray &chns,
                                           			const AIFaceSearchAttr &attr, SGList<FeatureInfo> &features,
                                           			int similarity, bool bGetMatchedId, int sortType)
{
    mSnapFaceReq.StartTime = AiTools::recTimeToTime_t(start);
    mSnapFaceReq.EndTime = AiTools::recTimeToTime_t(end);
    mSnapFaceReq.ChnFlags = chns;
    mSnapFaceReq.Groups = grps;
    mSnapFaceReq.FaceAttr = attr;
    mSnapFaceReq.bGetMatchedId = bGetMatchedId;
    mSnapFaceReq.SortType = sortType;

    AICount_t result;
    bool bNeedMatch = similarity >= 0 && features.size();
    
    qint64 fCount = m_pDb->getSnapFaceCount(mSnapFaceReq);
    result.SearchedCnt = fCount;
    mSearchCache.clear();
	
    if (fCount > m_pDb->getMaxLogFacesNum())
    {
        fCount = m_pDb->getMaxLogFacesNum();
	}
	
	mSearchCache.reserve(fCount);
    result.UsedCnt = fCount;

    SGVector<RS_S64> faceIds;

    std::vector<std::string> md5s;
    
    for (int i = 0; i < features.size(); i++)
    {
        const FeatureInfo &fi = features[i];
        
        if (fi.Feature.isEmpty())
        {
            if (fi.Id >= 0)
            {
                faceIds.append(fi.Id);
			}
			
            if (fi.MD5.size())
            {
                md5s.push_back(fi.MD5.constData());
			}
        }
    }

    if (faceIds.size())
    {
        SGList<FaceInfo> faces(m_pDb->getFaces(faceIds, md5s, 0, faceIds.size(), true, false, true));
        
        for (int i = 0; i < faces.size(); i++)
        {
            int idx = 0;
            
            for (; idx < features.size(); idx++)
            {
                if (features[idx].Id == faces[i].Id)
                {
                    break;
				}
            }

            if (idx >= features.size())
            {
                continue;
			}
			
            FeatureInfo &info = features[idx];
            info.Feature = faces[i].Feature;
            info.FtVersion = faces[i].FtVersion;
            
            SGList<ExtraFaceInfo> extFcs(m_pDb->getExtraFaces(faces[i].Id, false, true));
            
            for (int ei = 0; ei < extFcs.size(); ei++)
            {
                FeatureInfo eInfo;
                eInfo.Id = extFcs[ei].Id;
                eInfo.Feature = extFcs[ei].Feature;
                eInfo.FtVersion = extFcs[ei].FtVersion;
                info.ExtraInfo.append(eInfo);
            }
        }
    }

    bool bIsMatchMode = similarity >= 0 && features.size();

    for (int i = 0; i < features.size(); i++)
    {
        if (features[i].Feature.isEmpty())
        {
            features.removeAt(i);
		}
    }

    if (fCount > 0)
    {
		SGVector<AIDiskId_t> faceIds(m_pDb->getSnapedFacesId(mSnapFaceReq, 0, fCount));
        int maxReqCnt = bNeedMatch ? 100000 : 1000;//10000
        quint32 startIdx = 0;

        while (1)
        {
            int reqCnt = fCount - startIdx;
            reqCnt = reqCnt <= maxReqCnt ? reqCnt : maxReqCnt;
            
            if (reqCnt <= 0)
            {
                break;
			}
			
            if (m_bNeedStop)
            {
            	break;
			}
			
            if (bNeedMatch)
            {
                SGVector<AIFeatureID> ftIdxs(m_pDb->getSnapedFeaturesId(faceIds, startIdx, reqCnt));
                int ftPerPageCnt = 1000;
                int ftPageCnt = (ftIdxs.size() + ftPerPageCnt - 1) / ftPerPageCnt;

                for (int ftPi = 0; ftPi < ftPageCnt; ftPi++)
                {
                    if (m_bNeedStop)
                    {
                        break;
					}
					
                    int ftStart = ftPi * ftPerPageCnt;
                    int ftEnd = ftStart + ftPerPageCnt;
                    
                    if (ftEnd > ftIdxs.size())
                    {
                        ftEnd = ftIdxs.size();
					}
					
                    SGList<SAISnapedFaceInfo> sfaces;
                    SGVector<AIFeatureID> curFtIds;
                    
                    for (int fti = ftStart; fti < ftEnd; fti++)
                    {
                        SAISnapedFaceInfo sfc = boost::make_shared<SnapedFaceInfo>();
                        sfc->Id = ftIdxs[fti];
                        sfc->MatchedId = -1;
                        sfc->Similarity = 0;
                        sfaces.append(sfc);
                        curFtIds.append(ftIdxs[fti]);
                    }

                    m_pDb->getSnapsFeature(curFtIds, sfaces);

                    int faceCnt = sfaces.size();
                    
                    for (int si = 0; si < faceCnt; si++)
                    {
                        if (m_bNeedStop)
                        {
                            break;
                        }

                        SAISnapedFaceInfo &fc = sfaces[si];
                        SharedCArray &ft1 = fc->Feature;
                        RS_U32 ftVersion = fc->FtVersion;

                        for (int fi = 0; fi < features.size(); fi++) 
						{
                            float percent = featureCompare(features[fi], ft1, ftVersion);

                            if (percent >= fc->Similarity) 
							{
                                fc->MatchedId = features[fi].Id;
                                fc->Similarity = percent;
                            }
                        }
                    }

                    for (int i = 0; i < sfaces.size(); i++)
                    {
                        SAISnapedFaceInfo &fc = sfaces[i];
                        
                        if (fc->Similarity >= similarity)
                        {
                            mSearchCache.append(fc->Id, fc->MatchedId, fc->Similarity);
						}
                    }
                }
            }
            else
            {
                if (!bIsMatchMode)
                {
                    if (bGetMatchedId)
                    {
                        SGList<SAISnapedFaceInfo> sfaces(m_pDb->getSnapFaces(faceIds, startIdx, reqCnt, false, false, false, false));
                        
                        for (int i = 0; i < sfaces.size(); i++)
                        {
                            mSearchCache.append(sfaces[i]->Id, sfaces[i]->MatchedId);
						}
                    }
                    else
                    {
                        uint end = sgMin(startIdx + reqCnt, uint(faceIds.size()));
                        
                        for (uint i = startIdx; i < end; i++)
                        {
                            mSearchCache.append(faceIds[i]);
						}
                    }
                }
            }

            startIdx += reqCnt;
        }
    }

    DEBUG("fCount = %lld, mSearchCaches.size() = %d", fCount, mSearchCache.size());
	
	result.ResultCnt = fCount < 0 ? fCount : mSearchCache.size();
	
    return result;
}

AICount_t AIFileManager::searchSnapedObjects(const record_time_t &start, const record_time_t &end,
                                             			const SGBitArray &chns, const SGVector<int> &types)
{
    AIObjSearchReq cond;
    cond.StartTime = AiTools::recTimeToTime_t(start);
    cond.EndTime = AiTools::recTimeToTime_t(end);
    cond.ChnFlags = chns;
    cond.Types = types;

    mObjIdCaches.clear();

    AICount_t result;
    quint64 fCount = m_pDb->getSnapObjectCount(cond);
    result.SearchedCnt = fCount;

    if(fCount > m_pDb->getMaxLogFacesNum())
	{
		fCount = m_pDb->getMaxLogFacesNum();
	}

    result.UsedCnt = fCount;

    if (fCount > 0)
    {
        SGVector<AIDiskId_t> ids(m_pDb->getSnapedObjectsId(cond, 0, fCount));
        
        for (int i = 0; i < ids.size(); i++)
        {
            mObjIdCaches.append(ids[i]);
		}
    }

	DEBUG("fCount = %lld, mObjIdCaches.size() = %d", fCount, mObjIdCaches.size());

    result.ResultCnt = fCount < 0 ? fCount : mObjIdCaches.size();
    return result;
}

SGList<FaceInfo> AIFileManager::getDbFaces(int start, int count, bool bSimpleInfo, bool bWithImage, bool bWithFeature)
{
    return m_pDb->getFaces(mDBSearchCond, start, count, false, bSimpleInfo, bWithImage, bWithFeature);
}

SGList<FaceInfo> AIFileManager::getDbFaces(const SGVector<RS_S64> &ids, bool bSimpleInfo, bool bWithImage, bool bWithFeature)
{
    return m_pDb->getFaces(ids, std::vector<std::string>(), 0, ids.size(), bSimpleInfo, bWithImage, bWithFeature);
}

SnapedFaceResult AIFileManager::getSnapedFaces(int start, int count, bool bWithFaceImg, bool bWithBodyImg, bool bWithBgImg,
                                              		  bool bWithFeature, bool bSortForTime)
{
    SnapedFaceResult result;

    result.TotalCount = mSearchCache.size();

	if (start >= mSearchCache.size() || count <= 0)
	{
		return result;
	}
	
    mSearchCache.sortByType(bSortForTime);

    SGList<SAISnapedFaceInfo> faces(m_pDb->getSnapFaces(mSearchCache.ids(), start, count, bWithFaceImg, bWithBodyImg, \
    													bWithBgImg, bWithFeature));
    													
    for (int i = 0; i < faces.size(); i++)
    {
        int idx = start + i;
        
        if (idx < mSearchCache.size())
        {
            float similarity = mSearchCache.similarity(idx);
            
            if (similarity >= 0)
            {
                faces[i]->MatchedId = mSearchCache.matchedFace(idx);
                faces[i]->Similarity = similarity;
            }
        }
        else
        {
            faces[i]->MatchedId = -1;
            faces[i]->Similarity = 0;
        }
    }

    result.Faces = faces;

    return result;
}

SGList<SAISnapedFaceInfo> AIFileManager::getSnapedFaces(const SGVector<AIDiskId_t> &ids, bool bWithFaceImg, bool bWithBodyImg,
                                                        	   bool bWithBgImg, bool bWithFeature)
{
    SGList<SAISnapedFaceInfo> faces(m_pDb->getSnapFaces(ids, 0, ids.size(), bWithFaceImg, bWithBodyImg, bWithBgImg, bWithFeature));
    return faces;
}

SGVector<AIFeatureID> AIFileManager::getSnapedFeaturesId(int start, int count)
{
    return m_pDb->getSnapedFeaturesId(mSnapFaceReq, start, count);
}

SnapedObjResult AIFileManager::getSnapedObjects(int start, int count, bool bWithObjImg, bool bWithBgImg)
{
    SnapedObjResult result;
    
    result.TotalCount = mObjIdCaches.size();
    result.Objects = m_pDb->getSnapObjects(mObjIdCaches.ids(), start, count, bWithObjImg, bWithBgImg);

    return result;
}

SGList<SAISnapedObjInfo> AIFileManager::getSnapedObjects(const SGVector<AIDiskId_t> &ids, bool bWithObjImg, bool bWithBgImg)
{
    SGList<SAISnapedObjInfo> faces(m_pDb->getSnapObjects(ids, 0, ids.size(), bWithObjImg, bWithBgImg));
    return faces;
}

void AIFileManager::releaseCache()
{
    mSearchCache.clear();
    mObjIdCaches.clear();

    m_bNeedStop = false;
}

int AIFileManager::cacheSize()
{
	return mSearchCache.size();
}

AICount_t AIFileManager::searchSnapedPlates(const record_time_t &start, const record_time_t &end,
                                            const SGVector<qint64> &grps, const SGBitArray &chns,
                                            const SGVector<SGByteArray> &platesId,
                                            int maxErrCharCnt, int sortType)
{
    SGVector<int> types;
    types.append(ACPT_LicensePlate);

    AIObjSearchReq cond;
    cond.StartTime = AiTools::recTimeToTime_t(start);
    cond.EndTime = AiTools::recTimeToTime_t(end);
    cond.ChnFlags = chns;
    cond.Types = types;
    cond.Groups = grps;
    cond.SortType = sortType;

    mObjIdCaches.clear();

    AICount_t result;
    quint64 fCount = m_pDb->getSnapObjectCount(cond);
    result.SearchedCnt = fCount;

	if(fCount > m_pDb->getMaxLogFacesNum())
	{
		fCount = m_pDb->getMaxLogFacesNum();
	}
    
    result.UsedCnt = fCount;

    if (fCount > 0)
    {
        SGVector<AIDiskId_t> ids(m_pDb->getSnapedObjectsId(cond, 0, fCount));

        if (platesId.size() > 0)
        {
            std::vector<int> cmpCache;
            SGStringList snapedPlates;
            
            if (m_pDb->getSnapedPlatesId(ids, 0, ids.size(), snapedPlates))
            {
                SGStringList reqPlatesId;
                for (int i = 0; i < platesId.size(); i++)
                {
                    reqPlatesId.append(platesId[i].constData());
				}
				
                int reqPlatesCnt = reqPlatesId.size();
                int snapedPlatesCnt = snapedPlates.size();

                if (reqPlatesCnt == 1)
                {
                    const SGString &pid = reqPlatesId.first();
                    const SGByteArray &cPid = platesId.first();
                    for (int s = 0; s < snapedPlatesCnt; s++)
                    {
                        const SGString &spid = snapedPlates[s];
                        int editDist = AiTools::editDistanceOf(spid, pid, cmpCache);
                        
                        if (editDist < 0)
                        {
                        	DEBUG("AiTools::editDistanceOf() error !!!\n");
						}
						
                        if (editDist >= 0 && editDist <= maxErrCharCnt)
                        {
                            mObjIdCaches.append(ids[s], cPid);
						}
                    }
                }
                else
                {
                    for (int s = 0; s < snapedPlatesCnt; s++)
                    {
                        const SGString &spid = snapedPlates[s];
                        int minEditDistance = 16;
                        int matcheIdx = -1;
                        
                        for (int i = 0; i < reqPlatesCnt; i++)
                        {
                            const SGString &pid = reqPlatesId[i];
                            
                            if (pid.size() <= 0)
                            {
                                continue;
							}
							
                            int editDist = AiTools::editDistanceOf(spid, pid, cmpCache);

                            if (editDist < minEditDistance)
                            {
                                minEditDistance = editDist;
                                matcheIdx = i;
                                
                                if (minEditDistance <= 0)
                                {
                                    break;
								}
                            }
                        }
                        if (matcheIdx >= 0 && minEditDistance >= 0 && minEditDistance <= maxErrCharCnt)
                        {
                            mObjIdCaches.append(ids[s], platesId[matcheIdx]);
						}
                    }
                }
                mObjIdCaches.setMatched(true);
            }
        } 
        else
        {
            for (int i = 0; i < ids.size(); i++)
            {
                mObjIdCaches.append(ids[i]);
			}
        }
    }

	DEBUG("fCount = %lld, mObjIdCaches.size() = %d", fCount, mObjIdCaches.size());

    result.ResultCnt = fCount < 0 ? fCount : mObjIdCaches.size();
    return result;
}

void AIFileManager::SnapSearchCache::sortByType(bool bSortForTime)
{
    AIDiskId_t *pIds = mIds.data();
    RS_U32 *pPos = mPos.data();
    RS_U32 *pMatchedFaces = mMatchedFaces.data();
    float *pSimilarities = mSimilarities.data();
    m_bSortForTime = bSortForTime;

    RS_S32 cacheSize = mIds.size();
    RS_S32 end = 0, gap = cacheSize;
    float tmpSimilarities = 0;
    AIDiskId_t tmpIds = AIDiskId_t::null;
    RS_U32 tmpPos = 0, tmpMatchedFaces = 0;
    
    while (gap > 1)
    {
        gap = gap/3 + 1;
        
        for(RS_S32 i = 0;i < cacheSize - gap; ++i)
        {
            end = i;
            
            tmpIds = pIds[end+gap];
            tmpPos = pPos[end+gap];
            tmpMatchedFaces = pMatchedFaces[end+gap];
            tmpSimilarities = pSimilarities[end+gap];

            while((end >= 0) && (m_bSortForTime ? pPos[end] > tmpPos : pSimilarities[end] > tmpSimilarities))
            {
                pIds[end+gap] = pIds[end];
                pPos[end+gap] = pPos[end];
                pMatchedFaces[end+gap] = pMatchedFaces[end];
                pSimilarities[end+gap] = pSimilarities[end];
                
                end -= gap;
            }
            
            pIds[end+gap] = tmpIds;
            pPos[end+gap] = tmpPos;
            pMatchedFaces[end+gap] = tmpMatchedFaces;
            pSimilarities[end+gap] = tmpSimilarities;
        }
    }  
}
#endif

