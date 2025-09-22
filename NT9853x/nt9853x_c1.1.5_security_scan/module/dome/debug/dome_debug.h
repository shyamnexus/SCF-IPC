/*
 * echo "get_belt_times" > dome_cmd
 *
 */
#pragma once

#include <chrono>
#include <thread>
#include <unordered_map>

#include "dome_impl.h"


typedef enum
{
    DOME_DEBUG_TEST_CMD_GET_DEBUG_LEVE,
    DOME_DEBUG_TEST_CMD_SET_DEBUG_LEVE,
    DOME_DEBUG_TEST_CMD_GET_MCU_TYPE,
    DOME_DEBUG_TEST_CMD_GET_MCU_VESION,
    DOME_DEBUG_TEST_CMD_GET_BELT_TIMES,
    DOME_DEBUG_TEST_CMD_GET_DOMEMANAGE_VESION,
    DOME_DEBUG_TEST_CMD_SET_BELT_TIMES,
    DOME_DEBUG_TEST_CMD_GET_BELT_TIMES_MAX,
    DOME_DEBUG_TEST_CMD_SET_BELT_TIMES_MAX,
    DOME_DEBUG_TEST_CMD_TOUR_TEST,
    DOME_DEBUG_TEST_CMD_POSRAD_TEST,
    DOME_DEBUG_TEST_CMD_HELP,
    DOME_DEBUG_TEST_CMD_GET_POINT_TIMES_INFO,
    DOME_DEBUG_TEST_CMD_SET_POINT_TIMES_NUM,
    DOME_DEBUG_TEST_CMD_SET_HEARTBEAT_STOP,  
	DOME_DEBUG_TEST_CMD_MAX,
}DOME_DEBUG_TEST_CMD_E;

namespace domeglobal
{
    bool gFuncleveldebugprintf(const int leve);
    const char* gFuncdebugfgprintf(const int leve);
}


#define DBG_DOME_FG	        u8"[DOMEMANAGE]"		     
#define DBG_DOME_FG_ERR	    u8"[DOMEMANAGE:ERR]"		 
#define DBG_DOME_FG_WRN	    u8"[DOMEMANAGE:WRN]"		 
#define DBG_DOME_FG_INFO	u8"[DOMEMANAGE:INFO]"		 
#define DBG_DOME_FG_MSG	    u8"[DOMEMANAGE:MSG]"		 

#define DBG_LEVE_ALWAYS     (0x00)   
#define DBG_LEVE_ERR        (0x01)   
#define DBG_LEVE_WRN        (0x02)  /**/
#define DBG_LEVE_INFO       (0x03)
#define DBG_LEVE_MSG        (0x04)

#define DEFLUATE_DBG_LEVE       DBG_LEVE_WRN
 
#define DBG_COLOR_NONE          "\033[0m"
#define DBG_COLOR_BLACK         "\033[1;30m"
#define DBG_COLOR_RED           "\033[1;31m"
#define DBG_COLOR_GREEN         "\033[1;32m"
#define DBG_COLOR_YELLOW        "\033[1;33m"
#define DBG_COLOR_BLUE          "\033[1;34m"
#define DBG_COLOR_PURPLE        "\033[1;35m"
#define DBG_COLOR_CYAN          "\033[1;36m"
#define DBG_COLOR_WHITE         "\033[1;37m"

#define DOME_DEBUG_CMD_PATH "/var/run/dome_cmd"

#ifdef NO_DEBUG
#define DOMEDEBUG(level, str,...)
#else
#define DOMEDEBUG(level, str,...)\
    do\
	{\
        if(domeglobal::gFuncleveldebugprintf(level))\
        {\
            const char* pcolor = DBG_COLOR_NONE;\
            if(level == DBG_LEVE_ERR)\
            {\
                pcolor = DBG_COLOR_RED;\
            }\
            else if(level == DBG_LEVE_WRN)\
            {\
                pcolor = DBG_COLOR_YELLOW;\
            }\
            else if(level == DBG_LEVE_ALWAYS)\
            {\
                pcolor = DBG_COLOR_GREEN;\
            }\
            CDEBUG(pcolor, str, ##__VA_ARGS__);\
        }\
	}\
    while(0)
#endif

// Timestamp for debug
#define PRINT_TIMESTAMP(fmt, ...) \
    do{ \
        struct timespec ts; \
        clock_gettime(CLOCK_MONOTONIC, &ts); \
        printf("%s (%ld.%03ld)\n", fmt, ts.tv_sec, (ts.tv_nsec)/1000000, ##__VA_ARGS__); \
    }while(0)

__attribute__((unused))static struct timespec __last_ts;
#define PRINT_TIME_START() \
    do{ \
        clock_gettime(CLOCK_MONOTONIC, &__last_ts); \
    }while(0)
#define PRINT_TIME_END(fmt, ...) \
    do{ \
        struct timespec ts; \
        clock_gettime(CLOCK_MONOTONIC, &ts); \
        printf("%s (%ldms)\n", fmt, ts.tv_sec * 1000 + ts.tv_nsec / 1000000 - __last_ts.tv_sec * 1000 - __last_ts.tv_nsec / 1000000, ##__VA_ARGS__); \
    }while(0)

class debugTimerBase
{
private:
    /* data */
    std::chrono::system_clock::time_point m_start;
public:
    debugTimerBase(/* args */) : m_start(std::chrono::system_clock::time_point::min())
    {}
    ~debugTimerBase()
    {}
    void clear()
    {
        m_start = std::chrono::system_clock::time_point::min();
    }
    bool IsStarted() const
    {
        return (m_start.time_since_epoch() != std::chrono::system_clock::duration(0));
    }
    void start()
    {
        m_start = std::chrono::system_clock::now();
    }
    unsigned long GetMs()
    {
        if (IsStarted())
        {
            std::chrono::system_clock::duration diff;
            diff = std::chrono::system_clock::now() - m_start;
            return (unsigned)(std::chrono::duration_cast<std::chrono::milliseconds>(diff).count());
        }
        return 0;
    }
};

class debugTest : public CDomeSingleton<debugTest>
{
public:
    debugTest():m_brun(false),m_bread(false),m_fd(0),m_mucHeartbeatStop(false)
    {}
    ~debugTest(){}
    void start(const std::function<const unordered_map<const DOME_OPERA_CTRL_CMD_E, const char* const, std::hash<int>>&(void)>& func);
    void stop();
    const bool& getDebugHeartbeatStop()const;
    const char* const operactrlcmd2str(const DOME_OPERA_CTRL_CMD_E& cmd);
private:
    static void debugTestProcessThread(void *para);
    void debugTestProcessTask();
    void userdebugCmdHandle();
private:
    bool                            m_brun;
    bool                            m_bread;
    bool                            m_mucHeartbeatStop;
    int                             m_fd;
    std::vector<string>             m_vecCmdLine;
    std::vector<int>                m_verCmddata;
    std::shared_ptr<std::thread>    m_Thread;
    std::function<const unordered_map<const DOME_OPERA_CTRL_CMD_E, const char* const, std::hash<int>>&(void)>   m_funcGetDomeDebugInfoMap;
};

