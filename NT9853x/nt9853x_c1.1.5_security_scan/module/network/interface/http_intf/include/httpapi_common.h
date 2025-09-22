#ifndef __HTTPAPI_COMMON_H__
#define __HTTPAPI_COMMON_H__

#include <string>
#include <vector>
#include "mainthread.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "network_log.h"
#include "json_param_manage.h"

using namespace std;
typedef enum
{
    PHSF_None       = 0,
    PHSF_UNFORMAT,
    PHSF_OK,
    PHSF_FULL,
    PHSF_RDONLY,
    PHSF_BAD,
    PHSF_WARNING,
    PHSF_NoDisk
}PrewHddStateFlag;

MainThread* pCMainThread();

bool CertificateRemainTime(const std::string &strDate);
int GetCertificateRemainTime();

bool IsLeapYear(int year);
bool IsLegalTime(int hour,int min,int sec);
bool IsLegalDate(int year,int mon,int day);
bool IsLegal(int year,int mon,int day,int hour,int min,int sec);
const char *ipv6ToString(const void *src, char *dst, int ipType);
string &ltrim(string &s);
string &rtrim(string &s);
string &trim(string &s);
int stringSplit(std::vector<std::string>& dst, const std::string& src, const std::string& sep);
bool CheckIpv6Param(const string &strIPV6);
bool dateToString(string &strDate, unsigned char y, unsigned char m, unsigned char d, unsigned char mode);
bool stringToDate(const string &strDate, unsigned char &y, unsigned char &m, unsigned char &d, unsigned char mode);
bool stringToDate(const string &strDate, unsigned short &y, unsigned char &m, unsigned char &d, unsigned char mode);
bool stringToDate(const string &strDate, char &y, char &m, char &d, unsigned char mode);
bool timeToString(string &strTime, unsigned char h, unsigned char m, unsigned char s);
bool stringToTime(const string &strTime, unsigned char &h, unsigned char &m, unsigned char &s);
bool stringToTime(const string &strTime, char &h, char &m, char &s);
int checkStartDateAndEndDate(unsigned char u8StartDate[3], unsigned char u8EndDate[3]);
int checkStartWeekAndEndWeek(unsigned char u8StartWeek[4], unsigned char u8EndWeek[4]);
//bool stringToIP(const string &strIP, RS_U8 IPAddr[4]);
vector<PrewHddStateFlag> getPreviewHddState();
std::vector<RS_U32> GetConflictPort(const void* dataStruct, IpcSysJsonPara::JsonParamType_E pStructEnum, std::vector<RS_U32>* addedVector);
bool CheckPortConflict(std::vector<RS_U32> vu32Port);
RS_VOID ExchangleRect(int channel, Rect_t srcRect, Rect_t &dstRect, RS_BOOL bRoiRect = RS_FALSE, RS_BOOL bflow = RS_FALSE);

namespace mini_http
{
    void initScheduleType(std::map<int, std::string> mapType, ApiFixedNode<string, 16> &ndType);
    
	template <typename T, int n>
    bool initChannelNode(ApiFixedNode<T, n> &node, int chStart, int chEnd)
    {
        if (chStart >= 0 && chEnd <= MAX_CHN_NUM && node.IsUseFixed() && node.IsString())
        {
            char buf[32];
            string Transfer;
            
            for (int i = chStart; i != chEnd; ++i)
            {
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                
                if (i < MAX_CHN_NUM) 
                {
                    rs_sprintf_s(buf, sizeof(buf), "CH%d", i + 1);
                    Transfer = buf;
                    node.AddValue(Transfer, i);
                }
            }
            
            return true;
        }
        
        return false;
    }

    bool initChannelNode(vector<ApiObjectNode> &vcNode, int chStart, int chEnd);
	bool initRoiIdNode(vector<ApiObjectNode> &vcNode, int chStart, int chEnd);
    bool initLocalNode(vector<ApiObjectNode> &vcNode, int chStart, int chEnd);

	template <typename T, int n>
	bool initLocalNode(ApiFixedNode<T, n> &node, int chStart, int chEnd)
	{
		if (chStart >= 0  && chEnd	> chStart && node.IsUseFixed() && node.IsString())
		{
			string Transfer;
			char buf[32];
			
			for (int i = chStart; i != chEnd; ++i)
			{
				rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
				rs_sprintf_s(buf, sizeof(buf), "Local->%d", i + 1);
				Transfer = buf;
				node.AddValue(Transfer, i);
			}
			
			return true;
		}
		
		return false;
	}

    template <typename T, int n>
    void InitAlarmSubType(ApiFixedNode<T, n> &node)
    {
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        node.AddValue("MotionStart", ALARM_MOTION_START);
        node.AddValue("MotionEnd", ALARM_MOTION_STOP);

        if (cpstFuncSwitch->u8IOAlarmInNum)
        {
            node.AddValue("IoAlarmStart", ALARM_IO_START);
            node.AddValue("IoAlarmEnd", ALARM_IO_STOP);
        }
    #ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
        {
            node.AddValue("OdStart", ALARM_OD_START);
            node.AddValue("OdEnd", ALARM_OD_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            node.AddValue("PidStart", ALARM_PID_START);
            node.AddValue("PidEnd", ALARM_PID_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            node.AddValue("LcdStart", ALARM_LCD_START);
            node.AddValue("LcdEnd", ALARM_LCD_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            node.AddValue("SodStart", ALARM_SOD_START);
            node.AddValue("SodEnd", ALARM_SOD_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            node.AddValue("Pd&VdStart", ALARM_PD_START);
            node.AddValue("Pd&VdEnd", ALARM_PD_STOP);
        }
  
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MULTITYPE))
        {
            node.AddValue("MultiTypeStart", ALARM_MULTITYPE_START);
            node.AddValue("MultiTypeEnd", ALARM_MULTITYPE_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            node.AddValue("FdStart", ALARM_FD_START);
            node.AddValue("FdEnd", ALARM_FD_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            node.AddValue("CcStart", ALARM_CC_START);
            node.AddValue("CcEnd", ALARM_CC_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            node.AddValue("CdStart", ALARM_CD_START);
            node.AddValue("CdEnd", ALARM_CD_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            node.AddValue("QdStart", ALARM_QD_START);
            node.AddValue("QdEnd", ALARM_QD_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            node.AddValue("LpdStart", ALARM_LPD_START);
            node.AddValue("LpdEnd", ALARM_LPD_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
        {
            node.AddValue("IntrusionStart", ALARM_INTRUSION_START);
            node.AddValue("IntrusionEnd", ALARM_INTRUSION_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
        {
            node.AddValue("RegionEntranceStart", ALARM_REGIONENTRANCE_START);
            node.AddValue("RegionEntranceEnd", ALARM_REGIONENTRANCE_STOP);
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
        {
            node.AddValue("RegionExitingStart", ALARM_REGIONEXITING_START);
            node.AddValue("RegionExitingEnd", ALARM_REGIONEXITING_STOP);
        }
    #endif
        if (cpstFuncSwitch->SupportRSD)
        {
            node.AddValue("RsdStart", ALARM_RSD_START);
            node.AddValue("RsdEnd", ALARM_RSD_STOP);
        }
        if (cpstFuncSwitch->PirEnable)
        {
            node.AddValue("PirStart", ALARM_PIR_START);
            node.AddValue("PirEnd", ALARM_PIR_STOP);
        }
        if (cpstFuncSwitch->SoundDetectionEnable)
        {
            node.AddValue("SdStart", ALARM_SD_START);
            node.AddValue("SdEnd", ALARM_SD_STOP);
        }

#ifdef _SUPPORT_THERMAL_
        node.AddValue("TfdtStart", ALARM_TFDT_START);
        node.AddValue("TfdtEnd", ALARM_TFDT_STOP);
        node.AddValue("TmsStart", ALARM_TMS_START);
        node.AddValue("TmsEnd", ALARM_TMS_STOP);
#endif

#ifdef _SUPPORT_COMBINED_ALARM_
		node.AddValue("ComAlarm", ALARM_COMBINED_STAR);
#endif

        node.AddValue("All", ALARM_ALL);
    }

    void Handle_FlickerCtrl(int Flicker, IpcSysJsonPara::MainStreamParam_t *pstMainStreamParam, IpcSysJsonPara::SubStreamParam_t *pstSubStreamParam,
                            IpcSysJsonPara::MobileStreamParam_t *pstMobileStreamParam, int channel);
}

#endif

