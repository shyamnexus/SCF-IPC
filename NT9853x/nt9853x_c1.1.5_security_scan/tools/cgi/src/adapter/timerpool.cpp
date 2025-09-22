#include <sys/times.h>
#include <stdint.h>
#include <map>
#include <list>

#include "timerpool.h"


struct TimerInfo {
    int64_t Interval;
    int64_t TimeOut;
    std::string TQName;
    TimeoutNotify Notify;
    TaskQueue *pDriver;
    int RepeatCnt;
    int StackBytes;
    uint32_t Id;
    bool Async;
};

class TimerPoolList : public std::list<TimerInfo *>
{
public:
    TimerPoolList();
    ~TimerPoolList();

    timer_id registerTimer(int interval, const TimeoutNotify &notify,
                           int repeatCnt, const TimerDriverType &type,
                           TaskQueue *pTQ);
    bool setInterval(timer_id tid, int interval, const TimeoutNotify &notify);
    bool setNotify(timer_id tid, const TimeoutNotify &notify);
    bool resetTimer(timer_id tid, int interval, const TimeoutNotify &notify);
    bool unregisterTimer(timer_id tid);
    bool timerWait(int64_t &ns);
    int remainingTime(timer_id tid);

private:
    int64_t updateCurrentTime();
    void timerInsert(TimerInfo *);
    int activateTimers();

    std::map<uint32_t, TimerInfo *> mIdMap;
    int64_t mCurTime;
    uint32_t mTimerIdBase;
};


TimerPool *TimerPool::m_pSelf = NULL;

TimerPool::TimerPool()
{
    m_pSelf = this;

    m_pTimers = new TimerPoolList;
    m_pDefaultDriver = new TaskQueue(0, "DefaultDriver");
    m_pDispatcher = new TaskQueue(0, "Dispatcher");

    pthread_t id;
    pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, NORMAL_THREAD_STACK_SIZE);
	pthread_create(&id, &attr, TimerPool::__run, this);
	pthread_attr_destroy(&attr);
}

TimerPool::~TimerPool()
{
    m_pSelf = NULL;

    delete m_pTimers;
    delete m_pDefaultDriver;
    delete m_pDispatcher;
}

void TimerPool::init()
{
    if (m_pSelf)
        return;

    m_pSelf = new TimerPool;
}

timer_id TimerPool::startTimer(int interval, const TimeoutNotify &notify,
                               int repeatCnt, const TimerDriverType &type,
                               TaskQueue *pTQ)
{
    m_pSelf->mMsgReady.lock();

    TimerDriverType tqType(type);
    if (!pTQ) {
        if (tqType == TDT_Custom)
            tqType = TDT_Default;

        pTQ = tqType == TDT_NewDriver ? m_pSelf->m_pDispatcher
                                      : m_pSelf->m_pDefaultDriver;
    }

    timer_id tid = m_pSelf->m_pTimers->registerTimer(interval, notify, repeatCnt,
                                                     tqType, pTQ);

    m_pSelf->mMsgReady.sendsignal();
    m_pSelf->mMsgReady.unlock();

    return tid;
}

bool TimerPool::setInterval(timer_id tid, int interval, const TimeoutNotify &notify)
{
    if (interval < 0)
        return false;

    m_pSelf->mMsgReady.lock();
    bool ok = m_pSelf->m_pTimers->setInterval(tid, interval, notify);
    m_pSelf->mMsgReady.sendsignal();
    m_pSelf->mMsgReady.unlock();

    return ok;
}

bool TimerPool::setNotify(timer_id tid, const TimeoutNotify &notify)
{
    m_pSelf->mMsgReady.lock();
    bool ok = m_pSelf->m_pTimers->setNotify(tid, notify);
    m_pSelf->mMsgReady.sendsignal();
    m_pSelf->mMsgReady.unlock();

    return ok;
}

bool TimerPool::resetTimer(timer_id tid, int interval, const TimeoutNotify &notify)
{
    m_pSelf->mMsgReady.lock();
    bool ok = m_pSelf->m_pTimers->resetTimer(tid, interval, notify);
    m_pSelf->mMsgReady.sendsignal();
    m_pSelf->mMsgReady.unlock();

    return ok;
}

bool TimerPool::killTimer(timer_id tid)
{
    m_pSelf->mMsgReady.lock();
    bool ok = m_pSelf->m_pTimers->unregisterTimer(tid);
    m_pSelf->mMsgReady.sendsignal();
    m_pSelf->mMsgReady.unlock();

    return ok;
}

int TimerPool::remainingTime(timer_id tid)
{
    m_pSelf->mMsgReady.lock();
    int msecs = m_pSelf->m_pTimers->remainingTime(tid);
    m_pSelf->mMsgReady.sendsignal();
    m_pSelf->mMsgReady.unlock();

    return msecs;
}

void *TimerPool::__run(void *pObj)
{
    TimerPool *pThiz = static_cast<TimerPool *>(pObj);
    pThiz->run();
    return NULL;
}

void TimerPool::run()
{
    int64_t ns;
    while (1) {
        mMsgReady.lock();
        bool timeOut = m_pTimers->timerWait(ns);
        if (timeOut) {
            if (ns != 0) {
                timespec tspec;
                tspec.tv_sec = ns / 1000000000LL;
                tspec.tv_nsec = ns % 1000000000LL;
                mMsgReady.timeWait(tspec);
            }
        } else {
            mMsgReady.wait();
        }
        mMsgReady.unlock();
    }
}


TimerPoolList::TimerPoolList()
    : mTimerIdBase(0), mCurTime(-1)
{

}

TimerPoolList::~TimerPoolList()
{
    mIdMap.clear();

    for (auto iter = begin(); iter != end(); ++iter)
        delete *iter;
}

bool TimerPoolList::timerWait(int64_t &ns)
{
    int64_t curTime = updateCurrentTime();

    if (size() > 0)
        activateTimers();

    if (empty())
        return false;

    TimerInfo *t = front();
    if (curTime >= t->TimeOut)
        ns = 0;
    else
        ns = t->TimeOut;

    return true;
}

int TimerPoolList::remainingTime(timer_id tid)
{
    TimerInfo *t = INVALID_TIMER;
    auto iter =  mIdMap.find(uint32_t(tid));
    if (iter != mIdMap.end())
        t = iter->second;

    if (t == INVALID_TIMER)
        return -1;

    int64_t diff = t->TimeOut - updateCurrentTime();
    int msecs = diff / 1000000LL;
    if (msecs < 0)
        return 0;

    return msecs;
}

int64_t TimerPoolList::updateCurrentTime()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    mCurTime = ts.tv_sec * 1000000000LL + ts.tv_nsec;
    return mCurTime;
}

int TimerPoolList::activateTimers()
{
    int actCount = 0;

    auto iter = begin();
    while (iter != end()) {
        TimerInfo *t = *iter;
        if (mCurTime < t->TimeOut)
            break;

        t->pDriver->__addTask(t->Id, t->Notify, t->Async, t->TQName, t->StackBytes);

        actCount++;
        iter = erase(iter);

        t->TimeOut = t->TimeOut + t->Interval;

        if (t->RepeatCnt >= 0) {
            if (t->RepeatCnt > 0) {
                t->RepeatCnt--;
                timerInsert(t);
            } else {
                mIdMap.erase(t->Id);
                delete t;
            }
        } else {
            timerInsert(t);
        }
    }

    return actCount;
}

void TimerPoolList::timerInsert(TimerInfo *ti)
{
    auto iter = begin();
    for (; iter != end(); ++iter) {
        register const TimerInfo * const t = *iter;
        if (ti->TimeOut < t->TimeOut)
            break;
    }

    insert(iter, ti);
}

timer_id TimerPoolList::registerTimer(int interval, const TimeoutNotify &notify,
                                      int repeatCnt, const TimerDriverType &type,
                                      TaskQueue *pTQ)
{
    if (interval <= 0)
        interval = 1;

    TimerInfo *t = new TimerInfo;
    t->Interval = interval * 1000000LL;
    t->TimeOut = updateCurrentTime() + t->Interval;
    t->Notify = notify;
    t->pDriver = pTQ;
    t->RepeatCnt = repeatCnt;
    t->Async = type == TDT_NewDriver;
    t->TQName = type.name;
    t->StackBytes = type.stackBytes;
    timerInsert(t);

    while (1) {
        mTimerIdBase++;
        if (mTimerIdBase != 0 && mIdMap.find(mTimerIdBase) == mIdMap.end())
            break;
    }

    t->Id = mTimerIdBase;
    mIdMap[mTimerIdBase] = t;

    return timer_id(mTimerIdBase);
}

bool TimerPoolList::setInterval(timer_id tid, int interval, const TimeoutNotify &notify)
{
    if (interval <= 0)
        interval = 1;

    TimerInfo *t = INVALID_TIMER;
    auto iter = mIdMap.find(uint32_t(tid));
    if (iter != mIdMap.end())
        t = iter->second;

    if (!t)
        return false;

    remove(t);

    t->TimeOut = t->TimeOut - t->Interval;
    t->Interval = interval * 1000000LL;
    t->TimeOut = t->TimeOut + t->Interval;

    if (notify)
        t->Notify = notify;

    timerInsert(t);

    return true;
}

bool TimerPoolList::setNotify(timer_id tid, const TimeoutNotify &notify)
{
    TimerInfo *t = INVALID_TIMER;
    auto iter = mIdMap.find(uint32_t(tid));
    if (iter != mIdMap.end())
        t = iter->second;

    if (!t)
        return false;

    t->Notify = notify;

    return true;
}

bool TimerPoolList::resetTimer(timer_id tid, int interval, const TimeoutNotify &notify)
{
    TimerInfo *t = INVALID_TIMER;
    auto iter = mIdMap.find(uint32_t(tid));
    if (iter != mIdMap.end())
        t = iter->second;

    if (!t)
        return false;

    remove(t);

    if (interval > 0)
        t->Interval = interval * 1000000LL;

    if (notify)
        t->Notify = notify;

    t->TimeOut = updateCurrentTime() + t->Interval;

    timerInsert(t);

    return true;
}

bool TimerPoolList::unregisterTimer(timer_id tid)
{
    TimerInfo *t = INVALID_TIMER;
    auto iter = mIdMap.find(uint32_t(tid));
    if (iter != mIdMap.end())
        t = iter->second;

    if (!t)
        return false;

    remove(t);
    mIdMap.erase(uint32_t(tid));
    delete t;

    return true;
}
