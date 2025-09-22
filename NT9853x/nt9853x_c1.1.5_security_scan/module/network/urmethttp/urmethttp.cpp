/********************************************************
  File name: urmethttp.cpp
  Author:ljq
  Date: 2017/02/15
  Description: URMET HTTP
********************************************************/
#include "mainthread.h"
//#include "comm_funcs.h"
#include "netlib.h"
#include <time.h>

#define URMET_HTTP_HOST " "
#define URMET_HTTP_SERV "80"

#define URMET_NOTIFICATION_REG_HTTP_FORMAT \
    "GET /index.html"                      \
    "HTTP/1.0\r\n"                         \
    "Host: " URMET_HTTP_HOST "\r\n\r\n"

#define HTTP_REQ_HDR_URMET_POST                           \
    "POST %s HTTP/1.1\r\n"                                \
    "Host: %s\r\n"                                        \
    "Content-Type: application/x-www-form-urlencoded\r\n" \
    "Content-Length: %d\r\n"                              \
    "Connection: Keep-Alive\r\n\r\n"                      \
    "user=%s&"                                            \
    "pass=%s&"                                            \
    "%s\r\n\r\n"

RS_VOID *UrmetHttpThread(RS_VOID *para)
{
    UrmetHttp *pUrmetHttp = (UrmetHttp *)para;
    pUrmetHttp->UrmetHttpThreadBody();
    return NULL;
}

UrmetHttp::UrmetHttp(MainThread *pMainthread)
{
    m_pMainThread = pMainthread;
    rs_memset_s(m_UrmetHttpAlarmTimetable, sizeof(m_UrmetHttpAlarmTimetable), 0, sizeof(m_UrmetHttpAlarmTimetable));
    pthread_mutex_init(&m_urmethttpLock, NULL);
    m_urmethttpList.clear();
    m_pCallBack = NULL;
    m_pCallBackParam = NULL;
}

UrmetHttp::~UrmetHttp()
{
    pthread_mutex_destroy(&m_urmethttpLock);
}

RS_VOID UrmetHttp::InitUrmetHttp()
{
    if (CreateDetachedThread(UrmetHttpThread, this) < 0)
    {
        DEBUG("create thread failed");
        exit(1);
    }
}

RS_U8 UrmetHttp::GetUrmetHttpInterval(RS_U8 interval)
{
    RS_U8 val = 0;
    switch (interval)
    {
    case 0:
        val = 10;
        break;
    case 1:
        val = 20;
        break;
    case 2:
        val = 30;
        break;
    case 3:
        val = 40;
        break;
    default:
        val = 30;
        break;
    }
    return val;
}

RS_U8 UrmetHttp::GetUrmetHttpAlarmPostTime(RS_U8 interval)
{
    RS_U8 val = 0;
    switch (interval)
    {
    case 0:
        val = 10;
        break;
    case 1:
        val = 20;
        break;
    case 2:
        val = 30;
        break;
    case 3:
        val = 40;
        break;
    default:
        val = 30;
        break;
    }
    return val;
}

UrmetAlarmType_E UrmetHttp::UrmetHttpTypeExchange(AlarmType_E alarmtype)
{
    UrmetAlarmType_E urmetalarmtype = UrmetALARM_MOTION;
    switch (alarmtype)
    {
    case ALARM_MOTION:
        urmetalarmtype = UrmetALARM_MOTION;
        break;
    case ALARM_IO:
        urmetalarmtype = UrmetALARM_IO;
        break;
    case ALARM_PEALINE:
        urmetalarmtype = UrmetALARM_LCD;
        break;
    case ALARM_AVD:
        break;
    case ALARM_OSC:
        urmetalarmtype = UrmetALARM_SOD;
        break;
    case ALARM_OD:
        urmetalarmtype = UrmetALARM_OD;
        break;
    case ALARM_PEAAREA:
        urmetalarmtype = UrmetALARM_PID;
        break;
    case ALARM_PD:
        urmetalarmtype = UrmetALARM_PD;
        break;
    case ALARM_FD:
        urmetalarmtype = UrmetALARM_FD;
        break;
    case ALARM_CC:
        urmetalarmtype = UrmetALARM_CC;
        break;
    case ALARM_INT_MANAGE:
        break;
    default:
        break;
    }
    return urmetalarmtype;
}

RS_U32 UrmetHttp::UrmetHttpUpdateParam(RS_U32 ValueLevel, UrmetAlarmType_E urmetalarmType)
{
    // pthread_mutex_lock(&m_urmethttpparmLock);
    // const IpcSysJsonPara::UrmetHttpParam_t* pUrmetHttpParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UrmetHttpParam_t>(IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    const IpcSysJsonPara::UrmetHttpParam_t *pUrmetHttpParam = NULL;
    GetStructPtrM(pUrmetHttpParam, IpcSysJsonPara::UrmetHttpParam_t, IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    char PostAlarmTime = pUrmetHttpParam->UrmetNotificationAlarmInfo[urmetalarmType].PostAlarmTime;
    char IntervalTime = pUrmetHttpParam->UrmetNotificationAlarmInfo[urmetalarmType].IntervalTime;
    // DEBUG("hello AM PostAlarmTime=%d,IntervalTime=%d\n",PostAlarmTime,IntervalTime);
    if (ValueLevel == 1)
    {
        if (PostAlarmTime == IntervalTime)
        {
            m_UrmetHttpAlarmTimetable[urmetalarmType].AlarmValue = 1;
        }
        else if (PostAlarmTime % IntervalTime == 0)
        {
            m_UrmetHttpAlarmTimetable[urmetalarmType].AlarmValue = PostAlarmTime / IntervalTime;
        }
        else
        {
            m_UrmetHttpAlarmTimetable[urmetalarmType].AlarmValue = PostAlarmTime / IntervalTime;
        }
    }
    else
    {
        time_t currentime;
        currentime = time(NULL);

        if (ValueLevel == 2)
        {
            m_UrmetHttpAlarmTimetable[urmetalarmType].AlarmValue -= 1;
            rs_memcpy_s(&m_UrmetHttpAlarmTimetable[urmetalarmType].CurrentTime, sizeof(time_t), &currentime, sizeof(time_t));
        }
        else if (ValueLevel == 3)
        {
            m_UrmetHttpAlarmTimetable[urmetalarmType].AlarmValue -= 1;
            rs_memcpy_s(&m_UrmetHttpAlarmTimetable[urmetalarmType].StartTime, sizeof(time_t), &currentime, sizeof(time_t));
            rs_memcpy_s(&m_UrmetHttpAlarmTimetable[urmetalarmType].CurrentTime, sizeof(time_t), &currentime, sizeof(time_t));
        }
        else if (ValueLevel == 4)
        {
            m_UrmetHttpAlarmTimetable[urmetalarmType].AlarmValue = 0;
        }
    }
    // pthread_mutex_unlock(&m_urmethttpparmLock);
    return 0;
}

RS_U32 UrmetHttp::UrmetHttpGetValue(UrmetAlarmType_E urmetalarmType)
{
    // const IpcSysJsonPara::UrmetHttpParam_t* pUrmetHttpParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UrmetHttpParam_t>(IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    const IpcSysJsonPara::UrmetHttpParam_t *pUrmetHttpParam = NULL;
    GetStructPtrM(pUrmetHttpParam, IpcSysJsonPara::UrmetHttpParam_t, IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    char IntervalTime = pUrmetHttpParam->UrmetNotificationAlarmInfo[urmetalarmType].IntervalTime;
    // DEBUG("hello Al  %d\n",IntervalTime);
    if (m_UrmetHttpAlarmTimetable[urmetalarmType].AlarmValue > 0)
        return 0;
    else
    {
        time_t currentime;
        RS_U32 second;
        currentime = time(NULL);
        second = difftime(currentime, m_UrmetHttpAlarmTimetable[urmetalarmType].CurrentTime);
        if (second >= IntervalTime || m_UrmetHttpAlarmTimetable[urmetalarmType].CurrentTime == 0)
        {
            return 1;
        }
        else
        {
            return 0;
        }
    }
}

RS_U32 UrmetHttp::UrmetHttpSetTable(UrmetAlarmType_E urmetalarmType)
{
    //  time_t currentime;
    //  currentime=time(NULL);
    m_UrmetHttpAlarmTimetable[urmetalarmType].AlarmValue = 2;
    //  rs_memcpy_s(&m_UrmetHttpAlarmTimetable[0].StartTime,&currentime,sizeof(time_t));
    //  rs_memcpy_s(&m_UrmetHttpAlarmTimetable[0].CurrentTime,&currentime,sizeof(time_t));
    return 0;
}

RS_U32 UrmetHttp::UrmetHttpUpdateTable()
{
    RS_U8 i = 0;
    time_t currentime;
    RS_U32 second;
    UrmetHttpContent_t urmethttp;
    // const IpcSysJsonPara::UrmetHttpParam_t* pUrmetHttpParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UrmetHttpParam_t>(IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    const IpcSysJsonPara::UrmetHttpParam_t *pUrmetHttpParam = NULL;
    GetStructPtrM(pUrmetHttpParam, IpcSysJsonPara::UrmetHttpParam_t, IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    // pthread_mutex_lock(&m_urmethttpparmLock);
    currentime = time(NULL);
    for (i = 0; i < 9; i++)
    {
        if (m_UrmetHttpAlarmTimetable[i].AlarmValue > 0)
        {
            char PostAlarmTime = pUrmetHttpParam->UrmetNotificationAlarmInfo[i].PostAlarmTime;
            char IntervalTime = pUrmetHttpParam->UrmetNotificationAlarmInfo[i].IntervalTime;
            second = difftime(currentime, m_UrmetHttpAlarmTimetable[i].StartTime);
            if (second >= IntervalTime && second <= PostAlarmTime)
            {
                second = difftime(currentime, m_UrmetHttpAlarmTimetable[i].CurrentTime);
                if (second >= IntervalTime && second <= PostAlarmTime)
                {
                    urmethttp.alarmType = (UrmetAlarmType_E)i;
                    SendUrmetHttp(urmethttp);
                    if (m_UrmetHttpAlarmTimetable[i].AlarmValue == 0)
                    {

                        ;
                    }
                }
            }
            if (second > PostAlarmTime)
            {
                m_UrmetHttpAlarmTimetable[i].AlarmValue = 0;
            }
        }
    }
    //	pthread_mutex_lock(&m_urmethttpparmLock);
    return 0;
}

RS_VOID UrmetHttp::UrmetHttpThreadBody()
{
    prctl(PR_SET_NAME, (unsigned long)"UrmetHttpBody", 0, 0, 0);
    const IpcSysJsonPara::UrmetHttpParam_t *pUrmetHttpParam = NULL;
    GetStructPtrM(pUrmetHttpParam, IpcSysJsonPara::UrmetHttpParam_t, IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    while (1)
    {
        sleep(1);
        if (pUrmetHttpParam->UrmetNotificationSwitch || 1)
        {
            RS_BOOL ret = SendUrmetHttp(pUrmetHttpParam);
            UrmetHttpUpdateTable();
            if (m_pCallBack)
            {
                if (ret == RS_FALSE)
                {
                    m_pCallBack(0, m_pCallBackParam);
                }
                else
                {
                    m_pCallBack(-1, m_pCallBackParam);
                }
            }
        }
    }
}

RS_VOID UrmetHttp::SendUrmetHttp(UrmetHttpContent_t &urmethttp, ThreadRetValuePtr pFunc, RS_VOID *param)
{
    pthread_mutex_lock(&m_urmethttpLock);
    if (m_urmethttpList.size() > EMAIL_MAX_CACHE)
    {
        m_urmethttpList.pop_front();
        DEBUG("drop one email!");
    }
    m_pCallBack = pFunc;
    m_pCallBackParam = param;
    m_urmethttpList.push_back(urmethttp);
    pthread_mutex_unlock(&m_urmethttpLock);
}

RS_U32 UrmetHttp::UrmetHttp_Notification_Test(const IpcSysJsonPara::UrmetHttpParam_t *pUrmetHttpParam, UrmetAlarmType_E urmetalarmType)
{
    return 0;
}

RS_BOOL UrmetHttp::SendUrmetHttp(const IpcSysJsonPara::UrmetHttpParam_t *pUrmetHttpParam)
{
    pthread_mutex_lock(&m_urmethttpLock);
    if (m_urmethttpList.size() == 0)
    {
        pthread_mutex_unlock(&m_urmethttpLock);
        return RS_FALSE;
    }
    UrmetHttpContent_t urmethttp = m_urmethttpList.front();
    //  urmethttp.alarmType=(AlarmType_E)1;
    char PostAlarmTime = pUrmetHttpParam->UrmetNotificationAlarmInfo[urmethttp.alarmType].PostAlarmTime;
    char IntervalTime = pUrmetHttpParam->UrmetNotificationAlarmInfo[urmethttp.alarmType].IntervalTime;
    char StartValue = PostAlarmTime / IntervalTime;

    if (StartValue == m_UrmetHttpAlarmTimetable[urmethttp.alarmType].AlarmValue)
    {
        UrmetHttpUpdateParam(3, urmethttp.alarmType);
    }
    else
    {
        UrmetHttpUpdateParam(2, urmethttp.alarmType);
    }

    RS_U32 ret = UrmetHttp_Notification_Test(pUrmetHttpParam, urmethttp.alarmType);
    m_urmethttpList.pop_front();
    pthread_mutex_unlock(&m_urmethttpLock);
    return (ret == 0 ? RS_TRUE : RS_FALSE);
}

RS_U32 UrmetHttp::UrmetHttpTest()
{
    return 0;
}

#if 0
RS_BOOL Email::SendEmail(const EmailParam_t* pEmailParam)
{
	const NetGeneralParam_t* pNetGeneral = m_pMainThread->m_pSysPara->GetStructPtr<NetGeneralParam_t>(TYPE_NETWORK_GRNERAL);
	SMTPC_INF_MailContent_s mc;
	SMTPC_CONF_Configure_s conf;

	pthread_mutex_lock(&m_emailLock);
	if(m_emailList.size() == 0)
	{
		pthread_mutex_unlock(&m_emailLock);
		return RS_FALSE;
	}
	EmailContent_t email = m_emailList.front();
	RS_S8 subject[64] = "Event in IP camera ";
	RS_S8 text[64] = " is triggered in the camera";
	RS_S8 motionText[64] = "Motion";
	RS_S8 IOText[64] = "Alarm";
	RS_S8 ODText[64] = "Lens Shade";
	RS_S8 PEALINEText[64] = "Line Crossing";
	RS_S8 OSCText[64] = "Stationary Object";
	RS_S8 PEAAREAText[64] = "Perimeter Intrusion";
	RS_S8 PDText[64] = "Pedestrian Detection";
	RS_S8 FDText[64] = "Face Detection";
	RS_S8 CCText[64] = "Cross Counting";
	rs_sprintf_s(subject, "%s %d.%d.%d.%d",subject,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(motionText, "%s %s %d.%d.%d.%d",motionText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(IOText, "%s %s %d.%d.%d.%d",IOText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(ODText, "%s %s %d.%d.%d.%d",ODText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(PEALINEText, "%s %s %d.%d.%d.%d",PEALINEText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(OSCText, "%s %s %d.%d.%d.%d",OSCText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(PEAAREAText, "%s %s %d.%d.%d.%d",PEAAREAText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(PDText, "%s %s %d.%d.%d.%d",PDText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(FDText, "%s %s %d.%d.%d.%d",FDText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(CCText, "%s %s %d.%d.%d.%d",CCText,text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	switch(email.alarmType)
	{
		case ALARM_MOTION:
			rs_memcpy_s(text, sizeof(text), motionText,sizeof(motionText));
			break;
		case ALARM_IO:
			rs_memcpy_s(text, sizeof(text),IOText,sizeof(IOText));
			break;
		case ALARM_OD:
			rs_memcpy_s(text, sizeof(text),ODText,sizeof(ODText));
			break;
		case ALARM_PEALINE: // 2015.12.04
			rs_memcpy_s(text, sizeof(text),PEALINEText,sizeof(PEALINEText)); // PEA-Line			
			break;
		case ALARM_OSC: // 2015.12.04
			rs_memcpy_s(text, sizeof(text),OSCText,sizeof(OSCText)); // OSC			
			break;
		case ALARM_PEAAREA: // 2015.12.04
			rs_memcpy_s(text, sizeof(text),PEAAREAText,sizeof(PEAAREAText)); // PEA-Area		
			break;			
		case ALARM_PD: // 2016.03.09
			rs_memcpy_s(text, sizeof(text),PDText,sizeof(PDText)); // PD		
			break;
		case ALARM_FD: // 2016.03.09
			rs_memcpy_s(text, sizeof(text),FDText,sizeof(FDText));// FD		
			break;
		case ALARM_CC: // 2016.03.09
			rs_memcpy_s(text, sizeof(text),CCText,sizeof(CCText)); // CC		
			break;			
		default:
			pthread_mutex_unlock(&m_emailLock);
			return RS_FALSE;
	}
	
	SnapPic_t* pSnapPic= NULL;
	SnapType_E snapType = SNAP_TYPE_NONE;
	mc.ContentType = CONTENT_FORMAT_TEXT;			
	if(email.bHavePic)
	{
		mc.ContentType = CONTENT_FORMAT_JPEG;			
		if(email.alarmType == ALARM_MOTION)
		{
			snapType = SNAP_EMAIL_MOTION;
		}
		else if(email.alarmType == ALARM_IO)
		{
			snapType = SNAP_EMAIL_IO;
		}
		else if(email.alarmType == ALARM_OD)
		{
			snapType = SNAP_EMAIL_OD;
		}
		else if(email.alarmType == ALARM_PEALINE) // 2015.11.26
		{
			snapType = SNAP_EMAIL_PEALINE;
		}
		else if(email.alarmType == ALARM_PEAAREA) // 2015.11.26
		{
			snapType = SNAP_EMAIL_PEAAREA;
		}		
		else if(email.alarmType == ALARM_OSC)
		{
			snapType = SNAP_EMAIL_OSC;
		}
		else if(email.alarmType == ALARM_PD) // 2016.03.09
		{
			snapType = SNAP_EMAIL_HD;
		}
		else if(email.alarmType == ALARM_FD) // 2016.03.09
		{
			snapType = SNAP_EMAIL_FD;
		}
		else if(email.alarmType == ALARM_CC) // 2016.03.09
		{
			snapType = SNAP_EMAIL_CC;
		}
		pSnapPic = m_pMainThread->m_pSnapManage->GetEmailSnap(snapType);
		if(pSnapPic)
		{
			mc.Attachment = pSnapPic->picName;
			mc.Attachment += 11; 
			DEBUG("Attachment:%s", mc.Attachment);
		}
		else
		{
			m_emailList.pop_front();
			pthread_mutex_unlock(&m_emailLock);
			DEBUG("there is no attachment, this email will be droped!");
			return RS_FALSE;
		}
	}

	mc.ContentType = CONTENT_FORMAT_TEXT;
	mc.From    = (RS_S8*)pEmailParam->From;
	mc.To      = (RS_S8*)pEmailParam->To[0];
	mc.Subject = subject;
	mc.Text    = text;

	conf.Server  = (RS_S8*)pEmailParam->SMTP;
	conf.Port    = pEmailParam->Port;
	if (!strcmp(conf.Server, "smtp.gmail.com"))
	{
		conf.Port = (conf.Port == 465) ? 587 : conf.Port;
	}
	conf.Port    = (conf.Port == 0) ? 25 : conf.Port;
	conf.SslType = pEmailParam->SSLSwitch ? SSL_TYPE_STARTTLS : SSL_TYPE_NOSSL;
	conf.User    = (RS_S8*)pEmailParam->From;
	conf.Passwd  = (RS_S8*)pEmailParam->Password;
	conf.RespTimeout = 20;
	conf.ConnTimeout = 20;
	
	m_emailList.pop_front();
	pthread_mutex_unlock(&m_emailLock);
	
	RS_U8 sendCount = 0;
	
AGAIN: 
	RS_U8 ret = 0;
	if(ret != 0 && sendCount++ < EMAIL_TRY_COUNT)
	{
		goto AGAIN;
	}
	
	if(email.bHavePic)
	{
		m_pMainThread->m_pSnapManage->DeletePicture(pSnapPic->picName, snapType);
	}

	if(ret == 0)
	{
		DEBUG("from:%s to:%s content:%s bHavePic:%d", mc.From, mc.To, mc.Text, email.bHavePic);
		return RS_TRUE;
	}
	
	DEBUG("send Email failed  ret=%d", ret);
	return RS_FALSE;
}
#endif

#if 0
RS_U32 Email::EmailTest()
{
	const EmailParam_t* pEmail = m_pMainThread->m_pSysPara->GetStructPtr<EmailParam_t>(TYPE_NETWORK_EMAIL);
	const NetGeneralParam_t* pNetGeneral = m_pMainThread->m_pSysPara->GetStructPtr<NetGeneralParam_t>(TYPE_NETWORK_GRNERAL);
	SMTPC_INF_MailContent_s mc;
	SMTPC_CONF_Configure_s conf;
	RS_S8 subject[64] = "Event in IP camera ";
	RS_S8 text[64] = "The Email Test for the ";
	rs_sprintf_s(subject, "%s %d.%d.%d.%d",subject,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	rs_sprintf_s(text, "%s %d.%d.%d.%d",text,pNetGeneral->IPAddr[0],pNetGeneral->IPAddr[1],pNetGeneral->IPAddr[2],pNetGeneral->IPAddr[3]);
	strcat_s(text,sizeof(text)," is successful!");

	mc.From    = (RS_S8*)pEmail->From;
	mc.To	   = (RS_S8*)pEmail->To[0];
	mc.Subject = subject;
	mc.Text    = text;
	mc.ContentType = CONTENT_FORMAT_TEXT;			

	conf.Server  = (RS_S8*)pEmail->SMTP;
	conf.Port	 = pEmail->Port;
	if (!strcmp(conf.Server, "smtp.gmail.com"))
	{
		conf.Port = (conf.Port == 465) ? 587 : conf.Port;
	}
	conf.Port	 = (conf.Port == 0) ? 25 : conf.Port;
	conf.SslType = pEmail->SSLSwitch ? SSL_TYPE_STARTTLS : SSL_TYPE_NOSSL;
	conf.User	 = (RS_S8*)pEmail->From;
	conf.Passwd  = (RS_S8*)pEmail->Password;
	conf.RespTimeout = 20;
	conf.ConnTimeout = 20;
	
	RS_U8 sendCount = 0;
AGAIN: 
	RS_U8 ret = 0;
	if(ret != 0 && sendCount++ < EMAIL_TRY_COUNT)
	{
		goto AGAIN;
	}

	if(ret == 0)
	{
		DEBUG("Email Test Ok!");
		return 0;
	}
	DEBUG("Email Test Failed  ret=%d", ret);
	return 1;
}

#endif
