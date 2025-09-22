#pragma once
#include <boost/asio/steady_timer.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/algorithm/string.hpp>
#include <openssl/rand.h>
#include <hl/mutex.h>
#include <hl/strand.h>
#include <web/common/parse_details.h>

namespace digest_client
{
	class resp_material_manager : public hl::strand::cpu
	{
		hl::mutex _mutex;
		boost::asio::steady_timer _timer;
		std::unordered_map <std::string, parse_details::str_map> _host_nonce_map;
		resp_material_manager() : _timer(get_strand())
		{
			start_timer();
		}

		void start_timer()
		{
			_timer.expires_from_now(std::chrono::seconds(20));
			_timer.async_wait(HL_STRAND_BIND(&resp_material_manager::on_timer, this));
		}

		void on_timer()
		{
			clear_nonce();
			start_timer();
		}

		void clear_nonce()
		{
			hl::mutex::scoped_lock lock(_mutex);
			for (BOOST_AUTO(Kter, _host_nonce_map.begin()); Kter != _host_nonce_map.end();)
			{
				int tick = std::stoi(Kter->second["tick"]);
				tick += 1;
				if (tick >= 3)
					_host_nonce_map.erase(Kter++);
				else
				{
					Kter->second["tick"] = std::to_string(tick);
					++Kter;
				}
			}
		}

	public:
		bool set_resp_material(const std::string &host, parse_details::str_map &resp_material, std::string &reuse)
		{
			hl::mutex::scoped_lock lock(_mutex);

			if (resp_material["nonce"].empty())
				return 0;

			unsigned char buf[32] = { 0 };
			char result[32 * 2 + 1] = { 0 };

			if (RAND_bytes(buf, 32) != 1)
			{
				std::cout << "RAND_bytes failed" << std::endl;
				return 0;
			}

			for (int i = 0; i < 32; i++)
				sprintf_s(result + i * 2, sizeof(result) - i * 2, "%02x", buf[i]);
			resp_material["cnonce"] = result;
			resp_material["nc"] = "00000000";

			_host_nonce_map.erase(reuse);
			reuse = host + resp_material["nonce"];
			_host_nonce_map[reuse] = resp_material;
			_host_nonce_map[reuse]["tick"] = "0";

			return 1;
		}

		bool get_resp_material(const std::string &reuse, parse_details::str_map &resp_material)
		{
			hl::mutex::scoped_lock lock(_mutex);

			BOOST_AUTO(iter, _host_nonce_map.find(reuse));
			if (iter == _host_nonce_map.end())
				return 0;

			int a;
			char nc[9] = { 0 };
			if (sscanf_s(_host_nonce_map[reuse]["nc"].c_str(), "%x", &a) != 1)
				return 0;

			a++;
			if (sprintf_s(nc, sizeof(nc), "%08X", a) < 0)
				return 0;


			_host_nonce_map[reuse]["nc"] = nc;
			_host_nonce_map[reuse]["tick"] = "0";
			resp_material = _host_nonce_map[reuse];

			return 1;
		}

		bool set_user_pwd(const std::string user, const std::string pwd, const std::string &reuse)
		{
			hl::mutex::scoped_lock lock(_mutex);

			BOOST_AUTO(iter, _host_nonce_map.find(reuse));
			if (iter == _host_nonce_map.end())
				return 0;

			_host_nonce_map[reuse]["username"] = user;
			_host_nonce_map[reuse]["pwd"] = pwd;

			return 1;
		}

		std::unordered_map <std::string, parse_details::str_map > get_HostNonce_map()
		{
			hl::mutex::scoped_lock lock(_mutex);
			return _host_nonce_map;
		}

		static resp_material_manager& instance()
		{
			static resp_material_manager rmm;
			return rmm;
		}

	};

	static void gen_response(std::string &response, parse_details::str_map  &resp_material, parse_details::rfc_ver version,const std::string &uri,const std::string &method)
	{
		std::string  A1, A2, resp, username;

		username = parse_details::hash_username(resp_material);
		response = "Digest username=\"" + username + "\"";
		
		if (resp_material["userhash"] == "true")
			response += ", userhash=\"true\"";

		if (version == parse_details::rfc2069)
		{
			response = response + ", realm=\"" + resp_material["realm"] + "\", nonce=\"" + resp_material["nonce"] + "\", uri=\"" + uri + "\"";
			if (!resp_material["algorithm"].empty())
				response += ", algorithm=\"" + resp_material["algorithm"] + "\"";
		}
		else
		{
			response = response + ", realm=\"" + resp_material["realm"] + "\", nonce=\"" + resp_material["nonce"] + "\", uri=\"" + uri\
				+ "\", qop=\"" + resp_material["qop"] + "\", cnonce=\"" + resp_material["cnonce"] + "\", nc=" + resp_material["nc"];
			
			if (!resp_material["opaque"].empty())
				response += ", opaque=\"" + resp_material["opaque"] + "\"";

			if (!resp_material["algorithm"].empty())
				response += ", algorithm=\"" + resp_material["algorithm"] + "\"";
		}

		A1 = username + ":" + resp_material["realm"] + ":" + resp_material["pwd"];
		A2 = method + ":" + uri;

		if (resp_material["algorithm"] == "SHA-256")
			resp = parse_details::gen_resp(A1, A2, resp_material, parse_details::sha256, version);
		else
			resp = parse_details::gen_resp(A1, A2, resp_material, parse_details::md5, version);

		response = response + ", response=\"" + resp + "\"";
	}

	//return  if 1 success or 0 failed
	 inline bool response(const std::string &www_authenticate, const std::string &username, const std::string &pwd, const std::string &host, \
		 const std::string &uri, const std::string &method, std::string &response, std::string &reuse, parse_details::rfc_ver version)
	{
		parse_details::str_map resp_material;

		if (www_authenticate.empty())
		{
			if (resp_material_manager::instance().get_resp_material(reuse, resp_material))
			{
				gen_response(response, resp_material, version, uri, method);
				return 1;
			}
			else
				return 0;
		}

		resp_material["username"] = username;
		resp_material["pwd"] = pwd;

		if (www_authenticate.size() > 1024 || www_authenticate.size() < 6 || !parse_details::parse(www_authenticate.substr(6).c_str(), resp_material))
			return 0;

		if (resp_material_manager::instance().set_resp_material(host, resp_material, reuse) && resp_material_manager::instance().get_resp_material(reuse, resp_material))
		{
			gen_response(response, resp_material, version, uri, method);
			return 1;
		}
		else
			return 0;
	}

	 inline bool auth_info(const std::string &AuthorizationInfo, std::string &reuse, parse_details::rfc_ver version, const std::string &uri)
 	{
		std::string A1, rspauth;
		parse_details::str_map  resp_material = resp_material_manager::instance().get_HostNonce_map()[reuse];

		if (!parse_details::parse(AuthorizationInfo.c_str(), resp_material))
			return 0;

		if (version != parse_details::rfc2069)
		{
			A1 = parse_details::hash_username(resp_material) + ":" + resp_material["realm"] + ":" + resp_material["pwd"];

			if (resp_material["algorithm"] == "SHA-256")
				rspauth = parse_details::gen_resp(A1, uri, resp_material, parse_details::sha256, version);
			else
				rspauth = parse_details::gen_resp(A1, uri, resp_material, parse_details::md5, version);

			if (resp_material["rspauth"] != rspauth)
				return 0;
		}

		if (!resp_material["nextnonce"].empty())
		{
			resp_material["nonce"] = resp_material["nextnonce"];
			resp_material.erase("nextnonce");

			std::string host = reuse.substr(0,reuse.size() - resp_material["nonce"].size());
			resp_material_manager::instance().set_resp_material(host, resp_material, reuse);
		}

		return 1;
	}

	 inline bool set_user_pwd(const std::string user, const std::string pwd, const std::string &reuse, std::string &response, parse_details::rfc_ver version, \
		 const std::string &uri, const std::string &method)
	{
		std::unordered_map<std::string, std::string> resp_material;

		if (resp_material_manager::instance().set_user_pwd(user, pwd, reuse) && \
			resp_material_manager::instance().get_resp_material(reuse, resp_material))
		{
			gen_response(response, resp_material, version, uri, method);
			return 1;
		}
		else
			return 0;

	}
}