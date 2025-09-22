#ifdef _SDK_FLASH_NAND_
#include "timerpool.h"
#include "cmder.h"
#endif
#include "flashmanage.h"
#include "pub_device.h"
#include <string.h>

int main(int argc, char **argv)
{
    if ((argc < 3) || (argc > 5))
    {
        printf("Usage:\n");
        printf("\t1 -- ./writeproducttype product_type sensor_type chip_type board_type\n");
        printf("\t<e.x.> ./writeproducttype RS-CH281H3NG-W28PW IMX307\n");
        return -1;
    }

    std::string product_type = argv[1], sensor_type = argv[2];
    std::string chip_type = (argc > 3) ? argv[3] : "", board_type = (argc > 4) ? argv[4] : "";

    if (product_type.empty() || sensor_type.empty())
    {
        printf("\033[47;31m==========product_type = %s, sensor_type = %s==========\033[0m\n",
               product_type.c_str(), sensor_type.c_str());
        return -1;
    }

#ifdef _SDK_FLASH_NAND_
    TimerPool::init();
    Cmder::init();

    while (!Cmder::isReady())
    {
        usleep(1000);
    }
#endif

    ReadOnlyparam_t stReadOnlyPara{};
    if (false == FlashManage::Instance()->ReadFlash(FlashManage::ReadOnlyParam_E, &stReadOnlyPara, sizeof(ReadOnlyparam_t)))
    {
        printf("\033[47;31m==========ReadFlash failed==========\033[0m\n");
        return -1;
    }

    if (product_type.size() > sizeof(stReadOnlyPara.ProductType))
    {
        printf("\033[47;31m==========product_type.size() = %d, sizeof(stReadOnlyPara.ProductType) = %d==========\033[0m\n",
               product_type.size(), sizeof(stReadOnlyPara.ProductType));
        return -1;
    }
    else
    {
        strcpy(stReadOnlyPara.ProductType, product_type.c_str());
    }

    if (sensor_type.size() > sizeof(stReadOnlyPara.SensorType))
    {
        printf("\033[47;31m==========sensor_type.size() = %d, sizeof(stReadOnlyPara.SensorType) = %d==========\033[0m\n",
               sensor_type.size(), sizeof(stReadOnlyPara.SensorType));
        return -1;
    }
    else
    {
        strcpy(stReadOnlyPara.SensorType, sensor_type.c_str());
    }

    if (false == chip_type.empty())
    {
        if (chip_type.size() > sizeof(stReadOnlyPara.ChipType))
        {
            printf("\033[47;31m==========chip_type.size() = %d, sizeof(stReadOnlyPara.ChipType) = %d==========\033[0m\n",
                   chip_type.size(), sizeof(stReadOnlyPara.ChipType));
            return -1;
        }
        else
        {
            strcpy(stReadOnlyPara.ChipType, chip_type.c_str());
        }
    }

    if (false == board_type.empty())
    {
        if (board_type.size() > sizeof(stReadOnlyPara.MainBoardType))
        {
            printf("\033[47;31m==========board_type.size() = %d, sizeof(stReadOnlyPara.MainBoardType) = %d==========\033[0m\n",
                   board_type.size(), sizeof(stReadOnlyPara.MainBoardType));
            return -1;
        }
        else
        {
            strcpy(stReadOnlyPara.MainBoardType, board_type.c_str());
        }
    }

    if (false == FlashManage::Instance()->WriteFlash(FlashManage::ReadOnlyParam_E, &stReadOnlyPara, sizeof(ReadOnlyparam_t)))
    {
        printf("\033[47;31m==========WriteFlash failed==========\033[0m\n");
        return -1;
    }

    return 0;
}
