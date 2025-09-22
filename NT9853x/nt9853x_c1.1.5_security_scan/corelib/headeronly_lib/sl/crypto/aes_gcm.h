#pragma once
#include <sl/crypto/aes_256_gcm.h>

#include <sl/crypto/key_codec.h>
#include <sl/nodiscard.h>
#include <sl/scope_exit.h>

#include <string>

namespace sl {

namespace crypto {

namespace aes_gcm {

enum { BIT_256 = '0' };

SL_NODISCARD inline bool encrypt(int algo, const std::string& key,
                                 const std::string& iv, const std::string& data,
                                 std::string& out, bool is_base = false) {
  if (algo != BIT_256) return false;

  sl::crypto::key_codec::raw_data raw;
  raw.algo = algo;
  size_t size = sl::crypto::aes_256_gcm::encrypt_out_len(data.size());
  raw.key.resize(size);
  if (size != sl::crypto::aes_256_gcm::encrypt(key, iv, data, raw.key)) {
    return false;
  }

  return sl::crypto::key_codec::encode_key(raw, out, is_base);
}

SL_NODISCARD inline bool decrypt(std::string& key,
                                 const std::string& data, std::string& out) {
  sl::crypto::key_codec::raw_data raw;
  if (!sl::crypto::key_codec::decode_key(data, raw)) return false;

  if (raw.algo != BIT_256) return false;

  size_t size = sl::crypto::aes_256_gcm::decrypt_out_len(raw.key.size());
  out.resize(size);
  if (size != sl::crypto::aes_256_gcm::decrypt(key, raw.key, out)) {
    return false;
  }
  return true;
}

}  // namespace aes_gcm
}  // namespace crypto
}  // namespace sl