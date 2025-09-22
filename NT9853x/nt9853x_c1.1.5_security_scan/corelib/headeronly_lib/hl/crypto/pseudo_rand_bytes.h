#pragma once

namespace hl
{
	namespace crypto
	{
		void pseudo_rand_bytes(const void* rand_seed, size_t rand_seed_size, unsigned char* out_bytes, size_t out_bytes_size, bool EVP_sha = true);
	}
}