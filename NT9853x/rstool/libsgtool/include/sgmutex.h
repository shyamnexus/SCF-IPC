#ifndef SGMUTEX_H
#define SGMUTEX_H

#include <pthread.h>


class SGMutex
{
public:
    SGMutex()
    {
        pthread_mutex_init(&mLocker, NULL);
    }

    ~SGMutex()
    {
        pthread_mutex_destroy(&mLocker);
    }

    void lock()
    {
        pthread_mutex_lock(&mLocker);
    }

    void unlock()
    {
        pthread_mutex_unlock(&mLocker);
    }

    bool tryLock()
    {
        return pthread_mutex_trylock(&mLocker) == 0;
    }

protected:
    pthread_mutex_t mLocker;
};



class SGMutexLocker
{
public:
    SGMutexLocker(SGMutex *pMutex)
        : m_pMutex(pMutex)
    {
        m_pMutex->lock();
    }

    ~SGMutexLocker()
    {
        m_pMutex->unlock();
    }

private:
    SGMutex *m_pMutex;
};

#endif // SGMUTEX_H
