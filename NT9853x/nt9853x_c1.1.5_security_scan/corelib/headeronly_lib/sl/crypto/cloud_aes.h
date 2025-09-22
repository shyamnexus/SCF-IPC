#pragma once

#include <openssl/rand.h>
#include <openssl/evp.h>
#include <boost/range/begin.hpp>
#include <boost/range/end.hpp>
#include <boost/typeof/typeof.hpp>
#include <vector>
#include <string>
#include <iostream>
#include <sl/scope_exit.h>
#include <hl/smart_buffer.h>

namespace sl
{
	namespace crypto
	{
		namespace cloud
		{
			namespace aes_256_gcm
			{
				enum
				{
					e_key_len = 32,
					e_iv_len = 12,
					e_tag_len = 16,
					e_key_code_len = 40,
				};


				inline size_t encrypt_out_len(size_t data_len, bool take_iv, bool take_tag)
				{
					size_t s = data_len;
					if (take_iv)
						s += e_iv_len;
					if (take_tag)
						s += e_tag_len;
					return s;
				}

				template <typename Rng>
				inline size_t encrypt(
					const void* key, size_t key_len,
					const void* iv, size_t iv_len,
					const void* data, size_t data_len,
					void* out, size_t out_len,
					const Rng& aad, bool take_iv, bool take_tag
				)
				{
					size_t expected_out_len = encrypt_out_len(data_len, take_iv, take_tag);
					if (!key || key_len != e_key_len || !data || !data_len || !out || out_len < expected_out_len || !iv || iv_len != e_iv_len)
						return 0;

					EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
					if (!ctx)
						return 0;

					SL_SCOPE_EXIT{ EVP_CIPHER_CTX_free(ctx); };

					if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1)
						return 0;

					if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, e_iv_len, NULL) != 1)
						return 0;

					if (EVP_EncryptInit_ex(ctx, NULL, NULL, static_cast<const unsigned char*>(key), static_cast<const unsigned char*>(iv)) != 1)
						return 0;

					int len = 0;
					for (BOOST_AUTO(it, boost::begin(aad)); it != boost::end(aad); ++it)
					{
						if (it->data() && it->size())
						{
							if (EVP_EncryptUpdate(ctx, NULL, &len, (unsigned char*)(it->data()), static_cast<int>(it->size())) != 1)
								return 0;
						}
					}

					if (EVP_EncryptUpdate(ctx, static_cast<unsigned char*>(out), &len, static_cast<const unsigned char*>(data), static_cast<int>(data_len)) != 1
						|| len != static_cast<int>(data_len))
						return 0;

					if (EVP_EncryptFinal_ex(ctx, NULL, &len) != 1 || len)
						return 0;

					unsigned char* point = static_cast<unsigned char*>(out) + data_len;
					if (take_iv) {
						memcpy(point, iv, iv_len);
						point += iv_len;
					}

					if (take_tag)
					{
						if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_GET_TAG, e_tag_len, point) != 1)
							return 0;
					}

					return expected_out_len;
				}

				template <class Rng>
				inline size_t encrypt(
					const std::string& key, const std::string& iv,
					const void* data, size_t data_len,
					void* out, size_t out_len,
					const Rng& aad, bool take_iv, bool take_tag
				)
				{
					return encrypt((void*)key.data(), key.size(), (void*)iv.data(), iv.size(), data, data_len, out, out_len, aad, take_iv, take_tag);
				}
				
				template <class Rng>
				inline size_t encrypt(
					const std::string& KI, unsigned long long time,
					const void* data, size_t data_len,
					void* out, size_t out_len,
					const Rng& aad, bool take_tag
				)
				{
					if (KI.size() < e_key_code_len)
						return 0;

					std::string key(KI, 0, e_key_len);
					std::string iv = std::string(KI, e_key_len, 4);
					
					char* p = reinterpret_cast<char*>(&time);
					iv.append(std::string(p, sizeof(time)));
					return encrypt((void*)key.data(), key.size(), (void*)iv.data(), iv.size(), data, data_len, out, out_len, aad, false, take_tag);
				}

				inline size_t decrypt_out_len(size_t data_len, bool take_iv, bool take_tag)
				{
					size_t min_encrypt_out_len = encrypt_out_len(0, take_iv, take_tag);
					if (data_len <= min_encrypt_out_len)
						return 0;

					return data_len - min_encrypt_out_len;
				}

				template <typename Rng>
				inline size_t decrypt(
					const void* key, size_t key_len,
					const void* data, size_t data_len,
					const void* iv, size_t iv_len,
					const void* tag, size_t tag_len,
					void* out, size_t out_len,
					const Rng& aad
				)
				{
					size_t expected_out_len = decrypt_out_len(data_len, false, false);
					if (!expected_out_len)
						return 0;
					if (!key || key_len != e_key_len || !data || !out || out_len < expected_out_len || !iv || iv_len != e_iv_len)
						return 0;

					if (tag && tag_len != e_tag_len)
						return 0;

					EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
					if (!ctx)
						return 0;

					SL_SCOPE_EXIT{ EVP_CIPHER_CTX_free(ctx); };

					if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1)
						return 0;

					if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, e_iv_len, NULL) != 1)
						return 0;

					if (EVP_DecryptInit_ex(ctx, NULL, NULL, static_cast<const unsigned char*>(key), static_cast<const unsigned char*>(iv)) != 1)
						return 0;

					int len = 0;
					for (BOOST_AUTO(it, boost::begin(aad)); it != boost::end(aad); ++it)
					{
						if (it->data() && it->size())
						{
							if (EVP_DecryptUpdate(ctx, NULL, &len, (unsigned char*)(it->data()), static_cast<int>(it->size())) != 1)
								return 0;
						}
					}

					if (EVP_DecryptUpdate(ctx, static_cast<unsigned char*>(out), &len, static_cast<const unsigned char*>(data), static_cast<int>(expected_out_len)) != 1
						|| len != static_cast<int>(expected_out_len))
						return 0;

					if (tag != NULL)
					{
						if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_TAG, e_tag_len, const_cast<unsigned char*>(static_cast<const unsigned char*>(tag))) != 1)
							return 0;

						if (EVP_DecryptFinal_ex(ctx, NULL, &len) != 1 || len)
							return 0;
					}
					return expected_out_len;
				}

				template <typename Rng>
				inline size_t decrypt(
					const std::string& key,
					const void* data, size_t data_len,
					std::string& out,
					const Rng& aad
				)
				{
					size_t dec_data_len = decrypt_out_len(data_len, true, true);
					if (!dec_data_len)
						return 0;

					return  decrypt((void*)key.c_str(), key.size(), data, dec_data_len, (unsigned char*)data + dec_data_len, e_iv_len,
						(unsigned char*)data + dec_data_len + e_iv_len, e_tag_len, (void*)out.c_str(), out.size(), aad);
				}

				template <typename Rng>
				inline size_t decrypt(
					const std::string& key,
					const void* data, size_t data_len,
					void* out, size_t out_len,
					const Rng& aad
				)
				{
					size_t dec_data_len = decrypt_out_len(data_len, true, true);
					if (!dec_data_len)
						return 0;

					return  decrypt((void*)key.c_str(), key.size(), data, dec_data_len, (unsigned char*)data + dec_data_len, e_iv_len,
						(unsigned char*)data + dec_data_len + e_iv_len, e_tag_len, out, out_len, aad);
				}

				template <typename Rng>
				inline size_t decrypt(
					const std::string& key,
					const std::string& iv,
					const void* data, size_t data_len,
					void* out, size_t out_len,
					const Rng& aad, bool take_tag
				)
				{
					size_t dec_data_len = decrypt_out_len(data_len, false, take_tag);
					if (!dec_data_len)
						return 0;

					unsigned char* tag = NULL;
					if (take_tag) tag = (unsigned char*)data + dec_data_len;
					return  decrypt((void*)key.c_str(), key.size(), data, dec_data_len, (void*)iv.c_str(), iv.size(),
						tag, e_tag_len, out, out_len, aad);
				}
				
				template <class Rng>
				inline size_t decrypt(
					const std::string& KI, unsigned long long time,
					const void* data, size_t data_len,
					void* out, size_t out_len,
					const Rng& aad, bool take_tag
				)
				{
					if (KI.size() < e_key_code_len)
						return 0;

					std::string key(KI, 0, e_key_len);
					std::string iv = std::string(KI, e_key_len, 4);
					
					char* p = reinterpret_cast<char*>(&time);
					iv.append(std::string(p, sizeof(time)));
					size_t dec_data_len = decrypt_out_len(data_len, false, take_tag);
					if (!dec_data_len)
						return 0;
					
					unsigned char* tag = NULL;
					if (take_tag) 
						tag = (unsigned char*)data + dec_data_len;
					return  decrypt((void*)key.c_str(), key.size(), data, data_len, (void*)iv.data(), iv.size(),
						tag, e_tag_len, out, out_len, aad);
				}
			}

			namespace frame {
				namespace aes_cbc {
					enum {
						e_key_code_len = 40,
						e_fix_key_len = 32,
						e_fixed_iv_len = 8
					};

					enum key_len_e : int {
						e_128_key_len = 16,
						e_256_key_len = 32,
					};

					class aes_cbc_obj {

					private:
						EVP_CIPHER_CTX* _ctx{};
						std::string _fixed_iv;

					public:
						aes_cbc_obj(std::string& KI, key_len_e key_len, int enc)
						{
							if (KI.size() < e_key_code_len)
								return;

							if (key_len != e_128_key_len && key_len != e_256_key_len)
								return;

							std::string key(KI, 0, e_fix_key_len);
							_fixed_iv = std::string(KI, e_fix_key_len, e_fixed_iv_len);
							key.resize((size_t)key_len);

							_ctx = EVP_CIPHER_CTX_new();
							if (!_ctx) return;

							if (!EVP_CipherInit_ex(_ctx, (key_len == e_128_key_len) ? EVP_aes_128_cbc() : EVP_aes_256_cbc(), NULL, NULL, NULL, enc)) {
								EVP_CIPHER_CTX_free(_ctx);
								_ctx = NULL;
								return;
							}

							if (!EVP_CipherInit_ex(_ctx, NULL, NULL, (unsigned char*)key.c_str(), NULL, -1)) {
								EVP_CIPHER_CTX_free(_ctx);
								_ctx = NULL;
								return;
							}

							EVP_CIPHER_CTX_set_padding(_ctx, 0);
						}

						~aes_cbc_obj()
						{
							if (_ctx)
								EVP_CIPHER_CTX_free(_ctx);
						}

						bool crypto(const void* data, size_t data_len, void* out, unsigned long long time)
						{
							if (!_ctx || !data || !out || data_len == 0 || time == 0) return false;

							if (data_len & 0xF) return false;

							char* p = reinterpret_cast<char*>(&time);
							_fixed_iv.resize(e_fixed_iv_len);
							_fixed_iv.append(std::string(p, sizeof(time)));
							if (!EVP_CipherInit_ex(_ctx, NULL, NULL, NULL, (unsigned char*)_fixed_iv.c_str(), -1)) {
								return false;
							}

							int out_len{}, tmpflen{};
							if (!EVP_CipherUpdate(_ctx, static_cast<unsigned char*>(out), &out_len, static_cast<const unsigned char*>(data),
								static_cast<int>(data_len)) || (out_len != static_cast<int>(data_len))) {
								return false;
							}

							if (!EVP_CipherFinal_ex(_ctx, static_cast<unsigned char*>(out), &tmpflen) || tmpflen != 0) {
								return false;
							}

							return true;
						}
					};
				}
			}
		}
	}
}
