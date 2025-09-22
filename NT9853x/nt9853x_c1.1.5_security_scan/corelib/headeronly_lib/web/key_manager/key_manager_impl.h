#pragma once

#include <web/key_manager/key_manager.h>

namespace web
{
	namespace key_manager
	{
		std::string get_scope()
		{
			return "web_key_manager";
		}
		info::info(const boost::container::vector<unsigned char>& key, const std::string& sesseion_id, const std::string& user_id) : key(key), sesseion_id(sesseion_id), user_id(user_id)
		{

		}

		void key_manager::on_register_key_manager_api(const boost::shared_ptr<api_req_info>& req, const reply_handle_type& reply_handle)
		{
			boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
			std::string sessionid = web::__detail::pares_session(req->req.get_header_value("cookie"), pares_host_for_port(req->req.host(), req->is_https));

			hl::json::document d;
			if (d.Parse((char*)req->body.data(), req->body.size()).HasParseError())
			{
				hl::http::build_error_code::bad_request_400(rep, "param_error");
				reply_handle(rep);
				return;
			}

			unsigned int count = 0;
			BOOST_AUTO(it, d.FindMember("number"));
			if (it == d.MemberEnd() || !it->value.IsUint() || it->value.GetUint() > 1024)
			{
				hl::http::build_error_code::bad_request_400(rep, "param_error");
				reply_handle(rep);
				return;
			}

			count = it->value.GetUint();
			hl::json::document reply_doc;
			rapidjson::Value array(rapidjson::kArrayType);
			for (unsigned int i = 0; i < count; ++i)
			{
				for (;;)
				{
					unsigned char buf[32];

					if (RAND_bytes(buf, 32) != 1)
					{
						hl::http::build_error_code::internal_server_error_500(rep);
						reply_handle(rep);
						return;
					}

					boost::container::vector<unsigned char> src_key_id;
					src_key_id.insert(src_key_id.end(), buf, buf + sizeof(buf));
					std::string id_hex = base64::byte_to_hexstr(src_key_id);

					if (RAND_bytes(buf, 32) != 1)
					{
						hl::http::build_error_code::internal_server_error_500(rep);
						reply_handle(rep);
						return;
					}

					boost::container::vector<unsigned char> key;
					key.insert(key.end(), buf, buf + 32);

					if (!hl::expiration::create(get_scope(), id_hex, boost::make_shared<info>(key, sessionid, req->user), 60))
					{
						hl::http::build_error_code::internal_server_error_500(rep);
						reply_handle(rep);
						return;
					}

					std::string key_hex = base64::byte_to_hexstr(key);
					rapidjson::Value object(rapidjson::kObjectType);
					object.AddMember("id", id_hex, reply_doc.GetAllocator());
					object.AddMember("key", key_hex, reply_doc.GetAllocator());
					array.PushBack(object, reply_doc.GetAllocator());
					break;
				}
			}

			reply_doc.AddMember("id_keys", array, reply_doc.GetAllocator());

			rapidjson::StringBuffer  buffer;
			rapidjson::Writer<rapidjson::StringBuffer>  writer(buffer);
			reply_doc.Accept(writer);

			rep->set_content(buffer.GetString(), buffer.GetSize());
			reply_handle(rep);
			return;
		}

		void key_manager::register_key_manager_api(const web::register_api_param& param)
		{
			web::register_api(param, HL_STRAND_BIND(&key_manager::on_register_key_manager_api, this, std::placeholders::_1, std::placeholders::_2));
		}
	}
	key_manager::key_manager& key_manager_instance()
	{
		static key_manager::key_manager s_key_manager;
		return s_key_manager;
	}
}

