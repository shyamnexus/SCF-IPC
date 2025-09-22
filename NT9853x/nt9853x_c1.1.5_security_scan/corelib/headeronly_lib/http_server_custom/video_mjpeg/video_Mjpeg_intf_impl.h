#pragma once
#include <rs_common/RSFrame.h>
#include <http_server_custom/common/common.h>
#include <http_server_custom/common/digest_auth_client.h> 
#include <http_server_custom/video_mjpeg/video_Mjpeg_intf.h>
#include <web/common/base64.h>
namespace hl
{
	namespace http_server_custom
	{
		namespace Media_getVideo_Mjpeg
		{
			//static const char *HTTP_CONTENT = "Content-Length: ";
			static const char* ENTER = "\r\n";
			static const char* AUTH = "WWW-Authenticate: ";

			std::string& boundarytype()
			{
				static std::string _boundarytype;
				return _boundarytype;
			}

			bool HttpFindNumStr(const char* srcStr, const char* leftStr, const char* rightStr, std::vector<char>& result)
			{
				const char* start, * end;

				start = strstr(srcStr, leftStr);
				if (!start)
					return false;

				start += strlen(leftStr);
				end = strstr(start, rightStr);
				if (!end)
					return false;

				result.reserve(end - start);
				result.insert(result.end(), start, end);
				return true;
			}

			auto_data_callback::~auto_data_callback()
			{
				if (data_cb)
				{
					std::string data = NULL;
					size_t size = 0;
					data_cb(data, size);
				}

				if (auth_cb)
				{
					std::string s;
					auth_cb(s);
				}
			}

			connetion::connetion(const request_param& param, const data_callback& data_cb, unsigned int timeout_secont, const std::string write_buf, const auth_callback& auth_cb, const clientclose_callback& clicb)
				:  _timer(get_strand()), _socket(get_strand())
			{
				_param.ip.assign(param.ip);
				_param.port = param.port;
				_param.url.assign(param.url);
				_param.username.assign(param.username);
				_param.passwd.assign(param.passwd);
				_auto_cb.data_cb = data_cb;
				_timeout = timeout_secont;
				_auto_cb.auth_cb = auth_cb;
				_write_buf.assign(write_buf);
				_dead = false;
				flag = 0;
				_IsRecvData = false;
				memset(_buf, '\0', sizeof(_buf));
				_clicb = clicb;
				framedatas.reserve(70 * 1024);
				std::cout << "<" << __FUNCTION__ << ">" << "[" << __LINE__ << "]" << "start http client conntion" << std::endl;

			}

			connetion::~connetion()
			{
				close();
				std::cout << "<" << __FUNCTION__ << ">" << "[" << __LINE__ << "]" << "stop http client conntion" << std::endl;
			}

			void connetion::client_close()
			{
				HL_STRAND_ENSURE(&connetion::client_close, shared_from_this());
				close();
			}

			void connetion::close()
			{
				if (!_dead)
				{
					_auto_cb.data_cb = NULL;
					_auto_cb.auth_cb = NULL;
					_dead = true;
					_timer.cancel();
					_socket.close();
				}
			}

#include <boost/asio/yield.hpp>
			void connetion::start(const boost::system::error_code& error_code)
			{
				if (_dead)
				{
					close();
					return;
				}

				reenter(_cor1)
				{
					do {
						printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
						start_timer();
						_clicb(std::bind(&connetion::client_close, shared_from_this()));
						yield connet();
						if (error_code)
						{
							std::cout << __FUNCTION__ << "connet fail, error_code:" << error_code.message() << std::endl;
							break;
						}

						std::cout << "Connection Sucesse" << std::endl;
						yield write();
						if (error_code)
						{
							std::cout << __FUNCTION__ << "write fail, error_code:" << error_code.message() << std::endl;
							break;
						}

						std::cout << "write Sucesse" << std::endl;
						yield read();
						_auto_cb.auth_cb = NULL;
						_auto_cb.data_cb = NULL;
					} while (false);
					close();
				};
			}
#include <boost/asio/unyield.hpp>

			void connetion::start_timer()
			{
				_timer.expires_from_now(std::chrono::seconds(_timeout));
				_timer.async_wait(std::bind(&connetion::on_timer, shared_from_this()));
			}

			void connetion::on_timer()
			{
				if (!_IsRecvData)
					close();
				else
				{
					_IsRecvData = false;
					start_timer();
				}
			}

			void connetion::resolve(const boost::system::error_code& err, boost::asio::ip::tcp::resolver::iterator endpoint_iterator,
				std::shared_ptr<boost::asio::ip::tcp::resolver>)
			{
				if (_dead)
					return;

				if (err)
				{
					printf("resolve fail, error_code: %s\n", err.message().c_str());
					close();
					return;
				}

				boost::asio::async_connect(_socket, endpoint_iterator, std::bind(&connetion::start, shared_from_this(), std::placeholders::_1));
			}

			void connetion::connet()
			{
				char port[8] = { '\0' };
				sprintf(port, "%d", _param.port);
				auto resolver = std::make_shared<boost::asio::ip::tcp::resolver>(get_strand());

				boost::asio::ip::tcp::resolver::query query(_param.ip, port);
				resolver->async_resolve(query, std::bind(&connetion::resolve, shared_from_this(), std::placeholders::_1, std::placeholders::_2, resolver));
			}

			void connetion::write()
			{
				//std::cout << __FUNCTION__ << "write:" << _write_buf << std::endl;
				boost::asio::async_write(_socket, boost::asio::buffer(_write_buf), std::bind(&connetion::start, shared_from_this(), std::placeholders::_1));
			}

			boost::tribool connetion::parse()
			{
				std::string::size_type pos;
				std::vector<char> result;

				if (strstr(&_msg_buf.front(), "Login error"))
				{
					_auto_cb.auth_cb = NULL;
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					return false;
				}


				if (strstr(&_msg_buf.front(), "200 OK") == NULL)
				{
					if (HttpFindNumStr(&_msg_buf.front(), AUTH, ENTER, result))
					{
						result.push_back('\0');
						std::string s;
						s.assign(result.data());
						if (!_auto_cb.auth_cb(s))
						{
							_auto_cb.data_cb = NULL;
						}
						_auto_cb.auth_cb = NULL;
					}
					return false;
				}
				result.clear();


				if (strstr(&_msg_buf.front(), "multipart") != NULL)
				{

					if (!HttpFindNumStr(&_msg_buf.front(), "Content-Type: ", ENTER, result))
					{
						result.clear();
						if (!HttpFindNumStr(&_msg_buf.front(), "Content-Type:", ENTER, result))
						{
							printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
							return false;
						}
					}
					result.push_back('\0');
					boundarytype().assign(result.data());
					if ((pos = boundarytype().find("boundary=")) != std::string::npos)
					{
						boundarytype().erase(0, pos + strlen("boundary="));
						boundarytype().insert(0, 2, '-');
					}
				}

				result.clear();
				return true;
			}

			void connetion::recvframedata(void* data, size_t size)
			{
				size_t pos1 = 0;
				//size_t pos2 = 0;	
				framedatas.append((char*)data, size);
				if (framedatas.find("multipart") != std::string::npos)
				{
					if ((pos1 = framedatas.find(boundarytype() + "\r\n")) != std::string::npos)
					{
						framedatas.erase(0, pos1 + boundarytype().size() + 2);
					}
				}
				else
				{
					if ((pos1 = framedatas.find("\r\n" + boundarytype() + "\r\n")) != std::string::npos || (pos1 = framedatas.find(boundarytype() + "\r\n")) != std::string::npos)
					{
						std::string sendframedata;
						sendframedata.reserve(pos1 + 1);
						sendframedata.assign(framedatas, 0, pos1);
						framedatas.erase(0, pos1 + boundarytype().size() + 2);
						_auto_cb.data_cb(sendframedata, sendframedata.size());
						sendframedata.clear();
					}

				}
			}

#include <boost/asio/yield.hpp>
			void connetion::read(const boost::system::error_code& error_code, size_t bytes_transferred)
			{
				if (_dead)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					close();
					return;
				}

				if (error_code)
				{
					std::cout << __FUNCTION__ << "read fail, error_code:" << error_code.message() << std::endl;
					start(error_code);
					return;
				}
				reenter(_cor2)
				{
					while (1)
					{
						yield _socket.async_read_some(boost::asio::buffer(_buf, sizeof(_buf)),
							std::bind(&connetion::read, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

						if (_buf != NULL)
						{
							_IsRecvData = true;
							if (flag == 0)
							{
								flag = 1;
								_msg_buf.insert(_msg_buf.end(), _buf, _buf + bytes_transferred);
								_result = parse();
								if (!_result)
								{
									close();
									return;
								}
							}
							recvframedata(_buf, bytes_transferred);
						}
						memset(_buf, '\0', sizeof(_buf));
					}
					start();
				};

			}
#include <boost/asio/unyield.hpp>

			reconnet::reconnet(const request_param& param, const data_callback& cb, unsigned int timeout_secont, const clientclose_callback& clicb)
			{
				_clicb = clicb;
				_param.ip.assign(param.ip);
				_param.port = param.port;
				_param.url.assign(param.url);
				_param.username.assign(param.username);
				_param.passwd.assign(param.passwd);
				_cb = cb;
				_timeout = timeout_secont;
				_once = 0;
				memset(auth_dst, '\0', sizeof(auth_dst));
			}

			void reconnet::start()
			{
				std::string write_buf;
				write_buf.reserve(512);
				write_buf.append("GET").append(" ").append(_param.url).append(" ").append("HTTP/1.1").append("\r\n");
				write_buf.append("Host: ").append(_param.ip).append("\r\n");
				write_buf.append("Connection: keep-alive").append("\r\n");

				if (strlen((const char*)auth_dst) > 0)
				{
					write_buf.append("Authorization: ").append((char*)auth_dst).append("\r\n");;
				}

				write_buf.append("\r\n");
				std::make_shared<connetion>(_param, _cb, _timeout, write_buf, std::bind(&reconnet::auth_cb, shared_from_this(), std::placeholders::_1), _clicb)->start();
			}

			bool reconnet::auth_cb(const std::string& s)
			{
				std::cout << s << std::endl;

				if (_once >= 1)
					return true;

				_once++;
				if (s.size() == 0)
					return false;

				if (strstr(s.c_str(), "Digest"))
				{
					std::string resp;
					std::map < std::string, std::string >  map_challengeDetails;

					hl::crypto::challenge2auth(s.c_str(), _param.username.c_str(),
						_param.passwd.c_str(), _param.ip.c_str(), _param.url.c_str(), "GET", resp, map_challengeDetails);

					sprintf((char*)auth_dst, "%s", resp.c_str());
					start();
				}
				else if (strstr(s.c_str(), "Basic"))
				{
					unsigned char src[64] = { '\0' };
					//unsigned char dst[256] = { '\0' };
					sprintf((char*)src, "%s:%s", _param.username.c_str(), _param.passwd.c_str());

					std::string decode = web::base64::encode((char*)src, strlen((char*)src));
					sprintf((char*)auth_dst, "Basic %s", decode.c_str());
					std::cout << auth_dst << std::endl;
					start();
				}
				else
				{
					std::string data = NULL;
					size_t size = 0;
					_cb(data, size);
				}

				return false;
			}

			void request::start(const request_param& param, const data_callback& cb, unsigned int timeout_secont, const clientclose_callback& clicb)
			{
				HL_STRAND_ENSURE(&request::start, shared_from_this(), param, cb, timeout_secont, clicb);
				std::make_shared<reconnet>(param, cb, timeout_secont, clicb)->start();
			}

			sub_mtp_info::sub_mtp_info(const char* picbuf, size_t picsize)
			{
				if (picbuf != NULL)
				{
					submtpbuf = boost::make_shared<buf_type>();
					unsigned int  head_len = 0;
					char head[128] = { '\0' };
					const char boud[] = "\r\n--myboundary\r\n"; // BOUNDATY;

					head_len = sprintf(head, "Content-Type: image/jpeg\r\nContent-Length: %zu\r\n\r\n", picsize);
					submtpbuf->reserve(head_len + picsize + sizeof(boud) - 1);
					submtpbuf->insert(submtpbuf->end(), head, head + head_len);
					submtpbuf->insert(submtpbuf->end(), picbuf + sizeof(RSFrameHead), picbuf + picsize);
					submtpbuf->insert(submtpbuf->end(), boud, boud + sizeof(boud) - 1);
				}
			}

			_sub_mtp_info::_sub_mtp_info(const char* picbuf, size_t picsize)
			{
				if (picbuf != NULL)
				{
					submtpbuf = boost::make_shared<buf_type>();
					const char boud[] = "\r\n--myboundary";
					submtpbuf->reserve(picsize + sizeof(boud) - 1);
					submtpbuf->insert(submtpbuf->end(), picbuf, picbuf + picsize);
					submtpbuf->insert(submtpbuf->end(), boud, boud + sizeof(boud) - 1);
				}
			}


			
			previewMjpeg_handle::previewMjpeg_handle()
			{
				_streamtype = 2;
				_dead = false;
				_info.isLuxIpc = false;
				_reader = hl::uuid_generator::gen();
				_req = std::make_shared<request>();
				_handle = NULL;
				__handle = this;
				has_data = false;
				_close_cb = 0;
				MaxQueueSize = 10;
				IsClientClose = false;
				printf("<%s> [%d] cread previewMjpeg handle\n", __FUNCTION__, __LINE__);

			}
			previewMjpeg_handle::~previewMjpeg_handle()
			{
				printf("<%s> [%d] delete previewMjpeg handle\n", __FUNCTION__, __LINE__);
				_close_cb = 0;
			}

			void previewMjpeg_handle::readjson()
			{
				doc.AddMember("type", "av", doc.GetAllocator());
				rapidjson::Value object_node_id(rapidjson::kObjectType);
				printf("<%s>:<%d>�� _channel = %d\n", __FUNCTION__, __LINE__, _channel);
				object_node_id.AddMember("channel", _channel, doc.GetAllocator());
				object_node_id.AddMember("type", 2, doc.GetAllocator());
				doc.AddMember("id", object_node_id, doc.GetAllocator());

				rapidjson::Value object_node_info(rapidjson::kObjectType);
				object_node_info.AddMember("reader", _reader, doc.GetAllocator());
				doc.AddMember("info", object_node_info, doc.GetAllocator());
				_ar.start(doc);
			}

			void previewMjpeg_handle::close()
			{
				HL_STRAND_ENSURE(&previewMjpeg_handle::close, shared_from_this());
				if (!_dead)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					if (_close_cb)
					{
						_close_cb();
					}
					_ar.stop();
					_dead = true;
					_conn->done(false);
					_conn.reset();

				}
			}

			void previewMjpeg_handle::previewMjpeg_sender_internal()
			{
				if (_dead)
					return;

				_ar.read(std::bind(&previewMjpeg_handle::read_callback_internal, shared_from_this(), std::placeholders::_1));
			}

			void previewMjpeg_handle::read_callback_internal(const rs_buffer::weak_buffer& wb)
			{
				HL_STRAND_ENSURE(&previewMjpeg_handle::read_callback_internal, shared_from_this(), wb);
				if (_dead)
					return;
				rs_buffer::shared_buffer sb = wb;
				//		_qqq.push(sb);	
				unsigned char* p = (unsigned char*)sb.data();
				RSFrameHead* rh = (RSFrameHead*)p;
				if (rh && rh->FrameType != RSAFrame)
				{
					sub_mtp_info new_sub_mtp_info((char*)rh, rh->FrameSize + sizeof(RSFrameHead));
					_new_sub_mtp_info = new_sub_mtp_info;
					previewMjpeg_sender(true, _conn);
				}
				else
					previewMjpeg_sender_internal();
			}

			bool previewMjpeg_handle::redirect(const hl::http::server::connection_ptr& conn)
			{
				//std::cout << "---" <<conn->req.uri << std::endl;
				//std::cout << "---" <<conn->req.query << std::endl;

				if (conn->req.query() == "")
					return false;

				if (strstr(conn->req.query().c_str(), "@"))
					return true;
				conn->rep->set_code(conn->rep->found);

				std::string new_url;
				new_url.append(conn->req.path()).append(conn->req.query()).append("@").append(hl::uuid_generator::gen());
				conn->rep->set_header("Location", new_url);
				conn->write_reply(NULL, true);
				return false;
			}

			bool previewMjpeg_handle::pares(char* src, unsigned int& dst, const char* field)
			{
				char* p = strstr(src, field);
				if (!p) return false;

				p += strlen(field);
				char param[32] = { '\0' };
				for (unsigned int i = 0; i < sizeof(param); i++)
				{
					char* tp = p + i;

					if (*tp == '\0' || *tp == '&' || *tp == '@')
						break;

					if (*tp > '9' || *tp < '0')
					{
						std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
						return false;
					}

					*(param + i) = *tp;
				}

				dst = atoi(param);
				return true;
			}

			bool previewMjpeg_handle::get_video_para(const hl::http::server::connection_ptr& conn)
			{
				char* p = (char*)conn->req.query().c_str();
				if (p == NULL)
				{
					std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
					return false;
				}

				if (!pares(p, _channel, "channelid="))  return false;
				if (!pares(p, _fps, "Frames="))     return false;
				if (_channel > 0)
					_channel = _channel - 1;
				else
					return false;
				return true;
			}

			bool previewMjpeg_handle::UserAuthor(const hl::http::server::connection_ptr& conn)
			{
				Web_AuthorParam_t Author;
				memset(&Author, 0, sizeof(Web_AuthorParam_t));
				const char* AuthorizationValue = conn->req.get_header_value("authorization").c_str();
				if (NULL != strstr(AuthorizationValue, "Basic"))
				{
					AuthorizationValue += 6;
					hl::http_server_custom::ParseClientBase(AuthorizationValue, Author.UserName, Author.PassWd);
					int ret;
					hl::http_server_custom::HttpLoginConfig(&Author, ret);
					if (ret == 0)
					{
						return true;
					}
					else
					{
						_conn->rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
						_conn->rep->set_code(_conn->rep->unauthorized);
						_conn->write_reply(NULL, true);
					}
					return false;
				}
				else
				{
					std::string s;
					bool is_invok_auth2 = false;
					user_auth::auth_result_2 ar2 = digest_server::authenticate(conn->req.get_header_value("authorization"), s, conn->req.method(), conn->remote_ip(), is_invok_auth2, parse_details::rfc2617, parse_details::protocol::http);
					if (ar2.result != user_auth::RES_OK)
					{
						if (is_invok_auth2)
							conn->rep->set_code(conn->rep->bad_request);
						else
						{
							conn->rep->set_code(conn->rep->unauthorized);
							conn->rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
							conn->rep->set_header("WWW-Authenticate", s.c_str());
						}

						conn->write_reply(NULL, true);
						return false;
					}

					return true;
				}
			}

			void previewMjpeg_handle::go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				HL_STRAND_ENSURE(&previewMjpeg_handle::go, shared_from_this(), result, conn, body);
				previewMjpeg_sender(result, conn, body);
			}

#include <boost/asio/yield.hpp>

			void previewMjpeg_handle::previewMjpeg_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!result || _dead)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					close();
					return;
				}

				reenter(this)
				{
					_conn = conn;

					if (!UserAuthor(conn))
					{
						printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
						close();
						return;
					}
						
					if (!get_video_para(conn))
					{
						printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
						_conn->rep->set_code(_conn->rep->bad_request);
						_conn->write_reply(NULL, true);
						close();
						return;
					}
						
					if (!start(_channel, _streamtype, _fps, _info))
					{
						printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
						_conn->rep->set_code(_conn->rep->bad_request);
						_conn->write_reply(NULL, true);
						close();
						return;
					}
						
					conn->set_data_callback(HL_STRAND_BIND(&previewMjpeg_handle::previewMjpeg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					conn->set_close_notify(HL_STRAND_BIND(&previewMjpeg_handle::close, shared_from_this()));
					yield conn->auth_result(true, true);
						
					//conn->rep->set_header("Authorization-Info", add_nest_head);
					conn->rep->set_header("Content-Type", "multipart/x-mixed-replace; boundary=myboundary");
					conn->rep->set_content_length(0, true);
					yield conn->write_reply(HL_STRAND_BIND(&previewMjpeg_handle::previewMjpeg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					yield conn->write("--myboundary\r\n", strlen("--myboundary\r\n"), HL_STRAND_BIND(&previewMjpeg_handle::previewMjpeg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

					if (_info.isLuxIpc)
					{
						printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
						param.ip.assign(_info.ip);
						param.port = _info.port;
						param.url.assign("/cgi-bin/mjpg/video.cgi?subtype=2&channel=0");
						param.username.assign(_info.username);
						param.passwd.assign(_info.passwd);
						yield _req->start(param, std::bind(&previewMjpeg_handle::data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2), 30, std::bind(&previewMjpeg_handle::client_close_cb, shared_from_this(), std::placeholders::_1));

						while (1)
						{
							if (qsub_mtp_info.empty())
							{
								yield has_data = false;
								continue;
							}

							spsub_mtp_info = qsub_mtp_info.front();
							qsub_mtp_info.pop();
							yield conn->write((char*)spsub_mtp_info->submtpbuf->data(), spsub_mtp_info->submtpbuf->size(), HL_STRAND_BIND(&previewMjpeg_handle::previewMjpeg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						}
					}
					else
					{
						printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
						readjson();
						while (1)
						{
							yield previewMjpeg_sender_internal();
							yield conn->write((char*)_new_sub_mtp_info.submtpbuf->data(), _new_sub_mtp_info.submtpbuf->size(), HL_STRAND_BIND(&previewMjpeg_handle::previewMjpeg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						}
					}
				}
			}

			void previewMjpeg_handle::client_close_cb(close_callback close_cb)
			{
				HL_STRAND_ENSURE(&previewMjpeg_handle::client_close_cb, shared_from_this(), close_cb);
				_close_cb = close_cb;
			}

			void previewMjpeg_handle::data_cb(std::string& data, size_t size)
			{
				if (data.empty())
					return;

				boost::shared_ptr<_sub_mtp_info> new_sub_mtp_info = boost::make_shared<_sub_mtp_info>(data.c_str(), size);
				data_cb_internal(new_sub_mtp_info);
			}


			void previewMjpeg_handle::data_cb_internal(boost::shared_ptr<_sub_mtp_info> new_sub_mtp_info)
			{
				HL_STRAND_ENSURE(&previewMjpeg_handle::data_cb_internal, shared_from_this(), new_sub_mtp_info);

				if (_dead)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					close();
					return;
				}
				if (qsub_mtp_info.size() > MaxQueueSize)
				{
					while (!qsub_mtp_info.empty())
						qsub_mtp_info.pop();
				}
				qsub_mtp_info.push(new_sub_mtp_info);

				if (!has_data)
				{
					has_data = true;
					previewMjpeg_sender(true, _conn);
				}
			}

			void previewMjpeg_handle::on_device_cb(void* data, size_t size)
			{
				if (!data)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					close();
					return;
				}
				sub_mtp_info new_sub_mtp_info((char*)data, (size_t)size);
				on_device_cb_internal(new_sub_mtp_info);
			}

			void previewMjpeg_handle::on_device_cb_internal(const sub_mtp_info& new_sub_mtp_info)
			{
				HL_STRAND_ENSURE(&previewMjpeg_handle::on_device_cb_internal, shared_from_this(), new_sub_mtp_info);
				if (_dead)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					close();
					return;
				}
				_new_sub_mtp_info = new_sub_mtp_info;
				previewMjpeg_sender(true, _conn);

			}
	

			void previewMjpeg_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				std::make_shared<previewMjpeg_handle>()->go(result, conn, body);
			}

			void register_media_getVideo_service(bool is_internal)
			{
				std::cout << "[" << __FILE__ << "] " << "welcome to use media_getVideo library !!!" << std::endl;
				hl::http::server::register_request_handler("/cgi-bin/media_getVideoMjpeg.do", HL_STRAND_BIND(previewMjpeg_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
			}
		}
	}
}
