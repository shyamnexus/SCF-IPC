#pragma once 
#include <boost/make_shared.hpp>
#include <malloc.h>
#include <boost/lexical_cast.hpp>  
#include <hl/smart_buffer.h>
#include <boost/archive/iterators/base64_from_binary.hpp>
#include <boost/archive/iterators/binary_from_base64.hpp>
#include <boost/archive/iterators/transform_width.hpp>
#include <boost/pool/pool_alloc.hpp>

#ifdef _MSC_VER
#include <WinSock2.h>
#else
#include <sys/types.h>  
#include <sys/socket.h>
#endif


#include <hl/http/server.h>
#include <hl/mutex.h>
#include <web/common/digest_server.h>
#include <rs_common/RSFrame.h>

//#include <http_server_custom/pinetron/pinetron_http_server.h>
#include "pinetron_http_server.h"
#include <http_server_custom/common/http_intf.h>
#include <http_server_custom/common/http_stream_intf.h>
#include <rs_common/rfsframe.h>
#include <hl/uuid_generator.h>
#include <http_server_custom/common/common.h>

namespace hl
{
	namespace http_server_custom
	{
		namespace detail
		{
			using namespace http_stream2;
			using namespace pintron_http_service;

			typedef long long REFERENCE_TIME;
			typedef unsigned int UINT;
			typedef unsigned int DWORD;
			typedef unsigned short USHORT;
			typedef unsigned int TIME_T;

			struct local_timeval {
				unsigned int   tv_sec;         /* seconds */
				unsigned int    tv_usec;        /* and microseconds */
			};

			namespace const_data
			{
				const int MAX_CHANNELS = 32;
				const int LISTEN_PORT = 7000;
				const int BCAST_PORT = 9998;
				const int DATA_MAX_LEN = 1400;
				const int READ_BLOCK_LEN = 1024 * 1024;

				const int MsgParamIOAlarm2 = 518;
				const int MsgParamRecord2 = 519;
				const int MsgSetParam2 = 216;
				const int ParamToNet2 = 1;
				const int NetToParam2 = 0;

				const int IPCS_BOTTOM2 = -1;
				const char NON_NUM = '0';

				const int H264_STARTCODE_LEN = 4; /* 00 00 00 01 */
				const char RECORD_PARAM[] = "[Storage]\r\nMAIN\r\n[/Storage]\r\n[Data]\r\n%d\r\n[/Data]\r\n\r\n\r\n0\r\n\r\n";
				const char RECORD_PARAM_YEAR[] = "[Storage]\r\n MAIN \r\n[/Storage]\r\n<Year>\r\nYear:%d\r\n[Month]\r\n%s[/Month]\r\n</Year>\r\n\r\n0\r\n\r\n";
				const char RECORD_PARAM_MONTH[] = "[Storage]\r\n MAIN \r\n[/Storage]\r\n<Month>\r\nYear:%d\r\n month:%d\r\n%s</Month>\r\n\r\n0\r\n\r\n";
				const char RECORD_PARAM_DAY[] = "<Day>\r\nYear:%d\r\n month:%d\r\n Day:%d\r\n%s</Day>\r\n\r\n0\r\n\r\n";


				const char LITE_RECORD_PARAM[] = "[LastMonth]\r\n%s\r\n[/LastMonth]\r\n[PrevMonth]\r\n%s\r\n[/PrevMonth]\r\n<Month>\r\n Year: %d\r\nMonth: %d\r\n%s</month>\r\n\r\n\r\n0\r\n\r\n";
				const char LITE_RECORD_PARAM_YEAR[] = "[PrevMonth]\r\n EMPTY \r\n[/PrevMonth]\r\n<Month>\r\nYear:%d\r\nMonth:%d\r\n%s</Month>\r\n\r\n0\r\n\r\n";
				const char LITE_RECORD_PARAM_MONTH[] = "[PrevMonth]\r\n %s \r\n[/PrevMonth]\r\n[NextMonth]\r\n %s \r\n[/NextMonth]\r\n<Month>\r\nYear:%d\r\nMonth:%d\r\n%s</Month>\r\n\r\n0\r\n\r\n";
				const char LITE_RECORD_PARAM_DAY[] = "<Day>\r\nYear:%d\r\n month:%d\r\n Day:%d\r\n%s</Day>\r\n\r\n0\r\n\r\n";
				const char LITE_RECORD_PARAM_HOUR[] = "<Hour>\r\nYear:%d\r\n month:%d\r\n Day:%d\r\n Hour:%d\r\nClipCount:%d\r\n%s</Hour>\r\n\r\n0\r\n\r\n";
			}
			using namespace const_data;

			inline DWORD MAKE_MAGIC_CODE(char a, char b, char c, char d)
			{
				return (a | (b << 8) | (c << 16) | (d << 24));
			}

			inline REFERENCE_TIME TIMEVAL_TO_REFTIME(local_timeval time)
			{
				return ((time.tv_sec) * 10000000ll + (time.tv_usec) * 10ll);
			}

			enum heart_status_alarmchn
			{
				ALARM_IO,
				ALARM_PID,
				ALARM_LCD,
				ALARM_SOD,
				ALARM_PD,
				ALARM_FD,
				ALARM_CC,
				ALARM_MAX
			};

			struct Heart_Status_t
			{
				int MontionChn;
				int AlarmChn;
				int OnlineChn;
				int RecordChn;
				int OldonlineChn;
				int OldRecordChn;
				char StatusBuf[96];
			};
			typedef enum {
				DCI_ASPECT_RATIO_LEGACY = 0,
				DCI_ASPECT_RATIO_4_3,
				DCI_ASPECT_RATIO_16_9,
				DCI_ASPECT_RATIO_5_4,
				DCI_ASPECT_RATIO_3_2,
				DCI_ASPECT_RATIO_8_5,
				DCI_ASPECT_RATIO_5_3,
				DCI_ASPECT_RATIO_17_9,
			} dci_aspect_ratio_e;
			typedef long long REFERENCE_TIME;
#pragma pack(push, 4)
			struct net_stream_header_t
			{
				DWORD dwSyncCode; //Sync Code Unconditional:PDVR
				DWORD cbSize; //indicate the size of hearder. Unconditional: 1144
				DWORD dwVideoChannel; //Express the video channel of streaming. If the bite is 1 in Binary system, the channel of the position would be serviced.
				DWORD dwAudioChannel; //Express the video channel of streaming. If the bite is 1 in Binary system, the channel of the position would be serviced.
				DWORD lOffsetPts; //ignore if it’s not local file
				DWORD nTotalFrame; //ignore if it’s not local file
				DWORD dwAlarm; // ignore if it’s not local file
				DWORD dwMotion; // ignore if it’s not local file
				DWORD nFileSize; // ignore if it’s not local file
				struct local_timeval tDuration; // ignore if it’s not local file
				BYTE dReserved[4];
				struct local_timeval tStartTime; //it displays the beginning time in the playback and live.
				USHORT pnVideoFPS[32]; // ignore if it’s not local file
				char psCameraName[32][32]; //it display the name of camera and save as UTF8 type. Save 32channels.
			};
#pragma pack()


#pragma pack(push, 4)
			struct net_stream_t
			{
				DWORD dwSyncCode; //Sync Code
				UINT cbSize; //it shows the size of all frames or it shows the size of frame header.
				int nId; // Ignore UINT
				UINT bAudio : 1; // it show if it’s audio or not
				UINT nType : 2; // 0 == I Frame, 1 == B Frame, 2== P Frame
				UINT bAlarm : 1; //it shows the presence of Alarm.
				UINT bMotion : 1; //it shows the presence of Motion.
				UINT bLoss : 1; //it shows the presence of Video LOSS
				UINT bRec : 1; //it show if the recording is on or off.
				UINT bPB : 1;
				UINT bBackup : 1; //ignore
				UINT bPos1 : 1; //ignore
				UINT bPos2 : 1; //ignore
				UINT bPos3 : 1; //ignore
				UINT bPos4 : 1; //ignore
				UINT bEvent : 1; //it shows the presence of event
				UINT bWatermarkEnabled : 1; // it shows the presence of watermark important:
				UINT resereved_0 : 17; // reserved for future use
			//	UINT nAspectRatio:3; //dci_aspect_ratio_e format. Screen ratio
			//	UINT Resereved_1:11; 
			//	UINT bIPCamPTZ:1;
			//	UINT BIPCamAspect:1;
				UINT nChannel : 8; //it means the information channel. If bAudion is 1, it means audio and if it’s 0, it means video. 0~15 values are available. 0 is channel 1 and 15 is channel 16.
				UINT nFPS : 8; // frame rate
				UINT wAudioChannel : 16; //ignore
				struct local_timeval tTime; // TIMe
				REFERENCE_TIME nPTS; //it means PTS
				REFERENCE_TIME nDTS; //ignore
				union {
					struct {
						int nForwardDepend;
						int nBackwardDepend;
					};
					struct {
						short nIPCamPanFactor;
						short nIPCamTiltFactor;
						short nIPCamZoomFactor;
						BYTE nIPCamPTZModel;
						BYTE nIPCamReserved;
					};
				};
				int nSize; //it means the size of frame data. If the WatermarkEnable is 1 the tail(4byte)is added and the real frame data is nSize -4.
			};
#pragma pack()

			// playback 
			typedef struct _playback_ch
			{
				int type;
				int status;
				int montion;
			}playback_chn;

			typedef struct _playback_day
			{
				playback_chn p_chn[64]; // Maximum support 64
			}playback_day;

			typedef struct _playback_month
			{
				playback_day p_day[31];	// 31 days a month at most
			}playback_month;

			enum
			{
				RS_NO_RECORD = 0x0,
				RS_NORMAL_RECORD = 0x1,
				RS_ALARM_RECORD = 0x2,
				RS_MOTION_RECORD = 0x4,
				RS_IO_RECORD = 0x8
			};

			typedef struct _dvrInfo
			{
				int	count_channel;
				int count_camera;
				int count_audio;
				int count_alarmIn;
				int count_alarmOut;
				int service_port;
				char hostname[32];
				char model_desc[32];
			}dvrInfo;


			struct global_data
			{
				static DEVINFO2_S& devInfo()
				{
					static DEVINFO2_S _devInfo = { 0 }; // get device info;
					return _devInfo;
				}

				static int& userID()
				{
					static int _userID = -1; // get current login user ID;
					return _userID;
				}

				static Heart_Status_t& p_ActualStatus()
				{
					static Heart_Status_t _p_ActualStatus = { 0 };
					return _p_ActualStatus;
				}

				static long& s_time()
				{
					static long _s_time = 0;
					return _s_time;
				}

				static long& s_Stime()
				{
					static long _s_Stime = 0;
					return _s_Stime;
				}

				static long& operate_hour()
				{
					static long _operate_hour = 0;
					return _operate_hour;
				}
			};

			inline void* ems2_ssdp(void* arg)
			{
				struct sockaddr_in bcastaddr, localaddr;
				int addrlen;
				int sockfd = -1;
				int opt = 1;
				int ServicePort;
				_dvrInfo* p_dvrInfo = NULL;
				if (arg != NULL) {
					p_dvrInfo = (_dvrInfo*)arg;
				}
				char buf[256] = { 0 };
				char dvrInfo[256] = { 0 };
				memset(&localaddr, 0, sizeof(localaddr));
				localaddr.sin_family = AF_INET;
				localaddr.sin_addr.s_addr = htonl(INADDR_ANY);
				localaddr.sin_port = htons(BCAST_PORT);
				memset(&bcastaddr, 0, sizeof(bcastaddr));
				bcastaddr.sin_family = AF_INET;
				bcastaddr.sin_addr.s_addr = htonl(INADDR_ANY);
				bcastaddr.sin_port = htons(BCAST_PORT);
				sockfd = ::socket(AF_INET, SOCK_DGRAM, 0);

				setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, (const char*)&opt, sizeof(opt));
				bind(sockfd, (struct sockaddr*)&localaddr, sizeof(localaddr));
				addrlen = sizeof(bcastaddr);
				//std::cout << "------ems2_ssdp[1]------ " << std::endl;
				while (1) {
					recvfrom(sockfd, buf, sizeof(buf), 0, (struct sockaddr*)&localaddr, (socklen_t*)&addrlen);
					printf("receive from %s:%u %s\n", inet_ntoa(localaddr.sin_addr), ntohs(localaddr.sin_port), buf);

					ServicePort = iFGetWebPort();
					snprintf(dvrInfo, sizeof(dvrInfo), "HostName: %s\n Model-Desc: %s\n Channel-Count:%d\n"
						"Service-Port: %d\n Video:%s\n CameraCount:%d\n AudioCount:%d\n AlarmInCount: %d\nAlarmOutCount: %d\r\n",
						p_dvrInfo->hostname, p_dvrInfo->model_desc, p_dvrInfo->count_channel,
						ServicePort, "PAL", p_dvrInfo->count_camera, p_dvrInfo->count_audio,
						p_dvrInfo->count_alarmIn, p_dvrInfo->count_alarmOut);

					//std::cout << "------ems2_ssdp[2]------ " << std::endl;
					sendto(sockfd, dvrInfo, strlen(dvrInfo), 0, (struct sockaddr*)&localaddr, addrlen);
#ifdef _WIN32
					Sleep(1000);
#else
					sleep(1);
#endif
				}
				delete (_dvrInfo*)p_dvrInfo;
				return NULL;
			}

			inline char* get_curr_time(void)
			{
				static char cur_time[32] = { 0 };
				time_t timep;
				struct tm* p;
				time(&timep);
				p = localtime(&timep);

				snprintf(cur_time, sizeof(cur_time), "%04d/%02d/%02d %02d:%02d:%02d", 1900 + p->tm_year,
					1 + p->tm_mon, p->tm_mday, p->tm_hour, p->tm_min, p->tm_sec);
				return cur_time;
			}

			inline long start_time(void)
			{
				time_t timep;
				struct tm* p;
				time(&timep);
				p = localtime(&timep);
				timep = mktime(p);

				return (long)timep;
			}
			inline long end_time(void)
			{
				time_t timep;
				struct tm* p;
				time(&timep);
				p = localtime(&timep);
				timep = mktime(p);
				return (long)timep;
			}


			inline char* run_time(void)
			{
				int hour = 0;
				int minute = 0;
				int second = 0;
				long diff = 0;
				static char buf[16] = { 0 };
				//std::cout<<"operate_hour:"<<global_data::operate_hour()<<" end_time:"<<end_time() << " s_Stime:"<< global_data::s_Stime()<<std::endl;
				diff = (end_time() + global_data::operate_hour() * (3600 * 24)) - global_data::s_Stime();
				hour = diff / 3600;
				minute = (diff - (hour * 3600)) / 60;
				second = diff % 60;
				snprintf(buf, sizeof(buf), "%02d:%02d:%02d", hour, minute, second);
				return buf;
			}

			inline int pintron_ssdp(void)
			{
				if (global_data::s_Stime() == 0)
					global_data::s_Stime() = start_time();
				pthread_attr_t attr;
				pthread_t pth;
				int ret;
				int ServicePort;
				char HostName[20] = { 0 };
				DEVINFO2_S TmpDevinfo;// = {0};
				memset(&TmpDevinfo, 0, sizeof(DEVINFO2_S));
				if (pthread_attr_init(&attr) != 0) {
					perror("pthread_attr_init failure!");
					return -1;
				}

				if (pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED) != 0) {
					perror("pthread_attr_setdetachstate!");
					return -1;
				}
				ret = iFGetDevInfo(&TmpDevinfo, 1);
				if (ret != 0)
				{
					printf(" get device info error!  ret == %d \n", ret);
					return -1;
				}
				ServicePort = iFGetWebPort();
				_dvrInfo* p_dvrInfo = new _dvrInfo;
				memset(p_dvrInfo, 0, sizeof(_dvrInfo));
				p_dvrInfo->count_channel = TmpDevinfo.u8ChannelNum;
				p_dvrInfo->count_camera = TmpDevinfo.u8ChannelNum;
				p_dvrInfo->count_audio = TmpDevinfo.u8AudioNum;
				p_dvrInfo->count_alarmIn = TmpDevinfo.u8AlarmInNum;
				p_dvrInfo->count_alarmOut = TmpDevinfo.u8AlarmOutNum;
				p_dvrInfo->service_port = ServicePort;


				snprintf(HostName, sizeof(HostName), "RS%c%c%c%c%c%c", TmpDevinfo.s8MacAddr[9], TmpDevinfo.s8MacAddr[10],
					TmpDevinfo.s8MacAddr[12], TmpDevinfo.s8MacAddr[13],
					TmpDevinfo.s8MacAddr[15], TmpDevinfo.s8MacAddr[16]);
				snprintf(p_dvrInfo->hostname, sizeof(p_dvrInfo->hostname), "%s", HostName);
				snprintf(p_dvrInfo->model_desc, sizeof(p_dvrInfo->model_desc), "%s", TmpDevinfo.s8DeviceType);

				if (pthread_create(&pth, &attr, ems2_ssdp, (void*)p_dvrInfo) != 0) {
					perror("pthread_create failure!");
					return -1;
				}

				return 0;

			}

			inline int parse_post_param(const char* param, char out_key[32][32], char out_value[32][32])
			{
				char key_value[16][64];
				int i = 0;
				int ii = 0;
				int j = 0;
				char* str1;
				if (NULL == param) return -1;

				char* str = (char*)param;
				if (str[0] == '?') str++;
				for (i = 0; i < (int)strlen(str); i++) {
					if (str[i] != '&') {
						key_value[j][ii] = str[i];
						ii++;
					}
					else {
						key_value[j][ii] = '\0';
						ii = 0;
						j++;
					}
				}
				key_value[j][ii] = '\0';
				j++; i = 0;
				for (i = 0; i < j; i++) {
					str1 = strstr(key_value[i], "=");
					str1++;
					if (str) {
						snprintf(out_value[i], sizeof(out_value[i]), "%s", str1);
						strncpy(out_key[i], key_value[i], strlen(key_value[i]) - strlen(str1) - 1);
						out_key[i][strlen(key_value[i]) - strlen(str1) - 1] = '\0';
					}
				}

				return j;
			}
			inline int parse_post_param2(const char* param, char out_key[32][32], char out_value[64][64])
			{
				char key_value[16][64];
				int i = 0;
				int ii = 0;
				int j = 0;
				char* str1;
				if (NULL == param) return -1;

				char* str = (char*)param;
				if (str[0] == '?') str++;
				for (i = 0; i < (int)strlen(str); i++) {
					if (str[i] != '&') {
						key_value[j][ii] = str[i];
						ii++;
					}
					else {
						key_value[j][ii] = '\0';
						ii = 0;
						j++;
					}
				}
				key_value[j][ii] = '\0';
				j++; i = 0;
				for (i = 0; i < j; i++) {
					str1 = strstr(key_value[i], "=");
					str1++;
					if (str) {
						snprintf(out_value[i], sizeof(out_value[i]), "%s", str1);
						strncpy(out_key[i], key_value[i], strlen(key_value[i]) - strlen(str1) - 1);
						out_key[i][strlen(key_value[i]) - strlen(str1) - 1] = '\0';
					}
				}

				return j;
			}
#if 0
			int hex2num(char c)
			{
				if (c >= '0' && c <= '9') return c - '0';
				if (c >= 'a' && c <= 'z') return c - 'a' + 10;//����+10��ԭ����:����16���Ƶ�aֵΪ10
				if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
				return NON_NUM;
			}
			int URLDecode(const char* str, const int strSize, char* result, const int resultSize)
			{
				char ch, ch1, ch2;
				int i;
				int j = 0;//record result index

				if ((str == NULL) || (result == NULL) || (strSize <= 0) || (resultSize <= 0)) {
					return -1;
				}

				for (i = 0; (i < strSize) && (j < resultSize); ++i) {
					ch = str[i];
					switch (ch) {
					case '+':
						result[j++] = ' ';
						break;
					case '%':
						if (i + 2 < strSize) {
							ch1 = hex2num(str[i + 1]);//��4λ
							ch2 = hex2num(str[i + 2]);//��4λ
							if ((ch1 != NON_NUM) && (ch2 != NON_NUM))
								result[j++] = (char)((ch1 << 4) | ch2);
							i += 2;
							break;
						}
						else {
							break;
						}
					default:
						result[j++] = ch;
						break;
					}
				}

				result[j] = 0;
				return j;
			}
#endif

			/*
			inline void ParseClientBase(const char* AuthorData, char* pUsername, char* pPasswd)
			{
				size_t pos;
				hl::shared_buffer s = Base64Decode((const void*)AuthorData, strlen(AuthorData));
				std::string basicstr = std::string((const char*)(s.data()), s.size());
				if ((pos = basicstr.find(":")) != std::string::npos)
				{
					std::string puser, passwd;
					puser.assign(basicstr, 0, pos);
					passwd.assign(basicstr, pos + 1, basicstr.size());
					snprintf(pUsername, 32, "%s", puser.c_str());
					snprintf(pPasswd, 32, "%s", passwd.c_str());
				}
			}*/

			class ptr_manager
			{
				hl::mutex _mutex;
				std::map<unsigned long, boost::shared_ptr<void> > _map;
				unsigned long _count{};

			public:
				unsigned long get_key()
				{
					hl::mutex::scoped_lock lock(_mutex);
					return ++_count;
				}

				boost::shared_ptr<void> find_ptr(unsigned long key)
				{
					hl::mutex::scoped_lock lock(_mutex);
					auto it = _map.find(key);
					if (it == _map.end())
						return boost::shared_ptr<void>();

					return it->second;
				}

				void add_ptr(unsigned long key, boost::shared_ptr<void> ptr)
				{
					hl::mutex::scoped_lock lock(_mutex);
					_map.insert(std::pair<unsigned long, boost::shared_ptr<void>>(key, ptr));
				}

				void delete_ptr(unsigned long key)
				{
					hl::mutex::scoped_lock lock(_mutex);
					auto it = _map.find(key);
					if (it != _map.end())
					{
						_map.erase(key);
					}
				}

				static ptr_manager& instance()
				{
					static ptr_manager s_Test;
					return s_Test;
				}
			};

#if 0
			static int UserAuthor_pt(const hl::http::server::connection_ptr& conn)
			{
				std::cout << "returnnnn 111" << std::endl;
#if 1
				Web_AuthorParam_t Author;
				memset(&Author, 0, sizeof(Web_AuthorParam_t));
				const char* AuthorizationValue = conn->req.get_header_value("Authorization").c_str();
				if (NULL != strstr(AuthorizationValue, "Basic"))
				{
					AuthorizationValue += 6;
					ParseClientBase(AuthorizationValue, Author.UserName, Author.PassWd);
					int ret;
					mini_http::HttpLoginConfig(&Author, ret);
					if (ret == 0)
					{
						std::cout << "zhpnmbheheh000" << std::endl;
						return 1;
					}
					else
					{
						conn->rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
						conn->rep->set_code(conn->rep->unauthorized);
						conn->write_reply();
					}
					std::cout << "zhpnmbheheh2222" << std::endl;
					return 0;
				}
				else
#endif
				{
					global_data::userID() = iFGetUserInfo(digest.username, passwd);
					if (-1 == global_data::userID()) {
						// conn->rep->set_code(conn->rep->forbidden); // user error or passwd error!
						conn->rep->set_code(conn->rep->unauthorized); // user error or passwd error!
						conn->write_reply();
						return -1;
					}
					ret = iFGetDevInfo(&global_data::devInfo(), global_data::userID() + 1);
					if (ret != 0) {
						printf(" get device info error!  ret == %d \n", ret);
					}

					std::string s;
					if (!Authdigest(conn->req.get_header_value("Authorization").c_str(), s, conn->req.method.c_str(), dev_auth::get_user_pwd))
					{
						conn->rep.status = conn->rep.unauthorized;
						conn->rep->set_header("WWW-Authenticate", s.c_str());
						conn->rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
						conn->write_reply();
						std::cout << "zhpnmbheheh" << std::endl;
						return 0;
					}
					std::cout << "zhpnmbheheh111111" << std::endl;
					return 1;
				}

			}
#endif
#if 1
			inline bool UserAuthor_pt(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
#if 1
				std::cout << "autho==== " << conn->req.get_header_value("authorization") << std::endl;
				const char* AuthorizationValue = conn->req.get_header_value("authorization").c_str();
				if (!AuthorizationValue)
				{
					std::cout << __func__ << __LINE__ << "!!!!!!AuthorizationValue" << std::endl;
					conn->rep->set_code(conn->rep->unauthorized);
					conn->write_reply();
					return false;
				}

				char passwd[32] = { 0 };
				int ret;
				if (strstr(AuthorizationValue, "Basic"))
				{
					Web_AuthorParam_t Author;
					memset(&Author, 0, sizeof(Web_AuthorParam_t));
					AuthorizationValue += 6;
					ParseClientBase(AuthorizationValue, Author.UserName, Author.PassWd);
					HttpLoginConfig(&Author, ret);

					if (ret == 0)
					{
						std::cout << "zhpnmbheheh000" << std::endl; // chendanping
						global_data::userID() = iFGetUserInfo(Author.UserName, passwd);
						std::cout << "!!!!!!!!!!!!!!!!stream_header.psCameraName:" << global_data::userID() << std::endl;
						if (-1 == global_data::userID()) {
							conn->rep->set_code(conn->rep->unauthorized); // user error or passwd error!
							conn->write_reply();
							return false;
						}
						ret = iFGetDevInfo(&global_data::devInfo(), global_data::userID() + 1);
						if (ret != 0) {
							printf(" get device info error!  ret == %d \n", ret);
						}
						return true;
					}
					else
					{
						std::cout << __func__ << __LINE__ << "!!!!!!Basic error" << std::endl;
						conn->rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
						conn->rep->set_code(conn->rep->unauthorized);
						conn->write_reply();
						return false;
					}
				}

				//std::string authorization = conn->req.get_header_value("authorization");
				std::string authenticate;
				bool is_invok_auth2 = false;
				user_auth::auth_result_2 ar2 = digest_server::authenticate(conn->req.get_header_value("authorization"), authenticate, conn->req.method(), conn->remote_ip(), is_invok_auth2, parse_details::rfc2617, parse_details::protocol::http_no_session);
				if (ar2.result == user_auth::RES_OK)
				{
					std::cout << __func__ << __LINE__ << "Authorization ok" << std::endl;
					global_data::userID() = boost::lexical_cast<int>(ar2.user_id.c_str()); //iFGetUserInfo(const_cast<char*>(ar2.user_id.c_str()), passwd);
					if (-1 == global_data::userID()) {
						conn->rep->set_code(conn->rep->unauthorized); // user error
						conn->write_reply(NULL, false);
						return false;
					}
					ret = iFGetDevInfo(&global_data::devInfo(), global_data::userID() + 1);
					if (ret != 0) {
						printf(" get device info error!  ret == %d \n", ret);
					}

					return true;
				}

				conn->rep->set_code(conn->rep->unauthorized);
				conn->rep->set_header("WWW-Authenticate", authenticate);
				conn->rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
				conn->write_reply();
				std::cout << __func__ << __LINE__ << "Authorization error" << std::endl;
				return false;

#else
				char passwd[32] = { 0 };
				if (conn->req.get_header_value("Authorization").empty()) {
					char nonce[65] = { 0 };
					char auth[256] = { 0 };
					GetUniqId(nonce);
					conn->rep->set_code(conn->rep->unauthorized);
					snprintf(auth, sizeof(auth), "Digest realm=\"Control\", domain=\"PDVR M800\", \
								nonce=\"%s\", algorithm=MD5, qop=\"auth\"", nonce);
					conn->rep->set_header("WWW-Authenticate", auth);
					conn->rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
					conn->write_reply();
					return 0;
				}

				Web_AuthorParam_t Author;
				memset(&Author, 0, sizeof(Web_AuthorParam_t));
				const char* AuthorizationValue = conn->req.get_header_value("Authorization").c_str();
				if (NULL != strstr(AuthorizationValue, "Basic"))
				{

					AuthorizationValue += 6;
					ParseClientBase(AuthorizationValue, Author.UserName, Author.PassWd);
					int ret;
					mini_http::HttpLoginConfig(&Author, ret);

					if (ret == 0)
					{
						std::cout << "zhpnmbheheh000" << std::endl;
						global_data::userID() = iFGetUserInfo(Author.UserName, passwd);
						if (-1 == global_data::userID()) {
							// conn->rep->set_code(conn->rep->forbidden); // user error or passwd error!
							conn->rep->set_code(conn->rep->unauthorized); // user error or passwd error!
							conn->write_reply();
							return 0;
						}
						//digest.password = passwd;
						ret = iFGetDevInfo(&global_data::devInfo(), global_data::userID() + 1);
						if (ret != 0) {
							printf(" get device info error!  ret == %d \n", ret);
						}
						return 1;
					}
					else
					{
						conn->rep->set_header("WWW-Authenticate", "Basic realm=\"http server\"");
						conn->rep->set_code(conn->rep->unauthorized);
						conn->write_reply();
						return 0;
					}
#if 0


					std::cout << "zhpnmbheheh2222" << std::endl;
					return 0;
#endif
				}
				else {
					digest_t digest;
					char passwd[32] = { 0 };
					int ret = -1;
					digest_parse(&digest, (conn->req.get_header_value("Authorization")).c_str());
					printf("get from testRaysharp_14 response..............\n");
					digest.method = (char*)conn->req.method.c_str();
					global_data::userID() = iFGetUserInfo(digest.username, passwd);
					if (-1 == global_data::userID()) {
						// conn->rep->set_code(conn->rep->forbidden); // user error or passwd error!
						conn->rep->set_code(conn->rep->unauthorized); // user error or passwd error!
						conn->write_reply();
						return 0;
					}
					digest.password = passwd;
					ret = iFGetDevInfo(&global_data::devInfo(), global_data::userID() + 1);
					if (ret != 0) {
						printf(" get device info error!  ret == %d \n", ret);
					}
					printf("method==%s\n", digest.method);
					printf("realm== %s \n", digest.realm);
					printf("nonce = %s \n", digest.nonce);
					printf("uri = %s \n", digest.uri);
					printf("nc = %s \n", digest.nc);
					printf("algorithm = %s \n", digest.algorithm);
					printf("response: %s \n", digest.response);
					printf("end..............................................\n");

					std::cout << "cdp dvr passwd:" << digest.password << std::endl;
					//if (digest.algorithm == NULL)
					// digest.algorithm = "MD5";
					// judge 
					if (0 != digest_verification(&digest)) { // verfication failure!
						std::cout << "cdp dvr passwd fail" << std::endl;
						// conn->rep->set_code(conn->rep->forbidden); // user error or passwd error!
						conn->rep->set_code(conn->rep->unauthorized); // user error or passwd error!				
						conn->write_reply();
						return 0;
					}
					else
					{
						std::cout << "cdp dvr passwd succ" << std::endl;
					}
				}
				return 1;
#endif
			}
#endif

			inline void info_cgi_handle(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				std::cout << "cdp info_cgi_handle : " << conn->req.query() << std::endl;

				DEVCHN_INFO2_S* pDevChnInfo;
				pDevChnInfo = (DEVCHN_INFO2_S*)malloc(sizeof(DEVCHN_INFO2_S) * pintron_http_service::iFGetDevChnNum());
				memset(pDevChnInfo, 0, sizeof(DEVCHN_INFO2_S) * pintron_http_service::iFGetDevChnNum());
				conn->rep->set_header("Content-type", "text/plain");
				char str[1024] = { 0 };
				char HostName[20] = { 0 };
				snprintf(HostName, sizeof(HostName), "RS%c%c%c%c%c%c", global_data::devInfo().s8MacAddr[9], global_data::devInfo().s8MacAddr[10],
					global_data::devInfo().s8MacAddr[12], global_data::devInfo().s8MacAddr[13],
					global_data::devInfo().s8MacAddr[15], global_data::devInfo().s8MacAddr[16]);
				std::string FisheyeCamera;
				iFGetDevChnInfo(pDevChnInfo, pintron_http_service::iFGetDevChnNum());
				FisheyeCamera.clear();
				for (int chn = 0; chn < pintron_http_service::iFGetDevChnNum(); chn++)
				{
					if ((*((&pDevChnInfo[chn].u32Abilities) + (19 / 32)) >> (19 % 32)) & (unsigned int)0x01)//ABILITY_TYPE_FISH_EYE  19  bit
					{
						printf("chn:%d\n", chn);
						FisheyeCamera.append(boost::lexical_cast<std::string>(chn)).append(",");
					}

				}
				if (pDevChnInfo)free(pDevChnInfo);
				if (!FisheyeCamera.empty())
					FisheyeCamera.erase(FisheyeCamera.size() - 1, 1);
				snprintf(str, sizeof(str), "<System>\r\n"
					"ProtocolVersion: PDVR/1.0\r\n"
					"Model: %s\r\n"
					"CPUVersion: CPU/HD5K-APP-G922G2-R7097\r\n"
					"ApplicationVersion: %s\r\n"
					"MicomVersion: MICOM/\r\n"
					"BIOSVersion: BIOS/HD5K-UBT-G922G2-R7097\r\n"
					"KernelVersion: KERNEL/HD5K-LNX-G922G2-R7097\r\n"
					"CameraCount: %d\r\n"
					"AudioCount: %d\r\n"
					"AlarmInCount: %d\r\n"
					"AlarmOutCount: %d\r\n"
					"SystemEvtUsableFlag: ffe3\r\n"
					"HostName: %s\r\n"
					"Video: %s\r\n"
					"FisheyeCamera:%s\r\n"
					"Remark: None\r\n"
					"Auth: Super\r\n"
					"NetConnect: 1\r\n"
					"PosDeviceUsable: enable\r\n"
					"EncMaxCost: 480\r\n"
					"CustomMode: 0\r\n"
					"[PushService]\r\n"
					"PushService_Motion\r\n"
					"PushService_VLoss \r\n"
					"PushService_AlarmIn \r\n"
					"PushService_System\r\n"
					"[/PushService]\r\n"
					"[Privilege]\r\n"
					"Menu \r\n"
					"Backup \r\n"
					"Playback \r\n"
					"Ptz \r\n"
					"RecStop \r\n"
					"System \r\n"
					"Disk \r\n"
					"Account \r\n"
					"Time \r\n"
					"[/Privilege] \r\n"
					"</System>\r\n"
					"\r\n"
					"0\r\n", global_data::devInfo().s8DeviceType, global_data::devInfo().s8DevSwVer, global_data::devInfo().u8ChannelNum, global_data::devInfo().u8AudioNum,
					global_data::devInfo().u8AlarmInNum, global_data::devInfo().u8AlarmOutNum, HostName, (global_data::devInfo().u8VideoFormat == 0) ? "PAL" : "NTSC", FisheyeCamera.c_str());
				printf("s8DeviceType : %s \n", global_data::devInfo().s8DeviceType);
				printf("channel: %d \n", global_data::devInfo().u8ChannelNum);
				printf("u8AlarmInNum : %d \n", global_data::devInfo().u8AlarmInNum);
				printf("u8AudioNum :%d \n", global_data::devInfo().u8AudioNum);
				printf(" video format %d \n", global_data::devInfo().u8VideoFormat);

				conn->rep->set_content(str, strlen(str));
				conn->write_reply();
				global_data::s_time() = start_time();

			}

			inline void msg_info_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!UserAuthor_pt(result, conn, body))
					return;
				info_cgi_handle(result, conn, body);
			}

			struct dev_event_buffer
			{
				char eventBuf[512];
				int eventBufLen;
			};

			struct dev_status :public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<dev_status>
			{
				char _buf[512];
				std::vector<dev_event_buffer> _event_cache;
				boost::asio::steady_timer _timer;
				DEVCHN_INFO2_S* pstDevChnInfo;
				RSNet_SoleHddInfo2_t pSoleHddset;

				DevAllStatusRpt2  ReqDevStatusInfo;
				char HardDiskStatus[5];
				char RecordBuf[5];
				unsigned long long TotalHddSize;
				unsigned long long FreeHddSize;
				unsigned long long TotalFreeTime;
				unsigned char HddFreeTime_Min;
				unsigned long key;

				//static char StatusBuf[100];
				dev_status() : _timer(get_strand())
				{
					memset(&global_data::p_ActualStatus(), 0, sizeof(Heart_Status_t));
					pstDevChnInfo = (DEVCHN_INFO2_S*)malloc(sizeof(DEVCHN_INFO2_S) * pintron_http_service::iFGetDevChnNum());
					memset(&pSoleHddset, 0, sizeof(RSNet_SoleHddInfo2_t));
					memset(&ReqDevStatusInfo, 0, sizeof(DevAllStatusRpt2));
					bzero(HardDiskStatus, 5);
					bzero(RecordBuf, 5);
					//bzero(StatusBuf, 50);
					TotalHddSize = 0;
					FreeHddSize = 0;
					TotalFreeTime = 0;
					HddFreeTime_Min = 0;
					std::cout << "come" << std::endl;

				}
				~dev_status() {
					std::cout << " quit" << std::endl;
					ptr_manager::instance().delete_ptr(key);
					if (pstDevChnInfo)free(pstDevChnInfo);
				}

				static void eventCB(int iChnn, Pintron_http_alarm_E iAlarmType, void* ptr)
				{
					Heart_Status_t& p_ActualStatus = global_data::p_ActualStatus();
					bzero(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf));
					auto it = ptr_manager::instance().find_ptr((unsigned long)ptr);
					if (!it)
					{			
						std::cout << "dev_status key is NULL\n";
						return;
					}
					boost::shared_ptr<dev_status> ref = boost::static_pointer_cast<dev_status>(it);
					static int alarmchns[ALARM_MAX] = { 0 }; /* A data structure is Shared when sending, but each type of alarm needs to be turned on independently */


					switch (iAlarmType)
					{
					case Pintron_Http_Motion_Alarm:
					{
						p_ActualStatus.MontionChn |= (1 << iChnn);
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "MotionDetection: %04x\r\n", p_ActualStatus.MontionChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "MotionDetection: %08x\r\n", p_ActualStatus.MontionChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "MotionDetection: %016x\r\n", p_ActualStatus.MontionChn);
						}
						break;
					}

					case Pintron_Http_IO_Alarm:
					{
						alarmchns[ALARM_IO] |= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_IO];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}

					case Pintron_Http_Video_Loss_Alarm:
					{
						p_ActualStatus.OnlineChn &= (~(1 << iChnn));
						break;
					}

					case Pintron_Http_IPC_ONLINE:
					{
						p_ActualStatus.OnlineChn |= (1 << iChnn);
						if (p_ActualStatus.OldonlineChn != p_ActualStatus.OnlineChn)
						{
							if (pintron_http_service::iFGetDevChnNum() <= 16)
							{
								snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %04x\r\n", p_ActualStatus.OnlineChn);
							}
							else if (pintron_http_service::iFGetDevChnNum() <= 32)
							{
								snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %08x\r\n", p_ActualStatus.OnlineChn);
							}
							else if (pintron_http_service::iFGetDevChnNum() <= 64)
							{
								snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %016x\r\n", p_ActualStatus.OnlineChn);
							}
							p_ActualStatus.OldonlineChn = p_ActualStatus.OnlineChn;
						}
						else
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "CurrentTime: %s\r\nOperationTime: %s\r\n", get_curr_time(), run_time());
						}

						break;
					}

					case Pintron_Http_IPC_OFFLINE:
					{
						p_ActualStatus.OnlineChn &= (~(1 << iChnn));

						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %04x\r\n", p_ActualStatus.OnlineChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %08x\r\n", p_ActualStatus.OnlineChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %016x\r\n", p_ActualStatus.OnlineChn);
						}
						p_ActualStatus.OldonlineChn = p_ActualStatus.OnlineChn;
						break;
					}

					case Pintron_Http_IPC_OUTLINE:
					{
						snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "CurrentTime: %s\r\nOperationTime: %s\r\n", get_curr_time(), run_time());
						break;
					}

					case Pintron_Http_Motion_End_Alarm:
					{
						p_ActualStatus.MontionChn &= (~(1 << iChnn));
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "MotionDetection: %04x\r\n", p_ActualStatus.MontionChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "MotionDetection: %08x\r\n", p_ActualStatus.MontionChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "MotionDetection: %016x\r\n", p_ActualStatus.MontionChn);
						}
						break;
					}
					case Pintron_Http_IO_End_Alarm:
					{
						alarmchns[ALARM_IO] &= (~(1 << iChnn));
						p_ActualStatus.AlarmChn = alarmchns[ALARM_IO];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_HDD_Error:
					{
						snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "HardDiskOK: %s\r\n", "NO");
						break;
					}
					case Pintron_Http_PID_Alarm:
					{
						alarmchns[ALARM_PID] |= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_PID];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PID-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PID-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PID-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_PID_End_Alarm:
					{
						alarmchns[ALARM_PID] ^= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_PID];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PID-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PID-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PID-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_LCD_Alarm:
					{
						alarmchns[ALARM_LCD] |= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_LCD];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-LCD-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-LCD-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-LCD-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_LCD_End_Alarm:
					{
						alarmchns[ALARM_LCD] ^= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_LCD];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-LCD-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-LCD-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-LCD-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_SOD_Alarm:
					{
						alarmchns[ALARM_SOD] |= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_SOD];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-SOD-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-SOD-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-SOD-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_SOD_End_Alarm:
					{
						alarmchns[ALARM_SOD] ^= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_SOD];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-SOD-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-SOD-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-SOD-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_PD_Alarm:
					{
						alarmchns[ALARM_PD] |= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_PD];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PD-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PD-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PD-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_PD_End_Alarm:
					{
						alarmchns[ALARM_PD] ^= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_PD];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PD-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PD-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-PD-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_FD_Alarm:
					{
						alarmchns[ALARM_FD] |= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_FD];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-FD-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-FD-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-FD-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_FD_End_Alarm:
					{
						alarmchns[ALARM_FD] ^= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_FD];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-FD-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-FD-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-FD-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_CC_Alarm:
					{
						alarmchns[ALARM_CC] |= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_CC];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-CC-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-CC-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-CC-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					case Pintron_Http_CC_End_Alarm:
					{
						alarmchns[ALARM_CC] ^= (1 << iChnn);
						p_ActualStatus.AlarmChn = alarmchns[ALARM_CC];
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-CC-AlarmChannel: %04x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-CC-AlarmChannel: %08x\r\n", p_ActualStatus.AlarmChn);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "IVS-CC-AlarmChannel: %016x\r\n", p_ActualStatus.AlarmChn);
						}
						break;
					}
					default:
					{
						snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "CurrentTime: %s\r\nOperationTime: %s\r\n", get_curr_time(), run_time());
						break;
					}

					}

					if (iAlarmType == Pintron_Http_Video_Loss_Alarm)  //video loss
					{
						if (p_ActualStatus.OnlineChn != p_ActualStatus.OldonlineChn)  //online channel change
						{
							ref->dev_status::eventCallBack();
							p_ActualStatus.OldonlineChn = p_ActualStatus.OnlineChn;
							DevAllStatusRpt2 ReqDevStatusInfo2;
							memset(&ReqDevStatusInfo2, 0, sizeof(ReqDevStatusInfo2));
							iFRequestDevStatus(DEVALLSTATUS2, &ReqDevStatusInfo2);   //check the record channel
							if (ReqDevStatusInfo2.HddStatus[0])
							{
								p_ActualStatus.RecordChn = 0;

								for (int Chn = 0; Chn < pintron_http_service::iFGetDevChnNum(); Chn++)
								{

									if (p_ActualStatus.OnlineChn & (1 << Chn))
									{
										if (ReqDevStatusInfo2.RecordAllStatus[Chn])
										{
											p_ActualStatus.RecordChn |= (1 << Chn);
										}

									}
								}

							}
							if (p_ActualStatus.RecordChn != p_ActualStatus.OldRecordChn)
							{
								p_ActualStatus.OldRecordChn = p_ActualStatus.RecordChn;
								if (pintron_http_service::iFGetDevChnNum() <= 16)
								{
									snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %04x\r\nVideoRecordChannel: %04x\r\n",
										p_ActualStatus.OnlineChn, p_ActualStatus.RecordChn);
								}
								else if (pintron_http_service::iFGetDevChnNum() <= 32)
								{
									snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %08x\r\nVideoRecordChannel: %08x\r\n",
										p_ActualStatus.OnlineChn, p_ActualStatus.RecordChn);
								}
								else if (pintron_http_service::iFGetDevChnNum() <= 64)
								{
									snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %08x\r\nVideoRecordChannel: %016x\r\n",
										p_ActualStatus.OnlineChn, p_ActualStatus.RecordChn);
								}
							}
							else
							{
								if (pintron_http_service::iFGetDevChnNum() <= 16)
								{
									snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %04x\r\n", p_ActualStatus.OnlineChn);
								}
								else if (pintron_http_service::iFGetDevChnNum() <= 32)
								{
									snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %08x\r\n", p_ActualStatus.OnlineChn);
								}
								else if (pintron_http_service::iFGetDevChnNum() <= 64)
								{
									snprintf(p_ActualStatus.StatusBuf, sizeof(p_ActualStatus.StatusBuf), "VideoConnectedChannel: %016x\r\n", p_ActualStatus.OnlineChn);
								}
							}

						}
					}
					else {
						ref->dev_status::eventCallBack();
					}
				}

				void eventCallBack()
				{
					HL_STRAND_ENSURE(&dev_status::eventCallBack, shared_from_this());
					_event_cache.push_back(dev_event_buffer());
					dev_event_buffer& event_buffer = _event_cache.back();
					memcpy(event_buffer.eventBuf, global_data::p_ActualStatus().StatusBuf, strlen(global_data::p_ActualStatus().StatusBuf));
					event_buffer.eventBufLen = strlen(event_buffer.eventBuf);
				}

				void handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					HL_STRAND_ENSURE(&dev_status::handler, shared_from_this(), result, conn, body);
					go(result, conn, body);
				}
#include <boost/asio/yield.hpp>

				void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					if (!result)
						return;

					reenter(this)
					{
						conn->set_data_callback(HL_STRAND_BIND(&dev_status::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						yield conn->auth_result(true, true);

						conn->rep->set_header("Content-type", "text/plain");
						conn->rep->set_header("Transfer-Encoding", "chunked");
						conn->rep->set_content_length(0, true);
						conn->is_chunked(true);
						//conn->rep->to_buffers(true);
						yield conn->write_reply(HL_STRAND_BIND(&dev_status::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

						iFGetDevChnInfo(pstDevChnInfo, pintron_http_service::iFGetDevChnNum());
						for (int chn = 0; chn < pintron_http_service::iFGetDevChnNum(); chn++)
						{
							if (pstDevChnInfo[chn].u8CurChnState == 2)
								global_data::p_ActualStatus().OnlineChn |= (1 << chn);
						}
						global_data::p_ActualStatus().OldonlineChn = global_data::p_ActualStatus().OnlineChn;

						iFRequestDevStatus(DEVALLSTATUS2, &ReqDevStatusInfo);
						if (ReqDevStatusInfo.HddStatus[0])
						{
							global_data::p_ActualStatus().RecordChn = 0;
							strcpy(HardDiskStatus, "YES");
							for (int Chn = 0; Chn < pintron_http_service::iFGetDevChnNum(); Chn++)
							{

								if (global_data::p_ActualStatus().OnlineChn & (1 << Chn))
								{
									if (ReqDevStatusInfo.RecordAllStatus[Chn])
									{
										global_data::p_ActualStatus().RecordChn |= (1 << Chn);
										strcpy(RecordBuf, "YES");
									}

								}
							}
							if (global_data::p_ActualStatus().RecordChn == 0)
							{
								strcpy(RecordBuf, "NO");
							}
						}
						else
						{
							strcpy(HardDiskStatus, "NO");
							strcpy(RecordBuf, "NO");
							global_data::p_ActualStatus().RecordChn = 0;
						}
						global_data::p_ActualStatus().OldRecordChn = global_data::p_ActualStatus().RecordChn;
						for (int HddNum = 0; HddNum < iFGetDevHddNum(); HddNum++)
						{
							iFHddParamAdapter(NULL, &pSoleHddset, HddNum, ParamToNet2, 0);
							if (pSoleHddset.HddState == 2 || pSoleHddset.HddState == 3 || pSoleHddset.HddState == 4)
							{
								/* K bit to GB */
								TotalHddSize += pSoleHddset.HddTotalSize >> 20;
								FreeHddSize += pSoleHddset.HddFreeSize >> 20;
								TotalFreeTime += pSoleHddset.HddFreeRecord;
								//break;
							}
						}
						HddFreeTime_Min = (unsigned char)((TotalFreeTime % 3600) / 60);
						if (pintron_http_service::iFGetDevChnNum() <= 16)
						{
							snprintf(_buf, sizeof(_buf), "CurrentTime: %s\r\n"
								"OperationTime: %s\r\n"
								"VideoConnectedChannel: %04x\r\n"
								"AudioConnectedChannel: 0001\r\n"
								"VideoRecordChannel: %04x\r\n"
								"AlarmChannel: %04x\r\n"
								"MotionDetection: %04x\r\n"
								"DigitalInput: 0000\r\n"
								"DigitalOutput: 0000\r\n"
								"SystemCheck: 0101\r\n"
								"BuzzerOn: N0\r\n"
								"TotalHddSize: %lldG\r\n"
								"FreeHddSize: %lldG\r\n"
								"PossibleRecordTime: %lld:%d:00\r\n"
								"BackupOn: NO\r\n"
								"RecordOn: %s\r\n"
								"ScheduleOn: NO\r\n"
								"HardDiskOK: %s\r\n",
								get_curr_time(), run_time(), global_data::p_ActualStatus().OnlineChn, global_data::p_ActualStatus().RecordChn, global_data::p_ActualStatus().AlarmChn,
								global_data::p_ActualStatus().MontionChn, TotalHddSize, FreeHddSize, TotalFreeTime, HddFreeTime_Min, RecordBuf, HardDiskStatus);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 32)
						{
							snprintf(_buf, sizeof(_buf), "CurrentTime: %s\r\n"
								"OperationTime: %s\r\n"
								"VideoConnectedChannel: %08x\r\n"
								"AudioConnectedChannel: 00000001\r\n"
								"VideoRecordChannel: %08x\r\n"
								"AlarmChannel: %08x\r\n"
								"MotionDetection: %08x\r\n"
								"DigitalInput: 00000000\r\n"
								"DigitalOutput: 00000000\r\n"
								"SystemCheck: 0101\r\n"
								"BuzzerOn: N0\r\n"
								"TotalHddSize: %lldG\r\n"
								"FreeHddSize: %lldG\r\n"
								"PossibleRecordTime: %lld:%d:00\r\n"
								"BackupOn: NO\r\n"
								"RecordOn: %s\r\n"
								"ScheduleOn: NO\r\n"
								"HardDiskOK: %s\r\n",
								get_curr_time(), run_time(), global_data::p_ActualStatus().OnlineChn, global_data::p_ActualStatus().RecordChn, global_data::p_ActualStatus().AlarmChn,
								global_data::p_ActualStatus().MontionChn, TotalHddSize, FreeHddSize, TotalFreeTime, HddFreeTime_Min, RecordBuf, HardDiskStatus);
						}
						else if (pintron_http_service::iFGetDevChnNum() <= 64)
						{
							snprintf(_buf, sizeof(_buf), "CurrentTime: %s\r\n"
								"OperationTime: %s\r\n"
								"VideoConnectedChannel: %016x\r\n"
								"AudioConnectedChannel: 00000001\r\n"
								"VideoRecordChannel: %016x\r\n"
								"AlarmChannel: %016x\r\n"
								"MotionDetection: %016x\r\n"
								"DigitalInput: 0000000000000000\r\n"
								"DigitalOutput: 000000000000000\r\n"
								"SystemCheck: 0101\r\n"
								"BuzzerOn: N0\r\n"
								"TotalHddSize: %lldG\r\n"
								"FreeHddSize: %lldG\r\n"
								"PossibleRecordTime: %lld:%d:00\r\n"
								"BackupOn: NO\r\n"
								"RecordOn: %s\r\n"
								"ScheduleOn: NO\r\n"
								"HardDiskOK: %s\r\n",
								get_curr_time(), run_time(), global_data::p_ActualStatus().OnlineChn, global_data::p_ActualStatus().RecordChn, global_data::p_ActualStatus().AlarmChn,
								global_data::p_ActualStatus().MontionChn, TotalHddSize, FreeHddSize, TotalFreeTime, HddFreeTime_Min, RecordBuf, HardDiskStatus);
						}
						if (strlen(_buf) > 0)
						{
							yield conn->write(_buf, strlen(_buf),HL_STRAND_BIND(&dev_status::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						}
						key = ptr_manager::instance().get_key();
						ptr_manager::instance().add_ptr(key, shared_from_this());
						vFSetAlarmFunCallBack((pFPintronHttpAlarmCB)eventCB, (void*)key);

						while (1)
						{
							_timer.expires_from_now(std::chrono::seconds(1));
							yield _timer.async_wait(HL_STRAND_BIND(&dev_status::go, shared_from_this(), true, conn, hl::http::server::message_type()));
#if 1
							if (_event_cache.size() > 0) {
								for (int i = 0; i < (int)_event_cache.size(); i++) {
									//std::cout << "_event_cache[i].eventBuf: " << _event_cache[i].eventBuf << "size:"<<strlen(_event_cache[i].eventBuf)<< std::endl;
									memcpy(_buf, _event_cache[i].eventBuf, sizeof(_buf));
								}
								yield conn->write(_buf, strlen(_buf), HL_STRAND_BIND(&dev_status::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
								_event_cache.clear();

							}
							else {
								snprintf(_buf, sizeof(_buf), "CurrentTime: %s\r\nOperationTime: %s\r\n",
									get_curr_time(), run_time());
								yield conn->write(_buf, strlen(_buf), HL_STRAND_BIND(&dev_status::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							}

#endif
#if 0
							snprintf(_buf, sizeof(_buf), "CurrentTime: %s\r\nOperationTime: %s\r\n",
								get_curr_time(), run_time());
							yield conn->write(_buf, strlen(_buf));
#endif
						}
					}

				}
#include <boost/asio/unyield.hpp>

			};


			inline void msg_status_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!UserAuthor_pt(result, conn, body))
					return;

				boost::make_shared<dev_status>()->handler(result, conn, body);
			}

			inline long str_to_long(const char* str)
			{
				long num = -1;

				if (NULL == str) return num;

				sscanf(str, "%lx", &num);
				return num;
			}

			inline long long str_to_int(const char* str)
			{
				long long num = -1;

				if (NULL == str) return num;

				sscanf(str, "%lld", &num);
				return num;
			}

			inline int str_to_time(const char* str, int& year, int& month, int& day, int& hour, int& min)
			{
				if (NULL == str) return -1;
				sscanf(str, "%04d%02d%02d%02d%02d", &year, &month, &day, &hour, &min);
				return 0;
			}

			inline int str_to_time_sec(const char* str, int& year, int& month, int& day, int& hour, int& min, int& sec)
			{
				if (NULL == str) return -1;
				sscanf(str, "%04d%02d%02d%02d%02d%02d", &year, &month, &day, &hour, &min, &sec);
				return 0;
			}

			inline int U64ToRecTime2(unsigned long long u64Time, record_time2_t& recTime)
			{
				struct tm trueTime = { 0 };
				long tmpTvSecc = 0;

				tmpTvSecc = u64Time / 1000000;
				gmtime_r(&tmpTvSecc, &trueTime);
				recTime.year = trueTime.tm_year - 100;/*means  +1900-2000*/
				recTime.month = trueTime.tm_mon + 1;
				recTime.day = trueTime.tm_mday;
				recTime.hour = trueTime.tm_hour;
				recTime.minute = trueTime.tm_min;
				recTime.second = trueTime.tm_sec;
				return 0;
			}

			inline int channel_bit_to_num(int BitChn, int MaxChn)
			{
				int NumChn = -1;
				if (BitChn < 0) return -1;
				else if (BitChn == 0) return 0;
				else
				{
					for (int i = 0; i < MaxChn; i++)
					{
						if (BitChn & (1 << i))
						{
							NumChn = i + 1;
							break;
						}
					}
				}
				return NumChn;
			}

			// send live stream
			struct monitor_cgi : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<monitor_cgi>
			{
				std::vector<RT_Stream_Param_t> rt_streams;
				int current_stream_index;
				RTFRAMEINFO_S rtinfo;
				net_stream_header_t	stream_header;
				net_stream_t  net_stream;
				RSFrameHead* rsFrameHead;
				REFERENCE_TIME pts;
				DEVCHN_INFO2_S* pstDevChnInfo;
				char key[32][32];
				char value[32][32];
				int stream_type;
				long  total_video_channel;
				long  total_audio_channel;
				int v_ch;
				int a_ch;
				int ret;
				int count;
				int frame_len;
				int no_data_ch_num;
				hl::http::server::connection_ptr _conn;
				bool _dead;
				/* Video recording information storage structure */
				DevAllStatusRpt2 ReqDevStatusInfo;
				DEVCHN_INFO2_S ChannelInfo;

				int RecordType;
				int RecordState;
				int VideoLoss;
				int printcount;

				unsigned long ptr_key;
				monitor_cgi()
				{
					_dead = false;
					pts = 0;
					current_stream_index = 0;
					no_data_ch_num = 0;
					memset(&rtinfo, 0x00, sizeof(rtinfo));
					rtinfo.u32FrameLen = 1024 * 64;
					rtinfo.ps8Buffer = (char*)malloc(1024 * 64);
					stream_type = RTTYPE_BIGSTREAM;
					pstDevChnInfo = (DEVCHN_INFO2_S*)malloc(sizeof(DEVCHN_INFO2_S) * pintron_http_service::iFGetDevChnNum());
					memset(pstDevChnInfo, 0x0, sizeof(DEVCHN_INFO2_S) * pintron_http_service::iFGetDevChnNum());
					printcount = 0;
					std::cout << "monitor_cgi come" << std::endl;
				}

				~monitor_cgi() {
					//std::cout << "monitor_cgi quit" << std::endl;
					std::cout << " send over..........................." << std::endl;
					current_stream_index = 0;
					if (rtinfo.ps8Buffer) free(rtinfo.ps8Buffer);
					if (pstDevChnInfo)free(pstDevChnInfo);
				}
				static void stream_notifycb(void* pcbData)
				{
					//std::cout << " stream notify call back " << std::endl;
					if (NULL != pcbData)
					{
						auto it = ptr_manager::instance().find_ptr((unsigned long)pcbData);
						if(it)
						{
							boost::shared_ptr<monitor_cgi> ref = boost::static_pointer_cast<monitor_cgi>(it);
							ref->monitor_cgi::stream_notifycb_m();
						}
						else
						{
							std::cout << "cdp stream_notifycb ptr_key is NULL !!!" << std::endl;
						}
					}
					else
					{
						std::cout << "cdp stream_notifycb pcbData is NULL !!!" << std::endl;
					}
				}

				void stream_notifycb_m()
				{
					HL_STRAND_ENSURE(&monitor_cgi::stream_notifycb_m, shared_from_this());
					if (_dead) return; // cdp

					if (is_all_no_data())
						go(true, _conn, hl::http::server::message_type());
				}

				bool is_all_no_data()
				{
					return no_data_ch_num >= (int)rt_streams.size();
				}

				void close()
				{
					std::cout << "!!! cdp monitor close !!!!" << std::endl;

					if (!_dead)
					{
						_dead = true;
						_conn.reset();
						//close_all_stream
						//std::cout << " close all strema: " << rt_streams.size() << std::endl;
						for (int i = 0; i < (int)rt_streams.size(); i++) {
							ReleaseRtStreamReadId(rt_streams[i]);
						}
			
						ptr_manager::instance().delete_ptr(ptr_key);

						current_stream_index = 0;
					}
				}

				void hanler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					HL_STRAND_ENSURE(&monitor_cgi::hanler, shared_from_this(), result, conn, body);
					go(result, conn, body);
				}

#include <boost/asio/yield.hpp>


				void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					if (_dead || !result)
					{
						std::cout << "Line:" << __LINE__ << " function:" << __FUNCTION__ << std::endl;
						close();
						return;
					}
					// std::cout << "monitor : " << conn->req.query << std::endl;

					//if (0 != auth_verfication(conn)) return; //  cdp

					ret = parse_post_param(conn->req.query().c_str(), key, value);
					for (int i = 0; i < ret; i++) {
						if (strcmp(key[i], "Channel") == 0) {
							total_video_channel = str_to_long(value[i]);
						}

						if (strcmp(key[i], "Audio") == 0) {
							total_audio_channel = str_to_long(value[i]);
						}

						if (strcmp(key[i], "StreamType") == 0) {

							if (strcmp(value[i], "MAIN") == 0) {
								stream_type = RTTYPE_BIGSTREAM;
							}
							else if (strcmp(value[i], "SUB") == 0) {
								stream_type = RTTYPE_SMALLSTREAM;
							}
							else {
								stream_type = RTTYPE_BIGSTREAM;
							}
						}

						//	printf(" key[%d] = %s \n", i,  key[i]);
						//	printf(" value[%d] = %s \n", i, value[i]);
					}

					// FF FF FF FF   32 channel
		/*
					for (v_ch = 0; v_ch < 32; v_ch++) {
						if ((1 << v_ch) & total_video_channel) { // real video channel
							printf(" real video channel: %d \n", v_ch);
						}
					}

					for (a_ch = 0; a_ch < 32; a_ch++) {
						if ((1 << a_ch) & total_audio_channel) { // real video channel
							printf(" real audio channel: %d \n", a_ch);
						}
					}

		*/

					reenter(this)
					{
						std::cout << "monitor : " << conn->req.query().c_str() << std::endl;
						conn->set_data_callback(HL_STRAND_BIND(&monitor_cgi::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						yield conn->auth_result(true, true);

						conn->set_close_notify(HL_STRAND_BIND(&monitor_cgi::close, shared_from_this()));
						conn->rep->set_header("Content-type", "application/octet-stream");
						conn->rep->set_content_length(0, true);
						yield conn->write_reply(HL_STRAND_BIND(&monitor_cgi::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

						memset(&stream_header, 0x00, sizeof(net_stream_header_t));
						stream_header.cbSize = htonl(sizeof(stream_header));
						stream_header.dwSyncCode = MAKE_MAGIC_CODE('P', 'D', 'V', 'R');
						stream_header.dwAudioChannel = htonl(total_audio_channel);//CVT_BE(m_tLiveStatus.nAudio);
						stream_header.dwVideoChannel = htonl(total_video_channel);//1<<0;//CVT_BE(m_tLiveStatus.nChannel);
						struct timeval transition_time;
						gettimeofday(&transition_time, NULL);  //timeval系统64位时,需转成32位
						stream_header.tStartTime.tv_sec = htonl(transition_time.tv_sec);
						stream_header.tStartTime.tv_usec = htonl(transition_time.tv_usec);

						iFGetDevChnInfo(pstDevChnInfo, pintron_http_service::iFGetDevChnNum());
						unsigned int ChnNum;
						if (pintron_http_service::iFGetDevChnNum() > (sizeof(stream_header.psCameraName) / sizeof(stream_header.psCameraName[0])))
						{
							ChnNum = (sizeof(stream_header.psCameraName) / sizeof(stream_header.psCameraName[0]));
						}
						else 
						{
							ChnNum = pintron_http_service::iFGetDevChnNum();
						}
						for (unsigned int i = 0; i < ChnNum; i++) {
							//snprintf(stream_header.psCameraName[i], sizeof(stream_header.psCameraName[i]), "CAM %d", i+1);
							//printf("get chn name:%s\n", pstDevChnInfo[i].s8CurChnName);
							//strcpy(stream_header.psCameraName[i], pstDevChnInfo[i].s8CurChnName);
							snprintf(stream_header.psCameraName[i], 21, "%s", pstDevChnInfo[i].s8CurChnName);//maxlen ������21 �ֽ�
						}

						yield conn->write((char*)&stream_header, sizeof(stream_header), HL_STRAND_BIND(&monitor_cgi::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						ptr_key = ptr_manager::instance().get_key();
						ptr_manager::instance().add_ptr(ptr_key, shared_from_this());
						_conn = conn;


						for (v_ch = 0; v_ch < pintron_http_service::iFGetDevChnNum(); v_ch++) {
							if ((1 << v_ch) & total_video_channel) { //v_ch is the real video channel
								// std::cout << "video channel :  "<< v_ch << std::endl;
								RT_Stream_Param_t rt_stream_param = { 0 };
								rt_stream_param.s32ChnNO = v_ch;
								rt_stream_param.sttype = (RTSTREAM_TYPE_E)stream_type;
								rsnotifyParam rsnotify_param;
								rsnotify_param.pcb = stream_notifycb;
								rsnotify_param.pcbData = (void*)ptr_key;
								if (1 != GetRtStreamReaderId(rt_stream_param, rsnotify_param)) {
									//std::cout << "GetRtStreamReaderId( failure======= conintue;" << std::endl;
									continue;
								}
								rt_streams.push_back(rt_stream_param);
							}
						}

						if (rt_streams.size() == 0) {
							std::cout << "Line:" << __LINE__ << " function:" << __FUNCTION__ << std::endl;
							close();
							return;
						}

						while (1) {
							if (_dead) {
								break;
							}

							frame_len = GetRtStreamFrame(rt_streams[current_stream_index], rtinfo);
							//add by lvyc on 2017-10-27	
							if (frame_len == -2) {
								ReleaseRtStreamReadId(rt_streams[current_stream_index]);

								rsnotifyParam rsnotify_param;
								rsnotify_param.pcb = stream_notifycb;
								rsnotify_param.pcbData = (void*)ptr_key;
								if (1 != GetRtStreamReaderId(rt_streams[current_stream_index], rsnotify_param)) {
									//std::cout << "GetRtStreamReaderId( failure======= conintue;" << std::endl;
								}
								continue;
							}
							//end add 

							//std::cout <<"current_stream_index: "<< current_stream_index << " frame_len: " <<frame_len << std::endl;
							if (frame_len > 0 && frame_len != 1) {
								//yield write frame

								rsFrameHead = (RSFrameHead*)(rtinfo.ps8Buffer);
								if (rsFrameHead->FrameType != RSAFrame) {
									pts = rsFrameHead->Time / 1000 * 90;
								}
								else {
									pts = rsFrameHead->Time / 1000 * 8;
								}

								net_stream.cbSize = (rsFrameHead->FrameSize + sizeof(net_stream));

								//if (printcount++%300 == 0)
									//printf("chn:%d, frametype:%c,  encodetype:%d \n", rsFrameHead->Channel, rsFrameHead->FrameType, rsFrameHead->EncodeType);
								if (rsFrameHead->EncodeType == RSVideoEncodeH264 || rsFrameHead->EncodeType == RSVideoH264FFMPEG) {// h264
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', 'P');
								}
								else if ((rsFrameHead->EncodeType == RSVideoEncodeH265) || (rsFrameHead->EncodeType == RSVideoH265FFMPEG)) {
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', '5');
								}
								else {
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', 'P');
									//std::cout<<"[PT] Warning:encodetype=" << rsFrameHead->EncodeType << " set to Default H264------------------"<<std::endl;
									printf("[%s][%d] Warning: chn%d encodetype=%d, set to Ddfault type H264-------------------------\n", __func__, __LINE__, rsFrameHead->Channel, rsFrameHead->EncodeType);
								}
								net_stream.nId = count;
								net_stream.nFPS = rsFrameHead->VideoHead.FrameRate;
								net_stream.nPTS = pts;//pts;
								//gettimeofday(&net_stream.tTime, NULL);
								net_stream.tTime.tv_sec = (TIME_T)(rsFrameHead->Time / 1000000);
								net_stream.tTime.tv_usec = (TIME_T)(rsFrameHead->Time % 1000000);
								net_stream.nSize = rsFrameHead->FrameSize;

								net_stream.bAudio = 0;
								if (rtinfo.enFrameType == RTFRAME_TYPE_I) {
									net_stream.nType = 0;
									//std::cout << "I frame :" <<rt_streams[current_stream_index].s32ChnNO<<std::endl;
								}
								else if (rtinfo.enFrameType == RTFRAME_TYPE_P) {
									//std::cout << "P frame:" <<rt_streams[current_stream_index].s32ChnNO<<std::endl;
									net_stream.nType = 2;
								}
								else if (rtinfo.enFrameType == RTFRAME_TYPE_A) {
									net_stream.nType = 3;
									net_stream.bAudio = 1;
									net_stream.nSize -= 4;
									net_stream.cbSize -= 4;
									//printf("audio data[%d]: 0x%x\n",  rt_streams[current_stream_index].s32ChnNO, rsFrameHead->EncodeType);
									//std::cout << "net_stream.cbSize:"<<net_stream.cbSize<<" net_stream.nSize:"<<net_stream.nSize<<" sizeof(net_stream):"<<sizeof(net_stream)<<std::endl;
									net_stream.dwSyncCode = 0;

									if (rsFrameHead->EncodeType == 0x01)
									{
										//std::cout << "audio data:"<< rsFrameHead->EncodeType <<std::endl;
										net_stream.dwSyncCode = MAKE_MAGIC_CODE('M', 'P', '4', 'A');
									}
									else if (rsFrameHead->EncodeType == 0x04)
									{
										net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', 'I', 'M', 'A');
									}
									else if (rsFrameHead->EncodeType == 0x05)
									{
										net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', '7', '2', '3');
									}
									else if (rsFrameHead->EncodeType == 0x06)
									{
										net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', '7', '2', '1');
									}
									else if (rsFrameHead->EncodeType == 0x23)
									{
										net_stream.dwSyncCode = MAKE_MAGIC_CODE('A', 'P', 'C', 'M');
									}

									//printf("audio data[2]:%ld\n",  net_stream.dwSyncCode);
									//std::cout << "audio data" <<std::endl;
								}
								else {
									std::cout << "unkown frame!" << std::endl;
								}
								//net_stream.bAlarm = 0;
								//net_stream.bMotion = 1;
								//net_stream.bLoss = 0;
								//net_stream.bRec = 0;
								net_stream.bPB = 0;
								net_stream.bBackup = 0;
								net_stream.bPos1 = 0;
								net_stream.bPos2 = 0;
								net_stream.bPos3 = 0;
								net_stream.bPos4 = 0;
								net_stream.bEvent = 0;
								net_stream.bWatermarkEnabled = 0;
								net_stream.resereved_0 = 0;
								net_stream.nChannel = rt_streams[current_stream_index].s32ChnNO;
								/* Add interface function to determine the state and type of video recording */
								iFRequestDevStatus(DEVALLSTATUS2, &ReqDevStatusInfo);
								if (ReqDevStatusInfo.HddStatus[0] && ReqDevStatusInfo.RecordAllStatus[net_stream.nChannel])
								{
									net_stream.bRec = 1;
								}
								else {

									net_stream.bRec = 0;
								}

								if ((ReqDevStatusInfo.MotionStatus & (1 << net_stream.nChannel)) ||
									ReqDevStatusInfo.RecordAllStatus[net_stream.nChannel] == 3)
								{
									net_stream.bMotion = 1;
								}
								else {
									net_stream.bMotion = 0;
								}

								if ((ReqDevStatusInfo.IOStatus & (1 << net_stream.nChannel)) ||
									ReqDevStatusInfo.RecordAllStatus[net_stream.nChannel] == 4)
								{
									net_stream.bAlarm = 1;
								}
								else {
									net_stream.bAlarm = 0;
								}

								iFGetChannelVideoInfo(&VideoLoss);
								if (!(VideoLoss & (1 << net_stream.nChannel)))
									net_stream.bLoss = 1;
								else
									net_stream.bLoss = 0;

								net_stream.nDTS = pts;


								//std::cout << "sizeof(net_stream): " << sizeof(net_stream) << "rsFrameHead->FrameSize: " << rsFrameHead->FrameSize << std::endl;
							   //if (net_stream.nChannel == 0)
								   //std::cout << "ns chn:" << net_stream.nChannel << " framenum: " << rsFrameHead->FrameNo << " type:" << net_stream.nType << " sec:" << net_stream.tTime.tv_sec << " usec:" << net_stream.tTime.tv_usec << std::endl;
								yield conn->write((char *)&net_stream, sizeof(net_stream), HL_STRAND_BIND(&monitor_cgi::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
								if (rtinfo.enFrameType == RTFRAME_TYPE_A)
								{
									yield conn->write(rtinfo.ps8Buffer + sizeof(RSFrameHead) + 4, rsFrameHead->FrameSize - 4, HL_STRAND_BIND(&monitor_cgi::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
								}
								else
									yield conn->write(rtinfo.ps8Buffer + sizeof(RSFrameHead), rsFrameHead->FrameSize, HL_STRAND_BIND(&monitor_cgi::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
								count++;

								no_data_ch_num = 0;
							}
							else
							{
								++no_data_ch_num;
								if (is_all_no_data())
								{
									yield return;
									no_data_ch_num = 0;
								}
							}
							current_stream_index = (current_stream_index + 1) % rt_streams.size();
						}
					}
				} //end go
#include <boost/asio/unyield.hpp>

			};


			inline void msg_monitor_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				//if (0 != auth_verfication(conn)) return; //  cdp
				boost::make_shared<monitor_cgi>()->hanler(result, conn, body);
			}

			struct msg_log_cgi2 : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<msg_log_cgi2>
			{
				char* sendBuf;
				//char TmpBuf2[1024*64];
				char Tmpbuf[100];
				char key[32][32];
				char value[64][64];
				char SearchLogType[64];
				char* SearchLogSubType;
				char* SearchOperation;
				int ret, SendNum;
				int SearchLogRet;
				LogSearchInput2_t searchInput;
				LogSearchOutput2_t  searchOut;

				long long StartAllTime;
				int Startyear;
				int Startmonth;
				int Startday;
				int Starthour;
				int Startmin;
				int Startsec;

				long long EndAllTime;
				int Endyear;
				int Endmonth;
				int Endday;
				int Endhour;
				int Endmin;
				int Endsec;

				int InputChannel;
				int LogRecordChannal;
				int TmpChannel;
				int i, j, TmpMonth, TmpDay;
				char SearchTimes;
				int OperationTmp1, OperationTmp2;
				msg_log_cgi2()
				{

					sendBuf = (char*)malloc(150 * 1024);
					if (sendBuf == NULL)
					{
						return;
					}
					SearchOperation = (char*)malloc(64);
					SearchLogSubType = (char*)malloc(64);
					SendNum = 0;
					InputChannel = -1;
					OperationTmp1 = -1;
					OperationTmp2 = -1;
					memset(&searchInput, 0, sizeof(LogSearchInput2_t));
					memset(sendBuf, 0, 150 * 1024);
					memset(Tmpbuf, 0, sizeof(Tmpbuf));
					memset(SearchOperation, 0, 64);
					memset(SearchLogSubType, 0, 64);
				}
				~msg_log_cgi2()
				{
					printf("&&&&&&&&&&&&&release log output&&&&&&&&&&&&&&\n");
					//iFSearchLogRelease(&searchOut);
					if (sendBuf) free(sendBuf);
				}

				//function
				void handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					HL_STRAND_ENSURE(&msg_log_cgi2::handler, shared_from_this(), result, conn, body);
					go(result, conn, body);
				}
#include <boost/asio/yield.hpp>

				void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					if (!result) 
						return;

					reenter(this)
					{
						//std::cout << "log[4] : " << conn->req.query << std::endl;
						if (conn->req.query().c_str()[0] != '?') {
							hl::http::build_error_code::bad_request_400(conn->rep, "Search Log Uri Format error");
							conn->write_reply(NULL, true);
							//conn->rep.set_content((int)strlen(Tmpbuf), "Search Log Uri Format error");
							//conn->write_reply();
							//printf("\033[47;31m<%s>:[%d]\n\033[5m",__FUNCTION__,__LINE__);
							return;
						}

						ret = parse_post_param2(conn->req.query().c_str(), key, value);
						for (i = 0; i < ret; i++) {
							if (strcmp(key[i], "Begin") == 0) {
								str_to_time_sec(value[i], Startyear, Startmonth, Startday, Starthour, Startmin, Startsec);
								StartAllTime = str_to_int(value[i]);
							}
							else if (strcmp(key[i], "End") == 0) {
								str_to_time_sec(value[i], Endyear, Endmonth, Endday, Endhour, Endmin, Endsec);
								EndAllTime = str_to_int(value[i]);
							}
							else if (strcmp(key[i], "Channel") == 0) {

								InputChannel = str_to_int(value[i]);

							}
							else if (strcmp(key[i], "Type") == 0) {
								strcpy(SearchLogType, value[i]);

							}
							else if (strcmp(key[i], "Message") == 0) {
								strcpy(SearchOperation, value[i]);

							}
							else if (strcmp(key[i], "Subtype") == 0) {
								strcpy(SearchLogSubType, value[i]);

							}
						}
						//std::cout << "log[5] : " << conn->req.query<<";"<<SearchOperation<<":"<<strlen(SearchOperation) << std::endl;	
						if (StartAllTime == true || EndAllTime == true)
						{
							hl::http::build_error_code::bad_request_400(conn->rep, "No start time or end time");
							conn->write_reply(NULL, true);
							//conn->rep.set_content((int)strlen(Tmpbuf), "No start time or end time");
							//conn->write_reply();
							//printf("\033[47;31m<%s>:[%d]\n\033[5m",__FUNCTION__,__LINE__);
							return;
						}
						if (InputChannel > 32)
						{
							hl::http::build_error_code::bad_request_400(conn->rep, "Channel Format error");
							conn->write_reply(NULL, true);
							// conn->rep.set_content((int)strlen(Tmpbuf), "Channel Format error");
							//conn->write_reply();
							return;
						}

						if (InputChannel <= 0)
						{
							InputChannel = 0;
						}

						conn->set_data_callback(HL_STRAND_BIND(&msg_log_cgi2::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						yield conn->auth_result(true, true);

						conn->rep->set_header("Content-type", "text/plain");
						conn->rep->set_content_length(0, true);
						//conn->rep->chunked = false;
						yield conn->write_reply(HL_STRAND_BIND(&msg_log_cgi2::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

						if ((Endyear - Startyear) != 0)
						{
							printf("\033[0;30m [%s][%d] diff year return11111 !!! \033[0;37m \n", __func__, __LINE__);
							return;
						}
						searchInput.Start.time.year = Startyear;
						searchInput.End.time.year = Endyear;
						if ((Endmonth - Startmonth) > 0 || ((Endday - Startday) > 0))
						{
							if ((Endmonth - Startmonth) > 0)  // Across the month
							{
								SearchTimes = (Endmonth - Startmonth) * 31 + (Endday - Startday);
							}
							else if ((Endmonth - Startmonth) == 0)   // the same month 
							{
								SearchTimes = (Endday - Startday);
								//printf("-------------SearchTimes:%d----------\n", SearchTimes);
								if (SearchTimes < 0)
								{
									return;
								}
							}
							else                                    // Incorrect input
							{
								return;
							}
						}
						else
						{
							SearchTimes = 0;
						}
						TmpMonth = Endmonth;
						TmpDay = Endday;
#if 1
						if (strcmp(SearchOperation, "%E5%8A%A8%E6%80%81") == 0 ||
							strcasecmp(SearchOperation, "Motion") == 0)
						{
							//printf("--------motion--------------\n");
							searchInput.MainType = LOG_ALARM2;
							OperationTmp1 = MOTION_BEGIN2;
							OperationTmp2 = MOTION_END2;
						}
						else if (strcmp(SearchOperation, "%E6%8A%A5%E8%AD%A6") == 0)
						{
							//printf("--------alarm--------------\n");
							searchInput.MainType = LOG_ALARM2;
							OperationTmp1 = IOALARM_BEGIN2;
							OperationTmp2 = IOALARM_END2;
						}
						else if (strcasecmp(SearchOperation, "Video+Loss") == 0 ||
							strcmp(SearchOperation, "%E8%A7%86%E9%A2%91%E4%B8%A2%E5%A4%B1") == 0)
						{
							//printf("--------Video+Loss--------------\n");
							searchInput.MainType = LOG_ALARM2;
							OperationTmp1 = VIDEO_LOSS_BEGIN2;
						}
						else if (strcasecmp(SearchOperation, "HDD+Disk+Fail") == 0)
						{
							return;
						}
						else if (strcasecmp(SearchOperation, "Power+Recovery") == 0)
						{
							searchInput.MainType = LOG_SYSTEM2;
							OperationTmp1 = SYSTEM_REBOOT2;
						}
						else if (strcasecmp(SearchOperation, "Disk+Full") == 0)
						{
							return;
						}
						else if (strcasecmp(SearchOperation, "Record+system+Fail") == 0)
						{
							return;
						}
						else if (strcasecmp(SearchOperation, "Record+Stop") == 0 ||
							strcmp(SearchOperation, "%E8%AE%B0%E5%BD%95%E5%81%9C%E6%AD%A2") == 0)
						{
							//printf("--------Record+Stop--------------\n");
							searchInput.MainType = LOG_RECORD2;
							OperationTmp1 = MANUAL_RECORD_STOP2;
						}
						else if (strcasecmp(SearchOperation, "Record+Start") == 0 ||
							strcmp(SearchOperation, "%E8%AE%B0%E5%BD%95%E5%BC%80%E5%A7%8B") == 0)
						{
							//printf("--------Record+Start--------------\n");
							searchInput.MainType = LOG_RECORD2;
							OperationTmp1 = MANUAL_RECORD_START2;
						}
						else if (strcasecmp(SearchOperation, "Login") == 0 ||
							strcmp(SearchOperation, "%E7%99%BB%E9%99%86") == 0)
						{
							//printf("--------Login--------------\n");
							searchInput.MainType = LOG_USER2;
							OperationTmp1 = USER_LOGIN_SUCCESS2;
						}
						else if (strcasecmp(SearchOperation, "Event") == 0 ||
							strcmp(SearchOperation, "%E4%BA%8B%E4%BB%B6") == 0)
						{
							return;
						}
						else if (strcasecmp(SearchOperation, "Connect") == 0 ||
							strcmp(SearchOperation, "%E8%BF%9E%E6%8E%A5") == 0)
						{
							//printf("--------Connect--------------\n");
							searchInput.MainType = LOG_CONFIG2;
							OperationTmp1 = CHN_IPC_ADD2;
						}
						else if (strcasecmp(SearchOperation, "Disconnect") == 0 ||
							strcmp(SearchOperation, "%E6%96%AD%E5%BC%80%E8%BF%9E%E6%8E%A5") == 0)
						{
							//printf("--------Disconnect--------------\n");
							searchInput.MainType = LOG_CONFIG2;
							OperationTmp1 = CHN_IPC_DEL2;
						}
						else if (strcasecmp(SearchOperation, "System") == 0)
						{
							//printf("--------System--------------\n");
							searchInput.MainType = LOG_SYSTEM2;
						}
						else if (strcasecmp(SearchOperation, "Config") == 0)
						{
							//printf("--------Config--------------\n");
							searchInput.MainType = LOG_CONFIG2;
						}
						else if (strcasecmp(SearchOperation, "Alarm") == 0)
						{
							//printf("--------Alarm--------------\n");
							searchInput.MainType = LOG_ALARM2;
						}
						else if (strcasecmp(SearchOperation, "Account") == 0)
						{
							//printf("--------Account--------------\n");
							searchInput.MainType = LOG_USER2;
						}
						else if (strcasecmp(SearchOperation, "Record") == 0)
						{
							//printf("--------Record--------------\n");
							searchInput.MainType = LOG_RECORD2;
						}
						else if (strcasecmp(SearchOperation, "Storage") == 0)
						{
							//printf("--------Storage--------------\n");
							searchInput.MainType = LOG_STORAGE2;
						}
						else if (strlen(SearchOperation) == 0 || strcasecmp(SearchOperation, "All") == 0)   //without search condition,gei all result
						{

							//printf("--------LOG_ALL2:%s--------------\n",SearchOperation);
							searchInput.MainType = LOG_ALL2;
						}
						else
						{
							//printf("--------nothing--------------\n");
							return;
						}

						if (SearchOperation)
							free(SearchOperation);
#endif
#if 1
						/* add by chendanping */
						if (strcasecmp(SearchLogSubType, "MOTION") == 0)
						{
							/* Start /end are both ok, the result is two values, used the same enumeration just to keep it consistent with IE */
							searchInput.SubType = ALARM_MOTION2_START;
						}
						else if (strcasecmp(SearchLogSubType, "IO") == 0)
						{
							searchInput.SubType = ALARM_IO2_START;
						}
						else if (strcasecmp(SearchLogSubType, "VIDEOLOSS") == 0)
						{
							searchInput.SubType = ALARM_VIDEO2_LOSS;
						}
						else if (strcasecmp(SearchLogSubType, "OD") == 0)
						{
							searchInput.SubType = ALARM_OD2_START;
						}
						else if (strcasecmp(SearchLogSubType, "PID") == 0)
						{
							searchInput.SubType = ALARM_PID2_START;
						}
						else if (strcasecmp(SearchLogSubType, "LCD") == 0)
						{
							searchInput.SubType = ALARM_LCD2_START;
						}
						else if (strcasecmp(SearchLogSubType, "SOD") == 0)
						{
							searchInput.SubType = ALARM_SOD2_START;
						}
						else if (strcasecmp(SearchLogSubType, "PD") == 0)
						{
							searchInput.SubType = ALARM_PD2_START;
						}
						else if (strcasecmp(SearchLogSubType, "FD") == 0)
						{
							searchInput.SubType = ALARM_FD2_START;
						}
						else if (strcasecmp(SearchLogSubType, "CC") == 0)
						{
							searchInput.SubType = ALARM_CC2_START;
						}
						else if (strcasecmp(SearchLogSubType, "PIR") == 0)
						{
							searchInput.SubType = ALARM_PIR2_START;
						}
						else if (strcasecmp(SearchLogSubType, "SHELLBROKEN") == 0)
						{
							searchInput.SubType = ALARM_SHELL2_BROKEN;
						}
						else if (strcasecmp(SearchLogSubType, "SD") == 0)
						{
							searchInput.SubType = ALARM_SD2_START;
						}
						else
						{
							searchInput.SubType = ALARM_ALL2;
						}
						if (SearchLogSubType)
							free(SearchLogSubType);
						/* end add */
#endif

						for (j = 0; j <= SearchTimes; j++)
						{
							//memset(TmpBuf2, 0, sizeof(64*1024));
							memset(&searchOut, 0, sizeof(LogSearchOutput2_t));
							memset(sendBuf, 0, 150 * 1024);
							if (j == 0)     // First search
							{
								if (SearchTimes == 0)    // Same-day search
								{
									searchInput.Start.time.month = Startmonth;
									searchInput.Start.time.day = Startday;
									searchInput.Start.time.hour = Starthour;
									searchInput.Start.time.minute = Startmin;
									searchInput.Start.time.second = Startsec;

									searchInput.End.time.month = Endmonth;
									searchInput.End.time.day = Endday;
									searchInput.End.time.hour = Endhour;
									searchInput.End.time.minute = Endmin;
									searchInput.End.time.second = Endsec;
								}
								else                             // first day search (upside down)
								{
									searchInput.Start.time.month = Endmonth;
									searchInput.Start.time.day = Endday;
									searchInput.Start.time.hour = 0;
									searchInput.Start.time.minute = 0;
									searchInput.Start.time.second = 0;

									searchInput.End.time.month = Endmonth;
									searchInput.End.time.day = Endday;
									searchInput.End.time.hour = Endhour;
									searchInput.End.time.minute = Endmin;
									searchInput.End.time.second = Endsec;
								}
							}
							else if (j == SearchTimes)   // last time
							{
								searchInput.Start.time.month = Startmonth;
								searchInput.Start.time.day = Startday;
								searchInput.Start.time.hour = Starthour;
								searchInput.Start.time.minute = Startmin;
								searchInput.Start.time.second = Startsec;

								searchInput.End.time.month = Startmonth;
								searchInput.End.time.day = Startday;
								searchInput.End.time.hour = 23;
								searchInput.End.time.minute = 59;
								searchInput.End.time.second = 59;
							}
							else
							{
								--TmpDay;
								if (TmpDay == 0)
								{
									TmpDay = 31;
									--TmpMonth;
									if (TmpMonth < Startmonth)
									{
										break;
									}
								}
								searchInput.Start.time.month = TmpMonth;
								searchInput.Start.time.day = TmpDay;
								searchInput.Start.time.hour = 0;
								searchInput.Start.time.minute = 0;
								searchInput.Start.time.second = 0;

								searchInput.End.time.month = TmpMonth;
								searchInput.End.time.day = TmpDay;
								searchInput.End.time.hour = 23;
								searchInput.End.time.minute = 59;
								searchInput.End.time.second = 59;
							}
#if 0			
							if (strcmp(SearchLogType, "All") == 0)
							{
								searchInput.MainType = LOG_ALL2;
							}
							else if (strcmp(SearchLogType, "System") == 0)
							{
								searchInput.MainType = LOG_SYSTEM2;
							}
							else if (strcmp(SearchLogType, "Config") == 0)
							{
								searchInput.MainType = LOG_CONFIG2;
							}
							else if (strcmp(SearchLogType, "Alarm") == 0)
							{
								searchInput.MainType = LOG_ALARM2;
							}
							else if (strcmp(SearchLogType, "Account") == 0)
							{
								searchInput.MainType = LOG_USER2;
							}
							else if (strcmp(SearchLogType, "Record") == 0)
							{
								searchInput.MainType = LOG_RECORD2;
							}
							else if (strcmp(SearchLogType, "Storage") == 0)
							{
								searchInput.MainType = LOG_STORAGE2;
							}
							else
							{
								searchInput.MainType = LOG_ALL2;
							}
#endif


							SearchLogRet = iFRemoteSearchLog(&searchInput, &searchOut);
							if (SearchLogRet <= 0 || searchOut.TotalNum <= 0)
							{
								continue;
							}
							else
							{
								printf("%04d/%02d/%02d|%02d:%02d:%02d\r\n", searchOut.pLog[i].time.time.year,
									searchOut.pLog[i].time.time.month,
									searchOut.pLog[i].time.time.day,
									searchOut.pLog[i].time.time.hour,
									searchOut.pLog[i].time.time.minute,
									searchOut.pLog[i].time.time.second);
								//printf("searchOut.TotalNum:%d\n", searchOut.TotalNum);
								for (i = searchOut.TotalNum - 1; i >= 0; i--)
								{
									//printf("----------------log search test:MainType:%d,Operation:%d----------------\n",
																	//searchOut.pLog[i].MainType, searchOut.pLog[i].Operation);
									TmpChannel = 0;
									bzero(Tmpbuf, sizeof(Tmpbuf));
									switch (searchOut.pLog[i].MainType)
									{
									case LOG_SYSTEM2:
									{
										//printf("%s",searchOut.pLog[i].LogInfo.SystemLog.UserName);
										switch (searchOut.pLog[i].Operation)
										{
										case SYSTEM_SETUP2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SYSTEM START");
											break;
										}
										case SYSTEM_SHUTDOWN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SYSTEM SHUTDOWN");
											break;
										}
										case SYSTEM_REBOOT2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SYSTEM REBOOT");
											break;
										}
										case SYSTEM_UPGRADE2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SYSTEM UPGRADE");
											break;
										}
										case SYSTEM_DEFAULT2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SYSTEM DEFAULT");
											break;
										}
										case SYSTEM_MAINTANI2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SYSTEM MAINTANI");
											break;
										}
										case SYSTEM_TIMEMODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SYSTEM TIMEMODIFY");
											break;
										}
										default:
											break;
										}

										break;
									}
									case LOG_CONFIG2:
									{
										TmpChannel = searchOut.pLog[i].LogInfo.ConfigLog.ChnID + 1;
										switch (searchOut.pLog[i].Operation)
										{
										case LIVE_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"LIVE MODIFY");
											break;
										}
										case VIDEO_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"VIDEO MODIFY");
											break;
										}
										case PRIVACY_ZONE_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PRIVACY ZONE MODIFY");
											break;
										}
										case REC_PARAM_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"REC PARAM MODIFY");
											break;
										}
										case REC_SCHEDULE_MODIDY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"REC SCHEDULE MODIDY");
											break;
										}
										case MAINSTREAM_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"MAINSTREAM MODIFY");
											break;
										}
										case NET_SETTING_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"NET SETTING MODIFY");
											break;
										}
										case SUBSTREAM_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SUBSTREAM MODIFY2");
											break;
										}
										case EMAIL_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SUBSTREAM MODIFY");
											break;
										}
										case DDNS_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"DDNS MODIFY");
											break;
										}
										case PLARFORM_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PLARFORM MODIFY");
											break;
										}
										case COLOR_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"COLOR MODIFY");
											break;
										}
										case MOTION_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"MOTION MODIFY");
											break;
										}
										case IOALARM_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"IOALARM MODIFY");
											break;
										}
										case STORAGE_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"STORAGE MODIFY");
											break;
										}
										case PTZ_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PTZ MODIFY");
											break;
										}
										case SYSTEM_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SYSTEM MODIFY");
											break;
										}
										case USERPARA_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"USERPARA MODIFY");
											break;
										}
										case INFO_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"INFO MODIFY");
											break;
										}
										case MAINTAIN_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"MAINTAIN MODIFY");
											break;
										}
										case ABNORMAL_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"ABNORMAL MODIFY");
											break;
										}
										case DST_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"DST MODIFY");
											break;
										}
										case NTP_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"NTP MODIFY");
											break;
										}
										case CHN_IPC_ADD2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s |%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"IPC ADD",
												TmpChannel);
											break;
										}
										case CHN_IPC_DEL2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s |%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"IPC DELETE",
												TmpChannel);
											break;
										}
										case CHN_IPC_MODIFY2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"IPC MODIFY",
												TmpChannel);
											break;
										}
										default:
											break;
										}
										break;
									}

									case LOG_ALARM2:
									{
										TmpChannel = searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1;
										switch (searchOut.pLog[i].Operation)
										{

										case MOTION_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"MOTION START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											//printf("\033[47;31m-----Tmpbuf:%s---i:[%d]--<%s>:[%d]\n\033[5m",Tmpbuf,i,__FUNCTION__,__LINE__);
											break;
										}
										case MOTION_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"MOTION END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);

											//printf("\033[47;31m-----Tmpbuf:%s---i:[%d]--<%s>:[%d]\n\033[5m",Tmpbuf,i,__FUNCTION__,__LINE__);
											break;
										}
										case IOALARM_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"IOALARM START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case IOALARM_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"IOALARM END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case VIDEO_LOSS_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"VIDEO LOSS",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case PID_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PID START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case PID_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PID END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case LCD_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"LCD START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case LCD_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"LCD END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case SOD_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SOD START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case SOD_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SOD END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case PD_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PD START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case PD_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PD END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case FD_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"FD START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case FD_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"FD END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case CC_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"CC START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case CC_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"CC END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case PIR_BEGIN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PIR START",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case PIR_END2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"PIR END",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}
										case SHELL_BROKEN2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"SHELL BROKEN",
												searchOut.pLog[i].LogInfo.AlarmLog.ChnID + 1);
											break;
										}

										default:
											break;
										}

										break;
									}

									case LOG_USER2:
									{
										switch (searchOut.pLog[i].Operation)
										{
										case USER_LOGIN_SUCCESS2:
										{
											//printf("-------USER_LOGIN_SUCCESS2[%d]:%d,%d------\n", i,TmpChannel,InputChannel);
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s (%s)|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"USER LOGIN",
												searchOut.pLog[i].LogInfo.UserLog.UserName);
											break;
										}
										case USER_QUIT2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s (%s)|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"USER OUT",
												searchOut.pLog[i].LogInfo.UserLog.UserName);
											break;
										}
										default:
											break;
										}
										break;
									}

									case LOG_RECORD2:
									{
										//printf("RecordLog:%d\n",searchOut.pLog[i].LogInfo.RecordLog.ChnID);
										LogRecordChannal = channel_bit_to_num(searchOut.pLog[i].LogInfo.RecordLog.ChnID, pintron_http_service::iFGetDevChnNum());
										TmpChannel = LogRecordChannal;
										if (LogRecordChannal < 0)
											LogRecordChannal = 0;
										switch (searchOut.pLog[i].Operation)
										{

										case MANUAL_RECORD_START2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"MANUAL RECORD START",
												LogRecordChannal);
											break;
										}
										case MANUAL_RECORD_STOP2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s |%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"MANUAL RECORD STOP",
												LogRecordChannal);
											break;
										}
										case RECORD_SEARCH2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s |0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"RECORD SEARCH");
											break;
										}
										case RECORD_PLAYBACK2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"RECORD PLAYBACK",
												LogRecordChannal);
											break;
										}
										case RECORD_BACKUP2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s |%d|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"RECORD BACKUP",
												LogRecordChannal);
											break;
										}
										default:
											break;
										}
										break;
									}
									case LOG_STORAGE2:
									{
										switch (searchOut.pLog[i].Operation)
										{
										case STORAGE_FORMAT2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s (%s)|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"STORAGE FORMAT",
												searchOut.pLog[i].LogInfo.StorageLog.UserName);
											break;
										}
										case STORAGE_NOSPACE2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"STORAGE NOSPACE");
											break;
										}
										case STORAGE_ERR2:
										{
											snprintf(Tmpbuf, sizeof(Tmpbuf), "%04d/%02d/%02d|%02d:%02d:%02d|%s (%s)|0|\r\n",
												searchOut.pLog[i].time.time.year,
												searchOut.pLog[i].time.time.month,
												searchOut.pLog[i].time.time.day,
												searchOut.pLog[i].time.time.hour,
												searchOut.pLog[i].time.time.minute,
												searchOut.pLog[i].time.time.second,
												"STORAGE ERR",
												searchOut.pLog[i].LogInfo.StorageLog.UserName);
											break;
										}
										default:
											break;
										}
										break;
									}


									default:
										break;

									}

									//printf("---------TmpChannel:%d, InputChannel[%d],i=%d---\n",TmpChannel, InputChannel,i);
									if (InputChannel > 0)
									{
										if ((InputChannel == TmpChannel) && TmpChannel <= pintron_http_service::iFGetDevChnNum())//-------------old <33
										{
											//printf("---------InputChannel[%d],TmpChannel[%d],i=%d---\n",InputChannel,TmpChannel,i);
											if (OperationTmp1 >= 0 || OperationTmp2 >= 0)
											{
												if (searchOut.pLog[i].Operation == OperationTmp1 || searchOut.pLog[i].Operation == OperationTmp2)
												{
													if (strlen(Tmpbuf) < 15)
														continue;
													strcat(sendBuf, Tmpbuf);
													//strcat(TmpBuf2, Tmpbuf);
													SendNum++;
													if (SendNum > 1000 && i < (searchOut.TotalNum - 1))
													{
														SendNum = 0;
														yield conn->write(sendBuf, strlen(sendBuf),HL_STRAND_BIND(&msg_log_cgi2::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
														memset(sendBuf, 0, strlen(sendBuf));
														continue;
													}
												}
											}
											else
											{
												//printf("----------------test[%d]:%s--------\n", i,Tmpbuf);
												if (strlen(Tmpbuf) < 15)
													continue;
												strcat(sendBuf, Tmpbuf);
												//strcat(TmpBuf2, Tmpbuf);
												SendNum++;
												if (SendNum > 1000 && i < (searchOut.TotalNum - 1))
												{
													SendNum = 0;
													yield conn->write(sendBuf, strlen(sendBuf), HL_STRAND_BIND(&msg_log_cgi2::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
													memset(sendBuf, 0, strlen(sendBuf));
													continue;
												}
											}

										}
										else
										{
											continue;
										}
									}
									else
									{
										if (TmpChannel <= pintron_http_service::iFGetDevChnNum())//-------------old <33
										{
											if (OperationTmp1 >= 0 || OperationTmp2 >= 0)
											{
												if (searchOut.pLog[i].Operation == OperationTmp1 || searchOut.pLog[i].Operation == OperationTmp2)
												{
													if (strlen(Tmpbuf) < 15)
														continue;

													strcat(sendBuf, Tmpbuf);
													SendNum++;
													//printf("------------log search test[8.1]:strlen:%d,sendnum:%d-------\n", strlen(sendBuf), SendNum);
													if (SendNum > 1000 && i < (searchOut.TotalNum - 1))
													{

														SendNum = 0;
														yield conn->write(sendBuf, strlen(sendBuf),HL_STRAND_BIND(&msg_log_cgi2::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
														//memset(TmpBuf2, 0, sizeof(TmpBuf2));
														continue;
													}
												}
											}
											else
											{
												if (strlen(Tmpbuf) < 15)
													continue;

												strcat(sendBuf, Tmpbuf);
												SendNum++;
												//printf("------------log search test[8.1]:strlen:%d,sendnum:%d-------\n", strlen(sendBuf), SendNum);
												if (SendNum > 1000 && i < (searchOut.TotalNum - 1))
												{

													SendNum = 0;
													yield conn->write(sendBuf, strlen(sendBuf),HL_STRAND_BIND(&msg_log_cgi2::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
													//memset(TmpBuf2, 0, sizeof(TmpBuf2));
													continue;
												}
											}

										}

									}

								}
							}
							yield conn->write(sendBuf, strlen(sendBuf), HL_STRAND_BIND(&msg_log_cgi2::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							SendNum = 0;
							printf("-----------------log send-----------------\n");
						}
						iFSearchLogRelease(&searchOut);
						printf("-----------------iFSearchLogRelease[2]-----------------\n");
						yield return;

					}
				}
#include <boost/asio/unyield.hpp>
			};
			inline void msg_log_cgi_handler2(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!UserAuthor_pt(result, conn, body))
					return;
				boost::make_shared<msg_log_cgi2>()->handler(result, conn, body);
			}

			inline void ptz_cgi_handle(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				rsPtzCrlInfo2_t PtzPara;
				int Channel = -1, Speed = -1;
				int PresetID = -1, ret = -1, InputCmd = -1;
				char PtzCmd[32] = { 0 };
				char key[32][32]; // = { 0 };
				memset(key, 0, sizeof(key));
				char value[32][32];// = { 0 };
				memset(value, 0, sizeof(value));
				char result1[32] = { 0 };
				char CmdBuf[32] = { 0 };
				int PtzRet = -1;

				if (conn->req.query().c_str()[0] != '?') {
					snprintf(result1, sizeof(result1), "%s", "PTZ Cmd Uri Format error");
					conn->rep->set_content(result1, strlen(result1));
					conn->write_reply();
					return;
				}
				ret = parse_post_param(conn->req.query().c_str(), key, value);
				for (int i = 0; i < ret; i++) {
					if (key[i] == NULL)
						continue;
					if (strcmp(key[i], "Channel") == 0) {
						Channel = str_to_int(value[i]);
						Channel = Channel - 1;
					}
					else if (strcmp(key[i], "Cmd") == 0) {
						strcpy(PtzCmd, value[i]);
					}
					else if (strcmp(key[i], "Speed") == 0) {
						Speed = str_to_int(value[i]);
					}
					else if (strcmp(key[i], "PresetID") == 0) {
						PresetID = str_to_int(value[i]);
					}
					else {}
				}
				/*parameter assignment*/
				PtzPara.chNo = Channel;
				PtzPara.curiseTime = 0;
				static int CurIndex;

				if (strcmp(PtzCmd, "Up") == 0) {

					InputCmd = PTZ_CMD2_UP;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;        //control begin(0) and end(1)
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "UpStop") == 0) {

					InputCmd = PTZ_CMD2_UP;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				else if (strcmp(PtzCmd, "Down") == 0) {

					InputCmd = PTZ_CMD2_DOWN;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "DownStop") == 0) {

					InputCmd = PTZ_CMD2_DOWN;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}

				else if (strcmp(PtzCmd, "Left") == 0) {

					InputCmd = PTZ_CMD2_LEFT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "LeftStop") == 0) {

					InputCmd = PTZ_CMD2_LEFT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				else if (strcmp(PtzCmd, "Right") == 0) {

					InputCmd = PTZ_CMD2_RIGHT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "RightStop") == 0) {

					InputCmd = PTZ_CMD2_RIGHT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				else if (strcmp(PtzCmd, "LeftUp") == 0) {

					InputCmd = PTZ_CMD2_UPLEFT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "LeftUpStop") == 0) {

					InputCmd = PTZ_CMD2_UPLEFT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				else if (strcmp(PtzCmd, "RightUp") == 0) {

					InputCmd = PTZ_CMD2_UPRIGHT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "RightUpStop") == 0) {

					InputCmd = PTZ_CMD2_UPRIGHT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				else if (strcmp(PtzCmd, "LeftDown") == 0) {

					InputCmd = PTZ_CMD2_DOWNLEFT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "LeftDownStop") == 0) {

					InputCmd = PTZ_CMD2_DOWNLEFT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				else if (strcmp(PtzCmd, "RightDown") == 0) {

					InputCmd = PTZ_CMD2_DOWNRIGHT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "RightDownStop") == 0) {

					InputCmd = PTZ_CMD2_DOWNRIGHT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);
				}
				/*set , clear, goto preset point*/
				else if (strcmp(PtzCmd, "SavePreset") == 0) {

					InputCmd = PTZ_CMD2_SETPRESET;
					CurIndex++;
					PtzPara.SpeedOrIndex = PresetID;
					if (PresetID > 255)
						PresetID = 255;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "ClearPreset") == 0) {

					InputCmd = PTZ_CMD2_CLEARPRESET;
					PtzPara.SpeedOrIndex = PresetID;
					if (PresetID < 0)
						PresetID = 0;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "GotoPreset") == 0) {

					InputCmd = PTZ_CMD2_CALLPRESET;
					PtzPara.SpeedOrIndex = PresetID;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				/* curise*/
				else if (strcmp(PtzCmd, "TourPresetOn") == 0) {

					InputCmd = PTZ_CMD2_CRUISE;
					PtzPara.SpeedOrIndex = 1;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 1;      //curise
					PtzPara.lineSpeed = 1;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "TourPresetOff") == 0) {

					InputCmd = PTZ_CMD2_CRUISE;
					PtzPara.SpeedOrIndex = 1;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 1;
					PtzPara.lineSpeed = 1;
					strcpy(CmdBuf, PtzCmd);
				}

				/*Zoom*/
				else if (strcmp(PtzCmd, "ZoonIn") == 0) {

					InputCmd = PTZ_CMD2_ZOOMIN;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "ZoonInStop") == 0) {

					InputCmd = PTZ_CMD2_ZOOMIN;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "ZoomOut") == 0) {

					InputCmd = PTZ_CMD2_ZOOMOUT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "ZoomOutStop") == 0) {

					InputCmd = PTZ_CMD2_ZOOMOUT;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				/* Focus */
				else if (strcmp(PtzCmd, "FocusNear") == 0) {

					InputCmd = PTZ_CMD2_FOCUSNEAR;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "FocusNearStop") == 0) {

					InputCmd = PTZ_CMD2_FOCUSNEAR;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "FocusFar") == 0) {

					InputCmd = PTZ_CMD2_FOCUSFAR;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "FocusFarStop") == 0) {

					InputCmd = PTZ_CMD2_FOCUSFAR;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "AutoFocusOn") == 0) {

					InputCmd = PTZ_AUTO2_FOCUS;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "AutoFocusOff") == 0) {

					InputCmd = PTZ_AUTO2_FOCUS;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);
				}
				/*     Iris       AutoIrisOn (none)AutoIrisOff(none)	 */
				else if (strcmp(PtzCmd, "IrisOpen") == 0) {

					InputCmd = PTZ_CMD2_IRISOPEN;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "IrisOpenStop") == 0) {

					InputCmd = PTZ_CMD2_IRISOPEN;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "IrisClose") == 0) {

					InputCmd = PTZ_CMD2_IRISCLOSE;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_START;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);

				}
				else if (strcmp(PtzCmd, "IrisCloseStop") == 0) {

					InputCmd = PTZ_CMD2_IRISCLOSE;
					PtzPara.SpeedOrIndex = Speed;
					PtzPara.flag = PTZ_CTRL2_STOP;
					PtzPara.curiseMode = 0;
					PtzPara.lineSpeed = 0;
					strcpy(CmdBuf, PtzCmd);
				}

				/*control execution function*/
				PtzRet = iFPtzCtrl(InputCmd, &PtzPara);
				if (PtzRet >= 0)
				{
					snprintf(result1, sizeof(result1), "%s cmd process\r\n", CmdBuf);
				}
				else
				{
					snprintf(result1, sizeof(result1), "%s cmd error\r\n", CmdBuf);
				}

				conn->rep->set_content(result1, strlen(result1));
				conn->write_reply();

			}

			inline void msg_ptz_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!UserAuthor_pt(result, conn, body))
					return;
				ptz_cgi_handle(result, conn, body);
			}

			inline int get_current_year(void)
			{
				time_t timep;
				struct tm* p;
				time(&timep);
				p = localtime(&timep);
				return 1900 + p->tm_year;

			}


			inline int get_current_month(void)
			{
				time_t timep;
				struct tm* p;
				time(&timep);
				p = localtime(&timep);
				return 1 + p->tm_mon;
			}

			inline void search_cgi_handle(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				char key[32][32];
				memset(key, 0, sizeof(key));
				char value[32][32];
				memset(value, 0, sizeof(value));
				int ret;
				char result1[90 * 1024] = { 0 };

				RecSearch2_t  r_search;
				memset(&r_search, 0, sizeof(r_search));
				// RECFILE_INFO2_S r_recFile = { 0 };
				// int fsmFd = -1;
				// int totalRec = -1;
				int year = -1;
				int month = -1;
				int day = -1;
				int hour = -1;
				int PrevMonth = -1;
				int NextMonth = -1;

				//std::cout<<"search uri:" <<conn->req.query<<std::endl;
				if (!UserAuthor_pt(result, conn, body))
					return;

				if (conn->req.query().c_str()[0] != '?') {
					snprintf(result1, sizeof(result1), RECORD_PARAM, get_current_year());
					//printf(" result1 == %s \n", result1);
					conn->rep->set_content(result1, strlen(result1));
					conn->write_reply();
					return;
				}

				ret = parse_post_param(conn->req.query().c_str(), key, value);
				for (int i = 0; i < ret; i++) {
					if (key[i] == NULL)
						continue;
					if (strcmp(key[i], "year") == 0) {
						year = str_to_int(value[i]);
					}
					else if (strcmp(key[i], "month") == 0) {
						month = str_to_int(value[i]);
					}
					else if (strcmp(key[i], "day") == 0) {
						day = str_to_int(value[i]);
					}
					else if (strcmp(key[i], "hour") == 0) {
						hour = str_to_int(value[i]);
					}
					else {}
				}
				r_search.pstart = (DateTime2*)malloc(sizeof(DateTime2));
				r_search.pend = (DateTime2*)malloc(sizeof(DateTime2));

				// r_search.ch[0] = 0xFFFFFFFF;  //all channel
				memset(r_search.ch, 0xff, sizeof(r_search.ch)); // all channel
				r_search.recordType = 0xFFFFFFFF; // all type record
				r_search.streamType = 0; //main stream

				r_search.pend->Hour = 23;
				r_search.pend->Minute = 59;
				r_search.pend->Second = 59;

				if (year < 0 && month < 0 && day < 0 && hour < 0) {
					REC_CALENDAR2_S r_month;
					memset(&r_month, 0, sizeof(r_month));
					char buf1[60] = { 0 };
					char buf2[1024 * 2] = { 0 };
					char Prevbuf[15] = { 0 };
					char Nextbuf[15] = { 0 };
					int LastMonthFlag = 0;
					//int PrevMonthFlag = 0;
					r_search.pstart->Year = get_current_year();
					r_search.pstart->Month = get_current_month();
					r_search.pstart->Day = 1;
					r_search.pstart->Hour = 0;
					r_search.pstart->Minute = 0;
					r_search.pstart->Second = 0;

					r_search.pend->Year = get_current_year();
					r_search.pend->Month = get_current_month();
					r_search.pend->Day = 31;

					iFGetRecFileCalendar(&r_search, &r_month);
					for (int ii = 0; ii < 31; ii++) {
						// std::cout << "cdp111:" << ii << " day hasrec:" << r_month.bHasRec[ii] << "  rectype:" << r_month.u32Type[ii] << std::endl;
						if (r_month.bHasRec[ii]) {
							if (r_month.u32Type[ii] == SRFS_NORMAL2) {
								snprintf(buf1, sizeof(buf1), "<Day%02d>\r\n  Channel:FFFFFFFF\r\n  Record:DATA\r\n</Day%02d>\r\n", ii + 1, ii + 1);
							}
							else {
								snprintf(buf1, sizeof(buf1), "<Day%02d>\r\n   Channel:FFFFFFFF\r\n  Record:EVENT\r\n</Day%02d>\r\n", ii + 1, ii + 1);
							}
							// std::cout << "cdp:" << buf1 << std::endl;
							strcat(buf2, buf1);
							LastMonthFlag = 1;
						}
					}

					if (LastMonthFlag)
						snprintf(Nextbuf, sizeof(Nextbuf), "%d000%d", get_current_year(), get_current_month());
					else
						strcpy(Nextbuf, "EMPTY");

					PrevMonth = get_current_month() - 1;
					if (PrevMonth < 1)
					{
						PrevMonth = 12;
						r_search.pstart->Year = get_current_year() - 1;
						r_search.pend->Year = get_current_year() - 1;
					}
					r_search.pstart->Month = PrevMonth;
					r_search.pend->Month = PrevMonth;
					iFGetRecFileCalendar(&r_search, &r_month);
					for (int ii = 0; ii < 31; ii++) {
						//std::cout << "cdp222: " << ii << "month hsrec:" << r_month.bHasRec[ii] << std::endl;
						if (r_month.bHasRec[ii]) {
							snprintf(Prevbuf, sizeof(Prevbuf), "%d000%d", r_search.pstart->Year, PrevMonth);
							break;
						}
						else
						{
							strcpy(Prevbuf, "EMPTY");
						}
					}

					snprintf(result1, sizeof(result1), LITE_RECORD_PARAM, Nextbuf, Prevbuf, get_current_year(), get_current_month(), buf2);
					// std::cout << "cdp" << result1 << std::endl;
					conn->rep->set_content(result1, strlen(result1));
					conn->write_reply();
					return;
				}



				if (year > 0 && month > 0 && day > 0 && hour >= 0) { // by year.month.day.hour
					// REC_DAY_HALFHOUR2_S r_day = { 0 };
					RECFILE_INFO2_S* pstRecList;
					int TmpStartMin, TmpEndMin, TmpChannel;
					int kk, cc;
					int FileNum;
					int FileFsmFd = -1;

					char buf1[50] = { 0 };
					char buf2[2 * 1024] = { 0 };
					char buf3[45 * 1024] = { 0 };
					char buf4[90 * 1024] = { 0 };
					int RecordResult[32][60];
					memset(RecordResult, 0, sizeof(RecordResult));

					r_search.pstart->Year = year;
					r_search.pstart->Month = month;
					r_search.pstart->Day = day;
					r_search.pstart->Hour = hour;
					r_search.pstart->Minute = 0;
					r_search.pstart->Second = 0;

					r_search.pend->Year = year;
					r_search.pend->Month = month;
					r_search.pend->Day = day;
					r_search.pend->Hour = hour;
					r_search.pend->Minute = 59;
					r_search.pend->Second = 59;

					FileNum = iFRecFileNum(&r_search, &FileFsmFd);
					//printf("-------iFRecFileNum:%d------\n",FileNum);
					if (FileNum <= 0)
					{
						snprintf(result1, sizeof(result1), "No Record File");
						conn->rep->set_content(result1, strlen(result1));
						conn->write_reply();
						return;
					}
					memset(RecordResult, 0, sizeof(int) * 32 * 60);
					pstRecList = (RECFILE_INFO2_S*)malloc(FileNum * sizeof(RECFILE_INFO2_S));
					memset(pstRecList, 0, FileNum * sizeof(RECFILE_INFO2_S));
					iFGetRecFileList(FileFsmFd, pstRecList);
					/* The results are stored in terms of channels and times */

					//std::cout << "filenum=" << FileNum << std::endl;
					for (int i = 0, kk = 0; (kk < FileNum) && (i < FileNum); kk++, i++)
					{
						TmpStartMin = (pstRecList + kk)->stStart.Minute;
						TmpEndMin = (pstRecList + kk)->stEnd.Minute;
						TmpChannel = (pstRecList + kk)->s32ChnNO;
#if 0
						printf("iFGetRecFileList:%d/%d/%d/%d:%d:%d-%d/%d/%d/%d:%d:%d,%d\n",
							(pstRecList + kk)->stStart.Year, (pstRecList + kk)->stStart.Month, (pstRecList + kk)->stStart.Day,
							(pstRecList + kk)->stStart.Hour, TmpStartMin, (pstRecList + kk)->stStart.Second,
							(pstRecList + kk)->stEnd.Year, (pstRecList + kk)->stEnd.Month, (pstRecList + kk)->stEnd.Day,
							(pstRecList + kk)->stEnd.Hour, TmpEndMin, (pstRecList + kk)->stEnd.Second, TmpChannel);
#endif
						if ((TmpEndMin - TmpStartMin) < 0 && ((pstRecList + kk)->stEnd.Hour - (pstRecList + kk)->stStart.Hour) > 0)
						{
							if ((pstRecList + kk)->stEnd.Hour == hour)   // File from previous hour to current hour
								TmpStartMin = 0;
							else if ((pstRecList + kk)->stStart.Hour == hour) // File from current hour to next hour
								TmpEndMin = 59;
							else if ((pstRecList + kk)->stStart.Hour < hour && (pstRecList + kk)->stEnd.Hour > hour) //From previous hour to the next
							{
								TmpStartMin = 0;
								TmpEndMin = 59;
							}
						}
						else if ((TmpEndMin - TmpStartMin) > 0 && ((pstRecList + kk)->stEnd.Hour - (pstRecList + kk)->stStart.Hour) > 0)
						{
							if ((pstRecList + kk)->stEnd.Hour == hour)
								TmpStartMin = 0;
							else if ((pstRecList + kk)->stStart.Hour == hour)
								TmpEndMin = 59;
							else if ((pstRecList + kk)->stStart.Hour < hour && (pstRecList + kk)->stEnd.Hour > hour)
							{
								TmpStartMin = 0;
								TmpEndMin = 59;
							}
						}

						for (cc = TmpStartMin; cc <= TmpEndMin; cc++)
						{
							//printf("zhpbest: TmpChannel=%d cc=%d\n", TmpChannel, cc);

								//std::cout << "cdp TmpChannel:" << TmpChannel << " cc:" << cc << " type:" << (pstRecList+kk)->u32Type << std::endl;
							if (RecordResult[TmpChannel][cc] == 0)
								RecordResult[TmpChannel][cc] = (pstRecList + kk)->u32Type;
							else {
								RecordResult[TmpChannel][cc] = (RecordResult[TmpChannel][cc] > (int)((pstRecList + kk)->u32Type) ? RecordResult[TmpChannel][cc] : (pstRecList + kk)->u32Type);
							}
							//if (RecordResult[TmpChannel][cc] != 1)
							//	std::cout << "cdp TmpChannel:" << TmpChannel << " cc:" << cc << " type:" << (pstRecList+kk)->u32Type << std::endl;
							//if (TmpChannel==0 && cc==9)
							//	std::cout << "00009999" << RecordResult[TmpChannel][cc] << std::endl;
						}
					}

					for (kk = 0; kk < 60; kk++)
					{
						bzero(buf2, 2 * 1024);
						for (cc = 0; cc < 32; cc++)
						{
							//printf("RecordResult[%d][%d]:%d\n",cc, kk, RecordResult[cc][kk]);
							if (RecordResult[cc][kk] > 0)
							{
								if (RecordResult[cc][kk] == 1) {  // corresponds to app's NormalRecord
									//printf("RecordResult[%d][%d]:%d\n",cc, kk, RecordResult[cc][kk]);
									//std::cout << "cdp " << cc << "--" << kk << "data" << std::endl;
									snprintf(buf1, sizeof(buf1), " <Channel%02d>\r\n  Record: DATA\r\n </Channel%02d>\r\n", cc + 1, cc + 1);
								}
								else {
									//std::cout << "cdp " << cc << "--" << kk << "event" << std::endl;
									snprintf(buf1, sizeof(buf1), " <Channel%02d>\r\n  Record: EVENT\r\n </Channel%02d>\r\n", cc + 1, cc + 1);
								}
								strcat(buf2, buf1);
							}
						}
						snprintf(buf3, sizeof(buf3), "<Clip%02d>\r\n  Time:%02d:00\r\n  Channel:FFFFFFFF\r\n %s</Clip%02d>\r\n",
							kk + 1, kk, buf2, kk + 1);
						strcat(buf4, buf3);
					}
					snprintf(result1, sizeof(result1), LITE_RECORD_PARAM_HOUR, year, month, day, hour, 60, buf4);
					// std::cout << "cdp:" << result << std::endl;
					//printf("%s", result);
					if (pstRecList)
						free(pstRecList);
#if 0
					iFGetRecFileDayHalfHour(&r_search, &r_day);

					for (int k = 1; k < 33; k++)  // Which channels have video
					{
						snprintf(buf1, sizeof(buf1), " <Channel%02d>\r\n  Record: DATA\r\n </Channel%02d>\r\n", k, k);
						strcat(buf2, buf1);

					}
					if (r_day.bHasRec[hour * 2]) {
						for (int kk = 0; kk < 30; kk++) {
							snprintf(buf3, sizeof(buf3), "<Clip%02d>\r\n  Time:%02d:00\r\n  Channel:FFFFFFFF\r\n %s</Clip%02d>\r\n",
								kk + 1, kk, buf2, kk + 1);

							strcat(buf4, buf3);
						}

					}   // Which time have video
					if (r_day.bHasRec[hour * 2 + 1]) {
						for (int kk = 30; kk < 60; kk++) {
							snprintf(buf3, sizeof(buf3), "<Clip%02d>\r\n  Time:%02d:00\r\n  Channel:FFFFFFFF\r\n %s</Clip%02d>\r\n",
								kk + 1, kk, buf2, kk + 1);

							strcat(buf4, buf3);
						}
					}
					snprintf(result, sizeof(result), LITE_RECORD_PARAM_HOUR, year, month, day, hour, 60, buf4);
#endif		
				}
				else if (year > 0 && month > 0 && day > 0) {	// by year.month.day
					REC_DAY_HALFHOUR2_S r_day;
					memset(&r_day, 0, sizeof(r_day));
					char buf1[128] = { 0 };
					char buf2[1024 * 2] = { 0 };
					int k = 0;
					r_search.pstart->Year = year;
					r_search.pstart->Month = month;
					r_search.pstart->Day = day;
					r_search.pstart->Hour = 0;
					r_search.pstart->Minute = 0;
					r_search.pstart->Second = 0;

					r_search.pend->Year = year;
					r_search.pend->Month = month;
					r_search.pend->Day = day;


					iFGetRecFileDayHalfHour(&r_search, &r_day); // 48 
					for (int ii = 0; ii < 47; ii += 2) {
						//std::cout << "cdp333: bhasrec[" << ii << "]=" << r_day.bHasRec[ii] << " bhasrec[" << ii+1 << "]=" << r_day.bHasRec[ii+1];
						//std::cout << "  rectype[" << ii << "]=" << r_day.u32Type[ii] << " rectype[" << ii+1 << "]=" << r_day.u32Type[ii+1] << std::endl;
						if (r_day.bHasRec[ii] || r_day.bHasRec[ii + 1]) {
							k = ii / 2; // cdp 181120
							if ((r_day.u32Type[ii] == SRFS_NORMAL2 && (r_day.u32Type[ii + 1] == SRFS_NORMAL2 || r_day.u32Type[ii + 1] == SRFS_NONE2)) ||
								(r_day.u32Type[ii + 1] == SRFS_NORMAL2 && (r_day.u32Type[ii] == SRFS_NORMAL2 || r_day.u32Type[ii] == SRFS_NONE2))) {
								snprintf(buf1, sizeof(buf1), "<Hour%02d>\r\n  Channel: FFFFFFFF\r\n  Record:DATA\r\n </Hour%02d>\r\n", k, k);
							}
							else {
								snprintf(buf1, sizeof(buf1), "<Hour%02d>\r\n  Channel: FFFFFFFF\r\n  Record:EVENT\r\n </Hour%02d>\r\n", k, k);
							}
							strcat(buf2, buf1);
						}
					}
					//printf("%s\n", buf2);
					snprintf(result1, sizeof(result1), RECORD_PARAM_DAY, year, month, day, buf2);
					//std::cout << "cdp:" << result << std::endl;


				}
				else if (year > 0 && month > 0) { // by year.month
#if 0
					REC_CALENDAR2_S r_month = { 0 };
					char buf1[128] = { 0 };
					char buf2[1024 * 100] = { 0 };
					r_search.pstart->Year = year;
					r_search.pstart->Month = month;
					r_search.pstart->Day = 1;
					r_search.pstart->Hour = 0;
					r_search.pstart->Minute = 0;
					r_search.pstart->Second = 0;

					r_search.pend->Year = year;
					r_search.pend->Month = month;
					r_search.pend->Day = 31;

					iFGetRecFileCalendar(&r_search, &r_month);
					for (int ii = 0; ii < 31; ii++) {
						printf(" month r_day[%d] == %d  \n", ii, r_month.bHasRec[ii]);
						if (r_month.bHasRec[ii]) {
							snprintf(buf1, sizeof(buf1), "<Day%02d>\r\n   Channel:FFFFFFFF\r\n  Record:Data\r\n</Day%02d>\r\n", ii + 1, ii + 1);
							strcat(buf2, buf1);
						}
						printf(" month type[%d] == %d \n", ii, r_month.u32Type[ii]);
					}
					snprintf(result, sizeof(result), RECORD_PARAM_MONTH, get_current_year(), month, buf2);
#endif
					// pinetron lite protocol 
					REC_CALENDAR2_S r_month;
					memset(&r_month, 0, sizeof(r_month));
					char buf1[128] = { 0 };
					char buf2[1024 * 2] = { 0 };
					char Prevbuf[15] = { 0 };
					char Nextbuf[15] = { 0 };

					r_search.pstart->Year = year;
					r_search.pstart->Month = month;
					r_search.pstart->Day = 1;
					r_search.pstart->Hour = 0;
					r_search.pstart->Minute = 0;
					r_search.pstart->Second = 0;

					r_search.pend->Year = year;
					r_search.pend->Month = month;
					r_search.pend->Day = 31;

					iFGetRecFileCalendar(&r_search, &r_month);
					for (int ii = 0; ii < 31; ii++) {
						//printf(" month r_day[%d] == %d  \n", ii, r_month.bHasRec[ii]);
						// std::cout << "cdp by month type:" << r_month.u32Type[ii] << std::endl;
						if (r_month.bHasRec[ii]) {
							if (r_month.u32Type[ii] == SRFS_NORMAL2) {
								snprintf(buf1, sizeof(buf1), "<Day%02d>\r\n  Channel:FFFFFFFF\r\n  Record:DATA\r\n</Day%02d>\r\n", ii + 1, ii + 1);
							}
							else {
								snprintf(buf1, sizeof(buf1), "<Day%02d>\r\n  Channel:FFFFFFFF\r\n  Record:EVENT\r\n</Day%02d>\r\n", ii + 1, ii + 1);
							}
							strcat(buf2, buf1);
						}
					}

					memset(&r_month, 0, sizeof(REC_CALENDAR2_S));
					PrevMonth = month - 1;
					NextMonth = month + 1;

					if (PrevMonth < 1)
					{
						PrevMonth = 12;
						r_search.pstart->Year = year - 1;
						r_search.pend->Year = year - 1;
					}
					r_search.pstart->Month = PrevMonth;
					r_search.pend->Month = PrevMonth;
					iFGetRecFileCalendar(&r_search, &r_month);
					for (int ii = 0; ii < 31; ii++) {
						// std::cout << "cdp444111:" << ii << " day hasrec:" << r_month.bHasRec[ii] << "  rectype:" << r_month.u32Type[ii] << std::endl;
						if (r_month.bHasRec[ii]) {
							snprintf(Prevbuf, sizeof(Prevbuf), "%d000%d", r_search.pstart->Year, PrevMonth);
							break;
						}
						else
						{
							strcpy(Prevbuf, "EMPTY");
						}
					}
					memset(&r_month, 0, sizeof(REC_CALENDAR2_S));
					if (NextMonth > 12)
					{
						NextMonth = 1;
						r_search.pstart->Year = year + 1;
						r_search.pend->Year = year + 1;
					}
					r_search.pstart->Month = NextMonth;
					r_search.pend->Month = NextMonth;
					iFGetRecFileCalendar(&r_search, &r_month);
					for (int ii = 0; ii < 31; ii++) {
						// std::cout << "cdp444222:" << ii << " day hasrec:" << r_month.bHasRec[ii] << "  rectype:" << r_month.u32Type[ii] << std::endl;
						if (r_month.bHasRec[ii]) {
							snprintf(Nextbuf, sizeof(Nextbuf), "%d000%d", r_search.pstart->Year, NextMonth);
							break;
						}
						else
						{
							strcpy(Nextbuf, "EMPTY");
						}
					}

					// snprintf(result, sizeof(result), LITE_RECORD_PARAM_MONTH,Prevbuf, Nextbuf, get_current_year(), month, buf2);
					snprintf(result1, sizeof(result1), LITE_RECORD_PARAM_MONTH, Prevbuf, Nextbuf, year, month, buf2); // cdp 181120				
					// std::cout << "cdp:" << result << std::endl;

				}
				else if (year > 0) {	//by year
#if 0
					REC_CALENDARYEAR2_S r_year = { 0 }; // search record by year
					char buf1[8] = { 0 };
					char buf2[128] = { 0 };
					r_search.pstart->Year = year;
					r_search.pstart->Month = 1;
					r_search.pstart->Day = 1;
					r_search.pstart->Hour = 0;
					r_search.pstart->Minute = 0;
					r_search.pstart->Second = 0;

					r_search.pend->Year = year;
					r_search.pend->Month = 12;
					r_search.pend->Day = 31;

					iFGetRecFileCalendarYear(&r_search, &r_year);

					for (int ii = 0; ii < 12; ii++) {
						if (r_year.bHasRec[ii]) {
							printf(" month r_month[%d] == %d  \n", ii, r_year.bHasRec[ii]);
							snprintf(buf1, sizeof(buf1), "%04d\r\n", ii + 1);
							strcat(buf2, buf1);
							//memset(buf1, 0x00, sizeof(buf1));
						}
					}

					snprintf(result, sizeof(result), RECORD_PARAM_YEAR, get_current_year(), buf2);
					printf(" result== %s \n", result);
#endif
					// pinetron lite protocol 
					REC_CALENDAR2_S r_month;
					memset(&r_month, 0, sizeof(r_month));
					char buf1[128] = { 0 };
					char buf2[1024 * 2] = { 0 };
					r_search.pstart->Year = year;
					r_search.pstart->Month = get_current_month();
					r_search.pstart->Day = 1;
					r_search.pstart->Hour = 0;
					r_search.pstart->Minute = 0;
					r_search.pstart->Second = 0;

					r_search.pend->Year = year;
					r_search.pend->Month = get_current_month();
					r_search.pend->Day = 31;

					iFGetRecFileCalendar(&r_search, &r_month);
					for (int ii = 0; ii < 31; ii++) {
						// std::cout << "cdp555:" << ii << " day hasrec:" << r_month.bHasRec[ii] << " rectype:" << r_month.u32Type[ii] << std::endl;
						if (r_month.bHasRec[ii]) {
							if (r_month.u32Type[ii] == SRFS_NORMAL2) {
								snprintf(buf1, sizeof(buf1), "<Day%02d>\r\n  Channel:FFFFFFFF\r\n  Record:DATA\r\n</Day%02d>\r\n", ii + 1, ii + 1);
							}
							else {
								snprintf(buf1, sizeof(buf1), "<Day%02d>\r\n  Channel:FFFFFFFF\r\n  Record:EVENT\r\n</Day%02d>\r\n", ii + 1, ii + 1);
							}
							strcat(buf2, buf1);
						}
					}
					// snprintf(result1, sizeof(result1), LITE_RECORD_PARAM_YEAR, get_current_year(), get_current_month(), buf2);
					snprintf(result1, sizeof(result1), LITE_RECORD_PARAM_YEAR, year, get_current_month(), buf2); // cdp 181120	
					// std::cout << "cdp:" << result1 << std::endl;

				}
				else {
					snprintf(result1, sizeof(result1), "%s", "error");

				}

				conn->rep->set_content(result1, strlen(result1));
				//conn->rep.no_trunked = false;
				conn->write_reply();
				free(r_search.pstart);
				free(r_search.pend);
				return;

			}

			inline void msg_search_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				search_cgi_handle(result, conn, body);
			}
			inline void recordcontro_cgi_handle(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				char key[32][32];
				memset(key, 0, sizeof(key));
				char value[32][32];
				memset(value, 0, sizeof(value));
				int ret, SaveRet, UpRet = -1, RequstRet = 0;
				char result1[50] = { 0 };
				char Recordbuf[32] = { 0 };
				int ControlChn, ParseSize;
				char CmdBuf[32] = { 0 };
				DevAllStatusRpt2 ReqDevStatusInfo;
			
				const char* body1 = (const char*)body->data();
				/*
				if ( conn->req.query().c_str()[0] != '?') {
					snprintf(result1, sizeof(result1), "Record Control Uri Format error" );
					//printf(" result1 == %s \n", result1);
					conn->rep->set_content(result1, strlen(result1));
					conn->write_reply();
					return;
				}
				*/
				ret = parse_post_param(body1, key, value);
				//printf("recordcontro_cg:%s,%s\n", key,value);
				for (int i = 0; i < ret; i++) {
					if (strcmp(key[i], "Cmd") == 0) {
						strcpy(CmdBuf, value[i]);
					}
					else {}
				}

				RSNet_RecordSet2_t pstRecSchedSet;
				RSNet_SoleRecordSet2_t pstSoleRecSchedSet, TmpRecSchedSet;
				memset(&pstRecSchedSet, 0, sizeof(RSNet_RecordSet2_t));
				memset(&pstSoleRecSchedSet, 0, sizeof(RSNet_SoleRecordSet2_t));
				memset(&TmpRecSchedSet, 0, sizeof(RSNet_SoleRecordSet2_t));
				memset(&ReqDevStatusInfo, 0, sizeof(ReqDevStatusInfo));
				ParseSize = sizeof(RSNet_SoleRecordSet2_t);
				iFUpdateSysParam();

				RequstRet = RequstRet; // for compile
				if (strcmp(CmdBuf, "State") == 0)
				{

					RequstRet = iFRequestDevStatus(DEVALLSTATUS2, &ReqDevStatusInfo);
					/*record status*/
					for (int j = 0; j < (pintron_http_service::iFGetDevChnNum() < 32 ? pintron_http_service::iFGetDevChnNum() : 32); j++)//-------old <32
					{
						ControlChn = j;
						ret = iFRecordParamAdapter(&pstRecSchedSet, &pstSoleRecSchedSet, ControlChn, ParamToNet2, 0);
						if (pstSoleRecSchedSet.ChnCloseOrOpen)
							break;
					}


					if (pstSoleRecSchedSet.ChnCloseOrOpen && ReqDevStatusInfo.HddStatus[0])
					{

						strcpy(Recordbuf, "ON");
					}
					else
					{

						strcpy(Recordbuf, "OFF");
					}

					snprintf(result1, sizeof(result1), "<Status>\r\n  NormalRecord: %s\r\n</Status>\r\n", Recordbuf);

				}
				else if (strcmp(CmdBuf, "State") != 0)
				{
					for (int k = 0; k < (pintron_http_service::iFGetDevChnNum() < 32 ? pintron_http_service::iFGetDevChnNum() : 32); k++)//-------old <32
					{
						ControlChn = k;
						UpRet = iFRecordParamAdapter(NULL, &TmpRecSchedSet, ControlChn, ParamToNet2, 0);
						memcpy(&pstSoleRecSchedSet, &TmpRecSchedSet, sizeof(RSNet_SoleRecordSet2_t));
						if (strcmp(CmdBuf, "RecordStart") == 0) {
							pstSoleRecSchedSet.ChnCloseOrOpen = 1;
						}
						else if (strcmp(CmdBuf, "RecordStop") == 0) {

							pstSoleRecSchedSet.ChnCloseOrOpen = 0;
						}
						ret = iFRecordParamAdapter(NULL, &pstSoleRecSchedSet, ControlChn, NetToParam2, ParseSize);
					}


					SaveRet = iFSaveFlash(SAVE_OPT_STOP_NONE2, MsgSetParam2, MsgParamRecord2);
					if (ret < 0 || SaveRet < 0 || UpRet < 0)
					{

						strcpy(Recordbuf, "Failed");
					}
					else
					{

						RequstRet = iFRequestDevStatus(DEVALLSTATUS2, &ReqDevStatusInfo);
						if (ReqDevStatusInfo.HddStatus[0])
							strcpy(Recordbuf, "Success");
						else
							strcpy(Recordbuf, "Failed");

					}

					snprintf(result1, sizeof(result1), "%s %s\r\n", CmdBuf, Recordbuf);
				}

				conn->rep->set_content(result1, strlen(result1));
				conn->write_reply();

			}
			inline void msg_recordcontrol_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				//if (0 != auth_verfication(conn)) return;
				recordcontro_cgi_handle(result, conn, body);
			}

			inline void iocontrol_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				char key[32][32];
				memset(key, 0, sizeof(key));
				char value[32][32];// = { 0 };
				memset(value, 0, sizeof(value));
				int ret = -1, SaveRet = -1, UpRet = -1, RequstRet = -1;
				char result1[32] = { 0 };
				char Alarmbuf[32] = { 0 };
				int ControlChn = -1, ParseSize;
				char ModeBuf[32] = { 0 };
				char CmdBuf[32] = { 0 };
				DevAllStatusRpt2 ReqDevStatusInfo;
				RSNet_SoleIOAlarmSet2_t pstSoleIOSet, TmpSoleIOSet;
				if (!UserAuthor_pt(result, conn, body))
					return;
				//std::cout << "UriPath" <<UriPath <<std::endl;
				if (conn->req.query().c_str()[0] != '?')
				{
					char Alarm[32] = { 0 };
					char Status[32] = { 0 };
					char Buzzer[32] = { 0 };
					char buf1[150] = { 0 };
					char buf2[3 * 1024] = { 0 };

					for (int ii = 0; ii < 16; ii++)
					{
						memset(&ReqDevStatusInfo, 0, sizeof(DevAllStatusRpt2));
						memset(&TmpSoleIOSet, 0, sizeof(RSNet_SoleIOAlarmSet2_t));
						ControlChn = ii;
						UpRet = iFIOAlarmParamAdapter(&TmpSoleIOSet, ControlChn, ParamToNet2, 0);
						RequstRet = iFRequestDevStatus(DEVALLSTATUS2, &ReqDevStatusInfo);
						if (UpRet < 0 || RequstRet < 0)
						{
							snprintf(result1, sizeof(result1), "Get Alarm%d status failed\r\n", ii);
							conn->rep->set_content(result1, strlen(result1));
							conn->write_reply();
						}
						else
						{
							if (TmpSoleIOSet.IoAlarmSet == 2)
							{
								strcpy(Alarm, "Disable");
							}
							else {
								strcpy(Alarm, "Unknown");
							}

							if (ReqDevStatusInfo.IOStatus & (1 << ii))
							{
								strcpy(Status, "Active");
							}
							else {
								strcpy(Status, "InActive");
							}

							if (TmpSoleIOSet.BuzzerMooTime == 0)
							{
								strcpy(Buzzer, "Disable");
							}
							else {
								strcpy(Buzzer, "Unknown");
							}
						}
						snprintf(buf1, sizeof(buf1), "<Alarm>\r\n    AlarmOutCont: %d\r\n    Alarm%d: %s\r\n    AlarmStatus%d: %s\r\n</Alarm>\r\n<Buzzer>\r\n    Buzzer: %s\r\n</Buzzer>\r\n",
							ii + 1, ii + 1, Alarm, ii + 1, Status, Buzzer);
						strcat(buf2, buf1);
					}
					conn->rep->set_content(buf2, strlen(buf2));
					conn->write_reply();
					return;
				}
				//std::cout << "IO control  : " << conn->req.query << std::endl;

				ret = parse_post_param(conn->req.query().c_str(), key, value);
				for (int i = 0; i < ret; i++) {
					if (strcmp(key[i], "Mode") == 0) {
						strcpy(ModeBuf, value[i]);
					}
					else if (strcmp(key[i], "Channel") == 0) {
						ControlChn = str_to_int(value[i]);
						ControlChn = ControlChn - 1;
						if (ControlChn < 0)
							ControlChn = 0;
					}
					else if (strcmp(key[i], "Out") == 0) {

						strcpy(CmdBuf, value[i]);
					}
				}
				memset(&pstSoleIOSet, 0, sizeof(RSNet_SoleIOAlarmSet2_t));
				memset(&TmpSoleIOSet, 0, sizeof(RSNet_SoleIOAlarmSet2_t));
				ParseSize = sizeof(RSNet_SoleIOAlarmSet2_t);

				/*get current parameter*/
				if (strcmp(ModeBuf, "Alarm") == 0)
				{
					UpRet = iFIOAlarmParamAdapter(&TmpSoleIOSet, ControlChn, ParamToNet2, 0);
					memcpy(&pstSoleIOSet, &TmpSoleIOSet, sizeof(RSNet_SoleIOAlarmSet2_t));
					if (strcmp(CmdBuf, "High") == 0)
					{
						pstSoleIOSet.AlarmOutManager[0] = 1;

					}
					else if (strcmp(CmdBuf, "Low") == 0)
					{
						pstSoleIOSet.AlarmOutManager[0] = 0;
					}
					ret = iFIOAlarmParamAdapter(&pstSoleIOSet, ControlChn, NetToParam2, ParseSize);
					SaveRet = iFSaveFlash(SAVE_OPT_STOP_NONE2, MsgSetParam2, MsgParamIOAlarm2);
				}
				else if (strcmp(ModeBuf, "Buzzer") == 0)
				{
					for (int iii = 0; iii < 16; iii++)
					{
						ControlChn = iii;
						UpRet = iFIOAlarmParamAdapter(&TmpSoleIOSet, ControlChn, ParamToNet2, 0);
						memcpy(&pstSoleIOSet, &TmpSoleIOSet, sizeof(RSNet_SoleIOAlarmSet2_t));
						if (strcmp(CmdBuf, "High") == 0)
						{
							pstSoleIOSet.BuzzerMooTime = 1;

						}
						else if (strcmp(CmdBuf, "Low") == 0)
						{
							pstSoleIOSet.BuzzerMooTime = 0;
						}
						ret = iFIOAlarmParamAdapter(&pstSoleIOSet, ControlChn, NetToParam2, ParseSize);
					}
					SaveRet = iFSaveFlash(SAVE_OPT_STOP_NONE2, MsgSetParam2, MsgParamIOAlarm2);
				}

				if (ret < 0 || SaveRet < 0 || UpRet < 0)
				{
					strcpy(Alarmbuf, "Failed");
				}
				else
				{
					strcpy(Alarmbuf, "Success");
				}

				if (strcmp(ModeBuf, "Buzzer") == 0)
				{
					snprintf(result1, sizeof(result1), "%s set %s %s", ModeBuf, CmdBuf, Alarmbuf);
				}
				else
				{
					snprintf(result1, sizeof(result1), "Ch%d set %s %s %s", ControlChn + 1, ModeBuf, CmdBuf, Alarmbuf);
				}
				conn->rep->set_content(result1, strlen(result1));
				conn->write_reply();

			}
			inline void msg_iocontrol_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				iocontrol_cgi_handler(result, conn, body);
			}
			struct playback_cgi_handle : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<playback_cgi_handle>
			{
				char key[32][32];
				char value[32][32];
				long  total_video_channel;
				long  total_audio_channel;
				int ret;
				char result1[256];
				int positon;
				int speed;
				int stream_type;
				int count;
				int ii, PlaySpeed, SetSpeedFlag, SpeedTmp;
				ULONGLONG minTime, index;
				REFERENCE_TIME pts;

				REFERENCE_TIME cur_pts;
				REFERENCE_TIME start_pts;

				net_stream_header_t	stream_header;
				net_stream_t  net_stream;
				RSFrameHead* rsFrameHead;

				unsigned char* pcReadBuff;
				int FindStartRet, SeekRet, ReadSize, piOffset, FindnextRet;
				RecSearch2_t  r_search;
				REC_OUTPUT_DAY2_S pstRecOutPut;
				int v_ch;
				int year, month, day, hour, min, sec;
				RfsFrameInterface::SearchInfo ss;
				RfsFrameInterface::FrameS rsFrame;
				std::vector<RfsFrameInterface*>  rfs_interface;
				std::vector<RfsFrameInterface*>	 ::iterator it;
				std::vector<RfsFrameInterface::FrameS> frameVec/*(rfs_interface.size())*/;

				record_time2_t RecordTime;

				playback_cgi_handle()
				{
					pcReadBuff = (unsigned char*)memalign(512, READ_BLOCK_LEN);
					r_search.pstart = (DateTime2*)malloc(sizeof(DateTime2));
					r_search.pend = (DateTime2*)malloc(sizeof(DateTime2));
					stream_type = RTTYPE_BIGSTREAM;
					PlaySpeed = 0;
					speed = 0;
					SetSpeedFlag = 0;
					minTime = 0;
					index = -1;
					start_pts = 0;
					cur_pts = 0;
					memset(&ss, 0, sizeof(ss));
				}

				~playback_cgi_handle()
				{
					std::cout << " ~playback_cgi_handle() " << std::endl;
					if ((char *)pcReadBuff) free((char *)pcReadBuff);
					if (r_search.pstart) free(r_search.pstart);
					if (r_search.pend) free(r_search.pend);
					for (int i = 0; i < (int)rfs_interface.size(); i++) {

						if (rfs_interface[i])
						{
							delete rfs_interface[i];
						}

					}

				}

				void handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					HL_STRAND_ENSURE(&playback_cgi_handle::handler, shared_from_this(), result, conn, body);
					go(result, conn, body);
				}

#include <boost/asio/yield.hpp>

				void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					// std::cout << "playback record111 : " << conn->req.query << std::endl;
					if (!result) 
						return;
					/*playback.cgi?device=MAIN&Channel=FFFF&Level=2&
					Audio=FFFF&Time=20170712090000000&Offset=0&Position=0
					&Live=0&ImageQuality=LLLLLLLLLLLLLLLL &Speed=1&DST=00
					&ScreenLayout=07&StreamType=SUB
					*/

					reenter(this)
					{
						if (conn->req.query().c_str()[0] != '?') {
							snprintf(result1, sizeof(result1), "%s", "Must be loss playback param");
							conn->rep->set_content(result1, strlen(result1));
							conn->write_reply();
							return;
						}
						//std::cout << "playback record111 : " << conn->req.query << std::endl;

						ret = parse_post_param(conn->req.query().c_str(), key, value);
						for (int i = 0; i < ret; i++)
						{
							if (strcmp(key[i], "Channel") == 0) {
								total_video_channel = str_to_long(value[i]);
							}

							else if (strcmp(key[i], "Audio") == 0)
							{
								total_audio_channel = str_to_long(value[i]);
							}

							else if (strcmp(key[i], "Time") == 0)
							{
								if (0 != str_to_time_sec(value[i], year, month, day, hour, min, sec))
									return;
							}

							else if (strcmp(key[i], "Speed") == 0)
							{

								speed = str_to_int(value[i]);

								if (speed == 0 || speed == 1)
									PlaySpeed = 0;
								else if (speed > 1)
									PlaySpeed = 1;
								else if (speed < 0)
									PlaySpeed = -1;
								std::cout << "speed :" << speed << " PlaySpeed:" << PlaySpeed << std::endl;
							}

							else if (strcmp(key[i], "StreamType") == 0)
							{
								if (strcmp(value[i], "MAIN") == 0) {
									stream_type = RTTYPE_BIGSTREAM;
								}
								else if (strcmp(value[i], "SUB") == 0) {
									stream_type = RTTYPE_SMALLSTREAM;
								}
								else {
									stream_type = RTTYPE_BIGSTREAM;
								}
							}

							//std::cout << "cdp streamtype: " << stream_type << std::endl;
						}

						conn->set_data_callback(HL_STRAND_BIND(&playback_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						yield conn->auth_result(true, true);

						conn->rep->set_header("Content-type", "application/octet-stream");
						conn->rep->set_content_length(0, true);
						//conn->rep->chunked = false;
						//conn->rep->to_buffers(false);
						yield conn->write_reply(HL_STRAND_BIND(&playback_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						//RfsFrameInterface::SearchInfo ss;
						ss.recordType = 0xFFFFFFFF;
						ss.streamType = (RTSTREAM_TYPE_E)stream_type;
						ss.picflag = 0;
						if (PlaySpeed >= 0) {
							ss.startTime = RfsFrameInterface::RecordTimeS(year, month, day, hour, min, sec);
							ss.endTime = RfsFrameInterface::RecordTimeS(year, month, day, 23, 59, 59);
						}
						else {
							ss.startTime = RfsFrameInterface::RecordTimeS(year, month, day, 0, 0, 0);
							ss.endTime = RfsFrameInterface::RecordTimeS(year, month, day, hour, min, sec);
						}

						for (v_ch = 0; v_ch < pintron_http_service::iFGetDevChnNum(); v_ch++) {
							if (!((1 << v_ch) & total_video_channel)) continue;//v_ch is the real video channel

							ss.chn = v_ch;
							/*
										printf("ss.startTime:%d/%d/%d:%d:%d:%d,ch:%d,speed:%d\n",
											   ss.startTime.year, ss.startTime.month, ss.startTime.day,
											   ss.startTime.hour, ss.startTime.minute, ss.startTime.second,
											   ss.chn,PlaySpeed);
									  */
							RfsFrameInterface* rfs = RfsFrameInterface::create();
							if (0 == rfs->start(ss))
							{
								rfs_interface.push_back(rfs);
								rfs->setStat(PlaySpeed);// Get frames back and forward when setting fast forward or fast backward
								if (PlaySpeed < 0)
									rfs->seek(ss.endTime);
							}
							else
							{
								rfs->release();
							}
						}
						if (!rfs_interface.size()) { yield return; }
						frameVec.clear();
						frameVec.resize(rfs_interface.size());
						//RfsFrameInterface::FrameS rsFrame;
						while (1)
						{
							for (ii = 0; ii < (int)rfs_interface.size(); ii++)
							{
								if (!rfs_interface[ii] || frameVec[ii].pFrameHead) continue;
								if (rfs_interface[ii]->getFrame(rsFrame))
								{
									yield return;
								}
								if (!rsFrame.pFrameHead)
								{
									// printf("=============delete rfs_interface[%d]===========\n", ii);
									delete rfs_interface[ii];
									rfs_interface[ii] = NULL;
								}

								frameVec[ii] = rsFrame;
								//printf("get:");RfsFrameInterface::printFrame(rsFrame);
							}

							minTime = 0;
							index = -1;
							for (int i = 0; i < (int)frameVec.size(); i++)
							{
								rsFrameHead = (RSFrameHead*)frameVec[i].pFrameHead;
								if (!rsFrameHead)
									continue;

								//RfsFrameInterface::printFrame(frameVec[i]);
								if (!minTime || (PlaySpeed >= 0 && rsFrameHead->Time <= minTime)
									|| (PlaySpeed < 0 && rsFrameHead->Time > minTime))
								{
									minTime = rsFrameHead->Time;
									index = i;
								}
							}

							if (index == (ULONGLONG)-1)
							{
								yield return;
							}
							rsFrame = frameVec[index];
							rsFrameHead = (RSFrameHead*)frameVec[index].pFrameHead;
							frameVec[index].pFrameHead = NULL;
							memcpy((char *)pcReadBuff, rsFrame.pData, rsFrameHead->FrameSize);
							if (rsFrameHead->FrameType != RSAFrame) {
								pts = rsFrameHead->Time / 1000 * 90;
								//printf("-----------nPts_value[AFrame]:%lld-------\n", pts);
							}
							else {
								pts = rsFrameHead->Time / 1000 * 8;
								//printf("-----------nPts_value[PFrame]:%lld-------\n", pts);
							}
							net_stream.cbSize = (rsFrameHead->FrameSize + sizeof(net_stream));
							if (rsFrameHead->EncodeType == RSVideoEncodeH264 || rsFrameHead->EncodeType == RSVideoH264FFMPEG) {// h264
								net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', 'P');
							}
							else if ((rsFrameHead->EncodeType == RSVideoEncodeH265) || (rsFrameHead->EncodeType == RSVideoH265FFMPEG)) {
								net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', '5');
							}
							else {
								net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', 'P');
								printf("[%s][%d] Warning: chn%d encodetype=%d, set to Ddfault type H264-------------------------\n", __func__, __LINE__, rsFrameHead->Channel, rsFrameHead->EncodeType);
							}
							net_stream.nId = count;
							net_stream.nFPS = rsFrameHead->VideoHead.FrameRate;
							/*
								if(speed >1)
								pts = pts/speed;
								else if(speed < -1)
								pts = pts/(0-speed);
							*/
							// net_stream.nPTS = pts;//pts;
							//TODO
							//gettimeofday(&net_stream.tTime, NULL);
							net_stream.tTime.tv_sec = (TIME_T)(rsFrameHead->Time / 1000000);
							net_stream.tTime.tv_usec = (TIME_T)(rsFrameHead->Time % 1000000);

							if (start_pts == 0)
							{
								start_pts = TIMEVAL_TO_REFTIME(net_stream.tTime);
							}
							cur_pts = (TIMEVAL_TO_REFTIME(net_stream.tTime)) - start_pts; /* calc pts difference of stream */
							net_stream.nDTS = 0;
							net_stream.nPTS = cur_pts / speed;
							// std::cout<<"start_pts:"<<start_pts<<" net_stream.tTime.tv_sec:"<<net_stream.tTime.tv_sec<<" cur_pts:"<<cur_pts
							//<<" net_stream.nPTS:"<<net_stream.nPTS<<" Speed:"<<speed<<std::endl;

							net_stream.nSize = rsFrameHead->FrameSize;
							net_stream.bAudio = 0;
							if (rsFrameHead->FrameType == RSIFrame) {
								net_stream.nType = 0;
								// std::cout << "I frame" <<std::endl;
							}
							else if (rsFrameHead->FrameType == RSPFrame) {
								// std::cout << "P frame" <<std::endl;
								net_stream.nType = 2;
							}
							else if (rsFrameHead->FrameType == RSAFrame) {
								net_stream.nType = 3;
								net_stream.bAudio = 1;
								net_stream.dwSyncCode = 0;
								net_stream.nSize -= 4;
								net_stream.cbSize -= 4;

								if (rsFrameHead->EncodeType == 0x01)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('M', 'P', '4', 'A');
								}
								else if (rsFrameHead->EncodeType == 0x04)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', 'I', 'M', 'A');
								}
								else if (rsFrameHead->EncodeType == 0x05)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', '7', '2', '3');
								}
								else if (rsFrameHead->EncodeType == 0x06)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', '7', '2', '1');
								}
								else if (rsFrameHead->EncodeType == 0x23)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('A', 'P', 'C', 'M');
								}

								//std::cout << "audio data " <<std::endl;
							}
							else {
								std::cout << "unkown frame!" << std::endl;
							}
							net_stream.bAlarm = 0;
							net_stream.bMotion = 0;
							net_stream.bLoss = 0;
							net_stream.bRec = 0;
							net_stream.bPB = 0;
							net_stream.bBackup = 0;
							net_stream.bPos1 = 0;
							net_stream.bPos2 = 0;
							net_stream.bPos3 = 0;
							net_stream.bPos4 = 0;
							net_stream.bEvent = 0;
							net_stream.bWatermarkEnabled = 0;
							net_stream.resereved_0 = 0;
							net_stream.nChannel = rsFrameHead->Channel;
							//net_stream.nDTS  = pts;

							yield conn->write((char *)&net_stream, sizeof(net_stream), HL_STRAND_BIND(&playback_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							if (rsFrameHead->FrameType == RSAFrame)
								yield conn->write(rsFrame.pData + 4, rsFrameHead->FrameSize - 4, HL_STRAND_BIND(&playback_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							else
								yield conn->write((char *)pcReadBuff, rsFrameHead->FrameSize, HL_STRAND_BIND(&playback_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							count++;
						}
#if 0
						RfsFrameInterface::FrameS rsFrame;
						while (1)
						{
							if (rfs_interface.size() == 0) break;
							for (ii = 0; ii < rfs_interface.size(); ii++) {

								ReadSize = rfs_interface[ii]->getFrame(rsFrame);
								if (0 == ReadSize) {
									rsFrameHead = (RSFrameHead*)(rsFrame.pFrameHead);
									if (rsFrameHead) {
										//printf("ii == %d rsFrameHead->FrameSize= %d\n", ii, rsFrameHead->FrameSize);
									}
									else {
										//printf(" rsFrameHead=== is null)\n");
										for (it = rfs_interface.begin(); it != rfs_interface.end();) {
											if (*it == rfs_interface[ii])
												it = rfs_interface.erase(it);
											else
												++it;
										}
										continue;
									}
									memcpy((char *)pcReadBuff, rsFrame.pData, rsFrameHead->FrameSize);
									if (rsFrameHead->FrameType != RSAFrame) {
										pts = rsFrameHead->Time / 1000 * 90;
									}
									else {
										pts = rsFrameHead->Time / 1000 * 8;
									}
									net_stream.cbSize = (rsFrameHead->FrameSize + sizeof(net_stream));
									if (rsFrameHead->EncodeType == 0x01) {// h264 
										net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', 'P');
									}
									else if (rsFrameHead->EncodeType == 0x07) {
										net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', '5');
									}

									net_stream.nId = count;
									net_stream.nFPS = rsFrameHead->VideoHead.FrameRate;
									net_stream.nPTS = pts;//pts;
									//TODO
									//gettimeofday(&net_stream.tTime, NULL);
									net_stream.tTime.tv_sec = (TIME_T)(rsFrameHead->Time / 1000000);

									net_stream.nSize = rsFrameHead->FrameSize;

									if (rsFrameHead->FrameType == RSIFrame) {
										net_stream.nType = 0;
										//std::cout << "I frame" <<std::endl;
									}
									else if (rsFrameHead->FrameType == RSPFrame) {
										//std::cout << "P frame" <<std::endl;
										net_stream.nType = 2;
									}
									else if (rsFrameHead->FrameType == RSAFrame) {
										net_stream.bAudio = 1;
										//std::cout << "audio data " <<std::endl;
									}
									else {
										std::cout << "unkown frame!" << std::endl;
									}
									net_stream.bAlarm = 0;
									net_stream.bMotion = 0;
									net_stream.bLoss = 0;
									net_stream.bRec = 0;
									net_stream.bPB = 0;
									net_stream.bBackup = 0;
									net_stream.bPos1 = 0;
									net_stream.bPos2 = 0;
									net_stream.bPos3 = 0;
									net_stream.bPos4 = 0;
									net_stream.bEvent = 0;
									net_stream.bWatermarkEnabled = 0;
									net_stream.resereved_0 = 0;
									net_stream.nChannel = rsFrameHead->Channel;
									net_stream.nDTS = pts;

									yield conn->write(&net_stream, sizeof(net_stream));
									yield conn->write((char *)pcReadBuff, rsFrameHead->FrameSize);
									count++;
								}
								else {
									printf("=============get frame failed===========\n");
									yield return;
								}
							} // end for
						} //end while(1)
#endif
					}
				}//end go
#include <boost/asio/unyield.hpp>
			};

			inline void msg_playback_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				boost::make_shared<playback_cgi_handle>()->handler(result, conn, body);
			}

			struct download_cgi_handle : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<download_cgi_handle>
			{
				char key[32][32];
				char value[32][32];
				long  total_video_channel;
				long  total_audio_channel;
				int ret;
				char result1[256];
				int positon;
				int stream_type;
				int count, EndCount;
				int ii;
				ULONGLONG minTime, index;
				REFERENCE_TIME pts, start_pts, cur_pts;

				net_stream_header_t	stream_header;
				net_stream_t  net_stream;
				net_stream_t  net_stream_header;
				RSFrameHead* rsFrameHead;

				unsigned char* pcReadBuff;
				RecSearch2_t  r_search;
				int v_ch;
				int StartYear, StartMonth, StartDay, StartHour, StartMin;
				int EndYear, EndMonth, EndDay, EndHour, EndMin;
				RfsFrameInterface::SearchInfo ss;
				RfsFrameInterface::FrameS rsFrame;
				std::vector<RfsFrameInterface*>  rfs_interface;
				std::vector<RfsFrameInterface*>	 ::iterator it;
				std::vector<RfsFrameInterface::FrameS> frameVec/*(rfs_interface.size())*/;

				record_time2_t RecordTime;
				download_cgi_handle()
				{
					pcReadBuff = (unsigned char*)memalign(512, READ_BLOCK_LEN);
					r_search.pstart = (DateTime2*)malloc(sizeof(DateTime2));
					r_search.pend = (DateTime2*)malloc(sizeof(DateTime2));
					stream_type = RTTYPE_BIGSTREAM;
					total_audio_channel = 0;
					EndCount = 0;
					minTime = 0;
					index = -1;
				}

				~download_cgi_handle()
				{
					std::cout << " ~download_cgi_handle() " << std::endl;
					if ((char *)pcReadBuff) free((char *)pcReadBuff);
					if (r_search.pstart) free(r_search.pstart);
					if (r_search.pend) free(r_search.pend);
					for (int i = 0; i < (int)rfs_interface.size(); i++) {

						if (rfs_interface[i])
						{
							delete rfs_interface[i];
						}

					}

				}

				void handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					HL_STRAND_ENSURE(&download_cgi_handle::handler, shared_from_this(), result, conn, body);
					go(result, conn, body); 
				}
#include <boost/asio/yield.hpp>

				void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					if (!result)
					{
						return;
					}


					reenter(this)
					{
						if (conn->req.query().c_str()[0] != '?') {
							snprintf(result1, sizeof(result1), "%s", "Must be loss download param");
							conn->rep->set_content(result1, strlen(result1));
							conn->write_reply();
							return;
						}

						ret = parse_post_param(conn->req.query().c_str(), key, value);
						for (int i = 0; i < ret; i++)
						{
							if (strcmp(key[i], "Channel") == 0)
							{
								total_video_channel = str_to_long(value[i]);
							}
							else if (strcmp(key[i], "Begin") == 0)
							{
								if ((str_to_time(value[i], StartYear, StartMonth, StartDay, StartHour, StartMin)) != 0)
								{
									return;
								}
							}
							else if (strcmp(key[i], "End") == 0)
							{
								if ((str_to_time(value[i], EndYear, EndMonth, EndDay, EndHour, EndMin)) != 0)
								{
									return;
								}
							}
							else if (strcmp(key[i], "device") == 0)
							{
								if (strcmp(value[i], "MAIN") == 0) {
									stream_type = RTTYPE_BIGSTREAM;
								}
								else if (strcmp(value[i], "SUB") == 0) {
									stream_type = RTTYPE_SMALLSTREAM;
								}
								else {
									stream_type = RTTYPE_BIGSTREAM;
								}
							}
							else if (strcmp(key[i], "SafeStream") == 0)
							{
								if (strcmp(value[i], "ON") == 0)
								{

								}
							}

						}

						conn->set_data_callback(HL_STRAND_BIND(&download_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						yield conn->auth_result(true, true);

						conn->rep->set_header("Content-type", "application/octet-stream");
						conn->rep->set_content_length(0, true);
						//conn->rep.chunked = false;
						//conn->rep->to_buffers(false);
						yield conn->write_reply(HL_STRAND_BIND(&download_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

						/* Send safe header information */
						memset(&net_stream_header, 0x00, sizeof(net_stream_t));
						net_stream_header.dwSyncCode = MAKE_MAGIC_CODE('S', 'A', 'F', 'E');
						net_stream_header.cbSize = 56;
						net_stream_header.nId = 0;
						net_stream_header.nFPS = 0;
						net_stream_header.nPTS = 0;//pts;
						net_stream_header.tTime.tv_sec = 0;
						net_stream_header.nSize = 0;
						net_stream_header.nType = 0;
						net_stream_header.bAudio = 0;
						net_stream_header.bAlarm = 0;
						net_stream_header.bMotion = 0;
						net_stream_header.bLoss = 0;
						net_stream_header.bRec = 0;
						net_stream_header.bPB = 0;
						net_stream_header.bBackup = 0;
						net_stream_header.bPos1 = 0;
						net_stream_header.bPos2 = 0;
						net_stream_header.bPos3 = 0;
						net_stream_header.bPos4 = 0;
						net_stream_header.bEvent = 0;
						net_stream_header.bWatermarkEnabled = 0;
						net_stream_header.resereved_0 = 0;
						net_stream_header.nChannel = 0;
						net_stream_header.nDTS = 0;
						yield conn->write((char *)&net_stream_header, sizeof(net_stream_t), HL_STRAND_BIND(&download_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

						/* Sends the specified header information */
						memset(&stream_header, 0x00, sizeof(net_stream_header_t));
						stream_header.cbSize = htonl(sizeof(stream_header));
						stream_header.dwSyncCode = MAKE_MAGIC_CODE('P', 'D', 'V', 'R');
						stream_header.dwAudioChannel = htonl(total_audio_channel);//CVT_BE(m_tLiveStatus.nAudio);
						stream_header.dwVideoChannel = htonl(total_video_channel);//1<<0;//CVT_BE(m_tLiveStatus.nChannel);
						struct timeval transition_time;
						gettimeofday(&transition_time, NULL);  //timeval系统64位时,需转成32位
						stream_header.tStartTime.tv_sec = htonl(transition_time.tv_sec);
						stream_header.tStartTime.tv_usec = htonl(transition_time.tv_usec);
						for (int i = 0; i < 32; i++) {
							snprintf(stream_header.psCameraName[i], sizeof(stream_header.psCameraName[i]), "CAM %d", i + 1);
						}
						yield conn->write((char *)&stream_header, sizeof(stream_header), HL_STRAND_BIND(&download_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						memset(&stream_header, 0x00, sizeof(stream_header));

						//RfsFrameInterface::SearchInfo ss;
						ss.recordType = 0xFFFFFFFF;
						ss.streamType = (RTSTREAM_TYPE_E)stream_type;
						ss.startTime = RfsFrameInterface::RecordTimeS(StartYear, StartMonth, StartDay, StartHour, StartMin, 0);
						ss.endTime = RfsFrameInterface::RecordTimeS(EndYear, EndMonth, EndDay, EndHour, EndMin, 59);
						ss.picflag = 0;

						for (v_ch = 0; v_ch < pintron_http_service::iFGetDevChnNum(); v_ch++) {
							if (!((1 << v_ch) & total_video_channel)) continue;//v_ch is the real video channel
							ss.chn = v_ch;
							/*
								printf("ss.startTime:%d/%d/%d:%d:%d:%d,ch:%d\n",
											   ss.startTime.year, ss.startTime.month, ss.startTime.day,
											   ss.startTime.hour, ss.startTime.minute, ss.startTime.second,
											   ss.chn);
								printf("ss.endTime:%d/%d/%d:%d:%d:%d,ch:%d\n",
											   ss.endTime.year, ss.endTime.month, ss.endTime.day,
											   ss.endTime.hour, ss.endTime.minute, ss.endTime.second,
											   ss.chn);
							*/
							RfsFrameInterface* rfs = RfsFrameInterface::create();
							if (0 == rfs->start(ss))
							{
								rfs_interface.push_back(rfs);
								rfs->setStat(0);
							}
							else
							{
								rfs->release();
							}
						}
						if (!rfs_interface.size()) { yield return; }
						frameVec.clear();
						frameVec.resize(rfs_interface.size());

						//RfsFrameInterface::FrameS rsFrame;
						int gfret;
						while (1)
						{
							for (ii = 0; ii < (int)rfs_interface.size(); ii++)
							{
								if (!rfs_interface[ii] || frameVec[ii].pFrameHead)
								{
									continue;
								}

								gfret = rfs_interface[ii]->getFrame(rsFrame);
								if (gfret)
								{
									printf("=============get frame failed %d===========\n", gfret);
									yield return;
								}

								if (!rsFrame.pFrameHead)
								{
									EndCount++;
									if (EndCount == (int)rfs_interface.size())
									{
										//printf("--------------send the end string---------\n");
										net_stream_header.dwSyncCode = MAKE_MAGIC_CODE('S', 'E', 'N', 'D');
										net_stream_header.cbSize = 56;
										yield conn->write((char *)&net_stream_header, 56, HL_STRAND_BIND(&download_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
										/* Clear to prevent sending again */
										memset(&net_stream_header, 0x00, sizeof(net_stream_t));
									}
									delete rfs_interface[ii];
									rfs_interface[ii] = NULL;
								}

								frameVec[ii] = rsFrame;
								//printf("get:");RfsFrameInterface::printFrame(rsFrame);
							}

							minTime = 0;
							index = -1;
							for (int i = 0; i < (int)frameVec.size(); i++)
							{
								rsFrameHead = (RSFrameHead*)frameVec[i].pFrameHead;
								if (!rsFrameHead)
									continue;

								//RfsFrameInterface::printFrame(frameVec[i]);
								if (!minTime || rsFrameHead->Time <= minTime)
								{
									minTime = rsFrameHead->Time;
									index = i;
								}
							}

							if (index == (ULONGLONG)-1)
							{
								printf("================func:%s, line:%d\n", __func__, __LINE__);
								yield return;
							}

							rsFrame = frameVec[index];
							rsFrameHead = (RSFrameHead*)frameVec[index].pFrameHead;
							frameVec[index].pFrameHead = NULL;
							memcpy((char *)pcReadBuff, rsFrame.pData, rsFrameHead->FrameSize);
							if (rsFrameHead->FrameType != RSAFrame) {
								pts = rsFrameHead->Time / 1000 * 90;
							}
							else {
								pts = rsFrameHead->Time / 1000 * 8;
							}
							net_stream.cbSize = (rsFrameHead->FrameSize + sizeof(net_stream));
							if (rsFrameHead->EncodeType == RSVideoEncodeH264 || rsFrameHead->EncodeType == RSVideoH264FFMPEG) {// h264
								net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', 'P');
							}
							else if ((rsFrameHead->EncodeType == RSVideoEncodeH265) || (rsFrameHead->EncodeType == RSVideoH265FFMPEG)) {
								net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', '5');
							}
							else {
								net_stream.dwSyncCode = MAKE_MAGIC_CODE('H', '2', '6', 'P');
								//std::cout<<"[PT] Warning:encodetype=" << rsFrameHead->EncodeType << " set to Default H264------------------"<<std::endl;
								printf("[%s][%d] Warning: chn%d encodetype=%d, set to Ddfault type H264-------------------------\n", __func__, __LINE__, rsFrameHead->Channel, rsFrameHead->EncodeType);
							}

							net_stream.nId = count;
							net_stream.nFPS = rsFrameHead->VideoHead.FrameRate;
							net_stream.nPTS = pts;//pts;
							//TODO
							//gettimeofday(&net_stream.tTime, NULL);
							net_stream.tTime.tv_sec = (TIME_T)(rsFrameHead->Time / 1000000);
							net_stream.tTime.tv_usec = (TIME_T)(rsFrameHead->Time % 1000000); // 180907add:usec,startpts,curpts,dts,pts
							if (start_pts == 0)
							{
								start_pts = TIMEVAL_TO_REFTIME(net_stream.tTime);
							}
							cur_pts = (TIMEVAL_TO_REFTIME(net_stream.tTime)) - start_pts; /* calc pts difference of stream */
							net_stream.nDTS = 0;
							net_stream.nPTS = cur_pts;

							net_stream.nSize = rsFrameHead->FrameSize;

							net_stream.bAudio = 0;
							if (rsFrameHead->FrameType == RSIFrame) {
								net_stream.nType = 0;
								//std::cout << "I frame" <<std::endl;
							}
							else if (rsFrameHead->FrameType == RSPFrame) {
								//std::cout << "P frame" <<std::endl;
								net_stream.nType = 2;
							}
							else if (rsFrameHead->FrameType == RSAFrame) {
								net_stream.nType = 3;
								net_stream.bAudio = 1;
								net_stream.dwSyncCode = 0;
								net_stream.nSize -= 4;
								net_stream.cbSize -= 4;

								//printf("pb encodetype:%d\n", rsFrameHead->EncodeType);
								if (rsFrameHead->EncodeType == 0x01)
								{
									//std::cout << "audio data:"<< rsFrameHead->EncodeType <<std::endl;
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('M', 'P', '4', 'A');
								}
								else if (rsFrameHead->EncodeType == 0x04)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', 'I', 'M', 'A');
								}
								else if (rsFrameHead->EncodeType == 0x05)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', '7', '2', '3');
								}
								else if (rsFrameHead->EncodeType == 0x06)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('G', '7', '2', '1');
								}
								else if (rsFrameHead->EncodeType == 0x23)
								{
									net_stream.dwSyncCode = MAKE_MAGIC_CODE('A', 'P', 'C', 'M');
								}
								//std::cout << "audio data " <<std::endl;
							}
							else {
								std::cout << "unkown frame!" << std::endl;
							}
							net_stream.bAlarm = 0;
							net_stream.bMotion = 0;
							net_stream.bLoss = 0;
							net_stream.bRec = 0;
							net_stream.bPB = 0;
							net_stream.bBackup = 0;
							net_stream.bPos1 = 0;
							net_stream.bPos2 = 0;
							net_stream.bPos3 = 0;
							net_stream.bPos4 = 0;
							net_stream.bEvent = 0;
							net_stream.bWatermarkEnabled = 0;
							net_stream.resereved_0 = 0;
							net_stream.nChannel = rsFrameHead->Channel;
							net_stream.nDTS = pts;

							yield conn->write((char *)&net_stream, sizeof(net_stream), HL_STRAND_BIND(&download_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							if (rsFrameHead->FrameType == RSAFrame)
								yield conn->write((char *)pcReadBuff + 4, rsFrameHead->FrameSize - 4, HL_STRAND_BIND(&download_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							else
								yield conn->write((char *)pcReadBuff, rsFrameHead->FrameSize, HL_STRAND_BIND(&download_cgi_handle::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							count++;
						} // end of while
					} // end of reenter
				}//end go
#include <boost/asio/unyield.hpp>
			};

			inline void msg_download_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				boost::make_shared<download_cgi_handle>()->handler(result, conn, body);
			}

			inline void code_cgi_handle(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				//TODO 
				//char code[65] = { 0 };

				if (!UserAuthor_pt(result, conn, body))
					return;

				// GetUniqId(code);
				std::string uuid;

				//conn->rep->set_content(code,uuid.size());
				conn->rep->set_content(uuid.c_str(), uuid.size());
				conn->write_reply();
			}

			inline void getcode_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				code_cgi_handle(result, conn, body);
			}

			inline void account_cgi_handle(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				//TODO
				char str[128] = { 0 };
				char passwd[32] = { 0 };
				//char user[] = "admin";

				std::string AuthorizationValue = conn->req.get_header_value("Authorization");
				if (AuthorizationValue.empty())
				{
					std::cout << __func__ << __LINE__ << "!!!!!!AuthorizationValue" << std::endl;
					conn->rep->set_code(conn->rep->unauthorized);
					conn->write_reply();
					return;
				}

				std::string user;
				int tmp = AuthorizationValue.find("username");
				if (tmp)
				{
					tmp = AuthorizationValue.find("\"", tmp);
					if (tmp)
					{
						int tmp2 = AuthorizationValue.find("\"", tmp + 1);
						if (tmp2 && tmp2 > tmp)
						{
							user = std::string(AuthorizationValue.c_str() + tmp + 1, tmp2 - tmp - 1);
						}
					}
				}

				if (user.empty() || -1 == iFGetUserInfo(user.c_str(), passwd)) {
					conn->rep->set_code(conn->rep->forbidden); // user error or passwd error!
					conn->write_reply();
					return;
				}
				snprintf(str, sizeof(str), "{\"User\": \"%s\", \"Password\":\"%s\"}", user.c_str(), passwd);
				conn->rep->set_content(str, strlen(str));
				conn->write_reply();
			}

			inline void getaccount_cgi_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				std::cout << "getaccount_cgi_handler" << std::endl;
				account_cgi_handle(result, conn, body);
			}

		}

		inline void register_pintron_service(bool is_internal)
		{
			HttpFunSwitch_t hfs;
			HttpFunctionSwitch(hfs);
			if (hfs.pintron_protocol == 1)
			{
				std::cout << "register_pintron_service2 " << std::endl;
				detail::pintron_ssdp();
				register_request_handler("/info.cgi", HL_STRAND_BIND(detail::msg_info_cgi_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
				register_request_handler("/status.cgi", HL_STRAND_BIND(detail::msg_status_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
				register_request_handler("/monitor.cgi", HL_STRAND_BIND(detail::msg_monitor_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10);
				register_request_handler("/playback.cgi", HL_STRAND_BIND(detail::msg_playback_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10);
				register_request_handler("/download.cgi", HL_STRAND_BIND(detail::msg_download_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10);
				register_request_handler("/ptz.cgi", HL_STRAND_BIND(detail::msg_ptz_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
				register_request_handler("/search.cgi", HL_STRAND_BIND(detail::msg_search_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
				register_request_handler("/log.cgi", HL_STRAND_BIND(detail::msg_log_cgi_handler2,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
				register_request_handler("/control.cgi", HL_STRAND_BIND(detail::msg_recordcontrol_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10);
				register_request_handler("/alarmout.cgi", HL_STRAND_BIND(detail::msg_iocontrol_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
				register_request_handler("/getdynamiccode.cgi", HL_STRAND_BIND(detail::getcode_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
				register_request_handler("/getdaccount.cgi", HL_STRAND_BIND(detail::getaccount_cgi_handler,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
			}
		}
	}
}

