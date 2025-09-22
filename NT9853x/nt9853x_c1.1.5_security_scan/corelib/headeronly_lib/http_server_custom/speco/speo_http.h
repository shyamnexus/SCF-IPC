#pragma once

#include <hl/http/server.h>
#include <web/common/digest_server.h>
#include <web/common/api_param.h>

#define SPEO_DBG(...)  HTTP_DBG("speo", ##__VA_ARGS__)

namespace hl
{
	namespace http_server_custom
	{
		typedef struct
		{
			std::string paramKey;
			std::string value;
		}speco_ParamPair_t;

		typedef struct _speco_common_buff_s
		{
			const char* ps8Buff;
			int s32Size;
		}SpecoCommonBuff_S;

		typedef enum
		{
			SRT_NONE,
			SRT_STRING,
			SRT_COMMBUFF,
			SRT_BUTTON,
		}SpecoReplyType_E;

		///////////////////////////////////////////////////////////////////////////////////
		class SpecoMsgInfo
		{
		public:
			SpecoMsgInfo(std::vector<speco_ParamPair_t>& pt, std::string& MsgType);
			template<class T>
			bool Get_Param_Value(const char* name, T& value);

			void insert(const char* key);
			void insert(const char** buf, int size);
			void insert(const web::header_fields::header* head);
			void insert(const char* key, const char* value, const char* endstr = "\n");
			void insert(const char* key, int& value, const char* endstr = "\n");
			void insert(const char* key, unsigned long long& value, const char* endstr = "\n");
			void insert(const char* key, bool& value, const char* endstr = "\n");
			std::string _MsgType;
			std::string _outbuf;
			web::header_fields _h;
			SpecoCommonBuff_S _commbuf;
			SpecoReplyType_E _type;
		private:
			std::vector<speco_ParamPair_t> _pt;
		};

		boost::shared_ptr<void> inialarm_intf(std::function<void(char*, int)> cb);
		void getalarm_intf(const boost::shared_ptr<void>& sv);
		void stop_alarm_intf(const boost::shared_ptr<void>& sv);
		void SpecoMsgConfig(SpecoMsgInfo* info);
		///////////////////////////////////////////////////////////////////////////////////

		namespace speco
		{
			inline void ParseParamPair(std::vector <speco_ParamPair_t>& pm, const char* req)
			{
				speco_ParamPair_t tmp;
				bool pflag = true, vflag = false;
				if (req == NULL)
					return;
				if (*req == '?')
					req++;
				while (*req)
				{
					switch (*req)
					{
						do
						{
					default:
						if (*req == '=' || *req == '&' || *req == '\0')
						{
							if (*req == '&' || *req == '\0')
							{
								pm.push_back(tmp);
								tmp.paramKey.clear();
								tmp.value.clear();
							}
							break;
						}
						if (pflag)
							tmp.paramKey += *req;
						if (vflag)
							tmp.value += *req;
						continue;
					case '&':
						pflag = true;
						vflag = false;
						continue;
					case '=':
						pflag = false;
						vflag = true;
						continue;
						} while (*(req++));
					}
				}
			}
			inline SpecoMsgInfo ParseSpecoMsg(const hl::http::server::connection_ptr& conn)
			{
				std::string MsgType;
				std::vector<speco_ParamPair_t> pt;
				ParseParamPair(pt, conn->req.query().c_str());
				SPEO_DBG("query=%s\n", conn->req.query().c_str());
				if (conn->req.path().find("/config.cgi") != std::string::npos)
				{
					if (pt.size() > 0)
					{
						if (pt[0].value == "get")
							MsgType = "GetConfiguration";
						else if (pt[0].value == "set")
							MsgType = "SetConfiguration";
					}
				}
				else if (conn->req.path().find("/setup.cgi") != std::string::npos)
				{
					if (pt.size() > 0)
					{
						if (pt[0].paramKey == "motion.htm")
						{
							MsgType = "SetMotionConfiguration";
							pt.clear();
							conn->req.content_type().push_back('\0');
							ParseParamPair(pt, conn->req.content_type().c_str());
							SPEO_DBG("content=%s\n", conn->req.content_type().c_str());

						}
					}
				}
				else if (conn->req.path().find("/device.cgi") != std::string::npos)
				{

					//DBG_HTTP_PRINT(HLEVE_DBG, " ptsize= %d\n", pt.size());
					if (pt.size() == 2)
					{
						if (pt[0].paramKey == "mode" && pt[0].value == "status" && pt[1].paramKey == "target" && pt[1].value == "sensor")
						{
							MsgType = "GetSensorStatus";
						}
						else if (pt[0].paramKey == "mode" && pt[0].value == "monitor" && pt[1].paramKey == "target" && pt[1].value == "sensor")
						{

							MsgType = "GetSensorMonitor";
						}
					}
				}
				else if (conn->req.path().find("/GetMotionSetupInfo") != std::string::npos)
				{
					MsgType = "GetMotionRegion";
				}
				else if (conn->req.path().find("/MotionSetupCh_Res") != std::string::npos)
				{
					MsgType = "MotionSetupCh_Res";
				}
				else if (conn->req.path().find("/MotionSetupMB_Size") != std::string::npos)
				{
					MsgType = "MotionSetupMB_Size";
				}
				else if (conn->req.path().find("/ptz.cgi") != std::string::npos)
				{
					MsgType = "PTZConfiguration";
				}
				else if (conn->req.path().find("/storage.cgi") != std::string::npos)
				{
					SPEO_DBG("ptsize=%zu\n", pt.size());

					if (pt.size() > 1)
					{
						if (pt[1].paramKey == "AdminSession" && pt[1].value.empty())
						{
							SPEO_DBG("ptkey=%s\n", pt[1].paramKey.c_str());
							MsgType = "GetAdminSessionId";
						}
					}
					if (pt.size() >= 3)
					{
						SPEO_DBG("ptkey=%s\n", pt[1].paramKey.c_str());
						MsgType = "storageOk";
					}
				}
				else if (conn->req.path().find("/base_url") != std::string::npos)
				{
					MsgType = "PTZConfiguration";
				}

				if (MsgType.empty())
					conn->rep->set_code(conn->rep->not_found);
				SpecoMsgInfo info(pt, MsgType);
				return info;
			}
			inline void SpecoAPIHandler(const hl::http::server::connection_ptr& conn)
			{
				SpecoMsgInfo info = ParseSpecoMsg(conn);

				SpecoMsgConfig(&info);
				conn->rep->set_content_type("text/html");
				conn->rep->set_content(info._outbuf.c_str(), info._outbuf.size());
				conn->write_reply();
			}
			inline void speco_API_handler(const hl::http::server::connection_ptr& conn)
			{
				HL_STRAND_BIND(&SpecoAPIHandler, conn);
			}

		}


		inline void register_speco_service(bool is_internal)
		{
			register_request_handler("/device.cgi", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);

			register_request_handler("/storage.cgi", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);
			register_request_handler("/config.cgi", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);
			register_request_handler("/setup.cgi", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);
			register_request_handler("/ptz.cgi", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);
			register_request_handler("/GetMotionSetupInfo", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);
			register_request_handler("/MotionSetupCh_Res", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);
			register_request_handler("/MotionSetupMB_Size", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);
			register_request_handler("/base_url", HL_STRAND_BIND(speco::speco_API_handler, std::placeholders::_1), is_internal, 1024 * 10);

		}
	}
}
