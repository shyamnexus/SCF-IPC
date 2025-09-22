#pragma once
#include <hl/strand.h>
#include <web/common/api_param.h>
#include <web/login/login.h>
#include <vector>
#include <iostream>
namespace hl
{
	namespace http_server_custom
	{
		namespace detail
		{
			int UserAuthor(const hl::http::server::connection_ptr& conn);
		}
		namespace rs_event_service
		{
			typedef std::function<void(std::string& data, size_t size)> data_callback;
			typedef enum _event_service_code_e_
			{
				OK = 0,
				SubscribeIDNotExist = -1,
				LastItemIDNotExist = -2,
				RequestSubscribeIDerror = -3,
				AlarmListempty = -4
			}EventServiceCode_E;

			typedef enum _event_service_type_e_
			{
				E_GetSupportAlarms = 0,
				E_Subscribe,
				E_Unsubscribe
			}EventServiceType_E;

			//api10buf is http recv and send buf 
			EventServiceCode_E Api10Hander_Intf(std::string& api10buf, EventServiceType_E event_type);
			void* Api10_Start_Event(std::string& api10buf, EventServiceCode_E& httpError, data_callback event_cb);
			void Api10_Stop_Event(void* handle);
			bool IsAuth();

			void API10EventResponse(const web::reply_handle_type& reply_handle, std::string& api10buf, EventServiceCode_E& ret);

			struct sub_mtp_info
			{
			private:
				typedef std::vector<unsigned char> buf_type;
			public:
				boost::shared_ptr<buf_type> submtpbuf;
				sub_mtp_info(const char* picbuf = NULL, size_t picsize = 0);
			};

			struct EventPullMsg_handle : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<EventPullMsg_handle>
			{
			private:

				boost::shared_ptr<sub_mtp_info> spsub_mtp_info;
				boost::asio::steady_timer heartbeat_timer;
				std::queue <boost::shared_ptr<sub_mtp_info> > qsub_mtp_info;
				hl::http::server::connection_ptr _conn;
				bool _dead;
				std::string add_nest_head;
				void* _handle;
				bool has_data;
				std::string api10buf;
				EventServiceCode_E httpError;
				size_t MaxQueueSize;
			public:
				EventPullMsg_handle();
				~EventPullMsg_handle();
				void close();
				void heartbeat_start_timer();
				void heartbeat_on_timer();
				void EventPullMsg_sender(bool write_result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body = hl::http::server::message_type());
				void data_cb(std::string& data, size_t size);
				void data_cb_internal(boost::shared_ptr<sub_mtp_info> new_sub_mtp_info);
			};
			void API10Handle(const boost::shared_ptr<web::api_req_info>& api_req, const web::reply_handle_type& reply_handle);
			void GetAlarmMessages_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
		}
		void register_Api10_event_service(bool is_internal);
	}
}