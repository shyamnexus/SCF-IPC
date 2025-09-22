#ifdef __RS_DOME__

#include "mainthread.h"
#include "cmder.h"
#include "WatchDog.h"
#ifdef _SUPPORT_RS_FOCUS_
#include "intf_rsfocus.h"
#endif
#include "hal_interface/fan.h"
#if defined(_SUPPORT_INT_V3_)
#include "intelligent.h"
#endif
#include "json_param_manage.h"
#include "mediamanage.h"

using namespace IpcSysJsonPara;

RS_VOID MainThread::InitDomeManage()
{
    if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
    {
        DomeInitArg_T stDomeInitArg = {};
        if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusF027ZlenFg_3)
        {
            stDomeInitArg.s8MainPtype = parmfocusF027ZlenFg_3;
            stDomeInitArg.stDomeFuncSwitch.bSupportLENSAF = true;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusF028WlenFg_1)
        {
            stDomeInitArg.s8MainPtype = parmfocusF028WlenFg_1;
            stDomeInitArg.stDomeFuncSwitch.bSupportLENSAF = true;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusF162ZlenFg_2)
        {
            stDomeInitArg.s8MainPtype = parmfocusF162ZlenFg_2;
            stDomeInitArg.stDomeFuncSwitch.bSupportLENSAF = true;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmdfYt30028FblenFg_4)
        {
            stDomeInitArg.s8MainPtype = parmdfYt30028FblenFg_4;
            stDomeInitArg.stDomeFuncSwitch.bSupportLENSDF = true;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmdfYt30033FblenFg_5)
        {
            stDomeInitArg.s8MainPtype = parmdfYt30033FblenFg_5;
            stDomeInitArg.stDomeFuncSwitch.bSupportLENSDF = true;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusGdT5097NlenFg_6)
        {
            stDomeInitArg.s8MainPtype = parmfocusGdT5097NlenFg_6;
            stDomeInitArg.stDomeFuncSwitch.bSupportLENSAF = true;
            // stDomeInitArg.stDomeFuncSwitch.bSupportLENSDF = true;
        }
        else if (pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmfocusF143TlenFg_8)
        {
            stDomeInitArg.s8MainPtype = parmfocusF143TlenFg_8;
            stDomeInitArg.stDomeFuncSwitch.bSupportLENSAF = true;
            // stDomeInitArg.stDomeFuncSwitch.bSupportLENSDF = true;
        }
        else
        {
            DEBUG("invalid Lens type");
        }
        stDomeInitArg.s8SubPtype = pIpcJParmManage().getFuncSwitch()->S32rsDomeDimensionsSize;
        stDomeInitArg.s32Sensortype = ProductType::Instance()->GetProductTypeInfo()->sensorType[0];
        stDomeInitArg.stDomeFuncSwitch.bIsNeedFlip = pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_FALSE ? false : true;
 
#ifdef _SDK_NT98525_
        if (stDomeInitArg.stDomeFuncSwitch.bSupportLENSDF)
        {
            stDomeInitArg.s32Pan4Ptype = MS41908_DEVICE_ANTIRIOT;
        }
        else
        {
            stDomeInitArg.s32Pan4Ptype = MS41908_DEVICE_ILLEGAL;
        }
#elif _SDK_NT98528_
        stDomeInitArg.s32Pan4Ptype = MS41908_DEVICE_ALERT;
#elif _SDK_NT98529_
        stDomeInitArg.s32Pan4Ptype = MS41908_DEVICE_ANTIRIOT;
#else
        stDomeInitArg.s32Pan4Ptype = MS41908_DEVICE_ILLEGAL;
#endif
        stDomeInitArg.stDomeFuncSwitch.bSupportPIRIS = pIpcJParmManage().getFuncSwitch()->SupportPIRIS;
        if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
        {
            stDomeInitArg.stDomeFuncSwitch.bSupportNOMCU = true;
        }
        else
        {
            stDomeInitArg.stDomeFuncSwitch.bSupportMCU = true;
            stDomeInitArg.stDomeFuncSwitch.bSupportMCUPHOTO = true;
        }
        stDomeInitArg.stDomeFuncSwitch.bSupportMCUIRLED = pIpcJParmManage().getFuncSwitch()->IsMcuIRlight ? true : false;
        stDomeInitArg.stDomeFuncSwitch.bSupportFAN = pIpcJParmManage().getFuncSwitch()->SupportDefogFan;
#if defined(_SUPPORT_INT_V3_)
        if (pIpcJParmManage().getFuncSwitch()->SupportTracking)
        {
            stDomeInitArg.stDomeFuncSwitch.bSupportPTZTRACKING = true;
            stDomeInitArg.funcCtrCTargetTrack = std::bind(&MainThread::ctrCTargetTrack, this, std::placeholders::_1);
        }
        if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
        {
            
            stDomeInitArg.stDomeFuncSwitch.bIsNeed3DINTELLIGENT = true;
        }
#endif
        stDomeInitArg.funcUPShellCodeToCmdLine = std::bind(&MainThread::System, this, std::placeholders::_1);
        stDomeInitArg.funcGetWatchModeStatus = std::bind(&MainThread::GetWatchModeStatus, this, std::placeholders::_1);
        // stDomeInitArg.funcGetIspIso = std::bind(&Intf_Isp::GetIspIso, Intf_Isp::Instance());
        stDomeInitArg.funcSetOsdStatus = std::bind(&MainThread::ctrOsdStatus, this, std::placeholders::_1, std::placeholders::_2);
        stDomeInitArg.funcUPSavedataCoverParm = std::bind(&MainThread::SaveCoverCfgFromdome, this);
        stDomeInitArg.funcUPdataCoverCfgFromdome = std::bind(&MainThread::TakeCoverCfgFromdome, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        stDomeInitArg.funcSetDfFocusParam = std::bind(&MainThread::SetFocusParam, this, 0, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        stDomeInitArg.funcFeedWatchDog = std::bind(&WatchDog::feed, WatchDog::Instance());
        stDomeInitArg.funcUPdataIntelligentZonedome = std::bind(&MainThread::TakeIntelligentZoneCfgFromdome, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4);
        stDomeInitArg.funcUPMcuExportParamToWeb = std::bind(&IpcJParmManage::McuExportParamData, &pIpcJParmManage(), std::placeholders::_1);

        CIntfDomeManage::Instance()->InitDome(stDomeInitArg);
        if (stDomeInitArg.stDomeFuncSwitch.bSupportPTZTRACKING)
        {
#if defined(_SUPPORT_INT_V3_)
            InitTrackTarget();
#endif
        }
    }
}

RS_VOID IpcJParmManage::McuExportParamData(const char *data)
{
    if (!data)
    {
        return;
    }

    static RS_ULONG uLMcudataSize = 0;
    static RS_ULONG uLCurReceiveDataSize = 0;
    static unsigned char u8ResponseNum = 0; 
    static RS_ULONG u8ValidDataPacketNum = 0;
    unsigned char u8ValidDataPacketSzie = 27; 

    RS_ULONG uLMcuPmComptSize = 0;
    char checkSum = 0;

    if (u8ResponseNum == 0 || uLMcudataSize == 0)
    {
        
        for (int i = 0; i < 30; i++)
        {
            checkSum += data[i];
        }
    }
    // checkSum = data[2] + data[3] + data[4];
    if (checkSum == data[30] && (u8ResponseNum == 0 || uLMcudataSize == 0))
    {
        MCU_PARA_DATA_HEAD mcuParaDataHead;
        rs_memset_s(&mcuParaDataHead, sizeof(MCU_PARA_DATA_HEAD), 0, sizeof(MCU_PARA_DATA_HEAD));

        
        uLMcudataSize = data[2] & 0xff;
        uLMcudataSize |= (data[3] & 0xff) << 8;
        u8ResponseNum = data[4] & 0xff;

        DEBUG("\033[1;31;40m<%s>(%d)[ljr]uLMcudataSize=%ld, u8ResponseNum=%d\033[0m\n", __func__, __LINE__, uLMcudataSize, u8ResponseNum);
        if (uLMcudataSize == 0 || u8ResponseNum == 0)
        {
            return;
        }
        uLMcudataSize += sizeof(MCU_PARA_DATA_HEAD);
        uLMcuPmComptSize = ALIGN_UP(uLMcudataSize, 64);
        m_vcMcuparam.resize(uLMcuPmComptSize);
        rs_memset_s(m_vcMcuparam.data(), m_vcMcuparam.size(), 0, m_vcMcuparam.size());

        mcuParaDataHead.lenth = uLMcudataSize;
        rs_memcpy_s(mcuParaDataHead.Mcu_Type, sizeof(mcuParaDataHead.Mcu_Type), &data[5], 16);
        rs_memcpy_s(mcuParaDataHead.Mcu_Version, sizeof(mcuParaDataHead.Mcu_Version), &data[21], 4);
        mcuParaDataHead.SarPresetCount = data[25] & 0xff;
        mcuParaDataHead.SarInterPresetCount = data[26] & 0xff;

        DEBUG("\033[1;31;40m<%s>(%d)[ljr]Mcu_Type=%s\033[0m\n", __func__, __LINE__, mcuParaDataHead.Mcu_Type);
        DEBUG("\033[1;31;40m<%s>(%d)[ljr]mcuParaDataHead.Mcu_Version[0] [1] [2] [3]:%d.%d.%d.%d\033[0m\n", __func__, __LINE__, mcuParaDataHead.Mcu_Version[0], mcuParaDataHead.Mcu_Version[1], mcuParaDataHead.Mcu_Version[2], mcuParaDataHead.Mcu_Version[3]);
        DEBUG("\033[1;31;40m<%s>(%d)[ljr]SarPresetCount:%d  mcuParaDataHead.SarInterPresetCount:%d\033[0m\n", __func__, __LINE__, mcuParaDataHead.SarPresetCount, mcuParaDataHead.SarInterPresetCount);
        rs_memcpy_s(m_vcMcuparam.data(), sizeof(MCU_PARA_DATA_HEAD), &mcuParaDataHead, sizeof(MCU_PARA_DATA_HEAD));

        u8ValidDataPacketNum = 0;
        uLCurReceiveDataSize = sizeof(MCU_PARA_DATA_HEAD);

        DomeRsHttpApiInfo_T ptzCrl = {0};
        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PARAMETER_EXPORT, &ptzCrl);

        return;
    }

    if (uLMcudataSize == 0 || u8ResponseNum == 0)
    {
        DEBUG("\033[1;31;40m<%s>(%d)[ljr] data  error uLMcudataSize=%ld, u8ResponseNum=%d\033[0m\n", __func__, __LINE__, uLMcudataSize, u8ResponseNum);
        return;
    }

    
    RS_ULONG uLMcuResponsePacket = data[2] & 0xff;
    uLMcuResponsePacket |= (data[3] & 0xff) << 8;

    if ((uLMcuResponsePacket == 0) && (u8ValidDataPacketNum == 0))
    {
        
        DEBUG("\033[1;31;40m<%s>(%d)[ljr]  u8ValidDataPacketNum:%d \033[0m\n", __func__, __LINE__, u8ValidDataPacketNum);
    }
    else if (uLMcuResponsePacket == (u8ValidDataPacketNum + 1))
    {
        u8ValidDataPacketNum += 1;
        // DEBUG("\033[1;31;40m<%s>(%d)[ljr]  u8ValidDataPacketNum:%d \033[0m\n", __func__, __LINE__, u8ValidDataPacketNum);
    }
    else
    {
        
        DEBUG("\033[1;31;40m<%s>(%d)[ljr] data  error uLMcuResponsePacket=%ld, u8ValidDataPacketNum=%d\033[0m\n", __func__, __LINE__, uLMcuResponsePacket, u8ValidDataPacketNum);
        
        m_bMcuPmState = false;
        u8ResponseNum = 0;
        uLMcudataSize = 0;
        uLCurReceiveDataSize = 0;
        m_uLMcudataSize = 0;
        return;
    }

    if ((uLCurReceiveDataSize + u8ValidDataPacketSzie) < uLMcudataSize)
    {
        
        rs_memcpy_s(m_vcMcuparam.data() + uLCurReceiveDataSize, u8ValidDataPacketSzie, data + 4, u8ValidDataPacketSzie);
        uLCurReceiveDataSize += u8ValidDataPacketSzie;

        
        m_uLMcudataSize = uLCurReceiveDataSize;
    }
    else
    {
        
        u8ValidDataPacketSzie = uLMcudataSize - uLCurReceiveDataSize;
        if (u8ValidDataPacketSzie >= 0)
        {
            rs_memcpy_s(m_vcMcuparam.data() + uLCurReceiveDataSize, u8ValidDataPacketSzie, data + 4, u8ValidDataPacketSzie);
            DEBUG("\033[1;31;40m<%s>(%d)[ljr]end packet u8ValidDataPacketSzie=%d \033[0m\n", __func__, __LINE__, u8ValidDataPacketSzie);
        }

        
        m_uLMcudataSize = uLMcudataSize; 
        m_bMcuPmState = true;

        u8ResponseNum = 0;
        uLMcudataSize = 0;
        uLCurReceiveDataSize = 0;
        return;
    }
     for (int i = 1; i < u8ResponseNum; i++)
    {
        
        if ((u8ValidDataPacketNum + 1) == (30 * i))
        {
            DEBUG("\033[1;31;40m<%s>(%d)[ljr]  packet:%d \033[0m\n", __func__, __LINE__, i);
            DomeRsHttpApiInfo_T ptzCrl = {0};
            CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PARAMETER_EXPORT, &ptzCrl);
        }
    }
}

RS_VOID MainThread::System(const char *code)
{
    if (!code)
    {
        return;
    }
    Cmder::system(code);
}

RS_VOID MainThread::ctrOsdStatus(int status, char *displaynum)
{
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC379G__)
    if (0 == status) // mediaStartZoomOsdFg_0
    {
    }
    else if (1 == status) // mediaUpTextZoomOsdFg_1
    {
        if (displaynum != nullptr)
        {
        }
    }
    else if (2 == status) // mediaStopZoomOsdFg_2
    {
    }
#endif
}

#if defined(_SUPPORT_INT_V3_)
RS_VOID MainThread::InitTrackTarget()
{
    CTargetTrack::Instance()->startTargetTrackThread();
    CTargetTrack::Instance()->Target_Track_SetCallFunc(std::bind(&MainThread::getTrackTargetObjImp, this, std::placeholders::_1, std::placeholders::_2));
    CIntfDomeManage::Instance()->InitDomeTracking();
}

RS_VOID MainThread::deInitTrackTarget()
{
    CTargetTrack::Instance()->stopTargetTrackThread();
}
RS_VOID MainThread::getTrackTargetObjImp(int flag, INT_OBJ result_obj)
{
    CTRC_INT_TARGET_T tmpobj;
    tmpobj.flag = flag;
    tmpobj.fLeft = result_obj.Left;
    tmpobj.fTop = result_obj.Top;
    tmpobj.fRight = result_obj.Right;
    tmpobj.fBottom = result_obj.Bottom;
    tmpobj.s32Id = result_obj.Id;
    // DEBUG("\033[1;31;40m<%s>(%d)[lwk][-(%f,%f,%f,%f)------]\033[0m\n", __func__, __LINE__,result_obj.Left,result_obj.Top,result_obj.Right,result_obj.Bottom);
    int u32PdLinkTrackScheduleValue = 0;
    
    u32PdLinkTrackScheduleValue = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_TRACK_PD, 0);
    if (u32PdLinkTrackScheduleValue == 1)
    {
        CIntfDomeManage::Instance()->CallFuncCatchAutoTrackObj(tmpobj);
    }
}

RS_VOID MainThread::ctrCTargetTrack(const CTRC_TARGET_TRACK_T &stCtrcTargetTrack)
{
    if (CTargetTrack::Instance()->getTargetTrackThreadRunFg())
    {
        if (stCtrcTargetTrack.isdeinitThread)
        {
            CTargetTrack::Instance()->stopTargetTrackThread();
            return;
        }

        if (!stCtrcTargetTrack.isRunTrack)
        {
            CTargetTrack::Instance()->stop_Target_Track();
            return;
        }

        INT_OBJ tmpobj;
        tmpobj.Left = stCtrcTargetTrack.stTarget.fLeft;
        tmpobj.Top = stCtrcTargetTrack.stTarget.fTop;
        tmpobj.Right = stCtrcTargetTrack.stTarget.fRight;
        tmpobj.Bottom = stCtrcTargetTrack.stTarget.fBottom;
        tmpobj.Id = stCtrcTargetTrack.stTarget.s32Id;

        if (stCtrcTargetTrack.s32SmartType == 0)
        {
            CTargetTrack::Instance()->Target_Track_SetPara(stCtrcTargetTrack.s32SetTrackMode, static_cast<INT_CONTROL_TYPE_E>(E_INT_CONTROL_DLPD), tmpobj);
        }
        else if (stCtrcTargetTrack.s32SmartType == 1)
        {
            CTargetTrack::Instance()->Target_Track_SetPara(stCtrcTargetTrack.s32SetTrackMode, static_cast<INT_CONTROL_TYPE_E>(E_INT_CONTROL_PID), tmpobj);
        }
        else if (stCtrcTargetTrack.s32SmartType == 2)
        {
            CTargetTrack::Instance()->Target_Track_SetPara(stCtrcTargetTrack.s32SetTrackMode, static_cast<INT_CONTROL_TYPE_E>(E_INT_CONTROL_LCD), tmpobj);
        }
        else
        {
            return;
        }
    }
    return;
}
#endif

RS_VOID MainThread::TakeCoverCfgFromdome(const bool &enable, const int &covernum, const DomeRect_T &tstRotCoverRECT)
{
#if !defined(__PLATFORM_AX620__)
    IpcSysJsonPara::CoverParam_t stParam = MediaManage::Instance()->GetCoverParam(0, covernum);

    stParam.CoverSwitch = enable;

    if (enable)
    {
        stParam.Rect.X = abs(tstRotCoverRECT.left);
        stParam.Rect.Y = abs(tstRotCoverRECT.top);
        stParam.Rect.Width = abs(tstRotCoverRECT.right - tstRotCoverRECT.left);
        stParam.Rect.Height = abs(tstRotCoverRECT.bottom - tstRotCoverRECT.top);
    }
    else
    {
        stParam.Rect.X = 0;
        stParam.Rect.Y = 0;
        stParam.Rect.Width = 4;
        stParam.Rect.Height = 4;
    }

    MediaManage::Instance()->SetCoverParam(0, covernum, stParam);
#endif
}

RS_VOID MainThread::TakeIntelligentZoneCfgFromdome(const bool &isValid, const int &zoneNum, const Point_t *pPointZone, const int &curIntProcZone)
{
#if 0//def _SUPPORT_INT_V3_
    const IntelligentRulesInfo_S *pstIntelligentRulesInfo = CIntelligent::Instance()->GettRulesInfo();
    const IpcSysJsonPara::PDFDCCParam_t *pstPdParam = NULL;
    GetStructPtrM(pstPdParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

    if (pstIntelligentRulesInfo == NULL)
    {
        // DEBUG("\033[1;31;40m<%s>(%d)[ljr]pstIntelligentRulesInfo is NULL, \033[0m\n", __func__, __LINE__);
        return;
    }

    switch (curIntProcZone)
    {
    case E_INT_CONTROL_DLFD:
    {
        /* fd */
        seint::FdRulesInfo stFdRulesInfo;
        rs_memcpy_s(&stFdRulesInfo, sizeof(seint::FdRulesInfo), &pstIntelligentRulesInfo->stFdRulesInfo, sizeof(seint::FdRulesInfo));
        rs_memset_s(&stFdRulesInfo.rules, sizeof(stFdRulesInfo.rules), 0, sizeof(stFdRulesInfo.rules));
        rs_memset_s(&stFdRulesInfo.objTypes, sizeof(stFdRulesInfo.objTypes), 0, sizeof(stFdRulesInfo.objTypes));

        if (pstIntelligentRulesInfo->stFdRulesInfo.rules[0].type == 1)
        {
            
            seint::RuleInfo stRuleInfo{};
            stRuleInfo.enable = pstIntelligentRulesInfo->stFdRulesInfo.rules[0].enable;
            stRuleInfo.type = pstIntelligentRulesInfo->stFdRulesInfo.rules[0].type;
            stRuleInfo.direct = pstIntelligentRulesInfo->stFdRulesInfo.rules[0].direct;

            seint::Pointf stPos1{(float)pPointZone[0].x / 704, (float)pPointZone[0].y / 576};
            stRuleInfo.points.push_back(stPos1);
            seint::Pointf stPos2{(float)pPointZone[1].x / 704, (float)pPointZone[1].y / 576};
            stRuleInfo.points.push_back(stPos2);
            stFdRulesInfo.rules.push_back(stRuleInfo);
        }
        else
        {
            for (int i = 0; i < 4; i++)
            {
                seint::RuleInfo stRuleInfo{};
                stRuleInfo.enable = pstIntelligentRulesInfo->stFdRulesInfo.rules[i].enable;
                stRuleInfo.type = pstIntelligentRulesInfo->stFdRulesInfo.rules[i].type;
                stRuleInfo.direct = pstIntelligentRulesInfo->stFdRulesInfo.rules[i].direct;

                for (int j = 0; j < 8; j++)
                {
                    seint::Pointf pos0{(float)pPointZone[i * 8 + j].x / 704, (float)pPointZone[i * 8 + j].y / 576};
                    stRuleInfo.points.push_back(pos0);
                    // printf("\033[1;31;47m [%s]<%d> RuleLine: (%d, %d)  \033[0m\n",__FUNCTION__,__LINE__,pPointZone[i*8 + j].x, pPointZone[i*8 + j].y);
                }
                stFdRulesInfo.rules.push_back(stRuleInfo);
            }
        }
        seint::setFacePara(intfbuf::to_in(std::move(stFdRulesInfo)));
    }
    break;
    case E_INT_CONTROL_DLPD:
    {
        seint::TdRulesInfo stTdRulesInfo{};
        // printf("\033[1;31;47m [%s]<%d> stTdRulesInfo.enable:%d,regsuccess ok!  \033[0m\n",__FUNCTION__,__LINE__,pstIntelligentRulesInfo->stTdRulesInfo.enable);
        rs_memcpy_s(&stTdRulesInfo, sizeof(seint::TdRulesInfo), &pstIntelligentRulesInfo->stTdRulesInfo, sizeof(seint::TdRulesInfo));

        for (int i = 0; i < 4; i++)
        {
            seint::RuleInfo stRuleInfo{};
            stRuleInfo.enable = pstIntelligentRulesInfo->stTdRulesInfo.rules[i].enable;
            stRuleInfo.type = pstIntelligentRulesInfo->stTdRulesInfo.rules[i].type;
            rs_memset_s(&stRuleInfo.objTypes, sizeof(stRuleInfo.objTypes),  0, sizeof(stRuleInfo.objTypes)); 
            if (CHK_BIT(&pstPdParam[0].pdfd.DetectType, 0))
            {
                stTdRulesInfo.objTypes.push_back("person");
            }
            if (CHK_BIT(&pstPdParam[0].pdfd.DetectType, 1))
            {
                stTdRulesInfo.objTypes.push_back("motor_vehicle");
            }
            if (CHK_BIT(&pstPdParam[0].pdfd.DetectType, 2))
            {
                stTdRulesInfo.objTypes.push_back("non_motor_vehicle");
            }

            for (int j = 0; j < 8; j++)
            {
                seint::Pointf pos0{(float)pPointZone[i * 8 + j].x / 704, (float)pPointZone[i * 8 + j].y / 576};
                stRuleInfo.points.push_back(pos0);
            }
            stTdRulesInfo.rules.push_back(stRuleInfo);
        }

        seint::setObjectPara(intfbuf::to_in(std::move(stTdRulesInfo)));
    }
    break;
    default:
        // DEBUG("\033[1;31;40m<%s>(%d)[ljr]curIntProcZone=%d\033[0m\n", __func__, __LINE__, curIntProcZone);
        break;
    }
#endif
}

RS_VOID MainThread::SaveCoverCfgFromdome()
{
#if !defined(__PLATFORM_AX620__)
    IpcSysJsonPara::CoverParam_t coverParam[MAX_CHN_NUM][MAX_COVER_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, coverParam);

    for (int i = 0; i < MAX_COVER_NUM; ++i)
    {
        IpcSysJsonPara::CoverParam_t stCoverParam = MediaManage::Instance()->GetCoverParam(0, i);

        coverParam[0][i].CurrentRect.X = stCoverParam.Rect.X;
        coverParam[0][i].CurrentRect.Width = stCoverParam.Rect.Width;
        coverParam[0][i].CurrentRect.Y = stCoverParam.Rect.Y;
        coverParam[0][i].CurrentRect.Height = stCoverParam.Rect.Height;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, coverParam, false);
#endif
}

RS_VOID MainThread::GetWatchModeStatus(DomeWatchModeStatus_T &srcDomeWatchModeStatus)
{
    // const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
    const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = NULL;
    GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
    if (pHkPtzParam->currentCruiseMode != PTZ_MODE_WATCH_CRUISE)
    {
        srcDomeWatchModeStatus.restLastWatchCuris = true;
    }
    else
    {
        const char *trace_no[4] = {"trace_1", "trace_2", "trace_3", "trace_4"};
        // const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
        const IpcSysJsonPara::DomeParam_t *pstDomeParam = NULL;
        GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);

        srcDomeWatchModeStatus.u8WatchModetime = pstDomeParam->stDomeWatchModeParam.u8WatchModeTime;
        srcDomeWatchModeStatus.u8WatchModeMode = pstDomeParam->stDomeWatchModeParam.u8WatchModeMode;
        srcDomeWatchModeStatus.u32Watch_Mode_Num = pstDomeParam->stDomeWatchModeParam.u8WatchModeNum;
        srcDomeWatchModeStatus.u8Trace_Interval = pstDomeParam->stDomeTourParam.u8TraceInterval;
    }
}

RS_VOID MainThread::TakeCurrentToOriginalByRect(Rect_t &srcRect, Rect_t &dstRect)
{
    DomeRect_T srcRECT = {}, dstRECT = {};
    srcRECT.left = srcRect.X;
    srcRECT.top = srcRect.Y;
    srcRECT.right = srcRect.Width;
    srcRECT.bottom = srcRect.Height;
    CIntfDomeManage::Instance()->TakeCurrentToOriginalRect(srcRECT, dstRECT);
    dstRect.X = dstRECT.left;
    dstRect.Y = dstRECT.top;
    dstRect.Width = dstRECT.right;
    dstRect.Height = dstRECT.bottom;
}

RS_VOID MainThread::IntelligentPositionRefresh(IpcSysJsonPara::JsonParamType_E type, const RS_VOID *pIntelligentParam)
{
    DEBUG("ok");
    if (pIntelligentParam == NULL)
    {
        return;
    }
    IpcSysJsonPara::DomeParam_t stDomeParam, stDomeParamBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
    rs_memcpy_s(&stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t), &stDomeParam, sizeof(IpcSysJsonPara::DomeParam_t));
    switch (type)
    {
    case IpcSysJsonPara::TYPE_ALARM_PD:
#if defined(_SUPPORT_INT_V3_)
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstPD = (const IpcSysJsonPara::PDFDCCParam_t *)pIntelligentParam;
        DomePosRadInfo_T stPosInfo;
        CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);

        for (int i = 0; i < 4; i++)
        {
            stDomeParam.stDomeIntelligentParam.BallPosh[i] = stPosInfo.posRadh;
            stDomeParam.stDomeIntelligentParam.BallPosv[i] = stPosInfo.posRadv;
            stDomeParam.stDomeIntelligentParam.BallZoom[i] = stPosInfo.zoomValue;
            int s32Scene = pstPD[0].Scene;
            Point_t ZonePoint[8] = {0};

            if (s32Scene == 1) 
            {
                ZonePoint[0].x = pstPD[0].RuleLine[i * FD_RULE_POINTS + 0].StartX;
                ZonePoint[0].y = pstPD[0].RuleLine[i * FD_RULE_POINTS + 0].StartY;
                ZonePoint[1].x = pstPD[0].RuleLine[i * FD_RULE_POINTS + 0].EndX;
                ZonePoint[1].y = pstPD[0].RuleLine[i * FD_RULE_POINTS + 0].EndY;
                ZonePoint[2].x = pstPD[0].RuleLine[i * FD_RULE_POINTS + 1].StartX;
                ZonePoint[2].y = pstPD[0].RuleLine[i * FD_RULE_POINTS + 1].StartY;
                ZonePoint[3].x = pstPD[0].RuleLine[i * FD_RULE_POINTS + 1].EndX;
                ZonePoint[3].y = pstPD[0].RuleLine[i * FD_RULE_POINTS + 1].EndY;
                ZonePoint[4].x = pstPD[0].RuleLine[i * FD_RULE_POINTS + 2].StartX;
                ZonePoint[4].y = pstPD[0].RuleLine[i * FD_RULE_POINTS + 2].StartY;
                ZonePoint[5].x = pstPD[0].RuleLine[i * FD_RULE_POINTS + 2].EndX;
                ZonePoint[5].y = pstPD[0].RuleLine[i * FD_RULE_POINTS + 2].EndY;
                ZonePoint[6].x = pstPD[0].RuleLine[i * FD_RULE_POINTS + 3].StartX;
                ZonePoint[6].y = pstPD[0].RuleLine[i * FD_RULE_POINTS + 3].StartY;
                ZonePoint[7].x = pstPD[0].RuleLine[i * FD_RULE_POINTS + 3].EndX;
                ZonePoint[7].y = pstPD[0].RuleLine[i * FD_RULE_POINTS + 3].EndY;
            }

            for (int j = 0; j < 8; j++)
            {
                stDomeParam.stDomeIntelligentParam.RuleLine[i * 8 + j].x = ZonePoint[j].x;
                stDomeParam.stDomeIntelligentParam.RuleLine[i * 8 + j].y = ZonePoint[j].y;
                printf("\033[1;31;47m [%s]<%d> ZonePoint:(%d,%d)regsuccess ok!  \033[0m\n", __FUNCTION__, __LINE__, ZonePoint[j].x, ZonePoint[j].y);
            }
            stDomeParam.stDomeIntelligentParam.u8CurIntProcZone = E_INT_CONTROL_DLPD;

            CIntfDomeManage::Instance()->PTZ_Save3dintelligentZonePara(i, ZonePoint, E_INT_CONTROL_DLPD, 0, s32Scene);
        }
    }
#endif
    break;

    case IpcSysJsonPara::TYPE_ALARM_FD:
#if defined(_SUPPORT_INT_V3_)
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstFD = (const IpcSysJsonPara::PDFDCCParam_t *)pIntelligentParam;
        DomePosRadInfo_T stPosInfo;
        CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);

        for (int i = 0; i < 4; i++)
        {
            stDomeParam.stDomeIntelligentParam.BallPosh[i] = stPosInfo.posRadh;
            stDomeParam.stDomeIntelligentParam.BallPosv[i] = stPosInfo.posRadv;
            stDomeParam.stDomeIntelligentParam.BallZoom[i] = stPosInfo.zoomValue;
            Point_t ZonePoint[8] = {0};
            int s32RuleKind = pstFD[0].pdfd.RuleKind;
            int s32Scene = pstFD[0].Scene;

            if (s32RuleKind == 1)
            {
                ZonePoint[0].x = pstFD[0].RuleLine[0 * FD_RULE_POINTS + 16].StartX;
                ZonePoint[0].y = pstFD[0].RuleLine[0 * FD_RULE_POINTS + 16].StartY;
                ZonePoint[1].x = pstFD[0].RuleLine[0 * FD_RULE_POINTS + 16].EndX;
                ZonePoint[1].y = pstFD[0].RuleLine[0 * FD_RULE_POINTS + 16].EndY;
            }
            else if (s32Scene && s32RuleKind == 0)
            {
                ZonePoint[0].x = pstFD[0].RuleLine[i * FD_RULE_POINTS + 0].StartX;
                ZonePoint[0].y = pstFD[0].RuleLine[i * FD_RULE_POINTS + 0].StartY;
                ZonePoint[1].x = pstFD[0].RuleLine[i * FD_RULE_POINTS + 0].EndX;
                ZonePoint[1].y = pstFD[0].RuleLine[i * FD_RULE_POINTS + 0].EndY;
                ZonePoint[2].x = pstFD[0].RuleLine[i * FD_RULE_POINTS + 1].StartX;
                ZonePoint[2].y = pstFD[0].RuleLine[i * FD_RULE_POINTS + 1].StartY;
                ZonePoint[3].x = pstFD[0].RuleLine[i * FD_RULE_POINTS + 1].EndX;
                ZonePoint[3].y = pstFD[0].RuleLine[i * FD_RULE_POINTS + 1].EndY;
                ZonePoint[4].x = pstFD[0].RuleLine[i * FD_RULE_POINTS + 2].StartX;
                ZonePoint[4].y = pstFD[0].RuleLine[i * FD_RULE_POINTS + 2].StartY;
                ZonePoint[5].x = pstFD[0].RuleLine[i * FD_RULE_POINTS + 2].EndX;
                ZonePoint[5].y = pstFD[0].RuleLine[i * FD_RULE_POINTS + 2].EndY;
                ZonePoint[6].x = pstFD[0].RuleLine[i * FD_RULE_POINTS + 3].StartX;
                ZonePoint[6].y = pstFD[0].RuleLine[i * FD_RULE_POINTS + 3].StartY;
                ZonePoint[7].x = pstFD[0].RuleLine[i * FD_RULE_POINTS + 3].EndX;
                ZonePoint[7].y = pstFD[0].RuleLine[i * FD_RULE_POINTS + 3].EndY;
            }

            for (int j = 0; j < 8; j++)
            {
                stDomeParam.stDomeIntelligentParam.RuleLine[i * 8 + j].x = ZonePoint[j].x;
                stDomeParam.stDomeIntelligentParam.RuleLine[i * 8 + j].y = ZonePoint[j].y;
                printf("\033[1;31;47m [%s]<%d> ZonePoint:(%d,%d)regsuccess ok!  \033[0m\n", __FUNCTION__, __LINE__, ZonePoint[j].x, ZonePoint[j].y);
            }
            stDomeParam.stDomeIntelligentParam.u8CurIntProcZone = E_INT_CONTROL_DLFD;

            CIntfDomeManage::Instance()->PTZ_Save3dintelligentZonePara(i, ZonePoint, E_INT_CONTROL_DLFD, s32RuleKind, s32Scene);
        }
    }
#endif
    default:
        DEBUG("type:%d", type);
        break;
    }

    if (0 != memcmp(&stDomeParam, &stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
    }
}

#endif
