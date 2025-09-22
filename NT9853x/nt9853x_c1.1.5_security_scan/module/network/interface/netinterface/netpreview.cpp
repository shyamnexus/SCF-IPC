/********************************************************
  File name: netpreview.cpp
  Author:wz gx
  Date: 2015/01/06
  Description: ÍøÂçÔ¤ÀÀ
********************************************************/
#include "netinterface.h"
#include "commondef.h"

void NetInterface::DisableNetworkTranslate(S32 s32ChnNO, STREAMTYPE_E enStreamType)
{
	m_pParamAdapter->m_pRsPrivate->DisableNetworkTranslate(s32ChnNO, enStreamType);
}

