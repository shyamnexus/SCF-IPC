#ifndef _EVENT_FUNC_SCHEDULE_H_
#define _EVENT_FUNC_SCHEDULE_H_

namespace event_func
{
	class EventFuncSchedule
	{
	public:
		static EventFuncSchedule* Instance() { static EventFuncSchedule s_obj; return &s_obj; }
		bool InitEventFuncSchedule();
		
	private:

		static void *CheckEventFuncScheduleThread(void *para);
	};
}

#endif
