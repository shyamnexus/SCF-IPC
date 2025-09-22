#pragma once

#include <hl/crypto/aes_256_gcm.h>

namespace hl
{
	namespace crypto
	{
		namespace pwd
		{
			namespace __detail
			{
				enum
				{
					e_salt_len = 32
				};

				inline bool generate_root_key(
					const void *pwd, size_t pwd_len,
					const unsigned char* salt, size_t salt_len,
					unsigned char *root_key, size_t root_key_len
				)
				{
					int tmp_pwd_len = static_cast<int>(pwd_len);
					int tmp_salt_len = static_cast<int>(salt_len);
					int tmp_root_key_len = static_cast<int>(root_key_len);
					if (tmp_pwd_len < 0 || tmp_salt_len < 0 || tmp_root_key_len < 0)
						return false;

					int ret = PKCS5_PBKDF2_HMAC(
						static_cast<const char *>(pwd), tmp_pwd_len,
						salt, tmp_salt_len,
						10015, EVP_sha256(),
						tmp_root_key_len, root_key
					);

					return ret == 1;
				}
			}

			inline size_t encrypt_out_len(size_t data_len)
			{
				return aes_256_gcm::double_encrypt_out_len(data_len) + __detail::e_salt_len;
			}

			template <typename Rng>
			HL_ATTRIBUTE_NODISCARD inline size_t encrypt(
				const void *pwd, size_t pwd_len,
				const void *data, size_t data_len,
				void *out, size_t out_len,
				const Rng& aad
			)
			{
				size_t expected_out_len = encrypt_out_len(data_len);
				if (!pwd || !pwd_len || !data || !data_len || !out || out_len < expected_out_len)
					return 0;

				unsigned char *salt = static_cast<unsigned char *>(out)+ expected_out_len - __detail::e_salt_len;
				if (RAND_bytes(salt, __detail::e_salt_len) != 1)
					return 0;

				unsigned char root_key[aes_256_gcm::e_key_len];
				if (!__detail::generate_root_key(pwd, pwd_len, salt, __detail::e_salt_len, root_key, aes_256_gcm::e_key_len))
					return 0;

				if (!aes_256_gcm::double_encrypt(root_key, aes_256_gcm::e_key_len, data, data_len, out, out_len - __detail::e_salt_len, aad))
					return 0;

				std::fill(root_key, root_key + aes_256_gcm::e_key_len, static_cast<unsigned char>(0));
				return expected_out_len;
			}

			HL_ATTRIBUTE_NODISCARD inline size_t encrypt(
				const void *pwd, size_t pwd_len,
				const void *data, size_t data_len,
				void *out, size_t out_len
			)
			{
				return encrypt(pwd, pwd_len, data, data_len, out, out_len, std::vector<hl::buffer_view>());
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
				const void *pwd, size_t pwd_len,
				const void *data, size_t data_len,
				void *out, size_t out_len,
				const Rng& aad
			)
			{
				size_t expected_out_len = decrypt_out_len(data_len);
				if (!expected_out_len)
					return 0;
				if (!pwd || !pwd_len || !data || !out || out_len < expected_out_len)
					return 0;

				const unsigned char *salt = static_cast<const unsigned char *>(data) + data_len - __detail::e_salt_len;

				unsigned char root_key[aes_256_gcm::e_key_len];
				if (!__detail::generate_root_key(pwd, pwd_len, salt, __detail::e_salt_len, root_key, aes_256_gcm::e_key_len))
					return 0;

				if (!aes_256_gcm::double_decrypt(root_key, aes_256_gcm::e_key_len, data, data_len - __detail::e_salt_len, out, out_len, aad))
					return 0;

				std::fill(root_key, root_key + aes_256_gcm::e_key_len, static_cast<unsigned char>(0));

				return expected_out_len;
			}

			HL_ATTRIBUTE_NODISCARD inline size_t decrypt(
				const void *pwd, size_t pwd_len,
				const void *data, size_t data_len,
				void *out, size_t out_len
			)
			{
				return decrypt(pwd, pwd_len, data, data_len, out, out_len, std::vector<hl::buffer_view>());
			}
		}
	}
}