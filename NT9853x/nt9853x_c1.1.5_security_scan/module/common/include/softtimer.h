#ifndef SOFTTIMER_H
#define SOFTTIMER_H

#include <boost/function.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/smart_ptr.hpp>
#include <hl/mutex.h>

#include "sgglobal.h"

/**
  *
 
 
 
 *
  *
 * SharedTimer stm = SoftTimer::newTimer();
 
 * TaskQueue *pTQ = new TaskQueue;
 * SharedTimer stm = SoftTimer::newTimer(pTQ);
 *
 * static void myCb(int a)
 * {
 *
 * }
 *
 * stm->set(50, true, boost::bind(myCb, 5));
 * stm->start();
 *
 
 *
 * class MyClass
 * {
 * public:
 *     MyClass()
 *     {
 *         mTimer = SoftTimer::newTimer();
 *         mTimer->start(50, boost::bind(&MyClass::myCb, this));
 *     }

 *     void myCb()
 *     {

 *     }

 *     SharedTimer mTimer;
 * };
 *
 
 *
 * class MyClass : public TaskQueue
 * {
 * public:
 *     MyClass()
 *     {
 *         mTimer = SoftTimer::newTimer(this);
 *         mTimer->start(50, boost::bind(&MyClass::myCb, this));
 *     }

 *     void myCb()
 *     {

 *     }

 *     SharedTimer mTimer;
 * };
 *
 
 
 *
 
 
 */
class TaskQueue;
class SoftTimer : public boost::enable_shared_from_this<SoftTimer>
{
public:
    /**
      */
    static boost::shared_ptr<SoftTimer> newTimer(TaskQueue *pTQ = NULL)
    { return boost::make_shared<SoftTimer>(pTQ); }

    /**
 
     * @param pTQ
     */
    SoftTimer(TaskQueue *pTQ = NULL);

    /**
 
     */
    virtual ~SoftTimer();

    /**
 
 
 
     */
    void start(int interval, const boost::function<void()> &cb);

    /**
 
     */
    void start()
    { start(-1, boost::function<void()>()); }

    /**
 
 
     */
    void start(int interval)
    { start(interval, boost::function<void()>()); }

    /**
 
 
     */
    void start(const boost::function<void()> &cb)
    { start(-1, cb); }

    /**
 
     */
    void stop();

    /**
      */
    void set(int interval, bool bSingleShot, const boost::function<void()> &cb);

    /**
 
 
     */
    void setInterval(int msecs);

    /**
 
 
     */
    void setSingleShot(bool yes);

    /**
 
 
     */
    void connect(const boost::function<void()> &cb);

    /**
 
     */
    void disconnect();

    /**
 
     * @return
     */
    bool isActive() const
    { return mId; }

    /**
 
     * @return
     */
    bool isSingleShot() const
    { return m_bSingleShot; }

private:
    void _start();
    void _stop();
    void _fire(timer_id tid, bool single, const boost::function<void()> &cb);

    static void _timeout(const boost::weak_ptr<SoftTimer> &wt, timer_id tid,
                         bool single, const boost::function<void()> &cb);

    boost::function<void()> mCb;
    hl::mutex mLocker;
    TaskQueue *m_pTQ;
    timer_id mId;
    int mInterval;
    bool m_bSingleShot;
};

typedef boost::shared_ptr<SoftTimer> SharedTimer;

#endif // SOFTTIMER_H
