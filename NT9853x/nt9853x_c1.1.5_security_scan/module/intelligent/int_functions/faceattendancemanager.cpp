#include "faceattendancemanager.h"

#ifdef _SUPPORT_INT_V3_
#include <boost/format.hpp>
#include "timerpool.h"
#include "aidbengine.h"
#include "csvwriter.h"
#include "cmder.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#endif
#include "systimemanage.h"

#define SEND_EMAIL_CRCLE 60000  
#define FILE_NAME_LEN_MAX 64    
#define SIMILARITY 70           

CFaceAttendanceManager *CFaceAttendanceManager::m_pSelf = NULL;

void dtCrtAndSndEm(timer_id /*iTid*/, CFaceAttendanceManager *pclTQ)
{
    if (pclTQ)
    {
        pclTQ->processFileData();
    }
}

RS_BOOL StringToTime(const std::string &strTime, unsigned char &h, unsigned char &m, unsigned char &s)
{
    int ret = 0;
    int nH, nM, nS;

    ret = sscanf(strTime.c_str(), "%02d:%02d:%02d", &nH, &nM, &nS);
    if (ret != 3)
    {
        return RS_FALSE;
    }

    h = nH;
    m = nM;
    s = nS;

    return RS_TRUE;
}

CFaceAttendanceManager::CFaceAttendanceManager() : TaskQueue(20)
{
    m_TimerID = 0;
    m_pAIFileManager = new AIFileManager;
    m_FilePath = boost::str(boost::format("%s/AiAttendance") % EXTEND_MOUNT_DIR);
    m_stSendParam.eSndMode = MAX_SEND_MODE;

    creatDir();
}

CFaceAttendanceManager::~CFaceAttendanceManager()
{
    stopTimer();

    delete m_pAIFileManager;
    m_pSelf = NULL;
}

void CFaceAttendanceManager::init()
{
    if (m_pSelf)
    {
        return;
    }

    m_pSelf = new CFaceAttendanceManager;
    if (NULL == m_pSelf)
    {
        DEBUG("m_pSelf is NULL!");
        return;
    }

    m_pSelf->addUpdateParamTask();
}

void CFaceAttendanceManager::addUpdateParamTask()
{
    if (NULL == m_pSelf)
    {
        DEBUG("m_pSelf is NULL!");
        return;
    }

    const IpcSysJsonPara::Aifaceatd_Param_t *pstFatdParam = NULL;
    GetStructPtrM(pstFatdParam, IpcSysJsonPara::Aifaceatd_Param_t, IpcSysJsonPara::TYPE_AIFACEATD);

    SendEmailParam_T stSendParam{};
    stSendParam.bSend = pstFatdParam->Enable;
    stSendParam.eSndMode = (SEND_EMAIL_MODE_E)pstFatdParam->SendMode;
    stSendParam.iSndWkOrDay = pstFatdParam->SendWkOrDay + 1;
    stSendParam.ucWkDs = pstFatdParam->WorkDay;
    stSendParam.arcGrpId = pstFatdParam->GroupId;
    stSendParam.arucChns = pstFatdParam->ChnSwitch;
    std::string sTime = pstFatdParam->SendTime;
    StringToTime(sTime, stSendParam.arcSendTime[0], stSendParam.arcSendTime[1], stSendParam.arcSendTime[2]);
    sTime = pstFatdParam->OnDutyTime;
    StringToTime(sTime, stSendParam.arcOnDutyTime[0], stSendParam.arcOnDutyTime[1], stSendParam.arcOnDutyTime[2]);
    sTime = pstFatdParam->OffDutyTime;
    StringToTime(sTime, stSendParam.arcOffDutyTime[0], stSendParam.arcOffDutyTime[1], stSendParam.arcOffDutyTime[2]);

    SendControlTask *psttmpTask = new SendControlTask;
    psttmpTask->eType = UPDATA_PARAM;
    psttmpTask->vtParam.resize(sizeof(SendEmailParam_T));
    rs_memcpy_s(psttmpTask->vtParam.data(), psttmpTask->vtParam.size(), (char *)&stSendParam, sizeof(SendEmailParam_T));
    m_pSelf->addTask(psttmpTask);
}

void CFaceAttendanceManager::addSendTask(const hl::json::Value &objJsonData)
{
    if (NULL == m_pSelf)
    {
        DEBUG("m_pSelf is NULL!");
        return;
    }

    SendControlTask *psttmpTask = new SendControlTask;

    psttmpTask->eType = SEND_CYCLE;
    psttmpTask->vtParam.resize(FILE_NAME_LEN_MAX);

    if (objJsonData.HasMember("FileName") && objJsonData["FileName"].IsString())
    {
        std::string strFileName = objJsonData["FileName"].GetString();
        rs_strncpy_s(psttmpTask->vtParam.data(), psttmpTask->vtParam.size(), strFileName.c_str(), psttmpTask->vtParam.size() - 1);
    }

    m_pSelf->addTask(psttmpTask);
}

int CFaceAttendanceManager::processTask(Task *pstTask)
{
    SendControlTask *pstTaskParam = static_cast<SendControlTask *>(pstTask);

    switch (pstTaskParam->eType)
    {
    case UPDATA_PARAM:
    {
        if (MAX_SEND_MODE != m_stSendParam.eSndMode)
        {
            stopTimer();
            removeFile(REMOVE_ALL);
        }

        updateSendParam(pstTaskParam->vtParam.data());

        if (m_stSendParam.bSend)
        {
            startTimer();
        }
        break;
    }
    case SEND_CYCLE:
    {
        processSendEmail(pstTaskParam->vtParam.data());

        
        
        removeFile(REMOVE_UNSPECIFIED, pstTaskParam->vtParam.data());

        break;
    }
    default:
    {
        DEBUG("Unknow Type:%d!", pstTaskParam->eType);
        break;
    }
    }

    return 0;
}

void CFaceAttendanceManager::sspdFaceAttendanceTask()
{
    if (m_pSelf)
    {
        m_pSelf->suspend();
    }
}

void CFaceAttendanceManager::rstFaceAttendanceTask()
{
    if (m_pSelf)
    {
        m_pSelf->creatDir();
        m_pSelf->restore();
    }
}

void CFaceAttendanceManager::processFileData()
{
     
    creatDir();

     
    SGDateTime cltmpCurDT = SGDateTime::currentDateTime();

     
    std::string srtmpPath = boost::str(boost::format("%04d-%02d-%02d.csv") % cltmpCurDT.date().year() % cltmpCurDT.date().month() % cltmpCurDT.date().day());

    if (isFileExist((char *)srtmpPath.c_str()))
    {
        return;
    }

     
    SGDateTime cltmpStartDT;
    cltmpStartDT.setTime(SGTime(0, 0, 0));

    SGDateTime cltmpEndDT;
    cltmpEndDT.setTime(SGTime(23, 59, 59));

    SGTime cltmpSendDT(m_stSendParam.arcSendTime[0], m_stSendParam.arcSendTime[1], m_stSendParam.arcSendTime[2]);

    if (DAY_SEND_MODE == m_stSendParam.eSndMode)
    {
        if (cltmpSendDT <= cltmpCurDT.time())
        {
            cltmpStartDT.setDate(cltmpCurDT.addDays(-1).date());
            cltmpEndDT.setDate(cltmpStartDT.date());
        }
    }
    else if (WEEK_SEND_MODE == m_stSendParam.eSndMode)
    {
        int itmpWk = cltmpCurDT.date().dayOfWeek();

        if (itmpWk == m_stSendParam.iSndWkOrDay)
        {
            if (cltmpSendDT <= cltmpCurDT.time())
            {
                cltmpStartDT.setDate(cltmpCurDT.addDays(-8).date());
                cltmpEndDT.setDate(cltmpCurDT.addDays(-1).date());
            }
        }
    }
    else if (MONTH_SEND_MODE == m_stSendParam.eSndMode)
    {
         
        int itmpY, itmpM, itmpD;
        cltmpCurDT.date().getDate(&itmpY, &itmpM, &itmpD);

        int itmpDaysCnt = cltmpCurDT.date().daysInMonth();

        if ((itmpD == m_stSendParam.iSndWkOrDay) ||
            (m_stSendParam.iSndWkOrDay > itmpDaysCnt && itmpD == itmpDaysCnt))
        {
            if (cltmpSendDT <= cltmpCurDT.time())
            {
                SGDate cltmpStartDate(cltmpCurDT.addMonths(-1).date());

                if (cltmpStartDate.day() != m_stSendParam.iSndWkOrDay)
                {
                    itmpDaysCnt = cltmpStartDate.daysInMonth();

                    if (cltmpStartDate.day() != itmpDaysCnt)
                    {
                        cltmpStartDate.setDate(cltmpStartDate.year(), cltmpStartDate.month(), itmpDaysCnt);
                    }
                }

                cltmpStartDT.setDate(cltmpStartDate);
                cltmpEndDT.setDate(cltmpCurDT.addDays(-1).date());
            }
        }
    }
    else
    {
        return;
    }

     
    if (cltmpStartDT.isValid() && cltmpEndDT.isValid() && cltmpEndDT > cltmpStartDT)
    {
         
        record_time_t recordStartTime;
        rsDTtoRecDT(cltmpStartDT, recordStartTime);

        record_time_t recordEndTime;
        rsDTtoRecDT(cltmpEndDT, recordEndTime);

         
        SGVector<SharedDLGroup> vttmpGrps(AIDBEngine::self()->getFaceGroupConfigs(0x1 << DLDT_Face, false, false));
        SGVector<long long> vttmpAlmGrpsId;

        for (int i = 0; i < vttmpGrps.size(); i++)
        {
            if (CHK_BIT_UNINT(&m_stSendParam.arcGrpId, i))
            {
                vttmpAlmGrpsId.append(vttmpGrps[i]->Id);
            }
        }

         
        SGVector<long long> vttmpFcId(AIDBEngine::self()->getDBFacesId(vttmpAlmGrpsId));

        SGList<FeatureInfo> lttmpFtInfo;

        for (int i = 0; i < vttmpFcId.size(); i++)
        {
            FeatureInfo sttmpFtInfo;
            sttmpFtInfo.Id = vttmpFcId[i];
            lttmpFtInfo.append(sttmpFtInfo);
        }

         
        SGBitArray chnFlags;
        chnFlags.fromRawBytes(&m_stSendParam.arucChns, sizeof(m_stSendParam.arucChns) * 8);

        AIFaceSearchAttr fAttr;
        rs_memset_s(&fAttr, sizeof(fAttr), 0, sizeof(fAttr));

        AICount_t cntInfo = m_pAIFileManager->searchSnapedFaces(recordStartTime, recordEndTime, vttmpAlmGrpsId,
                                                                chnFlags, fAttr, lttmpFtInfo, SIMILARITY, true);
        RS_U32 itmpMtCnt = cntInfo.ResultCnt;

        if (itmpMtCnt > AIDBEngine::self()->getMaxLogFacesNum())
        {
            itmpMtCnt = AIDBEngine::self()->getMaxLogFacesNum();
        }

         
        if (itmpMtCnt)
        {
            SnapedFaceResult sttmpRet = m_pAIFileManager->getSnapedFaces(0, itmpMtCnt, false, false, false, false);

            SGList<FaceInfo> lttmpFcIf(AIDBEngine::self()->getFaces(vttmpFcId,
                                                                    std::vector<std::string>(),
                                                                    0, vttmpFcId.size(),
                                                                    false, false, false));

            if (writeCsvFile((char *)srtmpPath.c_str(), cltmpStartDT, cltmpEndDT, lttmpFcIf, vttmpGrps, sttmpRet.Faces))
            {
                hl::json::document spcltmpDom;
                spcltmpDom.SetObject();

                hl::json::Value objFileName(hl::json::kObjectType);
                objFileName.AddMember("FileName", srtmpPath, spcltmpDom.GetAllocator());
                addSendTask(objFileName);
            }
        }
        else
        {
            creatCsvFile((char *)srtmpPath.c_str());  
        }
    }
}

void CFaceAttendanceManager::updateSendParam(void *pvParam)
{
    if (pvParam)
    {
        rs_memcpy_s(&m_stSendParam, sizeof(SendEmailParam_T), pvParam, sizeof(m_stSendParam));
    }
}

void CFaceAttendanceManager::startTimer()
{
    if (0 == m_TimerID)
    {
        m_TimerID = TimerPool::startTimer(SEND_EMAIL_CRCLE, std::bind(dtCrtAndSndEm, std::placeholders::_1, this), {"dtCrtAndSndEm"}, -1, this);
    }
}

void CFaceAttendanceManager::stopTimer()
{
    if (m_TimerID)
    {
        TimerPool::killTimer(m_TimerID);
    }

    m_TimerID = 0;
}

bool CFaceAttendanceManager::isFileExist(char *pFileNane)
{
    if (NULL == pFileNane)
    {
        return false;
    }

    std::string srtmpPath = boost::str(boost::format("%s/%s") % m_FilePath.c_str() % pFileNane);

    return (0 == access(srtmpPath.c_str(), 0));
}

void CFaceAttendanceManager::processSendEmail(char *pFileNane)
{
    if (NULL == pFileNane)
    {
        return;
    }

    const IpcSysJsonPara::NewEmailParam_t *pEmailParam = NULL;
    GetStructPtrM(pEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);

    if (pEmailParam->EmailSwitch == RS_FALSE)
    {
        DEBUG("Email switch is closed!");
        return;
    }

    if (isFileExist(pFileNane))
    {
        DateTime_t stDateTime = SysTimeManage::GetSysTime();

        char s8Text[256]{};
        rs_sprintf_s(s8Text, sizeof(s8Text),
                     "<p>Face Attendance:<br/>%04d/%02d/%02d %02d:%02d:%02d</p>",
                     stDateTime.year, stDateTime.month, stDateTime.day, 
                     stDateTime.hour, stDateTime.minute, stDateTime.second);

		#ifdef _SUPPORT_EMAIL_
        EmailManage::AnnexInfo_S stAnnexInfo{};
        stAnnexInfo.sName = pFileNane;

        std::string sPath = boost::str(boost::format("%s/%s") % m_FilePath % pFileNane);
        FILE *fp = fopen(sPath.c_str(), "rb");
        if (fp)
        {
            fseek(fp, 0, SEEK_END);
            stAnnexInfo.vData.resize(ftell(fp), 0);
            fseek(fp, 0, SEEK_SET);
            fread(stAnnexInfo.vData.data(), 1, stAnnexInfo.vData.size(), fp);
            fclose(fp);
        }

        EmailManage::EmailData_S stEmailData{};
        stEmailData.AddNetInfoText();
        stEmailData.AddText(s8Text);
        stEmailData.AddAnnex(stAnnexInfo);
        EmailManage::Instance()->SendEmail(stEmailData);
		#endif
    }
}

void CFaceAttendanceManager::rsDTtoRecDT(const SGDateTime &clRsDT, record_time_t &stRcDT)
{
    int itmpY, itmpM, itmpD;

    SGTime cltmpTm = clRsDT.time();
    SGDate cltmpDT = clRsDT.date();

    cltmpDT.getDate(&itmpY, &itmpM, &itmpD, SG::DM_Miladi);

    stRcDT.year = itmpY - 2000;
    stRcDT.month = itmpM;
    stRcDT.day = itmpD;
    stRcDT.hour = cltmpTm.hour();
    stRcDT.minute = cltmpTm.minute();
    stRcDT.second = cltmpTm.second();
}

SGDateTime CFaceAttendanceManager::tmtToRsDT(unsigned long long ullSec)
{
    SGDateTime cltmpDT(SGDateTime::fromTime_t(ullSec).toUTC());

    int itmpY, itmpM, itmpD;
    cltmpDT.date().getDate(&itmpY, &itmpM, &itmpD);

    SGTime cltmpT(cltmpDT.time());
    int itmpH = cltmpT.hour();
    int itmpMn = cltmpT.minute();
    int itmpS = cltmpT.second();

    return SGDateTime(SGDate(itmpY, itmpM, itmpD), SGTime(itmpH, itmpMn, itmpS));
}

void CFaceAttendanceManager::tmtToRsDT(unsigned long long ullSec, SGDateTime &clRsDT)
{
    SGDateTime cltmpDT(SGDateTime::fromTime_t(ullSec).toUTC());

    int itmpY, itmpM, itmpD;
    cltmpDT.date().getDate(&itmpY, &itmpM, &itmpD);

    SGTime cltmpT(cltmpDT.time());
    int itmpH = cltmpT.hour();
    int itmpMn = cltmpT.minute();
    int itmpS = cltmpT.second();

    clRsDT = SGDateTime(SGDate(itmpY, itmpM, itmpD), SGTime(itmpH, itmpMn, itmpS));
}

void CFaceAttendanceManager::removeFile(FILE_CONTROL_TYPE_E eMode, char *pFileNane)
{
    if (REMOVE_ALL == eMode)
    {
        std::string srtmpCmd = boost::str(boost::format("rm -rf %s/*") % m_FilePath.c_str());

        Cmder::system(srtmpCmd.c_str());
    }
    else if (REMOVE_SPECIFIED == eMode)
    {
        if (pFileNane)
        {
            std::string srtmpCmd = boost::str(boost::format("rm -rf %s/%s") % m_FilePath.c_str() % pFileNane);

            Cmder::system(srtmpCmd.c_str());
        }
    }
    else if (REMOVE_UNSPECIFIED == eMode)
    {
        if (pFileNane)
        {
            std::string srtmpCmd = boost::str(boost::format("cd %s; ls | grep -v %s | grep -v face-attendance-* | xargs rm -rf") % m_FilePath.c_str() % pFileNane);

            Cmder::system(srtmpCmd.c_str());
        }
    }
}

bool CFaceAttendanceManager::creatCsvFile(char *pFileNane)
{
    if (NULL == pFileNane)
    {
        return false;
    }

    std::string srtmpPath = boost::str(boost::format("%s/%s") % m_FilePath.c_str() % pFileNane);

    CsvWriter cltmpCsv(srtmpPath.c_str());

    if (cltmpCsv.isValid())
    {
        cltmpCsv.close();
        return true;
    }

    return false;
}

bool CFaceAttendanceManager::writeCsvFile(char *pFileNane,
                                          SGDateTime &clStartDT,
                                          SGDateTime &clEndDT,
                                          SGList<FaceInfo> &listFaceInfo,
                                          SGVector<SharedDLGroup> &vtGrps,
                                          SGList<SAISnapedFaceInfo> &listSnapFaceInfo)
{
    if ((NULL == pFileNane) ||
        (clStartDT >= clEndDT) ||
        (0 == listFaceInfo.size()) ||
        (0 == listSnapFaceInfo.size()))
    {
        return false;
    }

    std::string srtmpPath = boost::str(boost::format("%s/%s") % m_FilePath.c_str() % pFileNane);

    CsvWriter cltmpCsv(srtmpPath.c_str());

    if (cltmpCsv.isValid())
    {
        int itmpDaysCnt = 0;

        SGDate cltmpStartDate = clStartDT.date();
        SGDate cltmpEndDate = clEndDT.date();

        if (cltmpStartDate.isValid() && cltmpEndDate.isValid() && (cltmpEndDate > cltmpStartDate))
        {
            itmpDaysCnt = cltmpStartDate.daysTo(cltmpEndDate);
        }

         
        CsvWriter::Row &csRowHead = cltmpCsv.addRow();

        csRowHead << "No."
                  << "Name"
                  << "Group";

        for (int i = 0; i < itmpDaysCnt + 1; i++)
        {
            csRowHead.append(cltmpStartDate.addDays(i).toString(getDateFormat())); 
        }

        csRowHead << "Late"
                  << "Leave Early"
                  << "Absence";

        mpFaceAttendanceInfo mptmpInfo = getFaceAttendenceInfoMp(listSnapFaceInfo);

         
        for (int i = 0; i < listFaceInfo.size(); i++)
        {
            CsvWriter::Row &cltmpRow = cltmpCsv.addRow();

             
            cltmpRow << SGString::number(i + 1) << listFaceInfo[i].Name.constData();

             
            for (int j = 0; j < vtGrps.size(); j++)
            {
                if (listFaceInfo[i].GrpId == vtGrps[j]->Id)
                {
                    SGString srtmpGrpNm(vtGrps[j]->Name);

                    if (srtmpGrpNm.isEmpty())
                    {
                        srtmpGrpNm.append(SGString("G%1").arg(vtGrps[j]->Id));
                    }

                    cltmpRow.append(srtmpGrpNm);
                    break;
                }
            }

             
            int itmpAsnCnt = 0, itmpLtCnt = 0, itmpElCnt = 0;
            SGVector<FaceAttendanceInfo_T> vFaceAttendanceInfo(getFaceAttendenceInfo(listFaceInfo[i], clStartDT, clEndDT, mptmpInfo));

            for (int j = 0; j < vFaceAttendanceInfo.size(); j++)
            {
                SGString srtmpTs;
                SGString srtmpPa("   ");

                 
                switch (vFaceAttendanceInfo[j].eState)
                {
                case NORMAL:
                {
                    srtmpTs.append(SGUcs2(0x221a));
                    srtmpTs.append(srtmpPa);
                    break;
                }
                case LATE:
                {
                    srtmpTs.append(SGUcs2(0x2192));
                    srtmpTs.append(srtmpPa);
                    itmpLtCnt++;
                    break;
                }
                case LEAVE_EARLY:
                {
                    srtmpTs.append(SGUcs2(0x2190));
                    srtmpTs.append(srtmpPa);
                    itmpElCnt++;
                    break;
                }
                case LATE_LEAVE_EARLY:
                {
                    srtmpTs.append(SGUcs2(0x2190));
                    srtmpTs.append(',');
                    srtmpTs.append(SGUcs2(0x2192));
                    itmpLtCnt++;
                    itmpElCnt++;
                    break;
                }
                case ABSENCE:
                {
                    srtmpTs.append(SGUcs2(0x25cb));
                    srtmpTs.append(srtmpPa);
                    itmpAsnCnt++;
                    break;
                }
                default:
                {
                    break;
                }
                }

                 
                if (vFaceAttendanceInfo[j].clOnDT.isValid())
                {
                    srtmpTs += SGString(" [") +
                               SGString("CH1") +
                               ',' +
                               vFaceAttendanceInfo[j].clOnDT.toString("hh:mm:ss") + ']';
                }

                 
                if (vFaceAttendanceInfo[j].clOffDT.isValid())
                {
                    srtmpTs += SGString(" - [") +
                               SGString("CH1") +
                               ',' +
                               vFaceAttendanceInfo[j].clOffDT.toString("hh:mm:ss") + ']';
                }

                cltmpRow.append(srtmpTs);
            }

             
            cltmpRow << SGString::number(itmpLtCnt)
                     << SGString::number(itmpElCnt)
                     << SGString::number(itmpAsnCnt);
        }

        cltmpCsv.close();

        return true;
    }

    return false;
}

SGString CFaceAttendanceManager::getDateFormat()
{
    const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
    GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);

    SGString strDateFormat;

    if (pstSysGenParam->DateMode == DATE_FMT_BIAS_MDY)
    {
        strDateFormat = "MM/dd/yyyy";
    }
    else if (pstSysGenParam->DateMode == DATE_FMT_LINE_YMD)
    {
        strDateFormat = "yyyy-MM-dd";
    }
    else if (pstSysGenParam->DateMode == DATE_FMT_BIAS_DMY)
    {
        strDateFormat = "dd/MM/yyyy";
    }

    return strDateFormat;
}

mpFaceAttendanceInfo CFaceAttendanceManager::getFaceAttendenceInfoMp(SGList<SAISnapedFaceInfo> &listSnapFaceInfo)
{
    mpFaceAttendanceInfo mptmpInfo;

    for (int i = 0; i < listSnapFaceInfo.size(); i++)
    {
        if (listSnapFaceInfo[i]->MatchedId < 0)
        {
            continue;
        }

        SGDateTime cltmpStartDT(tmtToRsDT(listSnapFaceInfo[i]->StartTime));
        SGDateTime cltmpEndDT(tmtToRsDT(listSnapFaceInfo[i]->EndTime));

        if (false == cltmpStartDT.isValid() || false == cltmpEndDT.isValid())
        {
            continue;
        }

        mpSnapInfo &mptmpSnapInfo = mptmpInfo[listSnapFaceInfo[i]->MatchedId];
        SGVector<SnapInfo_T> &vtmpSnapInfo = mptmpSnapInfo[rsDToKey(cltmpStartDT.date())];

        SnapInfo_T sttmpIf;
        sttmpIf.ucChn = listSnapFaceInfo[i]->Chn;
        sttmpIf.clOnDT = cltmpStartDT;
        sttmpIf.clOffDT = cltmpEndDT;

        vtmpSnapInfo.append(sttmpIf);
    }

    return mptmpInfo;
}

SGVector<FaceAttendanceInfo_T> CFaceAttendanceManager::getFaceAttendenceInfo(const FaceInfo &stFcIf,
                                                                             SGDateTime &clStartDT,
                                                                             SGDateTime &clEndDT,
                                                                             mpFaceAttendanceInfo &mpDtl)
{
    SGVector<FaceAttendanceInfo_T> vFaceAttendanceInfo;

    if ((clStartDT.isValid() == RS_FALSE) ||
        (clEndDT.isValid() == RS_FALSE) ||
        (clStartDT >= clEndDT))
    {
        return vFaceAttendanceInfo;
    }

    SGDate cltmpStartDate = clStartDT.date();
    SGDate cltmpEndDate = clEndDT.date();

    vFaceAttendanceInfo.resize(cltmpStartDate.daysTo(cltmpEndDate) + 1);

    mpSnapInfo mptmpSnapInfo = mpDtl.value(stFcIf.Id);
    SGTime clOnDtT(m_stSendParam.arcOnDutyTime[0], m_stSendParam.arcOnDutyTime[1], m_stSendParam.arcOnDutyTime[2]);
    SGTime clOffDtT(m_stSendParam.arcOffDutyTime[0], m_stSendParam.arcOffDutyTime[1], m_stSendParam.arcOffDutyTime[2]);

    /*
 
        1、                       
        2、                        
        3、                              /              
    */
    for (int i = 0; i < vFaceAttendanceInfo.size(); i++)
    {
        SGDate cltmpD(cltmpStartDate.addDays(i));
        bool btmpWkD = CHK_BIT_UNINT(&m_stSendParam.ucWkDs, cltmpD.dayOfWeek() - 1);

        if (mptmpSnapInfo.isEmpty())
        {
            vFaceAttendanceInfo[i].eState = btmpWkD ? ABSENCE : NORMAL;
            continue;
        }

        SGVector<SnapInfo_T> vttmpSnpIf = mptmpSnapInfo.value(rsDToKey(cltmpD));

        if (vttmpSnpIf.isEmpty())
        {
            vFaceAttendanceInfo[i].eState = btmpWkD ? ABSENCE : NORMAL;
            continue;
        }

        vFaceAttendanceInfo[i].ucOnChn = vttmpSnpIf.first().ucChn;
        vFaceAttendanceInfo[i].ucOffChn = vttmpSnpIf.last().ucChn;
        vFaceAttendanceInfo[i].clOnDT = vttmpSnpIf.first().clOnDT;
        vFaceAttendanceInfo[i].clOffDT = vttmpSnpIf.last().clOffDT;

        SGDateTime cltmpOnDtDT(cltmpD, clOnDtT);          
        SGDateTime cltmpOffDtDT(cltmpD, clOffDtT);        
        SGDateTime cltmpFstDT(vttmpSnpIf.first().clOnDT); 
        SGDateTime cltmpLstDT(vttmpSnpIf.last().clOffDT); 

        bool btmpNormal = !btmpWkD || (cltmpFstDT <= cltmpOnDtDT && cltmpLstDT >= cltmpOffDtDT);
        bool btmpLate = btmpWkD && cltmpFstDT > cltmpOnDtDT && cltmpFstDT < cltmpOffDtDT;
        bool btmpEarly = btmpWkD && cltmpLstDT < cltmpOffDtDT && cltmpLstDT > cltmpOnDtDT;

        if (btmpNormal)
        {
            vFaceAttendanceInfo[i].eState = NORMAL;
        }
        else if (btmpLate && btmpEarly)
        {
            vFaceAttendanceInfo[i].eState = LATE_LEAVE_EARLY;
        }
        else if (btmpLate)
        {
            vFaceAttendanceInfo[i].eState = LATE;
        }
        else if (btmpEarly)
        {
            vFaceAttendanceInfo[i].eState = LEAVE_EARLY;
        }
        else
        {
            vFaceAttendanceInfo[i].eState = ABSENCE;
        }
    }

    return vFaceAttendanceInfo;
}

unsigned int CFaceAttendanceManager::rsDToKey(const SGDate &clD)
{
    int itmpY, itmpM, itmpD;
    clD.getDate(&itmpY, &itmpM, &itmpD);
    return (itmpY << 9) | (itmpM << 5) | itmpD;
}

void CFaceAttendanceManager::creatDir()
{
    if (access(m_FilePath.c_str(), 0))
    {
        RS_S8 cmd[64] = {0};
        rs_sprintf_s(cmd, sizeof(cmd), "cd %s && mkdir AiAttendance", EXTEND_MOUNT_DIR);
        Cmder::system(cmd);
    }
}
#endif
