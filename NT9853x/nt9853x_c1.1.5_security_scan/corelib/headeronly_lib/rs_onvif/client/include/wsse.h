
#ifndef __wsse_cpp__wsse__
#define __wsse_cpp__wsse__

#include <iostream>
#include <string>
#include <ctime>

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/sha.h>

class Wsse_s
{
public:
  void set_user(std::string _user);

  void set_pass(std::string password);

  void set_time(time_t timeDiff);

  std::string get_pass(void) { return digest; }

  std::string get_nonce(void) { return nonce_encoded; }

  std::string get_created() { return timestamp; }

  /**
   * Generates and returns the value of the 'X-WSSE' authentication header.
   *
   * @param reset Whether or not to regenerate the nonce and timestamp values.
   * @param profile The token to provide as the 'profile' part of the header.
   *
   * @return The generated header value.
   */
  std::string get_header(bool reset = false, const std::string profile = "UsernameToken");

  /**
   * Generates all required parts for the header.
   *
   * @param reset Whether or not to regenerate cached values.
   */
  void generate_parts(bool reset = false);

  Wsse_s(std::string _user, std::string password, time_t timeDiff, std::string interface);

private:
  std::string nonce;
  std::string nonce_encoded;
  std::string timestamp;
  std::string digest;

  std::string user;
  std::string pass;
  time_t diff;

  /**
   * Gets the current time in ISO8601 timestamp format.
   *
   * @return The generated timestamp.
   */
  std::string generate_timestamp(void);

  /**
   * Encodes a std::string into a SHA1 hash.
   *
   * @param data The data to encode.
   * @param binary Whether or not to return the binary encoded hash or to
   * decode it prior to returning.
   *
   * @return The SHA1 hash.
   */
  std::string sha1_encode(const std::string &data, bool binary = true);
};
#endif /* defined(__wsse_cpp__wsse__) */