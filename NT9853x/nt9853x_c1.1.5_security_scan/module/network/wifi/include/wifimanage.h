#ifdef _SUPPORT_NETWORK_WIFI_56X_

#ifndef __WIFIMANAGE_H__
#define __WIFIMANAGE_H__

#include <vector>

typedef struct
{
    char ssid[128];              
    char password[128];          
    char encryption_type[128];   
    char bssid[128];             
    int signal_strength[2];      
}RouterInfo_S;

class WifiManage
{
public:
    typedef enum
    {
        AP_MODE = 0,
        STA_MODE = 1,
        INVALID_WPA_MODE
    }WpaMode_E;

    typedef enum
    {
        WIFI_DHCP,
        WIFI_STATIC,
        INVALID_WIFI_NETMODE
    }WifiNetMode_E;
    
    static WifiManage *Instance() { static WifiManage obj; return &obj; }

    bool InitWifiManage();
    int ConnectRouter(RouterInfo_S *pstRouterInfo = 0L);
    void StartWpaModule(unsigned char u8WpaMode,bool brocast = true);
    void StopWpaModule();
    bool ScanRouter(std::vector<RouterInfo_S> &vRouterInfo, bool bFilterSameSsid = true);
    bool GetWifiDriverLinkState();

    unsigned char GetWpaMode() { return m_u8WpaMode; }
    unsigned char GetWifiConnectStatus() { return m_u8WifiConnectStatus; }
	bool IsFirstConnet(){return firstConnetRoute;}
	void SetFirstConnet(bool value){firstConnetRoute = value;}

private:
    WifiManage();
    ~WifiManage() {}

    static void *WifiManageThread(void *pParam);
    
    std::string Utf8ToStr(const char *ps8Utf8Data);

    bool GetWpaState(const std::string strCheck, std::string &strState);
    int GetSignalStrength(unsigned char *pu8SignalGrade = NULL);
    std::vector<RouterInfo_S> AnalysisRouterList(const std::string sData, bool bFilterSameSsid);
    bool GetIndexFromString(const std::string sData, int *ps32Index);
    void ProcessWifiNetwork(bool bConnect);
    void ChangeHighRssiRouter(int s32CurRssiValue);

    long m_ThreadId;
    unsigned char m_u8WpaMode;                  
    bool m_bRouterScaning;                      
    unsigned char m_u8WifiConnectStatus;        
    std::string m_strBssid;                     
    bool firstConnetRoute;                      
};

#endif
#endif
