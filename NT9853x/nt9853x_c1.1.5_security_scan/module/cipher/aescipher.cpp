/*******************************************
* file name    :aescipher.cpp
* author       :Lianglican
* creat time   :2019.01.29
 
********************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "aescipher.h"
#include "commondebug.h"
#include <sl/scope_exit.h>
#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif

/*******************************************
* FUNCTION NAME : AesGcmEncrypt
 * RETURN VALUE  ：On success, 1 is returned. On error, 0 is returned.
********************************************/
int AesGcmEncrypt(unsigned char *pRawData, int s32DataLen, unsigned char *pu8Key, const unsigned char *pGcmIv,
                  const unsigned char *pGcmAad, unsigned char *pu8EncrData, unsigned char *pGcmTag)
{
    if (!pRawData || !pu8Key || !pGcmIv || !pGcmAad || !pu8EncrData || !pGcmTag)
    {
        DEBUG("[Cipher] F:%s, L:%d : get NULL pointer!!! \n", __func__, __LINE__);
        return 0;
    }

    EVP_CIPHER_CTX *ctx = NULL;
    int outlen = 0;

    ctx = EVP_CIPHER_CTX_new();
    if (!ctx)
    {
        DEBUG("[Cipher] F:%s, L:%d : EVP_CIPHER_CTX_new failed!!! \n", __func__, __LINE__);
        return 0;
    }

    SL_SCOPE_EXIT { EVP_CIPHER_CTX_free(ctx); };

    if(1 != EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, pu8Key, pGcmIv))
         return 0;

    // if(1 != EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, GCM_IV_LEN, NULL))
    //     return 0;

    // if(1 != EVP_EncryptInit_ex(ctx, NULL, NULL, pu8Key, pGcmIv))
    //     return 0;

    if(1 != EVP_EncryptUpdate(ctx, NULL, &outlen, pGcmAad, GCM_AAD_LEN))
        return 0;

    if((1 != EVP_EncryptUpdate(ctx, pu8EncrData, &outlen, pRawData, s32DataLen)) || (outlen != s32DataLen))
        return 0;

    if(EVP_EncryptFinal_ex(ctx, NULL, &outlen) != 1 || outlen)
        return 0;

    if(EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, GCM_TAG_LEN, pGcmTag) != 1)
        return 0;

    return 1;
}

/*******************************************
* FUNCTION NAME : AesGcmDecrypt
 * RETURN VALUE  ：On success, 1 is returned. On error, 0 is returned.
********************************************/
int AesGcmDecrypt(unsigned char * pu8EncrData, int s32DataLen, unsigned char *pu8Key, const unsigned char *pGcmIv, const unsigned char *pGcmAad,
                    unsigned char *pRawData, unsigned char *pGcmTag)
{
    if (!pu8EncrData || !pu8Key || !pGcmIv || !pGcmAad || !pRawData || !pGcmTag)
    {
        DEBUG("[Cipher] F:%s, L:%d : get NULL pointer!!! \n", __func__, __LINE__);
        return 0;
    }
    EVP_CIPHER_CTX *ctx = NULL;
    int outlen = 0;

    ctx = EVP_CIPHER_CTX_new();
    if (!ctx)
    {
        DEBUG("[Cipher] F:%s, L:%d : EVP_CIPHER_CTX_new failed!!! \n", __func__, __LINE__);
        return 0;
    }

    SL_SCOPE_EXIT { EVP_CIPHER_CTX_free(ctx); };
    if(EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, pu8Key, pGcmIv) != 1)
        return 0;   

    // if(EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, GCM_IV_LEN, NULL) != 1)
    //     return 0;   

    // if(EVP_DecryptInit_ex(ctx, NULL, NULL, pu8Key, pGcmIv) != 1)
    //     return 0;   
  
    if(EVP_DecryptUpdate(ctx, NULL, &outlen, pGcmAad, GCM_AAD_LEN) != 1)
        return 0;   

    if((EVP_DecryptUpdate(ctx, pRawData, &outlen, pu8EncrData, s32DataLen) != 1) || (outlen != s32DataLen))
        return 0;   

    if(EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, GCM_TAG_LEN, pGcmTag) != 1)
        return 0;   

    if(EVP_DecryptFinal_ex(ctx, NULL, &outlen) != 1 || outlen)
        return 0;

    return 1;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

