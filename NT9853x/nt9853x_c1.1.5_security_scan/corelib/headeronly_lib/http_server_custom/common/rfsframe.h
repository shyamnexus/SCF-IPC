#ifndef RFSFRAME_H
#define RFSFRAME_H
#include <stddef.h>
#include <boost/container/vector.hpp>

class RfsFrameInterface
{
protected:

public:
    struct RecordTimeS {
        unsigned short year;
        unsigned char month;
        unsigned char day;
        unsigned char hour;
        unsigned char minute;
        unsigned char second;

		RecordTimeS(unsigned short year, unsigned char month, unsigned char day, unsigned char hour, unsigned char minute, unsigned char second)
		{
			this->year = year;
			this->month = month;
			this->day = day;
			this->hour = hour;
			this->minute = minute;
			this->second = second;
		}

		RecordTimeS()
		{
		}
    };

    struct SearchInfo {
        unsigned int chn;
        unsigned int recordType, streamType;
        RecordTimeS startTime, endTime;
		char picflag;
		int recordId;
		int diskEventId;
		unsigned int mdAttribute;
		SearchInfo() { memset(this, 0, sizeof(SearchInfo)); }
    };

    struct FrameS {
        char *pData;
        void *pFrameHead;
        FrameS():pData(NULL), pFrameHead(NULL) {}
    };

//    enum GetFrameStatE {
//        ip_stat,
//        iforward_stat,
//        iback_stat
//    };

	struct event_info
	{
		unsigned long long start_time;
		unsigned long long end_time;
		unsigned long long first_pts;
		char encode_type;
	};

	struct timeline_info
	{
		boost::container::vector<event_info> events;
		unsigned long long total_time;

		timeline_info() : total_time(0) {}
	};
	
    typedef void * RfsEvent;
    virtual ~RfsFrameInterface() {}
    static RfsFrameInterface *create();
    virtual int start(const SearchInfo &info) = 0;
    virtual int start(RfsEvent event, RecordTimeS &startTime = *(RecordTimeS *)NULL,
                      RecordTimeS &endTime = *(RecordTimeS *)NULL) = 0;
	virtual int start(int handle, const SearchInfo &info) = 0;
    virtual int continueSearch() = 0;		
    virtual int getFrame(FrameS &frame) = 0;
    virtual int seek(RecordTimeS &time) = 0;
    virtual void setStat(int interval) = 0;
    virtual void release() = 0;
	
	virtual int aveBitrate()=0;
	
	virtual bool readEventChang() = 0;
    static void printFrame(FrameS &frame);
    virtual bool get_timeline_info(timeline_info &timeline)=0;
    virtual void seek(unsigned long long time) = 0;
};

#endif // RFSFRAME_H
