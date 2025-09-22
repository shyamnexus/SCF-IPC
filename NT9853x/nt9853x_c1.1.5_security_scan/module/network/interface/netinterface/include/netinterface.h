/********************************************************
  File name: netinterface.h
  Author:wz gx
  Date: 2015/01/07
  Description:     
********************************************************/
#ifndef _NET_INTERFACE_H_
#define _NET_INTERFACE_H_
#include "netparamadapter.h"
//#include "intf_base.h"
#include "netlib.h"

class NetInterface
{
public:
	static NetInterface* Instance();
	NetInterface();
	~NetInterface();

public:
	virtual S32 GetNetworkState(U8* macaddr, S32 *s32Mode, U8 *pu8Ip, U8 *pu8NetMask ,U8* pgateWay,const S8 *peth);
	virtual void DisableNetworkTranslate(S32 s32ChnNO ,STREAMTYPE_E enStreamType);
	NetParamAdapter* GetParamAdapter();
	
private:
	static NetInterface *m_pInstance;
	NetParamAdapter* m_pParamAdapter;
};

#endif
