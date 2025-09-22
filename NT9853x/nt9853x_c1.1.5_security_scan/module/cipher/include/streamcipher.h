#ifndef STREAMCIPHER_H
#define STREAMCIPHER_H

#include <vector>
#include <string>
#include <openssl/aes.h>
#include <stdint.h>

class StreamCipher
{
public:
    static StreamCipher *Instance() {static StreamCipher s_obj; return &s_obj;}

    bool enableIfNeeded();
    bool enable(const std::vector<char> &encKeyIv = std::vector<char>(),
		        const std::vector<char> &encKey = std::vector<char>(),
                const std::vector<char> &ivPrefix = std::vector<char>());
    void disable();

    bool encrypt(const void *pSrc, void *pDst, uint32_t bytes, uint64_t ivSuffix);
    bool decrypt(const void *pSrc, void *pDst, uint32_t bytes, uint64_t ivSuffix);

    bool needEncrypt() const
    { return m_bNeedEncypt; }

    const std::vector<char> &GetKeyIv() const
	{ return mKeyIv; }

    const std::vector<char> &key() const
    { return mEncryptKey; }

    const std::vector<char> &ivPrefix() const
    { return mIvPrefix; }

private:
    StreamCipher();

    std::vector<char> mKeyIv;
    std::vector<char> mEncryptKey;
    std::vector<char> mIvPrefix;
    AES_KEY mAesEncKey;
    AES_KEY mAesDecKey;
    bool m_bKeyIvSet;
    bool m_bNeedEncypt;
};

#endif // STREAMCIPHER_H
