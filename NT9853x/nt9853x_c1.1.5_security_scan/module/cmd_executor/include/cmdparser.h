#ifndef CMDPARSER_H
#define CMDPARSER_H

#include <pthread.h>
#include <map>

#include "abstractlocalsocket.h"

class CmdParser
{
public:
    typedef AbstractLocalSocket::SVector SVector;
    typedef AbstractLocalSocket::MsgHeader MsgHeader;

    CmdParser();
    ~CmdParser();

    CmdParser::SVector exec(int mainType, int subType, const void *buf, int size);
    bool parse(const AbstractLocalSocket::SVector &msg);
    void setSocket(AbstractLocalSocket *s);

private:
    struct ExecInfo {
        ExecInfo() : Sequence(0), bError(false)
        {
            pthread_mutex_init(&_locker, NULL);
            pthread_cond_init(&_recieved, NULL);
        }

        ~ExecInfo()
        {
            pthread_mutex_destroy(&_locker);
            pthread_cond_destroy(&_recieved);
        }

        void lock() { pthread_mutex_lock(&_locker); }
        void unlock() { pthread_mutex_unlock(&_locker); }
        void wait() { pthread_cond_wait(&_recieved, &_locker); }
        void notify() { pthread_cond_signal(&_recieved); }

        CmdParser::SVector ReplyMsg;
        pthread_mutex_t _locker;
        pthread_cond_t _recieved;
        uint Sequence;
        bool bError;
    };

    void processRequest(const SVector &msg);
    void quitAllExec();

    std::map<uint, ExecInfo *> mExecInfos;
    pthread_mutex_t mMapLocker;
    AbstractLocalSocket *m_pSocket;
};

#endif // CMDPARSER_H
