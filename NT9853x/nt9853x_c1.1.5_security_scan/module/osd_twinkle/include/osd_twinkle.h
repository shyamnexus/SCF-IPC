#ifndef __OSD_TWINKLE__H__
#define __OSD_TWINKLE__H__
#include "mainthread.h"
#include "commonfunc.h"
#include "NewEventAlarm.h"

class Osd_Twinkle
{
public:
	static Osd_Twinkle* Instance(){ 
		static Osd_Twinkle s_Osd_Twinkle; return &s_Osd_Twinkle;
	};
	typedef std::map<std::string, std::string> BODY_MAP;

	Osd_Twinkle();
	~Osd_Twinkle();

	bool Start();
	std::string GetAlarmReadId()	{return _alarmSessionId;}
	unsigned int GetAlarmReadIndex()	{return _u32ReadIndex;}
	unsigned int GetAlarmReadPos() {return _u32ReadPos;}
	bool GetAlarmInfo(ALARM_INFO_S &tAlarmInfo);
	
	bool CreateAlarmReadId();
	bool ReleaseAlarmReadId();
	
	CMutLock osd_ApiUseFlag;
	
private:
	static void* OSD_Twinkle_Thread(void* pContext);

private:
	std::string	_alarmSessionId;  /* �����¼����ж���id */
	unsigned int _u32ReadIndex;//��ǰ��������
	unsigned int _u32ReadPos;//��ǰ���߶��¼�������
	std::bitset<SUBS_MAX_NUM> _subscribeType;//���� ������
	bool _fgexit;

};

#endif 
