#ifndef _CIPHER_H
#define  _CIPHER_H

#include <openssl/pem.h>
#include <openssl/ssl.h>
#include <openssl/rsa.h>
#include <openssl/evp.h>
#include <openssl/bio.h>
#include <openssl/err.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define GCM_IV_LEN 128
#define GCM_AAD_LEN 90
#define GCM_TAG_LEN 16
#define GCM_KEY_LEN 32
#define SALT_LEN 16
#define RSA_OUT_LEN 256
#define UG_REMAIN_SIZE 28

int generate_key();
int rsa_public_encrypt(unsigned char * data,int data_len,unsigned char * key, unsigned char *encrypted);
int rsa_private_decrypt(unsigned char * enc_data,int data_len,unsigned char * key, unsigned char *decrypted);
int rsa_private_encrypt(unsigned char * data,int data_len,unsigned char * key, unsigned char *encrypted);
int rsa_public_decrypt(unsigned char * enc_data,int data_len,unsigned char * key, unsigned char *decrypted);

int aes_gcm_encrypt(unsigned char * gcm_pt, int data_len, unsigned char * gcm_key, unsigned char *gcm_iv, unsigned char *gcm_aad,
					unsigned char *encrypted, unsigned char *gcm_tag);
int aes_gcm_decrypt(unsigned char * gcm_ct, int data_len, unsigned char * gcm_key, unsigned char *gcm_iv, unsigned char *gcm_aad,
					unsigned char *decrypted, unsigned char *gcm_tag);
int pkcs_pbkdf2_sha(const char *pass, int passlen,
                    const unsigned char *salt, int saltlen,
                    int keylen, unsigned char *out);
int rsa_sign(unsigned char *data, int data_len, unsigned char * key, unsigned char *sign);

#endif /*_CIPHER_H*/
