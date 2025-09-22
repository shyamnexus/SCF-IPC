#ifndef RSLOCK_H
#define RSLOCK_H
#include <pthread.h>

class RsMuteLock {
protected:
    pthread_mutex_t mLock;

public:
    RsMuteLock() {
        pthread_mutex_init(&mLock, NULL);
    }

    ~RsMuteLock() {
        pthread_mutex_destroy(&mLock);
    }

    void lock() {
        pthread_mutex_lock(&mLock);
    }

    void unlock() {
        pthread_mutex_unlock(&mLock);
    }

    class RsObjLock {
        RsMuteLock &mMuteLock;
    public:
        RsObjLock(RsMuteLock &muteLock):mMuteLock(muteLock) {
            mMuteLock.lock();
        }

        ~RsObjLock() {
            mMuteLock.unlock();
        }
    };
};

class RsCondLock:public RsMuteLock {
private:
    pthread_cond_t mCond;

public:
    RsCondLock():RsMuteLock() {
        pthread_condattr_t cattr;
        pthread_condattr_init(&cattr);
        pthread_condattr_setclock(&cattr, CLOCK_MONOTONIC);
        pthread_cond_init(&mCond, &cattr);
    }

    ~RsCondLock() {
        pthread_cond_destroy(&mCond);
    }

    int wait() {
        return pthread_cond_wait(&mCond, &mLock);
    }

    int sendsignal() {
        return pthread_cond_signal(&mCond);
    }

    int broadcast() {
        return pthread_cond_broadcast(&mCond);
    }

    static struct timespec &getTimespec(long long nsecs, struct timespec &tv) {
        clock_gettime(CLOCK_MONOTONIC, &tv);
        nsecs = tv.tv_nsec + nsecs;
        tv.tv_nsec = nsecs % 1000000000;
        tv.tv_sec += (nsecs / 1000000000);
        return tv;
    }

    int timeWait(long long nsecs) {
        struct timespec tv;
        return pthread_cond_timedwait(&mCond, &mLock, &getTimespec(nsecs, tv));
    }

    int timeWait(struct timespec &tv) {
        return pthread_cond_timedwait(&mCond, &mLock, &tv);
    }
};

#endif // RSLOCK_H
