/********************************************************
  File name: netparamcfg.cpp
  Author:wz gx
  Date: 2015/01/06
  Description:     
********************************************************/
#include "netinterface.h"
#include "alarmlist.h"
#include "mainthread.h"
#include "hddmanage.h"

S32 NetInterface::GetNetworkState(U8* macaddr, S32 *s32Mode, U8 *pu8Ip, U8 *pu8NetMask ,U8* pgateWay,const S8 *peth)
{
	return m_pParamAdapter->m_pRsPrivate->GetNetworkState(macaddr, s32Mode, pu8Ip, pu8NetMask, pgateWay, peth);
}


