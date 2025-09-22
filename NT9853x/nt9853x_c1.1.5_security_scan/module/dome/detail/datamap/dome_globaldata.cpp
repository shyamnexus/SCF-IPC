#include "dome_globaldata.h"



class datactrl::impl
{
private:
    std::atomic_bool                                                                     binit{};
    mutable std::mutex                                                                   m_debugInfoLock{};
    std::atomic_bool				                                                     m_isInitDebugMsgMapFg{};
    mutable std::mutex                                                                   m_pelcoArgLock{};
    std::atomic_bool				                                                     m_isInitMcuMsgMapFg{};
    mutable std::mutex                                                                   m_debugCmdLock{};
    std::atomic_bool				                                                     m_isInitDebugOperaMapFg{};
    multimap<const DOME_ONVIF_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>                          m_maponvifoperadome{};
    //MultMapOnvifType                                                                     m_maponvifoperadome{};
    multimap<const DOME_RSPRIVATE_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>                      m_maprsprioperadome{};
    unordered_map<const DOME_HTTPAPI_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E, std::hash<int>>   m_maphttpapioperadome{};
    unordered_map<const DOME_OPERA_CTRL_CMD_E, const char* const, std::hash<int>>        m_mapdebuginfo{};

    //unordered_map<const DOME_OPERA_CTRL_CMD_E, std::string, std::hash<int>>              m_mapdebuginfo{};
    unordered_map<const string, DOME_DEBUG_TEST_CMD_E, std::hash<string>>                m_mapdebugcmd{};
    unordered_map<const DOME_OPERA_CTRL_CMD_E, PelcoCmdParm_T, std::hash<int>>           m_mappelcoarg{};
public:
    impl() = default;
    ~impl() noexcept
    {
        _deinitDataCtrl();
    }

    impl(impl&& c) = delete;
	impl& operator=(impl&& other) = delete;


    void _initDebugMsgMap()
    {
        DOMEDEBUG(DBG_LEVE_ALWAYS, "	debugmsgmap_data ok!!");
        m_mapdebuginfo.clear();
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_UP, u8"this dome opt is: DOME_OPERA_PTZCTR_UP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_DOWN, u8"this dome opt is: DOME_OPERA_PTZCTR_DOWN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_LEFT, u8"this dome opt is: DOME_OPERA_PTZCTR_LEFT"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_RIGHT, u8"this dome opt is: DOME_OPERA_PTZCTR_RIGHT"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_IRIS_OPEN, u8"this dome opt is: DOME_OPERA_PTZCTR_IRIS_OPEN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_IRIS_CLOSE, u8"this dome opt is: DOME_OPERA_PTZCTR_IRIS_CLOSE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_ZOOM_IN, u8"this dome opt is: DOME_OPERA_PTZCTR_ZOOM_IN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_ZOOM_OUT, u8"this dome opt is: DOME_OPERA_PTZCTR_ZOOM_OUT"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_FOCUS_NEAR, u8"this dome opt is: DOME_OPERA_PTZCTR_FOCUS_NEAR"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_FOCUS_FAR, u8"this dome opt is: DOME_OPERA_PTZCTR_FOCUS_FAR"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_FOCUS_STOP, u8"this dome opt is: DOME_OPERA_PTZCTR_FOCUS_STOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP, u8"this dome opt is: DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP, u8"this dome opt is: DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_START, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_START"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_RECALL, u8"this dome opt is: DOME_OPERA_PTZCTR_RECALL"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_CRUISE, u8"this dome opt is: DOME_OPERA_PTZCTR_CRUISE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_CLEARPRESET, u8"this dome opt is: DOME_OPERA_PTZCTR_CLEARPRESET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_LEFTUP, u8"this dome opt is: DOME_OPERA_PTZCTR_LEFTUP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_LEFTDOWN, u8"this dome opt is: DOME_OPERA_PTZCTR_LEFTDOWN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_RIGHTUP, u8"this dome opt is: DOME_OPERA_PTZCTR_RIGHTUP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_RIGHTDOWN, u8"this dome opt is: DOME_OPERA_PTZCTR_RIGHTDOWN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_STOP, u8"this dome opt is: DOME_OPERA_PTZCTR_STOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SPEED, u8"this dome opt is: DOME_OPERA_PTZCTR_SPEED"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_ADDRESS, u8"this dome opt is: DOME_OPERA_PTZCTR_ADDRESS"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_SPEED0, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_SPEED0"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_LIMIT0, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_LIMIT0"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_START0, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_START0"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_COMPOSE, u8"this dome opt is: DOME_OPERA_PTZCTR_COMPOSE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_START_RECORD_PATTERN0, u8"this dome opt is: DOME_OPERA_PTZCTR_START_RECORD_PATTERN0"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_START_RECORD_PATTERN1, u8"this dome opt is: DOME_OPERA_PTZCTR_START_RECORD_PATTERN1"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_START_RECORD_PATTERN2, u8"this dome opt is: DOME_OPERA_PTZCTR_START_RECORD_PATTERN2"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_START_RECORD_PATTERN3, u8"this dome opt is: DOME_OPERA_PTZCTR_START_RECORD_PATTERN3"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_RUN_PATTERN, u8"this dome opt is: DOME_OPERA_PTZCTR_RUN_PATTERN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_SPEED1, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_SPEED1"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_LIMIT1, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_LIMIT1"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_START1, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_START1"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_START1, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_START1"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_SPEED2, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_SPEED2"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_LIMIT2, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_LIMIT2"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_START2, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_START2"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_SPEED3, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_SPEED3"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_LIMIT3, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_LIMIT3"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_START3, u8"this dome opt is: DOME_OPERA_PTZCTR_AUTOPAN_START3"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUX_CONTROL_OPEN, u8"this dome opt is: DOME_OPERA_PTZCTR_AUX_CONTROL_OPEN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUX_CONTROL_CLOSE, u8"this dome opt is: DOME_OPERA_PTZCTR_AUX_CONTROL_CLOSE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUX_CONTROL_MANUAL, u8"this dome opt is: DOME_OPERA_PTZCTR_AUX_CONTROL_MANUAL"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_AUX_HFILP_SETUP, u8"this dome opt is: DOME_OPERA_PTZCTR_AUX_HFILP_SETUP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_WATCHDOG_RUN, u8"this dome opt is: DOME_OPERA_PTZCTR_WATCHDOG_RUN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_WATCHDOG_CLOSE, u8"this dome opt is: DOME_OPERA_PTZCTR_WATCHDOG_CLOSE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_READ_DATA, u8"this dome opt is: DOME_OPERA_PTZCTR_READ_DATA"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA, u8"this dome opt is: DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_IRLED, u8"this dome opt is: DOME_OPERA_PTZCTR_IRLED"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_FW_INFO_REQ, u8"this dome opt is: DOME_OPERA_PTZCTR_FW_INFO_REQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_PRESET_SET, u8"this dome opt is: DOME_OPERA_PTZCTR_PRESET_SET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_PRESET_DELETE, u8"this dome opt is: DOME_OPERA_PTZCTR_PRESET_DELETE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_TOUR_START, u8"this dome opt is: DOME_OPERA_PTZCTR_TOUR_START"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_TOUR_ADD_PRESET, u8"this dome opt is: DOME_OPERA_PTZCTR_TOUR_ADD_PRESET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_TOUR_DELETE, u8"this dome opt is: DOME_OPERA_PTZCTR_TOUR_DELETE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_PRESET_GO, u8"this dome opt is: DOME_OPERA_PTZCTR_PRESET_GO"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_WATCH_POINT_SET, u8"this dome opt is: DOME_OPERA_PTZCTR_WATCH_POINT_SET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_SET_A, u8"this dome opt is: DOME_OPERA_PTZCTR_LINE_SCAN_SET_A"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_SET_B, u8"this dome opt is: DOME_OPERA_PTZCTR_LINE_SCAN_SET_B"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_START, u8"this dome opt is: DOME_OPERA_PTZCTR_LINE_SCAN_START"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_PATTERN_RECORD_START, u8"this dome opt is: DOME_OPERA_PTZCTR_PATTERN_RECORD_START"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_PATTERN_RECORD_STOP, u8"this dome opt is: DOME_OPERA_PTZCTR_PATTERN_RECORD_STOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_PATTERN_START, u8"this dome opt is: DOME_OPERA_PTZCTR_PATTERN_START"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_IRCUT_MODE, u8"this dome opt is: DOME_OPERA_PTZCTR_IRCUT_MODE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_RESET, u8"this dome opt is: DOME_OPERA_PTZCTR_RESET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_IRLEDTYPE, u8"this dome opt is: DOME_OPERA_PTZCTR_IRLEDTYPE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SONYRESPOND_POWER_INQ, u8"this dome opt is: DOME_OPERA_PTZCTR_SONYRESPOND_POWER_INQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ, u8"this dome opt is: DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_MODE_INQ, u8"this dome opt is: DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_MODE_INQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_CSMODE_INQ, u8"this dome opt is: DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_CSMODE_INQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_POS_INQ, u8"this dome opt is: DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_POS_INQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_MODE_INQ, u8"this dome opt is: DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_MODE_INQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ, u8"this dome opt is: DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_NEAR_LIMIT_INQ, u8"this dome opt is: DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_NEAR_LIMIT_INQ"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_BELTS_TIMES_CLEAR, u8"this dome opt is: DOME_OPERA_PTZCTR_BELTS_TIMES_CLEAR"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_LENS_TYPE, u8"this dome opt is: DOME_OPERA_PTZCTR_LENS_TYPE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_3D_POSITION, u8"this dome opt is: DOME_OPERA_PTZCTR_3D_POSITION"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRPIRIS_PIRIS_STOP, u8"this dome opt is: DOME_OPERA_CTRPIRIS_PIRIS_STOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRPIRIS_PIRIS_INCREASE, u8"this dome opt is: DOME_OPERA_CTRPIRIS_PIRIS_INCREASE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRPIRIS_PIRIS_REDUCE, u8"this dome opt is: DOME_OPERA_CTRPIRIS_PIRIS_REDUCE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_PIRIS_POS_GET, u8"this dome opt is: DOME_OPERA_CTRLENS_PIRIS_POS_GET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_PIRIS_POS_SET, u8"this dome opt is: DOME_OPERA_CTRLENS_PIRIS_POS_SET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_PIRIS_REDUCE, u8"this dome opt is: DOME_OPERA_CTRLENS_PIRIS_REDUCE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_PIRIS_OPTIMALVAL_GET, u8"this dome opt is: DOME_OPERA_CTRLENS_PIRIS_OPTIMALVAL_GET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_ZOOMIN, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_ZOOMIN"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_NEAR, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_NEAR"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_FAR, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_FAR"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_ONEPUSH, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_ONEPUSH"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_STOP, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_STOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_FOCUS_LOCK, u8"this dome opt is: DOME_OPERA_CTRLENS_FOCUS_LOCK"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRDOME_UP_ICR, u8"this dome opt is: DOME_OPERA_CTRDOME_UP_ICR"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRDOME_UP_FIRMWARE_VERSION, u8"this dome opt is: DOME_OPERA_CTRDOME_UP_FIRMWARE_VERSION"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRDOME_UP_POS_RAD, u8"this dome opt is: DOME_OPERA_CTRDOME_UP_POS_RAD"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRDOME_UP_UPGRADE_STATE, u8"this dome opt is: DOME_OPERA_CTRDOME_UP_UPGRADE_STATE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRDOME_UP_REPORT_CRUISE_TIME, u8"this dome opt is: DOME_OPERA_CTRDOME_UP_REPORT_CRUISE_TIME"));
		m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRDOME_UP_PRESET_STATUS_DOME, u8"this dome opt is: DOME_OPERA_CTRDOME_UP_PRESET_STATUS_DOME"));
		m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRDOME_UP_MCU_EXPORT_DATA, u8"this dome opt is: DOME_OPERA_CTRDOME_UP_MCU_EXPORT_DATA"));
        /*lwk 2022/2/18 add*/
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRMS41908_GET_ALLNEED_VAL, u8"this dome opt is: DOME_OPERA_CTRMS41908_GET_ALLNEED_VAL"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRMS41908_GET_RADPOS, u8"this dome opt is: DOME_OPERA_CTRMS41908_GET_RADPOS"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRMS41908_GET_ZOOM_VALUE, u8"this dome opt is: DOME_OPERA_CTRMS41908_GET_ZOOM_VALUE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRMS41908_GET_FIELD_ANGLEH, u8"this dome opt is: DOME_OPERA_CTRMS41908_GET_FIELD_ANGLEH"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRMS41908_GET_FIELD_ANGLEV, u8"this dome opt is: DOME_OPERA_CTRMS41908_GET_FIELD_ANGLEV"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRMS41908_SET_ONEPUSH, u8"this dome opt is: DOME_OPERA_CTRMS41908_SET_ONEPUSH"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRMS41908_SET_RADPOS, u8"this dome opt is: DOME_OPERA_CTRMS41908_SET_RADPOS"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_MCU_HEARTBEAT_SEMD, u8"this dome opt is: DOME_OPERA_MCU_HEARTBEAT_SEMD"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_REPORT_ZOOM_COMPLETE, u8"this dome opt is: DOME_OPERA_PTZCTR_REPORT_ZOOM_COMPLETE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_MCU_POWER_UPPRO, u8"this dome opt is: DOME_OPERA_MCU_POWER_UPPRO"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_TOUR_ADD_SPEED_TIME, u8"this dome opt is: DOME_OPERA_PTZCTR_TOUR_ADD_SPEED_TIME"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_PRIVATE_PRESET, u8"this dome opt is: DOME_OPERA_PTZCTR_PRIVATE_PRESET"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_CTRLENS_MINFOCUS_DISTANCE, u8"this dome opt is: DOME_OPERA_CTRLENS_MINFOCUS_DISTANCE"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_NO_OPERATION, u8"this dome opt is: DOME_OPERA_PTZCTR_NO_OPERATION"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_PARAMETER_EXPORT, u8"this dome opt is: DOME_OPERA_PTZCTR_PARAMETER_EXPORT"));
        m_mapdebuginfo.insert(std::make_pair(DOME_OPERA_PTZCTR_MCU_RADPOS_GET, u8"this dome opt is: DOME_OPERA_PTZCTR_MCU_RADPOS_GET"));

    }

    void _initMcuMsgMap()
    {
        DOMEDEBUG(DBG_LEVE_ALWAYS, "	mcumsgmap_data ok!!");
        m_mappelcoarg.clear();
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_UP, PelcoCmdParm_T{mcu_dcmd_up, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_DOWN, PelcoCmdParm_T{mcu_dcmd_down, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_LEFT, PelcoCmdParm_T{mcu_dcmd_left, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_RIGHT, PelcoCmdParm_T{mcu_dcmd_right, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_LEFTUP, PelcoCmdParm_T{mcu_dcmd_leftup, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_LEFTDOWN, PelcoCmdParm_T{mcu_dcmd_leftdown, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_RIGHTUP, PelcoCmdParm_T{mcu_dcmd_rightup, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_RIGHTDOWN, PelcoCmdParm_T{mcu_dcmd_rightdown, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_STOP, PelcoCmdParm_T{mcu_dcmd_stop, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_IRIS_OPEN, PelcoCmdParm_T{mcu_dcmd_iris_open, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_IRIS_CLOSE, PelcoCmdParm_T{mcu_dcmd_iris_close, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_ZOOM_IN, PelcoCmdParm_T{mcu_dcmd_zoom_in, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_ZOOM_OUT, PelcoCmdParm_T{mcu_dcmd_zoom_out, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_FOCUS_NEAR, PelcoCmdParm_T{mcu_dcmd_focus_near, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_FOCUS_FAR, PelcoCmdParm_T{mcu_dcmd_focus_far, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_PRESET_DELETE, PelcoCmdParm_T{mcu_dcmd_preset_delete, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_PRESET_SET, PelcoCmdParm_T{mcu_dcmd_preset_set, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        //m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_RECALL, PelcoCmdParm_T{mcu_dcmd_zoom_in, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_CRUISE, PelcoCmdParm_T{mcu_dcmd_cruise, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_CLEARPRESET, PelcoCmdParm_T{mcu_dcmd_clearpreset, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_START_RECORD_PATTERN0, PelcoCmdParm_T{mcu_dcmd_start_record_pattern0, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_RUN_PATTERN, PelcoCmdParm_T{mcu_dcmd_run_pattern, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_TOUR_ADD_PRESET, PelcoCmdParm_T{mcu_dcmd_tour_add_preset, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_AUTOPAN_START, PelcoCmdParm_T{mcu_dcmd_autopan_start, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA, PelcoCmdParm_T{mcu_dcmd_load_default_data, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_IRLED, PelcoCmdParm_T{mcu_dcmd_irled, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_IRLEDTYPE, PelcoCmdParm_T{mcu_dcmd_irledtype, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_FW_INFO_REQ, PelcoCmdParm_T{mcu_dcmd_fw_info_req, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_TOUR_DELETE, PelcoCmdParm_T{mcu_dcmd_tour_delete, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_TOUR_START, PelcoCmdParm_T{mcu_dcmd_tour_start, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_PRESET_GO, PelcoCmdParm_T{mcu_dcmd_preset_go, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_WATCH_POINT_SET, PelcoCmdParm_T{mcu_dcmd_watch_point_set, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_SET_A, PelcoCmdParm_T{mcu_dcmd_line_scan_set_a, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_SET_B, PelcoCmdParm_T{mcu_dcmd_line_scan_set_b, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_LINE_SCAN_START, PelcoCmdParm_T{mcu_dcmd_line_scan_start, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_PATTERN_RECORD_START, PelcoCmdParm_T{mcu_dcmd_pattern_record_start, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_PATTERN_RECORD_STOP, PelcoCmdParm_T{mcu_dcmd_pattern_record_stop, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_PATTERN_START, PelcoCmdParm_T{mcu_dcmd_pattern_start, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_IRCUT_MODE, PelcoCmdParm_T{mcu_dcmd_ircut_mode, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_RESET, PelcoCmdParm_T{mcu_dcmd_reset, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_BELTS_TIMES_CLEAR, PelcoCmdParm_T{mcu_dcmd_belts_times_clear, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));/*0x01,0x01*/
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_LENS_TYPE, PelcoCmdParm_T{mcu_dcmd_lens_type, std::tuple<codeargpos, codeargpos>(arg_pos_5, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_MCU_HEARTBEAT_SEMD, PelcoCmdParm_T{mcu_dcmd_mcu_heartbeat, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_REPORT_ZOOM_COMPLETE, PelcoCmdParm_T{mcu_dcmd_zoom_complete, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));  
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_MCU_POWER_UPPRO, PelcoCmdParm_T{mcu_dcmd_power_uppro, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));  
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_TOUR_ADD_SPEED_TIME, PelcoCmdParm_T{mcu_dcmd_tour_add_speed_time, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_PRIVATE_PRESET, PelcoCmdParm_T{mcu_dcmd_private_preset, std::tuple<codeargpos, codeargpos>(arg_pos_4, arg_pos_5)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_PARAMETER_EXPORT, PelcoCmdParm_T{mcu_dcmd_parameter_export, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));
        m_mappelcoarg.insert(std::make_pair(DOME_OPERA_PTZCTR_MCU_RADPOS_GET, PelcoCmdParm_T{mcu_dcmd_mcu_pos_rad_get, std::tuple<codeargpos, codeargpos>(arg_pos_none, arg_pos_none)}));

    }

    void _initDebugOperaMap()
    {
        DOMEDEBUG(DBG_LEVE_ALWAYS, "	debugoperamap_data ok!!");
        m_mapdebugcmd.clear();
        m_mapdebugcmd.insert(std::make_pair(string(u8"get_debug_leve"), DOME_DEBUG_TEST_CMD_GET_DEBUG_LEVE));
        m_mapdebugcmd.insert(std::make_pair(string(u8"set_debug_leve"), DOME_DEBUG_TEST_CMD_SET_DEBUG_LEVE));
        m_mapdebugcmd.insert(std::make_pair(string(u8"get_mcu_type"), DOME_DEBUG_TEST_CMD_GET_MCU_TYPE));
        m_mapdebugcmd.insert(std::make_pair(string(u8"get_mcu_vesion"),DOME_DEBUG_TEST_CMD_GET_MCU_VESION));
        m_mapdebugcmd.insert(std::make_pair(string(u8"get_belt_times"), DOME_DEBUG_TEST_CMD_GET_BELT_TIMES));
        m_mapdebugcmd.insert(std::make_pair(string(u8"get_domemanage_vesion"),DOME_DEBUG_TEST_CMD_GET_DOMEMANAGE_VESION));
        m_mapdebugcmd.insert(std::make_pair(string(u8"set_belt_times"),DOME_DEBUG_TEST_CMD_SET_BELT_TIMES));
        m_mapdebugcmd.insert(std::make_pair(string(u8"get_belt_times_max"),DOME_DEBUG_TEST_CMD_GET_BELT_TIMES_MAX));
        m_mapdebugcmd.insert(std::make_pair(string(u8"set_belt_times_max"),DOME_DEBUG_TEST_CMD_SET_BELT_TIMES_MAX));
        m_mapdebugcmd.insert(std::make_pair(string(u8"tour_test"),DOME_DEBUG_TEST_CMD_TOUR_TEST));
        m_mapdebugcmd.insert(std::make_pair(string(u8"rad_test"),DOME_DEBUG_TEST_CMD_POSRAD_TEST));
        m_mapdebugcmd.insert(std::make_pair(string(u8"get_point_times_num"),DOME_DEBUG_TEST_CMD_GET_POINT_TIMES_INFO));
        m_mapdebugcmd.insert(std::make_pair(string(u8"set_point_times_num"),DOME_DEBUG_TEST_CMD_SET_POINT_TIMES_NUM));
        m_mapdebugcmd.insert(std::make_pair(string(u8"set_heartbeat_stop"),DOME_DEBUG_TEST_CMD_SET_HEARTBEAT_STOP));
        m_mapdebugcmd.insert(std::make_pair(string(u8"help"),DOME_DEBUG_TEST_CMD_HELP));
    }

    void _initDataCtrl()
    {
        if(binit)
        {
            DOMEDEBUG(DBG_LEVE_ERR, "	_data is init!!");
            return;
        }

        m_maponvifoperadome.clear();
        m_maprsprioperadome.clear();
        m_maphttpapioperadome.clear();


        // _initDebugMsgMap();
        // _initMcuMsgMap();
        // _initDebugOperaMap();

        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_STOP, DOME_OPERA_PTZCTR_STOP));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_UP, DOME_OPERA_PTZCTR_UP));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_DOWN, DOME_OPERA_PTZCTR_DOWN));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_LEFT, DOME_OPERA_PTZCTR_LEFT));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_RIGHT, DOME_OPERA_PTZCTR_RIGHT));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_LEFT_UP, DOME_OPERA_PTZCTR_LEFTUP));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_LEFT_DOWN, DOME_OPERA_PTZCTR_LEFTDOWN));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_RIGHT_UP, DOME_OPERA_PTZCTR_RIGHTUP));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_RIGHT_DOWN, DOME_OPERA_PTZCTR_RIGHTDOWN));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_ZOOM_IN, DOME_OPERA_PTZCTR_ZOOM_IN));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_ZOOM_OUT, DOME_OPERA_PTZCTR_ZOOM_OUT));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_FOCUS_NEAR, DOME_OPERA_PTZCTR_FOCUS_NEAR));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_FOCUS_FAR, DOME_OPERA_PTZCTR_FOCUS_FAR));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_IRIS_ADD, DOME_OPERA_PTZCTR_IRIS_OPEN));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_IRIS_REDUCE, DOME_OPERA_PTZCTR_IRIS_CLOSE));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_PERSET_POINT, DOME_OPERA_PTZCTR_PRESET_SET));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_CLEAR_POINT, DOME_OPERA_PTZCTR_PRESET_DELETE));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_GOTO_POINT, DOME_OPERA_PTZCTR_PRESET_GO));
         
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_AUTO_RUN, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_STOP_ALL, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_SET_PATTER, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_SAVE_PATTER, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_RUN_PATTER, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_SET_AREASCAN_START, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_SET_AREASCAN_END, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_RUN_AREASCAN, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_ONVIF_PTZ_RUN_AUTOCRUISE, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_KEEP_WATCH_ON, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_KEEP_WATCH_OFF, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_OPEN_LOW_LIGHT, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_OPEN_COMMON_LIGHT, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_CAMERA_RESET, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_SET_ZOOM_SPEED, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_SET_FOCUS_SPEED, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_AUTO_FOCUS_ON, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_AUTO_FOCUS_OFF, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_AUTO_IRIS_ON, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_AUTO_IRIS_OFF, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_BACKLIGHT_ON, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_BACKLIGHT_OFF, DOME_OPERA_PTZCTR_MAX));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_SET_SHUTTER_SPEED, DOME_OPERA_PTZCTR_MAX));
        /*2022/1/26 lwk add*/
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_DF_FOCUS_ZOOM_STOP, DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_DF_FOCUS_FOCUS_STOP, DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_DF_FOCUS_STOP, DOME_OPERA_CTRLENS_FOCUS_STOP));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_DF_FOCUS_ONEPUSH, DOME_OPERA_CTRLENS_FOCUS_ONEPUSH));
        /*2022/2/11 lwk add*/
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_CTRL_TOUR_DELETE, DOME_OPERA_PTZCTR_TOUR_DELETE));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_CTRL_TOUR_ADD_PRESET, DOME_OPERA_PTZCTR_TOUR_ADD_PRESET));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_CTRL_TOUR_START, DOME_OPERA_PTZCTR_TOUR_START));
        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_CTRL_TOUR_STOP, DOME_OPERA_PTZCTR_STOP));

        m_maponvifoperadome.insert(std::make_pair(DOME_ONVIF_PTZ_COUNT, DOME_OPERA_PTZCTR_MAX));

        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_UP, DOME_OPERA_PTZCTR_UP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_DOWN, DOME_OPERA_PTZCTR_DOWN));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_LEFT, DOME_OPERA_PTZCTR_LEFT));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_RIGHT, DOME_OPERA_PTZCTR_RIGHT));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_UPLEFT, DOME_OPERA_PTZCTR_LEFTUP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_UPRIGHT, DOME_OPERA_PTZCTR_RIGHTUP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_DOWNLEFT, DOME_OPERA_PTZCTR_LEFTDOWN));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_DOWNRIGHT, DOME_OPERA_PTZCTR_RIGHTDOWN));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_UP, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_DOWN, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_LEFT, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_RIGHT, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_UPLEFT, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_UPRIGHT, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_DOWNLEFT, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_DOWNRIGHT, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_ZOOMIN, DOME_OPERA_PTZCTR_ZOOM_IN));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_ZOOMIN, DOME_OPERA_PTZCTR_FOCUS_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_ZOOMOUT, DOME_OPERA_PTZCTR_ZOOM_OUT));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_ZOOMOUT, DOME_OPERA_PTZCTR_FOCUS_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_FOCUSNEAR, DOME_OPERA_PTZCTR_FOCUS_NEAR));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_FOCUSNEAR, DOME_OPERA_PTZCTR_FOCUS_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_FOCUSFAR, DOME_OPERA_PTZCTR_FOCUS_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_FOCUSFAR, DOME_OPERA_PTZCTR_FOCUS_FAR));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_ZOOM_MOVE, DOME_OPERA_PTZCTR_ZOOM_IN));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_ZOOM_MOVE, DOME_OPERA_PTZCTR_ZOOM_OUT));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_ZOOM_MOVE, DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_FOCUS_MOVE, DOME_OPERA_PTZCTR_FOCUS_NEAR));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_FOCUS_MOVE, DOME_OPERA_PTZCTR_FOCUS_FAR));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_FOCUS_MOVE, DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_IRISOPEN, DOME_OPERA_CTRPIRIS_PIRIS_INCREASE));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_IRISOPEN, DOME_OPERA_CTRPIRIS_PIRIS_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_IRISCLOSE, DOME_OPERA_CTRPIRIS_PIRIS_REDUCE));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_IRISCLOSE, DOME_OPERA_CTRPIRIS_PIRIS_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_AUTOSCAN, DOME_OPERA_PTZCTR_AUTOPAN_START));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_AUTOSCAN, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_CRUISE, DOME_OPERA_PTZCTR_RECALL));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_CRUISE, DOME_OPERA_PTZCTR_LINE_SCAN_START));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_CRUISE, DOME_OPERA_PTZCTR_AUTOPAN_START));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_CRUISE, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_SETPRESET, DOME_OPERA_PTZCTR_WATCH_POINT_SET));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_SETPRESET, DOME_OPERA_PTZCTR_PRESET_SET));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_SETPRESET, DOME_OPERA_PTZCTR_TOUR_DELETE));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_SETPRESET, DOME_OPERA_PTZCTR_TOUR_ADD_PRESET));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_CLEARPRESET, DOME_OPERA_PTZCTR_PRESET_DELETE));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_CALLPRESET, DOME_OPERA_PTZCTR_PRESET_GO));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_LOCKFOCUS, DOME_OPERA_CTRLENS_FOCUS_LOCK));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_LINESCANSETA, DOME_OPERA_PTZCTR_LINE_SCAN_SET_A));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_LINESCANSETB, DOME_OPERA_PTZCTR_LINE_SCAN_SET_B));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_TOUR_START, DOME_OPERA_PTZCTR_TOUR_START));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_PATTERN_RECORD_START, DOME_OPERA_PTZCTR_PATTERN_RECORD_START));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_PATTERN_RECORD_STOP, DOME_OPERA_PTZCTR_PATTERN_RECORD_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_PATTERN_START, DOME_OPERA_PTZCTR_PATTERN_START));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CMD_DEFAULT, DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_3D_POSITION, DOME_OPERA_PTZCTR_3D_POSITION));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_TOUR_STOP, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_PATTERN_STOP, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_QUICKUSE_AUTOFOCUS, DOME_OPERA_CTRLENS_FOCUS_ONEPUSH));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_QUICKUSE_WATCHMODESTOP, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_WATCHMODE_CRUISESTOP, DOME_OPERA_PTZCTR_STOP));
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_ZOOM_POSITION, DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION));
        /*2022/1/26 lwk add*/
        m_maprsprioperadome.insert(std::make_pair(DOME_RSPRIVATE_CTRL_CALIBRATION_SETTING, DOME_OPERA_CTRLENS_FOCUS_LOCK));

        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PRESET_SET, DOME_OPERA_PTZCTR_PRESET_SET));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PRESETPOINT_CHANGENAME, DOME_OPERA_PTZCTR_MAX));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CLEARPRESET, DOME_OPERA_PTZCTR_PRESET_DELETE));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_CALLPRESET, DOME_OPERA_PTZCTR_PRESET_GO));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_TOUR_DELETE, DOME_OPERA_PTZCTR_TOUR_DELETE));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_TOUR_ADD_PRESET, DOME_OPERA_PTZCTR_TOUR_ADD_PRESET));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_TOUR_START, DOME_OPERA_PTZCTR_TOUR_START));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_TOUR_STOP, DOME_OPERA_PTZCTR_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_AUTOSCAN_START, DOME_OPERA_PTZCTR_AUTOPAN_START));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_AUTOSCAN_STOP, DOME_OPERA_PTZCTR_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PATTERN_RECORD_START, DOME_OPERA_PTZCTR_PATTERN_RECORD_START));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP, DOME_OPERA_PTZCTR_PATTERN_RECORD_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PATTERN_START, DOME_OPERA_PTZCTR_PATTERN_START));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PATTERN_STOP, DOME_OPERA_PTZCTR_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_LINESCANSETA, DOME_OPERA_PTZCTR_LINE_SCAN_SET_A));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_LINESCANSETB, DOME_OPERA_PTZCTR_LINE_SCAN_SET_B));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_LINESCANSMALLRAD, DOME_OPERA_PTZCTR_LINE_SCAN_START));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_LINESCANBIGRAD, DOME_OPERA_PTZCTR_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART, DOME_OPERA_PTZCTR_MAX));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP, DOME_OPERA_PTZCTR_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART, DOME_OPERA_PTZCTR_MAX));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP, DOME_OPERA_PTZCTR_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_WATCHPOINT_ADD, DOME_OPERA_PTZCTR_WATCH_POINT_SET));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_STOP, DOME_OPERA_PTZCTR_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_UP, DOME_OPERA_PTZCTR_UP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_DOWN, DOME_OPERA_PTZCTR_DOWN));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_LEFT, DOME_OPERA_PTZCTR_LEFT));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_RIGHT, DOME_OPERA_PTZCTR_RIGHT));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_UPLEFT, DOME_OPERA_PTZCTR_LEFTUP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_UPRIGHT, DOME_OPERA_PTZCTR_RIGHTUP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_DOWNLEFT, DOME_OPERA_PTZCTR_LEFTDOWN));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_DOWNRIGHT, DOME_OPERA_PTZCTR_RIGHTDOWN));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_ZOOMIN, DOME_OPERA_PTZCTR_ZOOM_IN));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_ZOOMOUT, DOME_OPERA_PTZCTR_ZOOM_OUT));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_FOCUSNEAR, DOME_OPERA_PTZCTR_FOCUS_NEAR));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_FOCUSFAR, DOME_OPERA_PTZCTR_FOCUS_FAR));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_IRISOPEN, DOME_OPERA_CTRPIRIS_PIRIS_REDUCE));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_IRISCLOSE, DOME_OPERA_CTRPIRIS_PIRIS_INCREASE));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_IRISSTOP, DOME_OPERA_CTRPIRIS_PIRIS_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_QUICKUSE_AUTOFOCUS, DOME_OPERA_CTRLENS_FOCUS_ONEPUSH));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CMD_DEFAULT, DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_3D_POSITION, DOME_OPERA_PTZCTR_3D_POSITION));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_QUICKUSE_3DPOSITION, DOME_OPERA_PTZCTR_3D_POSITION));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_QUICKUSE_MANUALHUMANTRACE, DOME_OPERA_PTZCTR_3D_POSITION));
        /*2022/1/27 lwk add*/
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CTRLENS_FOCUS_STOP, DOME_OPERA_CTRLENS_FOCUS_STOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CTRLENS_FOCUS_ZOOMSTOP, DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CTRLENS_FOCUS_FOCUSSTOP, DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_QUICKUSE_LENSRESET, DOME_OPERA_CTRLENS_FOCUS_LENSRESET));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_WATCHMODE_SAVE, DOME_OPERA_PTZCTR_MAX));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_TOUR_SAVE, DOME_OPERA_PTZCTR_TOUR_SAVE));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PATTERN_DELETE, DOME_OPERA_PTZCTR_MAX));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, DOME_OPERA_PTZCTR_PRIVATE_PRESET));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_CTRLENS_MINFOCUS_DISTANCE, DOME_OPERA_CTRLENS_MINFOCUS_DISTANCE));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_NO_OPERATION, DOME_OPERA_PTZCTR_NO_OPERATION));
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_PARAMETER_EXPORT, DOME_OPERA_PTZCTR_PARAMETER_EXPORT));
        
        m_maphttpapioperadome.insert(std::make_pair(DOME_HTTPAPI_CTRL_Count, DOME_OPERA_PTZCTR_MAX));

        binit = true;
    }

    void _deinitDataCtrl()
    {
        if(binit)
        {
            binit = false;
            m_maponvifoperadome.clear();
            m_maprsprioperadome.clear();
            m_maphttpapioperadome.clear();
            if(m_isInitDebugMsgMapFg)
            {
                std::lock_guard<std::mutex> lock(m_debugInfoLock);
                m_mapdebuginfo.clear();
                m_isInitDebugMsgMapFg = false;
            }

            if(m_isInitDebugOperaMapFg)
            {
                std::lock_guard<std::mutex> lock(m_debugCmdLock);
                m_mapdebugcmd.clear();
                m_isInitDebugOperaMapFg = false;
            }

             if(m_isInitMcuMsgMapFg)
            {
                std::lock_guard<std::mutex> lock(m_pelcoArgLock);
                m_mappelcoarg.clear();
                m_isInitMcuMsgMapFg = false;
            }
            DOMEDEBUG(DBG_LEVE_ALWAYS, "	deinit_data ok!!");
        }
    }

    const multimap<const DOME_ONVIF_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>& _getOnvifOperaDomeMap(void) const
    {
        return m_maponvifoperadome;
    }

    // const auto _getOnvifOperaDomeMap(void) const
    // -> decltype(m_maponvifoperadome)
    // {
    //     return m_maponvifoperadome;
    // }

    const multimap<const DOME_RSPRIVATE_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>& _getRsprivOperaDomeMap(void) const
    {
        return m_maprsprioperadome;
    }

    const unordered_map<const DOME_HTTPAPI_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E, std::hash<int>>& _getHttpApiOperaDomeMap(void) const
    {
        return m_maphttpapioperadome;
    }

    const unordered_map<const DOME_OPERA_CTRL_CMD_E, const char* const, std::hash<int>>& _getDomeDebugInfoMap(void)
    {
        std::lock_guard<std::mutex> lock(m_debugInfoLock);
        if(!m_isInitDebugMsgMapFg)
        {
            if(binit)
            {
                _initDebugMsgMap();
                m_isInitDebugMsgMapFg = true;
            }
        }
        return m_mapdebuginfo;
    }

    const unordered_map<const string, DOME_DEBUG_TEST_CMD_E, std::hash<string>>& _getDomeDebugCmdMap(void)
    {
        std::lock_guard<std::mutex> lock(m_debugCmdLock);
        if(!m_isInitDebugOperaMapFg)
        {
            if(binit)
            {
                _initDebugOperaMap();
                m_isInitDebugOperaMapFg = true;
            }
        }
        return m_mapdebugcmd;
    }

    const unordered_map<const DOME_OPERA_CTRL_CMD_E, PelcoCmdParm_T, std::hash<int>>& _getPelcoArgMap(void)
    {
        std::lock_guard<std::mutex> lock(m_pelcoArgLock);
        if(!m_isInitMcuMsgMapFg)
        {
            if(binit)
            {
                _initMcuMsgMap();
                m_isInitMcuMsgMapFg = true;
            }
        }
        return m_mappelcoarg;
    }

};



datactrl::datactrl():m_impl(std::make_unique<impl>())
{}

datactrl::~datactrl() noexcept
{}

void datactrl::init()
{
    m_impl->_initDataCtrl();
    DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_data ok!!");
}

void datactrl::deinit()
{
    return m_impl->_deinitDataCtrl();
}


// const auto datactrl::GetOnvifOperaDomeMap(void) const
// -> decltype(MultMapOnvifType)
// {
//     return m_impl->_getOnvifOperaDomeMap();
// }

const multimap<const DOME_ONVIF_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>& datactrl::GetOnvifOperaDomeMap(void) const
{
    return m_impl->_getOnvifOperaDomeMap();
}

const multimap<const DOME_RSPRIVATE_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>& datactrl::GetRsprivOperaDomeMap(void) const
{
    return m_impl->_getRsprivOperaDomeMap();
}

const unordered_map<const DOME_HTTPAPI_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E, std::hash<int>>& datactrl::GetHttpApiOperaDomeMap(void) const
{
    return m_impl->_getHttpApiOperaDomeMap();
}

const unordered_map<const DOME_OPERA_CTRL_CMD_E, const char* const, std::hash<int>>& datactrl::GetDomeDebugInfoMap(void) const
{
    return m_impl->_getDomeDebugInfoMap();
}

const unordered_map<const string, DOME_DEBUG_TEST_CMD_E, std::hash<string>>& datactrl::GetDomeDebugCmdMap(void) const
{
    return m_impl->_getDomeDebugCmdMap();
}

const unordered_map<const DOME_OPERA_CTRL_CMD_E, PelcoCmdParm_T, std::hash<int>>& datactrl::GetPelcoArgMap(void) const
{
    return m_impl->_getPelcoArgMap();
}
