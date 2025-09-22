#pragma once
namespace rs_mp4
{
#define MP4_PRINT(pszFmt, ...) printf("[%s], L:%d " pszFmt, "MP4", __LINE__,  ##__VA_ARGS__)
}
