#ifdef _SDK_FLASH_NAND_
#include "timerpool.h"
#include "cmder.h"
#endif
#include "flashmanage.h"
#include "chip_sensor_define.h"
#include "pub_device.h"
#include <string.h>
#include "rs_securec.h"

int main(int argc, char **argv)
{
#ifdef _SDK_FLASH_NAND_
    TimerPool::init();
    Cmder::init();

    while (!Cmder::isReady())
    {
        usleep(1000);
    }
#endif

    ReadOnlyparam_t stReadOnlyPara{};
    FlashManage::Instance()->ReadFlash(FlashManage::ReadOnlyParam_E, &stReadOnlyPara, sizeof(ReadOnlyparam_t));
 #ifdef _SDK_FLASH_NAND_
    if (0 != memcmp(stReadOnlyPara.KeyUsedMagic, KEY_USED_MAGIC, strlen(KEY_USED_MAGIC)))
    {
        ReadOnlyparam_t stReadOnlyParaBp{};
        unsigned long long readOnlyPartSize = FlashManage::Instance()->GetDataPartSize(FlashManage::ReadOnlyParam_E);

        if (0 != readOnlyPartSize)
        {
            unsigned long long offset = 128 * 1024;

            do
            {
                if (!FlashManage::Instance()->ReadFlash(FlashManage::ReadOnlyParam_E, &stReadOnlyParaBp, sizeof(ReadOnlyparam_t), offset))
                {
                    return -1;
                }

                if (0 == memcmp(stReadOnlyParaBp.KeyUsedMagic, KEY_USED_MAGIC, strlen(KEY_USED_MAGIC)))
                {
                    break;
                }

                offset += 128 * 1024;
            } while (offset < readOnlyPartSize);
        }

         
        if (0 == memcmp(stReadOnlyParaBp.KeyUsedMagic, KEY_USED_MAGIC, strlen(KEY_USED_MAGIC)))
        {
            rs_memcpy_s(&stReadOnlyPara, sizeof(stReadOnlyPara), &stReadOnlyParaBp, sizeof(ReadOnlyparam_t));
        }
    }
#endif

    int readParaType = 0;

    if (strcmp(argv[argc - 1], "-R") == 0)
        readParaType = 0;
    else if (strcmp(argv[argc - 1], "-Rhw.support_wifi") == 0)
        readParaType = 1;
    else if (strcmp(argv[argc - 1], "-Rhw.wifi_type") == 0)
        readParaType = 2;
    else if (strcmp(argv[argc - 1], "-Rhw.support_ptz") == 0)
        readParaType = 3;
    else if (strcmp(argv[argc - 1], "-Rrotation_angle") == 0)
        readParaType = 4;

    switch (readParaType)
    {
    case 0:
    {
        printf("---------------------------------------------------------\n");
        printf(" producttype: [%s]\n", stReadOnlyPara.ProductType);
        printf(" SenSorType: [%s]\n", stReadOnlyPara.SensorType);
        printf(" BoardType: [%s]\n", stReadOnlyPara.MainBoardType);
        printf(" ChipType: [%s]\n", stReadOnlyPara.ChipType);
        printf("---------------------------------------------------------\n");

        int s32Index = GetSensorIndex(stReadOnlyPara.SensorType);
        if ((s32Index > 0) && (s32Index < SENSOR_MAX))
        {
            return s32Index;
        }

        printf("\033[47;31m==========Read or Parse failed, will return default sensor type==========\033[0m\n");

        
#if defined(__PLATFORM_MTK_SSC327DE__)
        return SENSOR_SC5335;
#elif (defined(_SDK_SC339G_128M_) || defined(__PLATFORM_NT9852X__))
        return SENSOR_IMX415;
#elif defined(__PLATFORM_MTK_SSC369G__)
        return SENSOR_SC850SL;
#elif defined(__PLATFORM_MTK_SSC379G__) || defined(_SDK_SC338G_128M_) || defined(_SDK_SC338Q_128M_)
        return SENSOR_OS05A20;
#elif defined(_SDK_SC338Q_64M_) || defined(_SDK_NT98566_F16M_)
        return SENSOR_SC8238_4K;
#elif defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
        return SENSOR_IMX307_2M;
#elif defined(__PLATFORM_NT9856X__)
        return SENSOR_SC401AI;
#elif defined(_SDK_NT98538_)
        return SENSOR_SC500AI;
#elif defined(_SDK_NT98539_)
        return SENSOR_OS08C10;
#elif defined(_SDK_NT98539_E8G_)
        return SENSOR_SC835HAI;
#elif defined(_SDK_NT98539_FOUREYE_)
        return SENSOR_SC500AI;
#else
        return SENSOR_OV4689_4M;
#endif
    }
    break;
    case 1:
    {
        printf(" support_wifi: [%d]\n", stReadOnlyPara.FunctionParam.WifiFunc);
        return stReadOnlyPara.FunctionParam.WifiFunc;
    }
    break;
    case 2:
    {
        printf(" wifi_type: [%d]\n", stReadOnlyPara.FunctionParam.WifiType);
        return stReadOnlyPara.FunctionParam.WifiType;
    }
    break;
    case 3:
    {
        printf(" support_ptz: [%d]\n", stReadOnlyPara.FunctionParam.SupportPTZ);
        return stReadOnlyPara.FunctionParam.SupportPTZ;
    }
    break;
    case 4:
    {
        printf(" rotation_angle: [%d]\n", stReadOnlyPara.AngleRotation);
        return stReadOnlyPara.AngleRotation;
    }
    break;
    default:
        break;
    }

    return -1;
}
