/********************************************************
  File name: ddns.h
  Author:wz gx
  Date: 2014/12/05
  Description: DDNS
********************************************************/
#ifndef _RS_DYNDNS_H_
#define _RS_DYNDNS_H_
#include <pthread.h>
#include "commonfunc.h"
//#include "json_param_manage.h"
#include "json_param.h"
class MainThread;
class Ddns
{
public:
	static Ddns* Instance();
	Ddns();
	~Ddns();
	 
	RS_VOID InitDdns();
	 
	RS_VOID DdnsUpdate(ThreadRetValuePtr pFunc,  RS_VOID* para);
    IpcSysJsonPara::DdnsParam_t*        m_DdnsInfo;
    RS_BOOL             m_DdnsTestFlag;
#ifdef _SUPPORT_URMETHTTP_
    RS_VOID GetURMETDDNSID();
#endif
private:
	static Ddns *m_pInstance;
	friend RS_VOID* DdnsThread(RS_VOID* para);
	 
	RS_VOID DdnsThreadBody();
	 
	RS_VOID DdnsUpdate(const IpcSysJsonPara::DdnsParam_t* pDdnsParam);
	MainThread*         m_pMainThread;
	pthread_mutex_t     m_ddnsLock;
	pthread_cond_t      m_ddnsCond;
	RS_BOOL             bUpdate;
	RS_S32              m_retVal;
	
	ThreadRetValuePtr   m_pCallBack;         
	RS_VOID*            m_pCallBackParam;     
#ifdef _SUPPORT_URMETHTTP_
	RS_S8 sUrmet2_ser_IP[36];
	RS_S8 sUrmet2_old_s8LcIP[36];
	RS_U16 sUrmet2_old_MediaPort;
	RS_U16 sUrmet2_old_HttpPort;
#endif
};

#endif

