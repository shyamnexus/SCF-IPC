#pragma once
#include <sl/crypto/algo.h>
#include <sl/crypto/evp_pkey.h>
#include <sl/crypto/hkdf.h>
#include <sl/crypto/key_codec.h>
#include <sl/nodiscard.h>
#include <sl/scope_exit.h>

#include <string>

namespace sl {

namespace crypto {

class exchange {
  enum { e_key_len = 32, e_iv_len = 12, e_secret_len = 64 };

 public:
  SL_CRYPTO_METHOD_TABLE('0', (X25519, EVP_PKEY_X25519))

  SL_NODISCARD bool gen(int algo) { return _key.gen(get_evp_id(algo)); }

  SL_NODISCARD bool get_raw_public_key(std::string& data, bool is_base64) {
    sl::crypto::key_codec::raw_data raw;
    if (!_key.get_raw_public_key(raw.key)) return false;
    raw.algo = get_algo_type(_key.evp_pkey_id());
    return sl::crypto::key_codec::encode_key(raw, data, is_base64);
  }

  SL_NODISCARD bool derive_key_iv(const std::string& peer_pubkey,
                                  std::string& key, std::string& iv) {
    std::string secret;
    if (!derive(peer_pubkey, secret)) return false;

    std::string label = "key";
    key.resize(e_key_len);
    if (!sl::crypto::evp_hkdf::hkdf_expand(secret, label, key, NULL)) {
      return false;
    }

    label = "iv";
    iv.resize(e_iv_len);
    if (!sl::crypto::evp_hkdf::hkdf_expand(secret, label, iv, NULL)) {
      return false;
    }

    return true;
  }

 private:
  SL_NODISCARD bool derive(const std::string& peer_pubkey,
                           std::string& secret) {
    sl::crypto::key_codec::raw_data raw;
    if (!sl::crypto::key_codec::decode_key(peer_pubkey, raw)) return false;

    return _key.derive(raw.key, get_evp_id(raw.algo), secret);
  }

  evp_pkey _key{};
};
}  // namespace crypto
}  // namespace sl