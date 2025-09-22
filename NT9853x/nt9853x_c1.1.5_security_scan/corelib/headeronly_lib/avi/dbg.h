#pragma once
namespace rs_avi
{
#define AVI_PRINT(pszFmt, ...) printf("[%s], L:%d " pszFmt, "AVI", __LINE__,  ##__VA_ARGS__)
}
