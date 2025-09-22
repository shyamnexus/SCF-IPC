#include <string>
#include <sstream>
#include <securec/securec.h> 
#ifdef USE_IOSERVICE_POOL
#include <boost/asio/steady_timer.hpp>
#include "ioservice_pool.h"
#endif
#include <web/common/user_auth.h>
#include "upgrade.h"
#include "commonthread.h"
#include "mainthread.h"
#include "NewEventAlarm.h"
#include "usermanage.h"
#include "systimemanage.h"
#include "rs_securec.h"
#include "net_login_counter.h"
#include "httpapi_optlog.h"
#include "httpapi_intf.h"
#include "limit_count_manager.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rsapi_userrights.h"
#include "rs_cloud.h"
#endif
#include "product_category_manage.h"
#define USER_LOGIN_DISPLAY_TIME 3

#define MAX_USER_BLOCK_COUNT 1
#define S32ROOT_INDEX MAX_USER_NUM

typedef enum
{
	DEV_NONE,
	DEV_NORMAL,
	NOT_SUPPORT_LOCK_HINT_NVR,
	SUPPORT_LOCK_HINT_NVR
}REMOTE_LOGIN_DEV_TYPE_E;

namespace user_auth
{
	int UtcToU64(struct timeval *pSrc, unsigned long long *pDest)
    {
        timeval tvTime;
    	time_t secTime2 = 0;
    	struct tm ptmpTime = {0};

    	if(!pDest)
    	{
    		DEBUG("UtcToU64 para  error \n");
    		return -1;
    	}

    	rs_memset_s(&tvTime, sizeof(timeval), 0, sizeof(timeval));
    	if(pSrc)
    	{
    		tvTime.tv_sec = pSrc->tv_sec;
    		tvTime.tv_usec = pSrc->tv_usec;
    	}
    	else if(gettimeofday(&tvTime, NULL))
    	{
    		DEBUG("UtcToU64(gettimeofday failed)\n");
    		return -1;
    	}

    	gmtime_r(&tvTime.tv_sec, &ptmpTime);
        secTime2 = mktime(&ptmpTime);
    	*pDest = tvTime.tv_sec;
    	*pDest = *pDest + tvTime.tv_sec - secTime2;
    	*pDest = *pDest * 1000000 + tvTime.tv_usec;

    	return 0;
    }

	int UtcToRtc(struct timeval *pSrc, DateTime_t *pDest)
	{
		struct tm pTrueTime = {0};
		struct timeval tv = {0};
		long tmpTvSec = 0;
		unsigned long long u64Time = 0;

		if(!pDest)
		{
			DEBUG("UtcToRtc para is NULL!\n");
			return -1;
		}

		if(pSrc)
		{
			tv.tv_sec = pSrc->tv_sec;
			tv.tv_usec = pSrc->tv_usec;
		}
		else if(gettimeofday(&tv, NULL))
		{
			DEBUG("UtcToRtc(gettimeofday failed)\n");
			return -1;
		}

		if(UtcToU64(&tv, &u64Time))
		{
			DEBUG("UtcToRtc(UtcToU64 failed)\n");
			return -1;
		}
		tmpTvSec= u64Time/1000000;
		gmtime_r(&tmpTvSec, &pTrueTime);
		pDest->year   = pTrueTime.tm_year - 100;/*means  + 1900 -2000*/
		pDest->month  = pTrueTime.tm_mon + 1;
		pDest->day    = pTrueTime.tm_mday;
		pDest->hour   = pTrueTime.tm_hour;
		pDest->minute = pTrueTime.tm_min;
		pDest->second = pTrueTime.tm_sec;
		return 0;
	}

	void modifyTimeToString(RS_S32 modifyTime, string &strTime)
	{
		if (modifyTime <= 0) 
		{
			strTime = "None";
			return;
		}
	
		char buf[32] = {0};
		DateTime_t dateTime;
		struct timeval sttmpTime = {modifyTime, 0};
	
		rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
		UtcToRtc(&sttmpTime, &dateTime);
		rs_sprintf_s(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d", dateTime.year + 2000,
				dateTime.month, dateTime.day, dateTime.hour, dateTime.minute, dateTime.second);
		strTime = buf;
	}

    auth_result auth(const verify_func& verify, const std::string& user_name, const is_user_equal& f)
    {
		std::string ip = "unknown";
        auth_result stRes;
        int s32UserIndex = 0;

   		const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
		GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

        for(s32UserIndex = 0; s32UserIndex < MAX_USER_NUM; s32UserIndex++)
        {
            if((f && pUserParam[s32UserIndex].UserSwitch \
               && f(user_name, pUserParam[s32UserIndex].UserName))
                || (NULL == f && user_name == pUserParam[s32UserIndex].UserName))
            {
                break;
            }
        }

        if(s32UserIndex == MAX_USER_NUM)
        {
            stRes.user   = "";
            stRes.result = RES_NO_USER;
        }
        else
        {
            if(NetLoginCounter::instance()->getLockValue(s32UserIndex, ip, VT_TIME) <= 0)
            {
                if(pUserParam[s32UserIndex].PwdSwitch)
                {
                    if(verify(pUserParam[s32UserIndex].Password))
                    {
                        stRes.result = RES_OK;
                        NetLoginCounter::instance()->loginSuccess(s32UserIndex, ip);
                    }
                    else
                    {
                    	RS_S32 tmpCount = NetLoginCounter::instance()->getLockValue(s32UserIndex, ip, VT_COUNT);
                        NetLoginCounter::instance()->setLockValue(s32UserIndex, ip, VT_COUNT, tmpCount + 1);
                        if((tmpCount+1) >= USER_LOGIN_LIMIT_COUNTER)
                        {
                        	/* lock it when reach max value */
							httpoptlog::AccoutOptLog optlog(NET_ATLT_LOCK,s32UserIndex, ip);
							optlog.SetOpResult(RE_USER_LOCKED); 
							NetLoginCounter::instance()->setLockValue(s32UserIndex, ip, VT_TIME, USER_LOCK_TIME);
							stRes.result = RES_USER_BLOCKED;
                        }
                        else
                        {
                            stRes.result = RES_VERIFY_FAILED;
                        }
                    }
                }
                else
                {
                    stRes.result = RES_OK;
                    NetLoginCounter::instance()->loginSuccess(s32UserIndex, ip);
                }
            }
            else
            {
            	/* still in lock */
				stRes.result = RES_USER_BLOCKED;
            }

            stRes.user = pUserParam[s32UserIndex].UserName;
        }

        return stRes;
    }

#ifdef _SUPPORT_CUSTOM_CONFIG_
    auth_result_2 rootJudge(int s32UserIndex, const verify_func& verify, char *remoteipaddr)
    {
        auth_result_2 stRes;
        if (s32UserIndex != S32ROOT_INDEX || verify == NULL)
            return stRes;

		char reason[256] = {0};
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
		GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		if (verify != NULL && verify(UserManage::instance()->m_pRootParam.Password))
		{
			std::string loginTime;
			std::string loginIpAddr;
			int days;
			char buf[16] = {0};
			rs_sprintf_s(buf, sizeof(buf), "%03d.%03d.%03d.%03d", pstNetGeneral->IPAddr[0], pstNetGeneral->IPAddr[1], pstNetGeneral->IPAddr[2], pstNetGeneral->IPAddr[3]);

			DateTime_t stDateTime = SysTimeManage::GetSysTime();
			char timebuf[32] = {0};
			rs_sprintf_s(timebuf, sizeof(timebuf), "%04d-%02d-%02d %02d:%02d:%02d", 
                         stDateTime.year, stDateTime.month, stDateTime.day, stDateTime.hour, stDateTime.minute, stDateTime.second);
			loginTime = timebuf;
			loginIpAddr = buf;

			days = -1; 
			rs_memset_s(reason, sizeof(reason), 0, sizeof(reason));
			rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"success\",\"data\":{}}", days);
			stRes.reason = reason;
			stRes.result = RES_OK;
		}
		else if(!verify(UserManage::instance()->m_pRootParam.Password))
		{
			stRes.user_id = "";
			rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error or the number of user logins has exceeded the limit! Please try again later.\",\"error_code\":\"login_failed_or_block\",\"data\":{\"block_remain_time\":\"%d\"}}", USER_LOCK_TIME);
			stRes.reason = reason;
			stRes.result = RES_VERIFY_FAILED;
		}

        std::stringstream ss;
        ss << s32UserIndex;
        ss >> stRes.user_id;

        return stRes;
	}
#endif

    auth_result_2 userJudge(int s32UserIndex, const verify_func& verify, const is_user_equal2& f, char *remoteipaddr, REMOTE_LOGIN_DEV_TYPE_E remoteDev)
	{
        auth_result_2 stRes;
        if (s32UserIndex >= MAX_USER_NUM)
        {
            return stRes;
        }
		char reason[512] = {0}; 
		const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
		GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
		GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		std::stringstream ss;
        ss << s32UserIndex;
        ss >> stRes.user_id;
		
		if (NetLoginCounter::instance()->getLockValue(s32UserIndex, remoteipaddr, VT_TIME) <= 0)
        {
        	if (verify != NULL && verify(pUserParam[s32UserIndex].Password))
			{
	            int passwdState = UserManage::instance()->getUserPasswdState(s32UserIndex);

				if (UserManage::isUserFirstLogin(s32UserIndex) || (s32UserIndex == 0 && !strlen(pUserParam[0].Password)))
	            {
	                stRes.reason = "{\"result\":\"failed\",\"reason\":\"This user is first login!\",\"error_code\":\"first_login\"}";
	            }
				else if (passwdState == PES_MustModify) 
	            {
	                stRes.reason = "{\"result\":\"failed\",\"reason\":\"This user must force change the password!\",\"error_code\":\"passwd_expired_login\"}";
	            }
	            else if (passwdState == PES_WeakRule) 
	            {
	                stRes.reason = "{\"result\":\"failed\",\"reason\":\"This user must force change the password!\",\"error_code\":\"passwd_weak_login\"}";
	            }
				else
				{
					stRes.reason = "{\"result\":\"success\",\"data\":{}}";
				}

	            /*login success*/
				stRes.result = RES_OK;
				NetLoginCounter::instance()->loginSuccess(s32UserIndex, remoteipaddr);
			}
	        else
	        {
	        	if (UserManage::isUserFirstLogin(s32UserIndex))
		        {
		            stRes.reason = "{\"result\":\"failed\",\"reason\":\"This user is first login!\",\"error_code\":\"first_login\"}";
					stRes.result = RES_VERIFY_FAILED;
			        return stRes;
		        }
				
				RS_S32 tmpCount = NetLoginCounter::instance()->getLockValue(s32UserIndex, remoteipaddr, VT_COUNT);
                NetLoginCounter::instance()->setLockValue(s32UserIndex, remoteipaddr, VT_COUNT, tmpCount + 1);
				if ((tmpCount + 1) >= USER_LOGIN_LIMIT_COUNTER) /* lock it when reach max value */
                {
                	httpoptlog::AccoutOptLog optlog(NET_ATLT_LOCK,s32UserIndex, remoteipaddr);
					optlog.SetOpResult(RE_USER_LOCKED); 
                	NetLoginCounter::instance()->setLockValue(s32UserIndex, remoteipaddr, VT_TIME, USER_LOCK_TIME);
					if(SUPPORT_LOCK_HINT_NVR == remoteDev)
                	{
						rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error or the number of user logins has exceeded the limit! Please try again later.\",\"error_code\":\"login_block\",\"data\":{\"block_remain_time\":\"%d\"}}", USER_LOCK_TIME);
					}
					else
					{
						rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error or the number of user logins has exceeded the limit! Please try again later.\",\"error_code\":\"login_failed_or_block\",\"data\":{\"block_remain_time\":\"%d\"}}", USER_LOCK_TIME);
                	}
					
					stRes.reason = reason;
	                stRes.result = RES_USER_BLOCKED;
				}
				else
				{
					stRes.result = RES_VERIFY_FAILED;
					if(NOT_SUPPORT_LOCK_HINT_NVR == remoteDev || SUPPORT_LOCK_HINT_NVR == remoteDev)
					{
		            	rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error or the number of user logins has exceeded the limit! Please try again later.\",\"error_code\":\"login_failed_or_block\",\"data\":{\"block_remain_time\":\"%d\"}}", USER_LOCK_TIME);
					}
					else
					{
						rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error! Please try again later.\",\"error_code\":\"verify_failed\"}");
					}
					stRes.reason = reason;
				}

            #ifdef _SUPPORT_CUSTOM_CONFIG_
				if(CustomConfig::Instance()->getCustomDefParam()->UserParam_t_SuperPwd)
				{											  
					if((tmpCount + 1) == USER_LOGIN_DISPLAY_TIME)
					{
						RS_S8 macAddr[32] = {0};
						const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
						GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
						rs_sprintf_s(macAddr, sizeof(macAddr), "%02X-%02X-%02X-%02X-%02X-%02X", \
												(pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF), \
												(pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF), \
												(pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));
						char devtime[64] = {0};
						struct tm local_tm;
						time_t realtime;
						time(&realtime);
						localtime_r(&realtime,&local_tm);
						rs_sprintf_s(devtime, sizeof(devtime), "\"%04d-%02d-%02d\"", local_tm.tm_year + 1900,
								local_tm.tm_mon + 1, local_tm.tm_mday);
						rs_sprintf_s(reason, sizeof(reason),"{\"result\":\"failed\",\"reason\":\"User name or password were wrong many times! Maybe you can use the super password by currect time and hardware MAC address.\",\"error_code\":\"pwd_error_ntime_forgetpwd\",\"data\":{\"currect_time\":%s, \"mac\":\"%s\"}}", devtime, macAddr);
						stRes.user_id = "";
						stRes.reason = reason;
						stRes.result = RES_VERIFY_FAILED;
					}
				}
        #endif
	        }
		}
		else 
		{ /* still in lock */
            stRes.result = RES_USER_BLOCKED;
			if(SUPPORT_LOCK_HINT_NVR == remoteDev)
        	{
				rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error or the number of user logins has exceeded the limit! Please try again later.\",\"error_code\":\"login_block\",\"data\":{\"block_remain_time\":\"%d\"}}", USER_LOCK_TIME);
			}
			else
			{
				rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error or the number of user logins has exceeded the limit! Please try again later.\",\"error_code\":\"login_failed_or_block\",\"data\":{\"block_remain_time\":\"%d\"}}", USER_LOCK_TIME);
        	}
			stRes.reason = reason;
        }
        
        if(stRes.result != RES_OK)
        {
            CDEBUG(DBG_COLOR_RED, "Result = %d, Reason:%s", stRes.result, stRes.reason.c_str());
        }

        return stRes;
    }

	auth_result_2 auth2(const verify_func& verify, const std::string& username, const std::string& ip, parse_details::protocol pro, const is_user_equal2& f, hl::shared_buffer body, bool is_login)
	{
		CDEBUG(DBG_COLOR_PURPLE, "username:%s, ip:%s, is_login:%d", username.c_str(), ip.c_str(), is_login);
        auth_result_2 stRes;
        int s32UserIndex = 0;
		char remoteipaddr[64] = {0};
		char data[256] = {0};
		string register_uid, remote_terminal_info;
		REMOTE_LOGIN_DEV_TYPE_E remoteDev = DEV_NONE;
		rs_memset_s(data, sizeof(data), 0, sizeof(data));
		rs_memset_s(remoteipaddr, sizeof(remoteipaddr), 0, sizeof(remoteipaddr));
		sscanf_s(ip.c_str(), "%[^%]", remoteipaddr,sizeof(remoteipaddr));
		const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
		GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

		if(MainThread::Instance()->m_bSystemReboot == RS_TRUE || Upgrade::Instance()->IsUpgrading())
		{
			 
            CDEBUG(DBG_COLOR_RED, "System is restarting ...");
			stRes.reason = "{\"result\":\"failed\",\"reason\":\"The device will restart!\",\"error_code\":\"device_reboot\"}";
			
			#ifdef _SUPPORT_CORELIB_RTSP_	
				stRes.result = -2;
			#else
				stRes.result = -1;
			#endif
			return stRes;
		}
		
	#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		
		if(((f != NULL && f(RsCloud::Instance()->vmsTmpUsename)) || (!f && username == RsCloud::Instance()->vmsTmpUsename )) && ((!RsCloud::Instance()->vmsTmpUsename.empty()) && (!RsCloud::Instance()->vmsTmpPasswd.empty())))
		{
			CDEBUG(DBG_COLOR_PURPLE, "userid = %s username:%s,passwd :%s",username.c_str() ,RsCloud::Instance()->vmsTmpUsename.c_str(),RsCloud::Instance()->vmsTmpPasswd.c_str());
			if (verify != NULL && verify(RsCloud::Instance()->vmsTmpPasswd))
			{
				CDEBUG(DBG_COLOR_PURPLE, "userid = %s username:%s,passwd :%s",username.c_str() ,RsCloud::Instance()->vmsTmpUsename.c_str(),RsCloud::Instance()->vmsTmpPasswd.c_str());
				stRes.reason = "{\"result\":\"success\",\"data\":{}}";
	            /*login success*/
				stRes.user_id = to_string(CLOUD_USER_INDEX);
				stRes.result = RES_OK;
				return stRes;
			}
		}
	}
	#endif

		ReadOnlyparam_t stReadOnlyPram;
		pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyPram);
		if(stReadOnlyPram.product_magic != 0x41545046)
		{
			if (is_login)
			{
				/************************************************************
 
 
 
				************************************************************/
				int oemType = -1;
				if (body.size())
				{
				   hl::json::document doc;
				   doc.Parse((char *)body.data(), body.size());
				   if (doc.IsObject() && doc.HasMember("data"))
				   {
						const hl::json::Value &data = doc["data"];
						mini_http::printJson(data);
						if(data.HasMember("remote_terminal_info") && data["remote_terminal_info"].IsString())
						{
							remote_terminal_info = data["remote_terminal_info"].GetString();
							remoteDev = DEV_NORMAL;
							if(remote_terminal_info == "NVR")
							{
								remoteDev = SUPPORT_LOCK_HINT_NVR;
							}
						}
						if (data.HasMember("oem_type") && data["oem_type"].IsInt())
						{
							oemType = data["oem_type"].GetInt();
							if(SUPPORT_LOCK_HINT_NVR != remoteDev && DEV_NORMAL != remoteDev)
							{
								remoteDev = NOT_SUPPORT_LOCK_HINT_NVR;
							}
						}
						if(data.HasMember("register_uid") && data["register_uid"].IsString())
						{
							register_uid = data["register_uid"].GetString();
						}
					}
				}
				
				
                if(MainThread::Instance()->isNeedcustomerDivide())
				{	
					CDEBUG(DBG_COLOR_GREEN, "customerDivide_multi", "customer=%d", oemType);
					if ((int)pIpcJParmManage().getFuncSwitch()->IECustomer != oemType)
					{
					    
					   stRes.reason = "{\"result\":\"failed\",\"reason\":\"Illegal request parameter!\",\"error_code\":\"illegal_param\"}";
					   stRes.result = -1;
					   return stRes;
					}
				}	
				else
				{
					CDEBUG(DBG_COLOR_GREEN, "Normal_multi", "customer=%d", oemType);
					if(oemType != -1) 
					{
						stRes.reason = "{\"result\":\"failed\",\"reason\":\"Illegal request parameter!\",\"error_code\":\"illegal_param\"}";
						stRes.result = -1;
						return stRes;
					}
				}
			}
		}
		
    #ifdef _SUPPORT_CUSTOM_CONFIG_
		if(CustomConfig::Instance()->getCustomDefParam()->UserParam_t_SuperPwd && f == NULL && username == "root")
		{
			RS_S8 pwd[32] = {0};
			RS_S8 macAddr[32] = {0};
			char devtime[64] = {0};
			RS_S8 serviceID[32]={0};

			struct tm local_tm;
			time_t realtime;
			time(&realtime);
			localtime_r(&realtime,&local_tm);
			rs_sprintf_s(devtime, sizeof(devtime), "%04d-%02d-%02d", local_tm.tm_year + 1900,
					local_tm.tm_mon + 1, local_tm.tm_mday);

			const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
			GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
			rs_sprintf_s(macAddr, sizeof(macAddr), "%02X-%02X-%02X-%02X-%02X-%02X", \
								(pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF), \
								(pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF), \
								(pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));
			
			GeneratePassword((RS_S8 *)"DEFAULT", devtime, macAddr, pwd);
			
			rs_memset_s(UserManage::instance()->m_pRootParam.Password, sizeof(UserManage::instance()->m_pRootParam.Password), 0, sizeof(UserManage::instance()->m_pRootParam.Password));
			rs_memcpy_s(UserManage::instance()->m_pRootParam.UserName, sizeof(UserManage::instance()->m_pRootParam.UserName), "root", sizeof("root"));
			rs_memcpy_s(UserManage::instance()->m_pRootParam.Password, sizeof(UserManage::instance()->m_pRootParam.Password), pwd, sizeof(pwd));
			rs_memcpy_s(UserManage::instance()->m_pRootParam.PwdConfirm, sizeof(UserManage::instance()->m_pRootParam.PwdConfirm), pwd, sizeof(pwd));
			UserManage::instance()->m_pRootParam.PwdSwitch = SWITCH_ON;
			UserManage::instance()->m_pRootParam.UserSwitch = SWITCH_ON;
			UserManage::instance()->m_pRootParam.IsLive = 1;
			UserManage::instance()->m_pRootParam.UserSetRight = 0xffffffff;
			UserManage::instance()->m_pRootParam.UserSetRight |= RIGHT_LOGIN;
			UserManage::instance()->m_pRootParam.UserPlayBack = 1;
			UserManage::instance()->m_pRootParam.PlayBackChannel = 0xffffffff;
			UserManage::instance()->m_pRootParam.UserBackup = 0xff;
			UserManage::instance()->m_pRootParam.BackupChannel = 0xffffffff;
			UserManage::instance()->m_pRootParam.UserPreview = 0xff;
			UserManage::instance()->m_pRootParam.PreviewChannel = 0xffffffff;

			stRes = rootJudge(S32ROOT_INDEX, verify, remoteipaddr);
			return stRes;
		}
    #endif
	
		for(s32UserIndex = 0; s32UserIndex < MAX_USER_NUM; s32UserIndex++)
		{
			if((f && pUserParam[s32UserIndex].UserSwitch \
			   && f(pUserParam[s32UserIndex].UserName))
				|| (NULL == f && username == pUserParam[s32UserIndex].UserName))
			{
		
				break;
			}
		}

        if(s32UserIndex == MAX_USER_NUM)
        {
        	char reason[512] = {0}; 
			stRes.user_id = "";
			if(NOT_SUPPORT_LOCK_HINT_NVR == remoteDev || SUPPORT_LOCK_HINT_NVR == remoteDev)
			{
            	rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error or the number of user logins has exceeded the limit! Please try again later.\",\"error_code\":\"login_failed_or_block\",\"data\":{\"block_remain_time\":\"%d\"}}", USER_LOCK_TIME);
			}
			else
			{
				rs_sprintf_s(reason, sizeof(reason), "{\"result\":\"failed\",\"reason\":\"User name or password error! Please try again later.\",\"error_code\":\"verify_failed\"}");
			}
			stRes.reason = reason;
            stRes.result = RES_VERIFY_FAILED;
        }
        else
       	{
			if(!pUserParam[s32UserIndex].UserSwitch)
			{
				stRes.reason = "{\"result\":\"failed\",\"reason\":\"No permission! \",\"error_code\":\"no_permission\",\"data\":{}}";
			    stRes.result = RES_VERIFY_FAILED;
				return stRes;
			}

            stRes = userJudge(s32UserIndex, verify, f, remoteipaddr, remoteDev);
			if(stRes.result == RES_OK)
			{
				string user_id = to_string(s32UserIndex);
				if(!register_uid.empty())
				{
					LoginUserInfo::instance().RemoveSessionFromRegister_uid(register_uid, user_id);
				}
			}
		}

        return stRes;
    }

	
	int authentication(int index, string remoteip, const bool &authResult)
	{
		int result = -1;
		RS_S32 locktime = NetLoginCounter::instance()->getLockValue(index, remoteip, VT_TIME);
		if (locktime <= 0)
		{
			result = 0;
			if (authResult)
			{
				NetLoginCounter::instance()->loginSuccess(index, remoteip);
				result = 0;
			}
			else
			{
				RS_S32 tmpCount = NetLoginCounter::instance()->getLockValue(index, remoteip, VT_COUNT);
                NetLoginCounter::instance()->setLockValue(index, remoteip, VT_COUNT, tmpCount + 1);
				if ((tmpCount+1) >= USER_LOGIN_LIMIT_COUNTER)
				{
					NetLoginCounter::instance()->setLockValue(index, remoteip, VT_TIME, USER_LOCK_TIME);
					result = USER_LOCK_TIME;
				}
				else
				{
					result = -1;
				}
				
			}
		}
		else
		{
			result = locktime;
		}

		return result;
	}

	bool pwd_need_suggested_modify(const std::string &user_name)
	{
		return false;
	}

} /* end of namespace user_auth */
