#include "httpapi_previewside.h"
#include "httpapi_session.h"
#include "httpapi_common.h"
#include "netinterface.h"
#include "usermanage.h"
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifparamadapter.h"
#endif
#include "json_param_manage.h"
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
#include "ptzmanage_consumer.h"
#include <sl/crypto/base64.h>
#endif
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
#include "privacyzone.h"
#endif
#include "NewEventAlarm.h"
#include "rsapplyparams.h"
#include "mediamanage.h"
#include "lock_relay.h"

namespace mini_http
{
#ifdef __RS_DOME__
    namespace domePageApiNodeSpace
    {
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        ApiRangeNode<int> ndSpeed("speed", 1, 10);

        ApiArrayNode ndPresetPoint("preset_point", 0, 256);               
        ApiRangeNode<int> ndCruiseTime("", 0, 255);                       
        ApiRangeNode<int> ndPresetIndex("preset_point_no", 1, 255);       
        ApiRangeNode<int> ndPointCruiseTime("preset_point_time", 1, 255); 
        ApiRangeNode<string> ndPointName("preset_point_name", 1, 31);     
        ApiArrayNode tracePresetArray("trace_preset_point", 0, 255);

        ApiRangeNode<int> ndTraceNumber("trace_number", 0, 3);
        ApiRangeNode<int> ndpatternNumber("pattern_scan_number", 0, 3);
        ApiArrayNode ndPatternTraceArray("pattern_scan_number_isset", 0, 3);
        ApiFixedNode<string, 3> ndLineScanSpeed("line_scan_speed", list_of("low")("middle")("high"), false, 0);
        ApiNode<bool> ndLineScanArea("line_scan_area");
        ApiFixedNode<string, 6> ndCurrentCruiseMode("current_cruise_mode", list_of("No_Cruise")("Mode_Watch_Mode")("Mode_Line_Scan")("Mode_Trace")("Mode_Pattern_Scan")("Mode_Auto_Scan"), false, 0);
        ApiRangeNode<int> ndTraceInterval("trace_interval", 15, 120);
        ApiRangeNode<int> ndTraceScanSpeed("trace_scan_speed", 1, 3);

        ApiRangeNode<int> ndposition_x1("x1", 0, 704); // 3d ptz only control
        ApiRangeNode<int> ndposition_y1("y1", 0, 576);
        ApiRangeNode<int> ndposition_x2("x2", 0, 704);
        ApiRangeNode<int> ndposition_y2("y2", 0, 576);

        
        ApiFixedNode<string, 5> ndAdvancedMode("advanced_mode");
        // ApiFixedNode<string, 5> ndAdvancedMode("advanced_mode", list_of("Mode_Preset_Point")("Mode_Watch_Mode")("Mode_Line_Scan")("Mode_Trace")("Mode_Pattern_Scan"), false, 0);
        
        ApiFixedNode<string, 9> ndDirectionCont("ptz_direction_control");
        // ApiFixedNode<string, 9> ndDirectionCont("ptz_direction_control", list_of("Ptz_Cmd_Up")("Ptz_Cmd_Down")("Ptz_Cmd_Left")("Ptz_Cmd_Right")("Ptz_Cmd_UpLeft")("Ptz_Cmd_UpRight")("Ptz_Cmd_DownLeft")("Ptz_Cmd_DownRight")("Ptz_Cmd_CircleCenter"), false, 0);
        
        ApiFixedNode<string, 2> ndShowZoom("zoom_minus_add", list_of("Ptz_Cmd_ZoomMinus")("Ptz_Cmd_ZoomAdd"), false, 0);
        ApiFixedNode<string, 2> ndShowFocus("focus_minus_add", list_of("Ptz_Cmd_FocusMinus")("Ptz_Cmd_FocusAdd"), false, 0);
        ApiFixedNode<string, 2> ndShowIris("iris_minus_add", list_of("Ptz_Cmd_IrisMinus")("Ptz_Cmd_IrisAdd"), false, 0);

        
        ApiFixedNode<string, 1> ndBTAutofocus("btn_autofocus", list_of("Ptz_Btn_AutoFocus"), false, 0);
        ApiFixedNode<string, 1> ndBTDefault("btn_default", list_of("Ptz_Btn_Default"), false, 0);
        ApiFixedNode<string, 1> ndBTRefresh("btn_refresh", list_of("Ptz_Btn_Refresh"), false, 0);

        
        ApiNode<bool> ndIsReqProgress("is_req_progress");

        
        ApiNode<bool> ndPtzCloseDigitalZoom("ptz_close_digital_zoom");

        
        ApiNode<bool> ndIsShowManualHumanTraceButtun("disable_ManualHumanTrace");
        ApiNode<bool> ndIsShowAutoFocusButtun("disable_AutoFocus");

        ApiFixedNode<int, 3> ndZoomStep("zoom_step", list_of(1)(5)(20), list_of(0)(1)(2));
        ApiFixedNode<int, 3> ndFocusStep("focus_step", list_of(1)(5)(20), list_of(0)(1)(2));

        // ApiFixedNode<string, 62>& ndptzCmd = getApiFixedNodePTCmd();

        ApiNode<bool> ndIsctl("isctl"); 
        ApiFixedNode<string, 2> ndState("state", list_of("Start")("Stop"), list_of(0)(1));
        ApiRangeNode<int> ndBeltTimesUse("belt_times_use", 0, 100);    
        ApiRangeNode<int> ndPonintTimesUse("point_times_use", 0, 100); 

        
        ApiFixedNode<string, 6> ndQuickUse("quick_use");

        ApiArrayNode ndPresetPointObj("preset_point_obj", 0, 256); 
        ApiRangeNode<string> ndPresettmpobj("", 0, 255);

        
        ApiRangeNode<string> ndPresetPointName("name", 1, 31); 
        ApiRangeNode<int> ndPresetPointIndex("no", 1, 256);    
        ApiNode<bool> ndPointPointStatus("add");               

        
        ApiRangeNode<int> ndWatchModeTime("watch_mode_time", 15, 240);
        ApiFixedNode<string, 5> ndWatchModeMode("watch_mode_mode", list_of("Mode_Default_Cruise")("Mode_Watch_Point")("Mode_Line_Scan")("Mode_Trace")("Mode_Pattern_Scan"), false, 0);
        ApiRangeNode<int> ndWatchModeNum("watch_mode_num", 0, 255); 
        ApiFixedNode<string, 3> ndWatchLineScarNum("watch_mode_num", list_of("low")("middle")("high"), false, 0);
        ApiFixedNode<string, 3> ndPtzVersion("ptz_version", list_of("1.0")("2.0")("3.0"), list_of(0)(1)(2));

        
        ApiFixedNode<string, 2> ndIntelligentPage("page");

        static const std::set<DOME_HTTPAPI_CTRLCMD_E> ProcessCmdSET = {DOME_HTTPAPI_CTRL_ZOOM_POSITION, DOME_HTTPAPI_CTRL_FOCUS_POSITION, DOME_HTTPAPI_CTRL_CMD_CRUISE, DOME_HTTPAPI_CTRL_CMD_SETPRESET,
                                                                       DOME_HTTPAPI_CTRL_CMD_CLEARPRESET, DOME_HTTPAPI_CTRL_CMD_CALLPRESET, DOME_HTTPAPI_CTRL_AUTO_FOCUS, DOME_HTTPAPI_CTRL_CMD_DEFAULT, DOME_HTTPAPI_CTRL_REFRESH_INFOR,
                                                                       DOME_HTTPAPI_CTRL_CMD_AUTOSCAN, DOME_HTTPAPI_CTRL_CMD_UP, DOME_HTTPAPI_CTRL_CMD_DOWN, DOME_HTTPAPI_CTRL_CMD_LEFT, DOME_HTTPAPI_CTRL_CMD_RIGHT,
                                                                       DOME_HTTPAPI_CTRL_CMD_UPLEFT, DOME_HTTPAPI_CTRL_CMD_UPRIGHT, DOME_HTTPAPI_CTRL_CMD_DOWNLEFT, DOME_HTTPAPI_CTRL_CMD_DOWNRIGHT, DOME_HTTPAPI_CTRL_QUICKUSE_PTZRESET,
                                                                       DOME_HTTPAPI_CTRL_QUICKUSE_LENSRESET};

        static const std::set<DOME_HTTPAPI_CTRLCMD_E> InterruptCmdSET = {DOME_HTTPAPI_CTRL_CMD_SETPRESET, DOME_HTTPAPI_CTRL_PRESETPOINT_CHANGENAME, DOME_HTTPAPI_CTRL_CMD_CLEARPRESET, DOME_HTTPAPI_CTRL_CMD_CRUISE,
                                                                         DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_START, DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_STOP, DOME_HTTPAPI_CTRL_WATCHPOINT_ADD, DOME_HTTPAPI_CTRL_TOUR_START, DOME_HTTPAPI_CTRL_TOUR_STOP, DOME_HTTPAPI_CTRL_CMD_LINESCANSETA,
                                                                         DOME_HTTPAPI_CTRL_CMD_LINESCANSETB, DOME_HTTPAPI_CTRL_CMD_LINESCANSMALLRAD, DOME_HTTPAPI_CTRL_CMD_LINESCANBIGRAD, DOME_HTTPAPI_CTRL_PATTERN_START, DOME_HTTPAPI_CTRL_PATTERN_STOP, DOME_HTTPAPI_CTRL_PATTERN_RECORD_START,
                                                                         DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP, DOME_HTTPAPI_CTRL_CMD_AUTOSCAN, DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART, DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP, DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART, DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP,
                                                                         DOME_HTTPAPI_CTRL_WATCHMODE_SAVE, DOME_HTTPAPI_CTRL_PATTERN_DELETE, DOME_HTTPAPI_CTRL_TOUR_SAVE, DOME_HTTPAPI_CTRL_LINESCAN_SAVE};

        bool binitPageApiNodeSpace = false;
        void initPageApiNodeSpace()
        {
            if (!binitPageApiNodeSpace)
            {
                initChannelNode(ndChannel, 0, MAX_CHN_NUM);
                int quickUseIndex = 0;
                ndQuickUse.AddValue("Ptz_QuickUse_3DPosition", quickUseIndex++);
                ndQuickUse.AddValue("Ptz_QuickUse_AutoFocus", quickUseIndex++);
                ndQuickUse.AddValue("Ptz_QuickUse_PtzReset", quickUseIndex++);
                if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                {
                    ndQuickUse.AddValue("Ptz_QuickUse_LensReset", quickUseIndex++);
                }
                else
                {
                    ndQuickUse.AddValue("Ptz_QuickUse_WatchMode", quickUseIndex++);
                }

                ndAdvancedMode.AddValue("Mode_Preset_Point", 0);
                if (!pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                {
                    ndAdvancedMode.AddValue("Mode_Watch_Mode", 1);
                    ndAdvancedMode.AddValue("Mode_Line_Scan", 2);
                    ndAdvancedMode.AddValue("Mode_Trace", 3);
                    ndAdvancedMode.AddValue("Mode_Pattern_Scan", 4);
                }

                ndDirectionCont.AddValue("Ptz_Cmd_Up", 0);
                ndDirectionCont.AddValue("Ptz_Cmd_Down", 1);
                ndDirectionCont.AddValue("Ptz_Cmd_Left", 2);
                ndDirectionCont.AddValue("Ptz_Cmd_Right", 3);
                ndDirectionCont.AddValue("Ptz_Cmd_UpLeft", 4);
                ndDirectionCont.AddValue("Ptz_Cmd_UpRight", 5);
                ndDirectionCont.AddValue("Ptz_Cmd_DownLeft", 6);
                ndDirectionCont.AddValue("Ptz_Cmd_DownRight", 7);
                if (!pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                {
                    ndDirectionCont.AddValue("Ptz_Cmd_CircleCenter", 8);
                }
                binitPageApiNodeSpace = true;

                ndIntelligentPage.AddValue("chn_ai_fd", 0);
                ndIntelligentPage.AddValue("chn_ai_pvd", 1);
            }
        }
    };

    namespace domePageApiHandle
    {
        enum presetMode_E
        {
            PRESET_MODE_SetWatchPoint = 3,
            PRESET_MODE_SetPreset = 1,
            PRESET_MODE_SetPresetElse = 0,
            PRESET_MODE_SetOrClearTour = 4,
        };

        enum parmRecoverPtzFg
        {
            parmRecNoneCruiseFg0 = 0,
            parmRecDefaultCruiseFg1 = 1,
            parmRecPresetCruiseFg2 = 2,
            parmRecWatchCruiseFg3 = 3,
            parmRecLineScanFg4 = 4,
            parmRecTourFg5 = 5,
            parmRecPatternScanFg6 = 6,
            parmRecAutoScanFg7 = 7,
        };

        enum curiseMode_E
        {
            CURISE_MODE_PRESETCRUISE = 1,
            CURISE_MODE_LINESCANSMALLRAD = 3,
            CURISE_MODE_LINESCANBIGRAD = 4,
            CURISE_MODE_DEFAUTCRUISESTART = 0,
        };

        // std::mutex parmHandleLock;
        IpcSysJsonPara::Ptz_Set_t ptzset{}, ptzsetBp{};
        IpcSysJsonPara::PTZ_INFO_S pPtzParam{}, pPtzParamBp{};
        IpcSysJsonPara::PtzScheduleSet_t pPtzScheduleParam{}, pPtzScheduleParmBp{};

        class PtzParmOpera
        {
        public:
            static PtzParmOpera *Instance()
            {
                static PtzParmOpera obj;
                return &obj;
            }

            void _readyNeedParm()
            {
                rs_memset_s(&ptzset, sizeof(IpcSysJsonPara::Ptz_Set_t), 0, sizeof(IpcSysJsonPara::Ptz_Set_t));
                rs_memset_s(&pPtzParam, sizeof(IpcSysJsonPara::PTZ_INFO_S), 0, sizeof(IpcSysJsonPara::PTZ_INFO_S));
                rs_memset_s(&pPtzScheduleParam, sizeof(IpcSysJsonPara::PtzScheduleSet_t), 0, sizeof(IpcSysJsonPara::PtzScheduleSet_t));
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset);
                rs_memcpy_s(&pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t), &pPtzScheduleParam, sizeof(IpcSysJsonPara::PtzScheduleSet_t));
                rs_memcpy_s(&pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S), &pPtzParam, sizeof(IpcSysJsonPara::PTZ_INFO_S));
                rs_memcpy_s(&ptzsetBp, sizeof(IpcSysJsonPara::Ptz_Set_t), &ptzset, sizeof(IpcSysJsonPara::Ptz_Set_t));
            }

            void _useNeedParm()
            {
                DEBUG("pPtzParam.currentCruiseMode = %d,pPtzScheduleParam.RecoverPtzFlag = %d", pPtzParam.currentCruiseMode, pPtzScheduleParam.RecoverPtzFlag);
                if (memcmp(&pPtzScheduleParam, &pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t)) != 0)
                {
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam, true);
                }

                if (memcmp(&pPtzParam, &pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S)) != 0)
                {
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
                }

                if (memcmp(&ptzset, &ptzsetBp, sizeof(IpcSysJsonPara::Ptz_Set_t)) != 0)
                {
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset, true);
                }
            }

        private:
            std::mutex parmHandleLock;

        public:
            class Accessor
            {
            private:
                /* data */
                PtzParmOpera &that_obj;
                std::unique_lock<std::mutex> m_lock;

            public:
                Accessor(PtzParmOpera &tobj) : that_obj(tobj), m_lock(that_obj.parmHandleLock)
                {
                }

                void readyNeedParm()
                {
                    that_obj._readyNeedParm();
                }

                void useNeedParm()
                {
                    that_obj._useNeedParm();
                }
            };

        public:
            Accessor Access()
            {
                return *this;
            }
        };

        namespace api_domewatch
        {
            using namespace domePageApiNodeSpace;

            RS_S32 api_domeWatchHandle(AutoReply &rep, IpcSysJsonPara::DomeParam_t &stDomeParam, DomeRsHttpApiInfo_T &PtzCtrlInfo, RS_S32 ctlCmd)
            {
                RS_S32 ret = -1;
                RS_S32 nValue = 0;
                if (ctlCmd == DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART)
                {
                    DEBUG("MsgPTZ Watch Start!");
                    RS_S32 ctlWatchIntervalTime = 0;
                    RS_S32 ctlWatchModeNum = 0;
                    RS_S32 ctlWatchModeMode = 0;
                    if (rep.FindMember(ndWatchModeTime, nValue))
                    {
                        ctlWatchIntervalTime = nValue;
                        DEBUG("ctlWatchIntervalTime = %d", ctlWatchIntervalTime);
                    }
                    if (rep.FindMember(ndWatchModeMode, nValue))
                    {
                        ctlWatchModeMode = nValue;
                        DEBUG("ctlWatchModeMode = %d", ctlWatchModeMode);
                    }

                    if (ctlWatchModeMode == PTZ_WATCH_LINE_SCAN)
                    {
                        
                        if (rep.FindMember(ndWatchLineScarNum, nValue))
                        {
                            ctlWatchModeNum = nValue;
                            DEBUG("ctlWatchModeNum = %d", ctlWatchModeNum);
                        }
                        else
                        {
                            
                            CDEBUG(DBG_COLOR_RED, "invalid num !!");
                            return -1;
                        }
                    }
                    else if (ctlWatchModeMode == PTZ_WATCH_DEFAULT_CRUISE)
                    {
                        
                    }
                    else
                    {
                        if (rep.FindMember(ndWatchModeNum, nValue))
                        {
                            ctlWatchModeNum = nValue;
                            DEBUG("ctlWatchModeNum = %d", ctlWatchModeNum);
                        }
                        else
                        {
                            
                            CDEBUG(DBG_COLOR_RED, "invalid num !!");
                            return -1;
                        }
                    }

                    stDomeParam.stDomeWatchModeParam.u8WatchModeTime = ctlWatchIntervalTime;
                    stDomeParam.stDomeWatchModeParam.u8WatchModeMode = ctlWatchModeMode;
                    stDomeParam.stDomeWatchModeParam.u8WatchModeNum = ctlWatchModeNum;

                    
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, false);

                    pPtzScheduleParam.RecoverPtzFlag = 0;
                    pPtzScheduleParam.TourRecoverflag = 0;
                    pPtzParam.currentCruiseMode = PTZ_MODE_WATCH_CRUISE;
                    pPtzParam.ptzLinkageCruiseOpenStatus = 0;
                    ret = 0;
                    // ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP)
                {
                    DEBUG("MsgPTZ Watch Stop!");
                    pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                    if (pPtzParam.currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
                    {
                        if (pPtzParam.scheduleTasksBreakWatchFlag == 1)
                        {
                            
                            pPtzParam.scheduleTasksBreakWatchFlag = 0;
                        }
                    }

                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART)
                {
                    DEBUG("MsgPTZ Quickuse Watch Start!");
                    pPtzScheduleParam.RecoverPtzFlag = 0;
                    pPtzScheduleParam.TourRecoverflag = 0;
                    pPtzParam.currentCruiseMode = PTZ_MODE_WATCH_CRUISE;
                    pPtzParam.ptzLinkageCruiseOpenStatus = 0;
                    ret = 0;
                    // ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP)
                {
                    DEBUG("MsgPtz Quick Watch STOP!");
                    pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_WATCHPOINT_ADD) // hpgmodify:__DefaultCruiseNotStop__:modify:200915
                {
                    DEBUG("MsgPTZ WatchPoint_Add!");
                    int ctlPresetNo = 0;
                    int cruiseTime = 0;
                    if (rep.FindMember(ndPresetIndex, nValue))
                    {
                        ctlPresetNo = nValue;
                    }
                    if (rep.FindMember(ndPointCruiseTime, nValue))
                    {
                        cruiseTime = nValue;
                    }

                    ctlCmd = PTZ_CMD_SETPRESET;
                    PtzCtrlInfo.curiseMode = 3;
                    PtzCtrlInfo.flag = 1;
                    PtzCtrlInfo.SpeedOrIndex = ctlPresetNo;

                    int s32Index = PtzCtrlInfo.SpeedOrIndex;
                    int s32Speed = PtzCtrlInfo.SpeedOrIndex;
                    int s32Param2 = PtzCtrlInfo.flag;
                    bool bPressing = PtzCtrlInfo.flag ? false : true;
                    int s32Mode = PtzCtrlInfo.curiseMode; 

                    if (s32Speed >= 1 && s32Speed <= 255)
                    {
                        pPtzScheduleParam.RecoverPtzFlag = 3;
                    }
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_WATCHPOINT_ADD, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_WATCHMODE_SAVE)
                {
                    DEBUG("MsgPTZ WatchMode_Save!");
                    RS_S32 ctlWatchIntervalTime = 0;
                    RS_S32 ctlWatchModeNum = 0;
                    RS_S32 ctlWatchModeMode = 0;
                    if (rep.FindMember(ndWatchModeTime, nValue))
                    {
                        ctlWatchIntervalTime = nValue;
                    }
                    if (rep.FindMember(ndWatchModeMode, nValue))
                    {
                        ctlWatchModeMode = nValue;
                    }

                    if (ctlWatchModeMode == PTZ_WATCH_LINE_SCAN)
                    {
                        
                        if (rep.FindMember(ndWatchLineScarNum, nValue))
                        {
                            ctlWatchModeNum = nValue;
                        }
                        else
                        {
                            
                            CDEBUG(DBG_COLOR_RED, "invalid num !!");
                            return -1;
                        }
                    }
                    else if (ctlWatchModeMode == PTZ_WATCH_DEFAULT_CRUISE)
                    {
                        
                    }
                    else
                    {
                        if (rep.FindMember(ndWatchModeNum, nValue))
                        {
                            ctlWatchModeNum = nValue;
                            DEBUG("ctlWatchModeNum = %d", ctlWatchModeNum);
                        }
                        else
                        {
                            
                            CDEBUG(DBG_COLOR_RED, "invalid num !!");
                            return -1;
                        }
                    }

                    stDomeParam.stDomeWatchModeParam.u8WatchModeTime = ctlWatchIntervalTime;
                    stDomeParam.stDomeWatchModeParam.u8WatchModeMode = ctlWatchModeMode;
                    stDomeParam.stDomeWatchModeParam.u8WatchModeNum = ctlWatchModeNum;

                    
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, false);
                    ret = 0;
                }

                if ((memcmp(&pPtzParam, &pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S)) != 0) &&
                    (ctlCmd == DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP || ctlCmd == DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP))
                {
                    
                    domePageApiHandle::PtzParmOpera::Instance()->Access().useNeedParm();
                }

                CIntfDomeManage::Instance()->CtrlDomeWatchMode(continue_watchmode);
                return ret;
            }
        };

        namespace api_domecruise
        {
            using namespace domePageApiNodeSpace;

            int api_domeCruiseHandlePrsetMode(AutoReply &rep, IpcSysJsonPara::DomeParam_t &stDomeParam, DomeRsHttpApiInfo_T &PtzCtrlInfo, int ctlCmd, int ctlState)
            {
                int ret = -1;
                int nValue = 0;
                int ctlPresetNo = 0;
                int cruiseTime = 0;
                string Transfer;
                if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_SETPRESET) 
                {
                    DEBUG("MsgPTZ SetPreset!");
                    if (rep.FindMember(ndPresetIndex, nValue))
                    {
                        ctlPresetNo = nValue;
                    }
                    if (rep.FindMember(ndPointCruiseTime, nValue))
                    {
                        cruiseTime = nValue;
                    }
                    Transfer.clear();
                    rep.FindMember(ndPointName, Transfer);
                    if (Transfer.length() == 0)
                    {
                        rep.SetRespond(0, "The requested presetName error!");
                        return ret;
                    }
                    if (PtzCtrlInfo.chNo == -1)
                    {
                        rep.SetRespond(0, "The requested presetNo error!");
                        return ret;
                    }
                    if (cruiseTime <= 0 || cruiseTime > 255)
                    {
                        rep.SetRespond(0, "The requested cruiseTime error!");
                        return ret;
                    }

                    PtzCtrlInfo.SpeedOrIndex = ctlPresetNo;
                    PtzCtrlInfo.curiseTime = cruiseTime;
                    PtzCtrlInfo.username = Transfer.c_str();

                    int s32Index = PtzCtrlInfo.SpeedOrIndex;
                    int s32Speed = PtzCtrlInfo.SpeedOrIndex;
                    int s32Time = PtzCtrlInfo.curiseTime;
                    const char *pPresetPointname = PtzCtrlInfo.username;

                    rs_memset_s(pPtzParam.preset_point[s32Index - 1].token, sizeof(pPtzParam.preset_point[s32Index - 1].token), 0, sizeof(pPtzParam.preset_point[s32Index - 1].token));
                    rs_sprintf_s(pPtzParam.preset_point[s32Index - 1].token, sizeof(pPtzParam.preset_point[s32Index - 1].token), "%d", s32Index);
                    pPtzParam.preset_point[s32Index - 1].PresetBusy = 1;
                    pPtzParam.preset_point[s32Index - 1].time_interval = 3; // s32Time;
                    if (pPresetPointname != NULL)
                    {
                        if (strlen(pPresetPointname) != 0)
                        {
                            rs_memset_s(pPtzParam.preset_point[s32Index - 1].name, sizeof(pPtzParam.preset_point[s32Index - 1].name), 0, sizeof(pPtzParam.preset_point[s32Index - 1].name));
                            rs_memcpy_s(pPtzParam.preset_point[s32Index - 1].name, sizeof(pPtzParam.preset_point[s32Index - 1].name), pPresetPointname, sizeof(pPtzParam.preset_point[s32Index - 1].name));
                        }
                    }
                    if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                    {
                        
                        int digitalZoomMultiple = 0;
                        CIntfDomeManage::Instance()->GetCurDigitalMultiple(digitalZoomMultiple);
                        pPtzParam.preset_point[s32Index - 1].digitalZoomPos = digitalZoomMultiple;
                    }

                    if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                    {
                        DomePosRadInfo_T stMs41908Pos{};
                        unsigned int zoomPositionMax = 0;
                        unsigned int zoomPositionCur = 0;

                        OperationAFManager::Instance()->Get(0)->Rs_GetAutoFocusValue(AF_GET_ZOOM_VALUE, (unsigned int *)&zoomPositionMax, (unsigned int *)&zoomPositionCur);
                        CIntfDomeManage::Instance()->TakeDomePosRadInfo(stMs41908Pos);
                        pPtzParam.preset_point[s32Index - 1].panPos = stMs41908Pos.panPos;
                        pPtzParam.preset_point[s32Index - 1].tiltPos = stMs41908Pos.tiltPos;
                        pPtzParam.preset_point[s32Index - 1].zoomPos = zoomPositionCur;
                        pPtzParam.preset_point[s32Index - 1].focusPos = stMs41908Pos.focusValue;
                    }
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRESET_SET, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_PRESETPOINT_CHANGENAME)
                {
                    DEBUG("MsgPTZ PresetChangename!");
                    if (rep.FindMember(ndPresetIndex, nValue))
                    {
                        ctlPresetNo = nValue;
                    }
                    Transfer.clear();
                    rep.FindMember(ndPointName, Transfer);
                    PtzCtrlInfo.SpeedOrIndex = ctlPresetNo;
                    PtzCtrlInfo.username = Transfer.c_str();
                    if (Transfer.length() == 0)
                    {
                        return ret;
                        rep.SetRespond(0, "The requested presetName error!");
                    }

                    int s32Index = PtzCtrlInfo.SpeedOrIndex;
                    int s32Speed = PtzCtrlInfo.SpeedOrIndex;
                    const char *pPresetPointname = PtzCtrlInfo.username;

                    if (pPresetPointname != NULL)
                    {
                        if (strlen(pPresetPointname) != 0)
                        {
                            rs_memset_s(pPtzParam.preset_point[s32Index - 1].name, sizeof(pPtzParam.preset_point[s32Index - 1].name), 0, sizeof(pPtzParam.preset_point[s32Index - 1].name));
                            rs_memcpy_s(pPtzParam.preset_point[s32Index - 1].name, sizeof(pPtzParam.preset_point[s32Index - 1].name), pPresetPointname, sizeof(pPtzParam.preset_point[s32Index - 1].name));
                        }
                    }
                    ret = 0;
                    // ret = CIntfDomeManage::Instance()->CtrPtzMode(static_cast<DOME_RSPRIVATE_CTRLCMD_E>(ctlCmd), &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_CLEARPRESET) 
                {
                    DEBUG("MsgPTZ ClearPreset!");
                    if (rep.FindMember(ndPresetIndex, nValue))
                    {
                        ctlPresetNo = nValue;
                    }
                    if (rep.FindMember(ndPointCruiseTime, nValue))
                    {
                        cruiseTime = nValue;
                    }

                    if (PtzCtrlInfo.chNo == -1)
                    {
                        rep.SetRespond(0, "The request presetNo error!");
                        return ret;
                    }

                    PtzCtrlInfo.SpeedOrIndex = ctlPresetNo; // hpgmodify:__APICallPreset__:add:200908

                    int s32Index = PtzCtrlInfo.SpeedOrIndex;
                    pPtzParam.preset_point[s32Index - 1].PresetBusy = 0;
                    pPtzParam.preset_point[s32Index - 1].time_interval = 0;
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_CLEARPRESET, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_TOUR_START) // TOUR
                {
                    DEBUG("MsgPTZ TourStart!");
                    bool bFind = false;
                    int cruiseNum = -1;
                    int cruiseInterval = 0;
                    if (rep.FindMember(ndTraceInterval, nValue))
                    {
                        cruiseInterval = nValue;
                    }
                    PtzCtrlInfo.SpeedOrIndex = 0;
                    PtzCtrlInfo.curiseMode = 4;
                    if (rep.FindMember(ndTraceNumber, nValue))
                    {
                        cruiseNum = nValue;
                        PtzCtrlInfo.lineSpeed = nValue + 1; // trace NUM
                    }
                    const hl::json::Value &TPresetArray = rep.FindMember(tracePresetArray, bFind);

                    
                    if (bFind && TPresetArray.IsArray())
                    {

                        
                        {
                            DomeRsHttpApiInfo_T clearTrace{};
                            DEBUG("sizeof(stDomeParam.stDomeTourParam.u8Trace[cruiseNum])=%d\n", sizeof(stDomeParam.stDomeTourParam.u8Trace[cruiseNum]));
                            rs_memset_s(stDomeParam.stDomeTourParam.u8Trace[cruiseNum], sizeof(stDomeParam.stDomeTourParam.u8Trace[cruiseNum]), 0, sizeof(stDomeParam.stDomeTourParam.u8Trace[cruiseNum]));
                            rs_memset_s(stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum], sizeof(stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum]), 0, sizeof(stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum]));
                            rs_memset_s(stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum], sizeof(stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum]), 0, sizeof(stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum]));
                            clearTrace.SpeedOrIndex = 0;
                            clearTrace.lineSpeed = cruiseNum + 1;
                            clearTrace.curiseMode = 4;

                            CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_DELETE, &clearTrace);
                            usleep(200 * 1000);
                        }

                        
                        {
                            const hl::json::Value &arrtmp = TPresetArray[cruiseNum];
                            
                            int presetIndel = arrtmp.Size();
                            DomeRsHttpApiInfo_T addTrace{};
                            for (int w = 0; w < presetIndel; w++)
                            {
                                
                                const hl::json::Value &pointDataObj = arrtmp[w];
                                // printJson(pointDataObj);

                                
                                if (rep.FindMember(ndPresetPointIndex, nValue, &pointDataObj))
                                {
                                    if (nValue >= 0)
                                    {
                                        stDomeParam.stDomeTourParam.u8Trace[cruiseNum][w] = nValue;
                                    }
                                }

                                if (rep.FindMember(ndTraceScanSpeed, nValue, &pointDataObj))
                                {

                                    stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum][w] = nValue;
                                }

                                if (rep.FindMember(ndTraceInterval, nValue, &pointDataObj))
                                {
                                    stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum][w] = nValue;
                                }

                                addTrace.SpeedOrIndex = stDomeParam.stDomeTourParam.u8Trace[cruiseNum][w];            
                                addTrace.curiseTime = stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum][w]; 
                                addTrace.curiseMode = stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum][w];         
                                addTrace.lineSpeed = cruiseNum + 1;                                                   
                                if ((w + 1) == presetIndel)
                                {
                                    
                                    addTrace.flag = 1;
                                }
                                if (addTrace.SpeedOrIndex == 0)
                                {
                                    CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_DELETE, &addTrace);
                                }
                                else
                                {
                                    CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_ADD_PRESET, &addTrace);
                                }
                                usleep(200 * 1000);
                            }
                        }
                        stDomeParam.stDomeTourParam.u8TraceInterval = cruiseInterval;
                        stDomeParam.stDomeTourParam.u8TraceState = cruiseNum;
                    }

                    PtzCtrlInfo.SpeedOrIndex = cruiseNum + 1;
                    PtzCtrlInfo.curiseTime = 15;

                    int s32Index = PtzCtrlInfo.SpeedOrIndex;
                    int s32Speed = PtzCtrlInfo.SpeedOrIndex;
                    int s32Time = PtzCtrlInfo.curiseTime;

                    if (CIntfDomeManage::Instance()->IsBeltTimesCanUse() != true)
                    {
                        pPtzParam.currentCruiseMode = PTZ_MODE_TOUR;
                        pPtzParam.ptzLinkageCruiseOpenStatus = 0;
                    }

                    pPtzScheduleParam.TourRecoverflag = s32Speed;
                    pPtzScheduleParam.ScheduleTourWayFlag = s32Speed;
                    pPtzScheduleParam.Interval_time[s32Speed - 1] = (BYTE)s32Time;
                    pPtzScheduleParam.RecoverPtzFlag = 5;

                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_START, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_TOUR_STOP)
                {
                    DEBUG("MsgPTZ TourStop!");
                    /*clear*/
                    pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                    pPtzScheduleParam.RecoverPtzFlag = 0;
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_STOP, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_CRUISE) 
                {
                    // PtzCtrlInfo.userId = atoi(user_name.c_str());
                    // rs_strcpy_s(PtzCtrlInfo.ip, sizeof(PtzCtrlInfo.ip), remoteip.c_str());
                    PtzCtrlInfo.curiseMode = 1;
                    // SET_BIT(PtzCtrlInfo.flag, chn);
                    if (ctlState == 0)
                    {
                        DEBUG("MsgPTZ PresetStart!");
                    }
                    else
                    {
                        DEBUG("MsgPTZ PresetStop!");
                    }
                    ret = 0;
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_TOUR_SAVE) 
                {

                    DEBUG("MsgPTZ TourSave!");
                    bool bFind = false;
                    int cruiseNum = -1;
                    int cruiseInterval = 0;
                    if (rep.FindMember(ndTraceInterval, nValue))
                    {
                        cruiseInterval = nValue;
                    }
                    PtzCtrlInfo.SpeedOrIndex = 0;
                    PtzCtrlInfo.curiseMode = 4;
                    if (rep.FindMember(ndTraceNumber, nValue))
                    {
                        cruiseNum = nValue;
                        PtzCtrlInfo.lineSpeed = nValue + 1; // trace NUM
                    }
                    
                    if ((stDomeParam.stDomeTourParam.u8TraceState == cruiseNum) && (pPtzParam.currentCruiseMode == PTZ_MODE_TOUR))
                    {
                        
                        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_STOP, &PtzCtrlInfo);
                        usleep(200 * 1000);
                    }
                    const hl::json::Value &TPresetArray = rep.FindMember(tracePresetArray, bFind);
                    if (bFind && TPresetArray.IsArray())
                    {

                        
                        {
                            DomeRsHttpApiInfo_T clearTrace{};
                            rs_memset_s(stDomeParam.stDomeTourParam.u8Trace[cruiseNum], sizeof(stDomeParam.stDomeTourParam.u8Trace[cruiseNum]), 0, sizeof(stDomeParam.stDomeTourParam.u8Trace[cruiseNum]));
                            rs_memset_s(stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum], sizeof(stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum]), 0, sizeof(stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum]));
                            rs_memset_s(stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum], sizeof(stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum]), 0, sizeof(stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum]));
                            clearTrace.SpeedOrIndex = 0;
                            clearTrace.lineSpeed = cruiseNum + 1;
                            clearTrace.curiseMode = 4;

                            CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_DELETE, &clearTrace);
                            usleep(200 * 1000);
                        }

                        
                        {
                            const hl::json::Value &arrtmp = TPresetArray[cruiseNum];
                            
                            // printJson(arrtmp);
                            int presetIndel = arrtmp.Size();
                            DomeRsHttpApiInfo_T addTrace{};
                            for (int w = 0; w < presetIndel; w++)
                            {
                                
                                const hl::json::Value &pointDataObj = arrtmp[w];
                                // printJson(pointDataObj);

                                
                                if (rep.FindMember(ndPresetPointIndex, nValue, &pointDataObj))
                                {
                                    if (nValue >= 0)
                                    {
                                        stDomeParam.stDomeTourParam.u8Trace[cruiseNum][w] = nValue;
                                    }
                                }

                                if (rep.FindMember(ndTraceScanSpeed, nValue, &pointDataObj))
                                {

                                    stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum][w] = nValue;
                                }

                                if (rep.FindMember(ndTraceInterval, nValue, &pointDataObj))
                                {
                                    stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum][w] = nValue;
                                }

                                addTrace.SpeedOrIndex = stDomeParam.stDomeTourParam.u8Trace[cruiseNum][w];            
                                addTrace.curiseTime = stDomeParam.stDomeTourParam.u8TracePointInterval[cruiseNum][w]; 
                                addTrace.curiseMode = stDomeParam.stDomeTourParam.u8TraceSpeed[cruiseNum][w];         
                                addTrace.lineSpeed = cruiseNum + 1;                                                   
                                if ((w + 1) == presetIndel)
                                {
                                    
                                    addTrace.flag = 1;
                                }

                                if (addTrace.SpeedOrIndex == 0)
                                {
                                    CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_DELETE, &addTrace);
                                }
                                else
                                {
                                    CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_ADD_PRESET, &addTrace);
                                }
                                usleep(200 * 1000);
                            }
                        }

                        if (pPtzParam.currentCruiseMode != PTZ_MODE_TOUR)
                        {
                            
                            stDomeParam.stDomeTourParam.u8TraceState = cruiseNum;
                            stDomeParam.stDomeTourParam.u8TraceInterval = cruiseInterval;
                        }

                        ret = 0;
                        if ((stDomeParam.stDomeTourParam.u8TraceState == cruiseNum) && (pPtzParam.currentCruiseMode == PTZ_MODE_TOUR))
                        {
                            
                            PtzCtrlInfo.SpeedOrIndex = cruiseNum + 1;
                            PtzCtrlInfo.curiseTime = 15;
                            ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_TOUR_START, &PtzCtrlInfo);
                        }
                    }
                }

                return ret;
            }

            int api_domeCruiseHandleDefuatMode(AutoReply &rep, DomeRsHttpApiInfo_T &PtzCtrlInfo, int ctlCmd, int ctlState)
            {
                int ret = -1;
                if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_AUTOSCAN) 
                {
                    if (ctlState == 0)
                    {
                        
                        if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                        {
                            CIntfDomeManage::Instance()->SetScheduledTasksInterruptFlag(1); 
                        }
                        DEBUG("MsgPTZ AutoScan!");
                        PtzCtrlInfo.flag = PTZ_CTRL_START;
                        pPtzScheduleParam.RecoverPtzFlag = 7;
                        pPtzParam.currentCruiseMode = PTZ_MODE_AUTOSCAN;
                        pPtzParam.ptzLinkageCruiseOpenStatus = 0;

                        ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_AUTOSCAN_START, &PtzCtrlInfo);
                    }
                    else if (ctlState == 1)
                    {
                        
                        if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                        {
                            CIntfDomeManage::Instance()->SetScheduledTasksInterruptFlag(2); 
                        }

                        DEBUG("MsgPTZ AutoStop!");
                        PtzCtrlInfo.flag = PTZ_CTRL_STOP;
                        pPtzScheduleParam.RecoverPtzFlag = 0;

                        pPtzParam.currentCruiseMode = PTZ_NO_CRUISE; 
                        ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_AUTOSCAN_STOP, &PtzCtrlInfo);
                    }
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_START) // def cruise start  hpgmodify:__DefaultCruiseNotStop__:modify:200915
                {
                    DEBUG("MsgPTZ DefCruiseStart!");
                    PtzCtrlInfo.curiseMode = 50;
                    // #define PTZ_CTRL_START   0
                    // #define PTZ_CTRL_STOP    1
                    PtzCtrlInfo.flag = 0;
                    pPtzScheduleParam.RecoverPtzFlag = parmRecDefaultCruiseFg1;

                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_AUTOSCAN_START, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_STOP) // def cruise stop  hpgmodify:__DefaultCruiseNotStop__:modify:200915
                {
                    DEBUG("MsgPTZ DefCruiseStop!");
                    PtzCtrlInfo.curiseMode = PTZ_CMD_DEFCRUISE_STOP;
                    PtzCtrlInfo.flag = 1; // def cruise stop  hpgmodify:__DefaultCruiseNotStop__:add:200915
                    pPtzScheduleParam.RecoverPtzFlag = parmRecNoneCruiseFg0;

                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_AUTOSCAN_STOP, &PtzCtrlInfo);
                }
                return ret;
            }

            int api_domeCruiseHandlePatternMode(AutoReply &rep, IpcSysJsonPara::DomeParam_t &stDomeParam, DomeRsHttpApiInfo_T &PtzCtrlInfo, int ctlCmd)
            {
                int ret = -1;
                int nValue = 0;
                if (ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_RECORD_START) 
                {
                    DEBUG("MsgPTZ PATTERN_RECORD_START!");
                    if (rep.FindMember(ndpatternNumber, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue + 1;
                        
                    }
                    stDomeParam.stDomePatternScanParam.u8PatternTrack[nValue] = 0; // true
                    if (pPtzParam.currentCruiseMode != PTZ_MODE_WATCH_CRUISE)
                    {
                        pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                        pPtzScheduleParam.RecoverPtzFlag = 0;
                    }

                    
                    const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
                    GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

                    if (pCamera->MaxZoomRatio > 0) 
                    {
                        IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM];
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);

                        stCamera[0].MaxZoomRatio = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, true);
                        CIntfDomeManage::Instance()->SetDigitalZoomRate(stCamera[0].MaxZoomRatio);

                        
                        rep.AddMember(ndPtzCloseDigitalZoom, true);
                    }

                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_RECORD_START, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP)
                {
                    DEBUG("MsgPTZ PATTERN_RECORD_STOP!");
                    if (rep.FindMember(ndpatternNumber, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue + 1;
                        
                    }
                    stDomeParam.stDomePatternScanParam.u8PatternTrack[nValue] = 1; // true
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_START)
                {
                    DEBUG("MsgPTZ PATTERN_START!");
                    if (rep.FindMember(ndpatternNumber, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue + 1;
                        
                    }

                    stDomeParam.stDomePatternScanParam.u8PatternState = nValue; 

                    if (CIntfDomeManage::Instance()->IsBeltTimesCanUse() != true)
                    {
                        pPtzParam.currentCruiseMode = PTZ_MODE_PATTERN_SCAN;
                        pPtzParam.ptzLinkageCruiseOpenStatus = 0;
                        pPtzScheduleParam.RecoverPtzFlag = 6;
                    }

                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_START, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_STOP)
                {
                    DEBUG("MsgPTZ PATTERN_STOP!");
                    pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                    pPtzScheduleParam.RecoverPtzFlag = 0;
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_STOP, &PtzCtrlInfo);
                }
                if (ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_DELETE)
                {
                    DEBUG("MsgPTZ PATTERN_DELETE!");
                    if (rep.FindMember(ndpatternNumber, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue + 1;
                        
                        stDomeParam.stDomePatternScanParam.u8PatternTrack[nValue] = 0; // true
                    }
                    if (pPtzParam.currentCruiseMode == PTZ_MODE_PATTERN_SCAN && nValue == stDomeParam.stDomePatternScanParam.u8PatternState)
                    {
                        
                        pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                        ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_STOP, &PtzCtrlInfo);
                    }
                    ret = 0;
                }
                return ret;
            }

            int api_domeCruiseHandleLinescanMode(AutoReply &rep, IpcSysJsonPara::DomeParam_t &stDomeParam, DomeRsHttpApiInfo_T &PtzCtrlInfo, int ctlCmd)
            {
                int ret = -1;
                int nValue = 0;
                if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_LINESCANSETA) 
                {
                    DEBUG("MsgPTZ LINESCANSETA!");
                    PtzCtrlInfo.flag = 0;
                    stDomeParam.stDomeLineScanParam.u8lineScanArea = 0;
                    if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
                    {
                        
                        int digitalZoomMultiple = 0;
                        CIntfDomeManage::Instance()->GetCurDigitalMultiple(digitalZoomMultiple);
                        pPtzParam.lineScanDigitalZoomPos = digitalZoomMultiple;
                    }
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_LINESCANSETA, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_LINESCANSETB) 
                {
                    DEBUG("MsgPTZ LINESCANSETB!");
                    PtzCtrlInfo.flag = 0;
                    stDomeParam.stDomeLineScanParam.u8lineScanArea = 1;
                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_LINESCANSETB, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_LINESCANSMALLRAD) 
                {
                    DEBUG("MsgPTZ LINESCANStart!");
                    PtzCtrlInfo.curiseMode = 3;
                    PtzCtrlInfo.flag = PTZ_CTRL_START;
                    if (rep.FindMember(ndLineScanSpeed, nValue))
                    {
                        PtzCtrlInfo.lineSpeed = nValue; // 0:low 1:middle 2:hight
                    }

                    stDomeParam.stDomeLineScanParam.u8lineScanSpeed = nValue;

                    if (pIpcJParmManage().getFuncSwitch()->PTZRecoverEnable)
                    {
                        ptzset.UnitPtz[0].reserve = (ptzset.UnitPtz[0].reserve & 0x0f) | (2 << 4);
                        ptzset.UnitPtz[0].reserve &= 0xf0;
                    }

                    pPtzParam.currentCruiseMode = PTZ_MODE_LINE_SCAN;
                    pPtzParam.ptzLinkageCruiseOpenStatus = 0;
                    pPtzScheduleParam.RecoverPtzFlag = CURISE_MODE_LINESCANBIGRAD;

                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_LINESCANSMALLRAD, &PtzCtrlInfo);
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_LINESCAN_SAVE) 
                {
                    DEBUG("MsgPTZ LINESCANSAVE!");
                    PtzCtrlInfo.curiseMode = 3;
                    PtzCtrlInfo.flag = PTZ_CTRL_START;
                    if (rep.FindMember(ndLineScanSpeed, nValue))
                    {
                        PtzCtrlInfo.lineSpeed = nValue; // 0:low 1:middle 2:hight
                    }

                    stDomeParam.stDomeLineScanParam.u8lineScanSpeed = PtzCtrlInfo.lineSpeed;
                    if (pPtzParam.currentCruiseMode == PTZ_MODE_LINE_SCAN)
                    {
                        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_LINESCANSMALLRAD, &PtzCtrlInfo);
                    }
                    ret = 0;
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_LINESCANBIGRAD) 
                {
                    DEBUG("MsgPTZ LINESCANStop!");
                    PtzCtrlInfo.curiseMode = 3;
                    PtzCtrlInfo.flag = PTZ_CTRL_STOP;
                    if (rep.FindMember(ndLineScanSpeed, nValue))
                    {
                        PtzCtrlInfo.lineSpeed = nValue;
                    }
                    pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                    pPtzScheduleParam.RecoverPtzFlag = 0;

                    ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_LINESCANBIGRAD, &PtzCtrlInfo);
                }
                return ret;
            }
        };
    };

    ApiRangeNode<int> &getZoomSliderNum()
    {
        RS_U32 u32ZoomMaxPos = 0, u32FocusMaxPos = 0;
        OperationAFManager::Instance()->Get(0)->Rs_GetAutoFocusValue(AF_GET_VALUE_MAX, &u32ZoomMaxPos, &u32FocusMaxPos);
        static ApiRangeNode<int> ndZoomSliderNum("zoom_slider", 0, u32ZoomMaxPos);
        return ndZoomSliderNum;
    }

    ApiRangeNode<int> &getFocusSliderNum()
    {
        RS_U32 u32ZoomMaxPos = 0, u32FocusMaxPos = 0;
        OperationAFManager::Instance()->Get(0)->Rs_GetAutoFocusValue(AF_GET_VALUE_MAX, &u32ZoomMaxPos, &u32FocusMaxPos);
        static ApiRangeNode<int> ndFocusSliderNum("focus_slider", 0, u32FocusMaxPos);
        return ndFocusSliderNum;
    }

    void action_get_domeControl(AutoReply &rep)
    {
        using namespace domePageApiNodeSpace;

        int nValue = 0;
        string Transfer;

        if (rep.FindMember(ndChannel, nValue))
        {
            rep.AddMember(ndChannel, nValue);
        }

        const IpcSysJsonPara::DomeParam_t *pstDomeParam = NULL;
        GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
        const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = NULL;
        GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);

        RS_U8 u8WatchModetime = pstDomeParam->stDomeWatchModeParam.u8WatchModeTime;
        RS_U8 u8WatchModeMode = pstDomeParam->stDomeWatchModeParam.u8WatchModeMode;
        RS_U32 u32Watch_Mode_Num = pstDomeParam->stDomeWatchModeParam.u8WatchModeNum;
        RS_U8 u8LineScanArea = pstDomeParam->stDomeLineScanParam.u8lineScanArea;
        RS_U8 u8LineScanSpeed = pstDomeParam->stDomeLineScanParam.u8lineScanSpeed;
        RS_U8 u8Trace_Interval = pstDomeParam->stDomeTourParam.u8TraceInterval;
        RS_U8 u8Trace_State = pstDomeParam->stDomeTourParam.u8TraceState;
        RS_U8 u8Pattern_State = pstDomeParam->stDomePatternScanParam.u8PatternState;
        RS_U32 u32Point_TimesNum = pstDomeParam->stDomePointParam.u32PointTimesNum;

        hl::json::Value arrCruTime(hl::json::kArrayType);
        for (int i = 0; i < 255; ++i)
        {
            int tmp = pHkPtzParam->preset_point[i].time_interval;
            rep.AddMember(ndCruiseTime, tmp, &arrCruTime);
        }
        rep.AddMember(ndPresetPoint, ndCruiseTime, arrCruTime, NULL);

        RS_U32 beltTimesUsePercent = CIntfDomeManage::Instance()->TakeBeltTimesUsePercent();
        rep.AddMember(ndBeltTimesUse, beltTimesUsePercent);
        if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
        {
            RS_U32 PointTimesNimUsePercent = CIntfDomeManage::Instance()->TakePointTimesNumUsePercent();
            rep.AddMember(ndPonintTimesUse, PointTimesNimUsePercent);
        }

        hl::json::Value arrPresetPointObj(hl::json::kArrayType);
        char initPointbuf[64] = {0};
        for (int i = 0; i < 255; ++i)
        {
            
            hl::json::Value objPresetPoint(hl::json::kObjectType);
            if (strlen(pHkPtzParam->preset_point[i].name) == 0)
            {
                Transfer.clear();
                rs_sprintf_s(initPointbuf, sizeof(initPointbuf), "point %d", i + 1);
                Transfer = initPointbuf;
                rs_memset_s(initPointbuf, sizeof(initPointbuf), 0, sizeof(initPointbuf));
            }
            else
            {
                Transfer.clear();
                Transfer = pHkPtzParam->preset_point[i].name;
            }
            
            rep.AddMember(ndPresetPointIndex, i + 1, &objPresetPoint);
            rep.AddMember(ndPresetPointName, Transfer, &objPresetPoint);
            rep.AddMember(ndPointPointStatus, pHkPtzParam->preset_point[i].PresetBusy == 0 ? FALSE : TRUE, &objPresetPoint);

            
            rep.AddMember(ndPresettmpobj, objPresetPoint, &arrPresetPointObj);
        }
        rep.AddMember(ndPresetPointObj, ndPresettmpobj, arrPresetPointObj, NULL);

        if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
        {
            rep.AddMember(ndSpeed, 5);
        }
        else
        {
            rep.AddMember(ndSpeed, 7);
        }

        
        rep.AddMember(ndWatchModeTime, u8WatchModetime);
        rep.AddMember(ndWatchModeMode, u8WatchModeMode);
        if (u8WatchModeMode == PTZ_WATCH_LINE_SCAN)
        {
            
            rep.AddMember(ndWatchLineScarNum, u32Watch_Mode_Num);
        }
        else
        {
            rep.AddMember(ndWatchModeNum, u32Watch_Mode_Num);
        }

        
        rep.AddMember(ndLineScanArea, u8LineScanArea);
        rep.AddMember(ndLineScanSpeed, u8LineScanSpeed);

        
        rep.AddMember(ndTraceInterval, u8Trace_Interval);
        rep.AddMember(ndTraceNumber, u8Trace_State);
        hl::json::document jsdocobjParam;

        
        hl::json::Value TracePointArrayObj(hl::json::kArrayType);
        rep.AddMember(tracePresetArray, ndPresettmpobj, TracePointArrayObj, NULL);
        for (size_t i = 0; i < 4; ++i)
        {
            hl::json::Value arrTracePoint;
            arrTracePoint.SetArray();
            for (size_t j = 0; j < 32; ++j)
            {
                
                hl::json::Value objTracePoint(hl::json::kObjectType);

                if (pstDomeParam->stDomeTourParam.u8Trace[i][j] != 0)
                {
                    
                    rep.AddMember(ndPresetPointIndex, pstDomeParam->stDomeTourParam.u8Trace[i][j], &objTracePoint);
                    rep.AddMember(ndTraceScanSpeed, pstDomeParam->stDomeTourParam.u8TraceSpeed[i][j], &objTracePoint);
                    rep.AddMember(ndTraceInterval, pstDomeParam->stDomeTourParam.u8TracePointInterval[i][j], &objTracePoint);

                    
                    rep.AddMember(ndPresettmpobj, objTracePoint, &arrTracePoint);
                }
            }

            rep.AddMember(tracePresetArray, ndPresettmpobj, arrTracePoint, NULL);
        }

        
        hl::json::Value arrPattern_Track(hl::json::kArrayType);
        for (size_t i = 0; i < 4; ++i)
        {
            if (pstDomeParam->stDomePatternScanParam.u8PatternTrack[i] == 0)
            {
                arrPattern_Track.PushBack(false, jsdocobjParam.GetAllocator());
            }
            else
            {
                arrPattern_Track.PushBack(true, jsdocobjParam.GetAllocator());
            }
        }
        rep.AddMember(ndPatternTraceArray, arrPattern_Track);
        rep.AddMember(ndpatternNumber, u8Pattern_State);

        
        rep.AddMember(ndCurrentCruiseMode, pHkPtzParam->currentCruiseMode);
        // CIntfDomeManage::Instance()->CtrPtzMode(PTZ_REFRESH_INFOR, &PtzCtrlInfo);
    }

    void action_set_domeControl(const int chn, const std::string &sid, AutoReply &rep)
    {
        using namespace domePageApiNodeSpace;
        domePageApiHandle::PtzParmOpera::Instance()->Access().readyNeedParm();
        RS_S8 ctlPresetuserName[64] = {0};
        // const RS_S32 s32ActualSpeed[11] = {1, 1, 2, 7, 10, 15, 20, 32, 45, 50, 64};
        RS_S32 ret = -1;
        RS_S32 ctlSpeed = 5;
        RS_S32 ctlPresetNo = 0, ctlCmd = 0;
        RS_S32 cruiseTime = 0;
        RS_S32 nValue = 0;
        RS_S32 ctlState = 0; 

        RS_U32 u32ZoomMaxPos = 0, u32FocusMaxPos = 0;
        MainThread::Instance()->GetAutoFocusMax(chn, &u32ZoomMaxPos, &u32FocusMaxPos);
        ApiRangeNode<int> ndZoomSliderNum("zoom_slider", 0, u32ZoomMaxPos);
        ApiRangeNode<int> ndFocusSliderNum("focus_slider", 0, u32FocusMaxPos);

        auto ndptzCmd = getApiFixedNodeDomePTCmd();
        string Transfer;
        IpcSysJsonPara::DomeParam_t stDomeParam, stDomeParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
        rs_memcpy_s(&stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t), &stDomeParam, sizeof(IpcSysJsonPara::DomeParam_t));
        DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
        /* rsprivate ：
                            RS_S32 s32Param2 	= rsptz->flag;
                            RS_S32 s32Index 	= rsptz->SpeedOrIndex;
                            S32 s32Speed = s32Index;
        */

        PtzCtrlInfo.chNo = chn;
        if (rep.FindMember(ndptzCmd, nValue))
        {
            ctlCmd = nValue;
            pSessionManage()->setPtzCtrlCommand(chn, sid, ctlCmd);
        }

        if (ctlCmd == 0 || ctlCmd == PTZ_Count)
        {
            return rep.SetRespond(0, "The request command error!");
        }

        if (rep.FindMember(ndSpeed, nValue))
        {
            /*PTZ_CTRL_CMD_E*/
            ctlSpeed = nValue;
            PtzCtrlInfo.SpeedOrIndex = RangeMap(ctlSpeed, 1, 10, 1, 100); // s32ActualSpeed[ctlSpeed-1];
        }
        else
        {
            PtzCtrlInfo.SpeedOrIndex = 15;
        }

        if (rep.FindMember(ndState, nValue))
        {
            ctlState = nValue;
            DEBUG("ctlState = %d", ctlState);
        }

        auto searchInterrupt = InterruptCmdSET.find(static_cast<DOME_HTTPAPI_CTRLCMD_E>(ctlCmd));
        if (searchInterrupt != InterruptCmdSET.end())
        {
            
            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                
                switch (ctlCmd)
                {
                case DOME_HTTPAPI_CTRL_TOUR_START:
                case DOME_HTTPAPI_CTRL_PATTERN_START:
                case DOME_HTTPAPI_CTRL_CMD_LINESCANSMALLRAD:
                {
                    CIntfDomeManage::Instance()->SetScheduledTasksInterruptFlag(1); 
                    break;
                }
                case DOME_HTTPAPI_CTRL_TOUR_STOP:
                case DOME_HTTPAPI_CTRL_PATTERN_STOP:
                case DOME_HTTPAPI_CTRL_CMD_LINESCANBIGRAD:
                case DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART:
                {
                    CIntfDomeManage::Instance()->SetScheduledTasksInterruptFlag(2); 
                    break;
                }
                default:
                {
                    DEBUG("Msg:%d unhandle!!", ctlCmd);
                    break;
                }
                }
            }
            
            
            
            using namespace domePageApiHandle::api_domecruise;
            using namespace domePageApiHandle::api_domewatch;
            if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_SETPRESET || ctlCmd == DOME_HTTPAPI_CTRL_PRESETPOINT_CHANGENAME || ctlCmd == DOME_HTTPAPI_CTRL_CMD_CLEARPRESET ||
                ctlCmd == DOME_HTTPAPI_CTRL_TOUR_START || ctlCmd == DOME_HTTPAPI_CTRL_TOUR_STOP || ctlCmd == DOME_HTTPAPI_CTRL_CMD_CRUISE || ctlCmd == DOME_HTTPAPI_CTRL_TOUR_SAVE) 
            {
                ret = api_domeCruiseHandlePrsetMode(rep, stDomeParam, PtzCtrlInfo, ctlCmd, ctlState);
            }
            else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_AUTOSCAN || ctlCmd == DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_START || ctlCmd == DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_STOP)
            {
                ret = api_domeCruiseHandleDefuatMode(rep, PtzCtrlInfo, ctlCmd, ctlState);
            }
            else if (ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_RECORD_START || ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP || ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_START || ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_STOP || ctlCmd == DOME_HTTPAPI_CTRL_PATTERN_DELETE)
            {
                ret = api_domeCruiseHandlePatternMode(rep, stDomeParam, PtzCtrlInfo, ctlCmd);
            }
            else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_LINESCANSETA || ctlCmd == DOME_HTTPAPI_CTRL_CMD_LINESCANSETB || ctlCmd == DOME_HTTPAPI_CTRL_CMD_LINESCANSMALLRAD || ctlCmd == DOME_HTTPAPI_CTRL_CMD_LINESCANBIGRAD || ctlCmd == DOME_HTTPAPI_CTRL_LINESCAN_SAVE)
            {
                ret = api_domeCruiseHandleLinescanMode(rep, stDomeParam, PtzCtrlInfo, ctlCmd);
            }
            else if (ctlCmd == DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART || ctlCmd == DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP || ctlCmd == DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART || ctlCmd == DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP || ctlCmd == DOME_HTTPAPI_CTRL_WATCHPOINT_ADD || ctlCmd == DOME_HTTPAPI_CTRL_WATCHMODE_SAVE)
            {
                ret = api_domeWatchHandle(rep, stDomeParam, PtzCtrlInfo, ctlCmd);
            }
            else
            {
                DEBUG("PtzCheckParam error or PtzOperation failed! \n");
            }
        }
        else
        {
            using namespace domePageApiHandle;
            auto searchProcess = ProcessCmdSET.find(static_cast<DOME_HTTPAPI_CTRLCMD_E>(ctlCmd));
            if ((ctlState == 1) && searchProcess == ProcessCmdSET.end())
            {
                if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_ZOOMIN || ctlCmd == DOME_HTTPAPI_CTRL_CMD_ZOOMOUT)
                {
                    if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                    {
                        ctlCmd = DOME_HTTPAPI_CTRL_CTRLENS_FOCUS_ZOOMSTOP;
                    }
                    else
                    {
                        ctlCmd = DOME_HTTPAPI_CTRL_STOP;
                    }
                    PtzCtrlInfo.flag = 2;
                    if (rep.FindMember(ndZoomStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_FOCUSNEAR || ctlCmd == DOME_HTTPAPI_CTRL_CMD_FOCUSFAR)
                {
                    if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                    {
                        ctlCmd = DOME_HTTPAPI_CTRL_CTRLENS_FOCUS_FOCUSSTOP;
                    }
                    else
                    {
                        ctlCmd = DOME_HTTPAPI_CTRL_STOP;
                    }
                    PtzCtrlInfo.flag = 2;
                    if (rep.FindMember(ndFocusStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_IRISOPEN)
                {
                    PtzCtrlInfo.flag = PTZ_CTRL_STOP;
                    if (rep.FindMember(ndFocusStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    ctlCmd = DOME_HTTPAPI_CTRL_CMD_IRISSTOP;
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_IRISCLOSE)
                {
                    PtzCtrlInfo.flag = PTZ_CTRL_STOP;
                    if (rep.FindMember(ndFocusStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    ctlCmd = DOME_HTTPAPI_CTRL_CMD_IRISSTOP;
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_3D_POSITION || ctlCmd == DOME_HTTPAPI_CTRL_QUICKUSE_3DPOSITION)
                {
                    
                    if (rep.FindMember(ndposition_x1, nValue))
                    {
                        PtzCtrlInfo.x = nValue;
                    }
                    if (rep.FindMember(ndposition_y1, nValue))
                    {
                        PtzCtrlInfo.y = nValue;
                    }
                    if (rep.FindMember(ndposition_x2, nValue))
                    {
                        PtzCtrlInfo.w = nValue;
                    }
                    if (rep.FindMember(ndposition_y2, nValue))
                    {
                        PtzCtrlInfo.h = nValue;
                    }
                }
                else if (ctlCmd == DOME_HTTPAPI_CTRL_QUICKUSE_MANUALHUMANTRACE)
                {
                    int x = 0, y = 0, w = 0, h = 0;
                    if (rep.FindMember(ndposition_x1, nValue))
                        x = nValue;
                    if (rep.FindMember(ndposition_y1, nValue))
                        y = nValue;
                    if (rep.FindMember(ndposition_x2, nValue))
                        w = nValue;
                    if (rep.FindMember(ndposition_y2, nValue))
                        h = nValue;

                    CIntfDomeManage::Instance()->CtrCancelTrackMode();
                    if (x != w || y != h)
                    {
                        CIntfDomeManage::Instance()->CtrManualTrackMode(x, y, w, h);
                    }
                    ret = 0;
                }
                else
                {
                    ctlCmd = DOME_HTTPAPI_CTRL_STOP;
                }
            }
            else
            {
                switch (ctlCmd)
                {
                case DOME_HTTPAPI_CTRL_CMD_UP:
                case DOME_HTTPAPI_CTRL_CMD_DOWN:
                case DOME_HTTPAPI_CTRL_CMD_LEFT:
                case DOME_HTTPAPI_CTRL_CMD_RIGHT:
                case DOME_HTTPAPI_CTRL_CMD_UPLEFT:
                case DOME_HTTPAPI_CTRL_CMD_UPRIGHT:
                case DOME_HTTPAPI_CTRL_CMD_DOWNLEFT:
                case DOME_HTTPAPI_CTRL_CMD_DOWNRIGHT:
                {
                    PtzCtrlInfo.flag = ctlState;
                    if (PtzCtrlInfo.flag != PTZ_CTRL_START)
                    {
                        ctlCmd = DOME_HTTPAPI_CTRL_STOP;
                    }
                    break;
                }
                case DOME_HTTPAPI_CTRL_CMD_ZOOMIN:
                case DOME_HTTPAPI_CTRL_CMD_ZOOMOUT:
                case DOME_HTTPAPI_CTRL_CMD_FOCUSNEAR:
                case DOME_HTTPAPI_CTRL_CMD_FOCUSFAR:
                {
                    if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_ZOOMOUT || ctlCmd == DOME_HTTPAPI_CTRL_CMD_FOCUSFAR)
                    {
                        PtzCtrlInfo.flag = 0;
                    }
                    else
                    {
                        PtzCtrlInfo.flag = 1;
                    }

                    if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_ZOOMIN || ctlCmd == DOME_HTTPAPI_CTRL_CMD_ZOOMOUT)
                    {
                        if (rep.FindMember(ndZoomStep, nValue))
                        {
                            PtzCtrlInfo.SpeedOrIndex = nValue;
                        }

                        if (PtzCtrlInfo.flag == 0)
                        {
                            ctlCmd = DOME_HTTPAPI_CTRL_ZOOMOUT;
                        }
                        else if (PtzCtrlInfo.flag == 1)
                        {
                            ctlCmd = DOME_HTTPAPI_CTRL_ZOOMIN;
                        }
                    }
                    else if (ctlCmd == DOME_HTTPAPI_CTRL_CMD_FOCUSNEAR || ctlCmd == DOME_HTTPAPI_CTRL_CMD_FOCUSFAR)
                    {

                        if (rep.FindMember(ndFocusStep, nValue))
                        {
                            PtzCtrlInfo.SpeedOrIndex = nValue;
                        }

                        if (PtzCtrlInfo.flag == 0)
                        {
                            ctlCmd = DOME_HTTPAPI_CTRL_FOCUSNEAR;
                        }
                        else if (PtzCtrlInfo.flag == 1)
                        {
                            ctlCmd = DOME_HTTPAPI_CTRL_FOCUSFAR;
                        }
                    }
                    break;
                }
                case DOME_HTTPAPI_CTRL_CMD_IRISOPEN:
                {
                    ctlCmd = DOME_HTTPAPI_CTRL_IRISOPEN;
                    break;
                }
                case DOME_HTTPAPI_CTRL_CMD_IRISCLOSE:
                {
                    ctlCmd = DOME_HTTPAPI_CTRL_IRISCLOSE;
                    break;
                }
                /* case PTZ_ZOOM_MOVE:
                    ctlCmd = PTZ_ZOOM_MOVE;
                    break;
                case PTZ_FOCUS_MOVE:
                    ctlCmd = PTZ_FOCUS_MOVE;
                    break; */
                // case PTZ_AUTO_FOCUS:  rspri no use onvif
                //     ctlCmd = PTZ_AUTO_FOCUS;
                //     break;
                case DOME_HTTPAPI_CTRL_QUICKUSE_AUTOFOCUS:
                    ctlCmd = DOME_HTTPAPI_CTRL_QUICKUSE_AUTOFOCUS;
                    break;
                // case PTZ_REFRESH_INFOR:
                //     ctlCmd = PTZ_REFRESH_INFOR; 	//refresh
                //     break;
                case DOME_HTTPAPI_CTRL_QUICKUSE_LENSRESET:
                {
                    ctlCmd = DOME_HTTPAPI_CTRL_QUICKUSE_LENSRESET;
                    break;
                }
                case DOME_HTTPAPI_CTRL_CMD_DEFAULT:
                case DOME_HTTPAPI_CTRL_QUICKUSE_PTZRESET:
                {
                    ctlCmd = DOME_HTTPAPI_CTRL_CMD_DEFAULT; // default
                    for (int i = 0; i < 256; ++i)
                    {
                        pPtzScheduleParam.RecoverPtzFlag = 0;
                        pPtzScheduleParam.TourRecoverflag = 0;
                        pPtzParam.preset_point[i].time_interval = 0;
                        pPtzParam.preset_point[i].PresetBusy = 0;
                        rs_memset_s(pPtzParam.preset_point[i].name, sizeof(pPtzParam.preset_point[i].name), 0, sizeof(pPtzParam.preset_point[i].name));
                        rs_memset_s(pPtzParam.preset_point[i].token, sizeof(pPtzParam.preset_point[i].token), 0, sizeof(pPtzParam.preset_point[i].token));
                        rs_sprintf_s(pPtzParam.preset_point[i].token, sizeof(pPtzParam.preset_point[i].token), "%d", i + 1);
                        pPtzParam.preset_point[i].panPos = 0;
                        pPtzParam.preset_point[i].tiltPos = 0;
                        pPtzParam.preset_point[i].zoomPos = 0;
                        pPtzParam.preset_point[i].focusPos = 0;
                    }
                    pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PTZ);
                    SAVE_JSON_PARAME(pIpcJParmManage(), SAVE_PARAM_ALL, NULL);
                    CIntfDomeManage::Instance()->CtrCancelTrackMode(); 
                    break;
                }
                case DOME_HTTPAPI_CTRL_ZOOM_POSITION:
                    ctlCmd = DOME_HTTPAPI_CTRL_ZOOM_POSITION; 
                    if (rep.FindMember(ndZoomSliderNum, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    break;
                case DOME_HTTPAPI_CTRL_FOCUS_POSITION:
                    ctlCmd = DOME_HTTPAPI_CTRL_FOCUS_POSITION; 
                    if (rep.FindMember(ndFocusSliderNum, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    break;
                case DOME_HTTPAPI_CTRL_CMD_CALLPRESET:
                {
                    if (rep.FindMember(ndPresetIndex, nValue))
                    {
                        ctlPresetNo = nValue;
                    }

                    PtzCtrlInfo.flag = 0;
                    PtzCtrlInfo.SpeedOrIndex = ctlPresetNo; 
                    if (pPtzParam.preset_point[PtzCtrlInfo.SpeedOrIndex - 1].PresetBusy == 1)
                    {
                        ctlCmd = DOME_HTTPAPI_CTRL_CMD_CALLPRESET;
                        if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
                        {
                            PtzCtrlInfo.panPos = pPtzParam.preset_point[PtzCtrlInfo.SpeedOrIndex - 1].panPos;
                            PtzCtrlInfo.tiltPos = pPtzParam.preset_point[PtzCtrlInfo.SpeedOrIndex - 1].tiltPos;
                            PtzCtrlInfo.zoomPos = pPtzParam.preset_point[PtzCtrlInfo.SpeedOrIndex - 1].zoomPos;
                            PtzCtrlInfo.focusPos = pPtzParam.preset_point[PtzCtrlInfo.SpeedOrIndex - 1].focusPos;
                        }
                    }
                    else
                    {
                        ctlCmd = DOME_HTTPAPI_CTRL_Count; // skip
                    }
                    break;
                }
                case DOME_HTTPAPI_CTRL_PRIVATE_PRESET:
                {
                    
                    int s32IntelligentPage = -1;
                    const IpcSysJsonPara::PDFDCCParam_t *pstFDParam = NULL;
                    GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
                    const IpcSysJsonPara::PDFDCCParam_t *pstPDParam = NULL;
                    GetStructPtrM(pstPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
                    if (rep.FindMember(ndIntelligentPage, nValue))
                    {
                        s32IntelligentPage = nValue;
                    }
                    if (rep.FindMember(ndPresetPointIndex, nValue))
                    {
                        ctlPresetNo = nValue;
                    }

                    PtzCtrlInfo.curiseMode = 0x02; 
                    if (ctlPresetNo > 0 && ctlPresetNo < 5)
                    {
                        
                        if (s32IntelligentPage == 0 && pstFDParam->ChnSwitch && (pstFDParam->pdfd.RuleKind == 1 || (pstFDParam->Scene == 1 && pstFDParam->pdfd.RuleKind == 0)))
                        {
                            // fd
                            if (stDomeParam.stDomePrivateParam.stPrivate_point[19 + ctlPresetNo].PresetBusy)
                            {
                                PtzCtrlInfo.SpeedOrIndex = 20 + ctlPresetNo; 
                            }
                            else
                            {
                                
                                ctlCmd = DOME_HTTPAPI_CTRL_NO_OPERATION;
                            }
                        }
                        else if (s32IntelligentPage == 1 && pstPDParam->ChnSwitch && pstPDParam->Scene == 1)
                        {
                            // pd vd
                            if (stDomeParam.stDomePrivateParam.stPrivate_point[19 + ctlPresetNo + 4].PresetBusy)
                            {
                                PtzCtrlInfo.SpeedOrIndex = 20 + ctlPresetNo + 4; 
                            }
                            else
                            {
                                
                                ctlCmd = DOME_HTTPAPI_CTRL_NO_OPERATION;
                            }
                        }
                        else
                        {
                            
                            ctlCmd = DOME_HTTPAPI_CTRL_NO_OPERATION;
                        }
                    }
                    else
                    {
                        
                        ctlCmd = DOME_HTTPAPI_CTRL_NO_OPERATION;
                    }
                    break;
                }
                case DOME_HTTPAPI_CTRL_CMD_AUXILIART_OPEN:
                case DOME_HTTPAPI_CTRL_CMD_AUXILIART_CLOSE:
                default:
                {
                    DEBUG("Msg:%d unhandle!!", ctlCmd);
                    break;
                }
                }
            }

            
            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                switch (ctlCmd)
                {
                case DOME_HTTPAPI_CTRL_CMD_UP:
                case DOME_HTTPAPI_CTRL_CMD_DOWN:
                case DOME_HTTPAPI_CTRL_CMD_LEFT:
                case DOME_HTTPAPI_CTRL_CMD_RIGHT:
                case DOME_HTTPAPI_CTRL_CMD_UPLEFT:
                case DOME_HTTPAPI_CTRL_CMD_UPRIGHT:
                case DOME_HTTPAPI_CTRL_CMD_DOWNLEFT:
                case DOME_HTTPAPI_CTRL_CMD_DOWNRIGHT:
                case DOME_HTTPAPI_CTRL_ZOOMIN:
                case DOME_HTTPAPI_CTRL_ZOOMOUT:
                case DOME_HTTPAPI_CTRL_FOCUSNEAR:
                case DOME_HTTPAPI_CTRL_FOCUSFAR:
                {
                    CIntfDomeManage::Instance()->SetScheduledTasksInterruptFlag(1); 
                    break;
                }
                case DOME_HTTPAPI_CTRL_STOP:
                case DOME_HTTPAPI_CTRL_CMD_CALLPRESET:
                case DOME_HTTPAPI_CTRL_QUICKUSE_3DPOSITION:
                {
                    CIntfDomeManage::Instance()->SetScheduledTasksInterruptFlag(2); 
                    break;
                }
                default:
                {
                    DEBUG("Msg:%d unhandle!!", ctlCmd);
                    break;
                }
                }
            }

            if (DOME_HTTPAPI_CTRL_QUICKUSE_MANUALHUMANTRACE != ctlCmd)
            {
                if (ctlCmd == DOME_HTTPAPI_CTRL_STOP || ctlCmd == DOME_HTTPAPI_CTRL_CMD_CALLPRESET || ctlCmd == DOME_HTTPAPI_CTRL_CLEARPRESET || ctlCmd == DOME_HTTPAPI_CTRL_PRIVATE_PRESET)
                {
                    if (pPtzParam.currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
                    {
                        pPtzParam.flagWatchBreak = 1;
                        CIntfDomeManage::Instance()->CtrlDomeWatchMode(break_watchmode);
                    }
                    else
                    {
                        
                        pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                        pPtzScheduleParam.RecoverPtzFlag = 0; 
                    }
                }
                ret = CIntfDomeManage::Instance()->CtrPtzMode(static_cast<DOME_HTTPAPI_CTRLCMD_E>(ctlCmd), &PtzCtrlInfo);
            }
        }

        // domePageApiHandle::useNeedParm();
        domePageApiHandle::PtzParmOpera::Instance()->Access().useNeedParm(); 
        if (ret == 0)
        {
            if (ctlCmd != DOME_HTTPAPI_CTRL_CMD_DEFAULT && ctlCmd != DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART)
            {
                if (0 != memcmp(&stDomeParam, &stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t)))
                {
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);

                    if (0 != memcmp(stDomeParam.stDomeTourParam.u8Trace, stDomeParamBp.stDomeTourParam.u8Trace, sizeof(stDomeParam.stDomeTourParam.u8Trace)))
                    {
#ifdef __RS_DOME__
                        OnvifParamAdpter::Instance()->updatePresetTour();
#endif
                    }
                }
            }
            return rep.SetRespond(1);
        }
        return rep.SetRespond(0);
    }

    void action_domeControl(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        using namespace domePageApiNodeSpace;
        initPageApiNodeSpace();

        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        auto ndptzCmd = getApiFixedNodeDomePTCmd();
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::canCtrlPtz(atoi(user_name.c_str()), -1))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        if (type == ACTION_RANGE)
        {
            int nValue = 0;
            if (rep.FindMember(ndChannel, nValue))
            {
                rep.AddMember(ndChannel, nValue);
            }

            
            rep.AddMember(ndPtzVersion, 2);

            rep.AddMemberRange(ndShowZoom);      
            rep.AddMemberRange(ndShowFocus);     
            rep.AddMemberRange(ndDirectionCont); 
            rep.AddMemberRange(ndShowIris);      
            if (!pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
            {
                hl::json::document &repDoc = rep.GetDoc();
                hl::json::Value &repData = rep.GetData();
                hl::json::Value &irisMinus = repData["iris_minus_add"];
                printJson(irisMinus);
                irisMinus.AddMember("disable", true, repDoc.GetAllocator()); 
            }
            rep.AddMemberRange(ndAdvancedMode); 
            rep.AddMemberRange(ndSpeed);
            rep.AddMemberRange(ndPresetIndex);
            hl::json::Value &point = rep.AddMemberRange(ndPresetPoint);
            rep.AddItemsMemberRange(ndCruiseTime, &point);
            rep.AddMemberRange(ndPointCruiseTime);
            ndTraceInterval.SetDefaultValue(20);
            rep.AddMemberRange(ndTraceInterval, NULL, "", "", AutoReply::MODE_R, true, true);

            rep.AddMemberRange(ndposition_x1); // 3d ptz x1
            rep.AddMemberRange(ndposition_y1); // 3d ptz y1
            rep.AddMemberRange(ndposition_x2); // 3d ptz x2
            rep.AddMemberRange(ndposition_y2); // 3d ptz y2
            rep.AddMemberRange(ndBeltTimesUse);
            if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
            {
                rep.AddMemberRange(ndPonintTimesUse);
            }
            rep.AddMemberRange(ndQuickUse); 

            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                rep.AddMemberRange(ndPtzCloseDigitalZoom); 
            }

            hl::json::Value &pointobj = rep.AddMemberRange(ndPresetPointObj);
            for (int i = 0; i < 1; i++)
            {
                hl::json::Value objChn(rapidjson::kObjectType);

                // rep.AddMember(ndChannel, i, &objChn);
                // rep.AddMemberRange(ndInfo, &objInfo, describe_info);
                rep.AddMemberRange(ndPresetPointIndex, &objChn);
                rep.AddMemberRange(ndPresetPointName, &objChn);
                rep.AddMemberRange(ndPointPointStatus, &objChn);
                rep.AddItemsMemberRange(objChn, &pointobj);
            }
            ndWatchModeTime.SetDefaultValue(20);
            rep.AddMemberRange(ndWatchModeTime, NULL, "", "", AutoReply::MODE_R, true, true);
            rep.AddMemberRange(ndWatchModeMode);
            rep.AddMemberRange(ndLineScanArea);
            rep.AddMemberRange(ndLineScanSpeed);
            rep.AddMemberRange(ndCurrentCruiseMode);
            rep.AddMemberRange(ndIsctl);
            rep.AddMemberRange(ndState);
            rep.AddMemberRange(ndptzCmd);
            ndTraceScanSpeed.SetDefaultValue(3);
            rep.AddMemberRange(ndTraceScanSpeed, NULL, "", "", AutoReply::MODE_R, true, true);
        }
        else if (type == ACTION_GET)
        {
            action_get_domeControl(rep);
        }
        else if (type == ACTION_SET)
        {
            int chn = -1;
            if (rep.FindMember(ndChannel, chn))
            {
                if (!UserManage::canCtrlPtz(atoi(user_name.c_str()), chn))
                {
                    return rep.SetRespond(0, "No permission!", "no_permission");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request channel number error!");
            }

            action_set_domeControl(chn, sid, rep);
        }
    }
#endif

    ApiFixedNode<string, 62> &getApiFixedNodeDfPTCmd()
    {
        static ApiFixedNode<string, 62> ndptzCmd("cmd");
        ndptzCmd.AddValue("Ptz_Cmd_Up", PTZ_CMD_UP);
        ndptzCmd.AddValue("Ptz_Cmd_Down", PTZ_CMD_DOWN);
        ndptzCmd.AddValue("Ptz_Cmd_Left", PTZ_CMD_LEFT);
        ndptzCmd.AddValue("Ptz_Cmd_Right", PTZ_CMD_RIGHT);
        ndptzCmd.AddValue("Ptz_Cmd_UpLeft", PTZ_CMD_UPLEFT);
        ndptzCmd.AddValue("Ptz_Cmd_UpRight", PTZ_CMD_UPRIGHT);
        ndptzCmd.AddValue("Ptz_Cmd_DownLeft", PTZ_CMD_DOWNLEFT);
        ndptzCmd.AddValue("Ptz_Cmd_DownRight", PTZ_CMD_DOWNRIGHT);
        ndptzCmd.AddValue("Ptz_Cmd_ZoomAdd", PTZ_CMD_ZOOMIN);
        ndptzCmd.AddValue("Ptz_Cmd_ZoomMinus", PTZ_CMD_ZOOMOUT);
        ndptzCmd.AddValue("Ptz_Cmd_FocusAdd", PTZ_CMD_FOCUSNEAR);
        ndptzCmd.AddValue("Ptz_Cmd_FocusMinus", PTZ_CMD_FOCUSFAR);
        ndptzCmd.AddValue("Ptz_Cmd_IrisAdd", PTZ_CMD_IRISOPEN);
        ndptzCmd.AddValue("Ptz_Cmd_IrisMinus", PTZ_CMD_IRISCLOSE);
        ndptzCmd.AddValue("Ptz_Cmd_CircleCenter", PTZ_CMD_AUTOSCAN);
        ndptzCmd.AddValue("Ptz_Cmd_Cruise", PTZ_CMD_CRUISE);
        ndptzCmd.AddValue("Ptz_Cmd_AddPreset", PTZ_CMD_SETPRESET);
        ndptzCmd.AddValue("Ptz_Cmd_ClearPreset", PTZ_CMD_CLEARPRESET);
        ndptzCmd.AddValue("Ptz_Cmd_CallPreset", PTZ_CMD_CALLPRESET);
        ndptzCmd.AddValue("Ptz_Cmd_AuxiliartOpen", PTZ_CMD_AUXILIART_OPEN);
        ndptzCmd.AddValue("Ptz_Cmd_AuxiliartClose", PTZ_CMD_AUXILIART_CLOSE);
        ndptzCmd.AddValue("Ptz_Cmd_LockFocus", PTZ_CMD_LOCKFOCUS);
        ndptzCmd.AddValue("Ptz_LineScan_StartPoint", PTZ_CMD_LINESCANSETA);
        ndptzCmd.AddValue("Ptz_LineScan_EndPoint", PTZ_CMD_LINESCANSETB);
        ndptzCmd.AddValue("Ptz_Cmd_LineScanSetSpeed", PTZ_CMD_LINESCANSETSPEED);
        ndptzCmd.AddValue("Ptz_LineScan_CruiseStart", PTZ_CMD_LINESCANSMALLRAD);
        ndptzCmd.AddValue("Ptz_LineScan_CruiseStop", PTZ_CMD_LINESCANBIGRAD);
        ndptzCmd.AddValue("Ptz_Btn_Default", PTZ_CMD_DEFAULT);
        ndptzCmd.AddValue("Ptz_Zoom_Position", PTZ_ZOOM_POSITION);
        ndptzCmd.AddValue("Ptz_Focus_Position", PTZ_FOCUS_POSITION);
        ndptzCmd.AddValue("Ptz_Zoom_Move", PTZ_ZOOM_MOVE);
        ndptzCmd.AddValue("Ptz_Focus_Move", PTZ_FOCUS_MOVE);
        ndptzCmd.AddValue("Ptz_Btn_AutoFocus", PTZ_AUTO_FOCUS);
        ndptzCmd.AddValue("Ptz_AreaFocus", PTZ_AREA_FOCUS);
        ndptzCmd.AddValue("Ptz_Btn_Refresh", PTZ_REFRESH_INFOR);
        ndptzCmd.AddValue("Ptz_CalibRationSetting", PTZ_CALIBRATION_SETTING);
        ndptzCmd.AddValue("Ptz_Tour_Start", PTZ_TOUR_START);
        ndptzCmd.AddValue("Ptz_Tour_Stop", PTZ_TOUR_STOP);
        ndptzCmd.AddValue("Ptz_Pattern_CruiseStart", PTZ_PATTERN_START);
        ndptzCmd.AddValue("Ptz_Pattern_CruiseStop", PTZ_PATTERN_STOP);
        ndptzCmd.AddValue("Ptz_Pattern_RecordStart", PTZ_PATTERN_RECORD_START);
        ndptzCmd.AddValue("Ptz_Pattern_RecordStop", PTZ_PATTERN_RECORD_STOP);
        ndptzCmd.AddValue("Ptz_Net_Osd", PTZ_NET_OSD);
        ndptzCmd.AddValue("Ptz_3DPosition", PTZ_3D_POSITION);
        ndptzCmd.AddValue("Ptz_Light", PTZ_LIGHT);
        ndptzCmd.AddValue("Ptz_Rain", PTZ_RAIN);
        ndptzCmd.AddValue("Ptz_CalcpadNumSetting", PTZ_CALCPADNUM_SETTING);
        ndptzCmd.AddValue("Ptz_Cmd_NewSceneCalib", PTZ_CMD_NEWSCENECALIB);
        ndptzCmd.AddValue("Ptz_Privacy_Mode", PTZ_PRIVACYMODE);
        ndptzCmd.AddValue("Ptz_Trace_Mode", PTZ_TRACE_MODE);
        ndptzCmd.AddValue("Ptz_Cmd_DefCruise_Start", PTZ_CMD_DEFCRUISE_START);
        ndptzCmd.AddValue("Ptz_Cmd_DefCruise_Stop", PTZ_CMD_DEFCRUISE_STOP);
        ndptzCmd.AddValue("Ptz_WatchPoint_Add", PTZ_WATCHPOINT_ADD);
        ndptzCmd.AddValue("Ptz_PresetPoint_ChangeName", PTZ_PRESETPOINT_CHANGENAME);
        ndptzCmd.AddValue("Ptz_QuickUse_3DPosition", PTZ_QUICKUSE_3DPOSITION);
        ndptzCmd.AddValue("Ptz_QuickUse_AutoFocus", PTZ_QUICKUSE_AUTOFOCUS);
        ndptzCmd.AddValue("Ptz_QuickUse_PtzReset", PTZ_QUICKUSE_PTZRESET);
        ndptzCmd.AddValue("Ptz_QuickUse_WatchModeStart", PTZ_QUICKUSE_WATCHMODESTART);
        ndptzCmd.AddValue("Ptz_QuickUse_WatchModeStop", PTZ_QUICKUSE_WATCHMODESTOP);
        ndptzCmd.AddValue("Ptz_QuickUse_ManualHumanTrace", PTZ_QUICKUSE_MANUALHUMANTRACE);
        ndptzCmd.AddValue("Ptz_WatchMode_CruiseStart", PTZ_WATCHMODE_CRUISESTART);
        ndptzCmd.AddValue("Ptz_WatchMode_CruiseStop", PTZ_WATCHMODE_CRUISESTOP);
        return ndptzCmd;
    }

    ApiFixedNode<string, 68> &getApiFixedNodeDomePTCmd()
    {
        static ApiFixedNode<string, 68> nddomeptzCmd("cmd");
        nddomeptzCmd.AddValue("Ptz_Cmd_Up", DOME_HTTPAPI_CTRL_CMD_UP);
        nddomeptzCmd.AddValue("Ptz_Cmd_Down", DOME_HTTPAPI_CTRL_CMD_DOWN);
        nddomeptzCmd.AddValue("Ptz_Cmd_Left", DOME_HTTPAPI_CTRL_CMD_LEFT);
        nddomeptzCmd.AddValue("Ptz_Cmd_Right", DOME_HTTPAPI_CTRL_CMD_RIGHT);
        nddomeptzCmd.AddValue("Ptz_Cmd_UpLeft", DOME_HTTPAPI_CTRL_CMD_UPLEFT);
        nddomeptzCmd.AddValue("Ptz_Cmd_UpRight", DOME_HTTPAPI_CTRL_CMD_UPRIGHT);
        nddomeptzCmd.AddValue("Ptz_Cmd_DownLeft", DOME_HTTPAPI_CTRL_CMD_DOWNLEFT);
        nddomeptzCmd.AddValue("Ptz_Cmd_DownRight", DOME_HTTPAPI_CTRL_CMD_DOWNRIGHT);
        nddomeptzCmd.AddValue("Ptz_Cmd_ZoomAdd", DOME_HTTPAPI_CTRL_CMD_ZOOMIN);
        nddomeptzCmd.AddValue("Ptz_Cmd_ZoomMinus", DOME_HTTPAPI_CTRL_CMD_ZOOMOUT);
        nddomeptzCmd.AddValue("Ptz_Cmd_FocusAdd", DOME_HTTPAPI_CTRL_CMD_FOCUSNEAR);
        nddomeptzCmd.AddValue("Ptz_Cmd_FocusMinus", DOME_HTTPAPI_CTRL_CMD_FOCUSFAR);
        nddomeptzCmd.AddValue("Ptz_Cmd_IrisAdd", DOME_HTTPAPI_CTRL_CMD_IRISOPEN);
        nddomeptzCmd.AddValue("Ptz_Cmd_IrisMinus", DOME_HTTPAPI_CTRL_CMD_IRISCLOSE);
        nddomeptzCmd.AddValue("Ptz_Cmd_CircleCenter", DOME_HTTPAPI_CTRL_CMD_AUTOSCAN);
        nddomeptzCmd.AddValue("Ptz_Cmd_Cruise", DOME_HTTPAPI_CTRL_CMD_CRUISE);
        nddomeptzCmd.AddValue("Ptz_Cmd_AddPreset", DOME_HTTPAPI_CTRL_CMD_SETPRESET);
        nddomeptzCmd.AddValue("Ptz_Cmd_ClearPreset", DOME_HTTPAPI_CTRL_CMD_CLEARPRESET);
        nddomeptzCmd.AddValue("Ptz_Cmd_CallPreset", DOME_HTTPAPI_CTRL_CMD_CALLPRESET);
        nddomeptzCmd.AddValue("Ptz_Cmd_AuxiliartOpen", DOME_HTTPAPI_CTRL_CMD_AUXILIART_OPEN);
        nddomeptzCmd.AddValue("Ptz_Cmd_AuxiliartClose", DOME_HTTPAPI_CTRL_CMD_AUXILIART_CLOSE);
        nddomeptzCmd.AddValue("Ptz_Cmd_LockFocus", DOME_HTTPAPI_CTRL_CMD_LOCKFOCUS);
        nddomeptzCmd.AddValue("Ptz_LineScan_StartPoint", DOME_HTTPAPI_CTRL_CMD_LINESCANSETA);
        nddomeptzCmd.AddValue("Ptz_LineScan_EndPoint", DOME_HTTPAPI_CTRL_CMD_LINESCANSETB);
        nddomeptzCmd.AddValue("Ptz_Cmd_LineScanSetSpeed", DOME_HTTPAPI_CTRL_CMD_LINESCANSETSPEED);
        nddomeptzCmd.AddValue("Ptz_LineScan_CruiseStart", DOME_HTTPAPI_CTRL_CMD_LINESCANSMALLRAD);
        nddomeptzCmd.AddValue("Ptz_LineScan_CruiseStop", DOME_HTTPAPI_CTRL_CMD_LINESCANBIGRAD);
        nddomeptzCmd.AddValue("Ptz_Btn_Default", DOME_HTTPAPI_CTRL_CMD_DEFAULT);
        nddomeptzCmd.AddValue("Ptz_Zoom_Position", DOME_HTTPAPI_CTRL_ZOOM_POSITION);
        nddomeptzCmd.AddValue("Ptz_Focus_Position", DOME_HTTPAPI_CTRL_FOCUS_POSITION);
        nddomeptzCmd.AddValue("Ptz_Zoom_Move", DOME_HTTPAPI_CTRL_ZOOM_MOVE);
        nddomeptzCmd.AddValue("Ptz_Focus_Move", DOME_HTTPAPI_CTRL_FOCUS_MOVE);
        nddomeptzCmd.AddValue("Ptz_Btn_AutoFocus", DOME_HTTPAPI_CTRL_AUTO_FOCUS);
        nddomeptzCmd.AddValue("Ptz_AreaFocus", DOME_HTTPAPI_CTRL_AREA_FOCUS);
        nddomeptzCmd.AddValue("Ptz_Btn_Refresh", DOME_HTTPAPI_CTRL_REFRESH_INFOR);
        nddomeptzCmd.AddValue("Ptz_CalibRationSetting", DOME_HTTPAPI_CTRL_CALIBRATION_SETTING);
        nddomeptzCmd.AddValue("Ptz_Tour_Start", DOME_HTTPAPI_CTRL_TOUR_START);
        nddomeptzCmd.AddValue("Ptz_Tour_Stop", DOME_HTTPAPI_CTRL_TOUR_STOP);
        nddomeptzCmd.AddValue("Ptz_Pattern_CruiseStart", DOME_HTTPAPI_CTRL_PATTERN_START);
        nddomeptzCmd.AddValue("Ptz_Pattern_CruiseStop", DOME_HTTPAPI_CTRL_PATTERN_STOP);
        nddomeptzCmd.AddValue("Ptz_Pattern_RecordStart", DOME_HTTPAPI_CTRL_PATTERN_RECORD_START);
        nddomeptzCmd.AddValue("Ptz_Pattern_RecordStop", DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP);
        nddomeptzCmd.AddValue("Ptz_Net_Osd", DOME_HTTPAPI_CTRL_NET_OSD);
        nddomeptzCmd.AddValue("Ptz_3DPosition", DOME_HTTPAPI_CTRL_3D_POSITION);
        nddomeptzCmd.AddValue("Ptz_Light", DOME_HTTPAPI_CTRL_LIGHT);
        nddomeptzCmd.AddValue("Ptz_Rain", DOME_HTTPAPI_CTRL_RAIN);
        nddomeptzCmd.AddValue("Ptz_CalcpadNumSetting", DOME_HTTPAPI_CTRL_CALCPADNUM_SETTING);
        nddomeptzCmd.AddValue("Ptz_Cmd_NewSceneCalib", DOME_HTTPAPI_CTRL_CMD_NEWSCENECALIB);
        nddomeptzCmd.AddValue("Ptz_Privacy_Mode", DOME_HTTPAPI_CTRL_PRIVACYMODE);
        nddomeptzCmd.AddValue("Ptz_Trace_Mode", DOME_HTTPAPI_CTRL_TRACE_MODE);
        nddomeptzCmd.AddValue("Ptz_Cmd_DefCruise_Start", DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_START);
        nddomeptzCmd.AddValue("Ptz_Cmd_DefCruise_Stop", DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_STOP);
        nddomeptzCmd.AddValue("Ptz_WatchPoint_Add", DOME_HTTPAPI_CTRL_WATCHPOINT_ADD);
        nddomeptzCmd.AddValue("Ptz_PresetPoint_ChangeName", DOME_HTTPAPI_CTRL_PRESETPOINT_CHANGENAME);
        nddomeptzCmd.AddValue("Ptz_QuickUse_3DPosition", DOME_HTTPAPI_CTRL_QUICKUSE_3DPOSITION);
        nddomeptzCmd.AddValue("Ptz_QuickUse_AutoFocus", DOME_HTTPAPI_CTRL_QUICKUSE_AUTOFOCUS);
        nddomeptzCmd.AddValue("Ptz_QuickUse_PtzReset", DOME_HTTPAPI_CTRL_QUICKUSE_PTZRESET);
        nddomeptzCmd.AddValue("Ptz_QuickUse_WatchModeStart", DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART);
        nddomeptzCmd.AddValue("Ptz_QuickUse_WatchModeStop", DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP);
        nddomeptzCmd.AddValue("Ptz_QuickUse_ManualHumanTrace", DOME_HTTPAPI_CTRL_QUICKUSE_MANUALHUMANTRACE);
        nddomeptzCmd.AddValue("Ptz_WatchMode_CruiseStart", DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART);
        nddomeptzCmd.AddValue("Ptz_WatchMode_CruiseStop", DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP);
        nddomeptzCmd.AddValue("Ptz_QuickUse_LensReset", DOME_HTTPAPI_CTRL_QUICKUSE_LENSRESET);
        nddomeptzCmd.AddValue("Ptz_WatchMode_Save", DOME_HTTPAPI_CTRL_WATCHMODE_SAVE);
        nddomeptzCmd.AddValue("Ptz_Tour_Save", DOME_HTTPAPI_CTRL_TOUR_SAVE);
        nddomeptzCmd.AddValue("Ptz_Pattern_Delete", DOME_HTTPAPI_CTRL_PATTERN_DELETE);
        nddomeptzCmd.AddValue("Ptz_Cmd_Private_Preset", DOME_HTTPAPI_CTRL_PRIVATE_PRESET);
        nddomeptzCmd.AddValue("Ptz_LineScan_Save", DOME_HTTPAPI_CTRL_LINESCAN_SAVE);

        return nddomeptzCmd;
    }

    void action_dfControl(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::canCtrlPtz(atoi(user_name.c_str()), -1))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        int nValue = 0;
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);

        int s32Chn = 0;
        if (rep.FindMember(ndChannel, s32Chn))
        {
            
            pSessionManage()->setUserIntData(sid, s32Chn, SUDT_PTZ_ptzProcessChn);

            rep.AddMember(ndChannel, s32Chn);
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "No found channel data");
            return rep.SetRespond(0, "No found channel data");
        }

        
        ApiFixedNode<string, 2> ndShowZoom("zoom_minus_add", list_of("Ptz_Cmd_ZoomMinus")("Ptz_Cmd_ZoomAdd"), false, 0);
        ApiFixedNode<string, 2> ndShowFocus("focus_minus_add", list_of("Ptz_Cmd_FocusMinus")("Ptz_Cmd_FocusAdd"), false, 0);

        
        ApiFixedNode<string, 1> ndBTAutofocus("btn_autofocus", list_of("Ptz_Btn_AutoFocus"), false, 0);
        ApiFixedNode<string, 1> ndBTDefault("btn_default", list_of("Ptz_Btn_Default"), false, 0);
        ApiFixedNode<string, 1> ndBTRefresh("btn_refresh", list_of("Ptz_Btn_Refresh"), false, 0);

        
        ApiNode<bool> ndIsReqProgress("is_req_progress");
        ApiNode<bool> ndIsctl("isctl"); 
        ApiFixedNode<string, 2> ndState("state", list_of("Start")("Stop"), list_of(0)(1));

        RS_U32 u32ZoomMaxPos = 0, u32FocusMaxPos = 0;
#if !defined(__PLATFORM_AX620__)
        MainThread::Instance()->GetAutoFocusMax(s32Chn, &u32ZoomMaxPos, &u32FocusMaxPos);
#endif
        ApiRangeNode<int> ndZoomSliderNum("zoom_slider", 0, u32ZoomMaxPos);
        ApiRangeNode<int> ndFocusSliderNum("focus_slider", 0, u32FocusMaxPos);
        ApiFixedNode<int, 3> ndZoomStep("zoom_step", list_of(1)(5)(20), list_of(0)(1)(2));
        ApiFixedNode<int, 3> ndFocusStep("focus_step", list_of(1)(5)(20), list_of(0)(1)(2));

        ApiFixedNode<string, 62> &ndptzCmd = getApiFixedNodeDfPTCmd();
        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndShowZoom);      
            rep.AddMemberRange(ndShowFocus);     
            rep.AddMemberRange(ndIsReqProgress); 
            rep.AddMemberRange(ndBTAutofocus);   
            rep.AddMemberRange(ndBTDefault);     
            rep.AddMemberRange(ndBTRefresh);     
            rep.AddMemberRange(ndZoomSliderNum);
            rep.AddMemberRange(ndFocusSliderNum);
            rep.AddMemberRange(ndZoomStep);
            rep.AddMemberRange(ndFocusStep);
            rep.AddMemberRange(ndIsctl);
            rep.AddMemberRange(ndState);
            rep.AddMemberRange(ndptzCmd);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::AUTO_FOCUS_INFO_T *pAutoFocusParam = NULL;
            GetStructPtrM(pAutoFocusParam, IpcSysJsonPara::AUTO_FOCUS_INFO_T, IpcSysJsonPara::TYPE_AUTOFOCUS_INFO);
            rep.AddMember(ndZoomSliderNum, pAutoFocusParam[s32Chn].ZoomPos);
            RS_U16 FocusPos = pAutoFocusParam[s32Chn].FocusPos;
            if (AF_LENS_30031 == ProductType::Instance()->GetProductTypeInfo()->AFLensType)
            {
                 
                FocusPos -= 350;
            }
            rep.AddMember(ndFocusSliderNum, FocusPos);
        }
        else if (type == ACTION_SET)
        {
            int ctlSpeed = 5;
            int ctlCmd = 0;
            int chn = -1;
            int ret = -1;
            DomeRsHttpApiInfo_T PtzCtrlInfo = {};

            if (rep.FindMember(ndChannel, nValue))
            {
                chn = nValue;
                if (!UserManage::canCtrlPtz(atoi(user_name.c_str()), chn))
                {
                    return rep.SetRespond(0, "No permission!", "no_permission");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request channel number error!");
            }

            rep.AddMember(ndIsReqProgress, true);

            PtzCtrlInfo.chNo = chn;
            if (rep.FindMember(ndptzCmd, nValue))
            {
                ctlCmd = nValue;
                pSessionManage()->setPtzCtrlCommand(chn, sid, ctlCmd);
            }

            int ctlState = 0; 
            if (rep.FindMember(ndState, nValue))
            {
                ctlState = nValue;
            }

            if (!ctlCmd)
            {
                return rep.SetRespond(0, "The request command error!");
            }

#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
            PrivacyZone::Instance()->NotifyZoomChange(chn); 
#endif

            if ((ctlState == 1) &&
                (ctlCmd != PTZLOCAL_AUTO_FOCUS &&
                 ctlCmd != PTZLOCAL_CMD_DEFAULT &&
                 ctlCmd != PTZ_ZOOM_POSITION &&
                 ctlCmd != PTZ_FOCUS_POSITION &&
                 ctlCmd != PTZLOCAL_REFRESH_INFOR))
            {
                if (ctlCmd == PTZLOCAL_CMD_ZOOMIN || ctlCmd == PTZLOCAL_CMD_ZOOMOUT)
                {
                    ctlCmd = PTZLOCAL_ZOOM_MOVE;
                    PtzCtrlInfo.flag = 2;
                    if (rep.FindMember(ndZoomStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                }
                else if (ctlCmd == PTZLOCAL_CMD_FOCUSNEAR || ctlCmd == PTZLOCAL_CMD_FOCUSFAR)
                {
                    ctlCmd = PTZLOCAL_FOCUS_MOVE;
                    PtzCtrlInfo.flag = 2;
                    if (rep.FindMember(ndFocusStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                }
            }
            else
            {
                switch (ctlCmd)
                {
                case PTZLOCAL_CMD_ZOOMIN:
                    ctlCmd = PTZLOCAL_ZOOM_MOVE; 
                    PtzCtrlInfo.flag = 1;
                    if (rep.FindMember(ndZoomStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    break;
                case PTZLOCAL_CMD_ZOOMOUT:
                    ctlCmd = PTZLOCAL_ZOOM_MOVE; 
                    PtzCtrlInfo.flag = 0;
                    if (rep.FindMember(ndZoomStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    break;
                case PTZLOCAL_CMD_FOCUSNEAR:
                    ctlCmd = PTZLOCAL_FOCUS_MOVE; 
                    PtzCtrlInfo.flag = 1;
                    if (rep.FindMember(ndFocusStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    break;
                case PTZLOCAL_CMD_FOCUSFAR:
                    ctlCmd = PTZLOCAL_FOCUS_MOVE; 
                    PtzCtrlInfo.flag = 0;
                    if (rep.FindMember(ndFocusStep, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    break;
                case PTZLOCAL_AUTO_FOCUS:
                    ctlCmd = PTZLOCAL_AUTO_FOCUS;
                    break;
                case PTZLOCAL_REFRESH_INFOR:
                    ctlCmd = PTZLOCAL_REFRESH_INFOR; // refresh
                    break;
                case PTZ_ZOOM_POSITION:
                    ctlCmd = PTZ_ZOOM_POSITION; 
                    if (rep.FindMember(ndZoomSliderNum, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    break;
                case PTZ_FOCUS_POSITION:
                    ctlCmd = PTZ_FOCUS_POSITION; 
                    if (rep.FindMember(ndFocusSliderNum, nValue))
                    {
                        PtzCtrlInfo.SpeedOrIndex = nValue;
                    }
                    break;
                case PTZLOCAL_CMD_DEFAULT:
                {
                    ctlCmd = PTZLOCAL_CMD_DEFAULT; // default
                }
                break;
                case PTZ_CALIBRATION_SETTING:
                {
                    PtzCtrlInfo.SpeedOrIndex = 1;
                    ctlCmd = PTZLOCAL_CALIBRATION_SETTING;
                }
                break;
                default:
                    break;
                }
            }

            ret = MainThread::Instance()->DfCtrl(chn, ctlCmd, PtzCtrlInfo.SpeedOrIndex, PtzCtrlInfo.flag);
            if (ret == 0)
            {
                rep.SetRespond(1);
            }
            else
            {
                rep.SetRespond(0);
            }
        }
    }

#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
    void action_consumerControl(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG

        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        ApiFixedNode<string, 7> nddomeptzCmd("cmd", list_of("Ptz_Cmd_Up")("Ptz_Cmd_Down")("Ptz_Cmd_Left")("Ptz_Cmd_Right")("Ptz_Cmd_AddPreset")("Ptz_Cmd_CallPreset")("Ptz_Cmd_AutoCalibration"), list_of(1)(2)(3)(4)(5)(6)(7));
        ApiArrayNode ndPresetPointObj("preset_point_obj", 0, 1);
        ApiFixedNode<string, 4> ndDirectionCont("ptz_direction_control", list_of("Ptz_Cmd_Up")("Ptz_Cmd_Down")("Ptz_Cmd_Left")("Ptz_Cmd_Right"), 0, false);
        
        ApiFixedNode<string, 1> ndAdvancedMode("advanced_mode", list_of("Mode_Preset_Point"), 0, false);
        ApiRangeNode<string> ndPresetPointName("name", 1, 31); 
        ApiRangeNode<int> ndPresetPointIndex("no", 1, 256);    
        ApiNode<bool> ndPointPointStatus("add");
        ApiRangeNode<string> ndPresettmpobj("", 0, 255);
        ApiFixedNode<string, 2> ndState("state", list_of("Stop")("Start"), list_of(0)(1));
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");

        ApiRangeNode<int> ndHorizontalPercent("horizontal_percent", -100, 200);
        ApiRangeNode<int> ndVerticalPercent("vertical_percent", -100, 200);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::canCtrlPtz(atoi(user_name.c_str()), -1))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        if (type == ACTION_RANGE)
        {
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }
                int nValue = 0;
                rep.AddMember(ndChannel, 0);
                rep.AddMemberRange(nddomeptzCmd);

                rep.AddMemberRange(ndAdvancedMode);
                rep.AddMemberRange(ndDirectionCont);
                rep.AddMemberRange(ndState);
                hl::json::Value &pointobj = rep.AddMemberRange(ndPresetPointObj);
                for (int i = 0; i < 1; i++)
                {
                    hl::json::Value objChn(rapidjson::kObjectType);
                    rep.AddMemberRange(ndPresetPointIndex, &objChn);
                    rep.AddMemberRange(ndPresetPointName, &objChn);
                    rep.AddMemberRange(ndPointPointStatus, &objChn);
                    rep.AddItemsMemberRange(objChn, &pointobj);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            string Transfer;
            hl::json::Value arrPresetPointObj(hl::json::kArrayType);
            char initPointbuf[64] = {0};
            rep.AddMember(ndChannel, 0);
            for (int i = 0; i < 1; ++i)
            {

                
                hl::json::Value objPresetPoint(hl::json::kObjectType);

                Transfer.clear();
                rs_sprintf_s(initPointbuf, sizeof(initPointbuf), "point %d", i + 1);
                Transfer = initPointbuf;
                rs_memset_s(initPointbuf, sizeof(initPointbuf), 0, sizeof(initPointbuf));

                
                rep.AddMember(ndPresetPointIndex, i + 1, &objPresetPoint);
                rep.AddMember(ndPresetPointName, Transfer, &objPresetPoint);
                rep.AddMember(ndPointPointStatus, 1, &objPresetPoint);

                
                rep.AddMember(ndPresettmpobj, objPresetPoint, &arrPresetPointObj);
            }
            rep.AddMember(ndPresetPointObj, ndPresettmpobj, arrPresetPointObj, NULL);
            int s32PosPercent[2]{};
            PtzManage_Consumer::Instance()->GetCurPosPercent(s32PosPercent);
            rep.AddMember(ndHorizontalPercent, s32PosPercent[0]);
            rep.AddMember(ndVerticalPercent, s32PosPercent[1]);
        }
        else if (type == ACTION_SET)
        {
            int nValue;
            int s32Result = 0;
            if (rep.FindMember(nddomeptzCmd, nValue))
            {
                if (nValue == 5) 
                {
                    int s32Result = PtzManage_Consumer::Instance()->KeepWatchControl(0, 0);
                    if (s32Result == -2)
                    {
                        return rep.SetRespond(0, "device busy");
                    }
                    else if (s32Result < 0)
                    {
                        return rep.SetRespond(0, "operater faild");
                    }
                }
                else if (nValue == 6) 
                {
                    const IpcSysJsonPara::PTZConsumerParam_t *pstPtzParam = NULL;
                    GetStructPtrM(pstPtzParam, IpcSysJsonPara::PTZConsumerParam_t, IpcSysJsonPara::TYPE_PTZ_CONSUMER);
                    if (pstPtzParam->KeepWatchInfo[0].enable == 0)
                    {
                        return rep.SetRespond(0, "Please config position first");
                    }
                    int s32Result = PtzManage_Consumer::Instance()->KeepWatchControl(1, 0);
                    if (s32Result == -2)
                    {
                        return rep.SetRespond(0, "device busy");
                    }
                    else if (s32Result < 0)
                    {
                        return rep.SetRespond(0, "operater faild");
                    }
                }
                else if (nValue == 7) 
                {
                    int state = 0;
                    if (rep.FindMember(ndState, state))
                    {
                        int s32Result = PtzManage_Consumer::Instance()->AutoCalibrationHandle();
                        if (s32Result == -2)
                        {
                            return rep.SetRespond(0, "device busy");
                        }
                        else if (s32Result < 0)
                        {
                            return rep.SetRespond(0, "operater faild");
                        }
                    }
                    return rep.SetRespond(1);
                }
                else
                {
                    int state = 0;
                    if (rep.FindMember(ndState, state))
                    {
                        if (state == 0)
                        {
                            s32Result = PtzManage_Consumer::Instance()->ControlContinueTurn(nValue, 3000);
                        }
                        else if (state == 1)
                        {
                            s32Result = PtzManage_Consumer::Instance()->ControlContinueTurn(nValue, 1000);
                        }
                    }
                }

                int s32PosPercent[2]{};
                PtzManage_Consumer::Instance()->GetNextPosPercent(nValue, s32PosPercent);
                CDEBUG(DBG_COLOR_RED, "pos 1 = %d pos2 = %d", s32PosPercent[0], s32PosPercent[1]);
                rep.AddMember(ndHorizontalPercent, s32PosPercent[0]);
                rep.AddMember(ndVerticalPercent, s32PosPercent[1]);
            }
        }
    }

    void action_panorama(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG

        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        ApiFixedNode<string, 4> ndCommand("command", list_of("start")("process")("end")("turn"), list_of(PtzManage_Consumer::PANORAMA_CONTROL_START)(PtzManage_Consumer::PANORAMA_CONTROL_PROCESS)(PtzManage_Consumer::PANORAMA_CONTROL_END)(PtzManage_Consumer::PANORAMA_RAPID_POSITIONING));

        ApiRangeNode<int> ndRequestPostion("request_position", 0, 100);
        ApiRangeNode<int> ndSnapNum("snap_num", 0, 100);
        ApiRangeNode<int> ndTimeOut("time_out", 0, 100);
        ApiRangeNode<string> ndImageData("image_data");

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::canCtrlPtz(atoi(user_name.c_str()), -1))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }
        else if (0 == pIpcJParmManage().getFuncSwitch()->SupportPTZ)
        {
            return rep.SetRespond(0, "Device not support", "Device not support");
        }

        if (type == ACTION_RANGE)
        {
            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }
                int nValue = 0;
                rep.AddMember(ndChannel, ch);
                rep.AddMemberRange(ndCommand);

                rep.AddMemberRange(ndRequestPostion);
                rep.AddMemberRange(ndSnapNum);
                rep.AddMemberRange(ndTimeOut);
                rep.AddMemberRange(ndImageData);
            }
        }
        else if (type == ACTION_GET)
        {
        }
        else if (type == ACTION_SET)
        {
            printJson(v);
            unsigned int u32ChnParamBit = 0;
            int ch = 0;
            bool bFind = false;
            int s32Value = 0;

            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind);
                if (bFind && objChannel.IsObject())
                {
                    printJson(objChannel);
                    PtzManage_Consumer::PanoramaControlCmd_E eCommand;
                    unsigned int u32TimeOut = 0xffffffff, u32Position = 0xffffffff;
                    if (rep.FindMember(ndCommand, s32Value, &objChannel))
                    {
                        eCommand = (PtzManage_Consumer::PanoramaControlCmd_E)s32Value;
                    }

                    if (rep.FindMember(ndTimeOut, s32Value, &objChannel))
                    {
                        u32TimeOut = s32Value;
                    }

                    if (rep.FindMember(ndRequestPostion, s32Value, &objChannel))
                    {
                        u32Position = s32Value;
                    }

                    std::vector<char> vImageData;
                    int s32Result = PtzManage_Consumer::Instance()->PanoramaHandle(eCommand, u32TimeOut, u32Position, vImageData);
                    if (s32Result == -2)
                    {
                        return rep.SetRespond(0, "device_busy", "device_busy");
                    }
                    else if (s32Result < 0)
                    {
                        return rep.SetRespond(0, "operation_faild", "operation_faild");
                    }

                    do
                    {
                        hl::json::Value jvChannelObj(hl::json::kObjectType);

                        if (eCommand == PtzManage_Consumer::PANORAMA_CONTROL_START)
                        {
                            
                            
                            rep.AddMember(ndSnapNum, 8, &jvChannelObj);
                        }
                        else if (eCommand == PtzManage_Consumer::PANORAMA_CONTROL_PROCESS)
                        {
                            std::vector<char> vEncodeData(sl::crypto::base64::encoded_size(vImageData.size()) + 1, 0x0);
                            if (false == sl::crypto::base64::encode(vImageData.data(), vImageData.size(), vEncodeData.data(), vEncodeData.size()))
                            {
                                CDEBUG(DBG_COLOR_RED, "encode failed");
                            }
                            hl::json::Value strImgData(rapidjson::kStringType);
                            strImgData.SetString(vEncodeData.data(), strlen(vEncodeData.data()), rep.GetDoc().GetAllocator());
                            rep.AddMember(ndImageData, strImgData, &jvChannelObj);
                        }
                        else
                        {
                            break;
                        }
                        hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
                        rep.AddMember(vcNdChannel[ch], jvChannelObj);

                    } while (0);
                }
            }
        }
        return rep.SetRespond(1);
    }

    void action_rangePanorama(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Panorama);
    }

    void action_getPanorama(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Panorama);
    }

    void action_setPanorama(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Panorama);
    }
#endif

    /*-------------------------------------Fisheye--------------------------------------------------------------------------------*/
#ifdef __PLATFORM_NT9853X__
    void action_FisheyeHwDecodeConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<std::string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, GetMaxChnNum());
        ApiFixedNode<std::string, 3> ndStatus("status", list_of("Offline")("Online")("Nonsupport"), false, 0);
        ApiFixedNode<std::string, 2> ndDecodeMode("decode_mode", list_of("software_decode")("hardware_decode"), list_of(0)(1));
        ApiFixedNode<std::string, 3> ndInstallationMode("installation_mode", list_of("top_wall")("side_wall")("desktop"), list_of(0)(1)(2));

        bool bFind = false;
        std::string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetDoc())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

                rep.AddItemsMemberRange(ndDecodeMode, &channelItem);
                rep.AddItemsMemberRange(ndInstallationMode, &channelItem);

                ApiObjectNode ndDisplayMode("display_mode");
                hl::json::Value &DisplayModeInfo = rep.AddItemsMemberRange(ndDisplayMode, &channelItem);
                const char *s8InstallationMode[] = {"top_wall", "side_wall", "desktop"};
                for (int i = 0; i < (sizeof(s8InstallationMode) / sizeof(s8InstallationMode[0])); i++)
                {
                    ApiFixedNode<std::string, 7> ndDisplayType(s8InstallationMode[i]);
                    ndDisplayType.AddValue("vr", 0);
                    ndDisplayType.AddValue("image_180degree_panorama", 1);
                    
                    if (i != 1)
                    {
                        ndDisplayType.AddValue("image_180degree_2channel_panorama", 2);
                    }
                    ndDisplayType.AddValue("image_360degree_panorama", 3);
                    ndDisplayType.AddValue("image_1channel_4ptz", 4);
                    ndDisplayType.AddValue("image_4ptz", 5);
                    ndDisplayType.AddValue("image_fish_eye_and_3ptz", 6);
                    rep.AddItemsMemberRange(ndDisplayType, &DisplayModeInfo);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            ApiFixedNode<std::string, 7> ndDisplayMode("display_mode", list_of("vr")("image_180degree_panorama")("image_180degree_2channel_panorama")("image_360degree_panorama")("image_1channel_4ptz")("image_4ptz")("image_fish_eye_and_3ptz"), false, 0);

            const IpcSysJsonPara::FishEyeParam_t *pstFisheyeParam = NULL;
            GetStructPtrM(pstFisheyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value objChannelInfo(hl::json::kObjectType);
                    hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);

                rep.AddMember(ndStatus, 1, &objChannel);
                rep.AddMember(ndDecodeMode, pstFisheyeParam->HwDecodeEnable, &objChannel);
                rep.AddMember(ndInstallationMode, pstFisheyeParam->MountType, &objChannel);
                rep.AddMember(ndDisplayMode, pstFisheyeParam->DisplayMode, &objChannel);

                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            ApiFixedNode<std::string, 7> ndDisplayMode("display_mode", list_of("vr")("image_180degree_panorama")("image_180degree_2channel_panorama")("image_360degree_panorama")("image_1channel_4ptz")("image_4ptz")("image_fish_eye_and_3ptz"), false, 0);

            IpcSysJsonPara::FishEyeParam_t stFishEyeParam[MAX_CHN_NUM], stFishEyeParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam);
            rs_memcpy_s(stFishEyeParamBp, sizeof(stFishEyeParamBp), stFishEyeParam, sizeof(stFishEyeParam));

            unsigned int u32ChnParamBit = 0;

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    SET_BIT_UNINT(&u32ChnParamBit, 0);
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[ch], bFind, &objChannelInfo);

                    if (rep.FindMember(ndDecodeMode, nValue, &objChannel))
                    {
                        stFishEyeParam[0].HwDecodeEnable = nValue;
                    }

                    if (rep.FindMember(ndInstallationMode, nValue, &objChannel))
                    {
                        stFishEyeParam[0].MountType = nValue;
                    }

                    if (rep.FindMember(ndDisplayMode, nValue, &objChannel))
                    {
                        stFishEyeParam[0].DisplayMode = nValue;
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(stFishEyeParam, stFishEyeParamBp, sizeof(stFishEyeParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParamBp, stFishEyeParam, u32ChnParamBit);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeFisheyeHwDecode(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_FisheyeHwDecode);
    }

    void action_getFisheyeHwDecode(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_FisheyeHwDecode);
    }

    void action_setFisheyeHwDecode(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_FisheyeHwDecode);
    }

    void action_FisheyePtzConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<std::string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<std::string, 3> ndStatus("status", list_of("Offline")("Online")("Nonsupport"), false, 0);
        ApiRangeNode<int> ndSpeed("speed", 1, 10);
        ApiFixedNode<std::string, 2> ndState("state", list_of("Start")("Stop"), false, 0);
        ApiFixedNode<std::string, 8> ndPtzCmd("ptz_direction_control", list_of("Ptz_Cmd_Up")("Ptz_Cmd_Down")("Ptz_Cmd_Left")("Ptz_Cmd_Right")("Ptz_Cmd_UpLeft")("Ptz_Cmd_UpRight")("Ptz_Cmd_DownLeft")("Ptz_Cmd_DownRight"), false, 0);
        bool bFind = false;
        std::string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetDoc())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);
                rep.AddItemsMemberRange(ndSpeed, &channelItem);
                rep.AddItemsMemberRange(ndState, &channelItem);
                rep.AddItemsMemberRange(ndPtzCmd, &channelItem);
            }
        }
        else if (type == ACTION_GET)
        {
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value objChannelInfo(hl::json::kObjectType);
                    hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                rep.AddMember(ndStatus, 1, &objChannel);
                rep.AddMember(ndSpeed, 5, &objChannel);  
                rep.AddMember(ndState, 0, &objChannel);  
                rep.AddMember(ndPtzCmd, 0, &objChannel); 
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                // httpoptlog::WebEventOptLog optlog(NET_CLT_FISHEYE, atoi(user_name.c_str()), remoteip, "Fisheye");
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[s32Chn], bFind, &objChannelInfo);
                    if (rep.FindMember(ndState, nValue, &objChannel))
                    {
                        if (nValue == 0)
                        {
                            int s32Dir = 0, s32Step = 0;

                            if (rep.FindMember(ndPtzCmd, s32Dir, &objChannel) &&
                                rep.FindMember(ndSpeed, s32Step, &objChannel))
                            {
                                MediaManage::Instance()->StartFishEyePtz(s32Chn, s32Dir, s32Step);
                            }
                        }
                        else
                        {
                            MediaManage::Instance()->StopFishEyePtz(s32Chn);
                        }
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeFisheyePtz(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_FisheyePtz);
    }

    void action_getFisheyePtz(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_FisheyePtz);
    }

    void action_setFisheyePtz(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_FisheyePtz);
    }

    void action_PreviewCalibrationConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<std::string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiNode<bool> ndPrivacyCalibration("preview_calibration");
        bool bFind = false;
        std::string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetDoc())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndPrivacyCalibration, &channelItem);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::FishEyeParam_t *pstFisheyeParam = NULL;
            GetStructPtrM(pstFisheyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);

            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value objChannelInfo(hl::json::kObjectType);
                    hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                rep.AddMember(ndPrivacyCalibration, pstFisheyeParam->HwDecodeEnable ? true : false, &objChannel);
                rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            unsigned int u32ChnParamBit = 0;
            IpcSysJsonPara::FishEyeParam_t stFishEyeParam[MAX_CHN_NUM], stFishEyeParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam);
            rs_memcpy_s(stFishEyeParamBp, sizeof(stFishEyeParamBp), stFishEyeParam, sizeof(stFishEyeParam));

            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    SET_BIT_UNINT(&u32ChnParamBit, 0);

                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[s32Chn], bFind, &objChannelInfo);
                    if (rep.FindMember(ndPrivacyCalibration, nValue, &objChannel))
                    {
                        stFishEyeParam[0].HwDecodeEnable = nValue;
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(stFishEyeParam, stFishEyeParamBp, sizeof(stFishEyeParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParamBp, stFishEyeParam, u32ChnParamBit);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangePreviewCalibration(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_PreviewCalibration);
    }

    void action_getPreviewCalibration(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PreviewCalibration);
    }

    void action_setPreviewCalibration(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PreviewCalibration);
    }

    void action_DoorControlStatusConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<std::string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<std::string, 4> ndDoorStatus("door_status", list_of("Unlock")("Closed")("RemainOpen")("RemainClosed"), false, 0);
        bool bFind = false;
        std::string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetDoc())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[ch], pChannelInfo);
                rep.AddItemsMemberRange(ndDoorStatus, &channelItem);
            }
        }
        else if (type == ACTION_SET)
        {
            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[s32Chn], bFind, &objChannelInfo);
                    if (rep.FindMember(ndDoorStatus, nValue, &objChannel))
                    {
                        if (nValue == 0)
                            Doorbell::LockRelay::Instance()->OpenDoor();
                        else if (nValue == 1)
                            Doorbell::LockRelay::Instance()->CloseDoor();
                        else if (nValue == 2)
                            Doorbell::LockRelay::Instance()->OpenDoor();
                        else if (nValue == 3)
                            Doorbell::LockRelay::Instance()->CloseDoor();
                        else
                            CDEBUG(DBG_COLOR_RED, "Not match nValue = %d", nValue);
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeDoorControlStatus(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DoorControlStatus);
    }

    void action_setDoorControlStatus(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DoorControlStatus);
    }
#endif

    // preview control
    void action_ptzControl(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
#ifdef __RS_DOME__
        action_domeControl(v, handle, user_name, remoteip, sid, type);
#elif defined(_SUPPORT_DEVICE_PTZ_CONSUMER_)
        action_consumerControl(v, handle, user_name, remoteip, sid, type);
#else
        action_dfControl(v, handle, user_name, remoteip, sid, type);
#endif
    }

    void action_rangePtzControl(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_PtzControl);
    }

    void action_getPtzControl(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_PtzControl);
    }

    void action_setPtzControl(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_PtzControl);
    }

    void action_getPtzControlProgress(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document doc;
        if (info->body.size())
        {
            if (doc.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &doc;
        }

        std::string user_name = info->user;
        std::string sid = info->session_id;
        std::string remoteip = info->remote_ip;

        
        pSessionManage()->pushPtzEventList(*v, handle, user_name, remoteip, sid);
    }

    void action_ptz_EventControlProgress(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid)
    {
        int Cur_Cmd = -1;
        int IsCalibration = -1;
        AutoReply rep(v, handle, user_name, remoteip);
        if (!rep.IsValid(user_name))
        {
            return;
        }
        if (!UserManage::canCtrlPtz(atoi(user_name.c_str()), -1))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        auto ndDfPtzCmd = getApiFixedNodeDfPTCmd();
        auto ndDomePtzCmd = getApiFixedNodeDomePTCmd();

        ApiNode<bool> ndIsctl("isctl"); 
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        string Transfer;
        int s32Chn = -1;
        bool bReadData = false;
        ALARM_INFO_S stAlarmInfo{};
        unsigned int readIndex = 0, readPos = 0;
        std::bitset<SUBS_MAX_NUM> subscribeType;
        subscribeType[SUBS_PTZ_INFO] = 1;

        if (!rep.FindMember(ndChannel, s32Chn))
        {
            
            Cur_Cmd = pSessionManage()->getPtzCtrlCommand(0, sid);
            if (Cur_Cmd != PTZ_CALIBRATION_SETTING)
            {
                s32Chn = 0;
            }
        }

        do
        {
            if (0 != pSessionManage()->getSessionPtzReaderInfo(sid, readIndex, readPos))
            {
                DEBUG("pSessionManage()->getUserIntData SUDT_PTZ_ctrlReadId(sid=%s) get failed!!!", sid.c_str());
                break;
            }

            if (0 == readIndex)
            {
                newEventManage::instance().subscribe(sid, readIndex, readPos, subscribeType, NO_SNAP, false, 60); 
                pSessionManage()->setSessionPtzReaderInfo(sid, readIndex, readPos);
            }
            else
            {
                std::bitset<SUBS_MAX_NUM> tmp_subscribe_type;
                newEventManage::instance().GetSubscribeType(sid, readIndex, tmp_subscribe_type);
                if (0 == tmp_subscribe_type.test(SUBS_PTZ_INFO))  
                {
                    tmp_subscribe_type[SUBS_PTZ_INFO] = 1;
                    newEventManage::instance().subscribe(sid, readIndex, readPos, tmp_subscribe_type, NO_SNAP, false, 60); 
                }
            }

        } while (0);

        if (0 == readIndex)
        {
            DEBUG("PtzCtrl Alarmlist ReadId error: tmpReadId=0!!\nsid(%s)!", sid.c_str());
        }

        if (readIndex > 0)
        {
            time_t StartTime = time(NULL);

            while (1)
            {
                if (pSessionManage()->judgeSidDestroy(sid))
                {
                    DEBUG("Session expired: sid=%s\r\n", sid.c_str());
                    break;
                }

                int ret = 0;
                std::vector<std::shared_ptr<newAlarmBase>> eventV = newEventManage::instance().takeAlarm(sid, readIndex, readPos, ret, 0);
                if (ret == -1) 
                {
                    readIndex = 0;
                    newEventManage::instance().subscribe(sid, readIndex, readPos, subscribeType, NO_SNAP, false, 60);
                    pSessionManage()->setSessionPtzReaderInfo(sid, readIndex, readPos);
                }

                int cnt = 0;
                while (!eventV.empty())
                {
                    std::shared_ptr<newAlarmBase> AlarmBase = eventV[0];
                    eventV.erase(eventV.begin());
                    if (AlarmBase->getAlarmType() != PTZINFO)
                    {
                        continue;
                    }

                    std::shared_ptr<newAlarmEvent> newAlarmEventInfo = std::dynamic_pointer_cast<newAlarmEvent>(AlarmBase);
                    ALARM_INFO_S tmpAlarmInfo = *(newAlarmEventInfo->getEventInfo());
                    if (AUTOFOCUS_INFOR_E == tmpAlarmInfo.AlarmType)
                    {
                        if ((Cur_Cmd == PTZ_CALIBRATION_SETTING) && (tmpAlarmInfo.AutoFocusAlarm.autoFocusState == 0))
                        {
                            stAlarmInfo = tmpAlarmInfo;
                            readPos = newAlarmEventInfo->m_u32IndexId + 1;
                            break;
                        }
                        else if (Cur_Cmd != PTZ_CALIBRATION_SETTING)
                        {
                            stAlarmInfo = tmpAlarmInfo;
                        }
                    }

                    
                    if (++cnt > 2)
                    {
                        readPos = newAlarmEventInfo->m_u32IndexId + 1;
                        break;
                    }
                }

                if (AUTOFOCUS_INFOR_E == stAlarmInfo.AlarmType)
                {
                    
                    if ((Cur_Cmd == PTZ_CALIBRATION_SETTING) && (stAlarmInfo.AutoFocusAlarm.autoFocusState == 0))
                    {
                        for (int i = 0; i < MAX_CHN_NUM; i++)
                        {
                            if (CHK_BIT_UNINT(&stAlarmInfo.AutoFocusAlarm.ChannelMask, i))
                            {
                                s32Chn = i;
                                break;
                            }
                        }

                        bReadData = true;
                        break;
                    }
                    else if (Cur_Cmd != PTZ_CALIBRATION_SETTING)
                    {
                        if (CHK_BIT_UNINT(&stAlarmInfo.AutoFocusAlarm.ChannelMask, s32Chn))
                        {
                            RS_U32 u32ZoomMaxPos = 0, u32FocusMaxPos = 0;
                            MainThread::Instance()->GetAutoFocusMax(s32Chn, &u32ZoomMaxPos, &u32FocusMaxPos);
                            ApiRangeNode<int> ndZoomSliderNum("zoom_slider", 0, u32ZoomMaxPos);
                            ApiRangeNode<int> ndFocusSliderNum("focus_slider", 0, u32FocusMaxPos);
                            rep.AddMember(ndZoomSliderNum, stAlarmInfo.AutoFocusAlarm.curZoomValue);
                            rep.AddMember(ndFocusSliderNum, stAlarmInfo.AutoFocusAlarm.curFocusValue);
                            bReadData = true;
                            break;
                        }
                        else
                        {
                            
                            int s32PtzProcessChn = -1;
                            pSessionManage()->getUserIntData(sid, s32PtzProcessChn, -1, SUDT_PTZ_ptzProcessChn);
                            if ((s32PtzProcessChn >= 0) && (s32PtzProcessChn != s32Chn))
                            {
                                break;
                            }
                        }
                    }
                }

                if (time(NULL) - StartTime > 8)
                {
                    break;
                }

                ho::thread::sleep(10);
            }
        }

        if (0 != readPos)
        {
            
            pSessionManage()->setSessionPtzReaderInfo(sid, readIndex, readPos);
        }

        if (s32Chn != -1)
        {
            rep.AddMember(ndChannel, s32Chn);
            Cur_Cmd = pSessionManage()->getPtzCtrlCommand(s32Chn, sid);
        }

        if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
        {
            if (Cur_Cmd == DOME_HTTPAPI_CTRL_REFRESH_INFOR)
            {
                rep.AddMember(ndDomePtzCmd, Cur_Cmd);
                rep.AddMember(ndIsctl, 1);
                return;
            }
        }
        else
        {
            if (Cur_Cmd == PTZ_REFRESH_INFOR)
            {
                rep.AddMember(ndDfPtzCmd, Cur_Cmd);
                rep.AddMember(ndIsctl, 1);
                return;
            }
        }

        if (bReadData)
        {
            bool bval = false;
            if (-1 != Cur_Cmd)
            {
                if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
                {
                    rep.AddMember(ndDomePtzCmd, Cur_Cmd);
                }
                else
                {
                    rep.AddMember(ndDfPtzCmd, Cur_Cmd);
                }
            }

            if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
            {
                if (DOME_HTTPAPI_CTRL_CMD_FOCUSNEAR == Cur_Cmd || DOME_HTTPAPI_CTRL_CMD_FOCUSFAR == Cur_Cmd)
                {
                    unsigned int u32Cmd = 0;
#if !defined(__PLATFORM_AX620__)
                    MainThread::Instance()->GetAutoFocusCurCmd(s32Chn, u32Cmd);
#endif
                    if (u32Cmd == FOCUS_MAX)
                    {
                        bval = true;
                    }
                }
                else
                {
                    bval = true;
                }
            }
            else
            {
                
                bval = true;
            }

            
            if (Cur_Cmd == PTZ_CALIBRATION_SETTING)
            {
                if (stAlarmInfo.AutoFocusAlarm.autoFocusState == 0) 
                {
                    ApiFixedNode<string, 3> ndCalibrationResult("calibration_result", list_of("Success")("Add_Shims")("Reduce_Shims"), list_of(0)(1)(-1));
                    rep.AddMember(ndCalibrationResult, stAlarmInfo.AutoFocusAlarm.ShiftRange);
                    rep.AddMember(ndIsctl, 1);
                }
                else
                {
                    rep.AddMember(ndIsctl, 0);
                }
            }
            else
            {
                if (bval && stAlarmInfo.AutoFocusAlarm.autoFocusState == 0 && stAlarmInfo.AutoFocusAlarm.ShiftRange == 0)
                {
                    rep.AddMember(ndIsctl, 1);
                    pSessionManage()->setUserIntData(sid, 0, SUDT_PTZ_isCalibration, s32Chn);
                    pSessionManage()->setPtzCtrlCommand(s32Chn, sid, -1);
                }
                else
                {
                    rep.AddMember(ndIsctl, 0);
                    pSessionManage()->setUserIntData(sid, 1, SUDT_PTZ_isCalibration, s32Chn);
                }
            }
        }
        else
        {
            if (Cur_Cmd == PTZ_CALIBRATION_SETTING)
            {
                
                rep.AddMember(ndIsctl, 0);
            }
            else
            {
                pSessionManage()->getUserIntData(sid, IsCalibration, 0, SUDT_PTZ_isCalibration, s32Chn);

                
                if (IsCalibration <= 0)
                {
                    rep.AddMember(ndIsctl, 1);
                }
                else
                {
                    rep.AddMember(ndIsctl, 0);
                    if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
                    {
                        DomeRsHttpApiInfo_T PtzCtrlInfo;
                        rs_memset_s(&PtzCtrlInfo, sizeof(PtzCtrlInfo), 0, sizeof(PtzCtrlInfo));
                        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_REFRESH_INFOR, &PtzCtrlInfo);
                    }
                }
            }
        }
    }
}
