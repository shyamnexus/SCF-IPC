#pragma once
#include <sl/crypto/evp_pkey.h>
#include <sl/nodiscard.h>
#include <sl/scope_exit.h>

#include <string>

namespace sl {
namespace crypto {
class ed25519_signature {
 public:
  SL_NODISCARD bool gen() { return _key.gen(EVP_PKEY_ED25519); }

  SL_NODISCARD bool gen_from_public_key(const std::string& data) {
      return _key.gen_from_public_key(data, EVP_PKEY_ED25519);
  }

  SL_NODISCARD bool gen_from_private_key(const std::string& data) {
      return _key.gen_from_private_key(data, EVP_PKEY_ED25519);
  }

  SL_NODISCARD bool get_raw_public_key(std::string& data) {
    if (!_key.get_raw_public_key(data)) return false;
	
	return true;
  }

  SL_NODISCARD bool get_raw_private_key(std::string& data) {
    if (!_key.get_raw_private_key(data)) return false;

    return true;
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