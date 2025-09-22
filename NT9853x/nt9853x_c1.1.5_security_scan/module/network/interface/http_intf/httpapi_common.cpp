#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <algorithm>
#include "httpapi_session.h"
#include "httpapi_common.h"
#include "rs_securec.h"
#include "hddmanage.h"
#include "json_param_manage.h"

int certificate_remain_time = -1;

ApiSessionManage *pSessionManage()
{
    return ApiSessionManage::instanc();
}

MainThread* pCMainThread()
{
	return MainThread::Instance();
}

bool CertificateRemainTime(const std::string &strDate)
{
    if (strDate.empty())
    {
        certificate_remain_time = -1;
        return false;
    }

    const RS_S8 *month[] = {
        "Jan",
        "Feb",
        "Mar",
        "Apr",
        "May",
        "Jun",
        "Jul",
        "Aug",
        "Sep",
        "Oct",
        "Nov",
        "Dec"};

    RS_S32 ret, i, remaintime = 0;
    RS_S32 sY, sD;
    RS_S32 nH, nM, nS;
    RS_S8 month_str[4] = {0};
    RS_S8 gmt[4] = {0};
    RS_S64 aftertime, curtime = 0;

    DateTime_t tmpDateTime;

    ret = sscanf_s(strDate.c_str(), "%3s %02d %02d:%02d:%02d %04d %3s", month_str, (unsigned)sizeof(month_str) - 1, \
		&sD, &nH, &nM, &nS, &sY, gmt, (unsigned)sizeof(gmt) - 1);
    if (ret != 7)
    {
        certificate_remain_time = -1;
        return false;
    }

    for (i = 0; i < 12; i++)
    {
        if (strcmp(month[i], month_str) == 0)
        {
            break;
        }
    }

    tmpDateTime.year = sY - 2000;
    tmpDateTime.month = i + 1;
    tmpDateTime.day = sD;
    tmpDateTime.hour = nH;
    tmpDateTime.minute = nM;
    tmpDateTime.second = nS;

    do
    {
        RS_U64 u64Time = 0;
        struct timeval tvTime = {0, 0};
        time_t secTime = 0;
        struct tm ptmpTime = {0};

        gettimeofday(&tvTime, NULL);
        gmtime_r(&tvTime.tv_sec, &ptmpTime);
        secTime = mktime(&ptmpTime);

        u64Time = tvTime.tv_sec;
        u64Time = u64Time + tvTime.tv_sec - secTime;
        u64Time = u64Time * 1000000 + tvTime.tv_usec;

        curtime = u64Time / 1000000;
    } while (0);

    aftertime = DateTimeToU64(tmpDateTime);
    remaintime = aftertime - curtime;
    if (remaintime >= 0)
    {
        certificate_remain_time = remaintime / 86400;
    }
    else
    {
        certificate_remain_time = -1;
    }

    return true;
}

int GetCertificateRemainTime()
{
    return certificate_remain_time;
}

bool IsLeapYear(int year)
{
    if (((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0))
        return true;
    return false;
}

bool IsLegalTime(int hour, int min, int sec)
{
    if (hour < 0 || hour > 24 || min < 0 || min > 59 || sec < 0 || sec > 59)
        return false;
    return true;
}

bool IsLegalDate(int year, int mon, int day)
{
    if (year < 0 || mon <= 0 || mon > 12 || day <= 0 || day > 31)
        return false;

    if (day == 31 && (4 == mon || 6 == mon || 9 == mon || 11 == mon))
        return false;

    if (1 == mon || 3 == mon || 5 == mon || 7 == mon || 8 == mon || 10 == mon || 12 == mon)
        return true;

    if (IsLeapYear(year))
    {
        if (2 == mon && (30 == day || 31 == day))
            return false;
        return true;
    }
    else
    {
        if (2 == mon && (29 == day || 30 == day || 31 == day))
            return false;
        return true;
    }
}

bool IsLegal(int year, int mon, int day, int hour, int min, int sec)
{
     if (year < 0 || mon <= 0 || mon > 12 || day <= 0 || day > 31 || hour < 0 || hour > 24 ||
        min < 0 || min > 59 || sec < 0 || sec > 59)
        return false;

    if (1 == mon || 3 == mon || 5 == mon || 7 == mon || 8 == mon || 10 == mon || 12 == mon)
        return true;

    if (IsLeapYear(year))
    {
        if (2 == mon && (30 == day || 31 == day))
            return false;
        return true;
    }
    else
    {
        if (2 == mon && (29 == day || 30 == day || 31 == day))
            return false;
        return true;
    }
}

const char *ipv6ToString(const void *src, char *dst, int ipType)
{
    if (Ipv4Address == ipType)
    {
        inet_ntop(AF_INET, src, dst, INET_ADDRSTRLEN);
    }
    else if (Ipv6Address == ipType)
    {
        inet_ntop(AF_INET6, src, dst, INET6_ADDRSTRLEN);
    }

    return dst;
}

// trim from start
string &ltrim(string &s)
{
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), std::not1(std::ptr_fun<int, int>(std::isspace))));
    return s;
}

// trim from end
string &rtrim(string &s)
{
    s.erase(std::find_if(s.rbegin(), s.rend(), std::not1(std::ptr_fun<int, int>(std::isspace))).base(), s.end());
    return s;
}

string &trim(string &s)
{
    return ltrim(rtrim(s));
}

int stringSplit(std::vector<std::string> &dst, const std::string &src, const std::string &sep)
{
    if (src.empty() || sep.empty())
        return 0;

    int nCount = 0;
    std::string temp;
    size_t pos = 0, offset = 0;

    while ((pos = src.find_first_of(sep, offset)) != std::string::npos)
    {
        temp = src.substr(offset, pos - offset);
        if (temp.length() > 0)
        {
            dst.push_back(temp);
            nCount++;
        }
        offset = pos + 1;
    }

    temp = src.substr(offset, src.length() - offset);
    if (temp.length() > 0)
    {
        dst.push_back(temp);
        nCount++;
    }

    return nCount;
}

bool CheckIpv6Param(const string &strIPV6)
{
    RS_S8 scIpv6param[40] = {0};
    rs_sprintf_s(scIpv6param, sizeof(scIpv6param), "%s", strIPV6.c_str());
    int itmpIndex = 0;
    bool btmpUsed = false;
    int pitmpPoint[7] = {0};
    int itmpParamLen = strlen(scIpv6param);
    bool isgateway = false;
    for (int i = 0; i < itmpParamLen; i++)
    {
        if (':' == scIpv6param[i])
        {
            pitmpPoint[itmpIndex] = i;

            if (itmpIndex > 0)
            {
                if (pitmpPoint[itmpIndex] - pitmpPoint[itmpIndex - 1] > 5)
                {
                    return false;
                }

                if (1 == pitmpPoint[itmpIndex] - pitmpPoint[itmpIndex - 1])
                {
                    if (btmpUsed)
                    {
                        return false;
                    }

                    btmpUsed = true;
                }
            }

            itmpIndex++;
        }
    }

    if (itmpIndex > 7)
    {
        return false;
    }

    if ((false == btmpUsed) && (itmpIndex < 7))
    {
        return false;
    }

    if ((':' == scIpv6param[0]) || (':' == scIpv6param[itmpParamLen - 1]))
    {
        return false;
    }

    strchr(scIpv6param, '/') == NULL ? isgateway = false : isgateway = true;
    if (isgateway)
    {
        /*check ipv6 gateway length way*/
        if ((pitmpPoint[0] > 4))
            return false;
    }
    else
    {
        if ((pitmpPoint[0] > 4) || (itmpParamLen - pitmpPoint[itmpIndex - 1] > 5))
            return false;
    }

    return true;
}

bool dateToString(string &strDate, unsigned char y, unsigned char m, unsigned char d, unsigned char mode)
{
    char buf[32];
    rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
    if (mode == 0)
    {
        rs_sprintf_s(buf, sizeof(buf), "%02d/%02d/%04d", m, d, y + 2000);
        strDate = buf;
        return true;
    }
    else if (mode == 1)
    {
        rs_sprintf_s(buf, sizeof(buf), "%04d-%02d-%02d", y + 2000, m, d);
        strDate = buf;
        return true;
    }
    else if (mode == 2)
    {
        rs_sprintf_s(buf, sizeof(buf), "%02d/%02d/%04d", d, m, y + 2000);
        strDate = buf;
        return true;
    }
    return false;
}

bool stringToDate(const string &strDate, unsigned char &y, unsigned char &m, unsigned char &d, unsigned char mode)
{
    if (mode != 0 && mode != 1 && mode != 2)
        return false;
    int ret = 0;
    int nY, nM, nD;
    if (mode == 0)
        ret = sscanf(strDate.c_str(), "%02d/%02d/%04d", &nM, &nD, &nY);
    else if (mode == 1)
        ret = sscanf(strDate.c_str(), "%04d-%02d-%02d", &nY, &nM, &nD);
    else if (mode == 2)
        ret = sscanf(strDate.c_str(), "%02d/%02d/%04d", &nD, &nM, &nY);
    if (ret != 3)
        return false;
    y = nY - 2000;
    m = nM;
    d = nD;
    return true;
}

bool stringToDate(const string &strDate, unsigned short &y, unsigned char &m, unsigned char &d, unsigned char mode)
{
    if (mode != 0 && mode != 1 && mode != 2)
        return false;
    int ret = 0;
    int nY, nM, nD;
    if (mode == 0)
        ret = sscanf(strDate.c_str(), "%02d/%02d/%04d", &nM, &nD, &nY);
    else if (mode == 1)
        ret = sscanf(strDate.c_str(), "%04d-%02d-%02d", &nY, &nM, &nD);
    else if (mode == 2)
        ret = sscanf(strDate.c_str(), "%02d/%02d/%04d", &nD, &nM, &nY);
    if (ret != 3)
        return false;
    y = nY - 2000;
    m = nM;
    d = nD;
    return true;
}

bool stringToDate(const string &strDate, char &y, char &m, char &d, unsigned char mode)
{
    if (mode != 0 && mode != 1 && mode != 2)
        return false;
    int ret = 0;
    int nY, nM, nD;
    if (mode == 0)
        ret = sscanf(strDate.c_str(), "%02d/%02d/%04d", &nM, &nD, &nY);
    else if (mode == 1)
        ret = sscanf(strDate.c_str(), "%04d-%02d-%02d", &nY, &nM, &nD);
    else if (mode == 2)
        ret = sscanf(strDate.c_str(), "%02d/%02d/%04d", &nD, &nM, &nY);
    if (ret != 3)
        return false;
    y = nY - 2000;
    m = nM;
    d = nD;
    return true;
}

bool timeToString(string &strTime, unsigned char h, unsigned char m, unsigned char s)
{
    char buf[32];
    rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
    rs_sprintf_s(buf, sizeof(buf), "%02d:%02d:%02d", h, m, s);
    strTime = buf;
    return true;
}

bool stringToTime(const string &strTime, unsigned char &h, unsigned char &m, unsigned char &s)
{
    int ret = 0;
    int nH, nM, nS;
    ret = sscanf(strTime.c_str(), "%02d:%02d:%02d", &nH, &nM, &nS);
    if (ret != 3)
        return false;
    h = nH;
    m = nM;
    s = nS;
    return true;
}

bool stringToTime(const string &strTime, char &h, char &m, char &s)
{
    int ret = 0;
    int nH, nM, nS;
    ret = sscanf(strTime.c_str(), "%02d:%02d:%02d", &nH, &nM, &nS);
    if (ret != 3)
        return false;
    h = nH;
    m = nM;
    s = nS;
    return true;
}

/*
 
          [1]: 
          [2]: 
 
 
 
*/
int checkStartDateAndEndDate(unsigned char u8StartDate[3], unsigned char u8EndDate[3])
{
    if (u8EndDate[0] < u8StartDate[0])
    {
        return -1;
    }
    else if (u8EndDate[0] == u8StartDate[0])
    {
        if (u8EndDate[1] < u8StartDate[1])
        {
            return -1;
        }
        else if (u8EndDate[1] == u8StartDate[1])
        {
            if (u8EndDate[2] < u8StartDate[2])
            {
                return -1;
            }
            else if (u8EndDate[2] == u8StartDate[2])
            {
                return 0;
            }
            else
            {
                return 1;
            }
        }
        else
        {
            return 1;
        }
    }
    else
    {
        return 1;
    }
}

/*
 
          [1]: 
          [2]:   
          [3]:  
 
 
 
*/
int checkStartWeekAndEndWeek(unsigned char u8StartWeek[4], unsigned char u8EndWeek[4])
{
    if (u8EndWeek[0] < u8StartWeek[0])
    {
        return -1;
    }
    else if (u8EndWeek[0] == u8StartWeek[0])
    {
        if (u8EndWeek[1] < u8StartWeek[1])
        {
            return -1;
        }
        else if (u8EndWeek[1] == u8StartWeek[1])
        {
            if (u8EndWeek[2] < u8StartWeek[2])
            {
                return -1;
            }
            else if (u8EndWeek[2] == u8StartWeek[2])
            {
                if (u8EndWeek[3] < u8StartWeek[3])
                {
                    return -1;
                }
                else if (u8EndWeek[3] == u8StartWeek[3])
                {
                    return 0;
                }
                else
                {
                    return 1;
                }
            }
            else
            {
                return 1;
            }
        }
        else
        {
            return 1;
        }
    }
    else
    {
        return 1;
    }
}

vector<PrewHddStateFlag> getPreviewHddState()
{
    HDD_STATE_E enState = HDDS_NONE;
    PrewHddStateFlag ret = PHSF_None;
    RS_U64 u64TotalSize = 0, u64FreeSpace = 0, u64FreeTime = 0, u64TotalTime = 0;

    const IpcSysJsonPara::StorageDevParam_t *pStorage = NULL;
    GetStructPtrM(pStorage, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);

    vector<PrewHddStateFlag> hddInfo(MAX_REC_HDD_NUM, PHSF_NoDisk);
    if (NULL != MainThread::Instance() && NULL != CHddManage::Instance())
    {
        for (int i = 0; i < MAX_REC_HDD_NUM; i++)
        {
            if (CHddManage::Instance()->GetFormatFlag() == RS_FALSE)
            {
                CHddManage::Instance()->GetHddStateInfo(i, &enState, &u64TotalSize, &u64TotalTime, &u64FreeSpace, &u64FreeTime);
            }
            else
            {
                enState = HDDS_UNFORMAT;
            }

            if (enState == HDDS_OK || (enState == HDDS_FULL && pStorage->OverWriteSwitch != 0))
            {
                hddInfo[i] = PHSF_OK;
            }
            else if (enState == HDDS_FULL)
            {
                hddInfo[i] = PHSF_FULL;
            }
            else if (enState == HDDS_BAD)
            {
                hddInfo[i] = PHSF_BAD;
            }
            else if (enState == HDDS_UNFORMAT)
            {
                hddInfo[i] = PHSF_UNFORMAT;
            }
            else if (enState == HDDS_RDONLY)
            {
                hddInfo[i] = PHSF_RDONLY;
            }
        }
    }
    return hddInfo;
}

namespace mini_http
{
    bool initChannelNode(vector<ApiObjectNode> &vcNode, int chStart, int chEnd)
    {
        if (chStart >= 0 && chEnd <= MAX_CHN_NUM)
        {
            string Transfer;
            char buf[32];
            for (int i = chStart; i != chEnd; ++i)
            {
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                if (i < MAX_CHN_NUM)
                {
                    rs_sprintf_s(buf, sizeof(buf), "CH%d", i + 1);
                    Transfer = buf;
                    ApiObjectNode ndChannel(Transfer);
                    vcNode.push_back(ndChannel);
                }
            }
            return true;
        }
        return false;
    }

    bool initRoiIdNode(vector<ApiObjectNode> &vcNode, int chStart, int chEnd)
    {
        if (chStart >= 0 && chEnd > chStart)
        {
            string Transfer;
            char buf[32];
            for (int i = chStart; i != chEnd; ++i)
            {
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                rs_sprintf_s(buf, sizeof(buf), "region_id_%d", i + 1);
                Transfer = buf;
                ApiObjectNode ndRoiId(Transfer);
                vcNode.push_back(ndRoiId);
            }
            return true;
        }
        return false;
    }

    bool initLocalNode(vector<ApiObjectNode> &vcNode, int chStart, int chEnd)
    {
        if (chStart >= 0 && chEnd > chStart)
        {
            string Transfer;
            char buf[32];
            for (int i = chStart; i != chEnd; ++i)
            {
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                rs_sprintf_s(buf, sizeof(buf), "Local<-%d", i + 1);
                Transfer = buf;
                ApiObjectNode ndLocalId(Transfer);
                vcNode.push_back(ndLocalId);
            }
            return true;
        }
        return false;
    }

    void initScheduleType(std::map<int, std::string> mapType, ApiFixedNode<string, 16> &ndType)
    {
        ndType.Clear();
        for (auto iter = mapType.begin(); iter != mapType.end(); iter++)
        {
            ndType.AddValue(iter->second, iter->first);
        }
    }
}

std::vector<RS_U32> GetConflictPort(const void *dataStruct, IpcSysJsonPara::JsonParamType_E pStructEnum, std::vector<RS_U32> *addedVector)
{
	std::vector<RS_U32> vu32Port;

	if ((pStructEnum != IpcSysJsonPara::TYPE_NETWORK_GRNERAL) && (pStructEnum != IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW) && (pStructEnum != IpcSysJsonPara::TYPE_NETWORK_HTTPS) &&
		(pStructEnum != IpcSysJsonPara::TYPE_NETWORK_FTP_NEW) && (pStructEnum != IpcSysJsonPara::TYPE_NETWORK_RTSP) && (pStructEnum != IpcSysJsonPara::TYPE_NETWORK_MULTICAST) &&
		(pStructEnum != IpcSysJsonPara::TYPE_NETWORK_ONVIF) && (pStructEnum != IpcSysJsonPara::TYPE_NETWORK_SNMP))
		return vu32Port;

	const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

	switch (pStructEnum)
	{
		case IpcSysJsonPara::TYPE_NETWORK_GRNERAL:
		{
			const IpcSysJsonPara::NetGeneralParam_t *p = NULL;
			GetStructPtrM(p, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
			if (dataStruct != NULL)
			{
				p = (IpcSysJsonPara::NetGeneralParam_t *)dataStruct;
			}
			
			
			vu32Port.push_back(p->WebPort);
	#ifdef _SUPPORT_HKPROTOCOL_
			vu32Port.push_back(p->MobilePort);
	#endif
			break;
		}
		case IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW:
		{
			const IpcSysJsonPara::NewEmailParam_t *p = NULL;
			GetStructPtrM(p, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
			if (dataStruct != NULL)
			{
				p = (IpcSysJsonPara::NewEmailParam_t *)dataStruct;
			}
			
	#ifdef _SUPPORT_EMAIL_
			vu32Port.push_back(p->Port);
	#endif
			break;
		}
		case IpcSysJsonPara::TYPE_NETWORK_HTTPS:
		{
			const IpcSysJsonPara::HttpsParam_t *p = NULL;
			GetStructPtrM(p, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
			if (dataStruct != NULL)
			{
				p = (IpcSysJsonPara::HttpsParam_t *)dataStruct;
			}
			
			if (pstFuncSwitch->HttpsEnable)
			{
				vu32Port.push_back(p->HttpsPort);
			}
			break;
		}
		case IpcSysJsonPara::TYPE_NETWORK_FTP_NEW:
		{
#ifdef _SUPPORT_FTP_
			const IpcSysJsonPara::NewFtpParam_t *p = NULL;
			GetStructPtrM(p, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
			if (dataStruct != NULL)
			{
				p = (IpcSysJsonPara::NewFtpParam_t *)dataStruct;
			}
			vu32Port.push_back(p->FtpPort);
#endif
			break;
		}
		case IpcSysJsonPara::TYPE_NETWORK_RTSP:
		{
			const IpcSysJsonPara::RtspParam_t *p = NULL;
			GetStructPtrM(p, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
			if (dataStruct != NULL)
			{
				p = (IpcSysJsonPara::RtspParam_t *)dataStruct;
			}
			vu32Port.push_back(p->RtspPort);
			break;
		}
		case IpcSysJsonPara::TYPE_NETWORK_MULTICAST:
		{
			const IpcSysJsonPara::MulticastParam_t *p = NULL;
			GetStructPtrM(p, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
			if (dataStruct != NULL)
			{
				p = (IpcSysJsonPara::MulticastParam_t *)dataStruct;
			}
			if (pstFuncSwitch->MulticastEnable)
			{
				vu32Port.push_back(p->MainMulticastPort);
			}
			break;
		}
		case IpcSysJsonPara::TYPE_NETWORK_ONVIF:
		{
#ifdef _SUPPORT_NETWORK_ONVIF_
			vu32Port.push_back(ONVIF_ALARM_PORT);
			vu32Port.push_back(8999);
#endif
			break;
		}
		case IpcSysJsonPara::TYPE_NETWORK_SNMP:
		{
#ifdef _SUPPORT_SNMPD_
			const IpcSysJsonPara::SnmpParam_t *p = NULL;
			GetStructPtrM(p, IpcSysJsonPara::SnmpParam_t, IpcSysJsonPara::TYPE_NETWORK_SNMP);
			if (dataStruct != NULL)
			{
				p = (IpcSysJsonPara::SnmpParam_t *)dataStruct;
			}
			vu32Port.push_back(p->SnmpPort);
			vu32Port.push_back(51159);
#endif
			break;
		}
		default:
			break;
	}
	addedVector->insert(addedVector->end(), vu32Port.begin(), vu32Port.end());

	return vu32Port;
}


bool CheckPortConflict(std::vector<RS_U32> vu32Port)
{
    if (vu32Port.size() > 1)
    {
        std::sort(vu32Port.begin(), vu32Port.end());
        std::vector<RS_U32>::iterator iter = vu32Port.begin();
        do
        {
            if ((iter + 1 != vu32Port.end()) && (*iter == *(iter + 1)))
            {
                return true;
            }
            iter++;
        } while (iter != vu32Port.end());
    }
    return false;
}

/*bflow use by setting Zone,bRoiRect use to judge Corridor Mode exchange*/
RS_VOID ExchangleRect(int channel, Rect_t srcRect, Rect_t &dstRect, RS_BOOL bRoiRect, RS_BOOL bflow)
{
    
    if ((srcRect.Width == 0) || (srcRect.Width == 0))
    {
        dstRect = srcRect;
        return;
    }

    int ch = channel;
	Size_t tsize{704, 576};
    Size_t stCurSize;
    const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
    GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    rs_memcpy_s(&stCurSize, sizeof(Size_t), &tsize, sizeof(Size_t));

    if (pstCamera[ch].Mirror)
    {
        dstRect.X = tsize.w - srcRect.X - srcRect.Width;
    }
    else
    {
        dstRect.X = srcRect.X;
    }
    if (pstCamera[ch].Flip)
    {
        dstRect.Y = tsize.h - srcRect.Y - srcRect.Height;
    }
    else
    {
        dstRect.Y = srcRect.Y;
    }
    dstRect.Width = srcRect.Width;
    dstRect.Height = srcRect.Height;

    if (pstCamera[ch].Rotate == 1)
    {
        stCurSize.w = tsize.h;
        stCurSize.h = tsize.w;
        RS_S32 tmpX = dstRect.X;
        RS_S32 tmpY = dstRect.Y;
        RS_S32 tmpW = dstRect.Width;
        RS_S32 tmpH = dstRect.Height;

        if (bflow == RS_TRUE)
        {
            dstRect.X = tmpY;
            dstRect.Y = (tsize.w - tmpX - tmpW);
        }
        else
        {
            dstRect.X = (tsize.h - tmpH - tmpY);
            dstRect.Y = tmpX;
        }
        dstRect.Width = tmpH;
        dstRect.Height = tmpW;
    }
    else if (pstCamera[ch].Rotate == 2)
    {
        dstRect.X = tsize.w - dstRect.X - dstRect.Width;
        dstRect.Y = tsize.h - dstRect.Y - dstRect.Height;
    }
    else if (pstCamera[ch].Rotate == 3)
    {
        stCurSize.w = tsize.h;
        stCurSize.h = tsize.w;
        RS_S32 tmpX = dstRect.X;
        RS_S32 tmpY = dstRect.Y;
        RS_S32 tmpW = dstRect.Width;
        RS_S32 tmpH = dstRect.Height;

        if (bflow == RS_TRUE)
        {
            dstRect.X = (tsize.h - tmpH - tmpY);
            dstRect.Y = tmpX;
        }
        else
        {
            dstRect.X = tmpY;
            dstRect.Y = (tsize.w - tmpX - tmpW);
        }

        dstRect.Width = tmpH;
        dstRect.Height = tmpW;
    }

    if (pstCamera[ch].Rotate == 1 || pstCamera[ch].Rotate == 3)
    {
        if (!(pstCamera[ch].Flip == 0 && pstCamera[ch].Mirror == 0) && !(pstCamera[ch].Flip == 1 && pstCamera[ch].Mirror == 1) && bflow == RS_FALSE && bRoiRect == RS_FALSE)
        {
            dstRect.X = tsize.h - dstRect.X - srcRect.Height;
            dstRect.Y = tsize.w - dstRect.Y - srcRect.Width;
        }
    }

    dstRect.X = dstRect.X * tsize.w / stCurSize.w;
    dstRect.Y = dstRect.Y * tsize.h / stCurSize.h;
    dstRect.Width = dstRect.Width * tsize.w / stCurSize.w;
    dstRect.Height = dstRect.Height * tsize.h / stCurSize.h;
}
