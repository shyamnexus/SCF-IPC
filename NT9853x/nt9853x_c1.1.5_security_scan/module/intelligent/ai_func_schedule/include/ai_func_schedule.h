#ifndef _AI_FUNC_SCHEDULE_H_
#define _AI_FUNC_SCHEDULE_H_

class AIFuncSchedule
{
public:
	static AIFuncSchedule* Instance() { static AIFuncSchedule s_obj; return &s_obj; }
	bool InitAIFuncSchedule();
	
private:
	static void *CheckAIFuncScheduleThread(void *para);
};

#endif
