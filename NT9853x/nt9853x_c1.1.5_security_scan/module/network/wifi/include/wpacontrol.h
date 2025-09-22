#ifdef _SUPPORT_NETWORK_WIFI_56X_

#ifndef __WPACONTROL_H__
#define __WPACONTROL_H__

#include <sys/un.h>
#include <string>

typedef struct
{
	int s;
	struct sockaddr_un local;
	struct sockaddr_un dest;
}WpaCtrl_S;

class WpaControl
{
public:
    static WpaControl *Instance() { static WpaControl obj; return &obj; }

    /**
     * wpa_ctrl_open - Open a control interface to wpa_supplicant/hostapd
     * @ps8Path: Path for UNIX domain sockets; ignored if UDP sockets are used.
     * Returns: true on success, false on error
     *
     * This function is used to open a control interface to wpa_supplicant/hostapd.
     * ctrl_path is usually /var/run/wpa_supplicant or /var/run/hostapd. This path
     * is configured in wpa_supplicant/hostapd and other programs using the control
     * interface need to use matching path configuration.
     */
    bool Open(const std::string sPath);

    /**
     * wpa_ctrl_close - Close a control interface to wpa_supplicant/hostapd
     *
     * This function is used to close a control interface.
     */
    void Close();

    /**
     * wpa_ctrl_request - Send a command to wpa_supplicant/hostapd
     * @ps8Cmd: Command; usually, ASCII text, e.g., "PING"
     * @ps8Reply: Buffer for the response
     * Returns: true or false
     *
     * This function is used to send commands to wpa_supplicant/hostapd. Received
     * response will be written to reply and reply_len is set to the actual length
     * of the reply. This function will block for up to two seconds while waiting
     * for the reply. If unsolicited messages are received, the blocking time may
     * be longer.
     */
    bool Request(const std::string sCmd, std::string &sReply);

    WpaCtrl_S *GetWpaCtrlPtr() { return m_pstWpaCtrl; }

private:
    WpaControl():m_pstWpaCtrl(0L) {}
    ~WpaControl() {}

    WpaCtrl_S *m_pstWpaCtrl;
};

#endif
#endif

