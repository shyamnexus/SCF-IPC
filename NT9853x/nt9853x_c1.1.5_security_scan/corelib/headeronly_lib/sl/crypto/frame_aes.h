#pragma once

#include <openssl/rand.h>
#include <openssl/evp.h>
#include <string>
#include <iostream>

namespace sl
{
	namespace crypto
	{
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
							static_cast<int>(data_len)) || (out_len != (int)data_len)) {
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
