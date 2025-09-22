#include <sys/prctl.h>
#include "cmdexecutor.h"
#include "cmdparser.h"
#include "execcmdtype.h"
#include "timerpool.h"
#include "cmdertypes.h"

CmdExecutor::CmdExecutor()
    : TaskQueue(), m_pSocket(NULL)
{
    m_pParser = new CmdParser;
}

CmdExecutor::~CmdExecutor()
{
    wait();
    delete m_pParser;
}

void CmdExecutor::setSocket(AbstractLocalSocket *s)
{
    m_pSocket = s;
    m_pParser->setSocket(s);
}

void CmdExecutor::parse(const SVector &msg)
{
    if (!m_pSocket || !msg)
        return;

    if (m_pParser->parse(msg))
        return;

    reply(msg);
}

bool CmdExecutor::isReady() const
{
	return m_pSocket && m_pSocket->connected();
}

void CmdExecutor::reply(const SVector &msg)
{
    MsgHeader *pHd = (MsgHeader *)msg->data();
    if (pHd->MsgType == EMCT_QuickCmd) {
        asyncCall(std::bind(&CmdExecutor::replyLater, this, msg));
    } else if (pHd->MsgType == EMCT_SlowCmd) {
        TimerPool::singleShot(10, std::bind(&CmdExecutor::replyLater, this, msg), TimerDriverType("4CmdreplyL"));
    }
}

void CmdExecutor::replyLater(const SVector &msg)
{
    prctl(PR_SET_NAME, __FUNCTION__, 0,0,0);

    MsgHeader *pHd = (MsgHeader *)msg->data();
    const void *pData = msg->data() + sizeof(MsgHeader);
    int dataSize = msg->size() - sizeof(MsgHeader);

    switch (pHd->MsgSubType) {
    case ESCT_Test:
        replyTest(pHd, pData, dataSize);
        break;
    default:;
    }
}

void CmdExecutor::replyTest(CmdExecutor::MsgHeader *pHd, const void *, int)
{
    std::string msg("reply from client, test ok !");
    sendMsg(pHd, msg.data(), msg.size());
}
