#include "netinterface.h"
#include "mainthread.h"

NetInterface* NetInterface::m_pInstance = NULL;
NetInterface *NetInterface::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new NetInterface;
    }

    return m_pInstance;
}

NetInterface::NetInterface()
{
	m_pParamAdapter = new NetParamAdapter;
}

NetParamAdapter* NetInterface::GetParamAdapter()
{
	return m_pParamAdapter;
}

NetInterface::~NetInterface()
{
	delete m_pParamAdapter;
}

