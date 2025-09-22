/*******************************************
* file name    :xorcipher.cpp
* author       :XiaoYunYao
* creat time   :2020.04.02
 
********************************************/
#include <stdio.h>
#include "xorcipher.h"
#include <commondebug.h>

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif

/*******************************************
* FUNCTION NAME : XorEncrypt
 * RETURN VALUE  ：On success, 1 is returned. On error, 0 is returned.
********************************************/
int XorEncrypt(unsigned char *pRawData, int s32DataLen, unsigned int *pu8Key, unsigned char*pu8EncrData)
{
    if (!pRawData || !pu8Key || !pu8EncrData)
    {
        DEBUG("[Cipher] F:%s, L:%d : get NULL pointer!!! \n", __func__, __LINE__);
        return 0;
    }
	int j = 0;
	for(int i=0; i<s32DataLen; i++)
	{
		if(j == 256)
			j = 0;
		pu8EncrData[i] = pRawData[i] ^ pu8Key[j];
		++j;
	}
	return 1;
}



/*******************************************
* FUNCTION NAME : XorDecrypt
 * RETURN VALUE  ：On success, 1 is returned. On error, 0 is returned.
********************************************/
int XorDecrypt(unsigned char *pu8EncrData, int s32DataLen, unsigned int *pu8Key, unsigned char *pRawData)
{
    if (!pRawData || !pu8Key || !pu8EncrData)
    {
        DEBUG("[Cipher] F:%s, L:%d : get NULL pointer!!! \n", __func__, __LINE__);
        return 0;
    }
	
	int j = 0;
	for(int i=0; i<s32DataLen; i++)
	{
		if(j == 256)
			j = 0;
		pRawData[i] = pu8EncrData[i] ^ pu8Key[j];
		++j;
	}
	return 1;
}
 #ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

