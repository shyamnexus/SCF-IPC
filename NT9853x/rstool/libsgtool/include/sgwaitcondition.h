#ifndef SGWAITCONDITION_H
#define SGWAITCONDITION_H

#include <sgmutex.h>


class SGWaitCondition : public SGMutex
{
public:
    SGWaitCondition();
    ~SGWaitCondition();

    bool wait(int msecs);

    
    bool wait()
    {
        return pthread_cond_wait(&mCond, &mLocker) == 0;
    }

    
    bool wait(const timespec &absSpec)
    {
        return pthread_cond_timedwait(&mCond, &mLocker, &absSpec) == 0;
    }

   
    bool wakeOne()
    {
        return pthread_cond_signal(&mCond) == 0;
    }

   
    bool wakeAll()
    {
        return pthread_cond_broadcast(&mCond) == 0;
    }

private:
    pthread_cond_t mCond;
};

#endif // SGWAITCONDITION_H
