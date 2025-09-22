#pragma once

#ifndef XOR_CIPHER_H_
#define XOR_CIPHER_H_
//#include "rs_type.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* End of #ifdef __cplusplus */


int XorEncrypt(unsigned char *pRawData, int s32DataLen, unsigned int *pu8Key, unsigned char*pu8EncrData);
int XorDecrypt(unsigned char *pu8EncrData, int s32DataLen, unsigned int *pu8Key, unsigned char *pRawData);
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // AES_CIPHER_H_
