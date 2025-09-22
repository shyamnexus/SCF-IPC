#pragma once
#include <web/common/api_param.h>
#include <web/common/digest_server.h>
#include <web/common/verify.h>
#include <rs_common/rfsframe.h>
#include <hl/http/server.h>
#include <iostream>
namespace hl
{
	namespace Download_data
	{
		typedef std::function<void(bool _true, const hl::shared_buffer&)> app_impl_callback;
		class data_transmission : public boost::asio::coroutine, public boost::enable_shared_from_this<data_transmission>, public hl::strand::cpu
		{
			bool _dead;
			bool _is_get_data;
			hl::http::server::connection_ptr _conn;
			hl::http::server::message_type _body;
			hl::shared_buffer _data_number;
			std::string _ret_data;
			std::string _api_name;
			std::string _api_interface;
			std::vector<RfsFrameInterface*> _rfs_interface;
			RfsFrameInterface::RecordTimeS _endtime;
			int _farmeNo{};
			bool _isSequel;
			web::register_api_param _param;
			web::__detail::session_certification _cb;

			void impl_callback(bool isok, const hl::shared_buffer& data_content);
			bool start();
			void get_data();
			void close();
			void verify_return(bool result, const web::__detail::session_certification& _impl, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
		public:
			data_transmission(const web::register_api_param& param);
			~data_transmission();
			void api_service_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body = hl::http::server::message_type());
		};
		void api_register_Time(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, const web::register_api_param& param);
	}
	void transmission_handlerapi_register(const web::register_api_param& param);
}