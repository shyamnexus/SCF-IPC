#pragma once

#include "dome_common.h"


typedef struct _MCU_PARA
{
	char Mcu_Type[32];
	char Mcu_Version[32];
	char lenth[32];
	char reserve[416];
} MCU_TYPE_PARA;



class mcuupgrade : public CDomeSingleton<mcuupgrade>
{
public:
    mcuupgrade():m_pUpradeData(nullptr),m_s32UpradeDatalen(0)
    {}
    ~mcuupgrade()
    {}
    void SaveMcuUpradeData(const char *data, int dataLen);
    int StartMcuUpgrade(DOME_MCY_TYPE_E mcuType, DOME_DIMENSIONS_E mcuDimensionsType);
private:
    int UpgradeStm(char *data, int dataLen);
private:
    char*   m_pUpradeData;				
	int     m_s32UpradeDatalen;			
    DOME_MCY_TYPE_E m_eupMcuType;
    DOME_DIMENSIONS_E m_eupMcuDimensionsType;
};


