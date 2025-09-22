#pragma once
#include<iostream>
#include<string>
#include <time.h>  
#include <algorithm> 
#include <stdlib.h>
#include <map>
#include <stdio.h>
#include<set>
#include<vector>
#include <list>
#include <hl/crypto/MD5.h>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <boost/typeof/typeof.hpp>
#include <hl/uuid_generator.h>
#include <array>
//#include <securec/securec.h>

namespace hl
{
	namespace crypto
	{
		typedef unsigned char uchar;
		const unsigned char CHAR_TYPE_DELIMITER = 0x1;
		struct char_type {
			std::array<unsigned char, 256> _char_type;
			//unsigned char _char_type[256];
			char_type() {
				//std::fill_n();
				//memset_s(_char_type, 256, 0, 256);
				_char_type.fill(0);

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

		inline char_type& CT()
		{
			static struct char_type _CT;
			return _CT;
		}

		inline bool parseDetails(const char* challege, std::map < std::string, std::string >& map_challengeDetails)
		{
			const char* tok;
			std::string key, value;
			key.reserve(64);
			value.reserve(64);

			tok = challege;
			while (*tok) {
				key.clear();
				value.clear();

				while (CT().is_whitespace(*tok)) {
					tok++;
				}
				while (!CT().is_whitespace(*tok) && *tok != '=') {
					if (!CT().is_token_char((unsigned char)*tok))
						return false;
					key.push_back(*tok);
					tok++;
				}


				while (CT().is_whitespace(*tok)) {
					tok++;
				}
				if (*tok != '=')
					return false;
				else
					tok++;
				while (CT().is_whitespace(*tok)) {
					tok++;
				}


				if (*tok == '\"') {
					tok++;
					while (*tok != '\"' && *tok != '\0') {
						if (!CT().is_vchar(*tok))
							return false;
						if (*tok == '\\')
							tok++;
						value.push_back(*tok++);
					}
					tok++;
				}
				else {
					while (*tok != ',' && *tok != '\0') {
						if (!CT().is_token_char((unsigned char)*tok))
							return false;
						value.push_back(*tok);
						tok++;
					}
				}

				/*
				gen user, response, oqaque, uri, realm, nonce, nc, cnonce, qop
				*/
				//std::cout << key << ":" << value << std::endl;
				map_challengeDetails.insert(std::make_pair(key, value));

				while (CT().is_whitespace(*tok)) {
					tok++;
				}

				if (*tok == ',')
					tok++;
				else
					if (*tok == ';')
						return true;
					else if (*tok != '\0')
						return false;			
			}
			return true;
		}

		inline void tolower(char str[])
		{
			int i = 0;
			int len = strlen(str);
			for (i = 0; i < len; i++)
				if (str[i] >= 'A' && str[i] <= 'Z')
					str[i] += ('a' - 'A');
		}


		inline void append_Details(std::string& output, const std::string& input, std::map < std::string, std::string >  map_challengeDetails)
		{
			std::map<std::string, std::string>::iterator l_it;
			l_it = map_challengeDetails.find(input);
			if (l_it != map_challengeDetails.end())
				output.append(l_it->second);
		}
		//A1=<user>:<realm>:<password>
		inline void Makeup_A1(std::string& A1, std::map < std::string, std::string >  map_challengeDetails)
		{
			A1.clear();
			append_Details(A1, "username", map_challengeDetails);
			A1.append(":");
			append_Details(A1, "realm", map_challengeDetails);
			A1.append(":");
			append_Details(A1, "pwd", map_challengeDetails);
		}
		//A2=<request-method>:<uri-directive-value>
		inline void Makeup_A2(std::string& A2, std::map < std::string, std::string >  map_challengeDetails)
		{
			A2.clear();
			append_Details(A2, "method", map_challengeDetails);
			A2.append(":");
			append_Details(A2, "uri", map_challengeDetails);
		}
		// sponse=MD5(MD5(A1):<nonce>:<nc>:<cnonce>:<qop>:MD5(A2))
		inline void Makeup_MD5Response(const std::string& A1, const std::string& A2, std::string& response, std::map < std::string, std::string >  map_challengeDetails, bool is_http = true)
		{
			std::string md5buf;
			md5buf = md5(A1);
			response.append(md5buf.c_str());
			response.append(":");

			append_Details(response, "nonce", map_challengeDetails);
			response.append(":");
			if (is_http)
			{
				append_Details(response, "nc", map_challengeDetails);
				response.append(":");
				append_Details(response, "cnonce", map_challengeDetails);
				response.append(":");
				append_Details(response, "qop", map_challengeDetails);
				response.append(":");
			}

			md5buf = md5(A2);
			response.append(md5buf.c_str());
			//std::cout<<response<<std::endl;
			response = md5(response);
			//std::cout<<response<<std::endl;
		}


		// static std::map <std::string, std::list< std::map< std::string, std::string > > > host_map;
		inline std::map <std::string, std::list< std::map< std::string, std::string > > >& host_map()
		{
			static std::map <std::string, std::list< std::map< std::string, std::string > > > _host_map;
			return _host_map;
		}

		inline void ModifyMap(const std::string& key, const std::string& value, std::map < std::string, std::string >& map_challengeDetails)
		{
			BOOST_AUTO(it, map_challengeDetails.find(key));
			if (it == map_challengeDetails.end())
				map_challengeDetails.insert(std::make_pair(key, value));
			else
			{
				it->second = value;
			}
		}

		inline void Modifylist(const std::string& host, const std::map<std::string, std::string>& map, std::map <std::string, std::list< std::map< std::string, std::string > > >& _host_map)
		{
			std::list<std::map<std::string, std::string> > list;
			BOOST_AUTO(it, _host_map.find(host));
			if (it == _host_map.end())
			{
				list.push_back(map);
				_host_map.insert(std::make_pair(host, list));
			}
			else
			{
				it->second.push_back(map);
			}
		}

		inline void append_challenge(std::string& output, const std::string& input, const std::map < std::string, std::string >& map_challengeDetails)
		{
			BOOST_AUTO(l_it, map_challengeDetails.find(input));
			if (l_it != map_challengeDetails.end())
			{
				output.append(input);
				output.append("=\"");
				output.append(l_it->second);
				output.append("\",");
			}
		}
		inline bool find_map(std::string& output, const char* input, const std::map<std::string, std::string>& map_challengeDetails)
		{
			BOOST_AUTO(j_it, map_challengeDetails.find(input));
			if (j_it != map_challengeDetails.end())
			{
				if (!strcmp(input, "uri"))
				{
					output = j_it->second;
				}
				else if (!strcmp(input, "rspauth"))
				{
					output = j_it->second;
					return 1;
				}
				else if (!strcmp(input, "stale"))
				{
					output = j_it->second;
					return 1;
				}
				else if (!strcmp(input, "nc"))
				{
					output = j_it->second;
					return 1;
				}
			}
			return 0;
		}
		inline void gencnonce(std::string& response, std::map < std::string, std::string >& map_challengeDetails)
		{
			std::string nc;
			std::string uuid = hl::uuid_generator::gen();
			response.append("cnonce=\"");
			response.append(uuid);
			response.append("\"");
			response.append(",");

			ModifyMap("cnonce", uuid, map_challengeDetails);
			if (find_map(nc, "nc", map_challengeDetails))
			{
				response.append("nc=");
				response.append(nc);
				response.append(",");
			}
			else
			{
				ModifyMap("nc", "00000001", map_challengeDetails);
				response.append("nc=00000001,");
			}
		}

		inline void genresponse(std::string& response, std::map < std::string, std::string >& map_challengeDetails, bool is_http = true)
		{
			std::string  A1, A2, cha_response;

			response.append("Digest ");
			append_challenge(response, "username", map_challengeDetails);
			append_challenge(response, "realm", map_challengeDetails);
			append_challenge(response, "nonce", map_challengeDetails);
			append_challenge(response, "uri", map_challengeDetails);
			if (is_http)
			{
				append_challenge(response, "qop", map_challengeDetails);
				gencnonce(response, map_challengeDetails);
			}
			Makeup_A1(A1, map_challengeDetails);
			Makeup_A2(A2, map_challengeDetails);
			Makeup_MD5Response(A1, A2, cha_response, map_challengeDetails, is_http);

			response.append("response=\"");
			response.append(cha_response);
			response.append("\"");
		}

		inline int challenge2auth(const char* challenge, const char* username, const char* pwd, const char* host, const char* uri, const char* method, std::string& response,
			std::map < std::string, std::string >& map_challengeDetails, bool is_http = true)
		{
			std::string stale;
			if (challenge != NULL && challenge[0] != 0)
			{
				ModifyMap("username", username, map_challengeDetails);
				ModifyMap("pwd", pwd, map_challengeDetails);
				ModifyMap("uri", uri, map_challengeDetails);
				ModifyMap("method", method, map_challengeDetails);

				const char* ptr = strstr(challenge, "Digest");
				if (ptr == NULL)
				{
					std::cout << "illegal param!!!!!!!!!!!!!!!!!!!!!" << __LINE__ << std::endl;
					return 0;
				}
				ptr += 6;
				if (parseDetails(ptr, map_challengeDetails))
				{
					if (find_map(stale, "stale", map_challengeDetails))
						if (!strcmp(stale.c_str(), "false"))
						{
							Modifylist(host, map_challengeDetails, host_map());
							return 2;
						}
					genresponse(response, map_challengeDetails, is_http);
				}
				else
				{
					std::cout << "illegal param!!!!!!!!!!!!!!!!!!!!!" << __LINE__ << std::endl;
					return 0;
				}
			}
			else
			{
				BOOST_AUTO(hmitr, host_map().find(host));
				if (hmitr != host_map().end())
				{
					ModifyMap("username", username, hmitr->second.front());
					ModifyMap("pwd", pwd, hmitr->second.front());
					ModifyMap("uri", uri, hmitr->second.front());
					ModifyMap("method", method, hmitr->second.front());
					genresponse(response, hmitr->second.front());
					map_challengeDetails = hmitr->second.front();
					hmitr->second.pop_front();
					if (hmitr->second.empty())
						host_map().erase(hmitr);
				}
				else
				{
					std::cout << "host not match" << std::endl;
					return 0;
				}
			}
			return 1;
		}

		//Authorization-Info:nextnonce="K10X48HMJET5w32VjQeh8Et9VrbO0UW0",qop="auth",rspauth="7e970d905849d0d52cc6526e400897a7",cnonce="K10X48HMJET5w32VjQeh8Et9VrbO0UW0"
		inline bool Auth_Info(const char* digest, const char* host, std::map < std::string, std::string >& map)
		{
			std::string A1, A2, response, rspauth;
			const char* ptr;

			if (!(ptr = strstr(digest, ":")))
				return 0;
			ptr++;
			if (parseDetails(ptr, map))
			{
				Makeup_A1(A1, map);
				find_map(A2, "uri", map);
				Makeup_MD5Response(A1, A2, response, map);
				if (find_map(rspauth, "rspauth", map))
					if (!strcmp(rspauth.c_str(), response.c_str()))
					{
						map.erase("rspauth");
						BOOST_AUTO(l_it, map.find("nc"));
						if (l_it != map.end())
							if (l_it->second != "00000020")
							{
								int a;
								char nc[9];
								sscanf_s(l_it->second.c_str(), "%x", &a);
								a++;
								sprintf_s(nc, sizeof(nc), "%08X", a);
								ModifyMap("nc", nc, map);
								Modifylist(host, map, host_map());
							}
						return 1;
					}
			}
			else
				std::cout << "illegal param!!!!!!!!!!!!!!!!!!!!!" << __LINE__ << std::endl;
			return 0;
		}
	}
}


