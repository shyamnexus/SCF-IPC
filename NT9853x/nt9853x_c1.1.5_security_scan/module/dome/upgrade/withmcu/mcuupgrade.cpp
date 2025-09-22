#include "mcuupgrade.h"
#include "dome_manage.h"


void mcuupgrade::SaveMcuUpradeData(const char *data, int dataLen)
{
	DOMEDEBUG(DBG_LEVE_ALWAYS, "OK-[0x%x]-[0x%x]-[0x%x]-[0x%x]",data[0],data[1],data[2],data[3]);
	m_pUpradeData = (char*)malloc(dataLen);
	memset(m_pUpradeData, 0, dataLen);
	rs_memcpy_s(m_pUpradeData, dataLen, data, dataLen);
	m_s32UpradeDatalen = dataLen;
}

int mcuupgrade::StartMcuUpgrade(DOME_MCY_TYPE_E mcuType, DOME_DIMENSIONS_E mcuDimensionsType)
{
	DOMEDEBUG(DBG_LEVE_ALWAYS, "OK");
	if(NULL == m_pUpradeData || 0 == m_s32UpradeDatalen)
	{
		DOMEDEBUG(DBG_LEVE_ALWAYS, "Upgrade data is null, m_pUpradeData=%p m_s32UpradeDatalen=%d", m_pUpradeData, m_s32UpradeDatalen);
		return -1;
	}

	m_eupMcuType = mcuType;
	m_eupMcuDimensionsType = mcuDimensionsType;;
	return UpgradeStm(m_pUpradeData, m_s32UpradeDatalen);
}


int mcuupgrade::UpgradeStm(char *data, int dataLen)
{
	DOMEDEBUG(DBG_LEVE_ALWAYS, "OK");
	int ret = -1;
	char *pUpgradeData = data;
	int upgradeLen = dataLen;
	if(dataLen <= 0)
	{
		DOMEDEBUG(DBG_LEVE_ALWAYS, "dataLen is invalid, dataLen=%d", dataLen);
		return -1;
	}


	
	MCU_TYPE_PARA *pMcuHead = NULL;
	unsigned int mcuDataLen = 0;
	pMcuHead = (MCU_TYPE_PARA *)data;
	// int mcuDimensionsSize = DOME_DIMENSIONS_SIZE_7;
	while(1)
	{
		sscanf(pMcuHead->lenth, "%x", &mcuDataLen);
		upgradeLen = sizeof(MCU_TYPE_PARA) + mcuDataLen;
		if((m_eupMcuType == DOME_MCY_TYPE_E::DOME_MCU_TYPE_STM32 && strcmp(pMcuHead->Mcu_Type, "stm32f103vct6") == 0) ||
			m_eupMcuType == DOME_MCY_TYPE_E::DOME_MCU_TYPE_N32 && strcmp(pMcuHead->Mcu_Type, "n32g452vel7") == 0)
		{
			
			DOMEDEBUG(DBG_LEVE_ALWAYS, "pMcuHead->Mcu_Type=%s", pMcuHead->Mcu_Type);
			DOMEDEBUG(DBG_LEVE_ALWAYS, "Send MCU header, Mcu_Type=%s, Mcu_Version=%s, lenth=%s", pMcuHead->Mcu_Type, pMcuHead->Mcu_Version, pMcuHead->lenth);
			DOMEDEBUG(DBG_LEVE_ALWAYS, "mcuDataLen=%d", mcuDataLen);
			pUpgradeData = (char *)pMcuHead;
			upgradeLen = sizeof(MCU_TYPE_PARA) + mcuDataLen;
			break;
		}

		pMcuHead = (MCU_TYPE_PARA *)((char *)pMcuHead + upgradeLen);
		dataLen -= upgradeLen;
		if(dataLen <= 0)
		{
			DOMEDEBUG(DBG_LEVE_ALWAYS, "Upgrade MCU Failed, no match MCU, dataLen=%d", dataLen);
			return -1;
		}
	}

	DOMEDEBUG(DBG_LEVE_ALWAYS, "Start MCU upgrade, m_eupMcuType=%d", m_eupMcuType);
	ret = domemanage::Instance()->acceptUpgradeStmImpl(pUpgradeData, upgradeLen);
	if(0 != ret)
	{
		DOMEDEBUG(DBG_LEVE_ALWAYS, "Upgrade MCU unsuccess");
		return -1;
	}

	if(m_pUpradeData != NULL)
	{
		free(m_pUpradeData);
		m_pUpradeData = NULL;
	}
	return 0;
}
