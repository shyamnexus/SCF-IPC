#pragma once
#include <boost/smart_ptr/enable_shared_from_this.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <boost/asio/ip/udp.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/container/vector.hpp>
#include <boost/container/map.hpp>
#include <queue>
#include <hl/strand.h>
#include "gb28181_intf.h"
#include <gb28181_north/parse_msg.h>
//#include <gb28181_north/digest.h>
#include <web/common/parse_details.h>

namespace gb28181_north
{
	typedef hl::strand::callback<void()> restart_cbfun;
	typedef hl::strand::callback<void(status)> statu_cbfun;   
	typedef hl::strand::callback<void(const std::string& )> dateTime_cbfun;
	typedef struct param_gb28181_
	{
		std::string server_ip;
		std::string server_doman;
		unsigned short server_port;
		std::string local_ip;
		std::string local_intf;
		unsigned short local_port;
		unsigned short stream_send_port;
		std::string server_id;
		std::string device_id;
		std::string device_audio_id;
		std::vector<std::string> channel_id;
		std::vector<std::string> alarm_id;
		std::string mi_ma;
		unsigned int expires;
		unsigned int beatheart_interval;
		unsigned int beatheart_count;
		dateTime_cbfun date_time_cb;
		param_gb28181_()
		{
			server_port = 0;
			local_port = 0;
			stream_send_port = 0;
			expires = 0;
			beatheart_interval = 0;
			beatheart_count = 0;
		}
	} param_gb28181_t;

	namespace __detail
	{


		typedef hl::strand::callback<void(unsigned int)> msg_sended_cb;

		
		class msg_buf
		{

		public:
			std::string _str_buf;

			std::string _call_id;		
			msg_sended_cb _scb;
			msg_type_e _msg_type;
			unsigned int _seq;
			unsigned int _sn;
			int _resend_count;
			int _timeout;
			bool _use_tcp_sock;
			bool _is_dualk;
			dualk_id_s _dualk_id;
		public:
			msg_buf(const std::string &s) :_str_buf(s)
			{
				_msg_type = E_msg_sip_unkonw;
				_seq = 0;
				_sn = 0;
				_resend_count = 2;
				_timeout = 5;
				_use_tcp_sock = false;
				_is_dualk = false;
			}
			~msg_buf()
			{
				
			}
			boost::container::vector<boost::asio::const_buffer> prepare_for_send_msg() const
			{
				boost::container::vector<boost::asio::const_buffer> mb;
				mb.reserve(1);
				boost::asio::const_buffer b1(_str_buf.data(), _str_buf.size());
				mb.push_back(b1);

				return mb;
			}
		};

		inline void get_random_str(int len, std::string &out)
		{

		}

		class server:public hl::strand::cpu, public boost::enable_shared_from_this<server>
		{
		private:
			boost::asio::ip::udp::socket _udp_sock;
			hl::socket::ptr _tcp_sock_ptr;
			boost::asio::ip::udp::endpoint _remote_endpoint;			
			boost::asio::steady_timer _timer;
			std::vector<char> _recv_buf;
			param_gb28181_t _param;
			std::queue<boost::shared_ptr<msg_buf> > _send_queue;
			boost::container::map<unsigned int , boost::shared_ptr<msg_buf> > _send_msg_bak;
			bool _dead;
			unsigned int _seq;
			unsigned int _sn;
			bool _is_writing;
			unsigned int _recved_len;
			unsigned int _send_heartbeat_tick;
			unsigned int _recv_heartbeat_tick;
			unsigned int _get_ipaddr_tick;
			unsigned _unregist_tick;
			unsigned int _notify_catalog_seq;
			std::string _dualk_id;
			std::string _reg_call_id;
			int password_flag;
		public:
			bool _register_statu = false;

			unsigned int _count_expire_register ;  
			unsigned int _expires_register;
			std::string  _expires_register_callId;
			std::string  _expires_register_auth_str;
			std::string  _expires_register_from;
			
			unsigned int _live_count;
			statu_cbfun _statu_cb; 
			static restart_cbfun _restart_cb;
			server() :_udp_sock(get_strand()), _timer(get_strand())
			{
				_dead = false;
				_seq = 1;
				_sn = 0;
				_is_writing = false;
				_recved_len = 0;
				_send_heartbeat_tick = 0;
				_recv_heartbeat_tick = 0;
				_get_ipaddr_tick = 0;
				_unregist_tick = 0;
				_recv_buf.resize(E_max_sip_request_len, 0);
				password_flag = 0;
				_notify_catalog_seq = 0;
				_live_count = 0;
				_count_expire_register = 0;
				_expires_register = 0;
			}
			~server()
			{
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "gb28181 byebye this=%p\n",this);
			}
		private:
			void make_sip_head(const std::string &auth_str, sip_head &shead, std::string &out, int flag = 1)
			{
				std::string random_str;
				get_random_str(4, random_str);
				if (shead.call_id.empty() && shead.msg_type == E_msg_sip_register)
				{
					get_random_str(4, shead.call_id);
					shead.call_id += '@' + _param.local_ip;
					
					_reg_call_id = shead.call_id;
				}
				else
				{
					if (flag != 2 && _reg_call_id.empty())
						_reg_call_id = shead.call_id;
				}
				if(flag != 2)
					 shead.call_id = _reg_call_id;
				//shead.seq = boost::lexical_cast<std::string>(_seq++);
				if (!my_lexical_cast(++_seq, shead.seq))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
				}
				if (!my_lexical_cast(_param.expires, shead.expires))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
				}
				//shead.expires = boost::lexical_cast<std::string>(_param.expires);
				std::string msg_str;
				switch (shead.msg_type)
				{
				case E_msg_sip_keepalive:
				case E_msg_sip_message:
					msg_str = "MESSAGE";
					break;
				case E_msg_sip_register:
					msg_str = "REGISTER";
					break;
				case E_msg_sip_subscribe:
					msg_str = "NOTIFY";
					break;
				default:
					break;
				}
				
				out += boost::str(boost::format("%1% sip:%2%@%3% SIP/2.0\r\n") % msg_str %_param.server_id %_param.server_doman);				
				out += boost::str(boost::format("CSeq: %1% %2%\r\n") % _seq %msg_str);
				if(flag == 2)
					out += boost::str(boost::format("Call-ID: %1%\r\n") % shead.call_id);
				else
					out += boost::str(boost::format("Call-ID: %1%\r\n") % _reg_call_id);

				if (flag == 1)
					out += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n")% _param.device_id % _param.local_ip % _param.local_port);

				if (shead.from.empty())
					out += boost::str(boost::format("From: <sip:%1%@%2%>;tag=%3%\r\n") % _param.device_id %_param.server_doman %random_str);
				else
					out += boost::str(boost::format("From: %1%\r\n") % shead.from);

 				if (shead.msg_type ==E_msg_sip_register )
 					out += boost::str(boost::format("To: <sip:%1%@%2%>\r\n") % _param.device_id %_param.server_doman);
 				else
					out += boost::str(boost::format("To: <sip:%1%@%2%>\r\n") % _param.server_id %_param.server_doman);

				out += boost::str(boost::format("Via: SIP/2.0/UDP %1%:%2%;rport;branch=z9hG4bK1%3%\r\n") % _param.local_ip %_param.local_port %random_str);

				out += "Max-Forwards: 70\r\n";
				if (flag == 1)
					out += boost::str(boost::format("Expires: %1%\r\n") % shead.expires);

				if (!auth_str.empty())
				{
					out += boost::str(boost::format("Authorization: %1%\r\n") % auth_str );
				}

				if (shead.content_length.empty())
					out += boost::str(boost::format("Content-Length: %1%\r\n\r\n") % 0);
				else
				{
					out += "Content-Type: Application/MANSCDP+xml\r\n";
					out += boost::str(boost::format("Content-Length: %1%\r\n\r\n") % shead.content_length);
				}
//				GB28181_DBG_PRINT(DBG_GB28181_INFO, "out=%s", out.c_str());
			}

			void msg_send_cb(unsigned int seq)
			{

			}
			void start_regist(const std::string &auth_str, const std::string &call_id, const std::string &from)
			{
				sip_head shead;
				std::string  msg_str;
				shead.call_id = call_id;
				shead.from = from;
				shead.msg_type = E_msg_sip_register;
				make_sip_head( auth_str,shead, msg_str);
				boost::shared_ptr<msg_buf> sbuf = boost::make_shared<msg_buf>(msg_str);
				sbuf->_call_id = shead.call_id;
				sbuf->_msg_type = E_msg_sip_register;
				sbuf->_seq = _seq;
				sbuf->_resend_count = 3;
                sbuf->_scb = HL_STRAND_BIND(&server::msg_send_cb, shared_from_this(), std::placeholders::_1);
				start_write(sbuf);
			}

			void start_write(const boost::shared_ptr<msg_buf>  nd)
			{
				if (_dead)
					return;
				if (nd->_resend_count == 0)
				{
					BOOST_AUTO(it, _send_msg_bak.find(nd->_seq));

					if (it != _send_msg_bak.end())
					{
						_send_msg_bak.erase(it);						
					}
					return;
				}
				_send_queue.push(nd);
				net_try_write();
			}

			void net_try_write()
			{
				if (_send_queue.empty() || _is_writing)
				{
					return;
				}

				_is_writing = true;

				if (_send_queue.front()->_use_tcp_sock)
				{
					if (_tcp_sock_ptr)
					{
						_tcp_sock_ptr->close();
						_tcp_sock_ptr.reset();
					}
					_tcp_sock_ptr = hl::socket::create();
					boost::asio::ip::tcp::endpoint endp =
						boost::asio::ip::tcp::endpoint(boost::asio::ip::address::from_string(_param.server_ip), _param.server_port);
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "tcp msgtype=%d, seq=%d\n",
                                      _send_queue.front()->_msg_type, _send_queue.front()->_seq);
                    _tcp_sock_ptr->get_sock().async_connect(endp, HL_STRAND_BIND(&server::tcp_connected, shared_from_this(), std::placeholders::_1));
				}
				else
                    _udp_sock.async_send(_send_queue.front()->prepare_for_send_msg(), HL_STRAND_BIND(&server::sended_over, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
			void tcp_connected(const boost::system::error_code& error)
			{
				if (_dead | !_register_statu)
				{
					_tcp_sock_ptr->close();
					_tcp_sock_ptr.reset();
					return;
				}
                _tcp_sock_ptr->async_write(_send_queue.front()->prepare_for_send_msg(), HL_STRAND_BIND(&server::sended_over, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
			int _error_count = 0;
			void sended_over(const boost::system::error_code& error, std::size_t bytes_transferred)
			{
				if (_dead)
					return;
				if (error)
				{
					if (error.message() == "Operation not permitted")
					{
						if (++_error_count > 2)
						{
							_error_count = 0;	
							_send_queue.front()->_resend_count = 1;
						}
						else
						{
							_is_writing = false;
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "---send error: %s, ecd=%d\n", error.message().c_str(), error.value());
							_send_msg_bak.insert(std::pair<unsigned int, boost::shared_ptr<msg_buf> >(_send_queue.front()->_seq, _send_queue.front()));
							_send_queue.pop();
							return;
						}
					}
					else
					{
						if (_statu_cb)
							_statu_cb(e_network_error);   
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "---send error: %s, ecd=%d\n", error.message().c_str(), error.value());
						stop();
						return;
					}
				}
				if (_tcp_sock_ptr)
				{
					_tcp_sock_ptr->close();
					_tcp_sock_ptr.reset();
				}
			
				msg_sended_cb scb = _send_queue.front()->_scb;
				unsigned int tmp_seq = _send_queue.front()->_seq;
				int sendcount = --(_send_queue.front()->_resend_count);
				BOOST_AUTO(it, _send_msg_bak.find(_send_queue.front()->_seq));

				if (it != _send_msg_bak.end())
				{
					if (sendcount == 0)
					{
						_send_msg_bak.erase(it);
					}
				}
				else
				{
					if (sendcount != 0)
					{
						_send_msg_bak.insert(std::pair<unsigned int, boost::shared_ptr<msg_buf> >(_send_queue.front()->_seq, _send_queue.front()));
						GB28181_DBG_PRINT(DBG_GB28181_NO, "msgtype=%d, seq=%d, sendcount=%d, cid=%s\n", 
							_send_queue.front()->_msg_type, _send_queue.front()->_seq, sendcount, _send_queue.front()->_call_id.c_str());
					}
				}
				_send_queue.pop();
				_is_writing = false;
				net_try_write();
				if (scb && sendcount == 0)
					scb(tmp_seq);
			}
			void close_internal()
			{
				if (_dead)
					return;
				_dead = true;
				if (_tcp_sock_ptr)
					_tcp_sock_ptr->close();
				_tcp_sock_ptr.reset();

				_udp_sock.close();
				while (!_send_queue.empty())
					_send_queue.pop();
				_send_msg_bak.clear();
			}

			void redirect_connect(const boost::system::error_code& error, const boost::shared_ptr<msg_buf> sbuf)
			{
				if (_dead)
					return;
				if (error)
				{
					_dead = true;
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "udp connect error\n");
					return;
				}
				while (!_send_queue.empty())
					_send_queue.pop();
				_send_msg_bak.clear();
				start_write(sbuf);
				recv_msg();
			}
			void handle_redirect(const std::string &host,const std::string &port , const boost::shared_ptr<msg_buf> sbuf)
			{
				_udp_sock.close();
				boost::system::error_code ec;
				_udp_sock.open(boost::asio::ip::udp::v4(), ec);
				if (ec)
				{
					_dead = true;
					return;
				}
				std::string rport;
				if (port.empty())
				{
					if (!my_lexical_cast(_param.server_port, rport))
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
					}
					//rport = boost::lexical_cast<std::string> (_param.server_port);
				}			
				else
					rport = port;
				_udp_sock.set_option(boost::asio::ip::udp::socket::reuse_address(true));
				boost::asio::ip::udp::endpoint local_endpoint = 
					boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(_param.local_ip), _param.local_port);
				_udp_sock.bind(local_endpoint);
				unsigned int le_rport = 0;
				if(!my_lexical_cast(rport, le_rport))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
				_remote_endpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(host), le_rport);
                _udp_sock.async_connect(_remote_endpoint, HL_STRAND_BIND(&server::redirect_connect, shared_from_this(), std::placeholders::_1, sbuf));
			}
			void handle_dualk_invite( dualk_id_s &did)
			{
				if (did.tart_id.empty())
					return;

				std::string body;
				body += "v=0\r\n";
				body += boost::str(boost::format("o=%1% 0 0 IN IP4 %2%\r\n") % _param.device_id %_param.local_ip);
				body += "s=Talk\r\n";
				body += "t=0 0\r\n";
				body += boost::str(boost::format("m=audio %1% TCP/RTP/AVP 8\r\n") %did.dualk_port);

            #if 0
				if (pgMainThread->m_pSysPara->IpChn[did.dualk_ch].AudioEncode == 1)
					body += "a=rtpmap:8 PCMA/8000\r\n"; // G711A
				else if (pgMainThread->m_pSysPara->IpChn[did.dualk_ch].AudioEncode == 2)
					body += "a=rtpmap:0 PCMU/8000\r\n";// G711U
				else
            #endif
					body += "a=rtpmap:8 PS/8000\r\n";

				body += "a=setup:active\r\n";
				body += "a=connection:new\r\n";
				body += "a=recvonly\r\n";
				body += "y=0100001001\r\n";
				body += "f=v/////a/1/4/1\r\n";

				std::string invite_msg, ev;
				sip_head tmphead;
				boost::shared_ptr<cb_info> cbptr;
				_seq++;
				invite_msg = custom_head(E_msg_sip_invite, body.size(),ev, did, cbptr, tmphead);			
				invite_msg += body;
				_dualk_id = did.tart_id;
				boost::shared_ptr<msg_buf> sbuf = boost::make_shared<msg_buf>(invite_msg);
				GB28181_DBG_PRINT(DBG_GB28181_DBG, "dualkinviet=%s\n", invite_msg.c_str());
				sbuf->_call_id = did.call_id;
				sbuf->_seq = _seq;
				sbuf->_sn = _sn;
				sbuf->_dualk_id = did;
				//sbuf->_resend_count = 1;
				sbuf->_msg_type = E_msg_sip_invite;
				sbuf->_use_tcp_sock = false;
                sbuf->_scb = HL_STRAND_BIND(&server::msg_send_cb, shared_from_this(), std::placeholders::_1);
				start_write(sbuf);
			}

			bool handle_respon_msg(const sip_head &shead, boost::shared_ptr<std::string> body)
			{
				bool continue_recv = true;
				unsigned int cseq = 0, statu_code = 0;
				if (!my_lexical_cast(shead.seq, cseq))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
				}
				if (!my_lexical_cast(shead.statu_code, statu_code))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
				}

				BOOST_AUTO(it, _send_msg_bak.find(cseq));
 				if (it != _send_msg_bak.end())
 					GB28181_DBG_PRINT(DBG_GB28181_DBG, "statu_code = %d,type=%s, cid=%s, seq=%s, bufcallid=%s\n", 
						statu_code,shead.seq_type.c_str(), shead.call_id.c_str(), shead.seq.c_str(), it->second->_call_id.c_str());
 				else
 					GB28181_DBG_PRINT(DBG_GB28181_DBG, "statu_code=%d,type=%s, cid=%s, seq=%s\n", statu_code, shead.seq_type.c_str(), shead.call_id.c_str(), shead.seq.c_str());

				switch(statu_code)
				{
				case 100:
					break;
				case 200:
					if (it != _send_msg_bak.end()&& it->second->_call_id == shead.call_id)
					{
						if (shead.seq_type == "REGISTER")
						{
							if (_param.expires == 0)
							{
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "---------the date_time is %s\n", shead.date_time.c_str());

								stop();
								return false;
							}
							_register_statu = true;
							_recv_heartbeat_tick = 0;
							_send_heartbeat_tick = 1;
							_notify_catalog_seq = 1;
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "the date_time is %s\n", shead.date_time.c_str());
							if(!shead.date_time.empty())
							{
								std::string dateTime = shead.date_time.substr(6);
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "the date_time is %s\n", dateTime.c_str());
								if(_param.date_time_cb)
									_param.date_time_cb(dateTime);
							}
							if (_statu_cb)
								_statu_cb(e_register_success);     
							password_flag = 0;

							if(!shead.expires.empty())  
							{
								std::string expires_tmp = shead.expires.substr(shead.expires.find(":"));
								std::string expires_tt = expires_tmp.substr(1);	
								_expires_register = (unsigned int)atoi(expires_tt.c_str());
								if(_expires_register != _param.expires)
									_count_expire_register = _expires_register / 2;
								GB28181_DBG_PRINT(DBG_GB28181_INFO, "the register's expires =  %s, %u\n", expires_tt.c_str(), _count_expire_register);
							}
							else
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "the register's expires error!\n");
// 							alarm_notify::notify_info info;
// 							info._nte = alarm_notify::e_notify_guard;
// 							info._resp_cb = HL_STRAND_BIND(&server::custom_respon, shared_from_this(), _1, _2, shead);
// 							info._ch = 0;
// 							info._start_time = 0;
// 							info._end_time = 0;
// 							alarm_notify::instance().start(info);
						}
						else if (shead.seq_type == "MESSAGE")
						{
							if (it->second->_msg_type == E_msg_sip_keepalive)
							{
								_recv_heartbeat_tick = 0;
								
								//struct timeval currOsTm;
								//gettimeofday(&currOsTm, NULL);
								//GB28181_DBG_PRINT(DBG_GB28181_ERR, "************ttt=%u\n",currOsTm.tv_sec);
							}
							if (it->second->_msg_type == E_msg_sip_invite && it->second->_is_dualk)
							{
								GB28181_DBG_PRINT(DBG_GB28181_INFO, "dualk can invite\n");
								
								handle_dualk_invite(it->second->_dualk_id);
							}
						}
						else if (shead.seq_type == "INVITE")
						{
							
                        #if 0
							if (pgMainThread->m_pSysPara->GB28181Conf.support_broadcasttalk)
							{
								boost::shared_ptr<play_info> pinfo = boost::make_shared<play_info>();
								pinfo->play_type = 2;
								pinfo->is_udp = false;
								pinfo->dualk_ch = it->second->_dualk_id.dualk_ch+1;
								parse_invite_msg(pinfo, body);
								pinfo->local_ip = _param.local_ip;
								if (pinfo->ssrc.empty())
									pinfo->ssrc = boost::str(boost::format("010000200%1%") % pinfo->ch);

								play_ctrl().insert_play_info(shead.call_id, pinfo);

								boost::make_shared<audio_broadcast>(shead.call_id)->start_dualt();

								send_respon(shead, e_resp_ack);
							}
							else
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "dualk can't support\n");
                        #endif
						}

						_send_msg_bak.erase(it);
					}
					break;
				case 401:
					GB28181_DBG_PRINT(DBG_GB28181_DBG, "--type=%s\n", shead.seq_type.c_str());
					if(password_flag > 0)
					{
						if (_statu_cb)
								_statu_cb(e_password_deviceId_error); 
					}
					if (it != _send_msg_bak.end() && it->second->_call_id == shead.call_id)
					{
						GB28181_DBG_PRINT(DBG_GB28181_DBG, "--type=%s\n", shead.seq_type.c_str());
						
						if (shead.seq_type == "REGISTER")
						{
							if (shead.ainfo.empty())
							{
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "not found  WWW-Authenticate\n");
								//continue_recv = false;
								break;
							}
							//char outstr[64] ;
							//bzero(outstr, sizeof(outstr));
							std::string auth_str,  uri;
							uri = boost::str(boost::format("sip:%1%@%2%")  %_param.server_id %_param.server_doman);					
							//MD5Auth_BuildAuthResonseWithMD5(outstr, sizeof(outstr), 0, _param.device_id.c_str(), shead.realm.c_str(), "12345678", shead.nonce.c_str(), NULL, NULL, NULL, "REGISTER", uri.c_str());

							std::string  A1, A2, resp, username;
							parse_details::str_map  resp_material;
							resp_material["realm"] = shead.ainfo[0].realm;
							resp_material["pwd"] = _param.mi_ma;
							resp_material["method"] = "REGISTER";
							resp_material["uri"] = uri;
							resp_material["nonce"] = shead.ainfo[0].nonce;
							resp_material["algorithm"] = shead.ainfo[0].algorith;
							username = _param.device_id;
							A1 = username + ":" + resp_material["realm"] + ":" + resp_material["pwd"];
							A2 = resp_material["method"] + ":" + resp_material["uri"];
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "the device is check information, type=%s\n", shead.seq_type.c_str());
							if (resp_material["algorithm"] == "SHA-256")
								resp = parse_details::gen_resp(A1, A2, resp_material, parse_details::sha256, parse_details::rfc2069);
							else
							{
								if (!net_interface::chk_md5_switch(net_interface::gb28181_client))
								{
									GB28181_DBG_PRINT(DBG_GB28181_ERR, "server request md5, but device can't support\n");
									//close_internal();
									break;
								}
								resp = parse_details::gen_resp(A1, A2, resp_material, parse_details::md5, parse_details::rfc2069);

							}
							GB28181_DBG_PRINT(DBG_GB28181_INFO, " hzdigest=%s\n", resp.c_str());
							if(shead.ainfo[0].opaque.empty())
								auth_str = boost::str(boost::format("Digest username=\"%1%\", realm=\"%2%\", nonce=\"%3%\", uri=\"%4%\", response=\"%5%\", algorithm=MD5")
								                 % _param.device_id %shead.ainfo[0].realm % shead.ainfo[0].nonce %uri %resp);
							else
								auth_str = boost::str(boost::format("Digest username=\"%1%\", realm=\"%2%\", nonce=\"%3%\", uri=\"%4%\", response=\"%5%\", algorithm=MD5, opaque=\"%6%\"")
									% _param.device_id %shead.ainfo[0].realm % shead.ainfo[0].nonce %uri %resp %shead.ainfo[0].opaque);
							GB28181_DBG_PRINT(DBG_GB28181_NO, "type=%s\n", shead.seq_type.c_str());
							_expires_register_callId = shead.call_id;
							_expires_register_auth_str = auth_str;
							_expires_register_from = shead.from;
							
							start_regist(auth_str, shead.call_id, shead.from);
							_send_msg_bak.erase(it);
						}
					}
					password_flag++;
					break;

				case 301:
				case 302:
				case 305:
					if (it != _send_msg_bak.end() && it->second->_call_id == shead.call_id)
					{				
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "redirect\n");
						handle_redirect(shead.contact_host, shead.contact_port, it->second);
					}
					continue_recv = false;
					break;
				case 400:
				case 500:
				case 501:
				case 502:
				case 503:
				case 504:
				case 505:
				case 513:
				default:
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get server internal error code=%s\n", shead.statu_code.c_str());
					break;
				}
				return continue_recv;
			}
			void info_respon(const boost::shared_ptr<std::string> body, boost::shared_ptr<cb_info> cbptr, sip_head shead)
			{
				HL_STRAND_ENSURE(&server::info_respon, shared_from_this(), body, cbptr, shead);
				if (_dead || !_register_statu)
				{
					if (cbptr->_cb)
						cbptr->_cb();
					_notify_catalog_seq = 1;
					return;
				}
				if (body->empty())
				{
					send_respon(shead, cbptr->sip_resp_code);
					return ;
				}
				sip_head rhead;
				std::string  msg_str;
				if(!my_lexical_cast(body->size(), shead.content_length))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
			//	shead.content_length = boost::lexical_cast<std::string>(body->size());
				msg_str = send_respon( shead, e_resp_ok, false);
				msg_str += *body;

				boost::shared_ptr<msg_buf> sbuf = boost::make_shared<msg_buf>(msg_str);
				sbuf->_call_id = rhead.call_id;

				if(!my_lexical_cast(shead.seq, sbuf->_seq))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
				//sbuf->_seq = boost::lexical_cast<unsigned int>(shead.seq);
				sbuf->_sn = _sn;
				sbuf->_msg_type = E_msg_sip_message;
				sbuf->_resend_count = 1;
                sbuf->_scb = HL_STRAND_BIND(&server::msg_send_cb, shared_from_this(), std::placeholders::_1);
				start_write(sbuf);				
			}
			std::string custom_head(int msgtype, int len, std::string &eventid, dualk_id_s &ds, boost::shared_ptr<cb_info> cbptr, sip_head &head)
			{
				std::string out_msg;
				switch (msgtype)
				{
				case E_msg_sip_notify_message:
					++_seq;
					out_msg += boost::str(boost::format("MESSAGE sip:%1%@%2% SIP/2.0\r\n") % _param.server_id %_param.server_doman);
					out_msg += boost::str(boost::format("CSeq: %1% MESSAGE\r\n") % _seq );
					break;
				case E_msg_sip_notify:
					out_msg += boost::str(boost::format("NOTIFY sip:%1%@%2% SIP/2.0\r\n") % _param.server_id %_param.server_doman);
					if(cbptr->notify_catalog_seq != 0 && _notify_catalog_seq > 0 )
					{
						_notify_catalog_seq ++ ;
						out_msg += boost::str(boost::format("CSeq: %1% NOTIFY\r\n") % _notify_catalog_seq);
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "the catalog's notify  seq = %d , seq = %d\n", cbptr->notify_catalog_seq, _notify_catalog_seq);
					}
					else	
					out_msg += boost::str(boost::format("CSeq: %1% NOTIFY\r\n") % _seq);
					out_msg += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n") % _param.device_id %_param.local_ip %_param.local_port);

					break;
				case E_msg_sip_invite:
					out_msg += boost::str(boost::format("INVITE sip:%1%@%2% SIP/2.0\r\n") % ds.src_id %_param.server_id);
					out_msg += boost::str(boost::format("CSeq: %1% INVITE\r\n") % _seq);
					out_msg += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n") % ds.tart_id %_param.local_ip %_param.local_port);
					//out_msg += boost::str(boost::format("Subject: sip:%1%@%2%\r\n") % ds.tart_id %_param.server_id);
					out_msg += boost::str(boost::format("Subject: %1%:0-1-0,%2%:00001\r\n") % ds.tart_id %ds.src_id);

					break;
				}
				std::string random_str;
				get_random_str(4, random_str);
				if (head.call_id.empty())
				{
					if(msgtype != E_msg_sip_invite)
						out_msg += boost::str(boost::format("Call-ID: %1%\r\n") %cbptr->subscribe_callId);
					else
					{
						ds.call_id = random_str;
						out_msg += boost::str(boost::format("Call-ID: %1%\r\n") % ds.call_id);
					}

// 					if (ds.tart_id.empty())
// 						out_msg += boost::str(boost::format("From: <sip:%1%@%2%>;tag=%3%\r\n") % _param.device_id %_param.server_doman %random_str);
// 					else
						out_msg += boost::str(boost::format("From: <sip:%1%@%2%>;tag=%3%\r\n") % _param.device_id %_param.local_ip %random_str);

					if (ds.src_id.empty())
						out_msg += boost::str(boost::format("To: <sip:%1%@%2%>;tag=bc%3%\r\n") % _param.server_id %_param.server_doman %random_str);
					else
						out_msg += boost::str(boost::format("To: <sip:%1%@%2%>\r\n") % _param.server_id %_param.server_ip );

					out_msg += boost::str(boost::format("Via: SIP/2.0/UDP %1%:%2%;branch=z9hG4bK1%3%;rport\r\n") % _param.local_ip %_param.local_port %random_str);
				}
				else
				{
					out_msg += boost::str(boost::format("Call-ID: %1%\r\n") % head.call_id);
					if (msgtype == E_msg_sip_notify)
					{	if(head.event.find("presence") == std::string::npos && !cbptr->alarm_notify)
						{
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "cbptr->alarm_notify = %d,   from_ notify  to_tag = %s \n", cbptr->alarm_notify, cbptr->to_tag.c_str());
							out_msg += boost::str(boost::format(" From: <sip:%1%@%2%>;tag=%3%\r\n") % _param.device_id %_param.local_ip %cbptr->to_tag);
						}
						else
							out_msg += boost::str(boost::format("From: <sip:%1%@%2%>;%3%\r\n") % _param.device_id %_param.local_ip %cbptr->from_tag);
					}
					else
					{
						if (!head.from.empty())
						{
							std::string tmps = head.from;
							std::size_t pos = tmps.rfind(';');
							if (pos != std::string::npos)
							{
								tmps[pos] = '\0';
							}
							std::string tmp_from = tmps.c_str();

							if (!cbptr->to_tag.empty())
							{			
								if(cbptr->MediaStatu_flag)
									out_msg += boost::str(boost::format("To: %1%;%2%\r\n") % tmp_from %cbptr->from_tag);
								else
									out_msg += boost::str(boost::format("From: %1%;%2%\r\n") % tmp_from %cbptr->to_tag);
							}
							else
							{
								if (!cbptr->from_tag.empty())
									out_msg += boost::str(boost::format("From: %1%;%2%\r\n") % tmp_from %cbptr->from_tag);
								else
								{
									out_msg += boost::str(boost::format("From: <sip:%1%@%2%>;tag=%3%\r\n") % _param.device_id %_param.server_doman %random_str);
								}
							}

						}
						else
							out_msg += boost::str(boost::format("From: <sip:%1%@%2%>;tag=%3%\r\n") % _param.device_id %_param.server_doman %random_str);
					}

					if (msgtype == E_msg_sip_notify)
					{
						if(head.event.find("presence") == std::string::npos  && !cbptr->alarm_notify)
						{
							GB28181_DBG_PRINT(DBG_GB28181_INFO, " cbptr->alarm_notify = %d  to_ notify  from_tag = %s\n",cbptr->alarm_notify,  cbptr->from_tag.c_str());
							out_msg += boost::str(boost::format("To: <sip:%1%@%2%>;%3%\r\n") % _param.server_id %_param.server_doman %cbptr->from_tag);
						}	
						else
							out_msg += boost::str(boost::format("To: <sip:%1%@%2%>\r\n") % _param.server_id %_param.server_doman );
					}
					else
					{
						if (!head.to.empty())
						{
							std::string tmps = head.to;
							std::size_t pos = tmps.rfind(";");
							if (pos != std::string::npos)
							{
								tmps[pos] = '\0';
							}
							std::string tmp_to = tmps.c_str();
							if (cbptr != NULL && !cbptr->from_tag.empty())
							{
								if(cbptr->MediaStatu_flag)
									out_msg += boost::str(boost::format("From: %1%;%2%\r\n") % tmp_to % cbptr->to_tag);
								else
									out_msg += boost::str(boost::format("To: %1%;%2%\r\n") % tmp_to % cbptr->from_tag);
							}
							else
								out_msg += boost::str(boost::format("To: %1%\r\n") % head.to);
						}
						else
							out_msg += boost::str(boost::format("To: <sip:%1%@%2%>;tag=bc%3%\r\n") % _param.server_id %_param.server_doman %random_str);
					}
					out_msg += boost::str(boost::format("Via: SIP/2.0/UDP %1%:%2%;branch=z9hG4bK1%3%;rport\r\n") % _param.local_ip %_param.local_port %random_str);
				}
				out_msg += "Max-Forwards: 70\r\n";
				if (len > 0)
				{
					if (msgtype != E_msg_sip_invite)
					{
						out_msg += "Content-Type: Application/MANSCDP+xml\r\n";
						if (msgtype == E_msg_sip_notify)
						{
							out_msg += "Subscription-State: active;expires=60\r\n";
							if(!eventid.empty())
								out_msg += eventid +"\r\n";
						}
					}
					else
						out_msg += "Content-Type: Application/SDP\r\n";

					out_msg += boost::str(boost::format("Content-Length: %1%\r\n\r\n") % len);
					return out_msg;
				}
				out_msg += "Content-Length: 0\r\n\r\n";

				return out_msg;
			}

			void custom_respon(const boost::shared_ptr<std::string> body, boost::shared_ptr<cb_info> cbptr, sip_head shead)
			{
				HL_STRAND_ENSURE(&server::custom_respon, shared_from_this(), body, cbptr, shead);
				if (_dead)
					return ;
				if (!_register_statu)
				{
					return ;
				}
				if (body && body->empty())
				{
					send_respon(shead, cbptr->sip_resp_code);

					return ;
				}

				std::string  msg_str;
				if(!my_lexical_cast(body->size(), shead.content_length))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
				//shead.content_length = boost::lexical_cast<std::string>(body->size());

				if (cbptr->need_send_ok)
				{
					send_respon(shead, cbptr->sip_resp_code);
				}
				dualk_id_s ds;
				if (cbptr->msg_type != E_msg_sip_respon)
				{
					msg_str = custom_head(cbptr->msg_type, body->size(),cbptr->subscribe_event, ds, cbptr, shead);
				}
				else
				{
					msg_str = send_respon_cust(shead, cbptr, false);
				}
				
				msg_str += *body;

				boost::shared_ptr<msg_buf> sbuf = boost::make_shared<msg_buf>(msg_str);
				sbuf->_call_id = shead.call_id;
				if(!my_lexical_cast(shead.seq,sbuf->_seq))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
				//sbuf->_seq = boost::lexical_cast<unsigned int>(shead.seq);
				sbuf->_sn = _sn;
				sbuf->_msg_type = cbptr->msg_type;
				sbuf->_use_tcp_sock = cbptr->use_tcp;
				sbuf->_resend_count = 1;
                sbuf->_scb = HL_STRAND_BIND(&server::msg_send_cb, shared_from_this(), std::placeholders::_1);
				start_write(sbuf);

			}

			void msg_respon(const boost::shared_ptr<std::string> body, boost::shared_ptr<cb_info> cbptr, sip_head shead)
			{
				HL_STRAND_ENSURE(&server::msg_respon,shared_from_this(), body,cbptr, shead);
				if (_dead)
					return ;
				if (!_register_statu)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "_register_statu false\n");
					if (cbptr->_cb)
						cbptr->_cb();
					_notify_catalog_seq = 1;
					return;
				}
				if (body && body->empty())
				{
					send_respon(shead, cbptr->sip_resp_code);

					return ;
				}
				if(cbptr->need_send_ok == 1)
					send_respon(shead, 200);

				sip_head rhead;
				std::string  msg_str, auth_str;

				rhead.msg_type = shead.msg_type;
				if(!my_lexical_cast(body->size(),rhead.content_length))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
				//rhead.content_length = boost::lexical_cast<std::string>(body->size());
				if(!cbptr->record_callId.empty())
				{
					rhead.call_id = cbptr->record_callId;
					make_sip_head(auth_str, rhead, msg_str, 2);
				}
				else
					make_sip_head(auth_str, rhead, msg_str, 0);
					
				msg_str += *body;				
				boost::shared_ptr<msg_buf> sbuf = boost::make_shared<msg_buf>(msg_str);
				sbuf->_call_id = rhead.call_id;
				sbuf->_seq =_seq;
				sbuf->_sn = _sn;
				if (cbptr->msg_type != E_msg_sip_unkonw)
					sbuf->_msg_type = cbptr->msg_type;
				else
					sbuf->_msg_type = shead.msg_type;
				sbuf->_use_tcp_sock = cbptr->use_tcp;
				sbuf->_is_dualk = cbptr->is_dualk;
				sbuf->_dualk_id = cbptr->dualk_id;
				sbuf->_dualk_id.call_id = rhead.call_id;	
                sbuf->_scb = HL_STRAND_BIND(&server::msg_send_cb, shared_from_this(), std::placeholders::_1);
				start_write(sbuf);
			}
			std::string send_respon(const sip_head &shead, unsigned int resp_code,  bool need_send = true)
			{		
				std::string out_msg;
				switch (resp_code)
				{
				case e_resp_ok:
					out_msg += "SIP/2.0 200 OK\r\n";
					break;
				case e_resp_bad_request:
					out_msg += "SIP/2.0 400 Bad Request\r\n";
					break;
				case e_resp_forbidden:
					out_msg += "SIP/2.0 403 Forbidden\r\n";
					break;
				case e_resp_tmp_unavailable:
					out_msg += "SIP/2.0 480 Temporarily Unavailable";
					break;
				case e_resp_not_implemented:
					out_msg += "SIP/2.0 501 Not Implemented\r\n";
					break;
				case e_resp_serv_unavailable:
					out_msg += "SIP/2.0 503 Service Unavailable\r\n";
					break;
				case e_resp_not_accept:
					out_msg += "SIP/2.0 488 Not Acceptable Here\r\n";
					break;
				case e_resp_ack: 
					out_msg += boost::str(boost::format("ACK sip:%1%@%2%:%3% SIP/2.0\r\n") % _dualk_id %_param.server_ip %_param.server_port);
					break;
				}
				if(resp_code == e_resp_ack)
					out_msg += boost::str(boost::format("CSeq: %1% ACK\r\n") % shead.seq);
				else
					out_msg += boost::str(boost::format("CSeq: %1% %2%\r\n") %shead.seq %shead.seq_type);
				out_msg += boost::str(boost::format("Call-ID: %1%\r\n") % shead.call_id);

				std::string random_str;
				get_random_str(4, random_str);
				if (shead.from.empty())
					out_msg += boost::str(boost::format("From: <sip:%1%@%2%>;tag=%3%\r\n") % _param.device_id %_param.server_doman %random_str);
				else
				{
					out_msg += boost::str(boost::format("From: %1%\r\n") % shead.from);
				}

				if (shead.to.empty())
					out_msg += boost::str(boost::format("To: <sip:%1%@%2%>;tag=bc%3%\r\n") % _param.server_id %_param.server_doman %random_str);
				else
				{
					if (shead.msg_type == E_msg_sip_invite)
					{
						out_msg += boost::str(boost::format("To: %1%;tag=%2%\r\n") % shead.to %random_str);
					}
					else
						out_msg += boost::str(boost::format("To: %1%\r\n") % shead.to);
				}

				if(shead.via.empty())
					out_msg += boost::str(boost::format("Via: SIP/2.0/UDP %1%:%2%;branch=z9hG4bK1%3%;rport\r\n") % _param.local_ip %_param.local_port %random_str);
				else
					out_msg += boost::str(boost::format("%1%\r\n") % shead.via);

				out_msg += "Max-Forwards: 70\r\n";
				if (!need_send)
				{
					if (shead.msg_type == E_msg_sip_invite)
					{
						out_msg += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n") % shead.contact_id %_param.local_ip %_param.local_port);

						out_msg += "Content-Type: application/sdp\r\n";
					}
					if (shead.msg_type == E_msg_sip_subscribe)
					{
						out_msg += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n") % _param.device_id %_param.local_ip %_param.local_port);
						if (!shead.event.empty())
							out_msg += boost::str(boost::format("%1%\r\n") % shead.event);

						if (!shead.expires.empty())
							out_msg += boost::str(boost::format("%1%\r\n") % shead.expires);
						out_msg += "Content-Type: Application/MANSCDP+xml\r\n";
					}
					out_msg += boost::str(boost::format("Content-Length: %1%\r\n\r\n")%shead.content_length);
					return out_msg;
				}
				if (resp_code == e_resp_ack && !_dualk_id.empty())
					out_msg += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n") % _dualk_id %_param.local_ip %_param.local_port);

				out_msg += "Content-Length: 0\r\n\r\n";
				boost::shared_ptr<msg_buf> sbuf = boost::make_shared<msg_buf>(out_msg);
				sbuf->_call_id = shead.call_id;
				if(!my_lexical_cast(shead.seq,sbuf->_seq))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
				//sbuf->_seq = boost::lexical_cast<unsigned int>(shead.seq);
				sbuf->_resend_count = 1;
                sbuf->_scb = HL_STRAND_BIND(&server::msg_send_cb, shared_from_this(), std::placeholders::_1);
				start_write(sbuf);
				return out_msg;
			}
			std::string send_respon_cust(sip_head &shead,boost::shared_ptr<cb_info> cbptr, bool need_send = true)
			{
				std::string out_msg;
				unsigned int resp_code = cbptr->sip_resp_code;
				switch (resp_code)
				{
				case e_resp_ok:
					out_msg += "SIP/2.0 200 OK\r\n";
					break;
				case e_resp_bad_request:
					out_msg += "SIP/2.0 400 Bad Request\r\n";
					break;
				case e_resp_forbidden:
					out_msg += "SIP/2.0 403 Forbidden\r\n";
					break;
				case e_resp_tmp_unavailable:
					out_msg += "SIP/2.0 480 Temporarily Unavailable";
					break;
				case e_resp_not_implemented:
					out_msg += "SIP/2.0 501 Not Implemented\r\n";
					break;
				case e_resp_serv_unavailable:
					out_msg += "SIP/2.0 503 Service Unavailable\r\n";
					break;
				case e_resp_not_accept:
					out_msg += "SIP/2.0 488 Not Acceptable Here\r\n";
					break;
				case e_resp_ack:
					out_msg += boost::str(boost::format("ACK sip:%1%@%2%:%3% SIP/2.0\r\n") % _dualk_id %_param.server_ip %_param.server_port);
					break;
				}
				if (resp_code == e_resp_ack)
					out_msg += boost::str(boost::format("CSeq: %1% ACK\r\n") % shead.seq);
				else
					out_msg += boost::str(boost::format("CSeq: %1% %2%\r\n") % shead.seq %shead.seq_type);
				out_msg += boost::str(boost::format("Call-ID: %1%\r\n") % shead.call_id);

				std::string random_str;
				get_random_str(4, random_str);
				if (shead.from.empty())
					out_msg += boost::str(boost::format("From: <sip:%1%@%2%>;tag=%3%\r\n") % _param.device_id %_param.server_doman %random_str);
				else
				{
					out_msg += boost::str(boost::format("From: %1%\r\n") % shead.from);
				}

				if (shead.to.empty())
					out_msg += boost::str(boost::format("To: <sip:%1%@%2%>;tag=bc%3%\r\n") % _param.server_id %_param.server_doman %random_str);
				else
				{
					if (shead.msg_type == E_msg_sip_invite)
					{
						out_msg += boost::str(boost::format("To: %1%;tag=%2%\r\n") % shead.to %random_str);
						std::size_t pos;
						if ( (pos = shead.from.rfind("tag") )!= std::string::npos)
						{
							cbptr->from_tag = shead.from.c_str() + pos;
						}
						cbptr->to_tag = boost::str(boost::format("tag=%1%") % random_str);
					}
					else if(shead.event.find("presence") == std::string::npos && !cbptr->alarm_notify)
						out_msg += boost::str(boost::format("To: %1%;tag=%2%\r\n") % shead.to %cbptr->to_tag);	
					else if(cbptr->alarm_notify)
						out_msg += boost::str(boost::format("To: %1%;tag=%2%\r\n") % shead.to %random_str);
					else
						out_msg += boost::str(boost::format("To: %1%\r\n") % shead.to);
				}

				if (shead.via.empty())
					out_msg += boost::str(boost::format("Via: SIP/2.0/UDP %1%:%2%;branch=z9hG4bK1%3%;rport\r\n") % _param.local_ip %_param.local_port %random_str);
				else
					out_msg += boost::str(boost::format("%1%\r\n") % shead.via);

				out_msg += "Max-Forwards: 70\r\n";
				if (!need_send)
				{
					if (shead.msg_type == E_msg_sip_invite)
					{
						out_msg += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n") % shead.contact_id %_param.local_ip %_param.local_port);

						out_msg += "Content-Type: application/sdp\r\n";
					}
					if (shead.msg_type == E_msg_sip_subscribe)
					{
						out_msg += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n") % _param.device_id %_param.local_ip %_param.local_port);
						if (!shead.event.empty())
							out_msg += boost::str(boost::format("%1%\r\n") % shead.event);

						if (!shead.expires.empty())
							out_msg += boost::str(boost::format("%1%\r\n") % shead.expires);
						out_msg += "Content-Type: Application/MANSCDP+xml\r\n";
					}
					out_msg += boost::str(boost::format("Content-Length: %1%\r\n\r\n") % shead.content_length);
					return out_msg;
				}
				if (resp_code == e_resp_ack && !_dualk_id.empty())
					out_msg += boost::str(boost::format("Contact: <sip:%1%@%2%:%3%>\r\n") % _dualk_id %_param.local_ip %_param.local_port);

				out_msg += "Content-Length: 0\r\n\r\n";
				boost::shared_ptr<msg_buf> sbuf = boost::make_shared<msg_buf>(out_msg);
				sbuf->_call_id = shead.call_id;
				if(!my_lexical_cast(shead.seq,sbuf->_seq))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
			//	sbuf->_seq = boost::lexical_cast<unsigned int>(shead.seq);
				sbuf->_resend_count = 1;
                sbuf->_scb = HL_STRAND_BIND(&server::msg_send_cb, shared_from_this(), std::placeholders::_1);
				start_write(sbuf);
				return out_msg;
			}

			void handle_invite_msg( sip_head &shead, boost::shared_ptr<std::string> body)
			{
				boost::shared_ptr<play_info> plinfo = boost::make_shared<play_info>();
				typedef boost::tokenizer<boost::char_separator<char> > tokenizer;
				if (!shead.subject.empty())
				{
					boost::char_separator<char> sep(":, ");
					tokenizer tokens(shead.subject, sep);
					int i = 0;
					for (tokenizer::iterator tok_iter = tokens.begin(); tok_iter != tokens.end(); ++tok_iter)
					{
						if (i == 1)
							plinfo->ch_id = *tok_iter;
						if (i == 2)
							plinfo->sender_sn = *tok_iter;
						if (i == 3)
							plinfo->server_id = *tok_iter;
						i++;
					}
				}
				else if(!shead.statu_code.empty())
				{
					boost::char_separator<char> sep(":@");
					tokenizer tokens(shead.statu_code, sep);
					int i = 0;
					for (tokenizer::iterator tok_iter = tokens.begin(); tok_iter != tokens.end(); ++tok_iter)
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "iter=%s, i=%d\n", (*tok_iter).c_str(),i);
						if (i == 1)
							plinfo->ch_id = *tok_iter;
						i++;
					}
					plinfo->server_id = shead.contact_id;
				}
				plinfo->call_id = shead.call_id;
				plinfo->local_ip = _param.local_ip;
				plinfo->dev_id = _param.device_id;
				shead.contact_id = plinfo->ch_id;
				int ret = parse_invite_msg(plinfo, body);
				plinfo->parse_sdp = ret;
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "callid=%s,ip=%s,statu_code=%s,play_type=%d, av_type=%d, chid=%s,stream_type= %d, parse_sdp = %d\n",
					shead.call_id.c_str(), plinfo->local_ip.c_str(), shead.statu_code.c_str(),
					plinfo->play_type, plinfo->av_type, plinfo->ch_id.c_str(),plinfo->stream_type, plinfo->parse_sdp);
				
                handle_invite_intf(plinfo, HL_STRAND_BIND(&server::custom_respon, shared_from_this(), std::placeholders::_1, std::placeholders::_2,  shead));
			}

			void handle_bye_msg(const sip_head &shead)
			{
				send_respon(shead, e_resp_ok);

				boost::shared_ptr<play_info> pl = play_ctrl().get_play_info(shead.call_id);
				if (!pl)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "not found sid\n");

					return;
				}
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "recv bye \n");

				pl->is_bye = true;
				play_ctrl().erase_play_info(shead.call_id);
			}
			
			void handle_info_msg( sip_head &shead, boost::shared_ptr<std::string> body)
			{
				boost::shared_ptr<play_info> pl = play_ctrl().get_play_info(shead.call_id);
				if (!pl)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get error\n");
					return;
				}
				hl::mutex::scoped_lock lock(pl->mut);
				parse_info_msg(pl, body);					
                pl->resp_cb = HL_STRAND_BIND(&server::info_respon, shared_from_this(), std::placeholders::_1, std::placeholders::_2,shead);
			}
			
			void handle_msg( sip_head &shead, boost::shared_ptr<std::string> body)
			{
				bool need_recv = true;
				unsigned int cseq = 0;
				if (!my_lexical_cast(shead.seq, cseq))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
				}
				GB28181_DBG_PRINT(DBG_GB28181_DBG, "recv call_id=%s, msgtype=%d\n", shead.call_id.c_str(), shead.msg_type);

				switch (shead.msg_type)
				{
				case E_msg_sip_respon:
					need_recv = handle_respon_msg(shead, body);
					break;
				case E_msg_sip_invite:
					handle_invite_msg(shead, body);
					break;
				case E_msg_sip_message:
                    handle_xml_intf(body, HL_STRAND_BIND(&server::msg_respon, shared_from_this(), std::placeholders::_1, std::placeholders::_2,  shead), shead);
					break;
				case E_msg_sip_subscribe:
                    handle_xml_intf(body, HL_STRAND_BIND(&server::custom_respon, shared_from_this(), std::placeholders::_1, std::placeholders::_2,  shead), shead);
					break;
				case E_msg_sip_INFO:
					handle_info_msg(shead, body);
					break;
				case E_msg_sip_ACK:
				{
						handle_ack_msg_intf(shead.call_id);
				}
					break;
				case E_msg_sip_BYE:
					handle_bye_msg(shead);
					break;
				default:
					break;
				}
				GB28181_DBG_PRINT(DBG_GB28181_DBG, "needrec=%d\n", need_recv);
				if (need_recv)
				{
					recv_msg();
				}
			}
			
			void handle_receive(const boost::system::error_code& error, std::size_t bytes_transferred )
			{
				HL_STRAND_ENSURE(&server::handle_receive, shared_from_this(), error, bytes_transferred);
				if (_dead)
					return;
				if (error)
				{
					if (_statu_cb)
						_statu_cb(e_network_error);    
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get error, %d, %s\n", error.value(), error.message().c_str());
					//open_udp_socket(HL_STRAND_BIND(&server::connect_handler2, shared_from_this(), _1));
					stop();
					return;
				}
				_recved_len += bytes_transferred;
				if (_recved_len > E_max_sip_request_len)
				{
					_recved_len = 0;
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get msglen(%d)error\n",_recved_len);
					recv_msg();
					return;
				}
				std::string tmp_str(_recv_buf.data(), _recved_len);
				std::size_t found = tmp_str.find("\r\n\r\n");
				if (found == std::string::npos)
				{			
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get msglen(%d)error, msg=%s\n", _recved_len, tmp_str.c_str());
					_recved_len = 0;
					recv_msg();
					return;
				}
				std::string sip_head_str(_recv_buf.data(), found);
				sip_head shead;
				if (!parse_sip_header(sip_head_str, shead))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get msglen(%d)error\n", _recved_len);

					_recved_len = 0;
					recv_msg();

					return;
				}
				//unsigned int body_len = boost::lexical_cast<unsigned int>(shead.content_length);
				
				unsigned int body_len;
				if(!my_lexical_cast(shead.content_length, body_len))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
				    body_len = 0;
				}
				
				if (body_len + found + 4 > E_max_sip_request_len)
				{
					_recved_len = 0;
					recv_msg();
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get msglen(%d)error\n", _recved_len);
					return;
				}
				if (body_len + found + 4 > _recved_len)
				{
					recv_msg();
					return;
				}
				_recved_len = 0;
				std::string tmp;
				if (body_len > 0)
				{
					std::string t(_recv_buf.data() + found + 4, body_len);	
					tmp = t;
				}
				boost::shared_ptr<std::string> body = boost::make_shared<std::string>(tmp);
				if(!tmp.empty())
					GB28181_DBG_PRINT(DBG_GB28181_DBG, "cgb28181 recmsgbody=%s\n", tmp.c_str());
				handle_msg(shead, body);
			}

			void recv_msg()
			{
                _udp_sock.async_receive(boost::asio::mutable_buffer(_recv_buf.data(), E_max_sip_request_len - _recved_len),HL_STRAND_BIND(&server::handle_receive, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void connect_handler(const boost::system::error_code& error)
			{
				HL_STRAND_ENSURE(&server::connect_handler, shared_from_this(),error);
				if (_dead)
					return;
				if (error)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "cgb28181 connect error=%s\n", error.message().c_str());
					_dead = true;
					return;
				}
				
				recv_msg();
				std::string auth_str, call_id;
				start_regist(auth_str, call_id, call_id);
			}
			void make_keepalive_xml(unsigned int sn, std::string &out_str)
			{
				gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
				namespace pt = boost::property_tree;
				pt::ptree ptroot;
				pt::ptree &tree = ptroot.add_child("Notify", pt::ptree());
			
				tree.put("CmdType", "Keepalive");
				tree.put("SN",sn);
				tree.put("DeviceID",_param.device_id);
				tree.put("Status", "OK");
				pt::ptree &node = tree.add_child("Info", pt::ptree());
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					if (strlen(gb_config.channel_nvr_id[i]) > 0)
					{
						if (gb28181_interface::get_channel_state(i) != gb28181_interface::CHN_ONLINE)
						{							
							node.add("DeviceID", gb_config.channel_nvr_id[i]);
                        #if defined(A01_PROJECT)
							if (gb_configf.support_broadcasttalk)
							{
								hl::mutex::scoped_lock lock(audio_id::instance()._mut_vid);
								if ((audio_id::instance()._vid.find(i) != audio_id::instance()._vid.end()) && !audio_id::instance()._vid[i].empty())
								{
									node.add("DeviceID", audio_id::instance()._vid[i]);
								}
							}
                        #endif
						}
					}
				}
				std::ostringstream ostr;
				const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
				
				pt::write_xml(ostr, ptroot, xs);
				out_str = ostr.str();
			}
			void send_heartbeat_msg()
			{
				sip_head shead;
				std::string  msg_str, auth_str, body_str;

				make_keepalive_xml(_sn, body_str);

				shead.msg_type = E_msg_sip_keepalive;
				if(!my_lexical_cast(body_str.size(), shead.content_length))
					GB28181_DBG_PRINT(DBG_GB28181_ERR,"lexcats error!\n");
				//shead.content_length = boost::lexical_cast<std::string>(body_str.size());
				make_sip_head(auth_str, shead, msg_str, 0);

				//mke_test_sip_head(msg_str, body_str.size());
				msg_str += body_str;

				boost::shared_ptr<msg_buf> sbuf = boost::make_shared<msg_buf>(msg_str);
				sbuf->_call_id = shead.call_id;
				sbuf->_seq = _seq;
				sbuf->_sn = _sn;
				sbuf->_msg_type = E_msg_sip_keepalive;
				sbuf->_resend_count = 2;
                sbuf->_scb = HL_STRAND_BIND(&server::msg_send_cb, shared_from_this(), std::placeholders::_1);
				
				//struct timeval currOsTm;
				//gettimeofday(&currOsTm, NULL);
				
				//GB28181_DBG_PRINT(DBG_GB28181_ERR, "************ttt=%u\n",currOsTm.tv_sec);
				start_write(sbuf);
			}
			void msg_time_count()
			{
				BOOST_AUTO(it, _send_msg_bak.begin());

				for (; it != _send_msg_bak.end(); it++)
				{
					if ( it->second->_timeout-- < 1)
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "resendmsg=%s,seq=%d\n", it->second->_str_buf.c_str(), it->second->_seq);

						it->second->_timeout = 5;
						start_write(it->second);
					}				
				}
			}

			void on_timer()
			{
				if (_dead)
					return;
#if 0
				if (_param.expires == 0)
				{
					if (++_unregist_tick > 3)
					{
						//close_internal();
						return;
					}
				}
#endif
		//		GB28181_DBG_PRINT(DBG_GB28181_NO, "debug,step,this=%p,_get_ipaddr_tick=%u,  _param.beatheart_interval=%u, regstatu=%d\n",
		//			this, _get_ipaddr_tick, _param.beatheart_interval, _register_statu);
				_live_count++;
				if (_param.beatheart_interval > 255)
					_param.beatheart_interval = 60;
				if (_param.beatheart_count > 3)
					_param.beatheart_count = 3;
				start_timer();
				if (_param.local_ip.empty())
				{
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "registipempty\n");

					if (++_get_ipaddr_tick > _param.beatheart_interval)
					{
						_get_ipaddr_tick = 0;
						if (!GetIntefaceIpaddr(_param.local_ip, _param.local_intf))
						{
							return;
						}
                        open_udp_socket(HL_STRAND_BIND(&server::connect_handler, shared_from_this(), std::placeholders::_1));
					}
					return;
				}

				if(_count_expire_register-- == 0)
				{
					//_register_statu = false;
					
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "Refreshing registration information, _expires_register = %u, _param.expires =%u\n", _expires_register, _param.expires);
					if( (_expires_register != 0) && (_expires_register != _param.expires))
						_count_expire_register = _expires_register / 2;
					else
						_count_expire_register = _param.expires / 2;		
					start_regist(_expires_register_auth_str, _expires_register_callId, _expires_register_from);
				}
				
				if (_register_statu)
				{
					_sn++;
					if (++_send_heartbeat_tick >= _param.beatheart_interval)
					{
						_send_heartbeat_tick = 0;
						send_heartbeat_msg();
					}
					if (_recv_heartbeat_tick++ > _param.beatheart_interval * _param.beatheart_count)
					{
					//	GB28181_DBG_PRINT(DBG_GB28181_ERR, "regist, beatheart_interval = %d, count=%d\n", _param.beatheart_interval, _param.beatheart_count);

						std::string auth_str, call_id;
						_register_statu = false;
						if (_statu_cb)
							_statu_cb(e_network_error);  
						play_ctrl().clear_play_info();
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "regist, beatheart_interval = %d, count=%d\n", _param.beatheart_interval, _param.beatheart_count);

						start_regist(auth_str, call_id, call_id);
						_recv_heartbeat_tick = 0;
						return;
					}
				}
				else
				{
					bool sendreg = false;
					BOOST_AUTO(it, _send_msg_bak.begin());
					for (; it != _send_msg_bak.end(); ++it)
					{
						if (it->second->_msg_type == E_msg_sip_register && it->second->_resend_count == 1)
						{
							sendreg = true;
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "listresend-msgtype=%d\n", it->second->_msg_type);
							_send_msg_bak.erase(it);
							std::string auth_str, call_id;
							start_regist(auth_str, call_id, call_id);
						}
					}
					if (sendreg)
						return;
					else
					{
						if(_live_count % 20 == 0)
						{
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "resend-msgtype    \n");
							_send_msg_bak.clear();
							std::string auth_str, call_id;
							start_regist(auth_str, call_id, call_id);
						}
						return;
					}
				}
				msg_time_count();
			}
			void connect_handler2(const boost::system::error_code& error)
			{
				if (_dead)
					return;
				if (error)
					return;
				recv_msg();
			}
			void start_timer()
			{
                _timer.expires_from_now(std::chrono::seconds(1));
				_timer.async_wait(HL_STRAND_BIND(&server::on_timer, shared_from_this()));
			}

		public:

			bool GetIntefaceIpaddr(std::string& ip_out, const std::string &intf_name)
			{
				bool ret = false;
				int socketfd = socket(PF_INET, SOCK_DGRAM, 0);
				if (socketfd < 0)
					return ret;

				char data[8192];
				ifconf ifc;
				ifc.ifc_len = sizeof(data);
				ifc.ifc_buf = data;
				if (ioctl(socketfd, SIOCGIFCONF, &ifc) < 0)
				{
					close(socketfd);
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get local ip error\n");
					return ret;
				}

				ifreq* ifr = ifc.ifc_req;
				const size_t nInterfaces = ifc.ifc_len / sizeof(ifreq);
				for (size_t i = 0; i < nInterfaces; ++i)
				{
					ifreq* item = &ifr[i];
					if (ioctl(socketfd, SIOCGIFFLAGS, item) < 0 ||
						(item->ifr_flags & IFF_UP) == 0 ||
						(item->ifr_flags & IFF_LOOPBACK) ||
						strcasestr(item->ifr_name, ":") != NULL ||
						strcasestr(item->ifr_name, "ppp") != NULL)
						continue;

					unsigned char *addr = (unsigned char *)&((sockaddr_in *)(&item->ifr_addr))->sin_addr.s_addr;
					char ip[16];
					sprintf_s(ip, sizeof(ip), "%d.%d.%d.%d", addr[0], addr[1], addr[2], addr[3]);
					if (strcmp(intf_name.c_str(), item->ifr_name) == 0)
					{
						ip_out = ip;
						ret = true;
						break;
					}
				}
				close(socketfd);
				return ret;
			}

			void start(const param_gb28181_t &pconf, restart_cbfun cb, statu_cbfun status_cb)
			{
				HL_STRAND_ENSURE(&server::start, shared_from_this(), pconf, cb, status_cb);
				if (_dead)
					return;
				_param = pconf;
				_param.local_ip.clear();
				_restart_cb = cb;
				_statu_cb = status_cb;
				if (_param.local_intf.empty())
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "gb28181 param error\n");
					return;
				}
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "ccccssscgb28181 start this=%p\n", this);
				start_timer();
				if (!GetIntefaceIpaddr(_param.local_ip, _param.local_intf))
				{
					return;
				}
				else
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "dddgb28181 start this=%p, local-ip=%s, port=%d,server_ip = %s, expir=%d\n", this, _param.local_ip.c_str(), _param.local_port,_param.server_ip.c_str(), _param.expires);
					_count_expire_register = _param.expires / 2;
				}
                open_udp_socket(HL_STRAND_BIND(&server::connect_handler, shared_from_this(), std::placeholders::_1));
			}
			template<typename F>
			void open_udp_socket(const F& handle)
			{
				_udp_sock.close();
				boost::system::error_code ec;
				_udp_sock.open(boost::asio::ip::udp::v4(), ec);
				if (ec)
				{
					_dead = true;
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "gb28181 open udp failed\n");
					return;
				}
				_udp_sock.set_option(boost::asio::ip::udp::socket::reuse_address(true));
				boost::asio::ip::udp::endpoint local_endpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(_param.local_ip), _param.local_port);
			
				_udp_sock.bind(local_endpoint,ec);
				if (ec)
				{
					_dead = true;
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "ipaddr error\n");
					return;
				}
				if (inet_addr(_param.server_ip.c_str())!= INADDR_NONE)
    			{	
					if( parseIP(_param.server_ip))
					{						
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "the server_ip = %s \n",_param.server_ip.c_str());
						_remote_endpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(_param.server_ip), _param.server_port);
						_udp_sock.async_connect(_remote_endpoint, handle);

					}
					else
					{						
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "the server_ip = %s ,invalid\n",_param.server_ip.c_str());						
						return;
					}				
				}
				else
				{
					struct hostent *host = NULL;
				    struct in_addr in;

				    if ((host = gethostbyname(_param.server_ip.c_str())) == NULL)
				    {
				        GB28181_DBG_PRINT(DBG_GB28181_ERR, "gethostbyname error: %s\n", hstrerror(h_errno));
				        return;
				    }

				    if (host->h_addr_list[0] != NULL)
				    {
						char serverIp[64] = {0};
				        in = *((struct in_addr *)host->h_addr_list[0]);
				        if (EOK != strncpy_s(serverIp, 64, (const char *)inet_ntoa(in), 16))
				            GB28181_DBG_PRINT(DBG_GB28181_ERR, "strncpy_s error!\n");
						else
						{
							_param.server_ip = serverIp;
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "the server_ip is host convert to IPv4: %s\n",_param.server_ip.c_str());
							_remote_endpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(_param.server_ip), _param.server_port);
							_udp_sock.async_connect(_remote_endpoint, handle);
						}
				    }			
				}
				
			}

		    bool parseIP(string input)
		    {
		        if (input.size() < 7 || input.size() > 15)
		        {
		            GB28181_DBG_PRINT(DBG_GB28181_ERR, "ip too long!\n");
		            return false;
		        }
		        
		    	boost::xpressive::sregex *rex = NULL;

		    	try 
				{
		    		static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
		    			std::string()+
		    			"(22[0-3]|2[0-1][0-9]|1[0-1][0-9]|12[0-6]|12[8-9]|1[3-9][0-9]|[1-9][0-9]|[1-9]|0[0-9][1-9]|0[1-9][0-9])[.]"+
		    			"(25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9][0-9]|[0-9]|0[0-9][1-9]|0[1-9][0-9])[.]"+
		    			"(25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9][0-9]|[0-9]|0[0-9][1-9]|0[1-9][0-9])[.]"+
		    			"(25[0-4]|2[0-4][0-9]|1[0-9][0-9]|[1-9][0-9]|[1-9]|0[0-9][1-9]|0[1-9][0-9])"
		    		);
		    		rex = &s_rex;
	    		} 
				catch (const boost::xpressive::regex_error& e)
				{
		            GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse fail: %s\n", e.what());
		    		return false;
		        }
		    	
		    	boost::xpressive::smatch what;
		    	if (boost::xpressive::regex_match(input, what, *rex)) 
				{
		    		return true;
		    	}

		    	return false;
		    }

			void unregist()
			{
				HL_STRAND_ENSURE(&server::unregist, shared_from_this());
				if (_dead)
					return;
				std::string auth_str, call_id;

				start_regist(auth_str, call_id, call_id);
			}
			void stop()
			{
				HL_STRAND_ENSURE(&server::stop, shared_from_this());

				if (_dead)
					return;
				_dead = true;
				_udp_sock.close();
				_timer.cancel();
				while (!_send_queue.empty())
					_send_queue.pop();
				_send_msg_bak.clear();
				play_ctrl().clear_play_info();
			}
		};
		class service: public hl::strand::cpu
		{
			boost::shared_ptr<server> sptr;
			param_gb28181_t _conf;
			statu_cbfun _statu_cb;
			boost::asio::steady_timer _stimer;
			bool timer_run = false;
			unsigned int _slive_count = 0;
		private:
			void start_stime()
			{
                _stimer.expires_from_now(std::chrono::seconds(20));
				_stimer.async_wait(HL_STRAND_BIND(&service::on_stimer, this));
			}
			void on_stimer()
			{
				start_stime();
				if (!sptr)
					return;
	
				if (_slive_count == sptr->_live_count)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "restart-GB28181, regstatus=%d, beatheart_interval = %d, count=%d, sptr->_live_count = %d, slive_count = %d\n",
						sptr->_register_statu, _conf.beatheart_interval, _conf.beatheart_count,sptr->_live_count, _slive_count);

					restart();
				}
				_slive_count = sptr->_live_count;
			}
		public:
			service():_stimer(get_strand())
			{

			}

			void start(const param_gb28181_t &pconf, statu_cbfun cb)
			{
				HL_STRAND_ENSURE(&service::start, this, pconf, cb);
				if (!timer_run)
				{
					timer_run = true;
					start_stime();
				}
				_conf = pconf;
				_statu_cb = cb;
				if (sptr)
				{
					sptr->stop();
					sptr.reset();
				}
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "the device is ready to start!\n");
				if (_statu_cb)
					_statu_cb(e_GB28181_open);     
				sptr = boost::make_shared<__detail::server>();
				if (sptr)
					sptr->start(pconf, HL_STRAND_BIND(&service::restart, this), cb);
			}
			void restart()
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, " restart-GB28181\n");
				HL_STRAND_ENSURE(&service::restart, this);
				if (!_conf.server_ip.empty() && _conf.server_port != 0)
				{
					if (sptr)
					{
						sptr->stop();
						sptr.reset();
					}
					sptr = boost::make_shared<__detail::server>();
					if (sptr)
						sptr->start(_conf, HL_STRAND_BIND(&service::restart, this), _statu_cb);
				}
				else
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "serveripaddr error, restart failed\n");
				}
			}
			void stop()
			{
				HL_STRAND_ENSURE(&service::stop, this);
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "GB28181-stop\n");
				if (_statu_cb)
					_statu_cb(e_GB28181_close);   
				if (sptr)
				{
					sptr->stop();
				}
				sptr.reset();
			}
		};
		restart_cbfun server::_restart_cb = NULL;
	}

	static __detail::service &north_server()
	{
		static __detail::service st;
		return st;
	}

}
