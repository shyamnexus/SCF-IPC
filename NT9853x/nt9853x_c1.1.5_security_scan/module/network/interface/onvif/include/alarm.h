#ifndef __ALARM_H__
#define __ALARM_H__
#include "commonthread.h"
#include <queue>
#include <map>
#include "rs_securec.h"

typedef enum ALARMINFO_TYPE_E
{
	ALARMINFO_MOTION,
	ALARMINFO_IOINPUT,
	ALARMINFO_PIR,
	ALARMINFO_SOUNDDETECTION,
	ALARMINFO_OD,
	ALARMINFO_PEALINE,
	ALARMINFO_OSC,
	ALARMINFO_CC,
	ALARMINFO_FD,
	ALARMINFO_PD,
	ALARMINFO_PEAAREA,
	ALARMINFO_CD,
	ALARMINFO_QD,
	ALARMINFO_LPD,
	ALARMINFO_RSD,
	ALARMINFO_FDATTRIBUTE,
	ALARMINFO_FR,
	ALARMINFO_LPR,
	ALARMINFO_INTMANAGER,
	ALARMINFO_NET,
	ALARMINFO_HDDSTATUS,
	ALARMINFO_SOURCEMOTION,
	ALARMINFO_INTRUSION,
	ALARMINFO_REGIONENTRANCE,
	ALARMINFO_REGIONEXITING,
	ALARMINFO_IOOUPUT,
	ALARMINFO_MAX

}ALARMINFO_TYPE_E;

typedef struct ALARM_INFO
{

	ALARMINFO_TYPE_E alarmType;
	int alarmStatus;
	//ONVIF_TIME_INFO_TYPE timeInfo;	


	long  timeStamp;
	char sourceValue[32];
	char sourceName[32];
	char dataValue[32];
	long loitering_time;
}ALARM_INFO;

class MFrameBuffer
{
public:
	MFrameBuffer(unsigned char* phead, unsigned int headSz, unsigned char* pdata, unsigned int dataSz)
	{
		_head = new unsigned char[headSz];
		rs_memcpy_s(_head, headSz, phead, headSz);
		_headSz = headSz;
		_data = new unsigned char[dataSz];
		rs_memcpy_s(_data, dataSz, pdata, dataSz);
		_dataSz = dataSz;
	}
	
	~MFrameBuffer()
	{
		if(NULL != _data) delete _data;
		if(NULL != _head) delete _head;
	}

	unsigned char* _head;
	unsigned int _headSz;
	unsigned char* _data;
	unsigned int _dataSz;
};

class AlarmInfo{
public:
	static AlarmInfo* Instance();
	void SendAlarmInfo(ALARMINFO_TYPE_E alarm, int alarmstate);
	bool GetAlarmMFrame(int enType, std::shared_ptr<MFrameBuffer> &mFrame);
private:
	AlarmInfo();
	~AlarmInfo();
	void Alarm_Write(ALARM_INFO *pvDate, int len);
    static AlarmInfo *m_pInstance;
	modCommon::Mutex m_lock;
	uint u32FrameNo;
	std::map<int, std::queue<std::shared_ptr<MFrameBuffer>>> m_qMFrameMap;
};

#endif

