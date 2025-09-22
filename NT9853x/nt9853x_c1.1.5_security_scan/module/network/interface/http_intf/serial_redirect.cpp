#include "serial_redirect.h"
#include "json_param_manage.h"

serial_redirect::serial_redirect():m_syncTimer(1)
{
	callbackTimes = 0;
	redirect_flag = RS_TRUE;
	m_syncTimer.start();
}

serial_redirect& serial_redirect::instance()
{
	static serial_redirect s_serial_redirect;
	return s_serial_redirect;
}

void serial_redirect::register_api()
{
	web::register_api_param param_redirect("/API/Serialredirect/Switch", false, 10 * 1024, true, true);
	param_redirect.auth_type = param_redirect.e_all;
	web::register_api(param_redirect, HL_STRAND_BIND(&serial_redirect::serialRedirectSwitch, this, std::placeholders::_1, std::placeholders::_2));
	
	web::register_api_param param_read("/API/Serialredirect/Read", false, 10 * 1024, true, true);
	param_read.auth_type = param_read.e_all;
	web::register_api(param_read, HL_STRAND_BIND(&serial_redirect::readData, this, std::placeholders::_1, std::placeholders::_2));
}

void serial_redirect::serialRedirectSwitch(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
{
	const hl::json::Value *v = &hl::json::null_value();
	hl::json::document d;
	if (info->body.size())
	{
		if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
		{
			boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
			rep->set_code((hl::http::reply::status_code_enum)400);
			std::string strJson = "{\"result\":\"failed\",\"error_code\":\"param_error\"}";
			rep->set_content(strJson.data(), strJson.size());
			std::string str = "application/json";
			rep->set_header("Content-Type", str);
			handle(rep);
			return;
		}
		v = &d;
	}
	
	AutoReply rep(*v, handle);

	int nValue = 0;
	int is_redirect = -1;
	int tty = -1;
	ApiNode<bool> ndRedirectSwitch("redirect_switch");
	
	if(rep.FindMember(ndRedirectSwitch, nValue))
	{
		is_redirect = nValue;
	}
	else
	{
		return rep.SetRespond(0, "The request error!");
	}
	
	if(is_redirect)
	{
		mfd = open("/dev/ptmx", O_RDWR | O_NONBLOCK);
		grantpt(mfd);
		unlockpt(mfd);		
		fprintf(stderr,"%s\n",ptsname(mfd));
		tty = open(ptsname(mfd), O_RDONLY | O_WRONLY);	
		ioctl(tty, TIOCCONS);
		DEBUG("\033[1;31;40m<%s>(%d)==== is_redirect : true  \033[0m\n", __func__, __LINE__);
	}
	else
	{
		tty = open("/dev/console", O_RDONLY | O_WRONLY);
		ioctl(tty, TIOCCONS);
	}
	
	close(tty);
	
	return rep.SetRespond(1);
}

void serial_redirect::readData(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
{
	hl::json::document d;
	if (info->body.size())
	{
		if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
		{
			boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
			rep->set_code((hl::http::reply::status_code_enum)400);
			std::string strJson = "{\"result\":\"failed\",\"error_code\":\"param_error\"}";
			rep->set_content(strJson.data(), strJson.size());
			std::string str = "application/json";
			rep->set_header("Content-Type", str);
			handle(rep);
			return;
		}
	}
	
	char buf[1024*10] = {0};
	
	if(read(mfd,buf,sizeof(buf)))
	{	
		boost::shared_ptr<hl::http::reply> reply = boost::make_shared<hl::http::reply>();
		reply->set_code((hl::http::reply::status_code_enum)200);
		reply->set_content_type("html/text");
		buf[1024*10-1] = '\0';
		reply->set_content(buf, strlen(buf));
		handle(reply);
	}

	callbackTimes = 0;
	redirect_flag = RS_TRUE;
}


void SyncTimer::timer_callback()
{
	if(_fgupdate)
	{
		_fgupdate = false;
		return;
	}

	serial_redirect::instance().callbackTimes++;
	if(serial_redirect::instance().callbackTimes > 10 && serial_redirect::instance().redirect_flag == RS_TRUE)
	{
		int tty = -1;
		tty = open("/dev/console", O_RDONLY | O_WRONLY);
		ioctl(tty, TIOCCONS);
		DEBUG("\033[1;31;40m<%s>(%d)==== redirect console  \033[0m\n", __func__, __LINE__);
		serial_redirect::instance().callbackTimes = 0;
		serial_redirect::instance().redirect_flag = RS_FALSE;
	}

	start();
}
 