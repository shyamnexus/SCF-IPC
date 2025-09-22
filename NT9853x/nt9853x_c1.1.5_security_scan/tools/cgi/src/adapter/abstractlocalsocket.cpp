#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>

#include "abstractlocalsocket.h"
#include "timerpool.h"


AbstractLocalSocket::AbstractLocalSocket(const char *path,
                                         const std::function<void(const SVector &)> &cb)
    : mCb(cb), mFilePath(path), mSendSeq(0), mConnection(-1), mCurMainType(-1),
      mCurSubType(-1), mCbBlockSecs(0), m_bRetryOnError(true), m_bRunning(false)
{
    pthread_mutex_init(&mRecvLocker, NULL);
    pthread_mutex_init(&mSendLocker, NULL);
    pthread_mutex_init(&mSeqLocker, NULL);
    pthread_cond_init(&mMsgRecieved, NULL);
    pthread_cond_init(&mNeedSendMsg, NULL);
}

AbstractLocalSocket::~AbstractLocalSocket()
{
    stop();

    pthread_mutex_destroy(&mRecvLocker);
    pthread_mutex_destroy(&mSendLocker);
    pthread_mutex_destroy(&mSeqLocker);
    pthread_cond_destroy(&mMsgRecieved);
    pthread_cond_destroy(&mNeedSendMsg);
}

int AbstractLocalSocket::sendMsg(int mainType, int subType, const void *pMsgBody,
                                  int msgSize, MsgHeader *pRecvHead, int ret)
{
    if (!connected())
        return 0;

    if (!pRecvHead && (mainType < 0 || subType < 0))
        return 0;

    MsgHeader replyHead;
    if (pRecvHead) {
        replyHead = *pRecvHead;
        replyHead.RSequence = pRecvHead->SSequence;
    } else {
        memset(&replyHead, 0, sizeof(replyHead));
        replyHead.MsgType = mainType;
        replyHead.MsgSubType = subType;
        replyHead.SSequence = newSequence();
    }
    replyHead.MsgSize = msgSize;
    replyHead.Ret = ret;

    SVector msg(makeSVector(sizeof(MsgHeader) + msgSize));
    rs_memcpy_s(msg->data(), msg->size(), &replyHead, sizeof(replyHead));

    if (pMsgBody && msgSize)
        rs_memcpy_s(msg->data() + sizeof(replyHead), msg->size() - sizeof(replyHead),pMsgBody, msgSize);

    pthread_mutex_lock(&mSendLocker);

    if (mSendMsgs.empty())
        pthread_cond_signal(&mNeedSendMsg);

    mSendMsgs.push_back(msg);
    pthread_mutex_unlock(&mSendLocker);

    //printf("AbstractLocalSocket::sendMsg gohere ret:[%d]\n", replyHead.SSequence);
    return replyHead.SSequence;
}

void AbstractLocalSocket::start()
{
    if (m_bRunning)
        return;

    m_bRunning = true;

    TimerPool::singleShot(10, std::bind(&AbstractLocalSocket::_startRecieve, this), TDT_NewDriver);
    TimerPool::singleShot(10, std::bind(&AbstractLocalSocket::_startProcess, this), TDT_NewDriver);                         
    TimerPool::singleShot(10, std::bind(&AbstractLocalSocket::_startSendMessage, this), TDT_NewDriver);
    TimerPool::startTimer(5000, std::bind(&AbstractLocalSocket::_check, this));
}

void AbstractLocalSocket::stop()
{
    m_bRunning = false;
    _closeConnection();
}

void AbstractLocalSocket::_recieveMessage()
{
    MsgHeader header;

    while (m_bRunning) 
    {
        if (_readData(mConnection, &header, sizeof(MsgHeader)) != 0)
            break;

        SVector msg(makeSVector(sizeof(header) + header.MsgSize));
        rs_memcpy_s(msg->data(), msg->size(), &header, sizeof(header));
        if(_readData(mConnection, msg->data() + sizeof(MsgHeader), header.MsgSize) != 0)
            break;

        pthread_mutex_lock(&mRecvLocker);
        if (mRecvMsgs.empty())
            pthread_cond_signal(&mMsgRecieved);

        mRecvMsgs.push_back(msg);
        pthread_mutex_unlock(&mRecvLocker);
    }
}

void AbstractLocalSocket::_startProcess()
{
    while(m_bRunning) 
    {
        pthread_mutex_lock(&mRecvLocker);
        while (mRecvMsgs.empty()) {
            pthread_cond_wait(&mMsgRecieved, &mRecvLocker);
        }

        SVector msg(mRecvMsgs.front());
        mRecvMsgs.pop_front();
        pthread_mutex_unlock(&mRecvLocker);

        MsgHeader *pHd = (MsgHeader *)msg->data();
        mCurMainType = pHd->MsgType;
        mCurSubType = pHd->MsgSubType;

        mCbBlockSecs = 1;
        mCb(msg);
        mCbBlockSecs = 0;
    }
}

void AbstractLocalSocket::_startSendMessage()
{
    while(m_bRunning) 
    {
        pthread_mutex_lock(&mSendLocker);
        while (mSendMsgs.empty())
            pthread_cond_wait(&mNeedSendMsg, &mSendLocker);

        SVector msg(mSendMsgs.front());
        mSendMsgs.pop_front();
        pthread_mutex_unlock(&mSendLocker);

        MsgHeader *pHd = (MsgHeader *)msg->data();
        void *pData = msg->data() + sizeof(MsgHeader);
        _sendMessage(pHd, pData);
    }
}

bool AbstractLocalSocket::_sendMessage(MsgHeader *header, void *body)
{
    if (header == NULL || mConnection < 0)
        return false;

    if (_writeData(mConnection, (char *)header, sizeof(MsgHeader)) != 0)
        return false;

    if (header->MsgSize != 0) {
        if(_writeData(mConnection, (char *)body, header->MsgSize) != 0)
            return false;
    }
    //printf("AbstractLocalSocket::_sendMessage OK\n");
    return true;
}

uint AbstractLocalSocket::newSequence()
{
    pthread_mutex_lock(&mSeqLocker);
    ++mSendSeq;
    if (mSendSeq == 0)
        mSendSeq = 1;

    uint seq = mSendSeq;
    pthread_mutex_unlock(&mSeqLocker);

    return seq;
}

void AbstractLocalSocket::_check()
{
    if (mCbBlockSecs > 0)
        mCbBlockSecs += 5;

    if (mCbBlockSecs >= 10) {
        printf("[%s]: Message(%d,%d) blocking the callback about %d s !!!\n",
               mFilePath.c_str(), mCurMainType, mCurSubType, mCbBlockSecs);
    }
}

void AbstractLocalSocket::_closeConnection()
{
    if (mConnection < 0)
        return;

    close(mConnection);
    mConnection = -1;

    if (mCloseCb)
        mCloseCb();
}

void AbstractLocalSocket::_startRecieve()
{
    while (m_bRunning) {
        mConnection = createConnection();
        if (mConnection < 0) {
            if (m_bRetryOnError) {
                sleep(1);
                continue;
            }

            break;
        }

        _recieveMessage();
        _closeConnection();
    }
}

int AbstractLocalSocket::_readData(int fd, void *buf, int size)
{
    int leftSize = size;
    int readSize = 0;
    int ret = 0;

    while (leftSize > 0)  {
        ret = recv(fd, (char *)buf + readSize, leftSize, 0);
        if (ret <= 0) {
            if(errno == EINTR)
                continue;

            break;
        }

        leftSize -= ret;
        readSize += ret;
    }

    if (readSize != size)
        return -1;

    return 0;
}

int AbstractLocalSocket::_writeData(int fd, void const *buf, int size)
{
    int leftSize = size;
    int writeSize = 0;
    int ret = 0;

    //printf("AbstractLocalSocket::_writeData fd:[%d] size:[%d]\n", fd, size);
    while (leftSize > 0) 
    {
        ret = send(fd, (char const *)buf + writeSize, leftSize, 0);
        if (ret < 0) {
            if(errno == EINTR || errno == EAGAIN)
                continue;

            break;
        }

        leftSize -= ret;
        writeSize += ret;
    }
    //printf("AbstractLocalSocket::_writeData size:[%d] writeSize:[%d]\n", size, writeSize);
    if (writeSize != size)
        return -1;

    return 0;
}
