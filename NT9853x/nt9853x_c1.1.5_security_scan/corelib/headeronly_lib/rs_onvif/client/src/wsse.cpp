#include "wsse.h"
#include <hl/crypto/aes_256_gcm.h>
#include <hl/crypto/hex.h>
#include <sl/crypto/base64.h>
#include <sys/timeb.h>

Wsse_s::Wsse_s(std::string _user, std::string password, time_t timeDiff, std::string _interface)
{
  user = _user;
  pass = password;
  diff = timeDiff;

  struct timeb timeSeed;
  ftime(&timeSeed);
  nonce = _interface + std::to_string(timeSeed.time * 1000 + timeSeed.millitm);
}

void Wsse_s::set_user(std::string _user)
{
  user = _user;
}

void Wsse_s::set_pass(std::string password)
{
  pass = password;
}

void Wsse_s::set_time(time_t timeDiff)
{
  diff = timeDiff;
}

std::string Wsse_s::generate_timestamp(void)
{
  time_t now;
  // ISO-8601 timestamps are 20 chars in length.
  char buf[21];

  // Current time.
  time(&now);
  now -= diff;

  // Get timestamp in ISO-8601 format.
  strftime(buf, sizeof(buf), "%FT%TZ", gmtime(&now));

  timestamp = std::string(buf);
  return timestamp;
}

std::string Wsse_s::get_header(bool reset, const std::string profile)
{
  std::string header;

  // Generate bits if required.
  generate_parts(reset);

  // Build header string in the format WSSE expects.
  header = profile +
           " Username=\"" + user + "\"," +
           " PasswordDigest=\"" + digest + "\"," +
           " Created=\"" + timestamp + "\"," +
           " Nonce=\"" + nonce_encoded + "\"";

  return header;
}

void Wsse_s::generate_parts(bool reset)
{
  if (timestamp.empty() || reset)
  {
    generate_timestamp();
  }
  if (nonce_encoded.empty() || reset)
  {
    if (!sl::crypto::base64::encode(nonce, nonce_encoded))
    {
      std::cout << __func__ << " " << __LINE__ << " base64 encode error!" << std::endl;
    }
  }
  if (digest.empty() || reset)
  {
    if (!sl::crypto::base64::encode(sha1_encode(nonce + timestamp + pass), digest))
    {
      std::cout << __func__ << " " << __LINE__ << " base64 encode error!" << std::endl;
    }
  }
}

std::string Wsse_s::sha1_encode(const std::string &data, bool binary)
{
  std::string encoded;
  unsigned char digest[SHA_DIGEST_LENGTH + 1];
  char md_string[SHA_DIGEST_LENGTH * 2 + 1];
  // Hash input data.
  SHA1((unsigned char *)data.c_str(), data.size(), digest);
  digest[SHA_DIGEST_LENGTH] = 0;

  // Convert encoded binary string back into a normal string if required.
  if (!binary)
  {
    for (int i = 0; i < SHA_DIGEST_LENGTH; ++i)
    {
      sprintf((char *)&(md_string[i * 2]), "%02x", (unsigned int)digest[i]);
    }

    // Cast to string.
    encoded = std::string(md_string);
  }
  else
  {
    encoded = std::string((char *)digest);
  }

  return encoded;
}
