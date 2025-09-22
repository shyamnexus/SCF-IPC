#pragma once


#include <string>
#include <vector>
#include <map>
#include <boost/enable_shared_from_this.hpp>
#include <boost/shared_ptr.hpp>

#include <boost/asio/steady_timer.hpp>
#include <boost/smart_ptr/enable_shared_from_this.hpp>
//#include <hl/version_check/boost_impl.h>
//#include <hl/version_check/rapidjson_impl.h>
//#include <hl/version_check/openssl_impl.h>
#include <rapidjson/prettywriter.h>
#include <boost/asio/socket_base.hpp>
#include <boost/asio/ip/tcp.hpp>
//#include <boost/bind.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/write.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio.hpp>
#include <hl/json.h>

#include <mqtt/tcp-mqtt.h>


#define TPRINT(pszModeName, pszFmt, ...) \
	do {\
		fprintf(stderr, "[%s][%s] line[%d] " pszFmt, pszModeName, __func__, __LINE__, ##__VA_ARGS__);\
		fflush(stderr);\
	}while(0)

#define DBG  5
#define MQTT_ERR  1
#define MQTT_DBG  3

#if (DBG == 0)
#define MQTT_PRINT(u32Level, pszFmt, ...)
#else
#define MQTT_PRINT(u32Level, pszFmt, ...) \
	do\
		{\
			if(DBG  >= u32Level) \
				{\
					TPRINT("MQTT_INFO", pszFmt, ##__VA_ARGS__); \
				}	\
		}\
	while(0)
#endif

namespace n_rs_mqtt
{
	class mqtt_protocol : public hl::strand::cpu, public std::enable_shared_from_this<mqtt_protocol>
	{
		  
		boost::asio::ssl::context _ctx{ boost::asio::ssl::context::sslv23 };
		std::shared_ptr< boost::asio::ssl::stream<boost::asio::ip::tcp::socket> > _ssl_socket_ptr;
		std::shared_ptr<boost::asio::ip::tcp::socket> _socket_ptr;
		boost::asio::ip::tcp::resolver _resolver{ get_strand() };
		boost::asio::steady_timer _timer{ get_strand() };        
		  
		unsigned int _count_send_heartbeat = 0;
		unsigned int _count_send_heartbeat_timeout = 0;   
		bool _count_send_heartbeat_flag = false;
		  
		unsigned int _count_response_heartbeat = 0;
		std::map<std::string, unsigned int> _channel_heartbeat;
		  
		unsigned short _Packet_Identifier = 0;
		std::vector<unsigned short> _Identifier_Vector;
		std::map<std::string, unsigned int> _Message_id_map;      

		  
		int _invalid_head_len = 0;
		int _parsed_len = 0;
		int _head_len;    
		int _body_len;
		reconnect_cbfun _reconnect;
		bool reconnect_cbfun_flag = true;    

	private:
		bool _dead = false;
		unsigned int _read_remaining_byte = 1;    
		bool _write_handle_type_flag = false;      
		std::string _publis_pub;        
		char _receive_buf[1024];
		std::string _requset;			  
		fixed_header _FHead;     
		pub_messgae  _Lmessage;   //
		int _recv_len = 0;
		mqtt_param  _param_mqtt;
		mqtt_status_cbfun _mqtt_status;
	
	public:
		mqtt_protocol() {}

		  
		void start(mqtt_param param, reconnect_cbfun reconnect, mqtt_status_cbfun mqtt_status )
		{
			HL_STRAND_ENSURE(&mqtt_protocol::start, shared_from_this(), param, reconnect, mqtt_status);
			if (_dead)
				return;
			startTimer();
			_reconnect = reconnect;
			_mqtt_status = mqtt_status;
			_param_mqtt = param;
			MQTT_PRINT(MQTT_DBG, "start\n ");
			auto tcpEndpoint = _resolver.resolve(_param_mqtt.server_ip, _param_mqtt.server_port);
			MQTT_PRINT(MQTT_DBG, "Trying  %s: %s \n", _param_mqtt.server_ip.c_str(), _param_mqtt.server_port.c_str());

			  
			if (_param_mqtt.is_ssl)
			{
			//	_ctx.load_verify_file("ca.crt");
			//	_ctx.use_certificate_file("client.crt", boost::asio::ssl::context::pem);
			//	_ctx.use_private_key_file("client.key", boost::asio::ssl::context::pem);

				_ssl_socket_ptr = std::make_shared<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>(get_strand(), _ctx);
				_ssl_socket_ptr->set_verify_mode(boost::asio::ssl::verify_none);
				//_ssl_socket_ptr->set_verify_callback(boost::bind(&mqtt_protocol::verify_certificate, this, _1, _2));
				boost::asio::async_connect(_ssl_socket_ptr->lowest_layer(), tcpEndpoint,
					[this](const boost::system::error_code& error,
						const boost::asio::ip::tcp::endpoint& endpoint)
					{
						if (!error)
						{
							handshake();
						}
						else
						{
							MQTT_PRINT(MQTT_ERR, "SSL ,Connect failed: %s\n ", error.message().c_str());
							if (_mqtt_status)
								_mqtt_status(e_ssl_connect_fail);       
							if (_reconnect && reconnect_cbfun_flag)
							{
								reconnect_cbfun_flag = false;
								_reconnect();
							}
							else
								MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
						}
					});
			}
			else
			{
 				_socket_ptr = std::make_shared<boost::asio::ip::tcp::socket>(get_strand());
			boost::asio::async_connect(	*_socket_ptr, tcpEndpoint, std::bind(&mqtt_protocol::handle_connect, shared_from_this(), std::placeholders::_1));
			}
		}

		void stop()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::stop, shared_from_this());
			if (_dead)
				return;
			_dead = true;
			if (_param_mqtt.is_ssl)
				_ssl_socket_ptr->lowest_layer().close();
			else
			_socket_ptr->close();
			_timer.cancel();

				_Message_id_map.clear();
			_channel_heartbeat.clear();
		}
		bool verify_certificate(bool preverified, boost::asio::ssl::verify_context& ctx)
		{
			char subject_name[256];
			X509* cert = X509_STORE_CTX_get_current_cert(ctx.native_handle());
			X509_NAME_oneline(X509_get_subject_name(cert), subject_name, 256);
			MQTT_PRINT(MQTT_ERR, "Verifying = %s\n ", subject_name);
			return preverified;
		}
		void handshake()
		{
			_ssl_socket_ptr->async_handshake(boost::asio::ssl::stream_base::client,
				[this](const boost::system::error_code& error)
				{
					if (!error)
					{
						start_connect_mqtt();
					}
					else
					{
						MQTT_PRINT(MQTT_ERR, "Handshake failed: %s\n ", error.message().c_str());
						if (_mqtt_status)
							_mqtt_status(e_ssl_handshake_fail);       
						if (_reconnect && reconnect_cbfun_flag)
						{
							reconnect_cbfun_flag = false;
							_reconnect();
						}
						else
							MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
					}
				});
		}

		void handle_connect(const boost::system::error_code& error)
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_connect, shared_from_this(), error);
			if (_dead)
				return;
			if (error)
			{
				MQTT_PRINT(MQTT_ERR, "Connect error: %s\n ", error.message().c_str());
				if (_mqtt_status)
					_mqtt_status(e_tcp_connect_fail);    
				if (_reconnect && reconnect_cbfun_flag)
				{
					reconnect_cbfun_flag = false;
					_reconnect();
				}
				else
					MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
				return;
			}
			else if (!_socket_ptr->is_open())
			{
				MQTT_PRINT(MQTT_ERR, "Connect timed out\n ");
				if (_mqtt_status)
					_mqtt_status(e_tcp_connect_fail); 
				if (_reconnect && reconnect_cbfun_flag)
				{
					reconnect_cbfun_flag = false;
					_reconnect();
				}
				else
					MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
				return;
			}
			else
			{
				start_connect_mqtt();
			}
		}

		void start_connect_mqtt()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::start_connect_mqtt, shared_from_this());
			if (_dead)
				return;
			if (!_param_mqtt.Client_id.empty() && !_param_mqtt.user.empty() && !_param_mqtt.password.empty())
			{
			MQTT_PRINT(MQTT_DBG, " Client_id = %s, user = %s, password = %s\n ",_param_mqtt.Client_id.c_str(), _param_mqtt.user.c_str(), _param_mqtt.password.c_str());
			_requset = Connect_server_buf(_param_mqtt.Client_id, _param_mqtt.user, _param_mqtt.password);
			write(_requset);
			}
			else
			{
				MQTT_PRINT(MQTT_ERR, "the Clent_id or the user name or the password is error，connect mqtt fail!\n ");
				if (_mqtt_status)
					_mqtt_status(e_mqtt_information_check_error);      
				if (_reconnect && reconnect_cbfun_flag)
				{
					reconnect_cbfun_flag = false;
					_reconnect();
				}
				else
					MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
				return;
			}
		}

		void write(std::string& data)
		{
			HL_STRAND_ENSURE(&mqtt_protocol::write, shared_from_this(), data);
			if (_dead)
				return;
			if (_param_mqtt.is_ssl)
			{
				MQTT_PRINT(MQTT_DBG, "SSL start_write\n ");
				boost::asio::async_write(*_ssl_socket_ptr, boost::asio::buffer(data.data(), data.length()),
					std::bind(&mqtt_protocol::handle_write, shared_from_this(), std::placeholders::_1));
			}
			else
			{
				MQTT_PRINT(MQTT_DBG, "start_write\n ");
			boost::asio::async_write(*_socket_ptr, boost::asio::buffer(data.data(), data.length()),
				std::bind(&mqtt_protocol::handle_write, shared_from_this(), std::placeholders::_1));
			}
		}

		void handle_write(const boost::system::error_code& error)
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_write, shared_from_this(), error);
			if (_dead)
				return;

			if (error)
			{
				MQTT_PRINT(MQTT_ERR, "write error: %s\n ", error.message().c_str());
				if (_mqtt_status)
					_mqtt_status(e_mqtt_message_write_error);      
				if (_reconnect && reconnect_cbfun_flag)
				{
					reconnect_cbfun_flag = false;
					_reconnect();
				}
				else
					MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
				return;
			}
			MQTT_PRINT(MQTT_DBG, " \n ");
			if (!_write_handle_type_flag)
			{
				read();
			}
			else
			{
				_write_handle_type_flag = false;
				MQTT_PRINT(MQTT_DBG, "********************** response the pub as publish ! \n ");
				write(_publis_pub);
			}
		}

		void read()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::read, shared_from_this());
			if (_dead)
				return;

			MQTT_PRINT(MQTT_DBG, " \n ");	
			_parsed_len = 0;
			if (_param_mqtt.is_ssl)
			{
				_ssl_socket_ptr->async_read_some(boost::asio::buffer(_receive_buf + _recv_len, sizeof(_receive_buf) - _recv_len),
					std::bind(&mqtt_protocol::handle_read, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				MQTT_PRINT(MQTT_DBG, " ssL  sizeof(_receive_buf) = %d , %d\n ", sizeof(_receive_buf), _recv_len);
			}
			else
			{
				_socket_ptr->async_read_some(boost::asio::buffer(_receive_buf + _recv_len, sizeof(_receive_buf) - _recv_len),
					std::bind(&mqtt_protocol::handle_read, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				MQTT_PRINT(MQTT_DBG, "sizeof(_receive_buf) = %d , %d\n ", sizeof(_receive_buf), _recv_len);
			}
		}

		void handle_read(const boost::system::error_code& error, unsigned int n)
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_read, shared_from_this(), error, n);
			if (_dead)
				return;
			
			if (error)
			{
				MQTT_PRINT(MQTT_ERR, "read error: %s\n ", error.message().c_str());
				if (_mqtt_status)
					_mqtt_status(e_mqtt_message_read_error);      
				if (_reconnect && reconnect_cbfun_flag)
				{
					reconnect_cbfun_flag = false;
					_reconnect();
				}
				else
					MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
				return;
			}
			_recv_len += n;
			char* data;
            MQTT_PRINT(MQTT_DBG, "_recv_len=%d\n ", _recv_len);
			if (_recv_len >= 2)
			{	
				while (_receive_buf[_invalid_head_len] == 0)
				{
					_invalid_head_len++;
					_parsed_len = _invalid_head_len ;
					if (_recv_len - _invalid_head_len >= 1)
					{
						continue;
					}
					MQTT_PRINT(MQTT_DBG, " \n ");
					_recv_len -= (_invalid_head_len);

					read();
					return;
				}
				  
				data = _receive_buf + _invalid_head_len ;

				for (unsigned int i = 0; i < 200 ; ++i)
				{
					printf("    %x", data[i]);
				};
				printf("\n");
				MQTT_PRINT(MQTT_DBG, "n = %d , the first number = %x, _invalid_head_len = %d , _recv_len =%d\n ", n, data[0], _invalid_head_len,_recv_len);

				  
				memcpy(&_FHead, data, 1);
				MQTT_PRINT(MQTT_DBG, "_read_remaining_byte = %d, %x, %x, %x, %x\n ", _read_remaining_byte,
					_FHead.Remain_length_1, _FHead.Remain_length_2, _FHead.Remain_length_3, _FHead.Remain_length_4);
				if ((_recv_len - (_invalid_head_len)) < 2)
				{
					MQTT_PRINT(MQTT_DBG, " \n ");
					_recv_len -= (_invalid_head_len);
					memmove(_receive_buf, _receive_buf + _invalid_head_len, _recv_len);
					read();
					return;
				}
					
				MQTT_PRINT(MQTT_DBG, " \n ");
				if (data[1] >= 0x80)
				{
					MQTT_PRINT(MQTT_DBG, " \n ");
					if ((_recv_len - (_invalid_head_len)) < 3)
					{
						MQTT_PRINT(MQTT_DBG, " \n ");
						_recv_len -= (_invalid_head_len);
						memmove(_receive_buf, _receive_buf + _invalid_head_len, _recv_len);
						read();
						return;
					}
					MQTT_PRINT(MQTT_DBG, " \n ");
					if (data[2] >= 0x80)
					{
						MQTT_PRINT(MQTT_DBG, " \n ");
						if ((_recv_len - (_invalid_head_len)) < 4)
						{
							MQTT_PRINT(MQTT_DBG, " \n ");
							_recv_len -= (_invalid_head_len);
							memmove(_receive_buf, _receive_buf + _invalid_head_len, _recv_len);
							read();
							return;
						}
						
						MQTT_PRINT(MQTT_DBG, " \n ");
						if (data[3] >= 0x80)
						{
							MQTT_PRINT(MQTT_DBG, " \n ");
							if ((_recv_len - (_invalid_head_len)) >= 5)
							{
								MQTT_PRINT(MQTT_DBG, " \n ");
								_FHead.Remain_length_1 = data[1];
								_FHead.Remain_length_2 = data[2];
								_FHead.Remain_length_3 = data[3];
								_FHead.Remain_length_4 = data[4];
								_read_remaining_byte = 4;
							}
							else
							{
								MQTT_PRINT(MQTT_DBG, " \n ");
								_recv_len -= (_invalid_head_len);
								memmove(_receive_buf, _receive_buf + _invalid_head_len, _recv_len);
								read();
								return;
							}
						}
						else
						{
							MQTT_PRINT(MQTT_DBG, " \n ");
							_FHead.Remain_length_1 = data[1];
							_FHead.Remain_length_2 = data[2];
							_FHead.Remain_length_3 = data[3];
							_FHead.Remain_length_4 = 0x00;
							_read_remaining_byte = 3;
						}						
					}
					else
					{
						MQTT_PRINT(MQTT_DBG, " \n ");
						_FHead.Remain_length_1 = data[1];
						_FHead.Remain_length_2 = data[2];
						_FHead.Remain_length_3 = 0x00;
						_FHead.Remain_length_4 = 0x00;
						_read_remaining_byte = 2;
					}		
				}
				else
				{
					MQTT_PRINT(MQTT_DBG, " \n ");
					_FHead.Remain_length_1 = data[1];
					_FHead.Remain_length_2 = 0x00;
					_FHead.Remain_length_3 = 0x00;
					_FHead.Remain_length_4 = 0x00;
					_read_remaining_byte = 1;
				}

				MQTT_PRINT(MQTT_ERR, " *** _read_remaining_byte = %d, %x, %x, %x, %x\n ", _read_remaining_byte,
					_FHead.Remain_length_1, _FHead.Remain_length_2, _FHead.Remain_length_3, _FHead.Remain_length_4);

				_head_len = 1 + _read_remaining_byte;
				_body_len = (_FHead.Remain_length_1 & 0x7F) + (_FHead.Remain_length_2 & 0x7F) * 128 +
					(_FHead.Remain_length_3 & 0x7F) * 128 * 128 + (_FHead.Remain_length_4 & 0x7F) * 128 * 128 * 128;
				_parsed_len += _head_len + _body_len;
				MQTT_PRINT(MQTT_ERR, "_head_len = %d,_body_len = %d, _parsed_len = %d \n ", _head_len, _body_len, _parsed_len);

				if (_recv_len >= _parsed_len)
				{
					MQTT_PRINT(MQTT_ERR, " \n ");
					handle_data(); 
					_recv_len -= _parsed_len;
					if (_recv_len > 0)
					{
						MQTT_PRINT(MQTT_ERR, " \n ");
						memmove(_receive_buf, _receive_buf + _parsed_len , _recv_len);
						read();
					}
					else
					{
						MQTT_PRINT(MQTT_ERR, " \n ");
						read();
					}
				}
				else
				{
					  
					MQTT_PRINT(MQTT_ERR, " \n ");
					read_data(_parsed_len - _recv_len);
				}
			}
			else
			{
				MQTT_PRINT(MQTT_ERR, " \n ");
				read();
			}	
		}

		void read_data(unsigned char number)
		{
			HL_STRAND_ENSURE(&mqtt_protocol::read_data, shared_from_this(), number);
			if (_dead)
				return;
			MQTT_PRINT(MQTT_ERR, " \n ");
			if (_param_mqtt.is_ssl)
			{
				boost::asio::async_read(*_ssl_socket_ptr, boost::asio::buffer(_receive_buf + _recv_len, number),
					std::bind(&mqtt_protocol::handle_read_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				MQTT_PRINT(MQTT_DBG, " ssL  read_data   \n ");
			}
			else
			{
				boost::asio::async_read(*_socket_ptr, boost::asio::buffer(_receive_buf + _recv_len, number),
					std::bind(&mqtt_protocol::handle_read_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				MQTT_PRINT(MQTT_DBG, " read_data   \n ");
			}
		}

		void handle_read_data(const boost::system::error_code& error, unsigned int n)
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_read_data, shared_from_this(), error, n);
			if (_dead)
				return;
			if (error)
			{
				MQTT_PRINT(MQTT_ERR, "read the data error: %s\n ", error.message().c_str());
				if (_mqtt_status)
					_mqtt_status(e_mqtt_message_read_error);      
				if (_reconnect && reconnect_cbfun_flag)
				{
					reconnect_cbfun_flag = false;
					_reconnect();
				}
				else
					MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
				return;
			}
			MQTT_PRINT(MQTT_ERR, " \n ");
			char* data = _receive_buf;
			for (unsigned int i = 0; i < n; ++i)
			{
				printf("    %x", data[i]);
			};
			printf("\n");
			MQTT_PRINT(MQTT_ERR, "n = %d\n ", n);
			handle_data();
			read();
		}

		void handle_data()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_data, shared_from_this());
			if (_dead)
				return;
			MQTT_PRINT(MQTT_ERR, " \n ");
			switch (_FHead.Packet_type)
			{
			case E_RESP_CONNACK:
				handle_connAck();
				break;
			case E_RESP_PUBLISH:
				handle_publish();
				break;
			case E_RESP_PUBACK:
				handle_pubAck();
				break;
			case E_RESP_SUBACK:     
				handle_subAck();
				break;
			case E_RESP_UNSUBACK:
				handle_unsubAck();
				break;
			case E_RESP_PINGRESP:
				handle_pingResp();
				break;
			default:
				break;
			}
		}

		//**************************
		  
		void handle_connAck()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_connAck, shared_from_this());
			if (_dead)
				return;
			MQTT_PRINT(MQTT_DBG, " sub_topic = %s\n ", _param_mqtt.sub_topic.c_str());
			if (!_param_mqtt.sub_topic.empty())
			{
				std::string topic = _param_mqtt.sub_topic;
			_requset = subscribe_Topics_buf(topic);
			write(_requset);
			}
			else
			{
				MQTT_PRINT(MQTT_ERR, " the sub's topic is error! \n ");
			}
		}

		void handle_publish()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_publish, shared_from_this());
			if (_dead)
				return;
			MQTT_PRINT(MQTT_ERR, "  \n ");
			try
			{
				char *data = _receive_buf + _invalid_head_len + _head_len;
				if (_FHead.Flags_DUP != 0)
				{
					MQTT_PRINT(MQTT_ERR, "the packet is resend\n ");
				}
				unsigned short size = (data[0] << 8) | data[1];
				std::string topic(data + 2, size);
				MQTT_PRINT(MQTT_ERR, "recv topic: %s \n ", topic.data());
				unsigned short ident = (data[size + 2] << 8) | data[size + 2 + 1];
				if (_FHead.Flags_Qos == 1)
				{
					_requset = pub_ack(ident);
					write(_requset);
					_write_handle_type_flag = true;
					MQTT_PRINT(MQTT_ERR, "response mqtt the pubAck \n ");
				}
				MQTT_PRINT(MQTT_ERR, "pub to pub \n ");
				unsigned short count = (_FHead.Remain_length_1 & 0x7F) + (_FHead.Remain_length_2 & 0x7F) * 128 +
					(_FHead.Remain_length_3 & 0x7F) * 128 * 128 + (_FHead.Remain_length_4 & 0x7F) * 128 * 128 * 128 - 2 - size - 2;
				std::string msg(data + 2 + size + 2, count);
				MQTT_PRINT(MQTT_ERR, "recv msg: %s \n ", msg.data());

				hl::json::document jmsg_receive;
				if (jmsg_receive.Parse<rapidjson::kParseStopWhenDoneFlag>(msg.data(), msg.size()).HasParseError())
				{
					MQTT_PRINT(MQTT_ERR, "json format error = %d \n ", jmsg_receive.GetParseError());
					return;
				}
				else
				{
					hl::json::get(jmsg_receive, "type", _Lmessage.type);
					hl::json::get(jmsg_receive, "messageId", _Lmessage.messageId);
					hl::json::get(jmsg_receive, "rtmpUrl", _Lmessage.rtmpUrl);
					hl::json::get(jmsg_receive, "channel", _Lmessage.channel);
					hl::json::get(jmsg_receive, "stream", _Lmessage.stream);
					hl::json::get(jmsg_receive, "clientId", _Lmessage.clientId);

					  
					if (_Lmessage.type == 0)
					{
						auto it = _Message_id_map.find(_Lmessage.messageId);
						if (it != _Message_id_map.end())
						{
							_write_handle_type_flag = false;
						}
						else
						{
							_Message_id_map.insert(std::pair<std::string, unsigned int>(_Lmessage.messageId, _count_response_heartbeat));
						}
						_channel_heartbeat.insert(std::pair<std::string, unsigned int>(_Lmessage.rtmpUrl, _count_response_heartbeat));
					}
					else if(_Lmessage.type == 1)
					{
						auto it_m = _Message_id_map.find(_Lmessage.messageId);
						if (it_m != _Message_id_map.end())
						{
							_write_handle_type_flag = false;
						}
						else
						{
							_Message_id_map.insert(std::pair<std::string, unsigned int>(_Lmessage.messageId, _count_response_heartbeat));
						}

						auto it = _channel_heartbeat.find(_Lmessage.rtmpUrl);
						if (it != _channel_heartbeat.end())
						{
							bool delete_heartbeat = _channel_heartbeat.erase(_Lmessage.rtmpUrl);
							if (!delete_heartbeat)
							{
								MQTT_PRINT(MQTT_ERR, "delete channel heartbest fail! \n ");
							}
						}
						else
						{
							MQTT_PRINT(MQTT_ERR, "channel heartbest not exist! \n ");
						}
					}
					else if(_Lmessage.type == 2)
					{
						_write_handle_type_flag = false;
						auto it = _channel_heartbeat.find(_Lmessage.rtmpUrl);
						if (it != _channel_heartbeat.end())
						{
							if (_count_response_heartbeat - it->second > 30)
							{
								  
								if (_param_mqtt.heartbeat_timeout_cb)
									_param_mqtt.heartbeat_timeout_cb(_Lmessage.rtmpUrl);
								else
									MQTT_PRINT(MQTT_ERR, "close the stream fail, the heartbeat_timeout_cb error! \n ");
								MQTT_PRINT(MQTT_DBG, "the channel heartbeat timeout, close the NVR, : %s  ! \n ", _Lmessage.rtmpUrl.c_str());
									bool delete_heartbeat = _channel_heartbeat.erase(_Lmessage.rtmpUrl);
								if (!delete_heartbeat)
								{
										MQTT_PRINT(MQTT_ERR, "timeout, delete channel heartbest fail! \n ");
								}
							
							}
							else
							{
								bool delete_heartbeat = _channel_heartbeat.erase(_Lmessage.rtmpUrl);
								if (!delete_heartbeat)
								{
									MQTT_PRINT(MQTT_ERR, " delete channel heartbest fail! \n ");
								}
								_channel_heartbeat.insert(std::pair<std::string, unsigned int>(_Lmessage.rtmpUrl, _count_response_heartbeat));
							}	
						}
						else
							MQTT_PRINT(MQTT_ERR, "channel heartbest not exist! \n ");
					}
					else
					{
						MQTT_PRINT(MQTT_ERR, "input the pub-type error! \n ");
					}

					  
					if(_param_mqtt.info_cb)
						_param_mqtt.info_cb(_Lmessage, HL_STRAND_BIND(&mqtt_protocol::rece_info_msg_cb, shared_from_this(), std::placeholders::_1));
					else
						MQTT_PRINT(MQTT_ERR, "receipt the information fail, info_cb is error! \n ");
				}
			}
			catch (...)
			{
				MQTT_PRINT(MQTT_ERR, "hand_publish analyze error\n ");
			}
		}

		void rece_info_msg_cb(const rece_info_msg& _rece_info_msg)
		{
			receipt_fun( _rece_info_msg);
		}

		void receipt_fun(rece_info_msg msg)
		{
			HL_STRAND_ENSURE(&mqtt_protocol::receipt_fun, shared_from_this(), msg);
			if (_dead)
				return;
			MQTT_PRINT(MQTT_DBG, " response_topic = %s\n ", _param_mqtt.response_topic.c_str());
			if (!_param_mqtt.response_topic.empty())
			{
				std::string response_topic = _param_mqtt.response_topic;
				hl::json::document jmsg_response;
				jmsg_response.AddMember("messageId", msg.messageId, jmsg_response.GetAllocator());
				jmsg_response.AddMember("clientId", msg.clientId, jmsg_response.GetAllocator());
				jmsg_response.AddMember("code", msg.code, jmsg_response.GetAllocator());
				jmsg_response.AddMember("message", msg.message, jmsg_response.GetAllocator());
				hl::json::string response_msg(jmsg_response);
				MQTT_PRINT(MQTT_ERR, "pub the response: %s \n ", response_msg.data());
				_publis_pub = pub_buf(response_topic, response_msg);
			}
			else
			{
				MQTT_PRINT(MQTT_ERR, " the receipt topic is error! \n ");
			}
		}

		void handle_pubAck()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_pubAck, shared_from_this());
			if (_dead)
				return;
			MQTT_PRINT(MQTT_ERR, "  \n ");
			if (_FHead.Remain_length_1 == 2)
			{
				try
				{
					char* data = _receive_buf + _invalid_head_len + _head_len;
					unsigned short index = (data[0] << 8) | data[1];
					delete_Packet_Identifier(index);
					MQTT_PRINT(MQTT_ERR, "hand_pubAck success\n ");
				}
				catch (...)
				{
					MQTT_PRINT(MQTT_ERR, "hand_pubAck analyze error\n ");
				}
			}
		}

		void handle_subAck()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_subAck, shared_from_this());
			if (_dead)
				return;
			if (_FHead.Remain_length_1 == 3)
			{
				try
				{
					char* data = _receive_buf + _invalid_head_len + _head_len;
					unsigned short index = (data[0] << 8) | data[1];
					delete_Packet_Identifier(index);
					char code = data[2];
					if (code != 0x80)
					{
						MQTT_PRINT(MQTT_ERR, " Subscribe theme success \n ");
						if (_mqtt_status)
							_mqtt_status(e_mqtt_connect_success);      
					}
					else
					{
						MQTT_PRINT(MQTT_ERR, " Subscribe theme faild \n ");
						if (_mqtt_status)
							_mqtt_status(e_mqtt_sub_fail);
						return;
					}
				}
				catch (...)
				{
					MQTT_PRINT(MQTT_ERR, " hand_subAck analyze error \n ");
				}
			}
		}

		void handle_unsubAck()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_unsubAck, shared_from_this());
			if (_dead)
				return;
			MQTT_PRINT(MQTT_ERR, "  \n ");
			if (_FHead.Remain_length_1 == 2)
			{
				try
				{
					char* data = _receive_buf + _invalid_head_len + _head_len;
					unsigned short index = (data[0] << 8) | data[1];
					delete_Packet_Identifier(index);
					char code = data[2];
					if (code != 0x80)
					{
						MQTT_PRINT(MQTT_ERR, " unSubscribe theme success \n ");

					}
					else
					{
						MQTT_PRINT(MQTT_ERR, " unSubscribe theme faild \n ");
						return;
					}
				}
				catch (...)
				{
					MQTT_PRINT(MQTT_ERR, " hand_unsubAck analyze error \n ");
				}
			}
		}

		void send_heart_beat()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::send_heart_beat, shared_from_this());
			if (_dead)
				return;
			MQTT_PRINT(MQTT_ERR, "  \n ");
			_requset = pingReq_buf();
			write(_requset);
		}

		void handle_pingResp()
		{
			HL_STRAND_ENSURE(&mqtt_protocol::handle_pingResp, shared_from_this());
			if (_dead)
				return;
			MQTT_PRINT(MQTT_ERR, "the heartbeat response\n ");
			_count_send_heartbeat_flag = false;
			_count_send_heartbeat = 0;
		}

		  
		void alarm(alarm_event msg)
		{
			HL_STRAND_ENSURE(&mqtt_protocol::alarm, shared_from_this(), msg);
			if (_dead)
				return;
			MQTT_PRINT(MQTT_DBG, " alarm_topic = %s\n ", _param_mqtt.alarm_topic.c_str());
			std::string response_topic = _param_mqtt.alarm_topic;
			hl::json::document jmsg_response;
			jmsg_response.AddMember("clientId", msg.clientId, jmsg_response.GetAllocator());
			jmsg_response.AddMember("type", msg.type, jmsg_response.GetAllocator());
			jmsg_response.AddMember("errorMessage", msg.errorMessage, jmsg_response.GetAllocator());
			hl::json::string response_msg(jmsg_response);

			MQTT_PRINT(MQTT_ERR, "pub the response: %s \n ", response_msg.data());

			_requset = pub_buf(response_topic, response_msg);
			write(_requset);
		}

		void startTimer()
		{
			MQTT_PRINT(MQTT_ERR, "  \n ");
			_timer.expires_from_now(std::chrono::seconds(1));
			_timer.async_wait(std::bind(&mqtt_protocol::on_timer, shared_from_this()));
		}

		void on_timer()
		{
			if (_dead)
				return;

			//set heartBeat 60 s
			if (!_count_send_heartbeat_flag)
			{
				MQTT_PRINT(MQTT_ERR, "  %d  \n ", _count_send_heartbeat);
				if (_count_send_heartbeat++ > 60)
				{
					_count_send_heartbeat_flag = true;
					send_heart_beat();
				}
			}
			else
			{
				if (_count_send_heartbeat_timeout++ == 5)
				{
					MQTT_PRINT(MQTT_ERR, " mqtt heartbeat timeout, error !  \n ");
					if (_mqtt_status)
						_mqtt_status(e_mqtt_server_heartbeat_error);      
					if (_reconnect && reconnect_cbfun_flag)
					{
						reconnect_cbfun_flag = false;
						_reconnect();
					}
					else
						MQTT_PRINT(MQTT_ERR, " Restart has started!\n ");
				}
			}

			//set Respond to push-flow heartbeat  30s
			_count_response_heartbeat++;
			if (_count_response_heartbeat > 30)
			{
				auto it = _channel_heartbeat.begin();
				auto tmp = it;
				bool delete_messageId;
				while (it != _channel_heartbeat.end())
				{
					tmp = it++;
					if (tmp->second < (_count_response_heartbeat - 30))
					{
						MQTT_PRINT(MQTT_DBG, "the channel heartbeat timeout,close the NVR, : %s   ! \n ", tmp->first.c_str());
						if (_param_mqtt.heartbeat_timeout_cb)
							_param_mqtt.heartbeat_timeout_cb(tmp->first);
						else
							MQTT_PRINT(MQTT_ERR, "close the stream fail, the heartbeat_timeout_cb error! \n ");
						delete_messageId = _channel_heartbeat.erase(tmp->first);
						if (!delete_messageId)
						{
							MQTT_PRINT(MQTT_ERR, "delete channel heartbeat timeout fail! \n ");
							break;
						}
					}
				}
			}

			  
			if (_count_response_heartbeat > 60)
			{
				auto it = _Message_id_map.begin();
				auto tmp = it;
				bool delete_messageId;
				while (it != _Message_id_map.end())
				{
					tmp = it++;
					if (tmp->second < (_count_response_heartbeat - 60))
					{
						MQTT_PRINT(MQTT_DBG, "the messageId timeout,delete the messageId : %s  ! \n ", tmp->first.c_str());
						delete_messageId = _Message_id_map.erase(tmp->first);
						if (!delete_messageId)
						{
							MQTT_PRINT(MQTT_ERR, "delete timeout messageid fail! \n ");
							break;
						}
					}
				}
			}
			startTimer();
		}

		void set_Packet_Identifier()
		{
			MQTT_PRINT(MQTT_ERR, "  \n ");
			while (true)
			{
				bool r = false;
				_Packet_Identifier++;
				for (auto i = _Identifier_Vector.begin(); i != _Identifier_Vector.end(); i++)
				{
					if (*i == _Packet_Identifier)
						r = true;
				}
				if (!r)
				{
					_Identifier_Vector.push_back(_Packet_Identifier);
					break;
				}
			}
		}

		void delete_Packet_Identifier(unsigned short ident)
		{
			auto i = std::find(_Identifier_Vector.begin(), _Identifier_Vector.end(), ident);
			while (i != _Identifier_Vector.end())
			{
				i = _Identifier_Vector.erase(i);
				i = std::find(i, _Identifier_Vector.end(), ident);
			}
			MQTT_PRINT(MQTT_ERR, "  \n ");
		}

		void Remaining_length_Size(std::shared_ptr<std::vector<char>> buf, unsigned int size)
		{
			MQTT_PRINT(MQTT_ERR, "  \n ");
			unsigned char c1 = size % 128;
			unsigned char c2 = size / 128 % 128;
			unsigned char c3 = size / 128 / 128 % 128;
			unsigned char c4 = size / 128 / 128 / 128;
			if (size >= 128)
			{
				buf->emplace_back(c1 | 0x80);
				if (size >= 128 * 128)
				{
					buf->emplace_back(c2 | 0x80);
					if (size >= 128 * 128 * 128)
					{
						buf->emplace_back(c3 | 0x80);
						buf->emplace_back(c4);
					}
					else
					{
						buf->emplace_back(c3);
					}
				}
				else
				{
					buf->emplace_back(c2);
				}
			}
			else
			{
				buf->emplace_back(c1);
			}
		}

		//*************************
		  
		std::string Connect_server_buf(std::string clientId, std::string user, std::string password)
		{
			if (clientId.size() <= 0 || user.size() <= 0 || password.size() <= 0)
				return " ";

			std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
			buf->emplace_back(0x10);
			unsigned int size = 10 + clientId.size() + 2 + user.size() + 2 + password.size() + 2;
			Remaining_length_Size(buf, size);
			buf->emplace_back(0x00);
			buf->emplace_back(0x04);
			buf->emplace_back('M');
			buf->emplace_back('Q');
			buf->emplace_back('T');
			buf->emplace_back('T');
			buf->emplace_back(0x04);
			buf->emplace_back(0xC2);//User Name Flag:true ;password Flag:true ;Clean session:true
			buf->emplace_back(0x00);
			buf->emplace_back(0x3C);  
			buf->emplace_back((char)((clientId.size()) >> 8));
			buf->emplace_back((char)((clientId.size()) & 0xFF));
			buf->insert(buf->end(), clientId.data(), clientId.data() + clientId.size());
			buf->emplace_back((char)((user.size()) >> 8));
			buf->emplace_back((char)((user.size()) & 0xFF));
			buf->insert(buf->end(), user.data(), user.data() + user.size());
			buf->emplace_back((char)((password.size()) >> 8));
			buf->emplace_back((char)((password.size()) & 0xFF));
			buf->insert(buf->end(), password.data(), password.data() + password.size());
			return std::string(buf->data(), buf->size());
		}

		  
		std::string subscribe_Topics_buf(std::string topics, int Qos = 1)
		{
			if (topics.size() <= 0)
				return " ";

			std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
			buf->emplace_back(0x82);
			unsigned int size = 2 + topics.size() + 2 + 1;
			Remaining_length_Size(buf, size);
			set_Packet_Identifier();
			buf->emplace_back((char)(_Packet_Identifier >> 8));  
			buf->emplace_back((char)(_Packet_Identifier & 0xFF));  
			buf->emplace_back((char)((topics.size()) >> 8));
			buf->emplace_back((char)((topics.size()) & 0xFF));
			buf->insert(buf->end(), topics.data(), topics.data() + topics.size());
			buf->emplace_back((char)(Qos));  
			return std::string(buf->data(), buf->size());
		}

		  
		std::string unSubscribe_Topics_buf(std::string topics)
		{
			if (topics.size() <= 0)
				return " ";

			std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
			buf->emplace_back(0xB2);
			unsigned int size = 2 + topics.size() + 2 + 1;
			Remaining_length_Size(buf, size);
			set_Packet_Identifier();
			buf->emplace_back((char)(_Packet_Identifier >> 8));  
			buf->emplace_back((char)(_Packet_Identifier & 0xFF));  
			buf->emplace_back((char)((topics.size()) >> 8));
			buf->emplace_back((char)((topics.size()) & 0xFF));
			buf->insert(buf->end(), topics.data(), topics.data() + topics.size());
			return std::string(buf->data(), buf->size());
		}

		  
		std::string pub_buf(std::string topics, std::string msg, bool dup = false, int Qos = 1, bool retain = false)
		{
			if (topics.size() <= 0 || msg.size() <= 0)
				return " ";

			std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
			char type = 0x30;
			type |= (dup << 3);
			type |= (Qos << 1);
			type |= retain;
			buf->emplace_back(type);
			unsigned int size = 2 + topics.size() + 2 + msg.size();
			Remaining_length_Size(buf, size);
			buf->emplace_back((char)((topics.size()) >> 8));
			buf->emplace_back((char)((topics.size()) & 0xFF));
			buf->insert(buf->end(), topics.data(), topics.data() + topics.size());
			set_Packet_Identifier();
			buf->emplace_back((char)(_Packet_Identifier >> 8));  
			buf->emplace_back((char)(_Packet_Identifier & 0xFF));  
			buf->insert(buf->end(), msg.data(), msg.data() + msg.size());
			return std::string(buf->data(), buf->size());
		}

		  
		std::string pub_ack(unsigned short ident)
		{
			std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
			buf->emplace_back(0x40);
			buf->emplace_back(0x02);
			buf->emplace_back((char)(ident >> 8));  
			buf->emplace_back((char)(ident & 0xFF));  
			return std::string(buf->data(), buf->size());
		}

		  
		std::string pingReq_buf()
		{
			std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
			buf->emplace_back(0xC0);
			buf->emplace_back(0x00);
			return std::string(buf->data(), buf->size());
		}

		  
		std::string disconnect_server_buf()
		{
			std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
			buf->emplace_back(0xE0);
			buf->emplace_back(0x00);
			return std::string(buf->data(), buf->size());
		}
};

	void control_mqtt::reconnect()
	{
	    MQTT_PRINT(MQTT_ERR, " Prepare to reconnect 5 seconds later !  \n ");
		_timer_c.expires_from_now(std::chrono::seconds(5));
		_timer_c.async_wait(std::bind(&control_mqtt::start_internal, this));
		//start(_param);
	}
	void control_mqtt::start_internal()
	{
		MQTT_PRINT(MQTT_ERR, "the control_mqtt of start_internal  \n ");
		if (!_param.server_ip.empty() && !_param.server_port.empty())
		{
			if (_mptr)
			{
				_mptr->stop();
				_mptr.reset();
			}
			_mptr = std::make_shared<n_rs_mqtt::mqtt_protocol>();
			if (_mptr)
				_mptr->start(_param, HL_STRAND_BIND(&control_mqtt::reconnect, this), _tcp_mqtt_status);
		}
		else
		{
			MQTT_PRINT(MQTT_ERR, "the ip or port error!  \n ");
		}
	}

	control_mqtt::control_mqtt() {}

	void control_mqtt::start(const mqtt_param& param , mqtt_status_cbfun tcp_mqtt_status)
	{
		HL_STRAND_ENSURE(&control_mqtt::start, this, param, tcp_mqtt_status);
		_param = param;
		_tcp_mqtt_status = tcp_mqtt_status;
		MQTT_PRINT(MQTT_ERR, "the control_mqtt of start  \n ");
		if (!_param.server_ip.empty() && !_param.server_port.empty())
		{
			if (_mptr)
			{
				_mptr->stop();
				_mptr.reset();
			}
			if (_tcp_mqtt_status)
				_tcp_mqtt_status(e_mqtt_start);        
			_mptr = std::make_shared<n_rs_mqtt::mqtt_protocol>();
		
			if (_mptr)
				_mptr->start(_param, HL_STRAND_BIND(&control_mqtt::reconnect, this), _tcp_mqtt_status);
		}
		else
		{
			MQTT_PRINT(MQTT_ERR, "the ip or port error!  \n ");
		}
	}

	void control_mqtt::alarm(alarm_event msg)
	{
		MQTT_PRINT(MQTT_DBG, " alarm_topic = %s\n ", _param.alarm_topic.c_str());
		if (!_param.alarm_topic.empty())
		{
			if (_mptr)
				_mptr->alarm(msg);
			else
				MQTT_PRINT(MQTT_ERR, "alarm fail !  \n ");
		}
		else
		{
			MQTT_PRINT(MQTT_ERR, "alarm fail ,the alarm_topic is error!  \n ");
		}
	}

	void control_mqtt::stop()
	{
		MQTT_PRINT(MQTT_ERR, "close tcp_client\n ");
		if (_tcp_mqtt_status)
			_tcp_mqtt_status(e_mqtt_stop);     
		if (_mptr)
		{
			_mptr->stop();
		}
		_mptr.reset();
		_timer_c.cancel();
	}
}