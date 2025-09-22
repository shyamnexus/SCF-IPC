#include "cmder.h"
#include "cmdexecutor.h"
#include "execcmdtype.h"
#include "localsocketclient.h"
#include "rs_securec.h"

struct FlashRWInfo_t {
	char Mtd[32];
	int Offset;
	int Size;
	char Data[1];
};

Cmder *Cmder::m_pSelf = NULL;

void Cmder::init()
{
    if (m_pSelf)
        return;

    m_pSelf = new Cmder;
}

Cmder::Cmder()
{
    m_pExec = new CmdExecutor;
    m_pClient = new LocalSocketClient("/dev/cmd-executor", std::bind(&CmdExecutor::parse, m_pExec,
                                                                     std::placeholders::_1));
    m_pExec->setSocket(m_pClient);
}

int Cmder::system(const char *cmd, bool quick)
{
    int len = strlen(cmd);
    ExecMainCmdType type;
    if (quick)
        type = EMCT_QuickCmd;
    else
        type = EMCT_SlowCmd;
    CmdExecutor::SVector r(executor()->exec(type, ESCT_CallSystem, cmd, len + 1));
    if (r) {
        CmdExecutor::MsgHeader *pHd = (CmdExecutor::MsgHeader *)r->data();
        return pHd->Ret;
    }

    return -1;
}

int Cmder::nandcrc_mtd(const char *mtd, int offset, unsigned int *buf, int bufLen)
{
    FlashRWInfo_t info;
    memset(&info, 0, sizeof(info));

    rs_strncpy_s(info.Mtd, sizeof(info.Mtd), mtd, sizeof(info.Mtd));
	info.Offset = offset;
	info.Size = bufLen;

	CmdExecutor::SVector r(executor()->exec(EMCT_SlowCmd, ESCT_CrcNandFlash, &info,
	                            sizeof(FlashRWInfo_t)));
	if (r) {
	    CmdExecutor::MsgHeader *pHd = (CmdExecutor::MsgHeader *)r->data();
        rs_memcpy_s(buf, bufLen, r->data() + sizeof(CmdExecutor::MsgHeader), sizeof(unsigned int));
	    return pHd->Ret;
	}

    return -1;
}

int Cmder::nandread_mtd(const char *mtd, int offset, char *buf, unsigned int bufLen)
{
	if(!mtd || !buf)
	{
		return -1;
	}
	
	FlashRWInfo_t info;
    memset(&info, 0, sizeof(info));

    rs_strncpy_s(info.Mtd, sizeof(info.Mtd), mtd, sizeof(info.Mtd));
	info.Offset = offset;
	info.Size = bufLen;

	CmdExecutor::SVector r(executor()->exec(EMCT_SlowCmd, ESCT_ReadNandFlash, &info,
	                            sizeof(FlashRWInfo_t)));
	 if (!r) {
        DEBUG("Command execution failed");
        return -1;
    }

    // 解析返回数据
    CmdExecutor::MsgHeader *pHd = (CmdExecutor::MsgHeader *)r->data();
    size_t header_size = sizeof(CmdExecutor::MsgHeader);
    size_t total_required_size = header_size + bufLen;

    if (r->size() < total_required_size) 
	{
        DEBUG("Insufficient data: required=%zu, actual=%zu", total_required_size, r->size());
        return -1;
    }

    // 安全复制数据
    size_t actual_data_size = r->size() - header_size;
    size_t copy_size = (bufLen < actual_data_size) ? bufLen : actual_data_size;

    if (copy_size > 0) 
	{
        rs_memcpy_s(buf, bufLen, r->data() + header_size, copy_size);
    }

    return pHd->Ret;
}

int Cmder::nandwrite_mtd(const char *mtd, int offset, const char *buf, int bufLen)
{
	std::vector<char> cmd(sizeof(FlashRWInfo_t) + bufLen);
	FlashRWInfo_t *pInfo = (FlashRWInfo_t *)cmd.data();
    rs_strncpy_s(pInfo-> Mtd, sizeof(pInfo->Mtd), mtd, sizeof(pInfo->Mtd));
    rs_memcpy_s(pInfo->Data, bufLen, buf, bufLen);
    pInfo->Offset = offset;
	pInfo->Size = bufLen;

	CmdExecutor::SVector r(executor()->exec(EMCT_SlowCmd, ESCT_WriteNandFlash, pInfo,
	                            sizeof(FlashRWInfo_t) + bufLen));
	if (r) {
	    CmdExecutor::MsgHeader *pHd = (CmdExecutor::MsgHeader *)r->data();
	    return pHd->Ret;
	}

    return -1;
}

int Cmder::nandwrite_mtd_upgrade(char *mtd, int offset, char *buf, int bufLen)
{
    std::vector<char> cmd(sizeof(FlashRWInfo_t) + bufLen);
	FlashRWInfo_t *pInfo = (FlashRWInfo_t *)cmd.data();
    rs_strncpy_s(pInfo-> Mtd, sizeof(pInfo->Mtd), mtd, sizeof(pInfo->Mtd));
    rs_memcpy_s(pInfo->Data, bufLen, buf, bufLen);
    pInfo->Offset = offset;
	pInfo->Size = bufLen;

	CmdExecutor::SVector r(executor()->exec(EMCT_SlowCmd, ESCT_WriteNandForUpgrade, pInfo,
	                            sizeof(FlashRWInfo_t) + bufLen));
	if (r) {
	    CmdExecutor::MsgHeader *pHd = (CmdExecutor::MsgHeader *)r->data();
	    return pHd->Ret;
	}

    return -1;
}

bool Cmder::isReady()
{
	return executor()->isReady();
}
