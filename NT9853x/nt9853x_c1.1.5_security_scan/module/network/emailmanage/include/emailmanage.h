#ifdef _SUPPORT_EMAIL_
#pragma once

#include "rslock.h"
#include "json_param.h"
#include <sstream>
#include <curl/curl.h>
#if defined(_SUPPORT_OUTLOOK_EMAIL_)
#include "timerpool.h"
#define GET_DEVICE_CODE_URL "https://login.microsoftonline.com/common/oauth2/v2.0/devicecode"
#define CLIENT_ID "43883dd5-b673-4864-8228-f2fe2d93b974"
#define MAIL_SEND_URL "https://graph.microsoft.com/Mail.Send"
#define REQUEST_ACCESS_TOKEN_URL "https://login.microsoftonline.com/common/oauth2/v2.0/token"
#define OUTLOOK_SEND_MAIL_URL "https://graph.microsoft.com/v1.0/me/sendMail"

typedef enum _EMAIL_STATUS_E_{
    EMAIL_ACTIVATED,
    EMAIL_UNACTIVATED
}EMAIL_STATUS_E;
#endif

class EmailManage
{
public:
    
    struct AnnexInfo_S
    {
        std::string sName;       
        std::vector<char> vData; 
    };

    
    struct EmailData_S
    {
        friend class EmailManage;

    public:
        void AddNetInfoText();
        void AddText(const std::string &sData);
        void AddAnnex(const AnnexInfo_S &stAnnexInfo);

        EmailData_S(const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL)
        {
            pstParam = pstEmail;
        }

    private:
        void GetEmailData(std::stringstream &sEmailData);
		#if defined(_SUPPORT_OUTLOOK_EMAIL_)
		void GetOutlookEmailData(std::stringstream &sEmailData);
		#endif

        RsMuteLock EmailDataLock;                        
        std::string sText;                               
        std::vector<AnnexInfo_S> vAnnex;                 
        const IpcSysJsonPara::NewEmailParam_t *pstParam; 
    };

    
    struct AlarmInfo_S
    {
        int s32Chn;        
        AlarmType_E eType; 
        DateTime_t stTime; 

        
        std::map<int, AnnexInfo_S> mapChnSnapInfo; 
        void AddChnSnap(int s32SnapChn);

        
        std::string sObjName;     
        std::string sGrpName;     
        AnnexInfo_S stGrpImgInfo; 
    };

    static EmailManage *Instance()
    {
        static EmailManage obj;
        return &obj;
    }

    bool UpdateEmailParam();
    void AddAlarmEmail(AlarmInfo_S &stAlarmInfo);
    int SendEmail(EmailData_S &stEmailBody);

	#if defined(_SUPPORT_OUTLOOK_EMAIL_)
	struct OutlookEmail_S
	{
		OutlookEmail_S();
        ~OutlookEmail_S();

	public:
		void activeOutlookEmail(std::function<void(int)> fnCb = NULL);
		void getDeviceCodeByUrl(std::function<void(int)> fnCb = NULL);
		
		void enableOutlookEmail();
		void disableOutlookEmail();
		void deactivateOutlookEmail(); 
		int getUserCodeAndUrl();
		void getAccessToken();  
		bool getActivateStatus();
		std::string getVerifUrl();
		std::string getUserCode();
		int sendOutlookEmail(EmailData_S &stEmailData);

	private:
		bool outlookEmailEnable();  
		void startGetTokenTimer(int time);  
		void stopGetTokenTimer();  
		void startRefreshAcsToken(int time);  
		void stopRefreshAcsToken();  
		void refreshAccessToken();
		int sendDataToOutlookServer(std::string srMtd,
				std::string &srUrl, struct curl_slist *pstHd, const char *pSndDt,
				unsigned int uiSz, std::string &srRcvDt, long *pRespCode = NULL);  
		bool parse_req(std::string& value, const std::string& key,const std::string& recv_buf);
    	std::string base64_url_decode(const std::string& input);
    	std::string parse_jwt_payload_value(const std::string& jwt_str,const std::string& key);  

		std::string m_srDeviceCode;  
		std::string m_srUserCode;  
		std::string m_srVerifUrl;  
		std::string m_srAccessToken;  
		std::string m_srRefreshToken;  
		std::string m_srEmailAccount;  
		pthread_mutex_t m_tkMtCtl;  
		pthread_mutex_t m_tmMtCtl;  
		timer_id m_getTkTmId;
		timer_id m_rfTkTmId;
		int m_intervalTime;  
		int m_durationTime;  
		EMAIL_STATUS_E m_bActiveStatus;  
	};
	#endif

	#if defined(_SUPPORT_OUTLOOK_EMAIL_)
	OutlookEmail_S *m_pstOutlookEmail; 
	#endif
private:
    
    struct AlarmEmail_S
    {
        static unsigned int GetIntervalTime();
        static std::string GetAlarmTitleName(AlarmType_E eType);
        static std::string GetAlarmSnapName(AlarmType_E eType);

        void AddAlarm(AlarmInfo_S &stAlarmInfo);
        void TimeToSendEmail();
        void UpdateTimer();

        AlarmEmail_S();
        ~AlarmEmail_S();

        RsMuteLock AlarmEmailLock;                      
        int s32TimerId = -1;                            
        std::vector<AlarmInfo_S> vAlarmInfo[ALARM_MAX]; 
        bool bHasChnSnapData[MAX_CHN_NUM]{};            
                                                        
        bool bHasGrpImgData[ALARM_MAX]{};               
                                                        
    };

    EmailManage();
    ~EmailManage();

    static unsigned int CurlReadDataCb(char *ptr, unsigned int size, unsigned int nmemb, void *userdata);

    pthread_mutex_t m_SendEmailLock; 
    CURL *m_pCurl;                   
    AlarmEmail_S *m_pstAlarmEmail;   
};

#endif
