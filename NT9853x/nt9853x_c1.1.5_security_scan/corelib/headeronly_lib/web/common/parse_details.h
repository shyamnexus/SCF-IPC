#pragma once
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <boost/typeof/typeof.hpp>
#include <boost/function.hpp>
#include <boost/format.hpp>
#include <openssl/evp.h>
#include <openssl/sha.h>

#ifndef _WIN32
#include <securec/securec.h>
#endif

namespace parse_details
{
	enum rfc_ver
	{
		rfc2069,
		rfc2617,
		rfc7616_sha256_only
	};

	enum protocol
	{
		http,
		rtsp,
		onvif,
		http_no_session
	};

	typedef unsigned char uchar;
	typedef std::unordered_map<std::string, std::string> str_map;
	static const std::string realm = "device";
	struct char_type
	{
		enum { CHAR_TYPE_DELIMITER = 0x1 };
		unsigned char _char_type[256];
		char_type() {
#ifndef _WIN32
			memset_s(_char_type, 256, 0, 256);
#else
			memset(_char_type, 0, 256);
#endif
			_char_type['\"'] = CHAR_TYPE_DELIMITER;
			_char_type['('] = CHAR_TYPE_DELIMITER;
			_char_type[')'] = CHAR_TYPE_DELIMITER;
			_char_type[','] = CHAR_TYPE_DELIMITER;
			_char_type['/'] = CHAR_TYPE_DELIMITER;
			_char_type[':'] = CHAR_TYPE_DELIMITER;
			_char_type[';'] = CHAR_TYPE_DELIMITER;
			_char_type['<'] = CHAR_TYPE_DELIMITER;
			_char_type['='] = CHAR_TYPE_DELIMITER;
			_char_type['>'] = CHAR_TYPE_DELIMITER;
			_char_type['?'] = CHAR_TYPE_DELIMITER;
			_char_type['@'] = CHAR_TYPE_DELIMITER;
			_char_type['['] = CHAR_TYPE_DELIMITER;
			_char_type['\\'] = CHAR_TYPE_DELIMITER;
			_char_type[']'] = CHAR_TYPE_DELIMITER;
			_char_type['{'] = CHAR_TYPE_DELIMITER;
			_char_type['}'] = CHAR_TYPE_DELIMITER;
		}

		bool is_vchar(char c)
		{
			return c == 0x9 || (c >= 0x20 && c <= 0x7e);
		}

		bool is_delimiter(uchar c)
		{
			return _char_type[c] & CHAR_TYPE_DELIMITER;
		}

		bool is_token_char(char c)
		{
			return is_vchar(c) && (!is_delimiter(c));
		}

		bool is_whitespace(char c)
		{
			return c == 0x20 || c == 0x9;
		}
	};

	inline bool parse(const char* challege, str_map  &digest_material)
	{
		const char *tok;
		struct char_type CT;
		std::string key, value;
		key.reserve(64);
		value.reserve(64);

		tok = challege;
		while (*tok) {
			key.clear();
			value.clear();
			while (CT.is_whitespace(*tok)) {
				tok++;
			}
			while (!CT.is_whitespace(*tok) && *tok != '=') {
				if (!CT.is_token_char((uchar)*tok))
					goto parsefailed;
				key.push_back(*tok);
				tok++;
			}
			while (CT.is_whitespace(*tok)) {
				tok++;
			}
			if (*tok != '=')
				goto parsefailed;			
			else
				tok++;
			while (CT.is_whitespace(*tok)) {
				tok++;
			}
			if (*tok == '\"') {
				tok++;
				while (*tok != '\"' && *tok != '\0') {
					if (!CT.is_vchar(*tok))
						goto parsefailed;
					if (*tok == '\\')
						tok++;
					value.push_back(*tok++);
				}
				if (*tok == '\0')
					goto parsefailed;
				tok++;
			}
			else {
				while (*tok != ',' && *tok != '\0') {
					if (!CT.is_token_char((uchar)*tok))
						goto parsefailed;
					value.push_back(*tok);
					tok++;
				}
			}
			while (CT.is_whitespace(*tok)) {
				tok++;
			}
			if (*tok == ',')
				tok++;
			else if (*tok != '\0')
				goto parsefailed;

 			//std::cout << key << ":" << value << std::endl;
			if (key.size() <= 0 || key.size() > 1024 || value.size() < 0 || value.size() > 1024)
			{
				goto parsefailed;
			}
			digest_material[key] = value;
		}

		return 1;
	parsefailed:

		return 0;
	}

	inline std::string sha256(const std::string &data)
	{
		unsigned char resultT[SHA256_DIGEST_LENGTH] = { 0 };
		char buf[SHA256_DIGEST_LENGTH * 2 + 1] = { 0 };

		if (EVP_Digest(data.c_str(), data.size(), resultT, NULL, EVP_sha256(), NULL) == 0)
			return "";

		for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
			sprintf_s(buf + i * 2, sizeof(buf) - i * 2, "%02x", resultT[i]);

		return std::string(buf);
	}


	inline std::string md5(const std::string &data)
	{
		unsigned char resultT[16] = { 0 };
		char buf[16 * 2 + 1] = { 0 };

		if (EVP_Digest(data.c_str(), data.size(), resultT, NULL, EVP_md5(), NULL) == 0)
			return "";

		for (int i = 0; i < 16; i++)
			sprintf_s(buf + i * 2, sizeof(buf) - i * 2, "%02x", resultT[i]);

		return std::string(buf);
	}

	inline bool is_user_equal_2(parse_details::str_map& map, const std::string& dev_user)
	{
		map["device_name"] = dev_user;

		if (map["algorithm"] == "SHA-256")
			return map["username"] == sha256(dev_user + ":" + realm);
		else
			return map["username"] == md5(dev_user + ":" + realm);
	}

	inline std::string hash_username(str_map &digest_material)
	{
		std::string username = digest_material["username"];

		if (digest_material["userhash"] == "true")
		{
			std::string plain = digest_material["username"] + ":" + digest_material["realm"];

			if (digest_material["algorithm"] == "SHA-256")
				username = sha256(plain);
			else
				username = md5(plain);
		}

		return username;
	}

	typedef std::function<std::string(const std::string&)> hash_func;
	inline std::string gen_resp(const std::string &A1, const std::string &A2, str_map &digest_material, hash_func hash, rfc_ver version)
	{
		std::string response;

		if (version == rfc2069)
			response = hash(hash(A1) + ":" + digest_material["nonce"] + ":" + hash(A2));
		else
			response = hash(hash(A1) + ":" + digest_material["nonce"] + ":" + digest_material["nc"] + ":" \
				+ digest_material["cnonce"] + ":" + digest_material["qop"] + ":" + hash(A2));
		
		return response;
	}

}

