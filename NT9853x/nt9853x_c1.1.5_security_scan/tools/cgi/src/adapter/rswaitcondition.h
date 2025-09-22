#ifndef RSWAITCONDITION_H
#define RSWAITCONDITION_H

#include "rsmutex.h"

/**
 * \class RSWaitCondition
 
 
 */
class RSWaitCondition : public RSMutex
{
public:
    RSWaitCondition();
    ~RSWaitCondition();

    /**
     * @brief wait
 
 
     */
    bool wait(int msecs);

    /**
     * @brief wait
 
     */
    bool wait()
    {
        return pthread_cond_wait(&mCond, &mLocker) == 0;
    }

    /**
     * @brief wait
 
 
     */
    bool wait(const timespec &absSpec)
    {
        return pthread_cond_timedwait(&mCond, &mLocker, &absSpec) == 0;
    }

    /**
 
 
     */
    bool wakeOne()
    {
        return pthread_cond_signal(&mCond) == 0;
    }

    /**
 
 
     */
    bool wakeAll()
    {
        return pthread_cond_broadcast(&mCond) == 0;
    }

private:
    pthread_cond_t mCond;
};

#endif // RSWAITCONDITION_H
