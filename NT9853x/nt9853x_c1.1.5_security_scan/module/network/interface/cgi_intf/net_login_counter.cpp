#include "net_login_counter.h"
#include "commonfunc.h"

#include <boost/asio.hpp>
#include <thread>
#include <sl/std/functional>
#include <sys/prctl.h>
#include "json_param_manage.h"

static boost::asio::io_context& get_context()
{
    static boost::asio::io_context context;
    static std::thread s([]() 
    {
        context.get_executor().on_work_started();
        prctl(PR_SET_NAME, (unsigned long)"NetLoginCounter");
        context.run();
    });

    return context;
}

#define COUNTER_THREAD_ENSURE(...)                                              \
if (!get_context().get_executor().running_in_this_thread())                     \
{                                                                               \
    boost::asio::post(get_context(), std::bind_front(__VA_ARGS__));             \
    return;                                                                     \
}                                                                               \

NetLoginCounter::NetLoginCounter() : m_timer(get_context())
{
    init();
}

void NetLoginCounter::init()
{
	const IpcSysJsonPara::UserInfo_t* pstUserInfo = NULL;
	GetStructPtrM(pstUserInfo, IpcSysJsonPara::UserInfo_t, IpcSysJsonPara::TYPE_USERLOGININFO);
    for(RS_S32 i = 0; i < MAX_USER_NUM; ++i)
    {
        for (RS_S32 j = 0; j < 10; ++j)
        {
            std::string ip = pstUserInfo[i].LoginInfo[j].LoginIPAddr;
            m_lockTimeMap[i].insert(std::make_pair(ip, VerifyInfo_t()));
        }
    }

    m_timer.expires_after(std::chrono::seconds(1));
    m_timer.async_wait(std::bind(&NetLoginCounter::on_timer, this));
}

void NetLoginCounter::on_timer()
{
    for(RS_S32 i = 0; i < MAX_USER_NUM; ++i)
    {
        auto it_user = m_lockTimeMap.find(i);
        if (it_user != m_lockTimeMap.end())
        {
            for (auto &it : it_user->second)
            {
                if (it.second.LockTime > 0)
                    it.second.LockTime--;

                if (it.second.ErrorCount >= USER_LOGIN_LIMIT_COUNTER && it.second.LockTime <= 0)
                    it.second.ErrorCount = 0;
            }
        }
    }

    m_timer.expires_after(std::chrono::seconds(1));
    m_timer.async_wait(std::bind(&NetLoginCounter::on_timer, this));
}

RS_S32 NetLoginCounter::getLockValue(RS_S32 userId, const std::string &ip, VerifyInfo_TYPE_E type)
{
    auto it_user = m_lockTimeMap.find(userId);
    if (it_user == m_lockTimeMap.end())
    {
        return -1;
    }

    auto it_info = it_user->second.find(ip);
    if (it_info != it_user->second.end())
    {
        return  VT_COUNT == type ? it_info->second.ErrorCount : it_info->second.LockTime;
    }
    else
    {
        return  VT_COUNT == type ? it_user->second["unknown"].ErrorCount : it_user->second["unknown"].LockTime;
    }
}

void NetLoginCounter::setLockValue(RS_S32 userId, const std::string &ip, VerifyInfo_TYPE_E type, RS_S32 value)
{
    COUNTER_THREAD_ENSURE(&NetLoginCounter::setLockValue, this, userId, ip, type, value);

    auto it_user = m_lockTimeMap.find(userId);
    if (it_user == m_lockTimeMap.end())
    {
        return;
    }

    auto it_info = it_user->second.find(ip);
    if (it_info == it_user->second.end())
    {
        if (VT_COUNT == type)
            it_user->second["unknown"].ErrorCount = value;
        else
            it_user->second["unknown"].LockTime = value;
    }
    else
    {
        if (VT_COUNT == type)
        {
            it_info->second.ErrorCount = value;
        }
        else
        {
            it_info->second.LockTime = value;

            /*     ,        , unknown       (  ,        )
            if (USER_LOCK_TIME == value)
            {
                eraseInfo(userId, ip);
                it_user->second["unknown"].LockTime = USER_LOCK_TIME;
            }
            */
        }
    }
}

void NetLoginCounter::loginSuccess(RS_S32 userId, const std::string &ip)
{
    COUNTER_THREAD_ENSURE(&NetLoginCounter::loginSuccess, this, userId, ip);

    auto it_user = m_lockTimeMap.find(userId);
    if (it_user == m_lockTimeMap.end())
    {
        return;
    }

    VerifyInfo_t verInfo{};
    it_user->second[ip] = verInfo;
    insertInfo(userId, ip);
}

void NetLoginCounter::insertInfo(RS_S32 userId, const std::string &ip)
{
    if (ip == "unknown")
        return;

    std::map<RS_SLONG, RS_S32> timeMap;
	IpcSysJsonPara::UserInfo_t stUserInfo[MAX_USER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo);
    RS_S32 s32TmpNullIndex = -1;
	
    for (RS_S32 i = 0; i < 10; ++i)
    {
        std::string loginIp = stUserInfo[userId].LoginInfo[i].LoginIPAddr;
        if (ip == loginIp)
        {
             
			rs_sprintf_s(stUserInfo[userId].LoginInfo[i].Time, sizeof(stUserInfo[userId].LoginInfo[i].Time), "%ld", time(NULL));
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo, false);
            clearUpInfo(userId);
            return;
        }

        if (!loginIp.empty())
        {
        	RS_SLONG Time = 0;
			sscanf(stUserInfo[userId].LoginInfo[i].Time,"%ld",&Time);
            timeMap[Time] = i;
        }
        else
        {
            s32TmpNullIndex = i;
        }
    }

    if (timeMap.size() > stUserInfo[userId].LoginNum * 2)
    {
         
        auto minIter = timeMap.begin();
        RS_S32 i = minIter->second;

        auto it_user = m_lockTimeMap.find(userId);
        if (it_user == m_lockTimeMap.end())
        {
            return;
        }

        std::string eraseIp = stUserInfo[userId].LoginInfo[i].LoginIPAddr;
        it_user->second.erase(it_user->second.find(eraseIp));
		rs_strcpy_s(stUserInfo[userId].LoginInfo[i].LoginIPAddr, sizeof(stUserInfo[userId].LoginInfo[i].LoginIPAddr), ip.c_str());
		rs_sprintf_s(stUserInfo[userId].LoginInfo[i].Time, sizeof(stUserInfo[userId].LoginInfo[i].Time), "%ld", time(NULL));
		
    }
    else if(s32TmpNullIndex > -1)
    {
         
		rs_strcpy_s(stUserInfo[userId].LoginInfo[s32TmpNullIndex].LoginIPAddr, \
					sizeof(stUserInfo[userId].LoginInfo[s32TmpNullIndex].LoginIPAddr), ip.c_str());
		rs_sprintf_s(stUserInfo[userId].LoginInfo[s32TmpNullIndex].Time, \
					sizeof(stUserInfo[userId].LoginInfo[s32TmpNullIndex].Time), "%ld", time(NULL));
    }

	
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo, false);
	clearUpInfo(userId);
}

std::string NetLoginCounter::popBack(RS_S32 userId)
{
    if (userId < 0 || userId >= MAX_USER_NUM)
    {
		return std::string();
    }

    std::map<RS_SLONG, RS_S32> timeMap;
	IpcSysJsonPara::UserInfo_t stUserInfo[MAX_USER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo);
	
    for (RS_S32 i = 0; i < 10; ++i)
    {
        std::string loginIp = stUserInfo[userId].LoginInfo[i].LoginIPAddr;
        if (!loginIp.empty())
        {
			RS_SLONG Time = 0;
			sscanf(stUserInfo[userId].LoginInfo[i].Time,"%ld",&Time);
            timeMap[Time] = i;
        }
    }

    auto minIter = timeMap.begin();
    RS_S32 i = minIter->second;
    std::string eraseIp = stUserInfo[userId].LoginInfo[i].LoginIPAddr;
	rs_memset_s(&stUserInfo[userId].LoginInfo[i], sizeof(IpcSysJsonPara::LoginInfo_t), 0, sizeof(IpcSysJsonPara::LoginInfo_t));
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo, false);
    return eraseIp;
}

void NetLoginCounter::eraseInfo(RS_S32 userId, const std::string &ip)
{
    auto it_user = m_lockTimeMap.find(userId);
    if (it_user == m_lockTimeMap.end())
    {
        return;
    }

	IpcSysJsonPara::UserInfo_t stUserInfo[MAX_USER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo);
    it_user->second.erase(it_user->second.find(ip));

    for (RS_S32 i = 0; i < 10; ++i)
    {
        std::string loginIp = stUserInfo[userId].LoginInfo[i].LoginIPAddr;
        if (ip == loginIp)
        {
			rs_memset_s(&stUserInfo[userId].LoginInfo[i], sizeof(IpcSysJsonPara::LoginInfo_t), 0, sizeof(IpcSysJsonPara::LoginInfo_t));
         	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo, false);
            return;
        }
    }
}

void NetLoginCounter::clearUpInfo(RS_S32 userId)
{
    RS_S32 s32Count = 0;
	const IpcSysJsonPara::UserInfo_t* pstUserInfo = NULL;
	GetStructPtrM(pstUserInfo, IpcSysJsonPara::UserInfo_t, IpcSysJsonPara::TYPE_USERLOGININFO);
    for (RS_S32 i = 0; i < 10; ++i)
    {
        std::string loginIp = pstUserInfo[userId].LoginInfo[i].LoginIPAddr;
        if (!loginIp.empty())
            s32Count++;
    }

    while (s32Count > pstUserInfo[userId].LoginNum * 2)
    {
        auto it_user = m_lockTimeMap.find(userId);
        if (it_user == m_lockTimeMap.end())
        {
            return;
        }

        std::string eraseIp = popBack(userId);
        it_user->second.erase(it_user->second.find(eraseIp));
        s32Count--;
    }
}
