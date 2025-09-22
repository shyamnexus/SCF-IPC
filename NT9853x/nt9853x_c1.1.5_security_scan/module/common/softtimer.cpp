#include "softtimer.h"
#include "timerpool.h"
#include "commondebug.h"

SoftTimer::SoftTimer(TaskQueue *pTQ)
    : m_pTQ(pTQ), mId(INVALID_TIMER), mInterval(-1), m_bSingleShot(false)
{ }

SoftTimer::~SoftTimer()
{
    stop();
}

void SoftTimer::start(int interval, const boost::function<void()> &cb)
{
    hl::mutex::scoped_lock lock(mLocker);

    if (interval > 0)
        mInterval = interval;

    if (cb)
        mCb = cb;

    _start();
}

void SoftTimer::stop()
{
    hl::mutex::scoped_lock lock(mLocker);
    _stop();
}

void SoftTimer::set(int interval, bool bSingleShot, const boost::function<void ()> &cb)
{
    hl::mutex::scoped_lock lock(mLocker);

    bool bNeedStop = false;
    bool bNeedStart = false;

    if (interval > 0) {
        mInterval = interval;
        bNeedStart = true;
    }

    if (bSingleShot != m_bSingleShot) {
        m_bSingleShot = bSingleShot;
        bNeedStop = true;
    }

    if (cb) {
        mCb = cb;
        bNeedStart = true;
    }

    if (!mId)
        return;

    if (bNeedStop)
        _stop();

    if (bNeedStart)
        _start();
}

void SoftTimer::setInterval(int msecs)
{
    hl::mutex::scoped_lock lock(mLocker);
    if (msecs == mInterval)
        return;

    mInterval = msecs;

    if (!mId)
        return;

    _start();
}

void SoftTimer::setSingleShot(bool yes)
{
    hl::mutex::scoped_lock lock(mLocker);

    if (yes == m_bSingleShot)
        return;

    m_bSingleShot = yes;
    _stop();
}

void SoftTimer::connect(const boost::function<void ()> &cb)
{
    hl::mutex::scoped_lock lock(mLocker);
	if (cb)
    	mCb = cb;

    if (!mId)
        return;

    _start();
}

void SoftTimer::disconnect()
{
    hl::mutex::scoped_lock lock(mLocker);
    mCb.clear();
    _stop();
}

void SoftTimer::_stop()
{
    if (!mId)
        return;

    TimerPool::killTimer(mId);
    mId = INVALID_TIMER;
}

void SoftTimer::_timeout(const boost::weak_ptr<SoftTimer> &wt, timer_id tid,
                     bool single, const boost::function<void()> &cb)
{
    SharedTimer st = wt.lock();
    if (!st)
        return;

    st->_fire(tid, single, cb);
}

void SoftTimer::_start()
{
    if (mInterval <= 0 || !mCb) {
        _stop();
        return;
    }

    boost::weak_ptr<SoftTimer> wt(weak_from_this());
    if (wt.expired()) {
        DEBUG("[SoftTimer]: ERROR!!! - must use SoftTimer::newTimer() to create a timer!\n");
        return;
    }

    TimeoutNotify notify(std::bind(SoftTimer::_timeout, wt, std::placeholders::_1, m_bSingleShot, mCb));
    bool ok = false;
    if (mId)
        ok = TimerPool::resetTimer(mId, mInterval, notify);

    if (!ok) {
        if (m_bSingleShot)
            mId = TimerPool::singleShot(mInterval, notify, m_pTQ);
        else
            mId = TimerPool::startTimer(mInterval, notify, m_pTQ);
    }
}

void SoftTimer::_fire(timer_id tid, bool single, const boost::function<void()> &cb)
{
    if (single) {
        hl::mutex::scoped_lock lock(mLocker);
        if (tid == mId)
            _stop();
    }
	if(cb)
    	cb();
}
