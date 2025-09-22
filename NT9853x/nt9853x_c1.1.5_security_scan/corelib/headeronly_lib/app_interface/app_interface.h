#pragma once

#include <string>
#include <vector>

namespace web
{
	namespace login
	{
		struct user_info;
	}
}

namespace app_interface
{
	std::vector<std::string> get_extern_net_interface();
	/*{
		return { "eth0" };
	}*/

	struct param
	{
		bool is_default;
		std::string	default_cakey;
		std::string default_cacert;
		std::string default_capwd;
		std::string default_key;
		std::string default_cert;
		std::string default_pwd;
		std::string user_cacert;
		std::string user_key;
		std::string user_cert;
		std::string user_pwd;
		
		param() :is_default(1) {}
	};

	void get_mode(bool& is_regular, bool& is_need_extern_ip, std::string& tls_file_path, std::string& pwd, long& time_offset);
	
	void get_param(param &p);

	void set_param(const param &p);

    void session_login(const std::string &user_id, const std::string &session_id);
	
	void session_login(const web::login::user_info&);


	namespace app_agent
	{
		std::vector<std::pair<std::string, unsigned short>> get_support_protocol();
		/*{
			std::vector<std::pair<std::string, unsigned short>> support_protocol;
			support_protocol.emplace_back("http", 80);

			return support_protocol;
		}*/
		
	}

	class custom_interface
	{
	public:
		virtual void aaa()
		{
			
		}
	};

	class manager
	{
		std::shared_ptr<custom_interface> __;

		manager() : __(std::make_shared<custom_interface>())
		{

		}

	public:
		static manager& get_instance()
		{
			static manager _;
			return _;
		}

		void set(std::shared_ptr<custom_interface> ci)
		{
			__ = ci;
		}

		std::shared_ptr<custom_interface>& get()
		{
			return __;
		}
	};
}
