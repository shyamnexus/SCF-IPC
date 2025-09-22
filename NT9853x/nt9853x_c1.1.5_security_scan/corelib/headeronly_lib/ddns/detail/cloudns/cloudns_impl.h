#pragma once
#include <boost/format.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/logic/tribool.hpp>
#include <boost/asio.hpp>
#include <hl/json.h>
#include <hl/random_connect/random_connect.h>
#include <ddns/detail/ddns_dbg.h>
#include "cloudns.h"
#define DDNS_DBG_CLOUDNS(...) DDNS_DBG("CLOUDNS", ##__VA_ARGS__)
namespace ddns
{
	namespace cloudns
	{
		struct __ddns;
		typedef ho::net_service2<__ddns> cloudns_service;
		class cloudns : public std::enable_shared_from_this<cloudns>,public boost::asio::coroutine
		{
			enum cloudns_operation
			{
				DDNS,
				POLL,
				STOP
			};

			bool _dead{ false };
			boost::tribool _v4_poll_state{ boost::indeterminate };
			boost::tribool _v6_poll_state{ boost::indeterminate };
			std::string _a_record_id;//a=ipv4
			std::string _aaaa_record_id;//aaaa=ipv6
			std::string _a_url;
			std::string _aaaa_url;
			cloudns_param _ddns_param;
			cloudns_operation _operation;
			random_connect::resolver_param _resolver_param;

			void chunk_parse(const std::string& chunk, std::string& out)
			{
				std::string line;
				std::vector<std::string> lines;
				for (auto it = chunk.begin(); it != chunk.end(); it++)
				{
					if (*it != '\r' && *it != '\n')
						line.push_back(*it);
					else
					{
						if ((*it == '\r') && (it++ == chunk.end() || *it != '\n'))
							break;
						if (line.empty())
							continue;
						lines.emplace_back(line);
						line.clear();
					}
				}
				if (lines.size() >= 2 && (size_t)(std::stoi(lines[0], nullptr, 16)) == lines[1].size())
					out = lines[1];
			}

			void parse_add_record(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf,bool ipv6)
			{
				auto self = shared_from_this();
				DDNS_DBG_CLOUDNS("parse_add_record start!");
				boost::asio::post(cloudns_service::get_io_service(), [this, self, ptr, buf,ipv6]() {
					if (_dead)
						return;
					if (buf->empty())
					{
						DDNS_DBG_CLOUDNS("send content error! random_connect try over!");
						random_connect::close(ptr);
						close(false, _operation);
						return;
					}
					std::string body(buf->data());
					if (body.find("\r\n\r\n") != body.npos)
					{
						body = body.substr(body.find("\r\n\r\n") + 4);
						std::string json_body;
						if (body.find("Success") != body.npos)
							json_body = body.substr(body.find('{'), body.find('}') - 2);
						else
							json_body = body.substr(body.find('{'), body.find('}') - 1);
						random_connect::close(ptr);
						hl::json::document doc;
						if (doc.Parse(json_body).HasParseError())
						{
							DDNS_DBG_CLOUDNS("add record json body parse error! json:%s\n", json_body.data());
							close(false, _operation);
							return;
						}
						if (doc.HasMember("data"))
						{
							const hl::json::Value& dt = doc["data"];
							if (!dt.IsObject())
							{
								DDNS_DBG_CLOUDNS("get record_id json body parse error!");
								close(false, _operation);
								return;
							}
							if (dt.HasMember("id"))
							{
								const hl::json::Value& id = dt["id"];
								if (ipv6)
									_aaaa_record_id = boost::lexical_cast<std::string>(id.GetInt());
								else
									_a_record_id = boost::lexical_cast<std::string>(id.GetInt());
								go();
								return;
							}
						}
						if (doc.HasMember("statusDescription"))
						{
							const hl::json::Value& description = doc["statusDescription"];
							DDNS_DBG_CLOUDNS("%s\n", description.GetString());
							close(false, _operation);
							return;
						}
					}
					DDNS_DBG_CLOUDNS("unknow error");
					close(false, _operation);
					return; 
				});
				DDNS_DBG_CLOUDNS("parse_add_record end!");
			}

			void parse_dynamic_url(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf, bool ipv6)
			{
				auto self = shared_from_this();
				DDNS_DBG_CLOUDNS("parse_dynamic_url start!");
				boost::asio::post(cloudns_service::get_io_service(), [this, self, ptr, buf, ipv6]() {
					if (_dead)
						return;
					if (buf->empty())
					{
						DDNS_DBG_CLOUDNS("send content error! random_connect try over!");
						random_connect::close(ptr);
						close(false, _operation);
						return;
					}
					std::string body(buf->data());
					if (body.find("\r\n\r\n") != body.npos)
					{
						body = body.substr(body.find("\r\n\r\n") + 4);
						auto json_body = body.substr(body.find('{'), body.find('}') - 1);
						random_connect::close(ptr);
						hl::json::document doc;
						if (doc.Parse(json_body).HasParseError())
						{
							DDNS_DBG_CLOUDNS("dynamic url json body parse error! json:%s\n",json_body.data());
							close(false, _operation);
							return;
						}
						if (doc.HasMember("url"))
						{
							const hl::json::Value& url = doc["url"];
							if (ipv6)
								_aaaa_url = url.GetString();
							else
								_a_url = url.GetString();
							go();
							return;
						}
						if (doc.HasMember("statusDescription"))
						{
							const hl::json::Value& description = doc["statusDescription"];
							DDNS_DBG_CLOUDNS("%s\n", description.GetString());
							close(false, _operation);
							return;
						}
					}
					DDNS_DBG_CLOUDNS("unknow error");
					close(false, _operation);
					return;
				});
				DDNS_DBG_CLOUDNS("parse_dynamic_url end!");
			}

			void parse_get_records(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf,bool ipv6)
			{
				auto self = shared_from_this();
				DDNS_DBG_CLOUDNS("parse_get_records start!");
				boost::asio::post(cloudns_service::get_io_service(), [this, self, ptr, buf, ipv6]() {
					if (_dead)
						return;
					if (buf->empty())
					{
						DDNS_DBG_CLOUDNS("send content error! random_connect try over!");
						random_connect::close(ptr);
						close(false, _operation);
						return;
					}
					std::string body(buf->data());
					if (body.find("\r\n\r\n") != body.npos)
					{
						body = body.substr(body.find("\r\n\r\n") + 4);
						std::string json_body;
						chunk_parse(body, json_body);
						random_connect::close(ptr);
						hl::json::document doc;
						if (doc.Parse(json_body).HasParseError())
						{
							DDNS_DBG_CLOUDNS("get records list json body parse error! json:%s\n",json_body.data());
							close(false, _operation);
							return;
						}
						if (doc.HasMember("statusDescription"))
						{
							const hl::json::Value& description = doc["statusDescription"];
							DDNS_DBG_CLOUDNS("%s\n", description.GetString());
							close(false, _operation);
							return;
						}
						if (!ipv6)
						{
							if (doc.IsObject())
							{
								for (auto it = doc.MemberBegin(); it != doc.MemberEnd(); ++it)
								{
									if(it->name.IsString())
									{
										_a_record_id = it->name.GetString();
										break;
									}
								}
							}
						}
						else
						{
							if (doc.IsObject())
							{
								for (auto it = doc.MemberBegin(); it != doc.MemberEnd(); ++it)
								{
									if (it->name.IsString())
									{
										_aaaa_record_id = it->name.GetString();
										break;
									}
								}
							}
						}
						go();
						return;
					}
					DDNS_DBG_CLOUDNS("unknow error");
					close(false, _operation);
					return;
				});
				DDNS_DBG_CLOUDNS("parse_get_records end!");
			}

			void parse_change_record_status(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
			{
				auto self = shared_from_this();
				DDNS_DBG_CLOUDNS("parse_change_record_status start!");
				boost::asio::post(cloudns_service::get_io_service(), [this, self, ptr, buf]() {
					if (_dead)
						return;
					if (buf->empty())
					{
						DDNS_DBG_CLOUDNS("send content error! random_connect try over!");
						random_connect::close(ptr);
						close(false, _operation);
						return;
					}
					std::string body(buf->data());
					if (body.find("\r\n\r\n") != body.npos)
					{
						body = body.substr(body.find("\r\n\r\n") + 4);
						auto json_body = body.substr(body.find('{'), body.find('}') - 1);
						random_connect::close(ptr);
						hl::json::document doc;
						if (doc.Parse(json_body).HasParseError())
						{
							DDNS_DBG_CLOUDNS("change record state json body parse error! json:%s\n", json_body.data());
							close(false, _operation);
							return;
						}
						if (doc.HasMember("status") && doc.HasMember("statusDescription"))
						{
							const hl::json::Value& description = doc["statusDescription"];
							const hl::json::Value& status = doc["status"];
							if (status.GetString() == std::string("Success"))
							{
								go();
								return;
							}
							else
							{
								DDNS_DBG_CLOUDNS("change record state failed reason:%s\n", description.GetString());
								close(false, _operation);
								return;
							}
						}
					}
					DDNS_DBG_CLOUDNS("unknow error");
					close(false, _operation);
					return;
				});
				DDNS_DBG_CLOUDNS("parse_change_record_status end!");
			}

			void parse_delete_record(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
			{
				auto self = shared_from_this();
				DDNS_DBG_CLOUDNS("parse_delete_record start!");
				boost::asio::post(cloudns_service::get_io_service(), [this, self, ptr, buf]() {
					if (_dead)
						return;
					if (buf->empty())
					{
						DDNS_DBG_CLOUDNS("send content error! random_connect try over!");
						random_connect::close(ptr);
						close(false, _operation);
						return;
					}
					std::string body(buf->data());
					if (body.find("\r\n\r\n") != body.npos)
					{
						body = body.substr(body.find("\r\n\r\n") + 4);
						auto json_body = body.substr(body.find('{'), body.find('}') - 1);
						random_connect::close(ptr);
						hl::json::document doc;
						if (doc.Parse(json_body).HasParseError())
						{
							DDNS_DBG_CLOUDNS("delete record  json body parse error! json:%s\n", json_body.data());
							close(false, _operation);
							return;
						}
						if (doc.HasMember("status") && doc.HasMember("statusDescription"))
						{
							const hl::json::Value& description = doc["statusDescription"];
							const hl::json::Value& status = doc["status"];
							if (status.GetString() == std::string("Success"))
							{
								go();
								return;
							}
							else
							{
								DDNS_DBG_CLOUDNS("delete record failed reason:%s\n", description.GetString());
								close(false, _operation);
								return;
							}
						}
					}
					DDNS_DBG_CLOUDNS("unknow error");
					close(false, _operation);
					return;
				});
				DDNS_DBG_CLOUDNS("parse_delete_record end!");
			}

			void result_cb(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf, bool ipv6)
			{
				auto self = shared_from_this();
				DDNS_DBG_CLOUDNS("result_cb start!");
				boost::asio::post(cloudns_service::get_io_service(), [this, self, ptr, buf, ipv6]() {
					if (_dead)
						return;
					if (buf->empty())
					{
						if (ipv6)
							_v6_poll_state = false;
						else
							_v4_poll_state = false;
						random_connect::close(ptr);
						DDNS_DBG_CLOUDNS("send content error! random_connect try over!");
						go();
						return;
					}
					std::string body(buf->data());
					if (body.find("\r\n\r\n") != body.npos)
					{
						body = body.substr(body.find("\r\n\r\n") + 4);
						random_connect::close(ptr);
						if (body.find("OK") != body.npos)
						{
							if (ipv6)
								_v6_poll_state = true;
							else
								_v4_poll_state = true;
						}
						else
						{
							if (ipv6)
								_v6_poll_state = false;
							else
								_v4_poll_state = false;
						}
						go();
						return;
					}
					DDNS_DBG_CLOUDNS("unknow error");
					close(false, _operation);
					return;
				});
				DDNS_DBG_CLOUDNS("result_cb end!");
			}

			void add_record(bool ipv6 = false)
			{
				if (ipv6)
				{
					boost::format req_str("GET /dns/add-record.json?sub-auth-user=jk7TWHQr&auth-password=vhYD4CGb&domain-name=%1%&record-type=AAAA&host=%2%&record=2001:db8::&ttl=2592000 HTTP/1.1\r\n"\
						"Host: api.cloudns.net\r\n\r\n");
					req_str% _ddns_param.domain_name% _ddns_param.host;
					_resolver_param.send_content = req_str.str();
				}
				else
				{
					boost::format req_str("GET /dns/add-record.json?sub-auth-user=jk7TWHQr&auth-password=vhYD4CGb&domain-name=%1%&record-type=A&host=%2%&record=203.0.113.0&ttl=2592000 HTTP/1.1\r\n"\
						"Host: api.cloudns.net\r\n\r\n");
					req_str% _ddns_param.domain_name% _ddns_param.host;
					_resolver_param.send_content = req_str.str();
				}
				_resolver_param.data_cb = std::bind(&cloudns::parse_add_record, shared_from_this(), std::placeholders::_1, std::placeholders::_2,ipv6);
				random_connect::start(cloudns_service::get_io_service(), _resolver_param);
			}

			void get_dynamic_url(bool ipv6 = false)
			{
				boost::format req_str("GET /dns/get-dynamic-url.json?sub-auth-user=jk7TWHQr&auth-password=vhYD4CGb&domain-name=%1%&record-id=%2% HTTP/1.1\r\n"\
					"Host: api.cloudns.net\r\n\r\n");
				if (ipv6)
					req_str% _ddns_param.domain_name% _aaaa_record_id;
				else
					req_str% _ddns_param.domain_name% _a_record_id;
				_resolver_param.data_cb = std::bind(&cloudns::parse_dynamic_url, shared_from_this(), std::placeholders::_1, std::placeholders::_2, ipv6);
				_resolver_param.send_content = req_str.str();
				random_connect::start(cloudns_service::get_io_service(), _resolver_param);
			}

			void get_records(bool ipv6 = false)
			{
				if (ipv6)
				{
					boost::format req_str("GET /dns/records.json?sub-auth-user=jk7TWHQr&auth-password=vhYD4CGb&domain-name=%1%&host=%2%&type=AAAA HTTP/1.1\r\n"\
						"Host: api.cloudns.net\r\n\r\n");
					req_str% _ddns_param.domain_name% _ddns_param.host;
					_resolver_param.send_content = req_str.str();
				}
				else
				{
					boost::format req_str("GET /dns/records.json?sub-auth-user=jk7TWHQr&auth-password=vhYD4CGb&domain-name=%1%&host=%2%&type=A HTTP/1.1\r\n"\
						"Host: api.cloudns.net\r\n\r\n");
					req_str% _ddns_param.domain_name% _ddns_param.host;
					_resolver_param.send_content = req_str.str();
				}
				_resolver_param.data_cb = std::bind(&cloudns::parse_get_records, shared_from_this(), std::placeholders::_1, std::placeholders::_2, ipv6);
				random_connect::start(cloudns_service::get_io_service(), _resolver_param);
			}

			void change_record_status(bool ipv6 = false)
			{
				boost::format req_str("GET /dns/change-record-status.json?sub-auth-user=jk7TWHQr&auth-password=vhYD4CGb&domain-name=%1%&record-id=%2%&status=1 HTTP/1.1\r\n"\
					"Host: api.cloudns.net\r\n\r\n");
				if (ipv6)
					req_str% _ddns_param.domain_name% _aaaa_record_id;
				else
					req_str% _ddns_param.domain_name% _a_record_id;
				_resolver_param.send_content = req_str.str();
				_resolver_param.data_cb = std::bind(&cloudns::parse_change_record_status, shared_from_this(), std::placeholders::_1, std::placeholders::_2);
				random_connect::start(cloudns_service::get_io_service(), _resolver_param);
			}

			void request_poll_url(bool ipv6)
			{
				if (ipv6)
				{
					boost::format req_str("GET %1% HTTP/1.1\r\n"\
						"Host: ipv6.cloudns.net\r\n\r\n");
					req_str% _aaaa_url;
					_resolver_param.host = "ipv6.cloudns.net";
					_resolver_param.send_content = req_str.str();
				}
				else
				{
					boost::format req_str("GET %1% HTTP/1.1\r\n"\
						"Host: ipv4.cloudns.net\r\n\r\n");
					req_str% _a_url;
					_resolver_param.host = "ipv4.cloudns.net";
					_resolver_param.send_content = req_str.str();
				}
				_resolver_param.data_cb = std::bind(&cloudns::result_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2, ipv6);
				random_connect::start(cloudns_service::get_io_service(), _resolver_param);
			}

			void delete_record(bool ipv6 = false)
			{
				boost::format req_str("GET /dns/delete-record.json?sub-auth-user=jk7TWHQr&auth-password=vhYD4CGb&domain-name=%1%&record-id=%2% HTTP/1.1\r\n"\
					"Host: api.cloudns.net\r\n\r\n");
				if (ipv6)
					req_str% _ddns_param.domain_name% _aaaa_record_id;
				else
					req_str% _ddns_param.domain_name% _a_record_id;

				_resolver_param.data_cb = std::bind(&cloudns::parse_delete_record, shared_from_this(), std::placeholders::_1, std::placeholders::_2);
				_resolver_param.send_content = req_str.str();
				random_connect::start(cloudns_service::get_io_service(), _resolver_param);

			}

#include <boost/asio/yield.hpp>
			void go()
			{
				if (_dead)
					return;
				reenter(this)
				{
					if (_operation == DDNS)
					{
						yield get_records();
						yield get_records(true);
						if (_a_record_id.empty())
						{
							yield add_record();
						}
						else
						{
							yield change_record_status();
						}
						if (_aaaa_record_id.empty())
						{
							yield add_record(true);
						}
						else
						{
							yield change_record_status(true);
						}
						yield get_dynamic_url();
						yield get_dynamic_url(true);
					}
					else if(_operation == POLL)
					{
						yield request_poll_url(false);
						yield request_poll_url(true);
						if (!_v4_poll_state && !_v6_poll_state)
						{
							close(false, _operation);
							return;
						}
					}
					else
					{
						yield get_records();
						yield get_records(true);
						if (!_a_record_id.empty())
							yield delete_record();
						if (!_aaaa_record_id.empty())
							yield delete_record(true);
					}
					close(true, _operation);
					return;
				}
			}
#include <boost/asio/unyield.hpp>

			void close(bool success, cloudns_operation type, bool get_record_error = false)
			{
				if (!_dead)
				{
					DDNS_DBG_CLOUDNS("close status:%1% , success:%2%!",type, success);
					_dead = true;
					switch (type)
					{
					case DDNS:
						if (_ddns_param.ddns_cb)
							_ddns_param.ddns_cb(success,_a_url, _aaaa_url);
						break;
					case POLL:
						if (_ddns_param.poll_cb)
							_ddns_param.poll_cb(success);
						break;
					case STOP:
						if (_ddns_param.stop_cb)
							_ddns_param.stop_cb(success);
					}
					if (_ddns_param.ddns_cb)
						_ddns_param.ddns_cb = NULL;
					if (_ddns_param.poll_cb)
						_ddns_param.poll_cb = NULL;
					if (_ddns_param.stop_cb)
						_ddns_param.stop_cb = NULL;
					if (_resolver_param.data_cb)
						_resolver_param.data_cb = NULL;
				}
			}
		public:
			cloudns(const cloudns_param& ddns_param):_ddns_param(ddns_param)
			{
				_resolver_param.host = "api.cloudns.net";
				_resolver_param.port = "443";
				_resolver_param.is_ssl = true;
				_resolver_param.time_out = _ddns_param.time_out;
				_resolver_param.verify_file = _ddns_param.verify_file;
			}

			void run_ddns()
			{
				if (!cloudns_service::get_io_service().get_executor().running_in_this_thread())
				{
					cloudns_service::get_io_service().post(std::bind(&cloudns::run_ddns, shared_from_this()));
					return;
				}
				_operation = DDNS;
				go();
			}

			void run_poll(const std::string& v4_url, const std::string& v6_url)
			{
				if (!cloudns_service::get_io_service().get_executor().running_in_this_thread())
				{
					cloudns_service::get_io_service().post(std::bind(&cloudns::run_poll, shared_from_this(), v4_url, v6_url));
					return;
				}
				_a_url = v4_url;
				_aaaa_url = v6_url;
				_operation = POLL;
				go();
			}

			void stop()
			{
				if (!cloudns_service::get_io_service().get_executor().running_in_this_thread())
				{
					cloudns_service::get_io_service().post(std::bind(&cloudns::stop, shared_from_this()));
					return;
				}
				_operation = STOP;
				go();
			}
#ifdef DEBUG
			~cloudns()
			{
				std::cout << "~cloudns" << std::endl;
			}
#endif // DEBUG
		};

		void do_ddns(const cloudns_param& ddns_param)//ddns
		{
			std::make_shared<cloudns>(ddns_param)->run_ddns();
		}

		void do_poll(const cloudns_param& ddns_param, const std::string& v4_url, const std::string& v6_url)//��ѯ
		{
			std::make_shared<cloudns>(ddns_param)->run_poll(v4_url, v6_url);
		}

		void stop(const cloudns_param& ddns_param)//����cloudns
		{
			std::make_shared<cloudns>(ddns_param)->stop();
		}
	}
}