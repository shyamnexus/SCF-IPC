#ifndef CMDEXECUTOR_H
#define CMDEXECUTOR_H

#include "taskqueue.h"
#include "cmdparser.h"
#include "abstractlocalsocket.h"

class CmdParser;
class CmdExecutor : public TaskQueue
{
public:
    typedef AbstractLocalSocket::SVector SVector;
    typedef AbstractLocalSocket::MsgHeader MsgHeader;

    CmdExecutor();
    ~CmdExecutor();

    SVector exec(int mainType, int subType, const void *buf = NULL, int size = 0)
    { 
    	return m_pParser->exec(mainType, subType, buf, size); 
	}

    int sendMsg(int mainType, int subType, const void *pMsgBody, int msgSize, int ret = 0)
    { return m_pSocket->sendMsg(mainType, subType, pMsgBody, msgSize, NULL, ret); }

    int sendMsg(MsgHeader *pRecvhead, const void *pMsgBody, int msgSize, int ret = 0)
    { return m_pSocket->sendMsg(-1, -1, pMsgBody, msgSize, pRecvhead, ret); }

    int sendMsg(MsgHeader *pRecvhead, int ret)
    { return m_pSocket->sendMsg(-1, -1, NULL, 0, pRecvhead, ret); }

    void setSocket(AbstractLocalSocket *s);
    void parse(const SVector &msg);
	bool isReady() const;

private:
    const char *threadName() const { return "CmdExecutor"; }

    void reply(const SVector &msg);
    void replyLater(const SVector &msg);

    void replyTest(MsgHeader *pHd, const void *pDat, int size);

    CmdParser *m_pParser;
    AbstractLocalSocket *m_pSocket;
};

#endif // CMDEXECUTOR_H
