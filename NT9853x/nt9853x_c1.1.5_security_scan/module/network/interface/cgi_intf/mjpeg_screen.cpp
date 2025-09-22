#include <hl/json.h>
#include <hl/mutex.h>
#include <boost/enable_shared_from_this.hpp>
#include <boost/asio/io_service.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/shared_ptr.hpp>
#include <queue>
#include <iostream>
#include <stdio.h>
#include <rs_buffer/rs_buffer.h>
#include <hl/net_driver.h>
//#include "rs_buffer/impl/RSFrame.h"
#include <http_server_custom/mjpeg_screen/mjpeg_screen.h>
#include "mainthread.h"
#include "rsapplyparams.h"
#include "json_param_manage.h"

namespace hl
{
	namespace mjpeg_screen
	{
		bool get_pwd_by_usrname(const std::string& usr, std::string& pwd)
		{
			//const IpcSysJsonPara::UserParam_t* pUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
			const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
			GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

			for (int i = 0; i < MAX_USER_NUM; ++i)
			{
				std::string namestr = pUserParam[i].UserName;
				
				if(usr == namestr)
				{
					std::string pwdstr = pUserParam[i].Password;
					pwd = pwdstr;
					return true;
				}
			}
			
			return false;
		}
		
		bool start_pictrue(unsigned int chanal, unsigned int type, unsigned int quality, unsigned int fps, bool is_default)
		{
			unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, chanal);

			IpcSysJsonPara::SubStreamParam_t stSubStreamParam[MAX_CHN_NUM], stSubStreamParambp[MAX_CHN_NUM];
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
			rs_memcpy_s(stSubStreamParambp, sizeof(stSubStreamParambp), stSubStreamParam, sizeof(stSubStreamParam));
			stSubStreamParam[chanal].VideoType = VT_MJPEG;
			stSubStreamParam[chanal].UseVideoTypePlus = 0;
			stSubStreamParam[chanal].VideoQuality = quality;
			stSubStreamParam[chanal].Fps = fps;
			
			if(is_default == RS_TRUE)
			{
				stSubStreamParam[chanal].VideoQuality = 5;
				stSubStreamParam[chanal].Fps = 15;
			}
			
			if(stSubStreamParambp[chanal].VideoType != VT_MJPEG)
			{
				SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam, u32ChnParamBit, true);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParambp, stSubStreamParam, u32ChnParamBit);
			}
			
			return true;
		}
	}
}
