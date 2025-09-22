#include <openssl/evp.h>
#include <openssl/sha.h>
#include <vector>
#include <string>
#include <fstream>
#include <sl/scope_exit.h>

enum
{
	e_iv_len = 12,
	e_tag_len = 16,
	e_key_len = 32
};

inline size_t decrypt_out_len(size_t data_len)
{
	size_t min_encrypt_out_len = e_iv_len + e_tag_len;
	if (data_len <= min_encrypt_out_len)
		return 0;
	return data_len - min_encrypt_out_len;
}


inline size_t upgrade_decrypt(
	std::string in_path, std::string out_path,
	size_t start_pos, size_t read_len,
	unsigned char* mem_ptr, size_t mem_len,
	const void* key, size_t key_len
)
{
	if (in_path.empty() || out_path.empty() || !key || key_len != e_key_len)
		return 0;

	std::ifstream in_file;
	in_file.open(in_path, std::ios::in | std::ios::binary);
	std::ofstream out_file;
	out_file.open(out_path, std::ios::out | std::ios::binary);
	if (!in_file.is_open() || !out_file.is_open())
		return 0;
	
	EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();

	SL_SCOPE_EXIT{ in_file.close(); out_file.close(); EVP_CIPHER_CTX_free(ctx); };

	size_t data_len{};

	if (read_len > 0)
		data_len = read_len;
	else if (0 == read_len)
	{
		in_file.seekg(0, std::ios::end);
		data_len = in_file.tellg();
		data_len -= start_pos;
	}
	else
		return 0;

	std::string iv(e_iv_len, 0);
	std::string tag(e_tag_len, 0);
	
	in_file.seekg(start_pos + data_len, std::ios::beg);
	in_file.seekg(- e_iv_len - e_tag_len, std::ios::cur);
	if (!in_file.read((char*)iv.c_str(), e_iv_len))
		return 0;
	if (!in_file.read((char*)tag.c_str(), e_tag_len))
		return 0;

	in_file.seekg(start_pos, std::ios::beg);
	size_t expected_out_len = decrypt_out_len(data_len);
	if (!expected_out_len)
		return 0;

	data_len = expected_out_len;
	
	if (!ctx)
		return 0;

	if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1)
		return 0;

	if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, e_iv_len, NULL) != 1)
		return 0;

	if (EVP_DecryptInit_ex(ctx, NULL, NULL, static_cast<const unsigned char*>(key), (const unsigned char*)iv.c_str()) != 1)
		return 0;

	int len{};

	for (;; data_len -= mem_len)
	{
		if (data_len < mem_len)
		{
			if (!in_file.read((char*)mem_ptr, data_len))
				return 0;

			break;
		}

		if (!in_file.read((char*)mem_ptr, mem_len))
			return 0;

		if (EVP_DecryptUpdate(ctx, static_cast<unsigned char*>(mem_ptr), &len,
			static_cast<const unsigned char*>(mem_ptr), static_cast<int>(mem_len)) != 1)
			return 0;

		if (!out_file.write((const char*)mem_ptr, len))
			return 0;
	}

	if (EVP_DecryptUpdate(ctx, static_cast<unsigned char*>(mem_ptr), &len,
		static_cast<const unsigned char*>(mem_ptr), static_cast<int>(data_len)) != 1)
		return 0;

	if (!out_file.write((const char*)mem_ptr, len))
		return 0;

	if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_TAG, e_tag_len, (char*)tag.c_str()) != 1)
		return 0;

	if (EVP_DecryptFinal_ex(ctx, NULL, &len) != 1 || len)
		return 0;

	return expected_out_len;
}


inline bool one_step_sha256(std::string in_path,
	size_t len, size_t start_pos, size_t total_len, unsigned char* md)
{
	SHA256_CTX* sc = new SHA256_CTX();
	std::ifstream in_file;
	in_file.open(in_path, std::ios::in | std::ios::binary);
	if (!in_file.is_open())
		return false;

	char* enc_buff = new char[len];
	if (0 == total_len)
	{
		in_file.seekg(0, std::ios::end);
		total_len = in_file.tellg();
		total_len -= start_pos;
	}

	in_file.seekg(start_pos, std::ios::beg);
	SL_SCOPE_EXIT{ delete enc_buff; delete sc; in_file.close(); };

	if (!SHA256_Init(sc))
		return false;

	for (unsigned int i = len; i <= total_len; i += len)
	{
		if (!in_file.read(enc_buff, len))
			return false;

		if (!SHA256_Update(sc, enc_buff, len))
			return false;
	}

	if (!in_file.read(enc_buff, total_len % len))
		return false;

	if (!SHA256_Update(sc, enc_buff, total_len % len))
		return false;

	if (!SHA256_Final(md, sc))
		return false;

	return true;
}