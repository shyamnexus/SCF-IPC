#include "cmdparser.h"
#include "execcmdtype.h"

CmdParser::CmdParser()
    : m_pSocket(NULL)
{
    pthread_mutex_init(&mMapLocker, NULL);
}

CmdParser::~CmdParser()
{
    pthread_mutex_destroy(&mMapLocker);
}

CmdParser::SVector CmdParser::exec(int mainType, int subType, const void *buf, int size)
{
    printf("\033[31m chenshitao connected[%d] func: %s line: %d \033[30m\n",m_pSocket ? m_pSocket->connected() : -1,__func__,__LINE__);
    if (!m_pSocket || (m_pSocket && !m_pSocket->connected()))
        return CmdParser::SVector();

    printf("\033[31m chenshitao func: %s line: %d \033[30m\n",__func__,__LINE__);
    ExecInfo info;
    pthread_mutex_lock(&mMapLocker);
    uint seq = m_pSocket->sendMsg(mainType, subType, buf, size);
    mExecInfos[seq] = &info;
    pthread_mutex_unlock(&mMapLocker);

    if (seq == 0)
        return CmdParser::SVector();

    info.lock();
    while (!info.ReplyMsg && !info.bError)
        info.wait();

    info.unlock();

    return info.ReplyMsg;
}

bool CmdParser::parse(const SVector &msg)
{
    MsgHeader *pHd = (MsgHeader *)msg->data();
    if (pHd->RSequence) {
        pthread_mutex_lock(&mMapLocker);
        ExecInfo *pInfo = NULL;
        auto it = mExecInfos.find(pHd->RSequence);
        if (it != mExecInfos.end()) {
            pInfo = it->second;
            mExecInfos.erase(it);
        }
        pthread_mutex_unlock(&mMapLocker);

        if (!pInfo)
            return true;

        pInfo->lock();
        pInfo->ReplyMsg = msg;
        pInfo->notify();
        pInfo->unlock();

        return true;
    }

    return false;
}

void CmdParser::setSocket(AbstractLocalSocket *s)
{
    m_pSocket = s;
    //printf("CmdParser::setSocket s:[%d] m_pSocket:[%d] \n", s->connected(), m_pSocket->connected());
    m_pSocket->setCloseNotifier(std::bind(&CmdParser::quitAllExec, this));
}

void CmdParser::quitAllExec()
{
    pthread_mutex_lock(&mMapLocker);
    for (auto it = mExecInfos.begin(); it != mExecInfos.end(); ++it) {
        ExecInfo *ei = it->second;
        ei->lock();
        ei->bError = true;
        ei->notify();
        ei->unlock();
    }
    mExecInfos.clear();
    pthread_mutex_unlock(&mMapLocker);
}

