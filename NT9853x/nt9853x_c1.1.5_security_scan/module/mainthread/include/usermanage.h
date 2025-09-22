#ifndef USERMANAGE_H
#define USERMANAGE_H
#include "commondef.h"
#include "json_param.h"
#include "commonthread.h"
#include <web/login/login.h>
#include <list>

using namespace std;

#define RTSP_IPC_AUTH	
#define SYS_MIN_PASSWORD_LENGTH     8   
#define SYS_MAX_PASSWORD_LENGTH     16  
#define USERNAME_MIN_LENGTH 1
#define PASSWORD_MIN_LENGTH 8
#define SPECIAL_CHAR 	   "`~!@#$%^&*()-_=+\\|[{}];:'\",<.>/?"

#define MAX_INTELLIGENT_CHN_NUM     1

#if defined(__PLATFORM_MTK_SSC335X__) || defined(_SDK_SC30KD_64M_)
#define SESSION_LIMIT_NUM 2
#elif defined(_SDK_SC327DE_128M_)
#define SESSION_LIMIT_NUM 2
#else
#define SESSION_LIMIT_NUM 5
#endif

enum PasswdExpiresState {
	    PES_None,
	    PES_CanNotModify,
	    PES_SuggestedModify,
	    PES_MustModify,
	    PES_WeakRule,
	    PES_Normal
	};

class UserManage
{
public:
	enum UserNameValidateResult {
		UVR_None,
	    UVR_Empty,
	    UVR_SameToOther,
	    UVR_OK
	};
	enum PasswordValidateResult {
	    PVR_None,
	    PVR_Empty,
	    PVR_TooShort,
	    PVR_TooLong,
	    PVR_TooWeak,
	    PVR_UnEqual,
	    PVR_PwEqual,
	    PVR_Repeated,
	    PVR_NoContinuity,
	    PVR_OK
	};
	enum GlobalAuthority {
		GA_ParaConfig,		
		GA_HddManage, 	    
		GA_RemoteCtrl,		
		GA_SysMaintain, 	
		GA_LogSearch,		
		GA_PtzCruise,	    
		GA_SEQCtrl, 	    
		GA_ManualRecord,    
		GA_ManualCapture,	
		GA_AudioCtrl,	
    	GA_RetailFunktion,
    	GA_ZeroChn,
		GA_FaceSearch,
		GA_Count
	};
	enum UserAuthority {
		UA_Param,			
		UA_Storage, 		
		UA_Login,			
		UA_Maintain, 		
		UA_Log,				
		UA_PTZ,				
		UA_Curise, 			
		UA_PlayBack,		
		UA_BackUp,			
		UA_Audio,			
		UA_Count
	};

	static void Init();
	static UserManage *instance();

	void sendPasswdState();
	int getUserPasswdState(int index);
	int getUserPasswdState(const char *username);

	static int validateUserName(int index, const char *newName);
	static int validateUserName(const char *username, const char *newName);
	static int validatePassword(int index, const char *newUsername, const char *newPasswd, bool checkComplexity = false);
	static int validatePassword(const char *username, const char *newUsername, const char *newPasswd, bool checkComplexity = false);
	static int checkPassword(const char *newPasswd, int newPwLength);

	static int getUserIndex(const char *username);
	static bool getUserName(int index, char *username, unsigned int un_sz);
	static bool getAuthResult(int index, std::string session_id);
	static bool isUserExist(int userid);
	static bool isUserExist(const char *username);
	static bool isUserEnabled(int index);
	static bool isUserEnabled(const char *username);
	static bool isUserLocked(int index);
	static bool isUserLocked(const char *username);
	static bool isUserFirstLogin(int index);
	static bool isUserFirstLogin(const char *username);
	static bool isUserPasswdCorrect(int index, const char *password);
	static bool isUserPasswdCorrect(const char *username, const char *password);

	static bool judgeAuthority(int index, int authority,int protocol = 0);//protocol: 0 http 1 rtsp
	static bool judgeAuthority(int index, GlobalAuthority authority);
	static bool judgeAuthority(const char *username, int authority);
	static bool checkAdminUser(const char *username);
	static bool canPreview(int index, int chn,int protocol = 0);//protocol: 0 http 1 rtsp
	static bool canPreview(const char *username, int chn);
	static bool canPlayback(int index, int chn,int protocol = 0);//protocol: 0 http 1 rtsp
	static bool canPlayback(const char *username, int chn);
	static bool canCtrlPtz(int index, int chn);
	static bool canCtrlPtz(const char *username, int chn);
	static bool canBackup(int index, int chn,int protocol = 0);//protocol: 0 http 1 rtsp
	static bool canBackup(const char *username, int chn);
	static int translate(string &passWord, string peer_key, int seq, string cipher); 

	IpcSysJsonPara::UserParam_t m_pRootParam;

	~UserManage();

private:
    explicit UserManage();

	unsigned char m_state[MAX_USER_NUM];
	unsigned char m_stateBackup[MAX_USER_NUM];

	static UserManage *m_pSelf;
};

class LoginUserInfo
{
public:
	 LoginUserInfo();
	 ~LoginUserInfo();

	 void AddUserInfo(const web::login::user_info& uinfo);
	 void RemoveUserInfo(const std::string& uid, const std::string& sessId);
	 void RemoveUserInfo(int iuid, const std::string& sessId);

	 void GoAwayHttpsUser(const std::string& uid, const std::string& reason);
	 void GoAwayHttpUser(const std::string& uid, const std::string& reason);
	 void GoAwayAllUser(const std::string& uid, const std::string& reason);

	 void GoAwayAllHttpsUser(const std::string& reason);
	 void GoAwayAllHttpUser(const std::string& reason);
	 std::map<std::string, std::list<boost::shared_ptr<web::login::user_info> > > &GetUserinfo(){return _userinfo;};

	 bool ChkDevicetype(const std::string& body);
	 bool ChkScheduletype(const std::string &body);
	 bool RemoveSessionFromRegister_uid(const std::string register_uid,const std::string uid);

	static LoginUserInfo& instance();
private:
	void _go_away_httporhtts_user(const std::string& uid, const std::string& reason, bool ishttps);
	void _remove_userinfo_from_uid(const std::string& uid);

	modCommon::Mutex _tmut;
	std::map<std::string, std::list<boost::shared_ptr<web::login::user_info> > > _userinfo;	
};

#endif // USERMANAGE_H

