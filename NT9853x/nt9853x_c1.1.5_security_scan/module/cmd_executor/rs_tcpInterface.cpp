#include "rs_tcpInterface.h"


int SendMessageImp(const char * msg)
{
    return Cmder::system(msg);
}

#ifdef __cplusplus
extern "C"{
#endif

int SendMessage(const int cmdType, const char * msg)
{
	return SendMessageImp(msg);
}
#ifdef __cplusplus
}
#endif
