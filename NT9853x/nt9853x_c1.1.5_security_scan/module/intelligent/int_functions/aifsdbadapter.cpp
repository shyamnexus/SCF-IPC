#include <unistd.h>
#include "aifsdbadapter.h"
#include "aidbengine.h"
#include "rs_securec.h"

rfs::DataBaseIndex *AIFsDBAdapter::create()
{
    return new AIFsDBAdapter();
}

AIFsDBAdapter::AIFsDBAdapter()
{
    m_pDB = nullptr;
}

int AIFsDBAdapter::createTable()
{   
    const char *sql = "PRAGMA synchronous=OFF;"
                      "PRAGMA temp_store=MEMORY;"
                      "PRAGMA journal_mode=DELETE;"
                      "create table if not exists t_facelog ("
                          "id integer primary key autoincrement,"
                          "version integer,"
                          "grpid integer,"
                          "chn integer,"
                          "score integer,"
                          "stime integer,"
                          "etime integer,"
                          "snapid integer,"
                          "ftaddr integer,"
                          "ftsize integer,"
                          "matchedmd5 text,"
                          "matchedid integer default -1,"
                          "gender integer default -1,"
                          "age integer default -1,"
                          "expression integer default -1,"
                          "beauty integer default -1,"
                          "race integer default -1,"
                          "glass integer default -1,"
                          "mouthmask integer default -1,"
                          "unique(id)"
                      ");"
                      "create table if not exists t_objlog ("
                          "id integer primary key autoincrement,"
                          "version integer,"
                          "chn integer,"
                          "type integer,"
                          "stime integer,"
                          "etime integer,"
                          "snapid integer,"
                          "ftaddr integer,"
                          "plate text,"
                          "mplate text,"
                          "grpid integer,"
                          "unique(id)"
                      ");"
                      "create table if not exists t_acslog ("
                          "id integer primary key autoincrement,"
                          "version integer,"
                          "stime integer,"
                          "etime integer,"
                          "snapid integer,"
                          "ftaddr integer,"
                          "ftsize integer,"
                          "userid integer default -1,"
                          "authflags integer default 0,"
                          "similarity real default -1,"
                          "eventtype integer,"
                          "unique(id)"
                      ");"
                      "create index if not exists index_t_facelog on t_facelog (stime);"
                      "create index if not exists index_t_objlog on t_objlog (stime);"
                      "create index if not exists index_t_acslog on t_acslog (stime);"
                    ;

    int rc = sqlite3_exec(m_pDB, sql, nullptr, nullptr, nullptr);
    if (rc != SQLITE_OK) {
        DEBUG( "sqlite3_exec() error: %s !\n", sqlite3_errmsg(m_pDB));
        return rc == SQLITE_CORRUPT ? -2 : -1;
    }

    return 0;
}

SGString AIFsDBAdapter::faceSearchCond(const AISnapSearchReq &cond, bool bCounting)
{
    SGString sql("select %1 from t_facelog where stime >= %2 and stime <= %3");
    sql = sql.arg(bCounting ? "count(*)" : "id, stime, ftaddr, ftsize")
             .arg(cond.StartTime).arg(cond.EndTime);

    if (cond.FaceIds.size())
    {
        sql += " and matchedid in (";
        
        for (int i = 0; i < cond.FaceIds.size(); i++)
        {
            sql += SGString::number(cond.FaceIds[i]);
            sql += (i < cond.FaceIds.size() - 1) ? ',' : ')';
        }
    }

    if (cond.Groups.size())
    {
        sql += " and grpid in (";
        
        for (int i = 0; i < cond.Groups.size(); i++)
        {
            sql += SGString::number(cond.Groups[i]);
            sql += (i < cond.Groups.size() - 1) ? ',' : ')';
        }
    }

    std::vector<int> chns;
    
    for (int ci = 0; ci < cond.ChnFlags.size(); ci++)
    {
        if (cond.ChnFlags.isSet(ci))
        {
            chns.push_back(ci);
		}
    }

    if (chns.size())
    {
        sql += " and chn in (";
        
        for (size_t i = 0; i < chns.size(); i++)
        {
            sql += SGString::number(chns[i]);
            sql += (i < chns.size() - 1) ? ',' : ')';
        }
    }

    const AIFaceSearchAttr &attr = cond.FaceAttr;
    
    if (attr.bValid)
    {
        if (attr.GenderFlags != 0)
        {
            int typeCnt = 0;
            
            for (int ti = 0; ti < GD_Max; ti++)
            {
                if (!sg_bit_isset((uchar *)&attr.GenderFlags, ti))
                {
                    continue;
				}
				
                if (typeCnt > 0)
                {
                    sql += ",";
                }
                else
                {
                	sql += " and gender in (";
				}
				
                sql += SGString::number(ti);
                typeCnt++;
            }

            if (typeCnt > 0)
            {
                sql += ")";
			}
        }

        if (attr.AgeGrpCnt > 0 && attr.AgeGrpCnt <= 8)
        {
            int ageGrpCnt = 0;
            SGString pattern("age between %1 and %2");
            
            for (int i = 0; i < attr.AgeGrpCnt; i++)
            {
                if (attr.MaxAge[i] < attr.MinAge[i])
                {
                    continue;
				}
				
                sql += ageGrpCnt > 0 ? " or " : " and (";
                sql += pattern.arg(attr.MinAge[i]).arg(attr.MaxAge[i]);
                ageGrpCnt++;
            }

            if (ageGrpCnt > 0)
            {
                sql += ")";
			}
        }

        if (attr.BeautyGrpCnt > 0 && attr.BeautyGrpCnt <= 5)
        {
            int beautyGrpCnt = 0;
            SGString pattern("beauty between %1 and %2");
            
            for (int i = 0; i < attr.BeautyGrpCnt; i++)
            {
                if (attr.MaxBeauty[i] < attr.MinBeauty[i])
                {
                    continue;
				}
				
                sql += beautyGrpCnt > 0 ? " or " : " and (";
                sql += pattern.arg(attr.MinBeauty[i]).arg(attr.MaxBeauty[i]);
                beautyGrpCnt++;
            }

            if (beautyGrpCnt > 0)
            {
                sql += ")";
			}
        }

        if (attr.ExpressionFlags != 0)
        {
            int typeCnt = 0;
            
            for (int ti = 0; ti < FE_Max; ti++)
            {
                if (!sg_bit_isset((uchar *)&attr.ExpressionFlags, ti))
                {
                    continue;
				}
				
                if (typeCnt > 0)
                {
                    sql += ",";
                }
                else
                {
                	sql += " and expression in (";
				}
				
                sql += SGString::number(ti);
                typeCnt++;
            }

            if (typeCnt > 0)
            {
                sql += ")";
			}
        }

        if (attr.RaceFlags != 0)
        {
            int typeCnt = 0;
            
            for (int ti = 0; ti < HR_RaceMax; ti++)
            {
                if (!sg_bit_isset((uchar *)&attr.RaceFlags, ti))
                {
                    continue;
				}
				
                if (typeCnt > 0)
                {
                	sql += ",";
                }
                else
                {
                	sql += " and race in (";
				}
				
                sql += SGString::number(ti);
                typeCnt++;
            }

            if (typeCnt > 0)
            {
                sql += ")";
			}
        }

        if (attr.GlassFlags != 0)
        {
            int typeCnt = 0;
            
            for (int ti = 0; ti < GT_Max; ti++)
            {
                if (!sg_bit_isset((uchar *)&attr.GlassFlags, ti))
                {
                    continue;
				}
				
                if (typeCnt > 0)
                {
                	sql += ",";
                }
                else
                {
                	sql += " and glass in (";
				}
				
                sql += SGString::number(ti);
                typeCnt++;
            }

            if (typeCnt > 0)
            {
                sql += ")";
			}
        }

        if (attr.MouthMaskFlags != 0)
        {
            int typeCnt = 0;
            
            for (int ti = 0; ti < MM_Max; ti++)
            {
                if (!sg_bit_isset((uchar *)&attr.MouthMaskFlags, ti))
                {
                    continue;
				}
				
                if (typeCnt > 0)
                {
                	sql += ",";
                }
                else
                {
                	sql += " and mouthmask in (";
				}
				
                sql += SGString::number(ti);
                typeCnt++;
            }

            if (typeCnt > 0)
            {
                sql += ")";
			}
        }
    }

    sql += ';';

    return sql;
}

SGString AIFsDBAdapter::objectSearchCond(const AIObjSearchReq &cond, bool bCounting)
{
    SGString sql("select %1 from t_objlog where stime >= %2 and stime <= %3");
    sql = sql.arg(bCounting ? "count(*)" : "id, stime, ftaddr")
             .arg(cond.StartTime).arg(cond.EndTime);

	std::vector<int> chns;
	
	for (int ci = 0; ci < cond.ChnFlags.size(); ci++)
	{
		if (cond.ChnFlags.isSet(ci))
		{
			chns.push_back(ci);
		}
	}

    if (chns.size())
    {
        sql += " and chn in (";
        
        for (size_t i = 0; i < chns.size(); i++)
        {
            sql += SGString::number(chns[i]);
            sql += (i < chns.size() - 1) ? ',' : ')';
        }
    }

    if (cond.Types.size())
    {
        sql += " and type in (";
        
        for (int i = 0; i < cond.Types.size(); i++)
        {
            sql += SGString::number(cond.Types[i]);
            sql += (i < cond.Types.size() - 1) ? ',' : ')';
        }
    }

    if (cond.Groups.size())
    {
        sql += " and grpid in (";
        
        for (int i = 0; i < cond.Groups.size(); i++)
        {
            sql += SGString::number(cond.Groups[i]);
            sql += (i < cond.Groups.size() - 1) ? ',' : ')';
        }
    }

    sql += ';';

    return sql;
}

SGString AIFsDBAdapter::acsLogSearchCond(const ACSSnapSearchReq &cond, bool bCounting)
{
    SGString sql("select %1 from t_acslog where stime >= %2 and stime <= %3");
    sql = sql.arg(bCounting ? "count(*)" : "id, stime, ftaddr, ftsize")
             .arg(cond.StartTime).arg(cond.EndTime);

    if (cond.UserIds.size())
    {
        sql += " and userid in (";

        for (int i = 0; i < cond.UserIds.size(); i++)
        {
            sql += SGString::number(cond.UserIds[i]);
            sql += (i < cond.UserIds.size() - 1) ? ',' : ')';
        }
    }

    sql += ';';

    return sql;
}

int AIFsDBAdapter::write(const std::list<std::shared_ptr<rfs::DataBaseInfoS>> &infos)
{
    if (infos.empty())
    {
        return 0;
	}
	
    std::list<std::shared_ptr<rfs::DataBaseInfoS>> faces;
    std::list<std::shared_ptr<rfs::DataBaseInfoS>> objs;
    std::list<std::shared_ptr<rfs::DataBaseInfoS>> acsLogs;

    for (auto &info : infos)
    {
        if (!info)
        {
            continue;
		}
		
        const std::shared_ptr<std::vector<char>> &sInfo = info->mInfo;
        
        if (sInfo->size() < sizeof(AISnapDataHeader_t))
        {
            continue;
		}
		
        AISnapDataHeader_t *pHd = (AISnapDataHeader_t *)sInfo->data();
        
        if (pHd->DataType == DLDT_Face)
        {
            if (sInfo->size() == sizeof(AISnapFaceData_t))
            {
                faces.push_back(info);
            }
        }
        else if (pHd->DataType == DLDT_Object)
        {
            
            if (sInfo->size() >= sizeof(AISnapObjDataV3_t))
            {
                objs.push_back(info);
			}
        }
        else if (pHd->DataType == DLDT_ACSUser)
        {
            if (sInfo->size() >= sizeof(AISnapAcsDataV1_t))
            {
                acsLogs.push_back(info);
            }
        }
    }

    if (faces.empty() && objs.empty() && acsLogs.empty())
        return 0;

    int ret = 0;
    int rc = sqlite3_exec(m_pDB, "begin;", nullptr, nullptr, nullptr);
    if (rc != SQLITE_OK) 
	{
        ret = (rc == SQLITE_CORRUPT) ? -2 : -1;
        DEBUG("sqlite3_exec() error: %s !\n", sqlite3_errmsg(m_pDB));
        return ret;
    }

    if (faces.size() > 0)
    {
        const char *sql = "insert or replace into t_facelog (id, version, grpid, chn, score, stime, etime, "
                          "snapid, ftaddr, ftsize, matchedmd5, matchedid, gender, age, expression, beauty, "
                          "race, glass, mouthmask) values (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, "
                          "?11, ?12, ?13, ?14, ?15, ?16, ?17, ?18, ?19);";
                          
        sqlite3_stmt *stmt = nullptr;
        int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, nullptr);
        
        if (rc != SQLITE_OK) 
		{
            ret = (rc == SQLITE_CORRUPT) ? -2 : -1;
            DEBUG("sqlite3_prepare_v2() error: %s !\n", sqlite3_errmsg(m_pDB));
        }
        else
        {
            for (auto &info : faces)
            {
                rfs::DataBaseInfoS *pInfo = info.get();
                AISnapFaceData_t *pDat = (AISnapFaceData_t *)(pInfo->mInfo->data());

                sqlite3_bind_int(stmt, 1, pInfo->mId);
                sqlite3_bind_int64(stmt, 2, pDat->Header.Version);
                sqlite3_bind_int64(stmt, 3, pDat->GrpId);
                sqlite3_bind_int(stmt, 4, pDat->Chn);
                sqlite3_bind_int(stmt, 5, pDat->Score);
                sqlite3_bind_int64(stmt, 6, pDat->STime);
                sqlite3_bind_int64(stmt, 7, pDat->ETime);
                sqlite3_bind_int(stmt, 8, pDat->SnapId);
                sqlite3_bind_int(stmt, 9, pInfo->mFeatStartAddr);
                sqlite3_bind_int(stmt, 10, pDat->FtSize);
                sqlite3_bind_text(stmt, 11, pDat->MatchedMd5, sizeof(pDat->MatchedMd5), SQLITE_STATIC);
                sqlite3_bind_int64(stmt, 12, pDat->MatchedId);
                sqlite3_bind_int(stmt, 13, pDat->Gender);
                sqlite3_bind_int(stmt, 14, pDat->Age);
                sqlite3_bind_int(stmt, 15, pDat->Expression);
                sqlite3_bind_int(stmt, 16, pDat->Beauty);
                sqlite3_bind_int(stmt, 17, pDat->Race);
                sqlite3_bind_int(stmt, 18, pDat->Glass);
                sqlite3_bind_int(stmt, 19, pDat->MouthMask);

                rc = sqlite3_step(stmt);
                
                if (rc != SQLITE_DONE) 
				{
                    ret = (rc == SQLITE_CORRUPT) ? -2 : -1;
                    DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(m_pDB));
				}
				
                sqlite3_reset(stmt);
            }
        }

        sqlite3_finalize(stmt);
    }

    if (objs.size() > 0)
    {
        const char *sql = "insert or replace into t_objlog (id, version, chn, type, stime, "
                          "etime, snapid, ftaddr, plate, mplate, grpid) values (?1, ?2, ?3, "
                          "?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11);";
        sqlite3_stmt *stmt = nullptr;
        int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, nullptr);
        
        if (rc != SQLITE_OK) 
		{
            ret = (rc == SQLITE_CORRUPT) ? -2 : -1;
            DEBUG("sqlite3_prepare_v2() error: %s !\n", sqlite3_errmsg(m_pDB));
        }
        else
        {
            for (auto &info : objs)
            {
                rfs::DataBaseInfoS *pInfo = info.get();
                AISnapDataHeader_t *pHd = (AISnapDataHeader_t *)(pInfo->mInfo->data());
                if (pHd->Version >= 4)
                {
                    AISnapObjDataV4_t *pDV4 = (AISnapObjDataV4_t *)(pInfo->mInfo->data());

                    sqlite3_bind_int(stmt, 1, pInfo->mId);
                    sqlite3_bind_int64(stmt, 2, pHd->Version);
                    sqlite3_bind_int(stmt, 3, pDV4->Chn);
                    sqlite3_bind_int(stmt, 4, pDV4->Type);
                    sqlite3_bind_int64(stmt, 5, pDV4->STime);
                    sqlite3_bind_int64(stmt, 6, pDV4->ETime);
                    sqlite3_bind_int(stmt, 7, pDV4->SnapId);
                    sqlite3_bind_int(stmt, 8, pInfo->mFeatStartAddr);
                    sqlite3_bind_text(stmt, 9, pDV4->Plate, -1, SQLITE_STATIC);
                    sqlite3_bind_text(stmt, 10, pDV4->MatchedPlate, -1, SQLITE_STATIC);
                    sqlite3_bind_int(stmt, 11, pDV4->GrpId);
                }
                else
                {
                    AISnapObjDataV3_t *pDV3 = (AISnapObjDataV3_t *)(pInfo->mInfo->data());
                    AISnapObjDataV2_t *pDV2 = &pDV3->DataV2;
                    AISnapDataHeader_t *pHd = &pDV2->Header;
                    AISnapObjDataV1_t *pDV1 = &pDV2->DataV1;

                    sqlite3_bind_int(stmt, 1, pInfo->mId);
                    sqlite3_bind_int64(stmt, 2, pHd->Version);
                    sqlite3_bind_int(stmt, 3, pDV1->Chn);
                    sqlite3_bind_int(stmt, 4, pDV1->Type);
                    sqlite3_bind_int64(stmt, 5, pDV1->STime);
                    sqlite3_bind_int64(stmt, 6, pDV1->ETime);
                    sqlite3_bind_int(stmt, 7, pDV1->SnapId);
                    sqlite3_bind_int(stmt, 8, pInfo->mFeatStartAddr);

                    if (pHd->Version >= 2)
                    {
                        sqlite3_bind_text(stmt, 9, pDV2->Plate, -1, SQLITE_STATIC);
                    }
                    else
                    {
                        const char *es = "";
                        sqlite3_bind_text(stmt, 9, es, -1, SQLITE_STATIC);
                    }

                    if (pHd->Version >= 3)
                    {
                        sqlite3_bind_text(stmt, 10, pDV3->MatchedPlate, -1, SQLITE_STATIC);
                        sqlite3_bind_int(stmt, 11, pDV3->GrpId);
                    }
                    else
                    {
                        const char *es = "";
                        sqlite3_bind_text(stmt, 10, es, -1, SQLITE_STATIC);
                        sqlite3_bind_int(stmt, 11, 0xffffffff);
                    }
                }

                rc = sqlite3_step(stmt);
                
                if (rc != SQLITE_DONE) 
				{
                    ret = (rc == SQLITE_CORRUPT) ? -2 : -1;
                    DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(m_pDB));
				}
				
                sqlite3_reset(stmt);
            }
        }

        sqlite3_finalize(stmt);
    }

    if (acsLogs.size() > 0)
    {
        const char *sql = "insert or replace into t_acslog (id, version, stime, etime, snapid, "
                          "ftaddr, ftsize, userid, authflags, similarity, eventtype) "
                          "values (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11);";

        sqlite3_stmt *stmt = nullptr;
        int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, nullptr);

        if (rc != SQLITE_OK)
        {
            DEBUG("sqlite3_prepare_v2() error: %s !\n", sqlite3_errmsg(m_pDB));
        }
        else
        {
            for (auto &info : acsLogs)
            {
                rfs::DataBaseInfoS *pInfo = info.get();
                AISnapAcsDataV1_t *pDV1 = (AISnapAcsDataV1_t *)(pInfo->mInfo->data());

                sqlite3_bind_int(stmt, 1, pInfo->mId);
                sqlite3_bind_int64(stmt, 2, pDV1->Header.Version);
                sqlite3_bind_int64(stmt, 3, pDV1->STime);
                sqlite3_bind_int64(stmt, 4, pDV1->ETime);
                sqlite3_bind_int(stmt, 5, pDV1->SnapId);
                sqlite3_bind_int(stmt, 6, pInfo->mFeatStartAddr);
                sqlite3_bind_int(stmt, 7, pDV1->FtSize);
                sqlite3_bind_int64(stmt, 8, pDV1->UserId);
                sqlite3_bind_int(stmt, 9, pDV1->AuthFlags);
                sqlite3_bind_double(stmt, 10, pDV1->Similarity);
                sqlite3_bind_double(stmt, 11, pDV1->EventType);

                rc = sqlite3_step(stmt);

                if (rc != SQLITE_DONE)
                {
                    DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(m_pDB));
                }

                sqlite3_reset(stmt);
            }
        }

        sqlite3_finalize(stmt);
    }

    rc = sqlite3_exec(m_pDB, "commit;", nullptr, nullptr, nullptr);
    if (rc != SQLITE_OK) 
	{
        ret = (rc == SQLITE_CORRUPT) ? -2 : -1;
        DEBUG("sqlite3_exec() error: %s !\n", sqlite3_errmsg(m_pDB));
        return ret;
    }

    return ret;
}

int AIFsDBAdapter::open(const std::string &name)
{
    int rc = sqlite3_open(name.data(), &m_pDB);
    if (rc != SQLITE_OK) 
	{
        DEBUG("sqlite3_open() error: %s !\n", sqlite3_errmsg(m_pDB));
        sqlite3_close(m_pDB);
        m_pDB = nullptr;
        return rc == SQLITE_CORRUPT ? -2 : -1;
    }

    return createTable();
}

int AIFsDBAdapter::expandDatabase(const std::string &name)
{
    sqlite3 *pDb = NULL;
    int rc = sqlite3_open(name.data(), &pDb);
    if (rc != SQLITE_OK)
    {
    	DEBUG("sqlite3_open() error: %s !\n", sqlite3_errmsg(pDb));
        sqlite3_close(pDb);
        return rc == SQLITE_CORRUPT ? -2 : -1;
    }

    SGStringList objCols(AIDBEngine::getColumnNames(pDb, "t_objlog"));
    
    if (!objCols.contains("plate"))
    {
        AIDBEngine::addTextColumn(pDb, "t_objlog", "plate");
	}
	
    if (!objCols.contains("mplate"))
    {
    	AIDBEngine::addTextColumn(pDb, "t_objlog", "mplate");
	}
	
    if (!objCols.contains("grpid"))
    {
    	AIDBEngine::addTextColumn(pDb, "t_objlog", "grpid");
    }

    sqlite3_close(pDb);

    return 0;
}

void AIFsDBAdapter::close()
{
    if (m_pDB != nullptr)
    {
        sqlite3_close(m_pDB);
        m_pDB = nullptr;
        DEBUG("The database has been shut down!\n");
    }
}

int AIFsDBAdapter::selectTabal(const rfs::SearchType &info, rfs::AddIdxinfos *pResult,
                               const std::string &name)
{
    if (0 != access(name.c_str(), F_OK))
        return -2;

    sqlite3 *pDb = nullptr;
    int rc = sqlite3_open(name.data(), &pDb);
    if (rc != SQLITE_OK) 
	{
        DEBUG("sqlite3_open() error: %s !\n", sqlite3_errmsg(pDb));
        sqlite3_close(pDb);
        return rc == SQLITE_CORRUPT ? -2 : -1;
    }

    const AIFsSearchReq_t *pFsReq = static_cast<const AIFsSearchReq_t *>(&info);
    int ret = 0;
	
    if (pFsReq->SType == ASST_GetSnapFaces || pFsReq->SType == ASST_GetSnapObjects
            || pFsReq->SType == ASST_GetSnapAcsUsers)
    {
        SGByteArray cSql;
        
        if (pFsReq->SType == ASST_GetSnapFaces)
        {
            AISnapSearchReq *pReq = (AISnapSearchReq *)pFsReq->pReq;
            cSql = faceSearchCond(*pReq, false).toUtf8();
        }
        else if (pFsReq->SType == ASST_GetSnapObjects)
        {
            AIObjSearchReq *pReq = (AIObjSearchReq *)pFsReq->pReq;
            cSql = objectSearchCond(*pReq, false).toUtf8();
        }
        else if (pFsReq->SType == ASST_GetSnapAcsUsers)
        {
            ACSSnapSearchReq *pReq = (ACSSnapSearchReq *)pFsReq->pReq;
            cSql = acsLogSearchCond(*pReq, false).toUtf8();
        }
        else
        {
            DEBUG("invalid SType(%d)!\n", pFsReq->SType);
            return -1;
        }

        sqlite3_stmt *stmt = NULL;
        int rc = sqlite3_prepare_v2(pDb, cSql.constData(), cSql.size(), &stmt, NULL);
        
        if (rc != SQLITE_OK) 
		{
            ret = (rc == SQLITE_CORRUPT) ? -2 : -1;
            DEBUG("sqlite3_prepare_v2() error: %s !\n", sqlite3_errmsg(pDb));
        }
        else
        {
            while (1)
            {
                rc = sqlite3_step(stmt);
                
                if (rc != SQLITE_ROW)
                {
                    if (rc == SQLITE_ERROR) 
					{
                        ret = -1;
                        DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(pDb));
                    } else if (rc == SQLITE_CORRUPT) {
                        ret = -2;
                        DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(pDb));
                    }
                    break;
                }

                rfs::AddInfos r;
                r.id = sqlite3_column_int(stmt, 0);
                r.time = sqlite3_column_int64(stmt, 1);
                r.offset = sqlite3_column_int(stmt, 2);

                if (pFsReq->SType == ASST_GetSnapFaces || pFsReq->SType == ASST_GetSnapAcsUsers)
                    r.featSize = sqlite3_column_int(stmt, 3);
                else
                    r.featSize = 0;

                pResult->add(r);
            }
        }

        sqlite3_finalize(stmt);
    }

    sqlite3_close(pDb);

    return ret;
}

int AIFsDBAdapter::selectInfo(const std::vector<uint32_t> &ids, rfs::rfsVsv &infos,
                              rfs::SelectCriteria &condition)
{
    if (0 != access(condition.name.c_str(), F_OK))
        return -2;

    const char *sql_face = "select version, grpid, chn, score, stime, etime, snapid, matchedmd5, "
                           "matchedid, gender, age, expression, beauty, race, glass, mouthmask "
                           "from t_facelog where id=?1;";
    const char *sql_obj = "select version, chn, type, stime, etime, snapid, plate, mplate, grpid "
                          "from t_objlog where id=?1;";
    const char *sql_acs = "select version, stime, etime, snapid, userid, authflags, similarity, "
                          "eventtype from t_acslog where id=?1;";
    const char *sql = NULL;
    if (condition.selectType == DLDT_Face)
        sql = sql_face;
    else if (condition.selectType == DLDT_Object)
        sql = sql_obj;
    else if (condition.selectType == DLDT_ACSUser)
        sql = sql_acs;

    if (!sql)
        return -1;

    sqlite3 *pDb = nullptr;
    int rc = sqlite3_open(condition.name.c_str(), &pDb);
    if (rc != SQLITE_OK) 
	{
        DEBUG("sqlite3_open() error: %s !\n", sqlite3_errmsg(pDb));
        sqlite3_close(pDb);
        return rc == SQLITE_CORRUPT ? -2 : -1;
    }

    int ret = 0;
    sqlite3_stmt *stmt = NULL;
    rc = sqlite3_prepare_v2(pDb, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK) 
	{
        ret = (rc == SQLITE_CORRUPT) ? -2 : -1;
        DEBUG("sqlite3_prepare_v2() error: %s !\n", sqlite3_errmsg(pDb));
    }
    else
    {
        for (size_t i = 0; i < ids.size(); i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int(stmt, 1, ids[i]);
            rc = sqlite3_step(stmt);
            
            if (rc != SQLITE_ROW)
            {
                if (rc == SQLITE_ERROR) 
				{
                    ret = -1;
                    DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(pDb));
                    break;
                } 
				else if (rc == SQLITE_CORRUPT) 
				{
                    ret = -2;
                    DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(pDb));
                    break;
                }
                continue;
            }

            std::shared_ptr<std::vector<char>> &info = infos[i];
            if (!info)
                continue;

            if (condition.selectType == DLDT_Face)
            {
                info->resize(sizeof(AISnapFaceData_t));
                AISnapFaceData_t *pDat = (AISnapFaceData_t *)info->data();

                pDat->Header.DataType = DLDT_Face;
                pDat->Header.Version = sqlite3_column_int(stmt, 0);
                pDat->GrpId = sqlite3_column_int64(stmt, 1);
                pDat->Chn = sqlite3_column_int(stmt, 2);
                pDat->Score = sqlite3_column_int(stmt, 3);
                pDat->STime = sqlite3_column_int(stmt, 4);
                pDat->ETime = sqlite3_column_int(stmt, 5);
                pDat->SnapId = sqlite3_column_int(stmt, 6);

                const char *cs = (const char *)sqlite3_column_text(stmt, 7);
                
                if (cs)
                {
                	rs_strncpy_s(pDat->MatchedMd5, sizeof(pDat->MatchedMd5), cs, sizeof(pDat->MatchedMd5));
				}
				
                pDat->MatchedId = sqlite3_column_int(stmt, 8);
                pDat->Gender = sqlite3_column_int(stmt, 9);
                pDat->Age = sqlite3_column_int(stmt, 10);
                pDat->Expression = sqlite3_column_int(stmt, 11);
                pDat->Beauty = sqlite3_column_int(stmt, 12);
                pDat->Race = sqlite3_column_int(stmt, 13);
                pDat->Glass = sqlite3_column_int(stmt, 14);
                pDat->MouthMask = sqlite3_column_int(stmt, 15);
            } 
            else if (condition.selectType == DLDT_Object)
            {
                 
                info->resize(sizeof(AISnapObjData_t));
                AISnapObjData_t *pDat = (AISnapObjData_t *)info->data();

                uint32_t version = sqlite3_column_int(stmt, 0);
                pDat->Header.Version = version >= 4 ? version : 4;

                pDat->Header.DataType = DLDT_Object;
                pDat->Chn = sqlite3_column_int(stmt, 1);
                pDat->Type = sqlite3_column_int(stmt, 2);
                pDat->STime = sqlite3_column_int(stmt, 3);
                pDat->ETime = sqlite3_column_int(stmt, 4);
                pDat->SnapId = sqlite3_column_int(stmt, 5);
                pDat->GrpId = sqlite3_column_int(stmt, 8);

                const char *plate = (char *)sqlite3_column_text(stmt, 6);
                int plateBytes = sqlite3_column_bytes(stmt, 6);
                
                if (plate && plateBytes > 0)
                {
                	rs_strncpy_s(pDat->Plate, sizeof(pDat->Plate), plate, sizeof(pDat->Plate));
                }
                else
                {
                	rs_memset_s(pDat->Plate, sizeof(pDat->Plate), 0, sizeof(pDat->Plate));
                }

                const char *matchedPlate = (char *)sqlite3_column_text(stmt, 7);
                plateBytes = sqlite3_column_bytes(stmt, 7);
                
                if (matchedPlate && plateBytes > 0)
                {
                	rs_strncpy_s(pDat->MatchedPlate, sizeof(pDat->MatchedPlate), matchedPlate, sizeof(pDat->MatchedPlate));
                }
                else
                {
                	rs_memset_s(pDat->MatchedPlate, sizeof(pDat->MatchedPlate), 0, sizeof(pDat->MatchedPlate));
                }
            }
            else if (condition.selectType == DLDT_ACSUser)
            {
                info->resize(sizeof(AISnapAcsData_t));
                AISnapAcsDataV1_t *pDV1 = (AISnapAcsDataV1_t *)info->data();

                pDV1->Header.DataType = DLDT_Face;
                pDV1->Header.Version = sqlite3_column_int(stmt, 0);
                pDV1->STime = sqlite3_column_int(stmt, 1);
                pDV1->ETime = sqlite3_column_int(stmt, 2);
                pDV1->SnapId = sqlite3_column_int(stmt, 3);
                pDV1->UserId = sqlite3_column_int(stmt, 4);
                pDV1->AuthFlags = sqlite3_column_int(stmt, 5);
                pDV1->Similarity = sqlite3_column_double(stmt, 6);
                pDV1->EventType = sqlite3_column_int(stmt, 7);
            }
        }
    }

    sqlite3_finalize(stmt);

    sqlite3_close(pDb);

    return ret;
}

int AIFsDBAdapter::count(const rfs::SearchType &info, const std::string &name)
{
    if (0 != access(name.c_str(), F_OK))
        return -2;

    sqlite3 *pDb = nullptr;
    int rc = sqlite3_open(name.data(), &pDb);
    if (rc != SQLITE_OK) 
	{
        DEBUG("sqlite3_open() error: %s !\n", sqlite3_errmsg(pDb));
        sqlite3_close(pDb);
        return rc == SQLITE_CORRUPT ? -2 : -1;
    }

    int cnt = -1;
    const AIFsSearchReq_t *pFsReq = static_cast<const AIFsSearchReq_t *>(&info);
    
    if (pFsReq->SType == ASST_GetSnapFaceCount)
    {
        AISnapSearchReq *pReq = (AISnapSearchReq *)pFsReq->pReq;
        SGByteArray cSql(faceSearchCond(*pReq, true).toUtf8());
        cnt = _getValue(cSql.constData(), cSql.size(), pDb);
    }
    else if (pFsReq->SType == ASST_GetSnapObjectCount)
    {
        AIObjSearchReq *pReq = (AIObjSearchReq *)pFsReq->pReq;
        SGByteArray cSql(objectSearchCond(*pReq, true).toUtf8());
        cnt = _getValue(cSql.constData(), cSql.size(), pDb);
    }
    else if (pFsReq->SType == ASST_GetSnapAcsUserCount)
    {
        ACSSnapSearchReq *pReq = (ACSSnapSearchReq *)pFsReq->pReq;
        SGByteArray cSql(acsLogSearchCond(*pReq, true).toUtf8());
        cnt = _getValue(cSql.constData(), cSql.size(), pDb);
    }

    sqlite3_close(pDb);

    return cnt;
}

int AIFsDBAdapter::_getValue(const char *sql, int length, sqlite3 *pDb)
{
    int val = -1;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(pDb, sql, length, &stmt, NULL);
    
    if (rc != SQLITE_OK)
    {
        DEBUG("sqlite3_prepare_v2() error: %s !\n", sqlite3_errmsg(pDb));
    }
    else
    {
        while (1)
        {
            rc = sqlite3_step(stmt);
            
            if (rc == SQLITE_ROW)
            {
                val = sqlite3_column_int(stmt, 0);
            }
            else
            {
                if (rc == SQLITE_ERROR)
                {
                    DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(pDb));
				}
				
                break;
            }
        }
    }

    sqlite3_finalize(stmt);

    return val;
}

int AIFsDBAdapter::check(const std::vector<uint32_t> &ids, rfs::rfsVsi &result,
                         const std::string &name, const uint32_t type)
{
    for (size_t i = 0; i < result.size(); i++)
	{
        *result[i] = -1;
	}
	
    if (0 != access(name.c_str(), F_OK))
    {
		return -2;
	}
	
    sqlite3 *pDb = nullptr;
    int rc = sqlite3_open(name.data(), &pDb);
	
    if (rc != SQLITE_OK)
	{
		DEBUG("sqlite3_open() error: %s !\n", sqlite3_errmsg(pDb));
        sqlite3_close(pDb);
        return rc == SQLITE_CORRUPT ? -2 : -1;
    }

    const char *sql_face = "select count(*) from t_facelog where id=?1;";
    const char *sql_obj = "select count(*) from t_objlog where id=?1;";
    const char *sql_acs = "select count(*) from t_acslog where id=?1;";

    const char *sql = NULL;

    if (type == DLDT_Face)
        sql = sql_face;
    else if (type == DLDT_Object)
        sql = sql_obj;
    else if (type == DLDT_ACSUser)
        sql = sql_acs;

    if (!sql)
    {
        DEBUG("invalid type(%d)!\n", type);
        return -1;
    }

    sqlite3_stmt *stmt = NULL;
    rc = sqlite3_prepare_v2(pDb, sql, strlen(sql), &stmt, NULL);
	
    if (rc != SQLITE_OK)
	{
		DEBUG("sqlite3_prepare_v2() error: %s !\n", sqlite3_errmsg(pDb));
    }
	else
	{
        for (size_t i = 0; i < ids.size(); i++)
		{
            sqlite3_reset(stmt);
            sqlite3_bind_int(stmt, 1, ids[i]);
			
            while (1)
			{
                rc = sqlite3_step(stmt);
				
                if (rc == SQLITE_ROW)
				{
                    int cnt = sqlite3_column_int(stmt, 0);
					
                    if (cnt > 0)
					{
                        *result[i] = 1;
					}
					
                    break;
                }
				else
				{
                    if (rc == SQLITE_ERROR)
					{
						DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(pDb));
					}
					
                    break;
                }
            }
        }
    }

    sqlite3_finalize(stmt);

    sqlite3_close(pDb);

    return 0;
}
