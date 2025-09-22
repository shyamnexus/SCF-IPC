#pragma once

#include <hl/http/common/dbg.h>
#include <boost/xpressive/xpressive.hpp>
#include <boost/lexical_cast.hpp>
#include <string>

namespace hl
{
	namespace http
	{
		namespace helper
		{
			namespace regexes
			{
				//static const char* scheme = "(?>([^:]+))";
				//static const char* userinfo = "(?:(?>([^@/#?]*))@)?";
				static const char* host = "(?>(\\[[^\\]]*\\]|[^/?#:]+))";
				static const char* port = "(?>([^/?#]*))";
				static const char* path = "(?>([^?# ]*))";
				static const char* query = "(?>([^# ]*))";
				static const char* fragment = "(?>([^ ]*))";
				static const char* method = "(?>([^ ]+))";
				static const char* version_major = "([0-9])";
				static const char* version_minor = "([0-9])";
				static const char* field_name = "(?>([^:]*))";
				static const char* field_value = "(?>(.*))";
				static const char* query_name = "(?>([^=]*))";
				static const char* query_value = "(?>([^&]*))";
			}

			struct ip_port
			{
				std::string ip;
				std::string string_port;
				unsigned short port;
			};

			inline bool	ip_port_parser(const std::string& host, ip_port& field)
			{
				boost::xpressive::sregex* rex;

				try
				{
					static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
						std::string()
						+ regexes::host
						+ regexes::port
					);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					HTTP_COMM("parse fail: %1%", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (regex_match(host, what, *rex))
				{
					field.ip = what[1].str();
					try
					{
						if (what[2].str().size())
							field.string_port = what[2].str().c_str() + 1;

						if (field.string_port.size())
							field.port = boost::lexical_cast<unsigned short>(field.string_port);
						else
							field.port = 0;
					}
					catch (...)
					{
						HTTP_COMM("parse fail");
						return false;
					}

					return true;
				}

				return false;
			}

			struct uri_fields
			{
				bool is_https;
				std::string user;
				std::string password;
				std::string host;
				std::string port;
				std::string path;
				std::string query;
				std::string fragment;
			};

			inline bool	uri_parser(const std::string& uri, uri_fields& field)
			{
	#if 0
				boost::xpressive::sregex * rex;

				try
				{
					static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
						std::string()
						+ regexes::scheme + "://"
						+ regexes::userinfo
						+ regexes::host + ":*"
						+ regexes::port
						+ regexes::path
						+ regexes::query
						+ regexes::fragment
					);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					HTTP_COMM("parse fail: %1%", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (regex_match(uri, what, *rex))
				{
					if (what[1].str() == "http")
						field.is_https = false;
					else if (what[1].str() == "https")
						field.is_https = true;
					else
						return false;

					std::string userinfo = what[2];
					if (!userinfo.empty())
					{
						size_t pos = userinfo.find(":");
						if (pos != std::string::npos)
						{
							field.user.assign(userinfo, 0, pos);
							field.password.assign(userinfo, pos + 1, userinfo.size());
						}
					}

					field.host = what[3];

					if (what[4] == "")
					{
						if (field.is_https)
							field.port = "443";
						else
							field.port = "80";
					}
					else
					{
						field.port = what[4];
					}

					if (what[5] == "")
						field.path = "/";
					else
						field.path = what[5];

					field.query = what[6];
					field.fragment = what[7];

					return true;
				}
	#endif
				return false;
			}

			struct status_line_fields
			{
				unsigned short status_code;
			};

			inline bool	request_line_parser(const std::string& status_line, status_line_fields& field)
			{
				boost::xpressive::sregex* rex;

				try
				{
					static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
						std::string()
						+ "HTTP/" +  "[1-9]" "." + "[1-9]" + " " 
						+ "([0-9]{3,3})" + " "
						+ ".+" 
					);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					HTTP_COMM("parse fail: %1%", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (regex_match(status_line, what, *rex))
				{
					field.status_code = boost::lexical_cast<unsigned short>(what[1].str());
					return true;
				}

				return false;
			}

			struct request_line_fields
			{
				std::string method;
				std::string path;
				std::string query;
				std::string fragment;
				std::string version_major;
				std::string version_minor;
			};

			inline bool	request_line_parser(const std::string& request_line, request_line_fields& field)
			{
				boost::xpressive::sregex* rex;

				try
				{
					static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
						std::string()
						+ regexes::method + " "
						+ regexes::path + regexes::query + regexes::fragment + " "
						+ "HTTP" + "/" + regexes::version_major + "." + regexes::version_minor
					);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					HTTP_COMM("parse fail: %1%", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (regex_match(request_line, what, *rex))
				{
					field.method = what[1];
					field.path = what[2];

					if (what[3].length())
						field.query = what[3].str().c_str();

					if (what[4].length())
						field.fragment = what[4].str().c_str();

					field.version_major = what[5].str();
					field.version_minor = what[6].str();

					return true;
				}

				return false;
			}

			struct header_fields
			{
				std::string name;
				std::string value;
			};

			inline bool	header_field_parser(const std::string& request_line, header_fields& field)
			{
				boost::xpressive::sregex* rex;

				try
				{
					static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
						std::string()
						+ regexes::field_name + ":" + "(?:[ \t]*)"
						+ regexes::field_value
					);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					HTTP_COMM("parse fail: %1%", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (regex_match(request_line, what, *rex))
				{
					field.name = what[1];
					field.value = what[2];
					return true;
				}

				return false;
			}

			struct query_field
			{
				std::string key;
				std::string value;
			};

			inline bool	query_field_parser(const std::string& one_query_fiel, query_field& field)
			{
				boost::xpressive::sregex* rex;

				try
				{
					static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
						std::string()
						+ regexes::query_name + "="
						+ regexes::query_value
					);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					HTTP_COMM("parse fail: %1%", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (regex_match(one_query_fiel, what, *rex))
				{
					field.key = what[1];
					field.value = what[2];
					return true;
				}

				return false;
			}
		}
	}
}
