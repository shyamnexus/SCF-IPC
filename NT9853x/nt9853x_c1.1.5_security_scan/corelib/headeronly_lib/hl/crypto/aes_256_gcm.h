#pragma once

#include <hl/config.h>
#include <hl/smart_buffer.h>
#include <boost/range/begin.hpp>
#include <boost/range/end.hpp>
#include <boost/typeof/typeof.hpp>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <vector>

namespace hl
{
	namespace crypto
	{
		namespace aes_256_gcm
		{
			enum
			{
				e_key_len = 32
			};

			namespace __detail
			{
				enum
				{
					e_iv_len = 12,
					e_tag_len = 16
				};

				struct auto_free_ctx
				{
					EVP_CIPHER_CTX *ctx;

					auto_free_ctx()
					{
						ctx = EVP_CIPHER_CTX_new();
					}

					~auto_free_ctx()
					{
						if (ctx)
							EVP_CIPHER_CTX_free(ctx);
					}
				};
			}

			inline size_t encrypt_out_len(size_t data_len)
			{
				return data_len + __detail::e_iv_len + __detail::e_tag_len;
			}

			template <typename Rng>
			HL_ATTRIBUTE_NODISCARD inline size_t encrypt(
				const void *key, size_t key_len,
				const void *data, size_t data_len,
				void *out, size_t out_len,
				const Rng& aad
			)
			{
				size_t expected_out_len = encrypt_out_len(data_len);
				if (!key || key_len != e_key_len || !data || !data_len || !out || out_len < expected_out_len)
					return 0;

				__detail::auto_free_ctx afc;
				EVP_CIPHER_CTX *ctx = afc.ctx;
				if (!ctx)
					return 0;

				if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1)
					return 0;

				if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, __detail::e_iv_len, NULL) != 1)
					return 0;

				unsigned char *iv = static_cast<unsigned char *>(out) + data_len;;
				if (RAND_bytes(iv, __detail::e_iv_len) != 1)
					return 0;
				if (EVP_EncryptInit_ex(ctx, NULL, NULL, static_cast<const unsigned char *>(key), iv) != 1)
					return 0;

				int len = 0;
				for (BOOST_AUTO(it, boost::begin(aad)); it != boost::end(aad); ++it)
				{
					if (it->data() && it->size())
					{
						if (EVP_EncryptUpdate(ctx, NULL, &len, it->template data<unsigned char>(), static_cast<int>(it->size())) != 1)
							return 0;
					}
				}

				if (EVP_EncryptUpdate(ctx, static_cast<unsigned char *>(out), &len, static_cast<const unsigned char *>(data), static_cast<int>(data_len)) != 1
					|| len != static_cast<int>(data_len))
					return 0;

				if (EVP_EncryptFinal_ex(ctx, NULL, &len) != 1 || len)
					return 0;

				if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_GET_TAG, __detail::e_tag_len, iv + __detail::e_iv_len) != 1)
					return 0;

				return expected_out_len;
			}

			HL_ATTRIBUTE_NODISCARD inline size_t encrypt(
				const void *key, size_t key_len,
				const void *data, size_t data_len,
				void *out, size_t out_len
			)
			{
				return encrypt(key, key_len, data, data_len, out, out_len, std::vector<hl::buffer_view>());
			}

			inline size_t decrypt_out_len(size_t data_len)
			{
				size_t min_encrypt_out_len = encrypt_out_len(0);
				if (data_len <= min_encrypt_out_len)
					return 0;
				return data_len - min_encrypt_out_len;
			}

			template <typename Rng>
			HL_ATTRIBUTE_NODISCARD inline size_t decrypt(
				const void *key, size_t key_len,
				const void *data, size_t data_len,
				void *out, size_t out_len,
				const Rng& aad
			)
			{
				size_t expected_out_len = decrypt_out_len(data_len);
				if (!expected_out_len)
					return 0;
				if (!key || key_len != e_key_len || !data || !out || out_len < expected_out_len)
					return 0;

				__detail::auto_free_ctx afc;
				EVP_CIPHER_CTX *ctx = afc.ctx;
				if (!ctx)
					return 0;

				if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1)
					return 0;

				if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, __detail::e_iv_len, NULL) != 1)
					return 0;

				if (EVP_DecryptInit_ex(ctx, NULL, NULL, static_cast<const unsigned char *>(key), static_cast<const unsigned char *>(data) + expected_out_len) != 1)
					return 0;

				int len = 0;
				for (BOOST_AUTO(it, boost::begin(aad)); it != boost::end(aad); ++it)
				{
					if (it->data() && it->size())
					{
						if (EVP_DecryptUpdate(ctx, NULL, &len, it->template data<unsigned char>(), static_cast<int>(it->size())) != 1)
							return 0;
					}
				}

				if (EVP_DecryptUpdate(ctx, static_cast<unsigned char *>(out), &len, static_cast<const unsigned char *>(data), static_cast<int>(expected_out_len)) != 1
					|| len != static_cast<int>(expected_out_len))
					return 0;

				if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_TAG, __detail::e_tag_len, const_cast<unsigned char *>(static_cast<const unsigned char *>(data) + expected_out_len + __detail::e_iv_len)) != 1)
					return 0;

				if (EVP_DecryptFinal_ex(ctx, NULL, &len) != 1 || len)
					return 0;

				return expected_out_len;
			}

			HL_ATTRIBUTE_NODISCARD inline size_t decrypt(
				const void *key, size_t key_len,
				const void *data, size_t data_len,
				void *out, size_t out_len
			)
			{
				return decrypt(key, key_len, data, data_len, out, out_len, std::vector<hl::buffer_view>());
			}

			inline size_t double_encrypt_out_len(size_t data_len)
			{
				return encrypt_out_len(data_len) + encrypt_out_len(e_key_len);
			}

			template <typename Rng>
			HL_ATTRIBUTE_NODISCARD inline size_t double_encrypt(
				const void *root_key, size_t root_key_len,
				const void *data, size_t data_len,
				void *out, size_t out_len,
				const Rng& aad
			)
			{
				size_t expected_out_len = double_encrypt_out_len(data_len);
				if (!root_key || root_key_len != e_key_len || !data || !data_len || !out || out_len < expected_out_len)
					return 0;

				unsigned char work_key[e_key_len];
				if (RAND_bytes(work_key, e_key_len) != 1)
					return 0;

				size_t len = encrypt(work_key, e_key_len, data, data_len, out, out_len, aad);
				if (!len)
					return 0;

				if (!encrypt(root_key, root_key_len, work_key, e_key_len, static_cast<unsigned char *>(out) + len, out_len - len))
					return 0;

				std::fill(work_key, work_key + e_key_len, static_cast<unsigned char>(0));
				return expected_out_len;
			}

			HL_ATTRIBUTE_NODISCARD inline size_t double_encrypt(
				const void *root_key, size_t root_key_len,
				const void *data, size_t data_len,
				void *out, size_t out_len
			)
			{
				return double_encrypt(root_key, root_key_len, data, data_len, out, out_len, std::vector<hl::buffer_view>());
			}

			inline size_t double_decrypt_out_len(size_t data_len)
			{
				size_t min_double_encrypt_out_len = double_encrypt_out_len(0);
				if (data_len <= min_double_encrypt_out_len)
					return 0;
				return data_len - min_double_encrypt_out_len;
			}

			template <typename Rng>
			HL_ATTRIBUTE_NODISCARD inline size_t double_decrypt(
				const void *root_key, size_t root_key_len,
				const void *data, size_t data_len,
				void *out, size_t out_len,
				const Rng& aad
			)
			{
				size_t expected_out_len = double_decrypt_out_len(data_len);
				if (!expected_out_len)
					return 0;
				if (!root_key || root_key_len != e_key_len || !data || !out || out_len < expected_out_len)
					return 0;
				
				size_t work_key_data_len = encrypt_out_len(e_key_len);
				const void *work_key_data = static_cast<const unsigned char *>(data) + data_len - work_key_data_len;
				unsigned char work_key[e_key_len];
				if (!decrypt(root_key, root_key_len, work_key_data, work_key_data_len, work_key, e_key_len))
					return 0;

				if (!decrypt(work_key, e_key_len, data, data_len - work_key_data_len, out, out_len, aad))
					return 0;

				std::fill(work_key, work_key + e_key_len, static_cast<unsigned char>(0));
				return expected_out_len;
			}

			HL_ATTRIBUTE_NODISCARD inline size_t double_decrypt(
				const void *root_key, size_t root_key_len,
				const void *data, size_t data_len,
				void *out, size_t out_len
			)
			{
				return double_decrypt(root_key, root_key_len, data, data_len, out, out_len, std::vector<hl::buffer_view>());
			}
		}
	}
}