#include <sl/crypto/base64.h>
#include "streamcipher.h"
#include "commondebug.h"
#include "rs_securec.h"
#include "commonfunc.h"
#include "json_param_manage.h"

StreamCipher::StreamCipher()
    : mKeyIv(40, 0), mEncryptKey(32, 0), mIvPrefix(8, 0), m_bKeyIvSet(false),
      m_bNeedEncypt(false)
{

}

bool StreamCipher::enableIfNeeded()
{
	const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
	GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
    // std::string keyIv(pstConsumerInfo->key_iv);
    const char* key_iv_ptr;
    if(pstConsumerInfo  == nullptr || pstConsumerInfo->key_iv == nullptr)//��֧��rs_cloud����ConsumerInfoParam_t����������
    {
        key_iv_ptr = "";
    }
    else
    {
        key_iv_ptr = pstConsumerInfo->key_iv;
    }
    std::string keyIv(key_iv_ptr);
    if (keyIv.empty())
	{
		DEBUG("keyIv is empty, disable encryption!");
        disable();
        return false;
    }

    std::vector<char> decKeyIv;
    if(!sl::crypto::base64::decode(keyIv, decKeyIv))
	{
		DEBUG("keyIv(%s), base64 decode failed, disable encryption!", keyIv.data());
        disable();
        return false;
    }

    if (decKeyIv.size() != 40)
	{
		DEBUG("[StreamCipher]: keyIv(%s), decKeyIv.size()(%u)!=40, disable encryption!", keyIv.data(), decKeyIv.size());
        disable();
        return false;
    }

    std::vector<char> encKeyIv(40, 0);
    std::vector<char> encKey(32, 0);
    std::vector<char> ivPrefix(8, 0);
    rs_memcpy_s(encKeyIv.data(), encKeyIv.size() ,decKeyIv.data(), encKeyIv.size());
	rs_memcpy_s(encKey.data(), encKey.size(), decKeyIv.data(), encKey.size());
	rs_memcpy_s(ivPrefix.data(), ivPrefix.size(), decKeyIv.data() + encKey.size(), ivPrefix.size());
    enable(encKeyIv,encKey, ivPrefix);

	DEBUG("[StreamCipher]: start encryption success!");
    return true;
}

bool StreamCipher::enable(const std::vector<char> &encKeyIv,const std::vector<char> &encKey, const std::vector<char> &ivPrefix)
{
    if (encKeyIv.size() == 40)
	{
		rs_memcpy_s(mKeyIv.data(), mKeyIv.size(), encKeyIv.data(), mKeyIv.size());
	}

    if (encKey.size() == 32 && ivPrefix.size() == 8)
	{
		rs_memcpy_s(mEncryptKey.data(), mEncryptKey.size(), encKey.data(), mEncryptKey.size());
		rs_memcpy_s(mIvPrefix.data(), mIvPrefix.size(), ivPrefix.data(), mIvPrefix.size());
        m_bKeyIvSet = true;
    }

    if (m_bKeyIvSet)
	{
        if (AES_set_encrypt_key((uint8_t *)encKey.data(), 256, &mAesEncKey) < 0)
            return false;

        if (AES_set_decrypt_key((uint8_t *)encKey.data(), 256, &mAesDecKey) < 0)
            return false;

        m_bNeedEncypt = true;
        return true;
    }

	DEBUG("encKeyIv(%u) or encKey(%u) or ivPrefix(%u) size error!", encKeyIv.size(),encKey.size(), ivPrefix.size());
    return false;
}

void StreamCipher::disable()
{
    m_bNeedEncypt = false;
}

bool StreamCipher::encrypt(const void *pSrc, void *pDst, uint32_t bytes, uint64_t ivSuffix)
{
    if (!m_bNeedEncypt)
        return false;

    uint8_t iv[AES_BLOCK_SIZE];
	rs_memcpy_s(iv, 8, mIvPrefix.data(), 8);
	rs_memcpy_s(iv + 8, 8, &ivSuffix, 8);

    AES_cbc_encrypt((uint8_t *)pSrc, (uint8_t *)pDst, bytes, &mAesEncKey, iv, AES_ENCRYPT);
    return true;
}

bool StreamCipher::decrypt(const void *pSrc, void *pDst, uint32_t bytes, uint64_t ivSuffix)
{
    if (!m_bNeedEncypt)
        return false;

    uint8_t iv[AES_BLOCK_SIZE];
	rs_memcpy_s(iv, 8, mIvPrefix.data(), 8);
	rs_memcpy_s(iv + 8, 8, &ivSuffix, 8);

    AES_cbc_encrypt((uint8_t *)pSrc, (uint8_t *)pDst, bytes, &mAesDecKey, iv, AES_DECRYPT);
    return true;
}
