#pragma once
#include <sl/crypto/base64.h>
#include <sl/nodiscard.h>
#include <sl/scope_exit.h>

#include <string>
#include <string.h>
namespace sl {
namespace crypto {
namespace key_codec {
struct raw_data {
  signed char algo{};
  std::string key;
};

SL_NODISCARD inline bool encode_key(const raw_data& src, std::string& dst,
                             bool is_base) {
  if (src.key.empty()) return false;
  size_t enc_size = is_base ? sl::crypto::base64::encoded_size(src.key.size())
                            : src.key.size();
  dst.resize(enc_size + 1);
  signed char* p = (signed char*)&dst[0];
  *p = is_base ? src.algo : src.algo - 128;
  if (is_base) {
    return sl::crypto::base64::encode(src.key, &dst[1], enc_size);
  } else
    memcpy(&dst[1], src.key.c_str(), src.key.size());
  return true;
}

SL_NODISCARD inline bool decode_key(const std::string& src, raw_data& dst) {
  if (src.empty()) return false;
  
  signed char value = src[0];
  bool is_base = value > 0 ? true : false;
  dst.algo = value > 0 ? value : 128 + value;
  if (is_base)
    return sl::crypto::base64::decode(src.c_str() + 1, src.size() - 1, dst.key);
  else
    dst.key = src.substr(1);
  return true;
}

}  // namespace key_codec
}  // namespace crypto
}  // namespace sl