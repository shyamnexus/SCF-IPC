#pragma once

#include <string>
//#include "mainthread.h"
namespace dev_auth
{
	enum 
	{
		RES_OK = 0,
		RES_NO_USER,
		RES_USER_BLOCKED
	};
	//extern int usercounter[MAX_USER_NUMBER];
	typedef bool(*is_user_equal)(const std::string& user, const std::string& dev_user);

	// Query user's pwd from dev.
	// user : in
	// pwd : out
	// f : if equal to NULL, it means user is not hashed. if not NULL, means caller provided a 
	//		way to compare dev_user and the hashed user.
	// return : false(user nonexistent or denied), true;
	bool get_user_pwd(const std::string& user, std::string& pwd, is_user_equal f = NULL);
	void record_auth_result(const std::string& user, bool ok, is_user_equal f = NULL);
	char get_user_pwd2(const std::string& user, std::string& pwd, is_user_equal f = NULL);
	void runTimer();
}
 