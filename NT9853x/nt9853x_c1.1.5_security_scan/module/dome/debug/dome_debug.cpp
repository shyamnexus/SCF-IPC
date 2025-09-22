#include "dome_debug.h"
#include "dome_manage.h"
#include "dome_ptzctrl.h"
#include "dome_globaldata.h"
#include <sys/types.h>
#include <sys/stat.h>

int g_s32debugLeve = DEFLUATE_DBG_LEVE;

bool domeglobal::gFuncleveldebugprintf(const int leve)
{
    return g_s32debugLeve >= leve ? true:false;
}

const char* domeglobal::gFuncdebugfgprintf(const int leve)
{
    if(leve == DBG_LEVE_ERR)
    {
        return DBG_DOME_FG_ERR;
    }
    else if(leve == DBG_LEVE_WRN)
    {
        return DBG_DOME_FG_WRN;
    }
    else if(leve == DBG_LEVE_INFO)
    {
        return DBG_DOME_FG_INFO;
    }
    else if(leve == DBG_LEVE_MSG)
    {
        return DBG_DOME_FG_MSG;
    }

    return DBG_DOME_FG;
}

const char* const debugTest::operactrlcmd2str(const DOME_OPERA_CTRL_CMD_E& cmd)
{
    if(m_funcGetDomeDebugInfoMap && cmd != DOME_OPERA_PTZCTR_MAX)
    {
        auto map = m_funcGetDomeDebugInfoMap();
        if(0 != map.count(cmd))
        {
            return map[cmd];
        }
    }
    return u8"this dome opt is: no know";
}

void debugTest::start(const std::function<const unordered_map<const DOME_OPERA_CTRL_CMD_E, const char* const, std::hash<int>>&(void)>& func)
{
    if(func)
    {
        m_funcGetDomeDebugInfoMap = func;
    }

    if (!m_Thread)
    {
        int ret = ::mkfifo(DOME_DEBUG_CMD_PATH, 0666);
        if(ret != 0)
        {
            DOMEDEBUG(DBG_LEVE_ERR, "mkfifo debug cmdline Error %s !!", strerror(errno));
            return ;
        }
        m_brun = true;
        m_Thread = std::make_shared<std::thread>(debugTestProcessThread, this);
    }
}

void debugTest::stop()
{
    if(m_Thread)
    {
        m_brun = false;
        m_Thread->join();
        m_Thread.reset();
        if(m_fd > 0)
        {
            close(m_fd);
            m_fd = 0;
        }
        ::unlink(DOME_DEBUG_CMD_PATH);
    }
    return;
}


void debugTest::debugTestProcessThread(void *para)
{
    prctl(PR_SET_NAME, (unsigned long)"dome_debugTestProcessThread", 0,0,0);
    debugTest* pdebugTestThread = static_cast<debugTest*>(para);
    pdebugTestThread->debugTestProcessTask();
}

void debugTest::debugTestProcessTask()
{
    ::fd_set fs;
    while(m_brun)
    {
        //::truncate(DOME_DEBUG_CMD_PATH, 0);
        m_vecCmdLine.clear();
        m_verCmddata.clear();
        if(m_fd == 0)
        {
            m_fd = ::open(DOME_DEBUG_CMD_PATH, O_RDONLY);
            if(m_fd < 0)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "open debug cmdline Error %s !!", strerror(errno));
                return ;
            }
        }
        FD_ZERO(&fs);
        FD_SET(m_fd, &fs);
        int s32SelectRet = ::select(m_fd + 1, &fs, 0, 0, NULL);
        if (s32SelectRet > 0)
        {
            if (FD_ISSET(m_fd, &fs))
            {
                int recvlen = 0;
                char tbuf = 0;
                m_vecCmdLine.push_back(string());
                do
                {
                    recvlen = ::read(m_fd, &tbuf, 1);
                    if (1 == recvlen)
                    {
                        if(tbuf != ' ')
                        {
                            if(tbuf != '\n')
                            {
                                m_vecCmdLine.back().push_back(tbuf);
                            }
                            else
                            {
                                break;
                            }
                        }
                        else
                        {
                            m_vecCmdLine.push_back(string());
                        }
                    }
                } while (recvlen == 1);
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "Select Error:%s!", strerror(errno));
                continue;
            }
        }
        else
        {
            DOMEDEBUG(DBG_LEVE_ERR, "Select Error:%s!", strerror(errno));
            continue;
        }

        if(m_fd > 0)
        {
            ::close(m_fd);
            m_fd = 0;
        }

        bool bargfail = false;
        for (size_t i = 1; i < m_vecCmdLine.size(); i++)
        {
            int num = atoi(m_vecCmdLine[i].c_str());
            if(errno == 0)
            {
                m_verCmddata.push_back(num);
            }
            else
            {
                bargfail = true;
            }
        }

        if(bargfail)
        {
            m_vecCmdLine.clear();
            m_verCmddata.clear();
            continue;
        }

        userdebugCmdHandle();
    }
}

void debugTest::userdebugCmdHandle()
{
    auto ptr = datactrl::Instance()->GetDomeDebugCmdMap().find(m_vecCmdLine[0]);
    if(ptr != datactrl::Instance()->GetDomeDebugCmdMap().end())
    {
        switch (ptr->second)
        {
        case DOME_DEBUG_TEST_CMD_GET_DEBUG_LEVE:
        {
            DOMEDEBUG(DBG_LEVE_ALWAYS, "g_s32debugLeve=%d", g_s32debugLeve);
        }
            break;
        case DOME_DEBUG_TEST_CMD_SET_DEBUG_LEVE:
        {
            g_s32debugLeve = m_verCmddata[0];
            DOMEDEBUG(DBG_LEVE_ALWAYS, "g_s32debugLeve=%d", g_s32debugLeve);
        }
            break;
        case DOME_DEBUG_TEST_CMD_GET_MCU_TYPE:
        {
            DOMEDEBUG(DBG_LEVE_ALWAYS, "Firmware version m_eMcuType=%d", domemanage::Instance()->getMcuType());
        }
            break;
        case DOME_DEBUG_TEST_CMD_GET_MCU_VESION:
        {
            DOMEDEBUG(DBG_LEVE_ALWAYS, "Firmware version information, mcuVersion=%s, date=%s", domemanage::Instance()->getMcuVer().c_str(), domemanage::Instance()->getMcuDate().c_str());
        }
            break;
        case DOME_DEBUG_TEST_CMD_GET_BELT_TIMES:
        {
            
            unsigned int panBeltTimes = 0;
            unsigned int tiltBeltTimes = 0;
            domemanage::Instance()->GetBeltTimes(panBeltTimes, tiltBeltTimes);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "panBeltTimes=%u tiltBeltTimes=%u", panBeltTimes, tiltBeltTimes);

        }
            break;
        case DOME_DEBUG_TEST_CMD_GET_DOMEMANAGE_VESION:
        {
            DOMEDEBUG(DBG_LEVE_ALWAYS, "DOME_VESION_NO=%s", DOME_VESION_NO);
        }
            break;
        case DOME_DEBUG_TEST_CMD_SET_BELT_TIMES:
        {
            
            IpcSysJsonPara::PTZ_INFO_S pPtzParam = {0};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
            pPtzParam.panBeltTimes = m_verCmddata[0];
            pPtzParam.tiltBeltTimes = m_verCmddata[1];
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "panBeltTimes=%d tiltBeltTimes=%u", pPtzParam.panBeltTimes, pPtzParam.tiltBeltTimes);
        }
            break;
        case DOME_DEBUG_TEST_CMD_GET_BELT_TIMES_MAX:
        {
            
            unsigned int panBeltTimesMax = 0;
            unsigned int tiltBeltTimesMax = 0;
            domemanage::Instance()->GetBeltTimesMax(panBeltTimesMax, tiltBeltTimesMax);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "panBeltTimesMax=%u tiltBeltTimesMax=%u", panBeltTimesMax, tiltBeltTimesMax);
        }
            break;
        case DOME_DEBUG_TEST_CMD_SET_BELT_TIMES_MAX:
        {
            domemanage::Instance()->SetBeltTimes(m_verCmddata[0], m_verCmddata[1]);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "setBeltTimes:%d,%d", m_verCmddata[0], m_verCmddata[1]);
        }
            break;
        case DOME_DEBUG_TEST_CMD_TOUR_TEST:
        {
            
            if(m_verCmddata[0] > 0)
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_DELETE, 1);			
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_ADD_PRESET, 1, 1);		
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_ADD_PRESET, 1, 2);		
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 1, m_verCmddata[0]);	
            }
            else
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);						
            }
        }
            break;
        case DOME_DEBUG_TEST_CMD_POSRAD_TEST:
        {
            DomePosRadInfo_T posinfo = {};
            domemanage::Instance()->ptz_GetPosRadInfo(posinfo);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "posRadh:%f posRadv:%f",posinfo.posRadh, posinfo.posRadv);
            break;
        }
        case DOME_DEBUG_TEST_CMD_GET_POINT_TIMES_INFO:
        {
            //const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
            const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
			GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
            float PointTimesNimUsePercent = max(min(static_cast<double>(pstDomeParam->stDomePointParam.u32PointTimesNum) / static_cast<double>(DF_DOME_POINT_TIMES_NUM_MAX)*100.0, 100.0), 0.0);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "currentPointTimesNum=%d",pstDomeParam->stDomePointParam.u32PointTimesNum);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "PointTimesNumMax=%d", DF_DOME_POINT_TIMES_NUM_MAX);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "PointTimesNimUsePercent=%.2f", PointTimesNimUsePercent);
            break;
        }
        case DOME_DEBUG_TEST_CMD_SET_POINT_TIMES_NUM:
        {
            IpcSysJsonPara::DomeParam_t stDomeParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
            stDomeParam.stDomePointParam.u32PointTimesNum = m_verCmddata[0];
            float PointTimesNimUsePercent = max(min(static_cast<double>(stDomeParam.stDomePointParam.u32PointTimesNum) / static_cast<double>(DF_DOME_POINT_TIMES_NUM_MAX)*100.0, 100.0), 0.0);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "currentPointTimesNum=%d",stDomeParam.stDomePointParam.u32PointTimesNum);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "PointTimesNumMax=%d", DF_DOME_POINT_TIMES_NUM_MAX);
            DOMEDEBUG(DBG_LEVE_ALWAYS, "PointTimesNimUsePercent=%.2f", PointTimesNimUsePercent);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
            break;
        }
        case DOME_DEBUG_TEST_CMD_SET_HEARTBEAT_STOP:
        {
            m_mucHeartbeatStop = m_verCmddata[0];
            DOMEDEBUG(DBG_LEVE_ALWAYS, "m_mucHeartbeatStop=%d",m_mucHeartbeatStop);
            break;
        }
        case DOME_DEBUG_TEST_CMD_HELP:
        {
            DOMEDEBUG(DBG_LEVE_ALWAYS, "\n\
                                        *******************\n\
                                        *\tget_debug_leve\n\
                                        *\tset_debug_leve\n\
                                        *******************\n\
                                        *\tget_mcu_type\n\
                                        *\tget_mcu_vesion\n\
                                        *\tget_domemanage_vesion\n\
                                        *******************\n\
                                        *\tget_belt_times\n\
                                        *\tset_belt_times\n\
                                        *\tget_belt_times_max\n\
                                        *\tset_belt_times_max\n\
                                        *******************\n\
                                        *\ttour_test\n\
                                        *\trad_test\n\
                                        *\tget_point_times_num\n\
                                        *\tset_point_times_num\n\
                                        *******************\n");
            break;
        }
        default:
        {
            DOMEDEBUG(DBG_LEVE_ERR, "err cmd");
        }
            break;
        }
    }
}


const bool& debugTest::getDebugHeartbeatStop()const
{
    return m_mucHeartbeatStop;
}