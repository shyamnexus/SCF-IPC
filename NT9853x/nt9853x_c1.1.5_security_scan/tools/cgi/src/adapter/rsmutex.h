#ifndef RSMUTEX_H
#define RSMUTEX_H

#include <pthread.h>

/*!
 *  \class RSMutex
 
 *
 */
class RSMutex
{
public:
     
    RSMutex()
    {
        pthread_mutex_init(&mLocker, NULL);
    }

     
    ~RSMutex()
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


/**
 * \class RSMutexLocker
 
 */
class RSMutexLocker
{
public:
    RSMutexLocker(RSMutex *pMutex)
        : m_pMutex(pMutex)
    {
        m_pMutex->lock();
    }

    ~RSMutexLocker()
    {
        m_pMutex->unlock();
    }

private:
    RSMutex *m_pMutex;
};

#endif // RSMUTEX_H
