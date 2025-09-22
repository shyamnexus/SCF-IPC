#pragma once
#include <sl/crypto/algo.h>
#include <sl/crypto/evp_pkey.h>
#include <sl/crypto/key_codec.h>
#include <sl/nodiscard.h>
#include <sl/scope_exit.h>

#include <string>

namespace sl {
namespace crypto {
class signature {
 public:
  SL_CRYPTO_METHOD_TABLE('0', (ED25519, EVP_PKEY_ED25519))

  SL_NODISCARD bool gen(int algo) { return _key.gen(get_evp_id(algo)); }

  SL_NODISCARD bool gen_from_public_key(const std::string& data) {
    sl::crypto::key_codec::raw_data raw;
    if (sl::crypto::key_codec::decode_key(data, raw))
      return _key.gen_from_public_key(raw.key, get_evp_id(raw.algo));
    else
      return false;
  }

  SL_NODISCARD bool gen_from_private_key(const std::string& data) {
    sl::crypto::key_codec::raw_data raw;
    if (sl::crypto::key_codec::decode_key(data, raw))
      return _key.gen_from_private_key(raw.key, get_evp_id(raw.algo));
    else
      return false;
  }

  SL_NODISCARD bool get_raw_public_key(std::string& data, bool is_base64) {
    sl::crypto::key_codec::raw_data raw;
    if (!_key.get_raw_public_key(raw.key)) return false;

    raw.algo = get_algo_type(_key.evp_pkey_id());
    return sl::crypto::key_codec::encode_key(raw, data, is_base64);
  }

  SL_NODISCARD bool get_raw_private_key(std::string& data, bool is_base64) {
    sl::crypto::key_codec::raw_data raw;
    if (!_key.get_raw_private_key(raw.key)) return false;

    raw.algo = get_algo_type(_key.evp_pkey_id());
    return sl::crypto::key_codec::encode_key(raw, data, is_base64);
  }

  SL_NODISCARD bool sign(const std::string& data, std::string& signed_data) {
    return _key.oneshot_sign(data, signed_data);
  }

  SL_NODISCARD bool verify(const std::string& signed_data,
                           const std::string& data) {
    return _key.oneshot_verify(signed_data, data);
  }

 private:
  evp_pkey _key{};
};
}  // namespace crypto
}  // namespace sl