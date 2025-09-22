#pragma once
#include <iostream>
#include <hl/strand.h>
using namespace std;
namespace n_rs_mqtt
{
	//fixed header.2
	struct fixed_header
	{
		uint8_t Flags_RETAIN : 1;
		uint8_t Flags_Qos : 2;
		uint8_t Flags_DUP : 1;
		uint8_t Packet_type : 4;  //
		uint8_t Remain_length_1;
		uint8_t Remain_length_2;
		uint8_t Remain_length_3;
		uint8_t Remain_length_4;
		fixed_header()
		{
			Remain_length_1 = 0;
			Remain_length_2 = 0;
			Remain_length_3 = 0;
			Remain_length_4 = 0;
		}
	};

	//Variable header.10
	struct  Variable_header
	{
		uint8_t Length_MSB;
		uint8_t Length_LSB;
		uint8_t Protocol_name_1;
		uint8_t Protocol_name_2;
		uint8_t Protocol_name_3;
		uint8_t Protocol_name_4;
		uint8_t Protocol_level;
		uint8_t connectFlags_username : 1;
		uint8_t connectFlags_password : 1;
		uint8_t connectFlags_willRetain : 1;
		uint8_t connectFlags_willQos : 2;
		uint8_t connectFlags_willFlag : 1;
		uint8_t connectFlags_cleanSession : 1;
		uint8_t connectFlags_reserved : 1;
		uint8_t keepAlive_MSB;
		uint8_t keepAlive_LSB;
		Variable_header()
		{
			Protocol_name_1 = 'M';
			Protocol_name_2 = 'Q';
			Protocol_name_3 = 'T';
			Protocol_name_4 = 'T';
			Protocol_level = 4;
			connectFlags_reserved = 0;
		}
	};

	//receive the packet head's type
	enum DATAHEAD_RESP_E
	{
		E_RESP_CONNACK = 2,
		E_RESP_PUBLISH = 3,
		E_RESP_PUBACK = 4,
		E_RESP_SUBACK = 9,
		E_RESP_UNSUBACK = 11,
		E_RESP_PINGRESP = 13
	};

	struct pub_messgae
	{
		unsigned int   type;
		std::string    messageId;
		std::string    rtmpUrl;
		unsigned int   channel;
		unsigned int   stream;
		std::string    clientId;
	};

	struct rece_info_msg
	{
		std::string    messageId;
		std::string    clientId;
		unsigned int   code;
		std::string    message;
	};

	struct alarm_event
	{
		unsigned int type;
		std::string clientId;
		std::string errorMessage;
	};

	enum status
	{
		e_mqtt_connect_success = 1,
		e_tcp_connect_fail = 2,
		e_mqtt_sub_fail,
		e_mqtt_information_check_error,
		e_mqtt_message_write_error,
		e_mqtt_message_read_error,
		e_mqtt_server_heartbeat_error,
		e_mqtt_start,
		e_mqtt_stop,
		e_ssl_connect_fail,
		e_ssl_handshake_fail
	};
	typedef hl::strand::callback<void(const rece_info_msg&)> _recv_info_cbfun;
	typedef hl::strand::callback<void(const pub_messgae&, _recv_info_cbfun)> _info_cbfun;
	typedef hl::strand::callback<void(const std::string& rtmpUrl)> _heartbeat_timeout_cbfun;

	struct mqtt_param
	{
		bool is_ssl;
		std::string server_ip;
		std::string server_port;
		std::string Client_id;
		std::string user;
		std::string password;
		std::string sub_topic;
		std::string response_topic;
		std::string alarm_topic;
		_info_cbfun info_cb;
		_heartbeat_timeout_cbfun heartbeat_timeout_cb;
		mqtt_param()
		{
			is_ssl = false;
		}
	};

	typedef hl::strand::callback<void()> reconnect_cbfun;
	typedef hl::strand::callback<void(status)> mqtt_status_cbfun;
	class mqtt_protocol;	
	class control_mqtt :public hl::strand::cpu
	{
		std::shared_ptr<mqtt_protocol> _mptr;
		boost::asio::steady_timer _timer_c{ get_strand() };
		mqtt_param _param;
		mqtt_status_cbfun _tcp_mqtt_status;
		void reconnect();
		void start_internal();
	public:
		control_mqtt();
		void start(const mqtt_param& param, mqtt_status_cbfun tcp_mqtt_status);
		void alarm(alarm_event msg);
		void stop();
		static n_rs_mqtt::control_mqtt& mqtt_server()
		{
			static n_rs_mqtt::control_mqtt st;
			return st;
		}
	};
}