#include "cipher.h"
#include "rs_securec.h"

int padding = RSA_PKCS1_PADDING;
RSA * createRSA(unsigned char * key, int pub)
{
    RSA *rsa= NULL;
    BIO *keybio ;
    keybio = BIO_new_mem_buf(key, -1);
    if (keybio==NULL)
    {
        printf( "Failed to create key BIO");
        return 0;
    }
    if(pub)
    {
        rsa = PEM_read_bio_RSA_PUBKEY(keybio, &rsa,NULL, NULL);
    }
    else
    {
        rsa = PEM_read_bio_RSAPrivateKey(keybio, &rsa,NULL, NULL);
    }
    if(rsa == NULL)
    {
        printf( "Failed to create RSA");
    }
 
    return rsa;
}
int rsa_private_encrypt(unsigned char * data,int data_len,unsigned char * key, unsigned char *encrypted)
{
    RSA * rsa = createRSA(key, 0);
    if ( NULL == rsa )
        return 0;

    int result = RSA_private_encrypt(data_len, data, encrypted, rsa, padding);
    return result;
}

int aes_gcm_encrypt(unsigned char* gcm_pt, int data_len, unsigned char* gcm_key, unsigned char* gcm_iv, unsigned char* gcm_aad,
    unsigned char* encrypted, unsigned char* gcm_tag)
{
    EVP_CIPHER_CTX* ctx = NULL;
    int outlen = 0;

    ctx = EVP_CIPHER_CTX_new();
    if (!ctx)
    {
        DEBUG("[Cipher] F:%s, L:%d : EVP_CIPHER_CTX_new failed!!! \n", __func__, __LINE__);
        return 0;
    }


    if (1 != EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, gcm_key, gcm_iv))
    {
        EVP_CIPHER_CTX_free(ctx);
        return 0;
    }

    if (1 != EVP_EncryptUpdate(ctx, NULL, &outlen, gcm_aad, GCM_AAD_LEN))
    {
        EVP_CIPHER_CTX_free(ctx);
        return 0;
    }

    if ((1 != EVP_EncryptUpdate(ctx, encrypted, &outlen, gcm_pt, data_len)) || (outlen != data_len))
    {
        EVP_CIPHER_CTX_free(ctx);
        return 0;
    }

    if (EVP_EncryptFinal_ex(ctx, NULL, &outlen) != 1 || outlen)
    {
        EVP_CIPHER_CTX_free(ctx);
        return 0;
    }

    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, GCM_TAG_LEN, gcm_tag) != 1)
    {
        EVP_CIPHER_CTX_free(ctx);
        return 0;
    }

    return 1;
}

int pkcs_pbkdf2_sha(const char *pass, int passlen,
				const unsigned char *salt, int saltlen,
				int keylen, unsigned char *out)
{
	int iter = 100086;
	int ret = 0;
	ret = PKCS5_PBKDF2_HMAC(pass, passlen, salt,
	saltlen, iter, EVP_sha256(),
	keylen, out);

	return (ret == 1)? 1 : 0;
}

int rsa_sign(unsigned char *data, int data_len, unsigned char * key, unsigned char *sign)
{
	RSA * rsa = createRSA(key, 0);
	if ( NULL == rsa )
		return 0;
	unsigned char buffer[256] = {0};
	rs_memcpy_s(buffer, sizeof(buffer), data, data_len);
	RSA_padding_add_PKCS1_PSS(rsa, buffer, data, EVP_sha256(), -1);

	return RSA_private_encrypt(RSA_OUT_LEN, buffer, sign, rsa, RSA_NO_PADDING);
}

