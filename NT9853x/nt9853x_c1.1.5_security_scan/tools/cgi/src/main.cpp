#include <functional>
#include <unistd.h>

#include "timerpool.h"
#include "localsocketclient.h"
#include "cmdexecutor.h"
#include "cmdparser.h"
#include "execcmdtype.h"
#include <string>
#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdio>
#include "json.hpp"

using namespace std;
using json = nlohmann::json;

enum error{err1,err2};
#define GET_IP_CMD "ifconfig %s|grep 'inet '|awk '{print $2}'"
#define GET_MAC_CMD "ifconfig %s|grep 'ether '|awk '{print $2}'"
#define DLOG(formats, args...)                                           \
    do                                                                   \
    {                                                                    \
        fprintf(stderr, "[%s:%d] " formats, __func__, __LINE__, ##args); \
    } while (0)

#define STATUS_OK_MACRO(jOutput)     \
    do                               \
    {                                \
        jOutput["statusCode"] = 200; \
        jOutput["statusMsg"] = "OK"; \
    } while (0)
inline void printError(const string &msg)
{
    fprintf(stdout, "{\"statusCode\": 400, \"statusMsg\": \"%s\"}", msg.c_str());
}

// Reference: https://stackoverflow.com/questions/122616/how-do-i-trim-leading-trailing-whitespace-in-a-standard-way
// Note: This function returns a pointer to a substring of the original string.
// If the given string was allocated dynamically, the caller must not overwrite
// that pointer with the returned value, since the original pointer must be
// deallocated using the same allocator with which it was allocated.  The return
// value must NOT be deallocated using free() etc.
char *trimwhitespace(char *str)
{
  char *end;

  // Trim leading space
  while(isspace((unsigned char)*str)) str++;

  if(*str == 0)  // All spaces?
    return str;

  // Trim trailing space
  end = str + strlen(str) - 1;
  while(end > str && isspace((unsigned char)*end)) end--;

  // Write new null terminator character
  end[1] = '\0';

  return str;
}

string getIp(string &interface)
{
    char cmd[1024] = {0};
    FILE *fp = NULL;
    rs_snprintf_s(cmd, 1024, 1024-1, GET_IP_CMD, interface.c_str());
    fp = popen(cmd, "r");
    if(fp != NULL) {
        char result[32] = {0};
        fgets(result, sizeof(result), fp);
		pclose(fp);
        return trimwhitespace(result);
    }
    return "";
}

string getMac(string &interface)
{
    char cmd[1024] = {0};
    FILE *fp = NULL;
    rs_snprintf_s(cmd, 1024, 1024-1, GET_MAC_CMD, interface.c_str());
    fp = popen(cmd, "r");
    if(fp != NULL) {
        char result[32] = {0};
        fgets(result, sizeof(result), fp);
		pclose(fp);
        return trimwhitespace(result);
    }
    return "";
}

int getLiveCapabilitiesEx()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetLiveCapabilitiesEx, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int startLiveStreamEx(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    rs_memcpy_s((void *)ec->argbuf.data(), ec->argbuf.size(), arg.data(), arg.size());
    int ret = ec->sendMsg(0, ESCT_StartLiveStreamEx, arg.data(), arg.size() + 1);

    if(0 == ret)
        return 1;

    return 0;
    /*json jDevice;
    json jOutput;
    json jContent;
    json jChannels;
    json jArg = json::parse(arg);
    READ_SAMPLE_DEVICE(jDevice);
    STATUS_OK_MACRO(jOutput);
    string protocol;
    for (json::iterator i = jArg["preferProtocol"].begin(); i != jArg["preferProtocol"].end(); i++)
    {
        string _protocol = i.value();
        for (auto &it : jDevice["protocol"])
        {
            if (_protocol.compare((string)it) == 0)
            {
                protocol = it;
            }
        }
    }
    if (protocol.empty())
    {
        printError("can't find sutible protocol");
        return 1;
    }
    for (json::iterator i = jArg["channels"].begin(); i != jArg["channels"].end(); i++)
    {
        json jChannel = *i;
        int channelId = jChannel["channelId"];
        int devChannelId = -1;
        for (auto &it : jDevice["channels"])
        {
            json jDevChannel = it;
            if (channelId == jDevChannel["channelId"])
            {
                json jRespChannel;
                json jDirection;
                string streamType = jChannel["streamType"];
                devChannelId = channelId;
                jRespChannel["channelId"] = channelId;
                jRespChannel["url"] = jDevChannel["channelRTSPUrl"];
                if (streamType.find("video") != string::npos ||
                    streamType.find("Video") != string::npos)
                {
                    json jDir;
                    jDir["video"] = jDevChannel["channelWebrtcVideoDirection"];
                    jDirection.push_back(jDir);
                }
                if (streamType.find("audio") != string::npos)
                {
                    json jDir;
                    jDir["audio"] = jDevChannel["channelWebrtcAudioDirection"];
                    jDirection.push_back(jDir);
                }
                jRespChannel["direction"] = jDirection;
                jChannels.push_back(jRespChannel);
                break;
            }
        }
        if (devChannelId == -1)
        { // channel not found
            string s = "no such channel " + to_string(channelId);
            printError(s.c_str());
            return 1;
        }
    }
    jContent["channels"] = jChannels;
    jOutput["content"] = jContent;
    cout << jOutput.dump();*/
}

int getChannelNames()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetChannelNames, "", 0);
    if(0 == ret)
        return 1;

    return 0;
    /*json jDevice;
    json jChannels;
    json jOutput;
    json jContent;
    json jNames;
    READ_SAMPLE_DEVICE(jDevice);
    STATUS_OK_MACRO(jOutput);
    jChannels = jDevice["channels"];
    for(auto &i: jChannels) {
        json jChannel = (json)i;
        json jName;
        jName["channel"] = jChannel["channelId"];
        jName["name"] = jChannel["channelName"];
        jNames.push_back(jName);
    }
    jContent["names"] = jNames;
    jOutput["content"] = jContent;
    cout << jOutput.dump();*/
}

int getChannelName(string &arg)
{
    CmdExecutor *ec = CmdExecutor::self();
    json jArg = json::parse(arg.data());
    uint32_t id = jArg["channel"];
    char chid[3];
    rs_sprintf_s(chid, sizeof(chid), "%u", id);
    int ret = ec->sendMsg(0, ESCT_GetChannelName, chid, sizeof(chid));
    if(0 == ret)
        return 1;

    return 0;
}

int queryStorageList(string &arg)
{
	CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_QueryStorageList, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}


int panTiltStep(string &arg)
{
	CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_PanTiltStep, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int zoomStep(string &arg)
{
	if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
	CmdExecutor *ec = CmdExecutor::self();
	rs_memcpy_s((void *)ec->argbuf.data(), ec->argbuf.size(), arg.data(), arg.size());
    int ret = ec->sendMsg(0, ESCT_ZoomStep, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int addEventRecordingTriggers(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }

    CmdExecutor *ec = CmdExecutor::self();
    rs_memcpy_s((void *)ec->argbuf.data(), ec->argbuf.size(), arg.data(), arg.size());
    int ret = ec->sendMsg(0, ESCT_AddEventRecordingTriggers, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}
int removeEventRecordingTriggers(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }

    CmdExecutor *ec = CmdExecutor::self();
    rs_memcpy_s((void *)ec->argbuf.data(), ec->argbuf.size(), arg.data(), arg.size());
    int ret = ec->sendMsg(0, ESCT_RemoveEventRecordingTriggers, arg.data(), arg.size() + 1);

    if(0 == ret)
        return 1;

    return 0;
}
int addPushNotificationTriggers(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }

    CmdExecutor *ec = CmdExecutor::self();
    rs_memcpy_s((void *)ec->argbuf.data(), ec->argbuf.size(), arg.data(), arg.size());
    int ret = ec->sendMsg(0, ESCT_AddPushNotificationTriggers, arg.data(), arg.size() + 1);

    if(0 == ret)
        return 1;

    return 0;
}
int removePushNotificationTriggers(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }

    CmdExecutor *ec = CmdExecutor::self();
    rs_memcpy_s((void *)ec->argbuf.data(), ec->argbuf.size(), arg.data(), arg.size());
    int ret = ec->sendMsg(0, ESCT_RemovePushNotificationTriggers, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}


int getStorageInfo(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    rs_memcpy_s((void *)ec->argbuf.data(), ec->argbuf.size(), arg.data(), arg.size());
    json jArg = json::parse(arg.data());
    string hdd_id = jArg["value"];
    int ret = ec->sendMsg(0, ESCT_GetStorageInfo, hdd_id.data(), hdd_id.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int getDeviceInfo()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetDeviceInfo, "", 0);
    if(0 == ret)
    {
        return 1;
    }
    return 0;
}

int getCameraCapability()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetCameraCapability, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int getVideoFormatPreset(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }

    CmdExecutor *ec = CmdExecutor::self();
    rs_memcpy_s((void *)ec->argbuf.data(), ec->argbuf.size(), arg.data(), arg.size());
    int ret = ec->sendMsg(0, ESCT_GetVideoFormatPreset, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int setVideoFormatPreset(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_SetVideoFormatPreset, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;

}

int getPlaybackCapabilities()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetPlaybackCapabilities, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int startPlayback(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_StartPlayback, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int startSpeaker(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_StartSpeaker, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int getChannelsCapabilities()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetChannelsCapabilities, "", 0);
    if(0 == ret)
        return 1;

    return 0;

}

int getAllSettings(string &arg)
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetAllSettings,arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;

}


int queryEventListByNumber(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_QueryEventListByNumber, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int queryEventCalendar(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_QueryEventCalendar, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;

}

int getChannelInfo(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    json Arg = json::parse(arg.data());
    uint32_t ch = Arg["channel"];
    int ret = ec->sendMsg(0, ESCT_GetChannelInfo, &ch, sizeof(ch));
    if(0 == ret)
        return 1;

    return 0;

}

int startEventDownloadwithURL(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_StartEventDownloadwithURL, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int setEventRecordingTriggers(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_SetEventRecordingTriggers, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int getEventRecordingTriggers(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetEventRecordingTriggers, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;

}

int enableAllLocalRecording(string &arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_EnableAllLocalRecording, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int isAllLocalRecordingEnabled(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_IsAllLocalRecordingEnabled, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int getName()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetName, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int setName(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_SetName, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int reboot()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_Reboot, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int upgradeFirmware(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_UpgradeFirmware, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int getTunnelServerPorts()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_GetTunnelServerPorts, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int writeFirmware()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_WriteFirmware, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int setChannelName(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_SetChannelName, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;

}

int setPushNotificationTriggers(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_SetPushNotificationTriggers, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int enableAlarmOutput(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_EnableAlarmOutput, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;

}

int isAlarmOutputEnabled()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_IsAlarmOutputEnabled, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int checkFirmwareUpgradeStatus()
{
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_CheckFirmwareUpgradeStatus, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int upgradeChannelFirmware(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_UpgradeChannelFirmware, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int checkChannelUpgradeStatus(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_CheckChannelUpgradeStatus, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int enablePushNotification(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_EnablePushNotifications, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int isPushNotificationEnabled(string & arg)
{
    if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_IsPushNotificationEnabled, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}

int addPushNotificationService(string & arg)
{
	if(arg.empty())
	{
		fprintf(stderr, "Invalid arguments.\n");
		return 1;
	}
	CmdExecutor *ec = CmdExecutor::self();
	int ret = ec->sendMsg(0, ESCT_AddPushNotificationService, arg.data(), arg.size() + 1);
	if(0 == ret)
		return 1;

    return 0;
}

int formatStorage(string & arg)
{
	if(arg.empty())
	{
		fprintf(stderr, "Invaild arguments.\n");
		return 1;
	}
	CmdExecutor *ec = CmdExecutor::self();
	int res = ec->sendMsg(0, ESCT_FormatStorage, arg.data(), arg.size() + 1);
	if(0 == res)
	{
		return 1;
	}
	return 0;
}

int StartZoomIn()
{
	CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_StartZoomIn, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int StartZoomOut()
{
	CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_StartZoomOut, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int StopZoomInOut()
{
	CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_StopZoomInOut, "", 0);
    if(0 == ret)
        return 1;

    return 0;
}

int QueryEventList(string & arg)
{
	if(arg.empty())
    {
        fprintf(stderr, "Invalid arguments.\n");
        return 1;
    }
    CmdExecutor *ec = CmdExecutor::self();
    int ret = ec->sendMsg(0, ESCT_QueryEventList, arg.data(), arg.size() + 1);
    if(0 == ret)
        return 1;

    return 0;
}


void help(int argc, char **argv)
{
    printf("Usage: %s -f <func> [-a <arg>]\n", argv[0]);
}

int parseCommand(int argc, char **argv)
{
    if (strcmp(argv[1], "-f") != 0)
    {
        if (strcmp(argv[1], "-secretId") == 0)
        {
            printf("{\"statusCode\":200,\"statusMsg\":\"OK\",\"content\":{\"secretId\":\"AAAAAAAAA\"}}");
            return 0;
        }
        else if (strcmp(argv[1], "-psk") == 0)
        {
            if (strcmp(argv[2], "admin") == 0)
            {
                printf("{\"statusCode\":200,\"statusMsg\":\"OK\",\"content\":{\"psk\":\"12345678\"}}");
            }
            else
            {
                printf("{\"statusCode\":400}");
            }
            return 0;
        }
        else if (strcmp(argv[1], "-pincode") == 0)
        {
            printf("{\"statusCode\":200,\"statusMsg\":\"OK\",\"content\":{\"pincode\":\"0000\"}}");
            return 0;
        }
        else
        {
            fprintf(stderr, "Invalid arguments.\n");
            fprintf(stdout, "{\"statusCode\": 400, \"statusMsg\": \"%s failed\"}", argv[1]);
            return 1;
        }
    }
    else
    {
        string func = argv[2];
        string arg;
        try
        {
            if (argc > 4)
            {
                if (strcmp(argv[3], "-a") == 0)
                {
                    arg = argv[4];
                }
            }
            if (func.compare("getLiveCapabilitiesEx") == 0)
            {
                return getLiveCapabilitiesEx();
            }
            else if (func.compare("startLiveStreamEx") == 0)
            {
                return startLiveStreamEx(arg);
            }
            else if(func.compare(("getPlaybackCapabilities")) == 0)
            {
                return getPlaybackCapabilities();
            }
            else if (func.compare("getChannelNames") == 0)
            {
                return getChannelNames();
            }
            else if (func.compare("getChannelName") == 0)
            {
                return getChannelName(arg);
            }
            else if(func.compare("getStorageInfo") == 0) {
                return getStorageInfo(arg);
            }
            else if (func.compare("getDeviceInfo") == 0)
            {
                //printf("get cmd : getDeviceInfo main:652\n");
                return getDeviceInfo();
            }
            else if (func.compare("getCameraCapability") == 0)
            {
                return getCameraCapability();
            }
            else if (func.compare("getVideoFormatPreset") == 0)
            {
                return getVideoFormatPreset(arg);
            }
            else if (func.compare("startPlayback") == 0)
            {
                return startPlayback(arg);
            }
            else if(func.compare("getChannelsCapabilities") == 0)
            {
                return getChannelsCapabilities();
            }
            else if(func.compare("queryEventListByNumber") == 0)
            {
                return queryEventListByNumber(arg);
            }
            else if(func.compare("queryEventCalendar") == 0)
            {
                return queryEventCalendar(arg);
            }
            else if(func.compare("getChannelInfo") == 0)
            {
                return getChannelInfo(arg);
            }
            else if(func.compare("startEventDownloadwithURL") == 0)
            {
                return startEventDownloadwithURL(arg);
            }
            else if(func.compare("setEventRecordingTriggers") == 0)
            {
                return setEventRecordingTriggers(arg);
            }
            else if(func.compare("getEventRecordingTriggers") == 0)
            {
                return getEventRecordingTriggers(arg);
            }
            else if(func.compare("enableAllLocalRecording") == 0)
            {
                return enableAllLocalRecording(arg);
            }
            else if(func.compare("isAllLocalRecordingEnabled") == 0)
            {
                return isAllLocalRecordingEnabled(arg);
            }
            else if(func.compare("getName") == 0)
            {
                return getName();
            }
            else if(func.compare("setName") == 0)
            {
                return setName(arg);
            }
            else if(func.compare("reboot") == 0)
            {
                return reboot();
            }
            else if(func.compare("getTunnelServerPorts") == 0)
            {
                return getTunnelServerPorts();
            }
            else if(func.compare("upgradeFirmware") == 0)
            {
                return upgradeFirmware(arg);
            }
            else if(func.compare("writeFirmware") == 0)
            {
                return writeFirmware();
            }
            else if(func.compare("setChannelName") == 0)
            {
                return setChannelName(arg);
            }
            else if(func.compare("enableAlarmOutput") == 0)
            {
                return enableAlarmOutput(arg);
            }
            else if(func.compare("isAlarmOutputEnabled") == 0)
            {
                return isAlarmOutputEnabled();
            }
            else if(func.compare("setPushNotificationTriggers") == 0)
            {
                return setPushNotificationTriggers(arg);
            }
            else if(func.compare("checkFirmwareUpgradeStatus") == 0)
            {
                return checkFirmwareUpgradeStatus();
            }
            else if(func.compare("upgradeChannelFirmware") == 0)
            {
                return upgradeChannelFirmware(arg);
            }
            else if(func.compare("checkChannelUpgradeStatus") == 0)
            {
                return checkChannelUpgradeStatus(arg);
            }
            else if(func.compare("enablePushNotification") == 0)
            {
                return enablePushNotification(arg);
            }
			else if(func.compare("formatStorage") == 0)
			{
				return formatStorage(arg);
			}
			else if(func.compare("queryStorageList") == 0)
			{
				return queryStorageList(arg);
			}
			else if(func.compare("panTiltStep") == 0)
			{
				return panTiltStep(arg);
			}
			else if(func.compare("zoomStep") == 0)
			{
				return zoomStep(arg);
			}
            else if(func.compare("addEventRecordingTriggers") == 0)
			{
				return addEventRecordingTriggers(arg);
			}
            else if(func.compare("removeEventRecordingTriggers") == 0)
			{
				return removeEventRecordingTriggers(arg);
			}
            else if(func.compare("addPushNotificationTriggers") == 0)
			{
				return addPushNotificationTriggers(arg);
			}
            else if(func.compare("removePushNotificationTriggers") == 0)
			{
				return removePushNotificationTriggers(arg);
			}
			else if(func.compare("setVideoFormatPreset") == 0)
			{
				return setVideoFormatPreset(arg);
			}
			else if(func.compare("isPushNotificationEnabled") == 0)
			{
				return isPushNotificationEnabled(arg);
			}
			else if(func.compare("startSpeaker") == 0)
			{
				return startSpeaker(arg);
			}
			else if(func.compare("getAllSettings") == 0)
            {
                return getAllSettings(arg);
            }
			else if(func.compare("X_Abetech_startZoomIn") == 0)
            {
                return StartZoomIn();
            }
			else if(func.compare("X_Abetech_startZoomOut") == 0)
            {
                return StartZoomOut();
            }
			else if(func.compare("X_Abetech_stopZoomInOut") == 0)
            {
                return StopZoomInOut();
            }
			else if(func.compare("X_Abetech_queryEventList") == 0)
            {
                return QueryEventList(arg);
            }
            else
            {
                DLOG("Unknown function\n");
                fprintf(stdout, "{\"statusCode\": 400, \"statusMsg\": \"%s failed\"}", func.c_str());
                return 1;
            }
        } catch (error e) {
            fprintf(stdout, "{\"statusCode\": 400, \"statusMsg\": \"%s failed\"}", func.c_str());
            return 1;
        }
    }
    return 1;
}

void testCb(const LocalSocketClient::SVector &msg)
{
    printf("recieved server message.\n");
}

void sendMsg(LocalSocketClient *s)
{
    const char *msg = "test message.";
    s->sendMsg(0, 0, msg, strlen(msg) + 1);
}

int main(int argc, char **argv)
{
    TimerPool::init();
    CmdExecutor::init();
    CmdExecutor *ec = CmdExecutor::self();
    LocalSocketClient s("/dev/tutk_agent", std::bind(&CmdExecutor::recv, ec, std::placeholders::_1));
                                           
    ec->setSocket(&s);

    if (argc == 1)
    {
       help(argc, argv);
       return 1;
    }
    if (strcmp(argv[1], "-h") == 0 ||
       strcmp(argv[1], "--help") == 0)
    {
       help(argc, argv);
       return 0;
    }
    if (argc < 2)
    {
       fprintf(stderr, "Invalid arguments.\n");
       help(argc, argv);
       return 1;
    }


    if (parseCommand(argc, argv) != 0)
    {
        printf("exit here 111\n");
        return 1;
    }

    while (ec->g_waitmsg) 
    {
        usleep(10);
    }
    
    printf("exit_here_ipc_cgi\n");
    exit(0);
}
