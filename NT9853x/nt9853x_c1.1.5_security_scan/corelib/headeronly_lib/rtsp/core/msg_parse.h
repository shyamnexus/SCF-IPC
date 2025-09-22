#pragma once

#include <string>
#include <boost/asio/coroutine.hpp>
#include <boost/xpressive/xpressive.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/logic/tribool.hpp>
#include <boost/tuple/tuple.hpp>
#include <boost/algorithm/algorithm.hpp>
#include <boost/algorithm/string/case_conv.hpp>
#include <boost/algorithm/string/find.hpp>

#include <curl/curl.h>

#include "dbg.h"

namespace rtsp
{
	namespace helper
	{
		namespace regexes
		{
			// static const char* scheme = "(?>([^:]+))";
			// static const char* userinfo = "(?:(?>([^@/#?]*))@)?";
			// static const char* host = "(?>(\\[[^\\]]*\\]|[^/?#:]+))";
			// static const char* port = "(?>([^/?#]*))";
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

		#define HL_RTSP_MAX_HEAD_LENGTH (4096)

		struct uri_fields
		{
			bool is_rtsp;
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
			boost::xpressive::sregex* rex;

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
			catch (const boost::xpressive::regex_error & e)
			{
				RTSP_CLIENT_DBG("parse fail: %1%", e.what());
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
			//unsigned short status_code;
			std::string status_code;
		};

		inline bool	response_line_parser(const std::string& status_line, status_line_fields& field)
		{
			boost::xpressive::sregex* rex;

			try
			{
				static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
					std::string()
					+ "RTSP/" + "[0-9]" + "." + "[0-9]" + " "
					+ "([0-9]{3,3})"
					+ "[^\r]+"
				);

				rex = &s_rex;
			}
			catch (const boost::xpressive::regex_error & e)
			{
				RTSP_CLIENT_DBG("parse fail: %1%", e.what());
				return false;
			}

			boost::xpressive::smatch what;

			if (regex_match(status_line, what, *rex))
			{
				//field.status_code = boost::lexical_cast<unsigned short>(what[1].str());
				field.status_code = what[1].str();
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
					+ "RTSP" + "/" + regexes::version_major + "." + regexes::version_minor
				);

				rex = &s_rex;
			}
			catch (const boost::xpressive::regex_error & e)
			{
				RTSP_CLIENT_DBG("parse fail: %1%", e.what());
				return false;
			}

			boost::xpressive::smatch what;

			if (regex_match(request_line, what, *rex))
			{
				field.method = what[1];
				field.path = what[2];

				if (what[3].length())
					field.query = what[3].str().c_str() + 1;

				if (what[4].length())
					field.fragment = what[4].str().c_str() + 1;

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
			catch (const boost::xpressive::regex_error & e)
			{
				RTSP_CLIENT_DBG("parse fail: %1%", e.what());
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
			catch (const boost::xpressive::regex_error & e)
			{
				RTSP_CLIENT_DBG("parse fail: %1%", e.what());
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

		inline bool	status_code_parser(const std::string& status_code)
		{
			boost::xpressive::sregex* rex;

			try
			{
				static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
					std::string()
					+ "[2]" + "[0-9]" + "[0-9]"
				);

				rex = &s_rex;
			}
			catch (const boost::xpressive::regex_error & e)
			{
				RTSP_CLIENT_DBG("parse fail: %1%", e.what());
				return false;
			}

			if (regex_match(status_code, *rex))
				return true;
			else
				return false;
		}

		inline bool	authenticate_field_parser(const std::string& one_query_fiel, query_field& field)
		{
			boost::xpressive::sregex* rex;

			try
			{
				static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
					std::string()
					+ "(?>([^=]+))" + "=" + "\"" + "(?>([^\"]+))" + "\""
				);

				rex = &s_rex;
			}
			catch (const boost::xpressive::regex_error & e)
			{
				RTSP_CLIENT_DBG("parse fail: %1%", e.what());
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

		struct unduplicate_header
		{
			std::set<std::string> names;

			unduplicate_header()
			{
				names.insert("age");
				names.insert("authorization");
				names.insert("content-length");
				names.insert("content-type");
				names.insert("etag");
				names.insert("expires");
				names.insert("from");
				names.insert("host");
				names.insert("if-modified-since");
				names.insert("if-unmodified-since");
				names.insert("last-modified");
				names.insert("location");
				names.insert("max-forwards");
				names.insert("proxy-authorization");
				names.insert("referer");
				names.insert("retry-after");
				names.insert("user-agent");
				names.insert("location");
			}
		};

		inline bool is_unduplicate_header(const std::string& name)
		{
			static unduplicate_header s_unduplicate_header;
			return s_unduplicate_header.names.find(name) != s_unduplicate_header.names.end();
		}

		inline std::string unescape(const std::string& s)
		{
			CURL* curl = curl_easy_init();
			std::string d;
			int out_len = 0;
			char* p = curl_easy_unescape(curl, s.c_str(), s.size(), &out_len);

			if (p)
			{
				d.assign(p, out_len);
				curl_free(p);
				p = NULL;
			}

			curl_easy_cleanup(curl);
			return d;
		}

		inline std::string escape(const std::string& s)
		{
			CURL* curl = curl_easy_init();
			std::string d;
			char* p = curl_easy_escape(curl, s.c_str(), s.size());

			if (p)
			{
				d.assign(p);
				curl_free(p);
				p = NULL;
			}

			curl_easy_cleanup(curl);
			return d;
		}

		template<class T>
		inline void query_parser(const char* query, T& t)
		{
			if (!query)
				return;

			const char* start = NULL;

			while (*query != '\0')
			{
				start = query;
				while (*query != '\0' && *query != '&')
					++query;

				query_field field;
				if (!query_field_parser(std::string(start, query), field))
					return;

				t[unescape(field.key)] = unescape(field.value);

				if (*query == '\0')
					return;

				++query;
			}

			return;
		}

		class header_parser : boost::asio::coroutine
		{
		private:
			std::string _one_line;
			std::map<std::string, std::string> _fields;
			std::map<std::string, std::string> _querys;
			unsigned int _cur_head_size;

			bool format_request_line(const std::string& l)
			{
				helper::request_line_fields request_line_fields;
				if (helper::request_line_parser(l, request_line_fields))
				{
					_fields["method"] = request_line_fields.method;
					_fields["path"] = request_line_fields.path;
					_fields["query"] = request_line_fields.query;
					_fields["version_major"] = request_line_fields.version_major;
					_fields["version_minor"] = request_line_fields.version_minor;
					return true;
				}

				return false;
			}

			bool format_response_line(const std::string& l)
			{
				helper::status_line_fields status_line_fields;
				if (helper::response_line_parser(l, status_line_fields))
				{
					_fields["status_code"] = status_line_fields.status_code;
					return true;
				}
				return false;
			}

			bool format_header_fields(const std::string& l)
			{
				helper::header_fields header_fields;
				if (helper::header_field_parser(l, header_fields))
				{
					if (!is_unduplicate_header(header_fields.name)
						&& _fields.find(header_fields.name) != _fields.end())
					{
						_fields[header_fields.name].append(",").append(header_fields.value);
					}

					boost::algorithm::to_lower(header_fields.name);
					if (_fields[header_fields.name].empty())
						_fields[header_fields.name] = header_fields.value;
					else
						_fields[header_fields.name] += ";" + header_fields.value;
					return true;
				}

				return false;
			}

#include <boost/asio/yield.hpp>
			boost::tribool consume(char c, bool is_response = true)
			{
				reenter(this)
				{
					while (is_char(c) && c != '\r')
					{
						_one_line.push_back(c);
						yield return boost::indeterminate;
					}

					if (is_response && !format_response_line(_one_line))
						return false;
					else if (!is_response && !format_request_line(_one_line))
						return false;

					if (c != '\r') return false;
					yield return boost::indeterminate;
					if (c != '\n') return false;
					yield return boost::indeterminate;

					while (c != '\r')
					{
						_one_line.clear();
						while (is_char(c) && c != '\r')
						{
							_one_line.push_back(c);
							yield return boost::indeterminate;
						}

						if (!format_header_fields(_one_line))
							return false;

						if (c != '\r') return false;
						yield return boost::indeterminate;
						if (c != '\n') return false;
						yield return boost::indeterminate;
					}

					if (c != '\r') return false;
					yield return boost::indeterminate;
					if (c != '\n') return false;

					// void unescape()
					{
						std::string path = _fields["path"];
						if (path.find("..") != path.npos)
							return false;

						path = unescape(path);
						_fields["path"] = path;

						std::string query = _fields["query"];
						if (query.size())
							query_parser(query.c_str(), _querys);
					}

					return true;
				}

				return true;
			}
#include <boost/asio/unyield.hpp>

		public:
			header_parser()
			{
				_one_line.reserve(128);
				_cur_head_size = 0;
			}

			std::string method()
			{
				return _fields["method"];
			}

			std::string path()
			{
				return _fields["path"];
			}

			std::string query()
			{
				return _fields["query"];
			}

			std::string query(const char* key)
			{
				return _querys[key];
			}

			std::string version_major()
			{
				return _fields["version_major"];
			}

			std::string version_minor()
			{
				return _fields["version_minor"];
			}

			std::string host()
			{
				return _fields["host"];
			}

			std::string connection()
			{
				return _fields["connection"];
			}

			std::string content_type()
			{
				return _fields["content-type"];
			}

			std::string content_length()
			{
				return _fields["content-length"];
			}

			std::string etag()
			{
				return _fields["etag"];
			}

			std::string if_none_match()
			{
				return _fields["if-none-match"];
			}

			std::string status_code()
			{
				return _fields["status_code"];
			}

			std::string get_header_value(const char* name)
			{
				return _fields[name];
			}

			static bool is_char(int c)
			{
				return c >= 0 && c <= 127;
			}

			static bool is_num(int c)
			{
				return c >= 48 && c <= 57;
			}

			boost::tuple<boost::tribool, const char*> parse(const char* buf, size_t len, bool is_response = true)
			{
				const char* end = buf + len;
				while (buf != end)
				{
					++_cur_head_size;
					if (_cur_head_size >= HL_RTSP_MAX_HEAD_LENGTH)
						return boost::make_tuple(false, buf);

					boost::tribool result = consume(*buf++, is_response);
					if (result || !result)
						return boost::make_tuple(result, buf);
				}

				return boost::make_tuple(boost::tribool(boost::indeterminate), buf);
			}
		};
	}
}
