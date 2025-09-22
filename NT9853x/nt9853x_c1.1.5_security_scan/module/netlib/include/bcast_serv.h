/**
 * Zhong caiwang <caiwang213@gmail.com>
 * Apr 2011-04-16
 *
 * Broadcast server define.
 */

#ifndef __BCAST_SERV_H__
#define __BCAST_SERV_H__
#include "comm_def.h"

#include "RSNetProtocol.h"

#define MSG_TYPE_SEARCH  11 
typedef struct tag_BCAST_DEV_RSP_S
{       
	MsgHead      stMsgHeader;
	SearchDevRsp stMsgBody;  
}BCAST_DEV_MSG_S;

class DevInterface;
class BcastServer 
{
	public:
		BcastServer( DevInterface *pIntf );
		~BcastServer();
		
	private:
		S32 Start();
		S32 Listen();
		S32 AcceptProcess();
		S32 SetBcastDevRsp( SearchDevRsp *pSearchRsp ,S8 *pinft);
		VOID OldSetDevNetCfg(struct iovec &iov, MsgHead *ptrMsgHdr, NewNetMDevInfoReq *ptrMsgMReq, struct msghdr &msg,char *netintf);
		VOID NewSetDevNetCfg(struct iovec &iov, MsgHead *ptrMsgHdr, RsNetSearchDevReq_t *ptrMsgMReq, struct msghdr &msg,char *netintf);
		S32 GetPeerIpAddr( struct sockaddr *pstPeerAddr, S32 s32SALen, S8 *PeerIP, S8 *PeerPort);
		static VOID *ThreadEntry(VOID *pArg);

	public:
		DevInterface *m_pIntf;

	private:
		S32 m_s32ListenFd;
		S32 m_s32ConnSockFd;
};
#endif
