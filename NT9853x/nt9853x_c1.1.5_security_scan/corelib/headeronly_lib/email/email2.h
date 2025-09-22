#pragma once

#include <cstdlib> 
#include <string>
namespace email2
{
	typedef struct alarm_email_config
	{
		int enable{};
		const char *smtp_server;
		unsigned short smtp_port;
		const char *usr;
		const char *pwd;
		const char *sender;
		const char * const *to;
		unsigned int to_size;
		unsigned int encrypt_type; // 0:none 1:SSL 2:TLS 3:AUTO
		unsigned int min_interval_minitues;
		const char *subject;
		const char *content_header;
		bool store_first{};
	}alarm_email_config;

	typedef struct alarm_email_parm
	{
		const char *alarm_type;
		unsigned int alarm_type_priority; // small value means high priority and will display first
		const char *ch_name;
		const char *time;
		const char *jpg_name;
		const void *jpg_data;
		unsigned int jpg_data_size;
	}alarm_email_parm;

	typedef struct test_attachement // test email attachement struct
	{
		const std::string file_name;
		const std::string file_data;
		unsigned int file_data_size;
	}test_attachment;

	typedef void (*not_accumulate_callback)(
		const char *alarm_type,
		const char *ch_name,
		const char *time,
		const char *jpg_name,
		char *subject, 
		unsigned subject_buf_size, 
		char *content, 
		unsigned content_buf_size
		);
	void set_not_accumulate(not_accumulate_callback callback);
	void set_alarm_email_ip(const std::string& content_header);
	void set_alarm_email_config(const alarm_email_config *parm);
	void alarm_email(const alarm_email_parm *parm);

	enum
	{
		e_smtp_ok,
		e_smtp_resolve,
		e_smtp_connect,
		e_smtp_ssl_handshake,
		e_smtp_greeting,
		e_smtp_ehlo,
		e_smtp_starttls,
		e_smtp_auth,
		e_smtp_usr,
		e_smtp_pwd,
		e_smtp_mail,
		e_smtp_rcpt,
		e_smtp_data,
		e_smtp_data_content,
		e_smtp_data_attachment,
		e_smtp_data_end
	};
	
	enum
	{
		e_text_format,
		e_html_format
	};
	
	typedef void (*email_test_callback)(int result, void *parm);
	typedef struct email_test_param
	{
		int content_type;
		const char *content;
		email_test_callback callback;
		void *callback_parm;
		const alarm_email_config *c;
		
		email_test_param() : content_type(e_text_format), content(NULL), callback(NULL), callback_parm(NULL) {}
	}email_test_param;

	//start and stop must call in one thread;
	//stop must not call from callback
	//callback must not block
	void *email_test_start(const email_test_param *p);
	void *email_test_atcm_start(const email_test_param* p, test_attachment* ta);
	void email_test_stop(void **et);
	
	typedef void (*to_persian_calendar_cb)(int& year, int& month, int& day);
	void set_persian_calendar(to_persian_calendar_cb cb);
}

