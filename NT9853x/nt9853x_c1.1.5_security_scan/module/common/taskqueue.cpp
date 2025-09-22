#include <sys/prctl.h>
#include <unistd.h>

#include "taskqueue.h"
#include "timerpool.h"
#include "commondebug.h"

TaskQueue::TaskQueue(int maxTaskCnt, const std::string &name, size_t stackBytes)
    : mThreadName(name), mMaxTaskCount(maxTaskCnt), mTId(0), m_bThreadOk(false),
      m_bRuning(true), m_bJoined(false), m_bSuspend(false),
      m_eRunState(TSK_STT_INVALIDE)
{
    pthread_mutex_init(&mTaskLocker, NULL);
    pthread_cond_init(&mTaskAdded, NULL);

    pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, stackBytes);
	pthread_create(&mTId, &attr, TaskQueue::run, this);
	pthread_attr_destroy(&attr);
}

TaskQueue::~TaskQueue()
{
    wait();

    std::list<Task *> tasks;
    pthread_mutex_lock(&mTaskLocker);
    tasks.swap(mTasks);
    pthread_mutex_unlock(&mTaskLocker);

    while (!tasks.empty()) {
        Task *t = tasks.front();
        tasks.pop_front();
        delete t;
    }

    pthread_mutex_destroy(&mTaskLocker);
    pthread_cond_destroy(&mTaskAdded);
}

void TaskQueue::suspend(bool bWait)
{
    pthread_mutex_lock(&mTaskLocker);
    m_bSuspend = true;
    pthread_mutex_unlock(&mTaskLocker);

    if (bWait) {
        while (1) {
            pthread_mutex_lock(&mTaskLocker);
            TaskRunState_E etmpState = m_eRunState;
            pthread_mutex_unlock(&mTaskLocker);
            if (TSK_STT_RUNING == etmpState)
                sleep(1);
            else
                break;
        }
    }
}

void TaskQueue::restore()
{
    pthread_mutex_lock(&mTaskLocker);
    m_bSuspend = false;
    pthread_cond_signal(&mTaskAdded);
    pthread_mutex_unlock(&mTaskLocker);
}

timer_id TaskQueue::startTimer(int interval, const TimeoutNotify &notify,
                               int repeatCnt)
{
    return TimerPool::startTimer(interval, notify, this, repeatCnt);
}

timer_id TaskQueue::singleShot(int delayMsecs, const TimeoutNotify &notify)
{
    return TimerPool::singleShot(delayMsecs, notify, this);
}

bool TaskQueue::setTimerInterval(timer_id tid, int interval, const TimeoutNotify &notify)
{
    return TimerPool::setInterval(tid, interval, notify);
}

bool TaskQueue::setTimerNotify(timer_id tid, const TimeoutNotify &notify)
{
    return TimerPool::setNotify(tid, notify);
}

bool TaskQueue::resetTimer(timer_id tid, int interval, const TimeoutNotify &notify)
{
    return TimerPool::resetTimer(tid, interval, notify);
}

bool TaskQueue::killTimer(timer_id tid)
{
    return TimerPool::killTimer(tid);
}

int TaskQueue::remainingTime(timer_id tid)
{
    return TimerPool::remainingTime(tid);
}

const char *TaskQueue::threadName() const
{
    return mThreadName.empty() ? "TaskQueue" : mThreadName.c_str();
}

void TaskQueue::addTask(Task *pTask)
{
    pthread_mutex_lock(&mTaskLocker);

    if (m_bJoined) {
        pthread_mutex_unlock(&mTaskLocker);
        taskDroped(pTask);
        delete pTask;
        return;
    }
    
    std::list<Task *> droped;
	if(needDropRepeatTypeTask())//�Ƿ���Ҫ�����ظ����͵�����
	{
		for(std::list<Task *>::iterator it = mTasks.begin(); it != mTasks.end();)
		{
			if(isRepeatTypeTask(*it, pTask))
			{
				droped.push_back(*it);
				it = mTasks.erase(it);
			}
			else
			{
				it++;
			}
		}
	}

	bool bIsEmpty = mTasks.empty();
    mTasks.push_back(pTask);
    if(mTasks.size() > 32)
    {
        DEBUG("===============<test_task>[%s].size:%d==============", mThreadName.c_str(), mTasks.size());
    }
    while (mMaxTaskCount > 0 && mTasks.size() > u_int(mMaxTaskCount))
    {
        droped.push_back(mTasks.front());
        mTasks.pop_front();
    }

    if (bIsEmpty && false == m_bSuspend)
        pthread_cond_signal(&mTaskAdded);

    pthread_mutex_unlock(&mTaskLocker);

    while (!droped.empty()) {
        Task *t = droped.front();
        droped.pop_front();
        taskDroped(t);
        delete t;
    }
}

std::list<TaskQueue::Task *> TaskQueue::takeTasks()
{
    std::list<Task *> tasks;
    pthread_mutex_lock(&mTaskLocker);
    tasks.swap(mTasks);
    pthread_mutex_unlock(&mTaskLocker);

    return tasks;
}

int TaskQueue::taskCount()
{
    int cnt = 0;

    pthread_mutex_lock(&mTaskLocker);
    cnt = m_bJoined ? 0 : mTasks.size();
    pthread_mutex_unlock(&mTaskLocker);

    return cnt;
}

void TaskQueue::wait()
{
    while (!m_bJoined && !m_bThreadOk)
        usleep(10000000);

    pthread_mutex_lock(&mTaskLocker);
    m_bRuning = false;
    m_bSuspend = false;
    pthread_cond_signal(&mTaskAdded);
    pthread_mutex_unlock(&mTaskLocker);

    if (!m_bJoined) {
        m_bJoined = true;
        pthread_join(mTId, NULL);
    }
}

void TaskQueue::dispatchTasks()
{
    while (1) {
        pthread_mutex_lock(&mTaskLocker);
        if (!m_bRuning) {
            pthread_mutex_unlock(&mTaskLocker);
            break;
        }

        if (mTasks.empty() || m_bSuspend) {
            m_eRunState = TSK_STT_SUSPEND;
            pthread_cond_wait(&mTaskAdded, &mTaskLocker);
            pthread_mutex_unlock(&mTaskLocker);
            continue;
        }

        m_eRunState = TSK_STT_RUNING;
        Task *pTask = mTasks.front();
        mTasks.pop_front();
        pthread_mutex_unlock(&mTaskLocker);

        if (pTask->__b_inner_tsk) {
            processInternal(pTask);
        } else {
            int rc = processTask(pTask);
            if (pTask->EndNotify)
                pTask->EndNotify(rc);
        }

        delete pTask;
    }
}

void TaskQueue::processInternal(Task *t)
{
    InnerTask *pIt = static_cast<InnerTask *>(t);
    if (pIt->type == ITT_Timer) {
        TimerTask *pTt = static_cast<TimerTask *>(pIt);
        if (pTt->async) {
            int stackBytes = pTt->stack > 0 ? pTt->stack : 4 * 1024 * 1024;
            TaskQueue *pTQ = new TaskQueue(0, pTt->tqName, stackBytes);
            if (pTQ->m_bJoined) {
                SessionDeleter::destroy(pTQ);
            } else {
                pTQ->__addTask(pTt->tid, pTt->notify, false);
                pTQ->__destroyLater();
            }
        } else {
            if (pTt->notify)
                pTt->notify(pTt->tid);
        }
    } else if (pIt->type == ITT_AsyncCall) {
        FunctionTask *pFt = static_cast<FunctionTask *>(pIt);
        if (pFt->func)
            pFt->func();
    } else if (pIt->type == ITT_SelfDestroy) {
        SessionDeleter::destroy(this);
    }
}

void *TaskQueue::run(void *pObj)
{
    TaskQueue *pThiz = static_cast<TaskQueue *>(pObj);
    pThiz->m_bThreadOk = true;
    usleep(1);

    std::string threadName(pThiz->threadName());
	prctl(PR_SET_NAME, threadName.c_str(), 0, 0, 0);
    pThiz->dispatchTasks();
    return NULL;
}


SessionDeleter *SessionDeleter::m_pSelf =  NULL;

void SessionDeleter::init()
{
    if (m_pSelf)
        return;

    m_pSelf = new SessionDeleter;
}

void SessionDeleter::destroy(TaskQueue *s)
{
    if (!s)
        return;

    if (!m_pSelf)
        init();

    DeleteTask *pTask = new DeleteTask;
    pTask->pSession = s;

    m_pSelf->addTask(pTask);
}

int SessionDeleter::processTask(TaskQueue::Task *t)
{
    DeleteTask *pTask = static_cast<DeleteTask *>(t);
    delete pTask->pSession;

    return true;
}

