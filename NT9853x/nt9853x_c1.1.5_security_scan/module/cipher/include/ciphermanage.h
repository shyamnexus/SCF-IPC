/*******************************************
* file name    :ciphermanage.h
* author       :Lianglican
* creat time   :2019.01.29
 
********************************************/
#ifndef CIPHER_MANAGE_H_
#define CIPHER_MANAGE_H_
// #include "rsacipher.h"
#include "aescipher.h"
#include "xorcipher.h"
#include "commontype.h"

#define SALT_LEN 16

typedef enum RS_CIPHER_TYPE_E_{
     
    RsHI_CT,
    /* RSA */
    RsRSA_PUB_CT, /* Public */
    RsRSA_PRI_CT, /* Private */
    /* AES */
    RsAES_GCM_CT,
    RsAES_ECB_CT,  
    RsAES_CBC_CT,  
    RsAES_CTR_CT,  
    RsAES_OFB_CT,  
    RsAES_CFB_CT,  
     
	RsXOR_CT,
    RsCIPHER_TYPE_BUT
}RS_CIPHER_TYPE_E;

class CCipherManange
{
public:
    CCipherManange();
    ~CCipherManange();
    static CCipherManange* Instance();
    RS_S32 RsCipherEncrypt(RS_CIPHER_TYPE_E EncType, RS_U8 *pRawData, RS_U8 *pu8EncrData, RS_S32 s32DataLen,
                        RS_U8 *pGcmTag = NULL, RS_U8 *pu8Key = NULL, RS_U8 *pu8Iv = NULL,
                        RS_U8 *pu8Salt = NULL, RS_S8 *ps8Pass = NULL, RS_S32 s32Passlen = 0);
    RS_S32 RsCipherDecrypt(RS_CIPHER_TYPE_E EncType, RS_U8 *pu8EncrData, RS_U8 *pRawData, RS_S32 s32DataLen,
                        RS_U8 *pGcmTag = NULL, RS_U8 *pu8Key = NULL, RS_U8 *pu8Iv = NULL,
                        RS_U8 *pu8Salt = NULL, RS_S8 *ps8Pass = NULL, RS_S32 s32Passlen = 0);

    RS_S32 GenerateAesGcmKey(const RS_S8 *ps8Pass, RS_S32 s32Passlen,
                          RS_U8 *psalt = NULL, RS_U8 *pKey = NULL, RS_U8 *pIv = NULL, bool makeSalt = false);
    RS_S32 GenerateRandom(RS_U8 *text, RS_S32 len);
	bool SignVerify(unsigned char *data, unsigned char *sign, unsigned int count);
private:
    static CCipherManange *m_Instance;
};

#endif  // CIPHER_MANAGE_H_
