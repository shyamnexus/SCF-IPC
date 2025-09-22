#ifndef TCP_INTERFACE
#define TCP_INTERFACE

#include "cmder.h"

#define TYPE_CMD (0)

int SendMessageImp(const char * msg);


#ifdef __cplusplus
extern "C"{
#endif
int SendMessage(const int cmdType, const char * msg);
#ifdef __cplusplus
}
#endif
#endif