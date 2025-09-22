/********************************************************
  File name: urmethttp.h
  Author:ljq
  Date: 2017/02/15
  Description: URMET HTTP
********************************************************/
#ifndef _RS_URMETHTTP_H_
#define _RS_URMETHTTP_H_

#include <pthread.h>
#include <list>
#include "commonfunc.h"
#include "commondebug.h"
#include "commondef.h"
#include <time.h>

using namespace std;


typedef enum _urmet_alarm_type_e_
{
	UrmetALARM_MOTION   = 0,
	UrmetALARM_IO       = 1,
	UrmetALARM_LCD  = 2, // 2015.11.26
	UrmetALARM_SOD     =3,
	UrmetALARM_OD       = 4,
	UrmetALARM_PID  = 5, // 2015.11.26
	UrmetALARM_PD       = 6, // 2016.03.09
	UrmetALARM_FD       = 7, // 2016.03.09
	UrmetALARM_CC       = 8, // 2016.03.09
	UrmetALARM_MAX      = 9,
}UrmetAlarmType_E;

typedef struct _urmethttp_content_t_
{
	UrmetAlarmType_E alarmType;
}UrmetHttpContent_t;

typedef struct _urmethttp_alarmtime_t_
{
	time_t StartTime;
	time_t CurrentTime;
	RS_U8 AlarmValue;
}UrmetHttpAlarmTime_t;

class MainThread;
class UrmetHttp
{
public:
	 UrmetHttp(MainThread *pMainthread);
	~UrmetHttp();

	RS_VOID InitUrmetHttp();

	RS_VOID SendUrmetHttp(UrmetHttpContent_t &urmethttp,ThreadRetValuePtr pFunc = NULL, RS_VOID* param = NULL);

	RS_U32 UrmetHttpTest();
	RS_U32 UrmetHttpUpdateTable();
	RS_U32 UrmetHttpSetTable(UrmetAlarmType_E urmetalarmType);
	RS_U32  UrmetHttpGetValue(UrmetAlarmType_E urmetalarmType);
       RS_U32  UrmetHttpUpdateParam(RS_U32 ValueLevel,UrmetAlarmType_E urmetalarmtype);
       UrmetAlarmType_E UrmetHttpTypeExchange(AlarmType_E alarmtype); 
	
private:
	friend RS_VOID* UrmetHttpThread(RS_VOID* para);

	RS_VOID UrmetHttpThreadBody();

	RS_U8 GetUrmetHttpInterval(RS_U8 interval);
	RS_U8 GetUrmetHttpAlarmPostTime(RS_U8 interval);
	RS_U32 UrmetHttp_Notification_Test(const IpcSysJsonPara::UrmetHttpParam_t* pUrmetHttpParam,UrmetAlarmType_E urmetalarmType);
	RS_BOOL SendUrmetHttp(const IpcSysJsonPara::UrmetHttpParam_t* pUrmetHttpParam);
	MainThread*           m_pMainThread;
	pthread_mutex_t       m_urmethttpLock;
	pthread_mutex_t       m_urmethttpparmLock;

	list<UrmetHttpContent_t>  m_urmethttpList;
	ThreadRetValuePtr     m_pCallBack;         
	RS_VOID*              m_pCallBackParam;    

	UrmetHttpAlarmTime_t m_UrmetHttpAlarmTimetable[9];   
};

#endif
