#include "zoom_focus.h"
#include "devhal.h"

int afkey::Init()
{
#if defined(__PLATFORM_HISILICON__) || defined(__PLATFORM_MTK_SSC327DE__) ||  \
    defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC335X__) || \
    defined(__PLATFORM_MTK_SSC369G__)
    if (!_enable)
    {
        _enable = true;
        return IPC_HAL_AFKEY_Open();
    }
#endif
    return -1;
}

unsigned char afkey::readkey()
{
#if defined(__PLATFORM_HISILICON__) || defined(__PLATFORM_MTK_SSC327DE__) ||  \
    defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC335X__) || \
    defined(__PLATFORM_MTK_SSC369G__)
    if (_enable)
    {
        return IPC_HAL_AFKEY_ReadKeyVal();
    }
#endif
    return 0xff;
}
