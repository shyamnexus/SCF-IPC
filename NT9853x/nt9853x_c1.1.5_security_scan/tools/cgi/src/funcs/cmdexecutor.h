#ifndef CMDEXECUTOR_H
#define CMDEXECUTOR_H

#include "taskqueue.h"
#include "cmdparser.h"
#include  <vector>
class CmdParser;
class CmdExecutor : public TaskQueue
{
public:
    typedef AbstractLocalSocket::SVector SVector;
    typedef AbstractLocalSocket::MsgHeader MsgHeader;

	CmdExecutor(const CmdExecutor& t) = delete;
	CmdExecutor& operator=(const CmdExecutor& t) = delete;
    static CmdExecutor *self() { return m_pSelf; }
    static void init();

    ~CmdExecutor();

    SVector exec(int mainType, int subType, const void *buf = NULL, int size = 0)
    { return m_pParser->exec(mainType, subType, buf, size); }

    int sendMsg(int mainType, int subType, const void *pMsgBody, int msgSize, int ret = 0)
    {
        while(!isReady())
        {
            usleep(10);
        } 

        g_waitmsg = true;
        return m_pSocket->sendMsg(mainType, subType, pMsgBody, msgSize, NULL, ret);
    }

    int sendMsg(MsgHeader *pRecvhead, const void *pMsgBody, int msgSize, int ret = 0)
    { return m_pSocket->sendMsg(-1, -1, pMsgBody, msgSize, pRecvhead, ret); }

    int sendMsg(MsgHeader *pRecvhead, int ret)
    { return m_pSocket->sendMsg(-1, -1, NULL, 0, pRecvhead, ret); }

    void setSocket(AbstractLocalSocket *s);
    void recv(const SVector &msg);
	bool isReady() const;

    bool g_waitmsg;
    std::vector<char> argbuf;
private:
    CmdExecutor();

    void replyLater(const SVector &msg);

    void replyTest(MsgHeader *pHd, const void *pDat, int size);
    void GetDeviceInfo(MsgHeader *pHd, const void *pDat, int size);
    void GetLiveCapabilitiesEx(MsgHeader *pHd, const void *msg, int);
    void StartLiveStreamEx(MsgHeader *pHd, const void *msg, int);
    void GetPlaybackCapabilities(MsgHeader *pHd, const void *msg, int);
    void GetChannelNames(MsgHeader *pHd, const void *msg, int);
    void GetChannelName(MsgHeader *pHd, const void *msg, int);
    void GetStorageInfo(MsgHeader *pHd, const void *msg, int);
    void GetCameraCapability(MsgHeader *pHd, const void *msg, int);
    void GetVideoFormatPreset(MsgHeader *pHd, const void *msg, int);
	void SetVideoFormatPreset(MsgHeader *pHd, const void *msg, int);
    void GetChannelsCapabilities(MsgHeader *pHd, const void *msg, int);
    void StartPlayback(MsgHeader *pHd, const void *msg, int);
    void QueryEventListByNumber(MsgHeader *pHd, const void *msg, int);
    void QueryEventCalendar(MsgHeader *pHd, const void *msg, int);
    void GetChannelInfo(MsgHeader *pHd, const void *msg, int);
    void StartEventDownloadwithURL(MsgHeader *pHd, const void *msg, int);
    void SetEventRecordingTriggers(MsgHeader *pHd, const void *msg, int);
    void GetEventRecordingTriggers(MsgHeader *pHd, const void *msg, int);
    void EnableAllLocalRecording(MsgHeader *pHd, const void *msg, int);
    void IsAllLocalRecordingEnabled(MsgHeader *pHd, const void *msg, int);
    void GetName(MsgHeader *pHd, const void *msg, int);
    void SetName(MsgHeader *pHd, const void *msg, int);
    void Reboot(MsgHeader *pHd, const void *msg, int);
    void GetTunnelServerPorts(MsgHeader *pHd, const void *msg, int);
    void UpgradeFirmware(MsgHeader *pHd, const void *msg, int);
    void WriteFirmware(MsgHeader *pHd, const void *msg, int);
    void SetChannelName(MsgHeader *pHd, const void *msg, int);
    void EnableAlarmOutput(MsgHeader *pHd, const void *msg, int);
    void IsAlarmOutputEnabled(MsgHeader *pHd, const void *msg, int);
    void setPushNotificationTriggers(MsgHeader *pHd, const void *msg, int);
    void CheckFirmwareUpgradeStatus(MsgHeader *pHd, const void *msg, int);
    void UpgradeChannelFirmware(MsgHeader *pHd, const void *msg, int);
    void CheckChannelUpgradeStatus(MsgHeader *pHd, const void *msg, int);
    void EnablePushNotification(MsgHeader *pHd, const void *msg, int);
	void formatStorage(MsgHeader *pHd, const void *msg, int);
	void queryStorageList(MsgHeader *pHd, const void *msg, int);
	void panTiltStep(MsgHeader *pHd, const void *msg, int);
    void zoomStep(MsgHeader *pHd, const void *msg, int);
	void IsPushNotificationEnabled(MsgHeader *pHd, const void *msg, int);
    void addEventRecordingTriggers(MsgHeader *pHd, const void *msg, int);
    void removeEventRecordingTriggers(MsgHeader *pHd, const void *msg, int);
    void addPushNotificationTriggers(MsgHeader *pHd, const void *msg, int);
    void removePushNotificationTriggers(MsgHeader *pHd, const void *msg, int);
	void addPushNotificationService(MsgHeader *pHd, const void *msg, int);
    void StartSpeaker(MsgHeader *pHd, const void *msg, int);
	void getAllSettings(MsgHeader *pHd, const void *msg, int);
	void StartZoomIn(MsgHeader *pHd, const void *msg, int);
	void StartZoomOut(MsgHeader *pHd, const void *msg, int);
	void StopZoomInOut(MsgHeader *pHd, const void *msg, int);
	void QueryEventList(MsgHeader *pHd, const void *msg, int);
    CmdParser *m_pParser;
    AbstractLocalSocket *m_pSocket;
    TaskQueue *m_pCmdTQ;
    static CmdExecutor *m_pSelf;
};

#endif // CMDEXECUTOR_H
