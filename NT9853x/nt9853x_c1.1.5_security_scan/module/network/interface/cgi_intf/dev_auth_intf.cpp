#include <string>
#include "dev_auth_intf.h"
#include "mainthread.h"
#include "json_param_manage.h"

namespace dev_auth
{
	void *RemoteloginCounterEntry(void *para)
	{		
		return NULL;
	}
	
	void runTimer()
	{
	}
	
	bool get_user_pwd(const std::string& user, std::string& pwd, is_user_equal f)
	{		
		const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
		GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
		for(int i = 0; i < MAX_USER_NUM; i++)
		{
			if((f && f(user, pUserParam[i].UserName)) || (f == NULL && user == pUserParam[i].UserName))
			{
				if(pUserParam[i].UserSwitch == 0)
				{
					return false;
					break;
				}
				
				pwd =pUserParam[i].Password;
				return true;
			}
		}
        return false;
	}

	void record_auth_result(const std::string& user, bool ok, is_user_equal f)
	{

	}

	char get_user_pwd2(const std::string& user, std::string& pwd, is_user_equal f)
	{
      return 0;
	}
}
 