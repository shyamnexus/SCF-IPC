#include "sgwaitcondition.h"

RSWaitCondition::RSWaitCondition()
    : RSMutex()
{
    pthread_condattr_t attr;
    pthread_condattr_init(&attr);
    pthread_condattr_setclock(&attr, CLOCK_MONOTONIC);
    pthread_cond_init(&mCond, &attr);
}

RSWaitCondition::~RSWaitCondition()
{
    pthread_cond_destroy(&mCond);
}

bool RSWaitCondition::wait(int msecs)
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    long long nsecs = ts.tv_nsec + msecs * 1000000LL;
    ts.tv_sec += (nsecs / 1000000000LL);
    ts.tv_nsec = nsecs % 1000000000LL;

    return pthread_cond_timedwait(&mCond, &mLocker, &ts) == 0;
}
