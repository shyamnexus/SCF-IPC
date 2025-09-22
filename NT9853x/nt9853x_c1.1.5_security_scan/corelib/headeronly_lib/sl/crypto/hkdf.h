#pragma once
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <sl/nodiscard.h>
#include <sl/scope_exit.h>

#include <string>

namespace sl {

namespace crypto {

namespace evp_hkdf {
SL_NODISCARD inline bool hkdf_expand(const std::string& secret,
                                              const std::string& label,
                                              std::string& out,
                                              size_t* out_len) {
  if (out.size() == 0) return false;

  const EVP_MD* md = EVP_sha256();
  size_t hashlen = EVP_MD_size(md);
  if (secret.size() < hashlen) return false;

  size_t outlen = out.size();
  size_t* len = (out_len) ? out_len : &outlen;

  auto pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_HKDF, NULL);
  if (pctx == NULL) return 0;

  SL_SCOPE_EXIT { EVP_PKEY_CTX_free(pctx); };

  std::string hkdflabel;
  hkdflabel.append("expand ");
  hkdflabel.append(label);

  return (EVP_PKEY_derive_init(pctx) > 0 &&
          EVP_PKEY_CTX_hkdf_mode(pctx, EVP_PKEY_HKDEF_MODE_EXPAND_ONLY) > 0 &&
          EVP_PKEY_CTX_set_hkdf_md(pctx, md) > 0 &&
          EVP_PKEY_CTX_set1_hkdf_key(pctx, (const unsigned char *)secret.c_str(), hashlen) > 0 &&
          EVP_PKEY_CTX_add1_hkdf_info(pctx, (const unsigned char *)hkdflabel.c_str(),
                                      hkdflabel.size()) > 0 &&
          EVP_PKEY_derive(pctx, (unsigned char*)out.c_str(), len) > 0);
}

SL_NODISCARD inline bool hkdf_extract(const std::string& insecret,
                                               const std::string& salt,
                                               std::string& out,
                                               size_t* out_len) {
  if (out.size() == 0) return false;

  const EVP_MD* md = EVP_sha256();
  size_t hashlen = EVP_MD_size(md);
  if (salt.size() < hashlen) return false;

  size_t outlen = out.size();
  size_t* len = (out_len) ? out_len : &outlen;
  auto pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_HKDF, NULL);

  if (pctx == NULL) return false;

  SL_SCOPE_EXIT { EVP_PKEY_CTX_free(pctx); };

  return (EVP_PKEY_derive_init(pctx) > 0 &&
          EVP_PKEY_CTX_hkdf_mode(pctx, EVP_PKEY_HKDEF_MODE_EXTRACT_ONLY) > 0 &&
          EVP_PKEY_CTX_set_hkdf_md(pctx, md) > 0 &&
          EVP_PKEY_CTX_set1_hkdf_key(pctx, (const unsigned char *)insecret.c_str(), insecret.size()) > 0 &&
          EVP_PKEY_CTX_set1_hkdf_salt(pctx, (const unsigned char *)salt.c_str(), hashlen) > 0 &&
          EVP_PKEY_derive(pctx, (unsigned char*)out.c_str(), len) > 0);
}
}  // namespace evp_hkdf

}  // namespace crypto
}  // namespace sl
