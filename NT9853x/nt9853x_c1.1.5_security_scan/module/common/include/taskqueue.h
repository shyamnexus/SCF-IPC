#ifndef TASKQUEUE_H
#define TASKQUEUE_H

#include <sys/types.h>
#include <stdlib.h>
#include <pthread.h>
#include <functional>
#include <list>

#include "commonfunc.h"

/**
 * @brief TimeoutNotify
 
 
 */
typedef std::function<void(timer_id)> TimeoutNotify;

/**
 * @brief TaskNotify
 
 */
typedef std::function<void(int)>      TaskNotify;

/**
  */
class TaskQueue
{
    friend class TimerPoolList;

public:
    /**
      */
    TaskQueue(int maxTaskCnt = 0, const std::string &name = std::string(),
              size_t stackBytes = NORMAL_THREAD_STACK_SIZE);
    virtual ~TaskQueue();

    /**
 
     * @param maxTaskCnt
     */
    void setMaxTaskCount(u_int maxTaskCnt)
    { mMaxTaskCount = maxTaskCnt; }

    /**
 
     * @return
     */
    int maxTaskCount() const
    { return mMaxTaskCount; }

    /**
 
     * @return
     */
    int taskCount();

    /**
 
 
     * @return
     */
    void suspend(bool bWait = true);

    /**
 
     * @return
     */
    void restore();

    /**
 
 
 
     */
    void asyncCall(const std::function<void()> &func)
    { addTask(new FunctionTask(func)); }

    /**
      */
    timer_id startTimer(int interval, const TimeoutNotify &notify,
                        int repeatCnt = -1);

    /**
      */
    timer_id singleShot(int delayMsecs, const TimeoutNotify &notify);

    /**
      */
    bool setTimerInterval(timer_id tid, int interval,
                          const TimeoutNotify &notify = TimeoutNotify());

    /**
      */
    bool setTimerNotify(timer_id tid, const TimeoutNotify &notify);

    /**
      */

    bool resetTimer(timer_id tid, int interval = -1,
                    const TimeoutNotify &notify = TimeoutNotify());

    /**
 
 
 
     */
    bool killTimer(timer_id tid);

    /**
      */
    int remainingTime(timer_id tid);

    /**
     * @brief threadName        Thread name get function, subclass can overwrite it
     *                          and give your own class name.
     * @return                  thread name
     */
    virtual const char *threadName() const;

protected:
    /**
 
 
     */
    struct Task {
        Task() : __b_inner_tsk(false) { }
        virtual ~Task() {}

        TaskNotify EndNotify;
        bool __b_inner_tsk;
    };

    void addTask(Task *pTask);
    std::list<Task *> takeTasks();
    void wait();

    virtual int processTask(Task *) { return true; }
    virtual void taskDroped(Task *) { }
	 
	virtual bool needDropRepeatTypeTask() { return false; }
	virtual bool isRepeatTypeTask(Task *, Task *) { return false; }

private:
    enum InnerTaskType {
        ITT_Timer,
        ITT_AsyncCall,
        ITT_SelfDestroy
    };

    enum TaskRunState_E {
        TSK_STT_RUNING,
        TSK_STT_SUSPEND,
        TSK_STT_INVALIDE
    };

    struct InnerTask : Task {
        InnerTask(int type) : type(type) { __b_inner_tsk = true; }
        int type;
    };

    struct FunctionTask : InnerTask {
        FunctionTask(const std::function<void()> &f)
            : InnerTask(ITT_AsyncCall), func(f) { }

        std::function<void()> func;
    };

    struct TimerTask : InnerTask {
        TimerTask(timer_id id, const TimeoutNotify &tn, bool async,
                  const std::string &name, int stack)
            : InnerTask(ITT_Timer), tqName(name), tid(id), notify(tn),
              stack(stack), async(async)
        {  }

        std::string tqName;
        timer_id tid;
        TimeoutNotify notify;
        int stack;
        bool async;
    };

    void __addTask(timer_id tid, const TimeoutNotify &notify, bool async,
                   const std::string &name = std::string(), int stack = -1)
    { addTask(new TimerTask(tid, notify, async, name, stack)); }

    void __destroyLater()
    { addTask(new InnerTask(ITT_SelfDestroy)); }

    void dispatchTasks();
    void processInternal(Task *t);
    static void *run(void *pObj);

    std::list<Task *> mTasks;
    pthread_mutex_t mTaskLocker;
    pthread_cond_t mTaskAdded;
    std::string mThreadName;
    u_int mMaxTaskCount;
    pthread_t mTId;
    bool m_bThreadOk;
    bool m_bRuning;
    bool m_bJoined;
    bool m_bSuspend;
    TaskRunState_E m_eRunState;
};


class SessionDeleter : public TaskQueue
{
public:
    static void init();
    static void destroy(TaskQueue *s);

private:
    struct DeleteTask : Task {
        TaskQueue *pSession;
    };

    int processTask(Task *t);
    const char *threadName() const { return "SessionDeleter"; }

    static SessionDeleter *m_pSelf;
};

#endif // TASKQUEUE_H
