#pragma once
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <sl/nodiscard.h>
#include <sl/scope_exit.h>

#include <string>

namespace sl {

namespace crypto {

class evp_pkey {
 public:
  ~evp_pkey() {
    if (_key) EVP_PKEY_free(_key);
  };

  SL_NODISCARD bool gen(int id) {
    auto pctx = EVP_PKEY_CTX_new_id(id, NULL);
    if (!pctx) return false;

    SL_SCOPE_EXIT { EVP_PKEY_CTX_free(pctx); };

    return (EVP_PKEY_keygen_init(pctx) > 0 && EVP_PKEY_keygen(pctx, &_key) > 0);
  }

  SL_NODISCARD bool gen_from_public_key(const std::string& data, int id) {
    if (data.empty()) return false;

    _key = EVP_PKEY_new_raw_public_key(id, NULL, (unsigned char*)data.c_str(),
                                       data.size());
    return (_key != NULL);
  }

  SL_NODISCARD bool gen_from_private_key(const std::string& data, int id) {
    if (data.empty()) return false;

    _key = EVP_PKEY_new_raw_private_key(id, NULL, (unsigned char*)data.c_str(),
                                        data.size());
    return (_key != NULL);
  }

  SL_NODISCARD bool get_raw_public_key(std::string& data) {
    if (_key == NULL) return false;

    size_t len{};
    if (EVP_PKEY_get_raw_public_key(_key, NULL, &len) == 0) return false;

    data.resize(len);
    return (EVP_PKEY_get_raw_public_key(_key, (unsigned char*)data.data(),
                                        &len) != 0);
  }

  SL_NODISCARD bool get_raw_private_key(std::string& data) {
    if (_key == NULL) return false;

    size_t len{};
    if (EVP_PKEY_get_raw_private_key(_key, NULL, &len) == 0) return false;

    data.resize(len);
    return (EVP_PKEY_get_raw_private_key(_key, (unsigned char*)data.data(),
                                         &len) != 0);
  }

  int evp_pkey_id() {
    if (_key == NULL) return 0;

    return EVP_PKEY_id(_key);
  }

  SL_NODISCARD bool oneshot_sign(const std::string& data,
                                 std::string& signed_data) {
    if (_key == NULL) return false;

    auto ctx = EVP_MD_CTX_new();
    if (ctx == NULL) return false;

    SL_SCOPE_EXIT { EVP_MD_CTX_free(ctx); };

    if (!EVP_DigestSignInit(ctx, NULL, NULL, NULL, _key)) return false;

    size_t signed_size{};
    if (!EVP_DigestSign(ctx, NULL, &signed_size, (unsigned char*)data.c_str(),
                        data.size()))
      return false;

    signed_data.resize(signed_size);
    return (EVP_DigestSign(ctx, (unsigned char*)signed_data.data(),
                           &signed_size, (unsigned char*)data.c_str(),
                           data.size()) != 0);
  }

  SL_NODISCARD bool oneshot_verify(const std::string& signed_data,
                                   const std::string& data) {
    if (_key == NULL) return false;

    auto ctx = EVP_MD_CTX_new();
    if (ctx == NULL) return false;

    SL_SCOPE_EXIT { EVP_MD_CTX_free(ctx); };

    if (!EVP_DigestVerifyInit(ctx, NULL, NULL, NULL, _key)) return false;

    return EVP_DigestVerify(ctx, (unsigned char*)signed_data.c_str(),
                            signed_data.size(), (unsigned char*)data.c_str(),
                            data.size()) > 0;
  }

  SL_NODISCARD bool derive(const std::string& pubkey, int id,
                           std::string& secret) {
    if (_key == NULL) return false;

    if (id != evp_pkey_id()) return false;

    EVP_PKEY* public_key = EVP_PKEY_new_raw_public_key(
        id, NULL, (unsigned char*)pubkey.c_str(), pubkey.size());
    if (public_key == NULL) return false;
    SL_SCOPE_EXIT { EVP_PKEY_free(public_key); };

    auto pctx = EVP_PKEY_CTX_new(_key, NULL);
    if (pctx == NULL) return false;
    SL_SCOPE_EXIT { EVP_PKEY_CTX_free(pctx); };

    size_t pmslen{};
    if (EVP_PKEY_derive_init(pctx) <= 0 ||
        EVP_PKEY_derive_set_peer(pctx, public_key) <= 0 ||
        EVP_PKEY_derive(pctx, NULL, &pmslen) <= 0) {
      return false;
    }

    secret.resize(pmslen);

    return EVP_PKEY_derive(pctx, (unsigned char*)secret.c_str(), &pmslen) > 0;
  }

 private:
  EVP_PKEY* _key{};
};

}  // namespace crypto
}  // namespace sl
