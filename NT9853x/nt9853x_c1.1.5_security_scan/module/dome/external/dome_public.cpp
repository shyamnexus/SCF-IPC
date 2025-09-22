#include "dome_public.h"
#include "dome_ctrl.h"

void CIntfDomeManage::MarkNotifyFuncToRsFcus(bool v)
{
    dome::domepublic::domectrlCore::Instance()->markNotifyFuncToRsFcus(v);
}

void CIntfDomeManage::InitDome(const DomeInitArg_T &stDomeInitArg)
{
    return dome::domepublic::domectrlCore::Instance()->InitDome(stDomeInitArg);
}

void CIntfDomeManage::InitDomeTracking()
{
    return dome::domepublic::domectrlCore::Instance()->InitDomeTracking();
}

void CIntfDomeManage::deInitdome()
{
    dome::domepublic::domectrlCore::Instance()->deInitdome();
}

void CIntfDomeManage::ResetDomeMcu()
{
    dome::domepublic::domectrlCore::Instance()->resetDomeMcu();
}

const std::string& CIntfDomeManage::GetDomeMcuVesion()
{
    return dome::domepublic::domectrlCore::Instance()->getDomeMcuVesion();
}

void CIntfDomeManage::TakeDomePosRadInfo(DomePosRadInfo_T &info)
{
    dome::domepublic::domectrlCore::Instance()->TakeDomePosRadInfo(info);
}

void CIntfDomeManage::TakeCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect)
{
    dome::domepublic::domectrlCore::Instance()->TakeCurrentToOriginalRect(srcRect, dstRect);
}

bool CIntfDomeManage::IsBeltTimesCanUse()
{
    return dome::domepublic::domectrlCore::Instance()->IsBeltTimesCanUse();
}

unsigned int CIntfDomeManage::TakeBeltTimesUsePercent()
{
    return dome::domepublic::domectrlCore::Instance()->TakeBeltTimesUsePercent();
}

unsigned int CIntfDomeManage::TakePointTimesNumUsePercent()
{
    return dome::domepublic::domectrlCore::Instance()->TakePointTimesNumUsePercent();
}

int CIntfDomeManage::CtrPirisThread(bool bstart)
{
    return dome::domepublic::domectrlCore::Instance()->CtrPirisThread(bstart);
}

int CIntfDomeManage::CtrPirisSize(DOME_IRIS_F_NO_E fno)
{
    return dome::domepublic::domectrlCore::Instance()->CtrPirisSize(fno);
}

int CIntfDomeManage::CtrRefreshFpcus()
{
    return dome::domepublic::domectrlCore::Instance()->CtrRefreshFpcus();
}

float CIntfDomeManage::TakeCurZoomFocalLength()
{
    return dome::domepublic::domectrlCore::Instance()->TakeCurZoomFocalLength();
}

int CIntfDomeManage::CtrIrledMode(int mode)
{
    return dome::domepublic::domectrlCore::Instance()->CtrIrledMode(mode);
}

void CIntfDomeManage::TakeIrledPhotoval(unsigned int &val)
{
    dome::domepublic::domectrlCore::Instance()->TakeIrledPhotoval(val);
}

int CIntfDomeManage::CtrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo)
{
    return dome::domepublic::domectrlCore::Instance()->CtrPtzMode(eCmd, pstPtzInfo);
}

int CIntfDomeManage::CtrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo)
{
    return dome::domepublic::domectrlCore::Instance()->CtrPtzMode(eCmd, pstPtzInfo);
}

int CIntfDomeManage::CtrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo)
{
    return dome::domepublic::domectrlCore::Instance()->CtrPtzMode(eCmd, pstPtzInfo);
}

int CIntfDomeManage::CtrUpgradeMcu()
{
    return dome::domepublic::domectrlCore::Instance()->CtrUpgradeMcu();
}

void CIntfDomeManage::TakeMcuUpgradeData(const char *updata, int dataLen)
{
    dome::domepublic::domectrlCore::Instance()->TakeMcuUpgradeData(updata, dataLen);
}

int CIntfDomeManage::TakeMcuParaImportData(const char *data, int dataLen)
{
    return dome::domepublic::domectrlCore::Instance()->TakeMcuParaImportData(data, dataLen);
}

void CIntfDomeManage::CallFuncCatchAutoTrackObj(const CTRC_INT_TARGET_T &result_obj)
{
    dome::domepublic::domectrlCore::Instance()->callFuncCatchAutoTrackObj(result_obj);
}

void CIntfDomeManage::CtrUpPictureFlipState()
{
    dome::domepublic::domectrlCore::Instance()->ctrUpPictureFlipState();
}
void CIntfDomeManage::CtrSetPicInfo(const int &resW, const int &resH)
{
    dome::domepublic::domectrlCore::Instance()->ctrSetPicInfo(resW, resH);
}

void CIntfDomeManage::CtrAutoTrackMode(int smartType, bool needSetTrackPoint)
{
    dome::domepublic::domectrlCore::Instance()->ctrAutoTrackMode(smartType, needSetTrackPoint);
}

void CIntfDomeManage::CtrManualTrackMode(int x, int y, int w, int h)
{
    dome::domepublic::domectrlCore::Instance()->ctrManualTrackMode(x, y, w, h);
}

void CIntfDomeManage::CtrCancelTrackMode()
{
    dome::domepublic::domectrlCore::Instance()->ctrCancelTrackMode();
}

void CIntfDomeManage::SetSelfAdaptModeEnable(bool mode)
{
    dome::domepublic::domectrlCore::Instance()->setSelfAdaptModeEnable(mode);
}

void CIntfDomeManage::SetSelfAdaptMaxiMultiple(int multiple)
{
    dome::domepublic::domectrlCore::Instance()->setSelfAdaptMaxiMultiple(multiple);
}

void CIntfDomeManage::SetTrackingTime(unsigned int time)
{
    dome::domepublic::domectrlCore::Instance()->setTrackingTime(time);
}

void CIntfDomeManage::GetDisplayFactor(int &factor)
{
    dome::domepublic::domectrlCore::Instance()->getDisplayFactor(factor);
}

int CIntfDomeManage::PTZ_GetCurZoomDisplayMultiple()
{
    return dome::domepublic::domectrlCore::Instance()->PTZ_GetCurZoomDisplayMultiple();
}

void CIntfDomeManage::SetPtzStateDisplayFlag()
{
    dome::domepublic::domectrlCore::Instance()->SetPtzStateDisplayFlag();
}

void CIntfDomeManage::PTZ_NOMCU_SavePrivacyZonePara(int index, int X,int Y,int Width,int Height)
{
    dome::domepublic::domectrlCore::Instance()->PTZ_NOMCU_SavePrivacyZonePara(index, X, Y, Width, Height);
}

void CIntfDomeManage::PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
{
    dome::domepublic::domectrlCore::Instance()->PTZ_NOMCU_PrivacyZoneProcess(index, X, Y, Width, Height);
}

void CIntfDomeManage::PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene)
{
    dome::domepublic::domectrlCore::Instance()->PTZ_Save3dintelligentZonePara(index, pZonePoint, intelligentType, ruleLine, scene);
}
void CIntfDomeManage::PTZ_CoverRefreshDisplayFactor()
{
    dome::domepublic::domectrlCore::Instance()->PTZ_CoverRefreshDisplayFactor();
}

void CIntfDomeManage::CtrlDomeWatchMode(WatchModeCtrlFg_E value)
{
    dome::domepublic::domectrlCore::Instance()->CtrlDomeWatchMode(value);
}

void CIntfDomeManage::SetDigitalZoomRate(int digitalRatio)
{
    dome::domepublic::domectrlCore::Instance()->SetDigitalZoomRate(digitalRatio);
}
void CIntfDomeManage::SetScheduledTasksInterruptFlag(int interruptFlag)
{
    dome::domepublic::domectrlCore::Instance()->SetScheduledTasksInterruptFlag(interruptFlag);
}
void CIntfDomeManage::OpenPtzLinkageFlag(int linkageName,int linkageNum)
{
    dome::domepublic::domectrlCore::Instance()->OpenPtzLinkageFlag(linkageName,linkageNum);
}
void CIntfDomeManage::ClosePtzLinkageFlag()
{
    dome::domepublic::domectrlCore::Instance()->ClosePtzLinkageFlag();
}
bool CIntfDomeManage::GetReturnPtzLinkagePresetStatusFlag()
{
    return dome::domepublic::domectrlCore::Instance()->GetReturnPtzLinkagePresetStatusFlag();
}
void CIntfDomeManage::GetCurDigitalMultiple(int &multiple)
{
    dome::domepublic::domectrlCore::Instance()->GetCurDigitalMultiple(multiple);
}
void CIntfDomeManage::CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index)
{
    dome::domepublic::domectrlCore::Instance()->CtrlDomePrivatePoint(type, index);
}