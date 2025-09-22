#include <hl/singleton.h>
#include <hl/smart_buffer.h>
#include <hl/mutex.h>
#include <rs_buffer/rs_buffer.h>
#include <sys/prctl.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <iostream>
#include <list>
#include "mediamanage.h"
#include <math.h>
#include "timerpool.h"
#include "commondef.h"
#include "commonenum.h"
#include "commondebug.h"
#include "commonfunc.h"
#include "RSFrame.h"
#include "ioservice_pool.h"
#include "alarm.h"
#include "mainthread.h"
#include "systimemanage.h"

#define RSMFrame  'M'
#define M_FRAME_BUFFER_NUM  5

hl::mutex mLocker;
static std::list<rs_buffer::weak_buffer> mFrames;
bool enreader = false;
using namespace std;

AlarmInfo* AlarmInfo::m_pInstance = NULL;
extern std::map<unsigned int, const boost::shared_ptr<rs_buffer::sync_write> > g_syncWriterId;
extern std::map<unsigned int, const boost::shared_ptr<rs_buffer::asyn_read> > g_syncReaderId;


AlarmInfo *AlarmInfo::Instance()
{
	if(!m_pInstance)
	{
		m_pInstance = new AlarmInfo;
	}
	return m_pInstance;
}

AlarmInfo::AlarmInfo()
{
	u32FrameNo = 0;

	std::queue<std::shared_ptr<MFrameBuffer>> qMframe;
	m_qMFrameMap[MENC_TYPE_BIGSTREAM] = qMframe;
	m_qMFrameMap[MENC_TYPE_SMALLSTREAM] = qMframe;
    if (MediaManage::HasChnSupportMobileStream())
    {
        m_qMFrameMap[MENC_TYPE_MOBILESTREAM] = qMframe;
    }
}

void AlarmInfo::Alarm_Write(ALARM_INFO *pvDate, int len)
{
	ALARM_INFO *pstAlarmInfo = pvDate;
	RS_S8 buf[128] = {0};
	RS_S8 send[1024] = {0};
	RS_S8 date[32] = {0};
	
	//time_t tnow = pstAlarmInfo->timeStamp;
	//struct tm *tm = localtime(&tnow);

	DateTime_t dateTime = SysTimeManage::GetSysTime();

	struct tm utcTime, tmpTime;
	rs_memset_s(&utcTime, sizeof(utcTime), 0, sizeof(utcTime));
	rs_memset_s(&tmpTime, sizeof(tmpTime), 0, sizeof(tmpTime));

	tmpTime.tm_year = dateTime.year-1900;
	tmpTime.tm_mon = dateTime.month-1;
	tmpTime.tm_mday = dateTime.day;
	tmpTime.tm_hour = dateTime.hour;
	tmpTime.tm_min = dateTime.minute;
	tmpTime.tm_sec = dateTime.second;

	time_t tmpUtc = mktime(&tmpTime);
	gmtime_r(&tmpUtc, &utcTime);

	rs_sprintf_s(date, sizeof(date), "%04d-%02d-%02dT%02d:%02d:%02dZ", utcTime.tm_year + 1900, utcTime.tm_mon + 1, utcTime.tm_mday,utcTime.tm_hour, utcTime.tm_min, utcTime.tm_sec);
	
	std::string sendmessage;
    modCommon::AutoLock tauto(m_lock);
	sendmessage = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><tt:MetadataStream xmlns:tt=\"http://www.onvif.org/ver10/schema\" xmlns:wsnt=\"http://docs.oasis-open.org/wsn/b-2\" xmlns:tnss1=\"http://http://www.onvif.org/ver10/topics\">";
	sendmessage += "<tt:Event><wsnt:NotificationMessage><wsnt:Topic Dialect=\"http://www.onvif.org/ver10/tev/topicExpression/ConcreteSet\">";

	switch(pstAlarmInfo->alarmType)
	{
		case ALARMINFO_MOTION:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "MOTION");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "VideoSourceConfigurationToken");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "VideoSourceToken");
		}
		break;
		case ALARMINFO_IOINPUT:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "IOINPUTAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "IOINPUT");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_PIR:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "PIRAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "PIR");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_SOUNDDETECTION:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "SOUNDDETECTIONAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "SOUNDDETECTION");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_OD:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "ODAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "OD");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_PEALINE:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "PEALINEAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "PEALINE");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_OSC:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "OSCAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "OSC");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_CC:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "CCAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "CC");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_FD:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "FDAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "FD");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_PD:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "PDAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "PD");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_PEAAREA:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "PEAAREAAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "PEAAREA");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_CD:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "CDAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "CD");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_QD:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "QDAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "QD");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_LPD:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "LPDAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "LPD");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_RSD:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "RSDAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "RSD");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_FDATTRIBUTE:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "FDATTRIBUTEAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "FDATTRIBUTE");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_FR:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "FRAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "FR");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_LPR:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "LPRAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "LPR");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_INTMANAGER:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "INTMANAGERAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "INTMANAGER");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_NET:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "NETAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "NET");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_HDDSTATUS:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "HDDSTATUSAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "HDDSTATUS");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_SOURCEMOTION:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "MOTIONALarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "Source");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "VideoSourceToken");
		}
		break;
		case ALARMINFO_INTRUSION:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "INTRUSIONAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "Intrusion");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_REGIONENTRANCE:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "REGIONENTRANCEAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "RegionEntrance");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		case ALARMINFO_REGIONEXITING:
		{
			rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
			rs_sprintf_s(buf, sizeof(buf), "%s", "REGIONEXITINGAlarm");
			rs_sprintf_s(pstAlarmInfo->sourceName, sizeof(pstAlarmInfo->sourceName), "%s", "RegionExiting");
			rs_sprintf_s(pstAlarmInfo->sourceValue, sizeof(pstAlarmInfo->sourceValue), "%s", "alarm");
		}
		break;
		default:
			break;
		}

	rs_memset_s(send, sizeof(send), 0, sizeof(send));
	rs_sprintf_s(send, sizeof(send), "tns1:%s</wsnt:Topic>", buf);
	sendmessage += send;
	
	rs_memset_s(send, sizeof(send), 0, sizeof(send));
	rs_sprintf_s(send, sizeof(send), "<wsnt:Message><tt:Message UtcTime=\"%s\" PropertyOperation=\"Changed\">", date);
	sendmessage += send;
	if(pstAlarmInfo->alarmType == ALARMINFO_MOTION)
	{
		rs_memset_s(send, sizeof(send), 0, sizeof(send));
		rs_sprintf_s(send, sizeof(send), "<tt:Source><tt:SimpleItem Name=\"%s\" Value=\"%s\"/>", pstAlarmInfo->sourceName, pstAlarmInfo->sourceValue);
		sendmessage += send;

		sendmessage +="<tt:SimpleItem Name=\"VideoAnalyticsConfigurationToken\" Value=\"VideoAnalyticsToken\"/><tt:SimpleItem Name=\"Rule\" Value=\"MyMotionDetectorRule\"/></tt:Source>";
		
		rs_memset_s(send, sizeof(send), 0, sizeof(send));
		rs_sprintf_s(send, sizeof(send), "<tt:Data><tt:SimpleItem Name=\"IsMotion\" Value=\"%s\"/></tt:Data></tt:Message></wsnt:Message></wsnt:NotificationMessage></tt:Event></tt:MetadataStream>",pstAlarmInfo->dataValue);
		sendmessage += send;
	}
	else
	{
		rs_memset_s(send, sizeof(send), 0, sizeof(send));
		rs_sprintf_s(send, sizeof(send), "<tt:Source><tt:SimpleItem Name=\"%s\" Value=\"%s\"/></tt:Source>", pstAlarmInfo->sourceName, pstAlarmInfo->sourceValue);
		sendmessage += send;
		
		rs_memset_s(send, sizeof(send), 0, sizeof(send));
		rs_sprintf_s(send, sizeof(send), "<tt:Data><tt:SimpleItem Name=\"State\" Value=\"%s\"/></tt:Data></tt:Message></wsnt:Message></wsnt:NotificationMessage></tt:Event></tt:MetadataStream>",pstAlarmInfo->dataValue);
		sendmessage += send;
	}
	
	rs_memset_s(send, sizeof(send), 0, sizeof(send));
	rs_strcpy_s(send,sizeof(send), sendmessage.c_str());
	
	RSFrameHead stFrameHead;
    rs_memset_s(&stFrameHead, sizeof(RSFrameHead), 0, sizeof(RSFrameHead));
	stFrameHead.FrameNo = u32FrameNo++;
	stFrameHead.FrameTag = RSFrameTag;
    stFrameHead.FrameType = RSMFrame;
    stFrameHead.FrameSize = strlen(send);
	stFrameHead.Time = pstAlarmInfo->timeStamp;
		
	std::shared_ptr<MFrameBuffer> pMFrame = std::make_shared<MFrameBuffer>((unsigned char*)&stFrameHead, sizeof(RSFrameHead), (unsigned char*)send, stFrameHead.FrameSize);
	for(auto iter = m_qMFrameMap.begin();iter != m_qMFrameMap.end(); iter++)
	{
		if(iter->second.size() == M_FRAME_BUFFER_NUM)
		{
			iter->second.pop();
		}

		iter->second.push(pMFrame);
	}
	return;
}

void AlarmInfo::SendAlarmInfo(ALARMINFO_TYPE_E alarm, int alarmstate)
{
	ALARM_INFO stAlarmInfo{};	

	stAlarmInfo.alarmType = alarm;
	stAlarmInfo.alarmStatus = alarmstate;
	if(alarmstate)
	{
		rs_sprintf_s(stAlarmInfo.dataValue, sizeof(stAlarmInfo.dataValue), "%s", "true");
	}
	else
	{
		rs_sprintf_s(stAlarmInfo.dataValue, sizeof(stAlarmInfo.dataValue), "%s", "false");
	}
	stAlarmInfo.timeStamp = time(NULL);

	Alarm_Write(&stAlarmInfo, sizeof(ALARM_INFO));
	return;
}

bool AlarmInfo::GetAlarmMFrame(int enType, std::shared_ptr<MFrameBuffer> &mFrame)
{
	modCommon::AutoLock tauto(m_lock);

	auto iter = m_qMFrameMap.find(enType);
	if(iter != m_qMFrameMap.end())
	{
		if(iter->second.empty())
		{
			return false;
		}
		mFrame = iter->second.front();
		iter->second.pop();
	}
	return true;
}

