#pragma once
#include <string.h>
#include <map>
#include <boost/function.hpp>
#include <web/common/parse_details.h>
#include <hl/smart_buffer.h>

namespace user_auth
{
	enum
	{
		RES_OK = 0,
		RES_NO_USER,
		RES_USER_BLOCKED,
		RES_VERIFY_FAILED,
		RES_USER_FORBIDIP,
		RES_NO_PERMISSION,
		RES_USER_EXPIRES,
		RES_USER_LOCKED
	};
 
	struct auth_result
    {
        std::string user;
        int result;
		int loginlimitcount;
		int locktime;
		int remainingtime;

        auth_result()
        {
        	loginlimitcount = 0;
			locktime = 0;
            result = -1;
			
			remainingtime = 0;
        }
    };

	struct auth_result_2
	{
		std::string user_id;
		std::string remote_ip;
		int result;
		std::string reason;

		auth_result_2()
		{
			result = -1;
		}
	};

	/*func:verify call back function 
	**	param: password
	*/
	typedef std::function<bool(const std::string&)> verify_func;

	/*func:compare hash user and dev_user 
	**param1 user, param2 dev_user
	*/
	
	typedef std::function<bool(const std::string&, const std::string&)> is_user_equal;
	typedef std::function<bool(const std::string&)> is_user_equal2;

	auth_result auth(const verify_func& verify, const std::string& user_name, const is_user_equal& f = NULL);
	auth_result_2 auth2(const verify_func& verify, const std::string &username, const std::string& ip, parse_details::protocol pro, const is_user_equal2& f = NULL, hl::shared_buffer body = hl::shared_buffer(), bool is_login = false);
}
