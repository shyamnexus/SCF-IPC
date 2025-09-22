#pragma once
namespace rs_buffer
{
#define NB_PRINT(pszFmt, ...) printf("[%s]F:%s, L:%d " pszFmt, "NEW BUFFER", __FUNCTION__, __LINE__,  ##__VA_ARGS__)
}