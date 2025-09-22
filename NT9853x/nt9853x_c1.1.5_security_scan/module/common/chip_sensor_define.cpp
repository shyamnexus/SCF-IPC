#include "chip_sensor_define.h"
#ifndef _BUILD_PRODUCTTYPE_
#include "rs_securec.h"
#endif
#include <cstring>
#include "pub_device.h"

int GetSensorIndex(const char *pStr)
{
    for (int i = 0; i <= SENSOR_MAX; i++)
    {
        if (0 == strcmp(pStr, SensorTypeStr[i]))
        {
            return i;
        }
    }

    return -1;
}

#ifndef _BUILD_PRODUCTTYPE_
int GetChipIndex(const char *pStr)
{
    for (int i = 0; i < CHIP_MAX; i++)
    {
        if (0 == strcmp(pStr, ChipTypeStr[i]))
        {
            return i;
        }
    }

    return -1;
}

int GetSensorStr(char *pStr, int num)
{
    if (num >= SENSOR_MAX)
    {
        return -1;
    }
    if (num == SENSOR_SC2235_2M)
    {
        rs_memcpy_s(pStr, sizeof("SC2235_2M"), "SC2235_2M", sizeof("SC2235_2M"));
    }
    else if (num == SENSOR_SC2315_2M)
    {
        rs_memcpy_s(pStr, sizeof("SC2310_2M"), "SC2310_2M", sizeof("SC2310_2M"));
    }
    else if (num == SENSOR_SC5235)
    {
        rs_memcpy_s(pStr, sizeof("SC5235_5M"), "SC5235_5M", sizeof("SC5235_5M"));
    }
    else
    {
        rs_memcpy_s(pStr, strlen(SensorTypeStr[num]) + 1, SensorTypeStr[num], strlen(SensorTypeStr[num]) + 1);
    }

    return 0;
}

int GetChipStr(char *pStr, int num)
{
    if (num >= CHIP_MAX)
    {
        return -1;
    }

    rs_memcpy_s(pStr, strlen(ChipTypeStr[num]) + 1, ChipTypeStr[num], strlen(ChipTypeStr[num]) + 1);

    return 0;
}
#endif
