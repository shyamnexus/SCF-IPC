#pragma once

#include "dome_common.h"


class datactrl : public CDomeSingleton<datactrl>
{
public:
    //using MultMapOnvifType = multimap<const DOME_ONVIF_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>;
public:
    void  init();
    void  deinit();
    const multimap<const DOME_ONVIF_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>& GetOnvifOperaDomeMap(void) const;
    //const auto GetOnvifOperaDomeMap(void) const;

    const multimap<const DOME_RSPRIVATE_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E>& GetRsprivOperaDomeMap(void) const;
    const unordered_map<const DOME_HTTPAPI_CTRLCMD_E, DOME_OPERA_CTRL_CMD_E, std::hash<int>>& GetHttpApiOperaDomeMap(void) const;
    const unordered_map<const DOME_OPERA_CTRL_CMD_E, const char* const, std::hash<int>>& GetDomeDebugInfoMap(void) const;
    const unordered_map<const string, DOME_DEBUG_TEST_CMD_E, std::hash<string>>& GetDomeDebugCmdMap(void) const;
    const unordered_map<const DOME_OPERA_CTRL_CMD_E, PelcoCmdParm_T, std::hash<int>>& GetPelcoArgMap(void) const;
public:
    explicit datactrl();
    datactrl(const datactrl&c) = delete;
    explicit datactrl(datactrl&&c) = default;
    datactrl& operator=(const datactrl&c) = delete;
    datactrl& operator=(datactrl&&c) = default;
    ~datactrl();
private:
    /* data */
    class impl;
    std::unique_ptr<impl> m_impl;
};

