#ifndef __CHIP_SENSOR_DEFINE_H__
#define __CHIP_SENSOR_DEFINE_H__

int GetSensorIndex(const char *pStr);

#ifndef _BUILD_PRODUCTTYPE_
int GetChipIndex(const char *pStr);
int GetSensorStr(char *pStr, int num);
int GetChipStr(char *pStr, int num);
#endif

#endif
