#ifndef __RS_WPA_SUPPLICANT__
#define __RS_WPA_SUPPLICANT__
#include "bitoperation.h"
#include "commontype.h"
#include "commonfunc.h"
#include "wpa_ctrl.h"

typedef struct
{
    RS_S8 ssid[256];
    RS_S8 mac[32];
    RS_S8 security[128];
    RS_S32 rssi;
    RS_S8 pskValue[36];
}Routpeat_t;

#if 0
typedef struct
{
    RS_S32 RepeatStatus;
    RS_S8 RepeatSSID[32];
    RS_S8 ip[32];
}RouterRepeatStatus_t;

typedef enum _wifi_connect_mode_e_
{
    WCM_QRCDOE = 0,
    WCM_BUTTON,
    WCM_P2PCLIENT,
    WCM_MAX
}WifiConnectMode_E;
#endif

typedef enum _netlight_status_e_
{
    NLWS_ETH_CONNECT = 0,
    NLWS_ETH_ERROR,
    NLWS_ETH_STATUS,
    NLWS_PPP_CONNECT,
    NLWS_PPP_ERROR,
    NLWS_PPP_STATUS,
    NLWS_WLAN_CONNECT,
    NLWS_WLAN_ERROR,
    NLWS_WLAN_STATUS,

    NLWS_BUTTON,
}NetLightWorkStatus_E;

class RsWpaCtrlAdapter
{
public:
    static RsWpaCtrlAdapter* Instance();
    RS_BOOL InitWifiDrive();
    RS_VOID StartWpaModule(RS_BOOL isApMode);
    RS_VOID StopWpaModule();

    RS_VOID ConfigWifi();
    RS_S32 Connect(const RS_S8 *pstSSID, const RS_S8 *pstPassword, const RS_S8* pstMode, RS_BOOL isInit);
    RS_S32 InitWifiRouterStation(RS_VOID* pvin = NULL);
    RS_S32 GetWifiRouterStation(RS_S8 *ps8Buf = NULL, RS_S32 s32Size = 0);
	RS_S32 GetWifiRouternumber() {return m_s32WifiRouterNum;}
	RS_S32  GetWifiStationStatu();
    RS_BOOL GetWpaModeInitStatus() { return m_isInitWpaMode; }
    RS_BOOL GetWifiInitStatus() { return m_isInitWifi; }
    RS_BOOL GetAPModeInitStatus() { return m_isInitAPMode; }
    RS_BOOL CheckWpaWorkStatus() { return ((m_isWifiScanning || m_isWifiConnecting) ? RS_TRUE : RS_FALSE); }
    struct wpa_ctrl * GetWpaCtrlPtr() { return m_pstWpaCtrl; }

	RS_VOID SetNetLighRuning(RS_BOOL bNetLighRuning) { m_isNetLighRuning = bNetLighRuning; }

	
private:
    RsWpaCtrlAdapter();
    ~RsWpaCtrlAdapter();

    RS_S32 SetWifiRouterStation(Routpeat_t & stRoutPeat);

public:
    RS_U8 m_u8NetLightWorkStatus[BITS_TO_BYTES(NLWS_BUTTON)];   /*         ，NetLightWorkStatus_E,     ;
                                        ：        ，       ，               */
	RS_BOOL m_isNetLighRuning;
    CMutLock m_cLightStatustLock;

private:
    static RsWpaCtrlAdapter* m_pInstance;
	struct wpa_ctrl *m_pstWpaCtrl;
	Routpeat_t *m_pstWifiRouterList;
	RS_S32  m_s32WifiRouterNum;
	RS_S32  m_s32WifiIndex;
	RS_S32  m_s32WifiNetLight;
	RS_U8   m_u8WifiIPAddr[4];
	RS_BOOL m_isInitWpaMode;
	RS_BOOL m_isInitAPMode;
    RS_BOOL m_isInitWifi;
    RS_BOOL m_isWifiConnecting;
    RS_BOOL m_isWifiScanning;
	RS_BOOL m_isQrCoreChecking;
};


#endif /* __RS_WPA_SUPPLICANT__ */

