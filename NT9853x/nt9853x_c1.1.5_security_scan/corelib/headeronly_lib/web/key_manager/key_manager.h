#pragma once
#include <boost/container/vector.hpp>
#include <hl/expiration.h>
#include <hl/json.h>
#include <hl/http/server.h>

#include <boost/typeof/typeof.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/smart_ptr.hpp>

#include <openssl/rand.h>
#include "../pass_through/pass_through.h"

#include "../common/base64.h"

#ifndef _WIN32
#include <securec/securec.h>
#endif
namespace web
{
	namespace key_manager
	{
		std::string get_scope();

		struct info
		{
			boost::container::vector<unsigned char> key;
			std::string sesseion_id;
			std::string user_id;

			info(const boost::container::vector<unsigned char>& key, const std::string& sesseion_id, const std::string& user_id);
		};

		struct key_manager : public hl::strand::cpu
		{
			void on_register_key_manager_api(const boost::shared_ptr<api_req_info>& req, const reply_handle_type& reply_handle);
			void register_key_manager_api(const web::register_api_param& param);
		};
	}
	key_manager::key_manager& key_manager_instance();
}