#pragma once

#include <web/file_service/file_service.h>

namespace web
{
	namespace __detail
	{
		async_file::async_file(const std::string& home_dir) :  _fd(NULL), _home_dir(home_dir), _is_persistent_conn(false)
		{
			_buf.resize(64 * 1024);
		}

		async_file::~async_file()
		{
			if (_fd)
				fclose(_fd);
		}

#include <boost/asio/yield.hpp>

		void async_file::go(bool result, const server::connection_ptr& conn, const server::message_type& body)
		{
			if (!result)
				return;

			reenter(this)
			{
				_src_path = _path = conn->req.path();
				if (*_path.rbegin() == '/')
					_path += index_html_ins();
				_path = _home_dir + _path;

					
#ifndef _WIN32
				if(_path.size() > 4096)
				{
					hl::http::build_error_code::not_found_404(conn->rep);
					conn->write_reply(NULL, true);
					return;
				}
				_real_path = realpath((const char*)(_path.c_str()), NULL);

				if (!_real_path || _real_path == login_resources())
				{
					if (_src_path == surveillanceplugin_name().first && surveillanceplugin_name().second.size())
					{
						hl::http::build_error_code::temporary_redirect_307(conn->rep, "", surveillanceplugin_name().second);
						conn->write_reply(NULL, true);

						if (_real_path)
							free(_real_path);
						return;
					}
					hl::http::build_error_code::not_found_404(conn->rep);
					if (_real_path)
						free(_real_path);
					conn->write_reply(NULL, true);
					return;
				}

				_path = _real_path;
				free(_real_path);
#endif
				if (strncmp(_path.c_str(), _home_dir.c_str(), _home_dir.size()))
				{
					hl::http::build_error_code::not_found_404(conn->rep);
					conn->write_reply(NULL, true);
					return;
				}

				if (conn->req.method() != "GET")
				{
					hl::http::build_error_code::method_not_allowed_405(conn->rep, "GET");
					conn->write_reply(NULL, true);
					return;
				}
					
				set_mime_type(_path, conn);
					
				if (low_cpu())
					_is_persistent_conn = true;
				else
					_is_persistent_conn = false;

#if 0	  
				if (no_auth_web_files().find(_path) == no_auth_web_files().end())
				{
					if (!session_auth(conn->req.get_header_value("cookie"), conn->remote_ip()))
					{
						_sesseion_id = pares_session(conn->req.get_header_value("cookie"));
						if (login::is_fail_session(_sesseion_id, _fail_sid_info))
						{
							_fail_sid_info_reason = _fail_sid_info.reason;
						}
						else
						{
							_fail_sid_info_reason = "no_login";
						}

						if (conn->is_ssl())
							hl::http::build_error_code::temporary_redirect_307(conn->rep, _fail_sid_info_reason, "https://" + conn->req.host() + "/" + index_html_ins());
						else
							hl::http::build_error_code::temporary_redirect_307(conn->rep, _fail_sid_info_reason, "http://" + conn->req.host() + "/" + index_html_ins());

						conn->write_reply(NULL, true);
						return;
					}

					_is_persistent_conn = true;
				}
#endif

				conn->set_data_callback(HL_STRAND_BIND(&async_file::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				yield conn->auth_result(true, _is_persistent_conn);

				if (stat(_path.c_str(), &_info) < 0)
				{
					hl::http::build_error_code::not_found_404(conn->rep);
					conn->write_reply(NULL, true);
					return;
				}

				_etag = boost::lexical_cast<std::string>(_info.st_mtime);
				if (_etag == conn->req.get_header_value("if-none-match"))
				{
					hl::http::build_error_code::not_modified_304(conn->rep);
					yield conn->write_reply(HL_STRAND_BIND(&async_file::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					conn->done(true);
					return;
				}

				_fd = fopen(_path.c_str(), "rb");
				if (_fd == NULL)
				{
					hl::http::build_error_code::internal_server_error_500(conn->rep);
					conn->write_reply(NULL, true);
					return;
				}

				conn->rep->set_header("Etag", _etag);
				if (_path.find("/plugs") != std::string::npos)
					conn->rep->set_header("Content-Encoding", "gzip");
						
				conn->rep->set_content_length(_info.st_size);

				yield conn->write_reply(HL_STRAND_BIND(&async_file::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

				while (_info.st_size > 0)
				{
					_n = fread(_buf.data(), 1, _buf.size(), _fd);
					if (_n <= 0)
					{
						conn->done(false);
						return;
					}

					_info.st_size -= _n;
					yield conn->write(_buf.data(), _n, HL_STRAND_BIND(&async_file::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				}

				conn->done(true);
			}
		}

#include <boost/asio/unyield.hpp>

		void async_file::set_mime_type(const std::string& path, const server::connection_ptr& conn)
		{
			std::string::size_type p = path.find_last_of('.');
			if (p == std::string::npos)
				return;

			std::string ext = path.substr(p);
			boost::algorithm::to_lower(ext);
			BOOST_AUTO(it, mime_types_ins().find(ext));
			if (it == mime_types_ins().end())
				return;

			conn->rep->set_content_type(it->second);
		}

		void async_file::start(bool result, const server::connection_ptr& conn, const server::message_type& body)
		{
			HL_STRAND_ENSURE(&async_file::start, shared_from_this(), result, conn, body);
			go(result, conn, body);
		}

			void file_service_manager::register_mimi_type(const char* ext, const char* type)
			{
				mime_types_ins().insert(std::make_pair(ext, type));
			}

			void file_service_manager::read_no_auth_file(const std::string& home_dir)
			{
//				std::set<std::string>& s_no_auth_web_files = no_auth_web_files();
//
//				std::ifstream f(login_resources().c_str());
//				if (!f)
//					return;
//
//				std::string line;
//				while (std::getline(f, line))
//				{
//					boost::trim(line);
//					if (line.empty())
//						continue;
//
//					std::string real_file = home_dir + "/" + line;
//
//#ifdef  _WIN32
//					char resolved_path[1024];
//					if (!_fullpath(resolved_path, real_file.c_str(), 1024))
//					{
//						s_no_auth_web_files.emplace(resolved_path);
//					};
//#else
//					if(real_file.empty() || real_file.size() > 4096)
//						return;
//					resolved_path = realpath((const char*)(real_file.c_str()), NULL);
//					if (resolved_path)
//					{
//						s_no_auth_web_files.emplace(resolved_path);
//						free(resolved_path);
//					};
//#endif 
//				}
			}

			void file_service_manager::file_service_handler(bool result, const server::connection_ptr& conn, const server::message_type& body, const std::string& home_dir)
			{
				if (_ban_web)
				{
					hl::http::build_error_code::not_found_404(conn->rep);
					conn->write_reply(NULL, true);
					return;
				}

				boost::make_shared<async_file>(home_dir)->start(result, conn, body);
			}

			void file_service_manager::register_other_file_service(bool is_internal, const std::string& url_prefix, const std::string& home_dir)
			{
				HL_STRAND_ENSURE(&file_service_manager::register_other_file_service, this, is_internal, url_prefix, home_dir);
				std::string home_dir_tmp = home_dir;
				if (*home_dir_tmp.rbegin() != '/')
					home_dir_tmp += '/';

				hl::http::server::register_request_handler(url_prefix, HL_STRAND_BIND(&file_service_manager::file_service_handler, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, home_dir), is_internal, 1024, false);
			}

			void file_service_manager::register_file_service(bool is_internal, const std::string& url_prefix, const std::string& home_dir, const std::string& homepage, bool ban_web)
			{
				HL_STRAND_ENSURE(&file_service_manager::register_file_service, this, is_internal, url_prefix, home_dir, homepage, ban_web);

				std::string home_dir_tmp = home_dir;
				if (*home_dir_tmp.rbegin() != '/')
					home_dir_tmp += '/';

				login_resources() = home_dir + "/login_resources";
				//read_no_auth_file(home_dir);

				_ban_web = ban_web;
				hl::http::server::register_request_handler(url_prefix, HL_STRAND_BIND(&file_service_manager::file_service_handler, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, home_dir_tmp), is_internal, 1024, false);

				register_api_param login_param("/API/Web/Login", is_internal, 1024, false, true);
				login::register_login_api(login_param);

				register_api_param gtc_param("/API/Web/Get_Token_Cookie", is_internal, 1024, false, true);
				login::register_gtc_api(gtc_param);

				register_api_param logout_param("/API/Web/Logout", is_internal, 1024, true, true);
				login::register_logout_api(logout_param);

				register_api_param gpk_param("/API/Web/Get_Private_Key", is_internal, 1024, true, true);
				key_manager_instance().register_key_manager_api(gpk_param);

				index_html_ins() = homepage;

				register_mimi_type(".class", "application/java");
				register_mimi_type(".jar", "application/java");
				register_mimi_type(".asp", "text/html");
				register_mimi_type(".htm", "text/html");
				register_mimi_type(".html", "text/html");
				register_mimi_type(".xml", "text/xml");
				register_mimi_type(".gif", "image/gif");
				register_mimi_type(".jpg", "image/jpeg");
				register_mimi_type(".png", "image/png");
				register_mimi_type(".ico", "image/vnd.microsoft.icon");
				register_mimi_type(".css", "text/css");
				register_mimi_type(".txt", "text/plain");
				register_mimi_type(".js", "application/x-javascript");
				register_mimi_type(".swf", "application/x-shockwave-flash");
				register_mimi_type(".exe", "application/binary");
				register_mimi_type(".z", "application/compress");
				register_mimi_type(".gz", "application/gzip");
				register_mimi_type(".bin", "application/octet-stream");
				register_mimi_type(".oda", "application/oda");
				register_mimi_type(".pdf", "application/pdf");
				register_mimi_type(".ai", "application/postscript");
				register_mimi_type(".eps", "application/postscript");
				register_mimi_type(".ps", "application/postscript");
				register_mimi_type(".rtf", "application/rtf");
				register_mimi_type(".bcpio", "application/x-bcpio");
				register_mimi_type(".cpio", "application/x-cpio");
				register_mimi_type(".csh", "application/x-csh");
				register_mimi_type(".dvi", "application/x-dvi");
				register_mimi_type(".gtar", "application/x-gtar");
				register_mimi_type(".hdf", "application/x-hdf");
				register_mimi_type(".latex", "application/x-latex");
				register_mimi_type(".mif", "application/x-mif");
				register_mimi_type(".nc", "application/x-netcdf");
				register_mimi_type(".cdf", "application/x-netcdf");
				register_mimi_type(".pac", "application/x-ns-proxy-autoconfig");
				register_mimi_type(".patch", "application/x-patch");
				register_mimi_type(".sh", "application/x-sh");
				register_mimi_type(".shar", "application/x-shar");
				register_mimi_type(".sv4cpio", "application/x-sv4cpio");
				register_mimi_type(".sv4crc", "application/x-sv4crc");
				register_mimi_type(".tar", "application/x-tar");
				register_mimi_type(".tgz", "application/x-tgz");
				register_mimi_type(".tcl", "application/x-tcl");
				register_mimi_type(".tex", "application/x-tex");
				register_mimi_type(".texinfo", "application/x-texinfo");
				register_mimi_type(".texi", "application/x-texinfo");
				register_mimi_type(".t", "application/x-troff");
				register_mimi_type(".tr", "application/x-troff");
				register_mimi_type(".roff", "application/x-troff");
				register_mimi_type(".man", "application/x-troff-man");
				register_mimi_type(".me", "application/x-troff-me");
				register_mimi_type(".ms", "application/x-troff-ms");
				register_mimi_type(".ustar", "application/x-ustar");
				register_mimi_type(".src", "application/x-wais-source");
				register_mimi_type(".zip", "application/zip");
				register_mimi_type(".au snd", "audio/basic");
				register_mimi_type(".aif", "audio/x-aiff");
				register_mimi_type(".aiff", "audio/x-aiff");
				register_mimi_type(".aifc", "audio/x-aiff");
				register_mimi_type(".wav", "audio/x-wav");
				register_mimi_type(".ram", "audio/x-wav");
				register_mimi_type(".ief", "image/ief");
				register_mimi_type(".jpeg", "image/jpeg");
				register_mimi_type(".jpe", "image/jpeg");
				register_mimi_type(".tiff", "image/tiff");
				register_mimi_type(".tif", "image/tiff");
				register_mimi_type(".ras", "image/x-cmu-raster");
				register_mimi_type(".pnm", "image/x-portable-anymap");
				register_mimi_type(".pbm", "image/x-portable-bitmap");
				register_mimi_type(".pgm", "image/x-portable-graymap");
				register_mimi_type(".ppm", "image/x-portable-pixmap");
				register_mimi_type(".rgb", "image/x-rgb");
				register_mimi_type(".xbm", "image/x-xbitmap");
				register_mimi_type(".xpm", "image/x-xpixmap");
				register_mimi_type(".xwd", "image/x-xwindowdump");
				register_mimi_type(".svg", "image/svg+xml");
				register_mimi_type(".cfm", "text/html");
				register_mimi_type(".shtm", "text/html");
				register_mimi_type(".shtml", "text/html");
				register_mimi_type(".rtx", "text/richtext");
				register_mimi_type(".tsv", "text/tab-separated-values");
				register_mimi_type(".etx", "text/x-setext");
				register_mimi_type(".mpeg", "video/mpeg");
				register_mimi_type(".mpg", "video/mpeg");
				register_mimi_type(".mpe", "video/mpeg");
				register_mimi_type(".qt", "video/quicktime");
				register_mimi_type(".mov", "video/quicktime");
				register_mimi_type(".mp4", "video/mp4");
				register_mimi_type(".avi", "video/x-msvideo");
				register_mimi_type(".movie", "video/x-sgi-movie");
				register_mimi_type(".mpd", "application/dash+xml");
				register_mimi_type(".m3u8", "application/x-mpegurl");
				register_mimi_type(".ts", "video/mp2t");
				register_mimi_type(".woff", "application/font-woff");
				register_mimi_type(".woff2", "application/font-woff2");
			}
	}
	
	void set_surveillanceplugin(const std::string& plugin_name, const std::string& redirect_url)
	{
		__detail::surveillanceplugin_name() = { plugin_name,redirect_url };
	}
	
	void register_file_service(bool is_internal, const std::string& url_prefix, const std::string& home_dir, const std::string& homepage, bool ban_web)
	{
		std::cout << "[" << __FILE__ << "] " << "welcome to use file_service !!!" << std::endl;

		__detail::file_service_manager::instance().register_file_service(is_internal, url_prefix, home_dir, homepage, ban_web);
	}

	void register_other_file_service(bool is_internal, const std::string& url_prefix, const std::string& home_dir)
	{
		std::cout << "[" << __FILE__ << "] " << "welcome to use other file_service !!!" << std::endl;

		__detail::file_service_manager::instance().register_other_file_service(is_internal, url_prefix, home_dir);
	}
}



