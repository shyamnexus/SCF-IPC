#ifndef TIMERSERVER_H
#define TIMERSERVER_H

#include "sgglobal.h"
#include "taskqueue.h"
#include "rslock.h"

/**
 * @brief The TimerTriggerType enum
 
 */
enum TimerDriverType_e {
    TDT_Default,      /*!<      ，   TimerPool                  ,        
 
 
                       */
    TDT_NewDriver,    /*!<                     ，               ，   
 
 
                       */
    TDT_Custom        /*!<          ，                      ，    TaskQueue
 
                       */
};

/**
 * @brief The TimerTriggerType struct
 
 */
struct TimerDriverType {
	/**
 
 
	 */
    TimerDriverType(TimerDriverType_e t, int stackBytes = -1)
        : type(t), stackBytes(stackBytes)
    { }

    /**
 
 
	 */
    TimerDriverType(const std::string n, int stackBytes = -1)
        : name(n), type(TDT_NewDriver), stackBytes(stackBytes)
    { }

    bool operator==(TimerDriverType_e t) const
    { return t == type; }

    std::string name;
    TimerDriverType_e type;
    int stackBytes;
};


/**
 * @brief The TimerPool class
  *
 
 
 *
 
 
 * void timeoutCB(timer_id tid)
 * {
 *   ....
 * }
 *
 * TimerPool::startTimer(1000, timeoutCB);     
 * TimerPool::startTimer(1000, timeoutCB, 5);  
 * TimerPool::startTimer(1000, timeoutCB, TDT_NewDriver);  
 * TimerPool::startTimer(1000, timeoutCB, TDT_NewDriver, 5);  
 
 
 * TimerPool::startTimer(1000, timeoutCB, TimerDriverType("thread name"));
 
 * 
 *
 
 * TaskQueue *pMyDriver = new TaskQueue;
 * TimerPool::startTimer(1000, timeoutCB, pMyDriver);  
 *
 *
 
 * class MyTimerClass : public TaskQueue
 * {
 *      ...
 * };
 *
 * MyTimerClass *pMyTDriver = new MyTimerClass;
 * TimerPool::startTimer(1000, timeoutCB, pMyTDriver);  
 *
 *
  * void timeoutCB()
 * {
 *   ....
 * }
 *
 * TimerPool::startTimer(1000, std::bind(timeoutCB));
 * //////////////////////////////////////////////////////////////////////////
 
 * void timeoutCB(int a, float b, double c)
 * {
 *
 * }
 *
 * int v1 = 5;
 * float v2 = 7.9;
 * double v3 = 10.666;
 * TimerPool::startTimer(1000, std::bind(timeoutCB, v1, v2, v3));
 * //////////////////////////////////////////////////////////////////////////
 *
 
 * void timeoutCB(timer_id tid, int a, float b, double c)
 * {
 *      ...
 * }
 *
 * int v1 = 5;
 * float v2 = 7.9;
 * double v3 = 10.666;
 * TimerPool::startTimer(1000, std::bind(timeoutCB,std::placeholders::_1, v1, v2, v3));
 * /////////////////////////////////////////////////////////////////////////
 *
 
 * class MyClass
 * {
 *  public:
 *      MyClass();
 *
 *      void func1() {}
 *      void func2(timer_id tid) {}
 *      void func3(timer_id tid, int a, float b) {}
 *      void func4(int a, float b) {}
 *
 *  private:
 *      void func5(timer_id tid, int a) {}
 *  ......
 * };
 *
 * MyClass::MyClass()
 * {
 *      int v = 9;
 *      TimerPool::startTimer(1000, std::bind(&MyClass::func5, this,std::placeholders::_1, v));  
 * }
 *
 * MyClass *pMObj = new MyClass;
 * TimerPool::startTimer(1000, std::bind(&MyClass::func1, pMObj));  
 * TimerPool::startTimer(1000, std::bind(&MyClass::func2, pMObj,std::placeholders::_1));
 *
 * int a = 6;
 * float b = 10.5;
 * TimerPool::startTimer(1000, std::bind(&MyClass::func3, pMObj,std::placeholders::_1, a, b));  
 * TimerPool::startTimer(1000, std::bind(&MyClass::func4, pMObj, a, b));  
 * /////////////////////////////////////////////////////////////////////////
 *
 
 
 *
 
 
 
 *
 
 *
 *
  *
 *
  */

class TimerPoolList;
class TimerPool
{
    friend class TimerPoolList;
    friend class TaskQueue;
    friend class SoftTimer;

public:
    /**
     * @brief init
 
 
     */
    static void init();

    /**
      */
    static timer_id startTimer(int interval, const TimeoutNotify &notify,
                               int repeatCnt = -1,
                               const TimerDriverType &type = TDT_Default,
                               TaskQueue *pTQ = NULL);

    /**
      */
    static timer_id startTimer(int interval, const TimeoutNotify &notify,
                               const TimerDriverType &type, int repeatCnt = -1,
                               TaskQueue *pTQ = NULL)
    { return startTimer(interval, notify, repeatCnt, type, pTQ); }

    /**
      */
    static timer_id startTimer(int interval, const TimeoutNotify &notify,
                               TaskQueue *pTQ, int repeatCnt = -1)
    { return startTimer(interval, notify, repeatCnt, TDT_Custom, pTQ); }

    /**
      */
    static timer_id singleShot(int delayMsec, const TimeoutNotify &notify,
                               const TimerDriverType &type = TDT_Default,
                               TaskQueue *pTQ = NULL)
    { return startTimer(delayMsec, notify, 0, type, pTQ); }

    /**
      */
    static timer_id singleShot(int delayMsec, const TimeoutNotify &notify,
                               TaskQueue *pTQ)
    { return startTimer(delayMsec, notify, 0, TDT_Custom, pTQ); }

    /**
      */
    static bool setInterval(timer_id tid, int interval,
                            const TimeoutNotify &notify = TimeoutNotify());

    /**
      */
    static bool setNotify(timer_id tid, const TimeoutNotify &notify);

    /**
      */
    static bool resetTimer(timer_id tid, int interval = -1,
                           const TimeoutNotify &notify = TimeoutNotify());

    /**
      */
    static bool resetTimer(timer_id tid, const TimeoutNotify &notify)
    { return resetTimer(tid, -1, notify); }

    /**
 
 
 
     */
    static bool killTimer(timer_id tid);

    /**
      */
    static int remainingTime(timer_id tid);
	TimerPool(const TimerPool& t) = delete;
	TimerPool& operator=(const TimerPool& t) = delete;
	
private:
    TimerPool();
    ~TimerPool();

    static void *__run(void *pObj);
    void run();


    RsCondLock mMsgReady;
    TimerPoolList *m_pTimers;
    TaskQueue *m_pDefaultDriver;
    TaskQueue *m_pDispatcher;

    static TimerPool *m_pSelf;
};

#endif // TIMERSERVER_H
