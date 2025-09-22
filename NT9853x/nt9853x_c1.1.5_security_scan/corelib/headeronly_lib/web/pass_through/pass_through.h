#pragma once
#include <hl/smart_buffer.h>
#include <hl/http/server.h>
#include <hl/json.h>

#include <string>
#include <vector>
#include <boost/container/vector.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/fusion/adapted/boost_tuple.hpp>
#include <boost/fusion/include/boost_tuple.hpp>
#include <boost/bind/bind.hpp>

#include "../common/api_param.h"
#include "../common/common.h"
#include "../user_manager/user_manager.h"
#include "../common/user_auth.h"
#include "../common/digest_server.h"
#include "../common/session_token_auth.h"
#include "../common/base64.h"
namespace web
{
	typedef hl::strand::callback<void(const boost::shared_ptr<hl::http::reply>&)> reply_handle_type;
	typedef hl::strand::callback<void(const boost::shared_ptr<api_req_info>&, const reply_handle_type&)> register_api_handle_type;
	typedef unsigned long ulong;
	namespace __detail
	{
		using namespace hl::http;
		class pass_through : public hl::strand::cpu
		{
			typedef boost::tuple<hl::expiration::notify_id, bool, server::connection_ptr, std::string> expiration_tuple_t;
			std::function<std::shared_ptr<std::vector<char>>(const char*, ulong)> _gzipCompress;
			std::function<std::shared_ptr<std::vector<char>>(const char*, ulong)> _gzipDecompress;
			bool _zip_onvif{ true };
			bool session_type_auth(const server::connection_ptr& conn, const register_api_param& param, const std::string& token, std::string& user_id, const std::string& sesseion_id);
			void on_reply_handle(const boost::shared_ptr<hl::http::reply>& rep, const server::connection_ptr& conn, const boost::shared_ptr<expiration_tuple_t>& expiration_tuple, bool is_auth, const std::string& sesseion_id);
			void expiration_notify(const boost::shared_ptr<expiration_tuple_t>& expiration_tuple, const std::string& destroy_reason);
			template<typename T>
			boost::shared_ptr<T> to_boost(std::shared_ptr<T>& p)
			{
				return boost::shared_ptr<T>(p.get(), [p](...)mutable {p.reset(); });
			}
			void on_data_callback(bool ok, const server::connection_ptr& conn, const server::message_type& body,
			const std::string& user_id, const std::string& sesseion_id, const std::string& token,
			const register_api_param& param, const register_api_handle_type& handle);
			std::vector<std::string> basic_parse(std::string authorization);
			void on_register_api(bool ok, const server::connection_ptr& conn, const server::message_type& body,
			const register_api_param& param, const register_api_handle_type& handle);
		public:
			void register_api(const register_api_param& param, const register_api_handle_type& handle);
			void set_gzip_handle(const std::function<std::shared_ptr< std::vector<char>>(const char*, ulong)>& gzipCompress, const std::function<std::shared_ptr<std::vector<char>>(const char*, ulong)>& gzipDecompress);
			void set_onvif_iszip(bool need);
		};
		pass_through& instance();
	}
	void register_api(const register_api_param& param, const register_api_handle_type& handle);
	void set_gzip_handle(const std::function<std::shared_ptr<std::vector<char>>(const char*, ulong)>& gzipCompress, const std::function<std::shared_ptr<std::vector<char>>(const char*, ulong)>& gzipDecompress);
	void set_onvif_iszip(bool need);
}