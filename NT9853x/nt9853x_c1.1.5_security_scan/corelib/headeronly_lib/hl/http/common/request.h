#pragma once

#include <limits.h>
#include <stdlib.h>

#include <boost/container/set.hpp>
#include <string>
#include <boost/container/map.hpp>

#include <boost/utility/string_view.hpp>
#include <boost/algorithm/string.hpp>
#include <boost/tuple/tuple.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/logic/tribool.hpp>
#include <boost/range.hpp>
#include <boost/range/algorithm.hpp>

#include "../helper/query_parser.h"

namespace hl
{
	namespace http
	{
		namespace __detail
		{
			inline bool is_unduplicate_header(const std::string& name)
			{
				static const std::string s_header_keys[] =
				{
					"age",
					"authorization",
					"content-length",
					"content-type",
					"etag",
					"expires",
					"from",
					"host",
					"if-modified-since",
					"if-unmodified-since",
					"last-modified",
					"location",
					"max-forwards",
					"proxy-authorization",
					"referer",
					"retry-after",
					"user-agent"
				};
				auto tmp = boost::to_lower_copy(name);
				//return std::binary_search(s_header_keys, s_header_keys + 15, name);	
				return std::binary_search(boost::begin(s_header_keys), boost::end(s_header_keys), tmp);
			}

			class request
			{
			private:
				friend class hl::http::server::__detail::connection;

				enum
				{
					e_hl_http_max_head_length = 8 * 1024
				};

				enum parse_state
				{
					init,
					request_line,
					request_field,
				};
				enum parse_request_line_state
				{
					smethod,
					spath_begin,
					spath,
					squery,
					sfragment,
					version_H,
					version_HT,
					version_HTT,
					version_HTTP,
					version_sep1,
					version_smajor,
					version_sep2,
					version_sminor,
					scr,
					slf,
					check_path,
					handle_query
				};

				enum parse_header_state
				{
					sfield,
					svalue,
					cr,
					lf,
					endlf
				};
				parse_state _parse_state;
				parse_request_line_state _line_state;
				parse_header_state _field_state;
				std::string _field;
				std::string _value;
				std::string _path;
				std::string _query;
				std::string _frag;
				std::map<std::string, std::string> _fields;
				std::map<std::string, std::string> _querys;
				size_t _cur_head_size;
				size_t _content_length;
				bool _is_ssl;

				void parse_query()
				{
					bool isname = true;
					std::string name;
					std::string value;
					for (auto it : _query)
					{
						switch (it)
						{
						case '=':
							isname = false;
							break;
						case '&':
							isname = true;
							_querys[unescape(name)] = unescape(value);
							name.clear();
							value.clear();
							break;
						default:
							if (isname)
								name.push_back(it);
							else
								value.push_back(it);
						}
					}
					if(!name.empty()&&!value.empty())
						_querys[unescape(name)] = unescape(value);
					_fields["query"] = _query;
				}

				void insert_field()
				{
					if(*_value.begin() == ' ')
					{
						_value = _value.substr(1);
					}
					if (!is_unduplicate_header(_field) && _fields.find(_field) != _fields.end())
					{
						_fields[_field].append(",").append(_value);
					}
					boost::algorithm::to_lower(_field);
					_fields[_field] = _value;
					_field.clear();
					_value.clear();
				}

				boost::tribool on_parse(char ch)
				{
					switch (_parse_state)
					{
					case init:
						_parse_state = request_line;
						_line_state = smethod;
						_field_state = sfield;
						_field.clear();
						_value.clear();
						_path.clear();
						_query.clear();
						_frag.clear();
						_fields.clear();
						_querys.clear();
						_cur_head_size = 0;
						_content_length = 0;
						++_cur_head_size;
						_fields["method"].push_back(ch);
						return boost::indeterminate;
					case request_line:
						switch (_line_state)
						{
						case smethod:
							switch (ch)
							{
							case ' ':
								_line_state = spath_begin; 
								break;
							default:
								_fields["method"].push_back(ch);
							}
							return boost::indeterminate;
						case spath_begin:
							switch (ch)
							{
							case '/':
								_path.push_back(ch);
								_line_state = spath; 
								break;
							default:
								HTTP_SERVER("spath_begin error");
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case spath:
							switch (ch)
							{
							case ' ':
								_line_state = version_H;
								break;
							case '?':
								_line_state = squery; 
								break;
							case '#':
								_line_state = sfragment; 
								break;
							default:
								_path.push_back(ch);
							}
							return boost::indeterminate;
						case squery:
							switch (ch)
							{
							case ' ':
								_line_state = version_H; 
								break;
							case '#':
								_line_state = sfragment; 
								break;
							default:
								_query.push_back(ch);
							}
							return boost::indeterminate;
						case sfragment:
							switch (ch)
							{
							case ' ':
								_line_state = version_H; 
								break;
							default:
								_frag.push_back(ch);
							}
							return boost::indeterminate;
						case version_H:
							switch (ch)
							{
							case 'H':
								_line_state = version_HT; 
								break;
							default:
								HTTP_SERVER("%1%:version_H error",_path);
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case version_HT:
							switch (ch)
							{
							case 'T':
								_line_state = version_HTT; 
								break;
							default:
								HTTP_SERVER("%1%:version_HT error", _path);
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case version_HTT:
							switch (ch)
							{
							case 'T':
								_line_state = version_HTTP; 
								break;
							default:
								HTTP_SERVER("%1%:version_HTT error", _path);
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case version_HTTP:
							switch (ch)
							{
							case 'P':
								_line_state = version_sep1; 
								break;
							default:
								HTTP_SERVER("%1%:version_HTTP error", _path);
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case version_sep1:
							switch (ch)
							{
							case '/':
								_line_state = version_smajor; 
								break;
							default:
								HTTP_SERVER("%1%:version_sep1 error", _path);
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case version_smajor:
							if (ch < '1' || ch > '9')
							{
								HTTP_SERVER("%1%:version_smajor error", _path);
								_parse_state = init;
								return false;
							}
							_line_state = version_sep2;
							_fields["version_major"].push_back(ch);
							return boost::indeterminate;
						case version_sep2:
							switch (ch)
							{
							case '.':
								_line_state = version_sminor; 
								break;
							default:
								HTTP_SERVER("%1%:version_sep2 error", _path);
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case version_sminor:
							if (ch < '0' || ch > '9')
							{
								HTTP_SERVER("%1%:version_sminor error", _path);
								_parse_state = init;
								return false;
							}
							_line_state = scr;
							_fields["version_minor"].push_back(ch);
							return boost::indeterminate;
						case scr:
							switch (ch)
							{
							case '\r':
								_line_state = slf; 
								break;
							default:
								HTTP_SERVER("%1%:scr error", _path);
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case slf:
							switch (ch)
							{
							case '\n':
								_line_state = check_path;
								break;
							default:
								HTTP_SERVER("%1%:slf error", _path);
								_parse_state = init;
								return false;
							}
						case check_path:
							{
								std::string path = _path;
								std::string unescape_path = unescape(path);
								_path = unescape_path;
								if (_path.empty() || _path.find("..") != _path.npos || _path.find("//") != _path.npos || _path.find("/./") != _path.npos)
								{
									HTTP_SERVER("%1%:check_path error", _path);
									_parse_state = init;
									return false;
								}
								_fields["path"] = _path;
								_fields["fragment"] = _frag;
							}
							_line_state = handle_query;
						case handle_query:
							if (!_query.empty())
								parse_query();
							_line_state = smethod;
							_parse_state = request_field;
							return boost::indeterminate;
						}
					case request_field:
						switch (_field_state)
						{
						case sfield:
							switch (ch)
							{
							case ':':
								_field_state = svalue;
								break;
							default:
								_field.push_back(ch);
							}
							return boost::indeterminate;
						case svalue:
							switch (ch)
							{
							case '\r':
								_field_state = cr;
								break;
							default:
								_value.push_back(ch);
							}
							return boost::indeterminate;
						case cr:
							switch (ch)
							{
							case '\n':
								_field_state = lf;
								break;
							default:
								HTTP_SERVER("%1%:cr error", _fields["path"]);
								_parse_state = init;
								return false;
							}
							return boost::indeterminate;
						case lf:
							switch (ch)
							{
							case '\r':
								_field_state = endlf;
								break;
							default:
								_field_state = sfield;
								insert_field();
								_field.push_back(ch);
							}
							return boost::indeterminate;
						case endlf:
							switch (ch)
							{
							case '\n':
								insert_field();
								break;
							default:
								HTTP_SERVER("%1%:endlf error", _fields["path"]);
								_parse_state = init;
								return false;
							}
							break;
						}
					}
					_parse_state = init;
					return true;
				}
			public:
				request()
				{
					_cur_head_size = 0;
					_content_length = 0;
					_is_ssl = false;
					_parse_state = init;
					_line_state = smethod;
					_field_state = sfield;
				}

				void set_is_ssl(bool is_ssl)
				{
					_is_ssl = is_ssl;
				}

				bool is_ssl()
				{
					return _is_ssl;
				}

				size_t header_size()
				{
					return _cur_head_size;
				}

				std::string& method()
				{
					return _fields["method"];
				}

				std::string& path()
				{
					return _fields["path"];
				}

				std::string& query()
				{
					return _fields["query"];
				}

				std::string& query(const char* key)
				{
					return _querys[key];
				}

				std::string& version_major()
				{
					return _fields["version_major"];
				}

				std::string& version_minor()
				{
					return _fields["version_minor"];
				}

				std::string& host()
				{
					return _fields["host"];
				}

				std::string& connection()
				{
					return _fields["connection"];
				}

				std::string& content_type()
				{
					return _fields["content-type"];
				}

				size_t content_length()
				{
					try
					{
						_content_length = boost::lexical_cast<size_t>(_fields["content-length"]);
					}
					catch (boost::bad_lexical_cast const &)
					{
						_content_length = 0;
						return _content_length;
					}
					return _content_length;
				}

				std::string& etag()
				{
					return _fields["etag"];
				}

				std::string& if_none_match()
				{
					return _fields["if-none-match"];
				}

				std::string& get_header_value(const char* name)
				{
					return _fields[name];
				}

				boost::tuple<boost::tribool, char*> parse(char* buf, char* end)
				{
					while (buf != end)
					{
						++_cur_head_size;
						if (_cur_head_size >= e_hl_http_max_head_length)
							return boost::make_tuple(false, buf);

						boost::tribool result = on_parse(*buf++);
						if (result || !result)
							return boost::make_tuple(result, buf);
					}
					boost::tribool result = boost::indeterminate;
					return boost::make_tuple(result, buf);
				}	
			};
		}

		using __detail::request;
	}
}
