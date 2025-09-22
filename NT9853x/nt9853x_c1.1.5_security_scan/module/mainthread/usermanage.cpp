#include "usermanage.h"
#include "mainthread.h"
#include "rs_securec.h"
#include "rskeyagreement.h"
#include "httpapi_session.h"
#include "limit_count_manager.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif
#include "product_category_manage.h"
#include "pub_customer.h"

MainThread *pgMainThread = NULL;
UserManage *UserManage::m_pSelf = NULL;

UserManage::UserManage()
{
    m_pSelf = this;

	rs_memset_s(m_state, sizeof(m_state), 0, sizeof(m_state));
	rs_memset_s(m_stateBackup, sizeof(m_stateBackup), 0, sizeof(m_stateBackup));
}

UserManage::~UserManage()
{
    m_pSelf = NULL;
}

void UserManage::Init()
{
    if (m_pSelf)
    {
        return;
	}

    m_pSelf = new UserManage();
}

UserManage *UserManage::instance()
{
	if(!m_pSelf)
	{
		m_pSelf = new UserManage;
	}

    return m_pSelf;
}

int UserManage::validateUserName(int index, const char *newName)
{
	if (index < 0 || index >= MAX_USER_NUM)
	{
		return UVR_None;
	}

	if (strlen(newName) == 0)
	{
		return UVR_Empty;
	}
	
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	for (int i = 0; i < MAX_USER_NUM; i++) 
	{
		if (index == i)
		{
			continue;
		}

		if (strcmp(newName, pUserParam[i].UserName) == 0)
		{
			return UVR_SameToOther;
		}
	}

    return UVR_OK;
}

int UserManage::validateUserName(const char *username, const char *newName)
{
	int index = getUserIndex(username);
	return validateUserName(index, newName);
}

int UserManage::checkPassword(const char *newPasswd, int newPwLength)
{
	int i = 0;
	int level = 0;
	bool hasLowerCase = false, hasUpCase = false, hasDigital = false, hasSign = false;
	
	if (newPwLength == 0)
	{
		return PVR_Empty;
	}

	if (newPwLength < SYS_MIN_PASSWORD_LENGTH)
	{
		//newPwLength < pgMainThread->m_pSysPara->UserManage.MinPasswdLen//xing
		return PVR_TooShort;
	}

	if (newPwLength > SYS_MAX_PASSWORD_LENGTH)
	{
		return PVR_TooLong;
	}

	/*                  ：
		－        ；
		－        ；
		－      ；
		－        ：`~!@#$%^&*()-_=+\|[{}];:'",<.>/?   
	*/
	for (i = 0; i < newPwLength; i++)
	{
		if (islower(newPasswd[i]))
		{
			hasLowerCase = true;
		}
		else if (isupper(newPasswd[i]))
		{
			hasUpCase = true;
		}
		else if (isdigit(newPasswd[i]))
		{
			hasDigital = true;
		}
		else if (ispunct(newPasswd[i]) || isspace(newPasswd[i]))
		{
			hasSign = true;
		}
	}
	if (hasDigital)
	{
		level++;
	}
	if (hasLowerCase)
	{
		level++;
	}
	if (hasUpCase)
	{
		level++;
	}
	if (hasSign)
	{
		level++;
	}
	if(level < 2)
	{
		return PVR_TooWeak;
	}
	

	return PVR_OK;
}


int UserManage::validatePassword(int index, const char *newUsername, const char *newPasswd, bool checkComplexity)
{
	if (index < 0 || index >= MAX_USER_NUM)
	{
		return PVR_None;
	}
	
#ifndef _SUPPORT_DEV_AUTOTEST_
	return checkPassword(newPasswd, strlen(newPasswd));
#else	
	return PVR_OK;
#endif
}

int UserManage::validatePassword(const char *username, const char *newUsername, const char *newPasswd, bool checkComplexity)
{
	int index = getUserIndex(username);
	return validatePassword(index, newUsername, newPasswd, checkComplexity);
}

int UserManage::getUserPasswdState(int index)
{
	if (index < 0 || index >= MAX_USER_NUM)
	{
		return PES_None;
	}

#ifdef _SUPPORT_DEV_AUTOTEST_
    return PES_Normal;
#endif

	if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_PG)
	{
		
		if(0 == memcmp(CustomConfig::Instance()->getCustomDefParam()->UserParam_t_Password, USER_CONFIG, sizeof(USER_CONFIG)))
		{
			const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
			GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
			if (validatePassword(index, pUserParam[index].UserName,pUserParam[index].Password, true) != PVR_OK)
			{
				return PES_WeakRule;
			}
		}
	}

	return m_state[index];
}

int UserManage::getUserPasswdState(const char *username)
{
	int index = getUserIndex(username);
	return getUserPasswdState(index);
}

int UserManage::getUserIndex(const char *username)
{
#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		if(RsCloud::Instance()->vmsTmpUsename == username)
		{
			return CLOUD_USER_INDEX;
		}
	}
#endif
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	for (int index = 0; index < MAX_USER_NUM; index++)
	{
		if (strcmp(username, pUserParam[index].UserName) == 0)
		{
			return index;
		}
	}

	return -1;
}
bool UserManage::getUserName(int index, char *username, unsigned int un_sz)
{
	if (index < 0 || index >= MAX_USER_NUM)
	{
		return false;
	}

	if (username == NULL)
	{
		return false;
	}
	
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	rs_snprintf_s(username, un_sz, un_sz-1, "%s", pUserParam[index].UserName);
	return true;
}

bool UserManage::getAuthResult(int index, std::string session_id)
{
    return true;
}

bool UserManage::isUserExist(int userid)
{
	for (int index = 0; index < MAX_USER_NUM; index++)
	{
		if (userid == index)
		{
			return true;
		}
	}
	return false;
}

bool UserManage::isUserEnabled(int index)
{
	if (index < 0 || index >= MAX_USER_NUM)
	{
		return false;
	}
	else
	{
		const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
		GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
		return pUserParam[index].UserSwitch ? true : false;
	}
		
}

bool UserManage::isUserEnabled(const char *username)
{
	int index = getUserIndex(username);
	return isUserEnabled(index);
}

#if 0
bool UserManage::isUserLocked(int index)
{
	if (index < 0 || index >= MAX_USER_NUM- 1)
		return true;
	else
	{
		const UserParam_t *pUserParam = pgMainThread->m_pSysPara->GetStructPtr<UserParam_t>(TYPE_SYSTEM_USER);
		return pgMainThread->m_pSysPara->UserManage.userinfo[index].IsLocked ? true : false;
	}
}

bool UserManage::isUserLocked(const char *username)
{
	int index = getUserIndex(username);
	return isUserLocked(index);
}
#endif
bool UserManage::isUserFirstLogin(int index)
{
	if (index < 0 || index >= MAX_USER_NUM)
	{
		return false;
	}
	else
	{
        #ifndef _SUPPORT_DEV_AUTOTEST_
		const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
		GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
		return pUserParam[index].FirstLoginFlag ? true : false;
		#else
		return false;
		#endif
	}
}

bool UserManage::isUserFirstLogin(const char *username)
{
	int index = getUserIndex(username);
	return isUserFirstLogin(index);
}

bool UserManage::isUserPasswdCorrect(int index, const char *password)
{
	if (index < 0 || index >= MAX_USER_NUM)
	{
		return false;
	}
	
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	return strcmp(password,pUserParam[index].Password) == 0 ? true : false;
}

bool UserManage::isUserPasswdCorrect(const char *username, const char *password)
{
	int index = getUserIndex(username);
	return isUserPasswdCorrect(index, password);
}

bool UserManage::judgeAuthority(int index, int authority,int protocol)
{
#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		if(index == CLOUD_USER_INDEX)
		{
			return true;
		}
	}
#endif

	if (index < 0 || index > MAX_USER_NUM)
	{
		return false;
	}

	if(index == MAX_USER_NUM) 
	{
		return true;
	}

	if (authority < 0 || authority >= UA_Count)
	{
		return false;
	}
	
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	if (authority == UA_PlayBack)
	{
		return pUserParam[index].UserPlayBack ? true : false;
	}
	else
	{
		return CHK_BIT_UNINT(&(pUserParam[index].UserSetRight), authority) ? true : false;
	}
}

bool UserManage::judgeAuthority(int index, GlobalAuthority authority)
{
	int temp_author = UA_Count;

	if(GA_AudioCtrl == authority)	temp_author = UA_Audio;
	return judgeAuthority(index, temp_author);
}


bool UserManage::judgeAuthority(const char *username, int authority)
{
	int index = getUserIndex(username);
	return judgeAuthority(index, authority);
}

bool UserManage::checkAdminUser(const char *username)
{
	#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		if(0 == atoi(username) || CLOUD_USER_INDEX == atoi(username))
		{
			return true;
		}
	}
	else
	{
		if(0 == atoi(username))
		{
			return true;
		}
	}
	#else
	if(0 == atoi(username))
	{
		return true;
	}
	#endif
	return false;
}

bool UserManage::canPreview(int index, int chn,int protocol)
{
#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		if(index == CLOUD_USER_INDEX)
		{
			return true;
		}
	}
#endif
	
	if (index < 0 || index > MAX_USER_NUM)
	{
		return false;
	}

	if(index == MAX_USER_NUM) 
	{
		return true;
	}
	
	if (chn < -1 || chn >= MAX_CHN_NUM)
	{
		return false;
	}
	
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

	if(protocol == 0)
	{
		if (pUserParam[index].UserPreview)
		{
			if (chn == -1)
			{
				return true;
			}
			else if (CHK_BIT(&pUserParam[index].PreviewChannel, chn))
			{
				return true;
			}
		}
	}
	else if(protocol == 1)//RTSP
	{
		if (chn == -1)
		{
			return true;
		}
		else if (pUserParam[index].RtspRight == RS_TRUE && pUserParam[index].UserSwitch == RS_TRUE)
		{
			return true;
		}
	}
	return false;
}

bool UserManage::canPreview(const char *username, int chn)
{
	int index = getUserIndex(username);
	return canPreview(index, chn);
}

bool UserManage::canPlayback(int index, int chn,int protocol)
{
#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		if(index == CLOUD_USER_INDEX)
		{
			return true;
		}
	}
#endif

	if (index < 0 || index > MAX_USER_NUM)
	{
		return false;
	}

	if(index == MAX_USER_NUM) 
	{
		return true;
	}

	if (chn < -1 || chn >= MAX_CHN_NUM)
	{
		return false;
	}
		
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	if (pUserParam[index].UserPlayBack)
	{
		if (chn == -1)
		{
			return true;
		}
		else if (CHK_BIT(&pUserParam[index].PlayBackChannel, chn))
		{
			return true;
		}
	}

	return false;
}
bool UserManage::canCtrlPtz(int index, int chn)
{
#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		if(index == CLOUD_USER_INDEX)
		{
			return true;
		}
	}
#endif

	if (index < 0 || index > MAX_USER_NUM)
	{
		return false;
	}

	if(index == MAX_USER_NUM) 
	{
		return true;
	}
	
	if (chn < -1 || chn >= MAX_CHN_NUM)
	{
		return false;
	}
	
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	if (CHK_BIT(&pUserParam[index].UserSetRight,5) && pUserParam[index].UserPreview)
	{
		if (chn == -1)
		{
			return true;
		}
		else if (canPreview(index, chn))
		{
			return true;
		}
	}

	return false;
}

bool UserManage::canCtrlPtz(const char *username, int chn)
{
	int index = getUserIndex(username);
	return canCtrlPtz(index, chn);
}

bool UserManage::canBackup(int index, int chn,int protocol)
{
#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
		if(index == CLOUD_USER_INDEX)
		{
			return true;
		}
	}
#endif

	if (index < 0 || index > MAX_USER_NUM)
	{
		return false;
	}
	
	if(index == MAX_USER_NUM) 
	{
		return true;
	}

	if (chn < -1 || chn >= MAX_CHN_NUM)
	{
		return false;
	}
	
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	if (pUserParam[index].UserBackup && pUserParam[index].UserPlayBack)
	{
		if (chn == -1)
		{
			return true;
		}
		else if (CHK_BIT(&pUserParam[index].BackupChannel, chn))
		{
			return true;
		}
	}

	return false;
}

 
int UserManage::translate(string &passWord, string peer_key, int seq, string cipher)
{
    string out;
    if(RSKeyAgreenment::instance()->translate(peer_key, seq, cipher, out) && out.size())
    {
        RS_S8 password[32];
        memset(password, 0, sizeof(password));
        rs_strncpy_s(password, sizeof(password), out.c_str(), sizeof(password));
        if((strlen(password) == 0))
        {
            
            return -1;
        }
    }
    else
    {
        return -2;
    }
    passWord = out;

    return 0;

}

bool UserManage::canBackup(const char *username, int chn)
{
	int index = getUserIndex(username);
	return canBackup(index, chn);
}


LoginUserInfo::LoginUserInfo()
{
}

LoginUserInfo::~LoginUserInfo()
{
	DEBUG("OK!");

	for (int i = 0; i<MAX_USER_NUM-1; i++)
    {
    	char id[8] ={0};
		
    	rs_snprintf_s(id, sizeof(id), sizeof(id)-1, "%d", i);
		std::string suid = id;

		_remove_userinfo_from_uid(id);
    }
}

bool LoginUserInfo::ChkDevicetype(const std::string &body)
{	
	if(body.size())
	{
		hl::json::document doc;
		doc.Parse((char *)body.data(), body.size());
		if (doc.IsObject() && doc.HasMember("data"))
		{
			const hl::json::Value &data = doc["data"];
			if(data.HasMember("remote_terminal_info") && data["remote_terminal_info"].IsString())
			{
				std::string remote_terminal_info = data["remote_terminal_info"].GetString();
				if(remote_terminal_info == "NVR")
				{
					return true;
				}
				else
				{
					return false;
				}
			}
			else if (data.HasMember("oem_type") && data["oem_type"].IsInt())
			{
				return true;
			}
		}
	}
 	return false;
}

bool LoginUserInfo::ChkScheduletype(const std::string &body)
{	
	if(body.size())
	{
		hl::json::document doc;
		doc.Parse((char *)body.data(), body.size());
		if (doc.IsObject() && doc.HasMember("data"))
		{
			const hl::json::Value &data = doc["data"];
			if(data.HasMember("support_new_schedule") && data["support_new_schedule"].IsBool())
			{
				return data["support_new_schedule"].GetBool();
			}
		}
	}
 	return false;
}

bool LoginUserInfo::RemoveSessionFromRegister_uid(const std::string register_uid,const std::string uid)
{
	modCommon::AutoLock amut(_tmut);
	bool ret = false;
	auto map_it = _userinfo.find(uid);
	if(map_it != _userinfo.end())   
	{
		auto l_it = map_it->second.begin();
		while( l_it!=map_it->second.end())
		{
			if((*l_it)->register_uid == register_uid)
			{
				web::user_manager::go_away_session(*l_it, "logout");
				net_interface::login_connect_break((*l_it)->peer_ip);
				LimitCountManager::Instance()->SetSameClient();

				DEBUG("go away user: uid(%s), remoteip(%s), sessId(%s), https(%s) register_uid(%s)", 
				(*l_it)->user_id.c_str(), (*l_it)->peer_ip.c_str(), 
				(*l_it)->sesseion_id.c_str(), 
				(*l_it)->is_https?"true":"false",(*l_it)->register_uid.c_str());

				l_it = map_it->second.erase(l_it);
				ret = true;
			}
			else
			{
				l_it++;
			}
		}
	}
	return ret;
}

void LoginUserInfo::AddUserInfo(const web::login::user_info& uinfo)
{
	modCommon::AutoLock amut(_tmut);
	std::string tuid = uinfo.user_id;
	
	boost::shared_ptr<web::login::user_info> sp = boost::make_shared<web::login::user_info>(
		uinfo.user_id, uinfo.peer_ip, uinfo.sesseion_id,
		uinfo.token, uinfo.is_https);
	sp->body = uinfo.body;
	sp->register_uid = uinfo.register_uid;
	DEBUG("add login user: uid(%s), remoteip(%s), register_uid(%s), sessId(%s), https(%s) body(%s)", 
					sp->user_id.c_str(), sp->peer_ip.c_str(), sp->register_uid.c_str(),
					sp->sesseion_id.c_str(), sp->is_https?"true":"false", sp->body.c_str());
	_userinfo[uinfo.user_id].emplace_back(sp);
}

void LoginUserInfo::RemoveUserInfo(const std::string& uid, const std::string& sessId)
{
	modCommon::AutoLock amut(_tmut);

	auto map_it = _userinfo.find(uid);
	if(map_it == _userinfo.end())	
	{
		return;
	}

	for(auto l_it = map_it->second.begin(); l_it!=map_it->second.end(); ++l_it)
	{
		if(sessId == (*l_it)->sesseion_id)
		{
			DEBUG("remove login user: uid(%s), remoteip(%s), sessId(%s), https(%s)", 
					(*l_it)->user_id.c_str(), (*l_it)->peer_ip.c_str(), 
					(*l_it)->sesseion_id.c_str(), (*l_it)->is_https?"true":"false");
			map_it->second.erase(l_it);
			break;
		}
	}
}

void LoginUserInfo::RemoveUserInfo(int iuid, const std::string& sessId)
{
	std::ostringstream os;
	os<<iuid;
	RemoveUserInfo(os.str(), sessId);
}

void LoginUserInfo::_go_away_httporhtts_user(const std::string& uid, const std::string& reason, bool ishttps)
{
	modCommon::AutoLock amut(_tmut);

	auto map_it = _userinfo.find(uid);
	if(map_it == _userinfo.end())	
	{
		return;
	}

	for(auto l_it = map_it->second.begin(); l_it!=map_it->second.end(); ++l_it)
	{
		if((*l_it)->is_https == ishttps)
		{
			web::user_manager::go_away_session(*l_it, reason);
			DEBUG("go away user: uid(%s), remoteip(%s), sessId(%s), reason(%s), https(%s)", 
					(*l_it)->user_id.c_str(), (*l_it)->peer_ip.c_str(), 
					(*l_it)->sesseion_id.c_str(), reason.c_str(), 
					(*l_it)->is_https?"true":"false");
		}
	}
}

void LoginUserInfo::_remove_userinfo_from_uid(const std::string& uid)
{
	modCommon::AutoLock amut(_tmut);

	auto map_it = _userinfo.find(uid);
	if(map_it == _userinfo.end())	
	{
		return;
	}

	for(auto l_it = map_it->second.begin(); l_it!=map_it->second.end();)
	{
		l_it = map_it->second.erase(l_it);
	}
}

void LoginUserInfo::GoAwayHttpsUser(const std::string& uid, const std::string& reason)
{
	_go_away_httporhtts_user(uid, reason, true);
}

void LoginUserInfo::GoAwayHttpUser(const std::string& uid, const std::string& reason)
{
	_go_away_httporhtts_user(uid, reason, false);
}

void LoginUserInfo::GoAwayAllHttpsUser(const std::string& reason)
{	
    for (int i = 0; i < MAX_USER_NUM - 1; i++)
    {
    	char id[8] ={0};
		
    	rs_snprintf_s(id, sizeof(id), sizeof(id)-1, "%d", i);
		std::string suid = id;

		GoAwayHttpsUser(suid, reason);
    }
}

void LoginUserInfo::GoAwayAllHttpUser(const std::string& reason)
{	
    for (int i = 0; i < MAX_USER_NUM - 1; i++)
    {
    	char id[8] ={0};
		
    	rs_snprintf_s(id, sizeof(id), sizeof(id)-1, "%d", i);
		std::string suid = id;
		cout << "GoAwayHttpUser" << suid << endl;
		GoAwayHttpUser(suid, reason);
    }
}


void LoginUserInfo::GoAwayAllUser(const std::string& uid, const std::string& reason)
{	
    for (int i = 0; i < MAX_USER_NUM - 1; i++)
    {
    	char id[8] ={0};
		
    	rs_snprintf_s(id, sizeof(id), sizeof(id)-1, "%d", i);
		std::string suid = id;

		//web::user_manager::go_away_user(suid, "ssl_error");
		web::user_manager::go_away_user(suid, reason);
		DEBUG("go away user, id = %s\n", id);
    }
}

LoginUserInfo& LoginUserInfo::instance()
{
	static LoginUserInfo s_userinfo;
	return s_userinfo;
}


