#pragma once
#include <boost/asio/steady_timer.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/logic/tribool.hpp>
#include <hl/mutex.h>
#include <hl/strand.h>
#include <openssl/rand.h>
#include <web/common/parse_details.h>
#include <web/common/user_auth.h>

namespace digest_server 
{
	namespace detail
	{
		struct nonce_info_t
		{
			nonce_info_t() :tick(0), nc(-1) {}
			int tick, nc;

			bool check_nc(const std::string& nonceval, const char *ncval, int &retnc);
		};

		class nonce_manager : public hl::strand::cpu
		{
			boost::asio::steady_timer _timer;
			hl::mutex _mutex;
			std::map<std::string, nonce_info_t> nonceinfo_map;

			nonce_manager() : _timer(get_strand())
			{
				start_timer();
			}

			~nonce_manager() {}

			void start_timer()
			{
				_timer.expires_from_now(std::chrono::seconds(20));
				_timer.async_wait(HL_STRAND_BIND(&nonce_manager::on_timer, this));
			}

			void on_timer()
			{
				clear_nonce();
				start_timer();
			}

			void clear_nonce()
			{
				hl::mutex::scoped_lock lock(_mutex);

				for (BOOST_AUTO(Kter, nonceinfo_map.begin()); Kter != nonceinfo_map.end();)
				{
					Kter->second.tick += 1;
					if (Kter->second.tick >= 3)
						nonceinfo_map.erase(Kter++);
					else
						++Kter;
				}
			}

		public:
			bool generate_nonce(std::string &nonce)
			{
				hl::mutex::scoped_lock lock(_mutex);
				unsigned char buf[32] = { 0 };
				char result[32 * 2 + 1] = { 0 };

				if (nonceinfo_map.size() > 3000)
					return 0;

				if (RAND_bytes(buf, 32) == 1)
				{
					for (int i = 0; i < 32; i++)
						sprintf_s(result + i * 2, sizeof(result) - i * 2, "%02x", buf[i]);
					nonce =  result;
					nonce_info_t nonce_info;
					nonceinfo_map[nonce] = nonce_info;

					return 1;
				}
				else
				{
					std::cout << "RAND_bytes failed" << std::endl;
					return 0;
				}
			}

			bool nonce_not_stale(const parse_details::str_map &map, int &retnc)
			{
				hl::mutex::scoped_lock lock(_mutex);

				BOOST_AUTO(nonce, map.find("nonce"));
				if (nonce == map.end())
					return 0;

				BOOST_AUTO(nc, map.find("nc"));
				if (nc == map.end())
					return 0;

				BOOST_AUTO(nonceinfo, nonceinfo_map.find(nonce->second));
				if (nonceinfo != nonceinfo_map.end())
					return nonceinfo->second.check_nc(nonce->second, nc->second.c_str(), retnc);

				return 0;
			}

			static nonce_manager& instance()
			{
				static nonce_manager s_nonce_manager;
				return s_nonce_manager;
			}
		};

		inline bool nonce_info_t::check_nc(const std::string& nonceval, const char *ncval, int &retnc)
		{
			int a;

			if (sscanf_s(ncval, "%x", &a) != 1)
				return 0;

			if (a > 32 || a <= 0)
				return 0;

			if (nc >> (a - 1)&(int)0x01)
			{
				nc &= ~(1 << (a - 1));
				if (nc == 0)
					retnc = nc;
				else
					tick = 0;

				return 1;
			}

			return 0;
		}

		class user_hash
		{
			hl::mutex _mutex;
			bool need_user_hash {true};
			user_hash()
			{

			}
		public:
			static user_hash& instance()
			{
				static user_hash s_user_hash;
				return s_user_hash;
			}

			void set_user_hash(bool need)
			{
				hl::mutex::scoped_lock lock(_mutex);
				need_user_hash = need;
			}

			bool get_user_hash()
			{
				hl::mutex::scoped_lock lock(_mutex);
				return need_user_hash;
			}
			
		};

		inline void gen_www_authenticate(boost::tribool stale, const std::string &nonce, std::string &www_authenticate, parse_details::rfc_ver version)
		{
			std::string nonce_quotes = "Digest realm=\"" + parse_details::realm + "\",nonce=\"" + nonce + "\"";

			if(user_hash::instance().get_user_hash())
			{
				if (version == parse_details::rfc2617)
					nonce_quotes = nonce_quotes + ",qop=\"auth\",userhash=\"true\"";
				else if (version == parse_details::rfc7616_sha256_only)
					nonce_quotes = nonce_quotes + ",qop=\"auth\",algorithm=SHA-256,userhash=\"true\"";
			}
			else
			{
				if (version == parse_details::rfc2617)
					nonce_quotes = nonce_quotes + ",qop=\"auth\"";
				else if (version == parse_details::rfc7616_sha256_only)
					nonce_quotes = nonce_quotes + ",qop=\"auth\",algorithm=SHA-256";
			}
		
			if (boost::indeterminate(stale))
				www_authenticate = nonce_quotes;
			else if (stale)
				www_authenticate = nonce_quotes + ",stale=true";
			else
				www_authenticate = nonce_quotes + ",stale=false";
		}

		inline std::string gen_authentication_info(parse_details::str_map &Digestdetail, parse_details::rfc_ver version)
		{
			std::string A1, A2, rspauth;

			A1 = Digestdetail["username"] + ":" + Digestdetail["realm"] + ":" + Digestdetail["pwd"];
			A2 = Digestdetail["uri"];
			if (Digestdetail["algorithm"] == "SHA-256")
				rspauth = parse_details::gen_resp(A1, A2, Digestdetail, parse_details::sha256, version);
			else
				rspauth = parse_details::gen_resp(A1, A2, Digestdetail, parse_details::md5, version);

			return "qop=\"" + Digestdetail["qop"] + "\",cnonce=\"" + Digestdetail["cnonce"] + "\",rspauth=\"" + rspauth + "\",nc=\"" + Digestdetail["nc"] + "\"";
		}

		inline bool verify(parse_details::str_map &Digestdetail, parse_details::rfc_ver version, const std::string& pwd)
		{
			std::string A1, A2, response;

			{
				Digestdetail["pwd"] = pwd;
				A1 = Digestdetail["device_name"] + ":" + Digestdetail["realm"] + ":" + pwd;
				A2 = Digestdetail["method"] + ":" + Digestdetail["uri"];
				if (Digestdetail["algorithm"] == "SHA-256")
					response = parse_details::gen_resp(A1, A2, Digestdetail, parse_details::sha256, version);
				else
					response = parse_details::gen_resp(A1, A2, Digestdetail, parse_details::md5, version);

				if (Digestdetail["response"] == response)
					return true;
			}

			{
				Digestdetail["pwd"] = pwd;
				A1 = Digestdetail["username"] + ":" + Digestdetail["realm"] + ":" + pwd;
				A2 = Digestdetail["method"] + ":" + Digestdetail["uri"];
				if (Digestdetail["algorithm"] == "SHA-256")
					response = parse_details::gen_resp(A1, A2, Digestdetail, parse_details::sha256, version);
				else
					response = parse_details::gen_resp(A1, A2, Digestdetail, parse_details::md5, version);
			}

			return Digestdetail["response"] == response;
		}

		inline bool parse_authorization(const std::string &authorization, const std::string &method, parse_details::str_map &Digestdetail)
		{
			if (authorization.empty() || method.empty() || authorization.size() > 1024 || authorization.size() < 6 || method.size() > 1024)
				return 0;

			if (parse_details::parse(authorization.substr(6).c_str(), Digestdetail))
			{
				Digestdetail["method"] = method;
				return 1;
			}
			else
			{
				return 0;
			}
		}
	}

	inline bool basic_verify(const std::string& get_pwd, const std::string& pwd)
	{
		return get_pwd == pwd;
	}
	
	inline user_auth::auth_result_2 authenticate(const std::string &authorization, std::string &www_authenticate, const std::string &method, const std::string& ip, bool &is_invok_auth2, parse_details::rfc_ver version, parse_details::protocol pro, hl::shared_buffer body = hl::shared_buffer(), bool is_login = false)
	{
		is_invok_auth2 = false;
		std::string username, userhash, algorithm, nonce;
		user_auth::auth_result_2 ar;
		parse_details::str_map DigestDetails;
		int retnc = -1;

		if (authorization.empty())
		{
			if (detail::nonce_manager::instance().generate_nonce(nonce))
				detail::gen_www_authenticate(boost::indeterminate, nonce, www_authenticate, version);
			return ar;
		}

		if (!detail::parse_authorization(authorization, method, DigestDetails) || (version == parse_details::rfc7616_sha256_only && DigestDetails["algorithm"] != "SHA-256"))
		{
			if (detail::nonce_manager::instance().generate_nonce(nonce))
				detail::gen_www_authenticate(boost::indeterminate, nonce, www_authenticate, version);
			return ar;
		}
			

		if (version != parse_details::rfc2069 && !detail::nonce_manager::instance().nonce_not_stale(DigestDetails, retnc))
		{
			ar.result = user_auth::RES_VERIFY_FAILED;
			if (detail::nonce_manager::instance().generate_nonce(nonce))
				detail::gen_www_authenticate(true, nonce, www_authenticate, version);
			return ar;
		}

		is_invok_auth2 = true;
		if (DigestDetails["userhash"] == "true")
			ar = user_auth::auth2(std::bind(detail::verify, boost::ref(DigestDetails), version, std::placeholders::_1), DigestDetails["username"], ip, pro, std::bind(parse_details::is_user_equal_2, boost::ref(DigestDetails), std::placeholders::_1), body, is_login);
		else
			ar = user_auth::auth2(std::bind(detail::verify, boost::ref(DigestDetails), version, std::placeholders::_1), DigestDetails["username"], ip, pro, NULL, body, is_login);

		if (ar.result == user_auth::RES_OK)
		{
			if (version == parse_details::rfc2069)
				return ar;

			std::string Authentication_Info = detail::gen_authentication_info(DigestDetails, version);
			if (retnc == 0 && detail::nonce_manager::instance().generate_nonce(nonce))
				Authentication_Info += ",nextnonce=\"" + nonce + "\"";
			www_authenticate = Authentication_Info;
		}
		else
			detail::gen_www_authenticate(false, DigestDetails["nonce"], www_authenticate, version);

		return ar;
	}

	inline void set_user_hash(bool need)
	{
		detail::user_hash::instance().set_user_hash(need);
	}

}

