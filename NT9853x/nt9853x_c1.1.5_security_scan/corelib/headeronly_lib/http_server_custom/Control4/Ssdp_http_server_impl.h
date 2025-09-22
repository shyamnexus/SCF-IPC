#ifndef __SSDP_HTTP_SERVER_IMPL_H__
#define __SSDP_HTTP_SERVER_IMPL_H__

#include <iostream>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <syslog.h>
#include <boost/function.hpp>
#include <functional>
#include <boost/asio/unyield.hpp>
#include <http_server_custom/Control4/Ssdp_http_server.h>
///////////////////////////////////////
// Defines
///////////////////////////////////////
//#define DAEMON_NAME    		"sddpd"
//#define CONFIG_FILE		"/etc/sddpd.conf"
//#define CONFIG_FILE		"./sddpd.conf"

// using namespace Control_http_service;

namespace hl
{
	namespace http_server_custom
	{
		///////////////////////////////////////
		// Variables
		///////////////////////////////////////
		//static volatile int identify_signal = 0;
		//static volatile int termination_signal = 0;
		//static char config_file[256] = CONFIG_FILE;
		volatile int& identify_signal()
		{
			static volatile int _identify_signal = 0;
			return _identify_signal;
		}

		volatile int& termination_signal()
		{
			static volatile int _termination_signal = 0;
			return _termination_signal;
		}

		char* config_file()
		{
			static char _config_file[256] = "./sddpd.conf"; // CONFIG_FILE
			return _config_file;
		}

		

		/*****************************************************************************

		 Function Name: main

		 Description: Program entry

		 Parameters:  argc - Standard argument count
					  argv - Standard argument array

		 Returns:     int status code

		*****************************************************************************/

		ssdpservice::ssdpservice() :check_timer(ssdp_service::get_io_service())
		{
			Is_check_status = true;
			printf("<%s> [%d] create ssdpservice handle\n", __FUNCTION__, __LINE__);
		}

		ssdpservice::~ssdpservice()
		{
			printf("<%s> [%d] exit ssdpservice handle\n", __FUNCTION__, __LINE__);
			check_timer.cancel();
		}

		int ssdpservice::check_ssdpservice_process()
		{
			Start_timer();
			Control4deviceInfo p_dvrInfo;
			int ret = Control_http_service::Control4GetDevInfo(&p_dvrInfo, 1);
			if (ret != 0)
			{
				printf(" get device info error!  ret == %d \n", ret);
				Is_check_status = false;
				return -1;
			}

			SDDPHandle handle;
			char host[MAX_HOST_SIZE];
			int daemon;

			// Setup logging
			openlog(DAEMON_NAME, LOG_CONS | LOG_PID, LOG_LOCAL0);

			// Set up SDDP library
			SDDPInit(&handle);

			// Handle command line arguments, load config files as needed
			daemon = 0;//HandleArgs(argc, argv, handle);

			// daemonize if required, daemonStart will cause the starting process to
				// exit and the child will continue below
			if (daemon)
				daemonize();

			// Setup signal handling. USR1 sends IDENTIFY message
			signal(SIGTERM, SignalHandler);
			signal(SIGUSR1, SignalHandler);

			// Initialize the SDDP host name
			if (gethostname(host, MAX_HOST_SIZE) == 0)
				SDDPSetHost(handle, host);
			else
				SDDPSetHost(handle, "unknown");

			syslog(LOG_INFO, "Device Host %s\n", host);

			// Initialize SDDP device info
			//int ret = ReadSddpConfig(handle, config_file);

			ret = SDDPSetDevice(handle, 0, p_dvrInfo.product_name, p_dvrInfo.primary_proxy, p_dvrInfo.proxies,
				p_dvrInfo.manufacturer, p_dvrInfo.model, p_dvrInfo.driver, p_dvrInfo.max_age, false);

			//printf("p_dvrInfo->product_name :  %s  p_dvrInfo->primary_proxy : %s  p_dvrInfo->proxies : %s p_dvrInfo->manufacturer: %s  %s %d\n",
			//	p_dvrInfo.product_name, p_dvrInfo.primary_proxy, p_dvrInfo.proxies, p_dvrInfo.manufacturer, __FUNCTION__,__LINE__);
			if (ret)
			{
				SDDPShutdown(&handle);
				fprintf(stderr, "Incomplete config file `%s'\n", config_file());
				Is_check_status = false;
				return -1;
			}

			// Start up SDDP
			ret = SDDPStart(handle);
			if (ret != 0)
			{
				SDDPShutdown(&handle);
				printf("SDDPStart failed!!!\n");
				Is_check_status = false;
				return -1;
			}

			// Run SDDP loop
			while (!termination_signal())
			{
				// Call SDDP tick to process incoming and outgoing SDDP messages
				SDDPStatus ret = SDDPTick(handle);
				if (ret != 0)
				{
					usleep(100 * 1000);
					continue;
				}

				if (identify_signal())
				{
					// Send identify
					syslog(LOG_INFO, "Sending SDDP identify\n");

					SDDPIdentify(handle);

					identify_signal() = 0;
				}

				usleep(1000); // Don't hog the CPU
			}
			//printf("----------------%s : %d!!!\n",__FUNCTION__, __LINE__);
			// Shutdown SDDP
			SDDPShutdown(&handle);

			// Cleanup
			closelog();
			return 0;
		}

		void ssdpservice::Start_timer()
		{
			check_timer.expires_from_now(std::chrono::seconds(30));
			check_timer.async_wait(std::bind(&ssdpservice::on_timer, shared_from_this()));
		}

		void ssdpservice::on_timer()
		{
			if (Is_check_status == false)
			{
				printf("----------------%s : %d!!!\n", __FUNCTION__, __LINE__);
				Is_check_status = true;
				check_ssdpservice_process();
			}
			else
				Start_timer();
		}


		void Control4_ssdp_handel_internal()
		{

			boost::shared_ptr<ssdpservice> ap = boost::make_shared<ssdpservice>();
			ap->check_ssdpservice_process();
		}

		void* Control4_ssdp_handel(void* arg)
		{
			ssdp_service::async_call(std::bind(&Control4_ssdp_handel_internal));
			return NULL;
		}


		int Control4_ssdp(void)
		{
			pthread_attr_t attr;
			pthread_t pth;

			//p_Devinfo = (Control4deviceInfo *)malloc(sizeof(Control4deviceInfo));
#if 1
			if (pthread_attr_init(&attr) != 0) {
				perror("pthread_attr_init failure!");
				return -1;
			}

			if (pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED) != 0) {
				perror("pthread_attr_setdetachstate!");
				return -1;
			}
#endif

			if (pthread_create(&pth, &attr, Control4_ssdp_handel, NULL) != 0) {
				perror("pthread_create failure!");
				return -1;
			}

			return 0;

		}
		void Control4SavepParam(const std::string& s, std::map<std::string, std::string>& parambuf, const std::string& c)
		{
			std::string name, value;
			std::string::size_type pos1, pos2;
			pos2 = s.find(c);
			pos1 = 0;
			if (std::string::npos != pos2)
			{
				name = s.substr(pos1, pos2 - pos1);
				pos1 = pos2 + c.size();
				pos2 = s.find(c, pos1);
			}
			if (pos1 != s.length())
				value = s.substr(pos1);
			parambuf.insert(make_pair(name, value));
		}


		void Control4SplitpParam(const std::string& querystr, std::map<std::string, std::string>& parambuf)
		{
			std::string s(querystr, 1);
			std::string c = "&";
			std::string::size_type pos1, pos2;
			pos2 = s.find(c);
			pos1 = 0;
			while (std::string::npos != pos2)
			{
				Control4SavepParam(s.substr(pos1, pos2 - pos1), parambuf, "=");
				pos1 = pos2 + c.size();
				pos2 = s.find(c, pos1);
			}
			if (pos1 != s.length())
				Control4SavepParam(s.substr(pos1), parambuf, "=");
		}

		static const signed char base64val[] = {
			-1,-1,-1,-1, -1,-1,-1,-1, -1,-1,-1,-1, -1,-1,-1,-1,
			-1,-1,-1,-1, -1,-1,-1,-1, -1,-1,-1,-1, -1,-1,-1,-1,
			-1,-1,-1,-1, -1,-1,-1,-1, -1,-1,-1,-1, -1,-1,-1,-1,
			-1,-1,-1,-1, -1,-1,-1,-1, -1,-1,-1, 62, -1,-1,-1, 63,
			52, 53, 54, 55,  56, 57, 58, 59,  60, 61,-1,-1, -1,-1,-1,-1,
			-1,  0,  1,  2,   3,  4,  5,  6,   7,  8,  9, 10,  11, 12, 13, 14,
			15, 16, 17, 18,  19, 20, 21, 22,  23, 24, 25,-1, -1,-1,-1,-1,
			-1, 26, 27, 28,  29, 30, 31, 32,  33, 34, 35, 36,  37, 38, 39, 40,
			41, 42, 43, 44,  45, 46, 47, 48,  49, 50, 51,-1, -1,-1,-1,-1
		};
#define DECODE64(c)  (isascii(c) ? base64val[c] : -1)

		int base64_64_to_bits(char* out, const char* in)
		{
			int len = 0;
			register unsigned char digit1, digit2, digit3, digit4;

			if (in[0] == '+' && in[1] == ' ')
				in += 2;
			if (*in == '\r')
				return(0);

			do {
				digit1 = in[0];
				if (DECODE64(digit1) == -1)
					return(-1);
				digit2 = in[1];
				if (DECODE64(digit2) == -1)
					return(-1);
				digit3 = in[2];
				if (digit3 != '=' && DECODE64(digit3) == -1)
					return(-1);
				digit4 = in[3];
				if (digit4 != '=' && DECODE64(digit4) == -1)
					return(-1);
				in += 4;
				*out++ = (DECODE64(digit1) << 2) | (DECODE64(digit2) >> 4);
				++len;
				if (digit3 != '=')
				{
					*out++ = ((DECODE64(digit2) << 4) & 0xf0) | (DECODE64(digit3) >> 2);
					++len;
					if (digit4 != '=')
					{
						*out++ = ((DECODE64(digit3) << 6) & 0xc0) | DECODE64(digit4);
						++len;
					}
				}
			} while (*in && *in != '\r' && digit4 != '=');

			return (len);
		}

		int Control4ParseClientBase(const char* AuthorData, char* pUsername, char* pPasswd)
		{
			char userInfo[73] = { 0 };
			base64_64_to_bits(userInfo, AuthorData);
			char* pName = NULL;
			pName = strstr(userInfo, ":");
			if (NULL == pName)
				return -1;
			//parse username
			int nOffset = 0;
			int i = 0;
			for (i = 0; i < 32; i++)
			{
				if ((pUsername[i] = *(userInfo + nOffset)) == ':')
				{
					pUsername[i] = '\0';
					break;
				}
				nOffset++;
			}
			nOffset++;
			for (i = 0; i < 40; i++)
			{
				if ((pPasswd[i] = *(userInfo + nOffset)) == '\0')
				{
					pPasswd[i] = '\0';
					break;
				}
				nOffset++;
			}
			return 0;
		}

		int Control4ParseClientDigest(const char* msgbuf, Digest_Auth_t* pDigestInfo)
		{
			if (NULL == msgbuf || NULL == pDigestInfo)
				return -1;

			int	 nOffset;
			char* pUsername = NULL;
			char* pRealm = NULL;
			char* pNc = NULL;
			char* pCnonce = NULL;
			char* pQop = NULL;
			char* pNonce = NULL;
			char* pUri = NULL;
			char* pResponse = NULL;
			char* pStartBuf = NULL;
			int i = 0;

			pUsername = strstr((char*)msgbuf, "username");
			if (NULL == pUsername)
				return -1;
			//parse username
			nOffset = strlen("username=\"");
			for (i = 0; i < 32; i++)
			{
				if ((pDigestInfo->username[i] = *(pUsername + nOffset)) == '\"')
				{
					pDigestInfo->username[i] = '\0';
					break;
				}
				nOffset++;
			}

			pStartBuf = pUsername + sizeof("username");
			//parse realm
			pRealm = strstr(pStartBuf, "realm=\"");
			if (NULL == pRealm)
				return -1;
			nOffset = strlen("realm=\"");

			for (i = 0; i < 64; i++)
			{
				if ((pDigestInfo->realm[i] = *(pRealm + nOffset)) == '\"')
				{
					pDigestInfo->realm[i] = '\0';
					break;
				}
				nOffset++;
			}
			//parse nc
			char tmpnc[16] = { 0 };
			pNc = strstr(pStartBuf, "nc=");
			if (NULL == pNc)
				return -1;

			nOffset = strlen("nc=");
			for (i = 0; i < 16; i++)
			{
				if ((tmpnc[i] = *(pNc + nOffset)) == ',')
				{
					tmpnc[i] = '\0';
					break;
				}
				nOffset++;
			}
			pDigestInfo->nc = atoi(tmpnc);
			//parse cnonce
			pCnonce = strstr(pStartBuf, "cnonce=\"");
			if (NULL == pCnonce)
				return -1;

			nOffset = strlen("cnonce=\"");
			for (i = 0; i < 32; i++)
			{
				if ((pDigestInfo->cnonce[i] = *(pCnonce + nOffset)) == '\"')
				{
					pDigestInfo->cnonce[i] = '\0';
					break;
				}
				nOffset++;
			}
			//parse qop
			pQop = strstr(pStartBuf, "qop=\"");
			if (NULL == pQop)
				return -1;

			nOffset = strlen("qop=\"");
			for (i = 0; i < 16; i++)
			{
				if ((pDigestInfo->qop[i] = *(pQop + nOffset)) == '\"')
				{
					pDigestInfo->qop[i] = 0;
					break;
				}
				nOffset++;
			}
			//parse nonce
			pNonce = strstr(pStartBuf + 1, " nonce=\"");
			if (NULL == pNonce)
				return -1;

			//pDigestInfo->authtype = AUTH_DIGEST;

			nOffset = strlen(" nonce=\"");
			for (i = 0; i < 64; i++)
			{
				if ((pDigestInfo->nonce[i] = *(pNonce + nOffset)) == '\"')
				{
					pDigestInfo->nonce[i] = 0;
					break;
				}
				nOffset++;
			}

			pUri = strstr(pStartBuf + 1, "uri=\"");
			if (NULL == pUri)
				return -1;

			nOffset = strlen("uri=\"");
			for (i = 0; i < 64; i++)
			{
				if ((pDigestInfo->uri[i] = *(pUri + nOffset)) == '\"')
				{
					pDigestInfo->uri[i] = '\0';
					break;
				}
				nOffset++;
			}
			//parse response
			pResponse = strstr(pStartBuf + 1, "response=\"");
			if (NULL == pResponse)
				return -1;

			nOffset = strlen("response=\"");
			for (i = 0; i < 64; i++)
			{
				if ((pDigestInfo->response[i] = *(pResponse + nOffset)) == '\"')
				{
					pDigestInfo->response[i] = '\0';
					break;
				}
				nOffset++;
			}
			return 0;
		}


		int Control4LoginProcess(const boost::shared_ptr<web::api_req_info>& req, const web::reply_handle_type& reply_handle)
		{
			Control4_AuthorParam_t Author;
			memset(&Author, 0, sizeof(Author));

			std::string authorization = req->req.get_header_value("authorization");

			if (authorization.size())
			{
				const char* AuthorizationValue = authorization.c_str();
				if (NULL != strstr(AuthorizationValue, "Basic"))
				{
					AuthorizationValue += 6;
					Control4ParseClientBase(AuthorizationValue, Author.UserName, Author.PassWd);
					printf("user:%s\n", Author.UserName);
					printf("passwd:%s\n", Author.PassWd);
				}
				else if (NULL != strstr(AuthorizationValue, "Digest"))
				{
					Digest_Auth_t digestAuth;
					memset(&digestAuth, 0, sizeof(Digest_Auth_t));
					Control4ParseClientDigest(AuthorizationValue, &digestAuth);
					strncpy(Author.UserName, digestAuth.username, 32);
				}

				int ret;
				ret = Control_http_service::Control4LoginConfig(&Author);
				if (ret == 0)
				{
					return 1;
				}
				else
				{
					auto rep = boost::make_shared<hl::http::reply>();
					rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
					rep->set_code(rep->unauthorized);
					reply_handle(rep);
				}
				return 0;
			}

			char respStr[512];
			memset(respStr, 0, sizeof(respStr));

			sprintf(respStr, "<!DOCTYPE html>\r\n\
        	  <html><head><title>Document Error: Unauthorized</title></head>\r\n\
        	  <body><h2>Access Error: 401 -- Unauthorized</h2>\r\n\
        	  <p>Authentication Error: Your client does not have permission to access api from this server.</p>\r\n\
        	  </body>\r\n\
        	  </html>\r\n");
			int size = strlen(respStr);
			auto rep = boost::make_shared<hl::http::reply>();
			rep->set_header("Content-type", "text/xml");
			rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
			rep->set_code(rep->unauthorized);
			rep->set_content(respStr, size);
			reply_handle(rep);

			return 0;
		}

		void Control4_cgi_handler(const boost::shared_ptr<web::api_req_info>& req, const web::reply_handle_type& reply_handle)
		{
			if (Control4LoginProcess(req, reply_handle) != 1)
				return;

			if (req->req.query().size())
			{
				int ret;
				std::map<std::string, std::string> parambuf;
				std::map<std::string, std::string>::iterator it;
				Control4SplitpParam(req->req.query(), parambuf);

				auto rep = boost::make_shared<hl::http::reply>();

				if ((it = parambuf.find("opertortype")) != parambuf.end())
				{
					ret = Control_http_service::Control4CgiConfig(it->second);
					if (ret != 0)
					{
						printf(" Control4CgiConfig!  ret == %d \n", ret);
						rep->set_content("ERROR", strlen("ERROR"));
						reply_handle(rep);
					}
					else
					{
						printf(" Control4CgiConfig!  ret == %d \n", ret);
						rep->set_content("OK", strlen("OK"));
						reply_handle(rep);
					}
				}
				else
				{
					rep->set_content("ERROR", strlen("ERROR"));
					reply_handle(rep);
				}
			}
		}

		void register_Control4_service(bool is_internal)
		{
			HttpFunSwitch_t hfs;
			HttpFunctionSwitch(hfs);
			if (hfs.Control4_protocol == 1)
			{
				std::cout << "register_control4_service" << std::endl;
				Control4_ssdp();
				web::register_api_param param("/cgi-bin/pro_RemoteControl.do", is_internal, 1024 * 1024, false, true, false);
				param.is_safe = true;
				web::register_api(param, HL_STRAND_BIND(Control4_cgi_handler, std::placeholders::_1, std::placeholders::_2));
			}
		}

		/*****************************************************************************

		 Function Name: HandleArgs

		 Description: Handles command line arguments

		 Parameters:  argc - Standard argument count
					  argv - Standard argument array
					  handle - SDDP API handle

		 Returns:     1 if we should run as daemon

		*****************************************************************************/
		int HandleArgs(int argc, char* argv[], const SDDPHandle handle)
		{
			int daemon = 1;
			char c;

			// Check provided arguments
			while ((c = getopt(argc, argv, "nhp:c:d:|help")) != -1)
			{
				switch (c)
				{
				case 'h':
					PrintUsage(argc, argv);
					exit(EXIT_SUCCESS);
					break;

				case 'n':
					daemon = 0;
					break;

				case 'c':
					strcpy(config_file(), optarg);
					break;
				default:
					PrintUsage(argc, argv);
					exit(EXIT_SUCCESS);
					break;
				}
			}

			return daemon;
		}

		void daemonize()
		{
			pid_t pid, sid;

			syslog(LOG_INFO, "Daemonizing");
			// Fork off the parent process
			pid = fork();
			if (pid < 0)
			{
				exit(EXIT_FAILURE);
			}

			// If we got a good PID, then exit the parent process
			if (pid > 0)
			{
				exit(EXIT_SUCCESS);
			}

			// Change the file mode mask
			umask(0);

			// Create a new SID for the child process
			sid = setsid();
			if (sid < 0)
			{
				exit(EXIT_FAILURE);
			}

			// Change the current working directory
			if ((chdir("/")) < 0)
			{
				exit(EXIT_FAILURE);
			}
		}

		/*****************************************************************************

		 Function Name: SignalHandler

		 Description: Handles signals

		 Parameters:  iSignal - signal

		 Returns:     void

		*****************************************************************************/
		void SignalHandler(int iSignal)
		{
			if (iSignal == SIGUSR1)
			{
				syslog(LOG_INFO, "Received button push event signal\n");

				identify_signal() = 1;
			}
			else if (iSignal == SIGTERM || iSignal == SIGINT)
			{
				if (!termination_signal())
				{
					termination_signal() = 1;
					syslog(LOG_INFO, "Terminating...\n");
				}
			}
		}

		/*****************************************************************************

		 Function Name: PrintUsage

		 Description: Prints comandline options

		 Parameters:  argc - Standard argument count
					  argv - Standard argument array

		 Returns:     void

		*****************************************************************************/
		void PrintUsage(int argc, char* argv[])
		{
			if (argc >= 1)
			{
				printf("Usage: %s -n\n", argv[0]);
				printf("  Options:\n");
				printf("      -n\tDon't start as daemon\n");
				printf("      -c FILE\tLoad the config file FILE.  If this argument is not specified, \n");
				printf("             \tit defaults to %s\n", CONFIG_FILE);
			}
		}

		/*****************************************************************************

		 Function Name: ReadSddpConfig

		 Description: Reads the configuration file

		 Parameters:  handle - the SDDP API handle
					  configFile - File name of the configuration file

		 Returns:     int

		*****************************************************************************/
		int ReadSddpConfig(SDDPHandle handle, const char* configFile)
		{
			char line[256];
			char product_name[100], primary_proxy[100], proxies[256],
				manufacturer[100], model[100], driver[100];
			int max_age = 0;
			char* key, * sep, * val;
			FILE* file;

			file = fopen(configFile, "r");
			if (file)
			{
				while (fgets(line, sizeof(line), file))
				{
					key = skipWhitespace(line);
					if (!key || key[0] == ';')
						continue;

					sep = strchr(key, '=');
					if (!sep)
						continue;

					key = trimRight(key, sep);
					if (!key)
						continue;

					val = skipWhitespace(sep + 1);
					if (val)
						val = trimRight(val, val + strlen(val));

					if (strcmp(key, "Type") == 0)
						strcpy(product_name, val);
					else if (strcmp(key, "PrimaryProxy") == 0)
						strcpy(primary_proxy, val);
					else if (strcmp(key, "Proxies") == 0)
						strcpy(proxies, val);
					else if (strcmp(key, "Manufacturer") == 0)
						strcpy(manufacturer, val);
					else if (strcmp(key, "Model") == 0)
						strcpy(model, val);
					else if (strcmp(key, "Driver") == 0)
						strcpy(driver, val);
					else if (strcmp(key, "MaxAge") == 0)
						max_age = val ? atoi(val) : 1800;
				}

				fclose(file);

				SDDPSetDevice(handle, 0, product_name, primary_proxy, proxies,
					manufacturer, model, driver, max_age, false);
				return 1;
			}

			return 0;
		}

		char* trimRight(char* str, char* end)
		{
			if (end == str)
				return NULL;

			while (end > str)
			{
				if (!isspace(*(end - 1)))
					break;
				end--;
			}

			*end = '\0';
			return str;
		}

		char* skipWhitespace(char* str)
		{
			while (*str && isspace(*str))
				str++;
			return str;
		}
	}
}
#endif
