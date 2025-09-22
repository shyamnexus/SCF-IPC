#ifndef ABSTRACTLOCALSOCKET_H
#define ABSTRACTLOCALSOCKET_H

#include <vector>
#include <list>
#include <string>
#include <functional>
#include <memory>
#include <pthread.h>
#include <sys/types.h>

class AbstractLocalSocket
{
public:
    typedef std::shared_ptr< std::vector<char> > SVector;

    struct MsgHeader {
        ushort MsgType;
        ushort MsgSubType;
        uint MsgSize;
        uint SSequence;
        uint RSequence;
        int Ret;
    };

    AbstractLocalSocket(const char *path, const std::function<void(const SVector &)> &cb);
    virtual ~AbstractLocalSocket();

    int sendMsg(int mainType, int subType, const void *pMsgBody, int msgSize, int ret = 0)
    { return sendMsg(mainType, subType, pMsgBody, msgSize, NULL, ret); }

    int sendMsg(MsgHeader *pRecvhead, const void *pMsgBody, int msgSize, int ret = 0)
    { return sendMsg(-1, -1, pMsgBody, msgSize, pRecvhead, ret); }

    int sendMsg(MsgHeader *pRecvhead, int ret)
    { return sendMsg(-1, -1, NULL, 0, pRecvhead, ret); }

    int sendMsg(int mainType, int subType, const void *pMsgBody, int msgSize,
                MsgHeader *pRecvHead, int ret);

    void setCloseNotifier(const std::function<void()> &closeCb)
    { mCloseCb = closeCb; }

    void setRetryOnError(bool yes)
    { m_bRetryOnError = yes; }

    bool connected() const
    { return mConnection >= 0; }

protected:
    void start();
    void stop();

    virtual int createConnection() = 0;

    const std::string &filePath() const
    { return mFilePath; }

    SVector makeSVector(int size)
    { return std::make_shared<std::vector<char> >(size); }

private:
    void _startRecieve();
    void _startProcess();
    void _startSendMessage();
    void _recieveMessage();
    void _closeConnection();
    int _readData(int fd, void *buf, int size);
    int _writeData(int fd, void const *buf, int size);
    bool _sendMessage(MsgHeader *header, void *body);
    uint newSequence();
    void _check();
    void _cb(const SVector &msg)
    { mCb(msg); }

    std::list<SVector> mRecvMsgs;
    std::list<SVector> mSendMsgs;
    pthread_mutex_t mRecvLocker;
    pthread_mutex_t mSendLocker;
    pthread_mutex_t mSeqLocker;
    pthread_cond_t mMsgRecieved;
    pthread_cond_t mNeedSendMsg;
    std::function<void(const SVector &)> mCb;
    std::function<void()> mCloseCb;
    std::string mFilePath;
    uint mSendSeq;
    int mConnection;
    int mCurMainType;
    int mCurSubType;
    int mCbBlockSecs;
    bool m_bRetryOnError;
    bool m_bRunning;
};

#endif // ABSTRACTLOCALSOCKET_H
