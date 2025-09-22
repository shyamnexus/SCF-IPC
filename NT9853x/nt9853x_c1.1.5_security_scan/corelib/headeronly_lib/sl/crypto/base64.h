#pragma once

#include <sl/ccp/buffer.h>
#include <sl/nodiscard.h>

#include <cstddef>
#include <cstdint>

namespace sl {

namespace crypto {

namespace base64 {

SL_NODISCARD inline std::size_t encoded_size(std::size_t size) noexcept {
  return (size + 2) / 3 << 2;
}

SL_NODISCARD inline bool encode(const void* src, std::size_t src_size,
                                void* dst, std::size_t dst_size) noexcept {
  if (!src_size) return true;

  if (!src || !dst || dst_size < sl::crypto::base64::encoded_size(src_size))
    return false;

  static const char* c_map =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
      "abcdefghijklmnopqrstuvwxyz"
      "0123456789"
      "+/";

  auto s = (const unsigned char*)src;
  auto d = (char*)dst;
  std::uint32_t v;

  for (; src_size > 2; src_size -= 3, s += 3) {
    v = (std::uint32_t)s[0] << 16 | (std::uint32_t)s[1] << 8 | s[2];
    *(d++) = c_map[v >> 18];
    *(d++) = c_map[v >> 12 & 63];
    *(d++) = c_map[v >> 6 & 63];
    *(d++) = c_map[v & 63];
  }

  if (src_size) {
    v = (std::uint32_t)s[0] << 16;
    if (src_size == 2) v |= (std::uint32_t)s[1] << 8;

    *(d++) = c_map[v >> 18];
    *(d++) = c_map[v >> 12 & 63];
    *(d++) = src_size == 2 ? c_map[v >> 6 & 63] : '=';
    *(d++) = '=';
  }

  return true;
}

template <class Src, class = sl::ccp::require_const_buffer<Src>>
SL_NODISCARD inline bool encode(Src&& src, void* dst,
                                std::size_t dst_size) noexcept {
  return sl::crypto::base64::encode(src.data(), src.size(), dst, dst_size);
}

template <class Dst, class = sl::ccp::require_resizable_buffer<Dst>>
SL_NODISCARD inline bool encode(const void* src, std::size_t src_size,
                                Dst&& dst) noexcept {
  dst.resize(sl::crypto::base64::encoded_size(src_size));
  return sl::crypto::base64::encode(src, src_size, (void*)dst.data(),
                                    dst.size());
}

template <class Src, class Dst, class = sl::ccp::require_const_buffer<Src>,
          class = sl::ccp::require_resizable_buffer<Dst>>
SL_NODISCARD inline bool encode(Src&& src, Dst&& dst) noexcept {
  dst.resize(sl::crypto::base64::encoded_size(src.size()));
  return sl::crypto::base64::encode(src.data(), src.size(), (void*)dst.data(),
                                    dst.size());
}

SL_NODISCARD inline std::size_t decoded_size(const void* data,
                                             std::size_t size) noexcept {
  if (!data || !size || size & 3) return 0;

  const char* p = (const char*)data + size - 1;
  std::size_t ret = (size >> 2) * 3;
  if (*p == '=') {
    --ret;
    if (*(--p) == '=') --ret;
  }

  return ret;
}

SL_NODISCARD inline bool decode(const void* src, std::size_t src_size,
                                void* dst, std::size_t dst_size) noexcept {
  if (!src_size) return true;

  if (!src || !dst || src_size & 3) return false;

  auto size = sl::crypto::base64::decoded_size(src, src_size);
  if (dst_size < size) return false;

  static const signed char c_map[] = {
      -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
      -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
      -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 62, -1, -1, -1, 63,
      52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, 0,  -1, -1,
      -1, 0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14,
      15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, -1, -1, -1, -1, -1,
      -1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
      41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, -1, -1, -1, -1, -1};

  auto s = (const signed char*)src;
  auto d = (unsigned char*)dst;

  do {
    std::uint32_t v;
    signed char t = *(s++);
    if (t < 0 || (t = c_map[t]) < 0) return false;
    v = (std::uint32_t)t << 18;

    t = *(s++);
    if (t < 0 || (t = c_map[t]) < 0) return false;
    v |= (std::uint32_t)t << 12;

    t = *(s++);
    if (t < 0 || (t = c_map[t]) < 0) return false;
    v |= (std::uint32_t)t << 6;

    t = *(s++);
    if (t < 0 || (t = c_map[t]) < 0) return false;
    v |= (std::uint32_t)t;

    *(d++) = (unsigned char)(v >> 16);
    if (--size == 0) break;
    *(d++) = (unsigned char)(v >> 8);
    if (--size == 0) break;
    *(d++) = (unsigned char)v;

  } while (--size);

  return true;
}

template <class Src, class = sl::ccp::require_const_buffer<Src>>
SL_NODISCARD inline bool decode(Src&& src, void* dst,
                                std::size_t dst_size) noexcept {
  return sl::crypto::base64::decode(src.data(), src.size(), dst, dst_size);
}

template <class Dst, class = sl::ccp::require_resizable_buffer<Dst>>
SL_NODISCARD inline bool decode(const void* src, std::size_t src_size,
                                Dst&& dst) noexcept {
  dst.resize(sl::crypto::base64::decoded_size(src, src_size));
  return sl::crypto::base64::decode(src, src_size, (void*)dst.data(),
                                    dst.size());
}

template <class Src, class Dst, class = sl::ccp::require_const_buffer<Src>,
          class = sl::ccp::require_resizable_buffer<Dst>>
SL_NODISCARD inline bool decode(Src&& src, Dst&& dst) noexcept {
  dst.resize(sl::crypto::base64::decoded_size(src.data(), src.size()));
  return sl::crypto::base64::decode(src.data(), src.size(), (void*)dst.data(),
                                    dst.size());
}

}  // namespace base64

}  // namespace crypto

}  // namespace sl