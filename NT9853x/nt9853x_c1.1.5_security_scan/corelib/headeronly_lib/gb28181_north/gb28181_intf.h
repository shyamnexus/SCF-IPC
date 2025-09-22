#pragma once
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <boost/smart_ptr/shared_ptr.hpp>
#include <boost/format.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/asio/coroutine.hpp>
#include <hl/mutex.h>
#include <hl/crypto/hex.h>
#include "hl/crypto/aes_256_gcm.h"
#include <hl/strand.h>
#include <hl/json.h>
#include <hl/acceptor.h>
#include <boost/container/map.hpp>
#include <boost/assert.hpp>
#include <set>
#include "rs_buffer/rs_buffer.h"
#include <rs_common/rfsframe.h>
#if defined(NVR_GB28181)
#include "alarm_list.h"
#else
#include "alarmlist.h"
#endif

#include "recordthread.h"
#include <thread>
#include "iconv.h"
#include <rs_common/net_interface.h>
#include "gb28181_interface.h"



#define GB28181_PRINT(pszModeName, pszFmt, ...) \
	do {\
		fprintf(stderr,"[%s][%s] line[%d] " pszFmt,pszModeName, __func__, __LINE__,  ##__VA_ARGS__);\
		fflush(stderr);\
	}while(0)


#define DBG_GB28181 2
#define DBG_GB28181_ERR 1
#define DBG_GB28181_DBG 6
#define DBG_GB28181_INFO 4
#define DBG_GB28181_NO 7


#if (DBG_GB28181 == 0)
#define GB28181_DBG_PRINT(u32Level,pszFmt, ...)
#else
#define GB28181_DBG_PRINT(u32Level, pszFmt, ...)     \
	    do  \
    {   \
		        if (DBG_GB28181 >= u32Level)  \
		        {   \
					            GB28181_PRINT("GB28181_NORTH",pszFmt,##__VA_ARGS__);   \
					        }   \
		    }   \
    while(0)
#endif
namespace gb28181_north
{
	typedef enum
	{
		E_max_sip_header_len = 1024,
		E_max_rtp_len = 1600,
		E_max_sip_request_len = 2048,
	}max_len_e;

	typedef enum
	{
		E_msg_sip_register = 0,
		E_msg_sip_keepalive = 1,
		E_msg_sip_invite = 2,
		E_msg_sip_message,
		E_msg_sip_respon,
		E_msg_sip_subscribe,
		E_msg_sip_notify,
		E_msg_sip_notify_message,
		E_msg_sip_INFO,
		E_msg_sip_ACK,
		E_msg_sip_BYE,
		E_msg_sip_unkonw,
	}msg_type_e;

	enum server_command_e
	{
		e_query_device_info = 0,
		e_query_device_status,
		e_query_preset,
		e_query_record_info,
		e_query_catalog,
		e_query_device_config,
		e_query_alarm,
		e_query_mobile_position,

		e_crtl_devcrtl_ptz,
		e_crtl_devcrtl_teleboot,
		e_crtl_devcrtl_record,
		e_crtl_devcrtl_guard,
		e_crtl_devcrtl_reset_alarm,
		e_crtl_devcrtl_send_I_frame,
		e_crtl_devcrtl_drag_zoomIn,
		e_crtl_devcrtl_drag_zoomOut,
		e_crtl_devcrtl_home_position,
		e_crtl_devconfig,
	};
	enum sip_resp_code_e
	{
		e_resp_ok = 200,
		e_resp_bad_request = 400,
		e_resp_forbidden = 403,
		e_resp_tmp_unavailable = 480,
		e_resp_busy_here = 486,
		e_resp_not_accept = 488,
		e_resp_not_implemented = 501,
		e_resp_serv_unavailable = 503,
		e_resp_ack = 1234,
	};
	enum status
	{
		e_register_success = 1,       
		e_network_error = 2,       
		e_password_deviceId_error,  
		e_GB28181_close,            
		e_GB28181_open,             
	};
	typedef struct
	{
		std::string realm;
		std::string nonce;
		std::string opaque;
		std::string algorith;
	}algorithm_info;

	typedef struct
	{
		msg_type_e msg_type;
		std::string frist_line;
		std::string via;
		std::string call_id;
		std::string statu_code;
		std::string from;
		std::string to;
		std::string subject;
		std::string expires;
		std::string content_length;
		std::string seq;
		std::string seq_type;
		std::string contact_id;
		std::string contact_host;
		std::string contact_port;
		std::vector<algorithm_info> ainfo;
		std::string date_time;
		std::string event;

	} sip_head;

	template <typename Target, typename Source>
	inline bool my_lexical_cast(const Source &s, Target &t)
	{
		try
		{
			t = boost::lexical_cast<Target>(s);
		}
		catch (const boost::bad_lexical_cast &e)
		{
			return false;
		}
		return true;
	}

	template <typename tResult, typename tSource>
	inline bool get_xml_value(const boost::property_tree::ptree &pr, tResult &res, const tSource &src, bool pt = true)
	{
		try
		{
			res = pr.get<tResult>(src);
		}
		catch (std::exception&)
		{
			if(pt)
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
			return false;
		}
		return true;
	}

	inline void utf8_to_gb2312(char* inUtf8, std::string &gb2312out)
	{
		iconv_t cd = iconv_open("gb2312", "utf-8");
		if (cd == (iconv_t)-1)
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv open failed errno=%d\n", errno);
			return;
		}
		char outBuf[512] = {0};
		char *pSIn = inUtf8;
		char *pSOut = outBuf;
		size_t inLeft = strlen(inUtf8);
		size_t outLeft = sizeof(outBuf);
		int ret = iconv(cd, &pSIn, &inLeft, &pSOut, &outLeft);
		if (ret == -1)
		{
			if (errno == E2BIG)
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv failed errno=%d\n", errno);
			else if (errno == EILSEQ)
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv failed errno=%d\n", errno);
			else if (errno == EINVAL)
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv failed errno=%d\n", errno);
			else
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv failed errno=%d\n", errno);
			iconv_close(cd);
			return;
		}
		if(outLeft > sizeof(outBuf) )
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "inlen=%d, the utf8's outLeft(%d) > 512 !\n", inLeft, outLeft);
			outLeft = 511;
		}
		if(outLeft == 512)
			outLeft = 511;
		outBuf[outLeft] = '\0';
		gb2312out = outBuf;
		iconv_close(cd);
	}
	
	inline void gb2312_to_utf8( char* ingb2312, std::string &utf8out)
	{
		iconv_t cd = iconv_open("utf-8","gb2312");
		if (cd == (iconv_t)-1)
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv open failed errno=%d\n", errno);
			return;
		}
		char outBuf[512] = { 0 };
		char *pSIn = ingb2312;
		char *pSOut = outBuf;
		size_t inLeft = strlen(ingb2312);
		size_t outLeft = sizeof(outBuf);
		int ret = iconv(cd, &pSIn, &inLeft, &pSOut, &outLeft);
		if (ret == -1)
		{
			if (errno == E2BIG)
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv failed errno=%d\n", errno);
			else if (errno == EILSEQ)
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv failed errno=%d\n", errno);
			else if (errno == EINVAL)
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv failed errno=%d\n", errno);
			else
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "iconv failed errno=%d\n", errno);
			iconv_close(cd);
			return;
		}
		if (outLeft > sizeof(outBuf))
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "inlen=%d, the utf8's outLeft(%d) > 512 !\n", inLeft, outLeft);
			outLeft = 511;
		}
		if (outLeft == 512)
			outLeft = 511;
		outBuf[outLeft] = '\0';
		utf8out = outBuf;
		iconv_close(cd);
	}

	inline void get_random(int len, std::string &out)
	{
		boost::container::vector<unsigned char> ctmp(len, 0);
		out = hl::crypto::hex::encode(ctmp);
	}


	inline int TimeZoneChange(int tz)
	{
		unsigned int ret = 0;

		if (0 == tz)
			ret = -(12 * 60 * 60);
		else if (1 == tz)
			ret = -(11 * 60 * 60);
		else if (2 == tz)
			ret = -(10 * 60 * 60);
		else if (3 == tz)
			ret = -(9 * 60 * 60);
		else if (4 == tz)
			ret = -(8 * 60 * 60);
		else if (5 == tz)
			ret = -(7 * 60 * 60);
		else if (6 == tz)
			ret = -(6 * 60 * 60);
		else if (7 == tz)
			ret = -(5 * 60 * 60);
		else if (8 == tz)
			ret = -((4 * 60 + 30) * 60);
		else if (9 == tz)
			ret = -(4 * 60 * 60);
		else if (10 == tz)
			ret = -((3 * 60 + 30) * 60);
		else if (11 == tz)
			ret = -(3 * 60 * 60);
		else if (12 == tz)
			ret = -(2 * 60 * 60);
		else if (13 == tz)
			ret = -(1 * 60 * 60);
		else if (14 == tz)
			ret = 0;
		else if (15 == tz)
			ret = 1 * 60 * 60;
		else if (16 == tz)
			ret = 2 * 60 * 60;
		else if (17 == tz)
			ret = 3 * 60 * 60;
		else if (18 == tz)
			ret = (3 * 60 + 30) * 60;
		else if (19 == tz)
			ret = 4 * 60 * 60;
		else if (20 == tz)
			ret = (4 * 60 + 30) * 60;
		else if (21 == tz)
			ret = 5 * 60 * 60;
		else if (22 == tz)
			ret = (5 * 60 + 30) * 60;
		else if (23 == tz)
			ret = (5 * 60 + 45) * 60;
		else if (24 == tz)
			ret = 6 * 60 * 60;
		else if (25 == tz)
			ret = (6 * 60 + 30) * 60;
		else if (26 == tz)
			ret = 7 * 60 * 60;
		else if (27 == tz)
			ret = 8 * 60 * 60;
		else if (28 == tz)
			ret = 9 * 60 * 60;
		else if (29 == tz)
			ret = (9 * 60 + 30) * 60;
		else if (30 == tz)
			ret = 10 * 60 * 60;
		else if (31 == tz)
			ret = 11 * 60 * 60;
		else if (32 == tz)
			ret = 12 * 60 * 60;
		else if (33 == tz)
			ret = 13 * 60 * 60;
		return ret;
	}

	inline std::string get_resolution(int w, int h)
	{
		GB28181_DBG_PRINT(DBG_GB28181_INFO, "w=%d, h=%d\n", w, h);
		if (w >= 176 && h <= 144)
		{
			return "1";
		}
		if (w >= 352 && h <= 288)
		{
			return "2";
		}
		if (w >= 704 && h <= 576)
		{
			return "3";
		}
		if (w >= 720 && h <= 576)
		{
			return "4";
		}

		if (w >= 1080 && h <= 720)
		{
			return "5";

		}
		if (w >= 1920 && h <= 1080)
		{
			return "6";
		}
		return "3";
	}
	
	struct dualk_id_s
	{
		std::string src_id;
		std::string tart_id;
		std::string call_id;
		int dualk_ch;
		unsigned short dualk_port;
		dualk_id_s()
		{
			dualk_ch = -1;
			dualk_port = 55553;
		}
	};

	struct cb_info
	{
		bool need_send_ok;
		int sip_resp_code;
		msg_type_e msg_type;
		bool use_tcp;
		bool is_dualk;
		bool alarm_notify;
		bool MediaStatu_flag;
		dualk_id_s dualk_id;
		std::string subscribe_event;
		std::string subscribe_callId;
		std::string from_tag;
		std::string to_tag;
		std::string record_callId;
		typedef hl::strand::callback<void()> cb_func;
		cb_func _cb;
		unsigned int notify_catalog_seq;
		cb_info()
		{
			alarm_notify = false;
			need_send_ok = false;
			sip_resp_code = 0;
			msg_type = E_msg_sip_unkonw;
			use_tcp = false;
			is_dualk = false;
			notify_catalog_seq = 0;
			MediaStatu_flag = false;
		}
	};

	typedef hl::strand::callback<void(const boost::shared_ptr<std::string> respon_body, boost::shared_ptr<cb_info> cbprt)> msg_respon_func;

	namespace __detail
	{
		namespace pt = boost::property_tree;
		class audio_id
		{
		public:
			hl::mutex _mut_vid;
			std::map< int, std::string > _vid;

			static audio_id &instance()
			{
				static audio_id st;
				return st;
			}
		};

		
		class IFrame
		{		
			boost::container::map<std::string, bool> _Finfo;
			hl::mutex _mut_IFrame;
						
		public:
		
			bool backplay_flag ;
			int backplay_streamtype ;

			IFrame()
			{
				backplay_flag = false;
				backplay_streamtype = 0;
			}
			
			void insert_IFrame(const std::string &ch_id, const bool &flag)
			{
				hl::mutex::scoped_lock lock(_mut_IFrame);
				BOOST_AUTO(it, _Finfo.find(ch_id));
				if (it != _Finfo.end())
					it->second = flag;
				else
					_Finfo.insert(std::pair<std::string, bool >(ch_id, flag));
			}

			void erase_IFrame(const std::string &ch_id)
			{
				hl::mutex::scoped_lock lock(_mut_IFrame);
				BOOST_AUTO(it, _Finfo.find(ch_id));
				if (it == _Finfo.end())
					return;
				_Finfo.erase(it);
			}

			bool get_IFrame(const std::string &ch_id)
			{				
				hl::mutex::scoped_lock lock(_mut_IFrame);
				BOOST_AUTO(it, _Finfo.find(ch_id));
				if (it != _Finfo.end())
					return it->second;
				else
					return false;
			}

			static IFrame &instance()
			{
				static IFrame st;
				return st;
			}

		};
		inline void handle_device_status(const boost::property_tree::ptree &pr, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param(); 
			gb28181_interface::datetime_gb_s RtcDateTime = gb28181_interface::get_device_time();
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");
			int sn;
			std::string dev_id;
			try
			{
				sn = pr.get<int>("Query.SN");
				dev_id = pr.get<std::string>("Query.DeviceID");
			}
			catch (std::exception&)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
				return;
			}
			pt::ptree ptroot;

			pt::ptree &tree = ptroot.add_child("Response", pt::ptree());

			tree.put("CmdType", "DeviceStatus");
			tree.put("SN", sn);
			tree.put("DeviceID", gb_config.device_id);
			tree.put("Result", "OK");

			tree.put("Online", "ONLINE");
			tree.put("Status", "OK");
			std::string tm = boost::str(boost::format("%04d-%02d-%02dT%02d:%02d:%02d")
				%(int)(RtcDateTime.year+2000) % (int)RtcDateTime.month % (int)RtcDateTime.day
				% (int)RtcDateTime.hour % (int)RtcDateTime.minute % (int)RtcDateTime.second);
			tree.put("DeviceTime", tm);
			std::ostringstream ostr;
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

			pt::write_xml(ostr, ptroot, xs);
			std::string out_str;
			out_str = ostr.str();
			boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = true;
			cbptr->sip_resp_code = e_resp_ok;

			resp_cb(s, cbptr);
		}
		inline void handle_device_info(const boost::property_tree::ptree &pr, msg_respon_func resp_cb)
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			char deviceType[36] = {0};
			char firmware[32] = {0};
			char manufacturer[32] = {0};
			gb28181_interface::get_device_type_firmware(deviceType, firmware);
			gb28181_interface::Get_Manufacturer(manufacturer,true, 0);
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "the deviceType = %s, firmware = %s，manufacturer = %s\n",deviceType, firmware, manufacturer);


			int sn;
			std::string dev_id;
			try
			{
				sn = pr.get<int>("Query.SN");
				dev_id = pr.get<std::string>("Query.DeviceID");
			}
			catch (std::exception&)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
				return;
			}

			pt::ptree ptroot;

			pt::ptree &tree = ptroot.add_child("Response", pt::ptree());

			tree.put("CmdType", "DeviceInfo");
			tree.put("SN", sn);
			tree.put("DeviceID", gb_config.device_id);
			std::string chnName;
			utf8_to_gb2312(gb_config.dev_name, chnName);
			tree.put("DeviceName", chnName);

			tree.put("Result", "OK");
			tree.put("Manufacturer", manufacturer);
			tree.put("Model", deviceType);
			tree.put("Firmware", firmware);
			tree.put("MaxCamera", gb28181_interface::get_device_channel_num());
			tree.put("MaxAlarm", gb28181_interface::get_device_channel_num());
			//tree.put("Channel",1);
			std::ostringstream ostr;
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

			pt::write_xml(ostr, ptroot, xs);
			std::string out_str;
			out_str = ostr.str();
			boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = true;
			cbptr->sip_resp_code = e_resp_ok;
			resp_cb(s,cbptr);
		}

		inline void create_camer_tree(pt::ptree &ptroot, int sumNum, int sn, int ch, const std::string &id, const std::string &mode)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();

			pt::ptree &tree = ptroot.add_child("Response", pt::ptree());

			tree.put("CmdType", "Catalog");
			tree.put("SN", sn);
			tree.put("DeviceID", gb_config.device_id);
			tree.put("SumNum", sumNum);

			if (sumNum == 0)
				return;
			pt::ptree &dlist = tree.add_child("DeviceList", pt::ptree());
			dlist.put("<xmlattr>.Num", 1);
			pt::ptree &subtree = dlist.add_child("Item", pt::ptree());
			std::string chnName;
			char manufacturer[32] = {0};			
			gb28181_interface::Get_Manufacturer(manufacturer, false, ch);
			char getchnName[64] = { 0 };
			gb28181_interface::get_device_chn_name(ch, getchnName);
			utf8_to_gb2312(getchnName, chnName);
			subtree.put("DeviceID", id);
			subtree.put("Name", chnName);
			GB28181_DBG_PRINT(DBG_GB28181_DBG, "get ch=%d chname=%s, gb2312chname=%s, manufacturer = %s \n", ch, getchnName, chnName.c_str(), manufacturer);

			subtree.put("Manufacturer", manufacturer);
			subtree.put("Model", mode);
			subtree.put("Owner","Owner");
			subtree.put("CivilCode", "CivilCode");
			char chn_IpAddr[64] = {0};
			gb28181_interface::get_channel_addr(ch, chn_IpAddr);
			subtree.put("Address", chn_IpAddr);
			subtree.put("Parental", 0);
			subtree.put("ParentID", gb_config.device_id);

			subtree.put("SafetyWay", 0);
			subtree.put("RegisterWay", 1);
			subtree.put("Secrecy", 0);
			gb28181_interface::ChnStatus_gb28181_e chnSt;
			chnSt = gb28181_interface::get_channel_state(ch);

			if (chnSt == gb28181_interface::CHN_ONLINE)
				subtree.put("Status", "ON");
			else
				subtree.put("Status", "OFF");
			char Longitude[16] = {0};
			char Latitude[16] = {0};
			gb28181_interface::GetLongandLatitude(ch, Longitude, Latitude, false);
 			subtree.put("Longitude", Longitude);
			subtree.put("Latitude", Latitude);
			if (mode == "Camera")
			{
				pt::ptree &infotree = subtree.add_child("Info", pt::ptree());
				int camerStyle = gb28181_interface::get_cameraStyle(ch);
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "the camerStyle = %d \n",camerStyle);
				infotree.put("PTZType", camerStyle);
			}
		}

		void creat_record_item(boost::property_tree::ptree &pte, const gb28181_interface::output_event_gb_t &et, int ch, const std::string chid, const std::string &type, short streamType)
		{
			pt::ptree &itm = pte.add_child("Item", pt::ptree());
			itm.put("DeviceID", chid);
			char getchnName[64] = { 0 };
			gb28181_interface::get_device_chn_name(ch, getchnName);
			std::string chnName;
			utf8_to_gb2312(getchnName, chnName);
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "get ch=%d chname=%s, gb2312chname=%s, filesize = %d\n", ch, getchnName, chnName.c_str(), et.file_size);

			itm.put("Name", chnName);
			//itm.put("FilePath", "0000");
			//itm.put("Address", "0000");
			const std::string &st = boost::str(boost::format("%04d-%02d-%02dT%02d:%02d:%02d")
				%(et.start_time.year+2000) % (int)et.start_time.month  % (int)et.start_time.day 
				% (int)et.start_time.hour  % (int)et.start_time.minute  % (int)et.start_time.second);
			itm.put("StartTime",st);
			const std::string &em = boost::str(boost::format("%04d-%02d-%02dT%02d:%02d:%02d")
				% (int)(et.end_time.year + 2000) % (int)et.end_time.month  % (int)et.end_time.day
				% (int)et.end_time.hour  % (int)et.end_time.minute  % (int)et.end_time.second);
			itm.put("EndTime", em);
			itm.put("Secrecy",0);
			itm.put("Type", type);
			itm.put("StreamNumber", streamType);
			itm.put("FileSize",et.file_size);
		}

		inline void handle_record_info(const boost::property_tree::ptree &pr, msg_respon_func resp_cb,sip_head &shead)
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();

			int sn;
			std::string dev_id, stime, etime, rdtype;
			short StreamType = -1;
			bool StreamType_flag = false;
			int fid_flag = 0;
			
			if (!get_xml_value(pr, rdtype,"Query.Type"))
			{
				rdtype = "all";
			}
			
			try
			{
				sn = pr.get<int>("Query.SN");
				dev_id = pr.get<std::string>("Query.DeviceID");
				stime = pr.get<std::string>("Query.StartTime");
				etime = pr.get<std::string>("Query.EndTime");
			}
			catch (std::exception&)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
				return;
			}
			if(!get_xml_value(pr, StreamType, "Query.StreamNumber") )	
			{
				StreamType_flag = true;
			}
			else
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get the StreamNumber of record's xml value OK! \n");

			for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
			{
				std::string tmpstr = gb_config.channel_nvr_id[i];
				if (tmpstr == dev_id)
				{
					gb28181_interface::FSM_SEARCH_TYPE_GB_S stSearchType;
					if (EOK != memset_s(&stSearchType, sizeof(stSearchType), 0, sizeof(stSearchType)))
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "memset_s error!\n");
					int arrNum = i / 8;
					int bitNum = i % 8;
					SET_BIT(&stSearchType.channelbit[arrNum], bitNum);
					if(StreamType_flag)
						stSearchType.streamType = gb_config.streamtype;
					else
						stSearchType.streamType = StreamType;
					if (!stime.empty() && !etime.empty())
					{
						struct tm st, et;
						if (strptime(stime.c_str(), "%Y-%m-%dT%H:%M:%S", &st))
						{
							stSearchType.stStart.year = st.tm_year -100;
							stSearchType.stStart.month = st.tm_mon + 1;
							stSearchType.stStart.day = st.tm_mday;
							stSearchType.stStart.hour = st.tm_hour;
							stSearchType.stStart.minute = st.tm_min;
							stSearchType.stStart.second = st.tm_sec;
						}
						if (strptime(etime.c_str(), "%Y-%m-%dT%H:%M:%S", &et))
						{
							stSearchType.stEnd.year = et.tm_year - 100;
							stSearchType.stEnd.month = et.tm_mon + 1;
							stSearchType.stEnd.day = et.tm_mday;
							stSearchType.stEnd.hour = et.tm_hour;
							stSearchType.stEnd.minute = et.tm_min;
							stSearchType.stEnd.second = et.tm_sec;
						}
					}
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "search-stime=%d-%d-%d %d:%d:%d, searchtype=%s, stSearchType.channelbit[arrNum]=%x, sstream=%d\n",
						stSearchType.stStart.year, stSearchType.stStart.month, stSearchType.stStart.day, 
						stSearchType.stStart.hour, stSearchType.stStart.minute, stSearchType.stStart.second, rdtype.c_str(), stSearchType.channelbit[arrNum], stSearchType.streamType);

					GB28181_DBG_PRINT(DBG_GB28181_INFO, "search-etime=%d-%d-%d %d:%d:%d, searchtype=%s, ch=%d, id=%s\n",
						stSearchType.stEnd.year, stSearchType.stEnd.month, stSearchType.stEnd.day,
						stSearchType.stEnd.hour, stSearchType.stEnd.minute, stSearchType.stEnd.second, rdtype.c_str(), i, tmpstr.c_str());

					if(gb_config.Bit_operation)
					{
						if (rdtype == "all")
							stSearchType.u32RecordType = GB_REC_ALL;
						else if (rdtype == "time")
							stSearchType.u32RecordType = GB_REC_NORMAL;
						else if (rdtype == "manual")
							stSearchType.u32RecordType = GB_REC_MANUAL;
						else if (rdtype == "alarm")
							stSearchType.u32RecordType = GB_REC_ALL_ALARM;
						else
						{
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "not found type\n");
							return;
						}
					}
                    else
					{
						if (rdtype == "all")
							stSearchType.u64RecordType = GB_REC_ALL;
						else if (rdtype == "time")
							stSearchType.u64RecordType = GB_REC_NORMAL;
						else if (rdtype == "manual")
							stSearchType.u64RecordType = GB_REC_MANUAL;
						else if (rdtype == "alarm")
							stSearchType.u64RecordType = GB_REC_ALL_ALARM;
						else
						{
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "not found type\n");
							return;
						}
					}
                    gb28181_interface::rec_output_event_gb_t output_event;
                    int fid = gb28181_interface::FSM_StartTimeSearchForEvent(stSearchType, output_event);
					int fidd = 0;


					if(fid< 0)
					{
						gb28181_interface::FSM_StopRecSearch(fid);
						if(!StreamType_flag)
						{	
							if(stSearchType.streamType == gb_config.streamtype)
								fidd = -1;
							else
							{
								stSearchType.streamType = gb_config.streamtype;
								fidd = gb28181_interface::FSM_StartTimeSearchForEvent(stSearchType, output_event);
								fid_flag = 1;
							}								
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "search another streamtype, flag = %d, type = %d, fidd = %d , fid_flag = %d\n",StreamType_flag, stSearchType.streamType, fidd, fid_flag);
						}		
						if( StreamType_flag ||fidd < 0 ||  ((fidd > 0 || fidd == 0) && output_event.event_nums == 0))
						{
							if(!StreamType_flag)
							{
								fid_flag = 2;
								gb28181_interface::FSM_StopRecSearch(fidd);
							}
							if(stSearchType.streamType == 1)
								stSearchType.streamType = 0;
							else
								stSearchType.streamType = 1;	
							fid =  gb28181_interface::FSM_StartTimeSearchForEvent(stSearchType, output_event);							
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "search another streamtype, flag = %d, type = %d, fidd = %d , fid_flag = %d\n",StreamType_flag, stSearchType.streamType, fidd, fid_flag);
						}
						
					}
					else if((fidd > 0 || fidd == 0) && output_event.event_nums == 0)
					{		
						gb28181_interface::FSM_StopRecSearch(fid);
						if(!StreamType_flag)
						{	
							if(stSearchType.streamType == gb_config.streamtype)
								fidd = -1;
							else
							{
								stSearchType.streamType = gb_config.streamtype;
								fidd =  gb28181_interface::FSM_StartTimeSearchForEvent(stSearchType, output_event);
								fid_flag = 1;
							}								
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "search another streamtype, flag = %d, type = %d, fidd = %d , fid_flag = %d\n",StreamType_flag, stSearchType.streamType, fidd, fid_flag);
						}		
						if(fidd < 0 || StreamType_flag || ((fidd > 0 || fidd == 0) && output_event.event_nums == 0))
						{
							if(!StreamType_flag)
							{
								fid_flag = 2;
								gb28181_interface::FSM_StopRecSearch(fidd);
							}
							if(stSearchType.streamType == 1)
								stSearchType.streamType = 0;
							else
								stSearchType.streamType = 1;	
							fid = gb28181_interface::FSM_StartTimeSearchForEvent(stSearchType, output_event);							
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "search another streamtype, flag = %d, type = %d, fidd = %d , fid_flag = %d\n",StreamType_flag, stSearchType.streamType, fidd, fid_flag);
						}
					}	
					if(fid_flag == 1)
						fid = fidd;
					__detail::IFrame::instance().backplay_flag = true;
					__detail::IFrame::instance().backplay_streamtype = stSearchType.streamType;


					
					const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

					if (fid < 0)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "err search-stime=%d-%d-%d %d:%d:%d, searchtype=%s, stSearchType.channelbit[arrNum]=%x, sstream=%d\n",
							stSearchType.stStart.year, stSearchType.stStart.month, stSearchType.stStart.day,
							stSearchType.stStart.hour, stSearchType.stStart.minute, stSearchType.stStart.second, rdtype.c_str(), stSearchType.channelbit[arrNum], stSearchType.streamType);

						GB28181_DBG_PRINT(DBG_GB28181_ERR, "err search-etime=%d-%d-%d %d:%d:%d, searchtype=%s, ch=%d, id=%s\n",
							stSearchType.stEnd.year, stSearchType.stEnd.month, stSearchType.stEnd.day,
							stSearchType.stEnd.hour, stSearchType.stEnd.minute, stSearchType.stEnd.second, rdtype.c_str(), i, tmpstr.c_str());

						pt::ptree ptroot;
						pt::ptree &tree = ptroot.add_child("Response", pt::ptree());

						tree.put("CmdType", "RecordInfo");
						tree.put("SN", sn);
						tree.put("DeviceID", dev_id);
						tree.put("Name", "channel");
						tree.put("SumNum", 0);

						std::ostringstream ostr;
						pt::write_xml(ostr, ptroot, xs);
						boost::shared_ptr< std::string > s = boost::make_shared<std::string>(ostr.str());
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = true;
						cbptr->record_callId = shead.call_id;
						cbptr->sip_resp_code = e_resp_ok;
						resp_cb(s, cbptr);
						return ;
					}
					else
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "ok  searchtype=%s, ch=%d, id=%s, record-nums=%d\n", rdtype.c_str(), i, tmpstr.c_str(), output_event.event_nums);

						int k = 0,m=0;
						while (1)
						{
							m += 2;
							if (output_event.event_nums <= m)
							{
								m = output_event.event_nums;
							}
							pt::ptree ptroot;
							pt::ptree &tree = ptroot.add_child("Response", pt::ptree());

							tree.put("CmdType", "RecordInfo");
							tree.put("SN", sn);
							tree.put("DeviceID", dev_id);
							char getchnName[64] = { 0 };
							gb28181_interface::get_device_chn_name(i, getchnName);						
							std::string chnName;
							utf8_to_gb2312(getchnName, chnName);
							tree.put("Name",chnName);
							tree.put("SumNum", output_event.event_nums);
							pt::ptree &rlist = tree.add_child("RecordList", pt::ptree());
							rlist.put("<xmlattr>.Num", m-k);
							for (int j= k;j < m ; ++j)
							creat_record_item(rlist, output_event.buf[j], i, dev_id, rdtype, stSearchType.streamType);

							std::ostringstream ostr;
							pt::write_xml(ostr, ptroot, xs);

							boost::shared_ptr< std::string > s = boost::make_shared<std::string>(ostr.str());
							boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
							if (k == 0)
								cbptr->need_send_ok = true;
							else
								cbptr->need_send_ok = false;
							cbptr->sip_resp_code = e_resp_ok;
							cbptr->record_callId = shead.call_id;
							//cbptr->use_tcp = true;
							resp_cb(s, cbptr);
							if (m == output_event.event_nums)
								break;
							else
							{
								k += 2;
							}
						}
						gb28181_interface::FSM_StopRecSearch(fid);					
					}
					break;
				}
			}
		}
		
		class alarm_notify:public hl::strand::cpu
		{
		public:
			enum notify_type_e
			{
				e_notify_subscribe = 0,
				e_notiyf_catalog = 1,
				e_notify_guard,
				e_notify_unkonw,
				e_notify_response_alarm,
			};
			enum alarm_method_e
			{
				e_all = 0,
				e_phone = 1,
				e_device = 2,
				e_duanxin,
				e_gps,
				e_video,
				e_device_error,
				e_other,
				e_AI,
			};

			enum alarm_device_type_e
			{
				e_alarm_device_video_loss = 1,
				e_alarm_device_fangchai = 2,
				e_alarm_device_disk_full,
				e_alarm_device_temp_hight,
				e_alarm_device_temp_low,
			};

			enum alarm_video_type_e
			{
				e_alarm_video_man = 1,
				e_alarm_video_motion ,
				e_alarm_video_yiliu,
				e_alarm_video_yichu,
				e_alarm_video_banxian,
				e_alarm_video_ruqin,
				e_alarm_video_nixing,
				e_alarm_video_paihuai,
				e_alarm_video_trafficStatistics,
				e_alarm_video_density,
				e_alarm_video_abnormal,
				e_alarm_video_quickTravel,
			};

			enum alarm_device_error_type_e
			{
				e_alarm_device_error_disk_e,
				e_alarm_device_error_fan_e,
			};

			enum alarm_AI_e
			{
				e_alarm_AI_pyalarm = 1010100,
				e_alarm_AI_face_identification = 1212100,
			};

			struct notify_info
			{
				int _ch;
				time_t _start_time;
				time_t _end_time;
				notify_type_e _nte;
				alarm_method_e _ame;
				bool _alarm_reset;
				msg_respon_func _resp_cb;
				std::string _subscribe_event;
				std::string _subscribe_callId;
				std::string _from_tag;
				std::string _to_tag;
				unsigned int _sn;
				notify_info()
				{
					_ch = 0;
					_start_time = 0;
					_end_time = 0;
					_nte = e_notify_unkonw;
					_ame = e_all;
					_alarm_reset = true;
				}
			};
		private:
			bool _dead;
			
			boost::asio::steady_timer _timer;
			msg_respon_func _send_catalog_func;
			std::string _catalog_event;
			std::string _catalog_callId;
			std::string _catalog_from_tag;
			std::string _catalog_to_tag;
			unsigned int _catalog_sn;
		
			std::map<int ,notify_info> _guard_info;
			std::map<int ,notify_info> _subscribe_info;

			unsigned int _read_alarm_id;
			int _sn;
			bool _is_run;
			bool _alarm_guard;
			bool _subcri_frist;
			std::map<int, gb28181_interface::ChnStatus_gb28181_e> _dev_status;
		private:
			
			void handle_alarm()
			{
				gb28181_interface::ALARM_INFO_GB_S AlarmInfo;
				if (EOK != memset_s(&AlarmInfo, sizeof(AlarmInfo), 0, sizeof(AlarmInfo)))
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "memset_s error!\n");

				if (gb28181_interface::GetAlarmInfo(_read_alarm_id, AlarmInfo) != 0)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get alram error\n");
					close_internal();
					return;
				}
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "the AlarmInfo.AlarmType = %d \n", AlarmInfo.AlarmType);
				switch (AlarmInfo.AlarmType)
				{
					case gb28181_interface::MOTION_ALARM_E:
					{
						for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
						{
							if (1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32ChannelBit, i))
							{
							
								send_alarm(i, e_video, e_alarm_video_motion, AlarmInfo.AlarmTime);
							}
						}
						break;
					}
					case gb28181_interface::OD_DECTECT_ALARM_E:
					{
						break;
					}
					case gb28181_interface::VIDEOLOSS_ALARM_E:
					{
						for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
						{
							if ((1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32ChannelBit, i))
								&& (1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32StatusBit, i)))
							{
								send_alarm(i, e_device, e_alarm_device_video_loss, AlarmInfo.AlarmTime);								
							}
						}
						break;
					}

					case gb28181_interface::INTELLIGENT_ITEM_LEAVE_ALARM_E:    
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "*******alarm  yiliu****\n");
						for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
						{
							if ((1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32ChannelBit, i))
								&& (1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32StatusBit, i)))
							{
								send_alarm(i, e_video, e_alarm_video_yiliu, AlarmInfo.AlarmTime);								
							}
						}
						break;
					}

					case gb28181_interface::INTELLIGENT_ITEM_MOVE_ALARM_E:     
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "*******alarm yichu ****\n");
						for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
						{
							if ((1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32ChannelBit, i))
								&& (1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32StatusBit, i)))
							{
								send_alarm(i, e_video, e_alarm_video_yichu, AlarmInfo.AlarmTime);								
							}
						}
						break;
					}

					case gb28181_interface::INTELLIGENT_PEALINE_ALARM_E:    
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "*******alarm  banxian****\n");
						for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
						{
							if ((1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32ChannelBit, i))
								&& (1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32StatusBit, i)))
							{
	
								send_alarm(i, e_video, e_alarm_video_banxian , AlarmInfo.AlarmTime);
							}
						}
						break;
					}

					case gb28181_interface::INTELLIGENT_PEAAREA_ALARM_E:   
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "*******alarm   ruqin****\n");
						for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
						{
							if ((1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32ChannelBit, i))
								&& (1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32StatusBit, i)))
							{
								send_alarm(i, e_video, e_alarm_video_ruqin , AlarmInfo.AlarmTime);
							}
						}
						break;
					}
					
					case gb28181_interface::INTELLIGENT_LOITERING_ALARM_E:    
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "*******alarm  paihuai****\n");
						for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
						{
							if ((1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32ChannelBit, i))
								&& (1 == CHK_BIT(AlarmInfo.GeneralAlarm.s32StatusBit, i)))
							{
								send_alarm(i, e_video, e_alarm_video_paihuai , AlarmInfo.AlarmTime);
							}
						}
						break;
					}

					case gb28181_interface::INTELLIGENT_CC_METADATA_E:     
					{						
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "*******alarm        , ch = %u, totalIn = %u, totalOut = %u****\n",
							AlarmInfo.Camera_Metadata_Report.chn,AlarmInfo.Camera_Metadata_Report.camerametadata[0],AlarmInfo.Camera_Metadata_Report.camerametadata[1]);
						for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
						{
							if( i == (int)AlarmInfo.Camera_Metadata_Report.chn)
							{
								send_alarm(i, e_video, e_alarm_video_trafficStatistics , AlarmInfo.AlarmTime, AlarmInfo.Camera_Metadata_Report.camerametadata[0], AlarmInfo.Camera_Metadata_Report.camerametadata[1]);
							}
						}

					}
					
					default:
						break;
				}
			}
			void send_alarm(int ch, alarm_method_e amd, int atype, const gb28181_interface::DateTime_gb_t& atm, unsigned int TotalInCnt = 0, unsigned int TotalOutCnt = 0)
			{
				gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
				const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

				pt::ptree proot;
				pt::ptree &tree = proot.add_child("Notify", pt::ptree());

				tree.put("CmdType", "Alarm");
				tree.put("SN", _sn++);
				tree.put("DeviceID", gb_config.channel_nvr_id[ch]);
				tree.put("AlarmPriority", 4);
				std::string tm = boost::str(boost::format("%04d-%02d-%02dT%02d:%02d:%02d")
					% (int)(atm.Year) % (int)atm.Month % (int)atm.Day
					% (int)atm.Hour % (int)atm.Minute % (int)atm.Second);

				tree.put("AlarmTime",tm);
				//tree.put("Longitude", "0.000");
				//tree.put("Latitude", "0.000");
				tree.put("AlarmMethod", amd);

				pt::ptree &infotree = tree.add_child("Info", pt::ptree());
				infotree.put("AlarmType", atype);
				if(amd == 7 && atype == 1)
				{	
					infotree.put("EnterCount", TotalInCnt);
					infotree.put("LeaveCount", TotalOutCnt);
					infotree.put("RepeatCount", 0);
				}
				
				std::ostringstream ostr;
				pt::write_xml(ostr, proot, xs);
				std::string out_str;
				out_str = ostr.str();
				boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "ch=%d,amd=%d,atype=%d\n",ch, amd, atype);
				for (BOOST_AUTO(it, _guard_info.begin()); it != _guard_info.end(); ++it)
				{
					if (amd == e_device)
					{
						if (it->second._alarm_reset)
						{
							it->second._alarm_reset = false;
						}
						else
						{
							return;
						}
					}
					if (it->first == ch)
					{
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = false;
						cbptr->msg_type = E_msg_sip_notify_message;
						cbptr->sip_resp_code = e_resp_ok;
						cbptr->subscribe_callId = it->second._subscribe_callId;
						cbptr->_cb = HL_STRAND_BIND(&alarm_notify::close_internal, this);
						it->second._resp_cb(s, cbptr);
						break;
					}
				}
		
				for (BOOST_AUTO(im, _subscribe_info.begin()); im != _subscribe_info.end(); ++im)
				{
					if (amd == e_device)
					{
						if (im->second._alarm_reset)
						{
							im->second._alarm_reset = false;
						}
						else
							return;
					}
					if (im->first == ch  )
					{
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = false;
						cbptr->msg_type = E_msg_sip_notify;

						cbptr->sip_resp_code = e_resp_ok;
						cbptr->alarm_notify = true;
						cbptr->subscribe_callId = im->second._subscribe_callId;
						cbptr->from_tag = im->second._from_tag;
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "the cbptr->from_tag = %s\n",cbptr->from_tag.c_str());
						cbptr->_cb = HL_STRAND_BIND(&alarm_notify::close_internal, this);
						im->second._resp_cb(s, cbptr);
						break;
					}
				}
			}

			void handle_catalog()
			{
				gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
				gb28181_interface::ChnStatus_gb28181_e chnSt = gb28181_interface::CHN_BOTTOM, lst = gb28181_interface::CHN_BOTTOM;
				int sumNum = 0;
				std::vector<int> vchannel;
				hl::mutex::scoped_lock lock(audio_id::instance()._mut_vid);
				audio_id::instance()._vid.clear();
				const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
				_sn++;

				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					if (strlen(gb_config.channel_nvr_id[i]) > 0)
					{
						chnSt = gb28181_interface::get_channel_state(i);
						_dev_status.insert(std::pair<int, gb28181_interface::ChnStatus_gb28181_e>(i,chnSt));
					}
				}
				
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					if (strlen(gb_config.channel_nvr_id[i]) > 0)
					{
						chnSt = gb28181_interface::get_channel_state(i);

						if (_subcri_frist)
						{
							sumNum++;
							if (gb_config.support_broadcasttalk)
							{
								if (gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_HALF) || gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_FULL))
								{
									sumNum++;
									std::string aid = boost::str(boost::format("340200000013700000%02d") % (i + 1));
									audio_id::instance()._vid.emplace(std::pair<int, std::string>(i, aid));
								}
							}
							std::map<int, gb28181_interface::ChnStatus_gb28181_e>::iterator it = _dev_status.find(i);
							if(it != _dev_status.end())
								_dev_status.find(i)->second = chnSt;
							vchannel.push_back(i);
						}
						else
						{
							std::map<int, gb28181_interface::ChnStatus_gb28181_e>::iterator it = _dev_status.find(i);
							if(it != _dev_status.end())
								lst = _dev_status.find(i)->second;
							//	GB28181_DBG_PRINT(DBG_GB28181_INFO, "i=%d, state=%d, lstate=%d\n", i, chnSt, lst);

							if (lst != chnSt)
							{
								sumNum++;
								if (gb_config.support_broadcasttalk)
								{
									if (gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_HALF) || gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_FULL))
									{
										sumNum++;
										std::string aid = boost::str(boost::format("340200000013700000%02d") % (i + 1));
										audio_id::instance()._vid.emplace(std::pair<int, std::string>(i, aid));
									}
								}
								std::map<int, gb28181_interface::ChnStatus_gb28181_e>::iterator it_1 = _dev_status.find(i);
								if(it_1 != _dev_status.end())
									_dev_status.find(i)->second = chnSt;
								vchannel.push_back(i);
							}
						}
					}
				}
				if (_subcri_frist)
					_subcri_frist = false;
			//	GB28181_DBG_PRINT(DBG_GB28181_INFO, "sendcatalog size=%d\n", vchannel.size());
				unsigned int tmp_notify_seq;
				for (unsigned int i = 0; i < vchannel.size(); ++i)
				{
					pt::ptree proot;
					std::string id = gb_config.channel_nvr_id[vchannel[i]];
					create_camer_tree(proot, sumNum, _catalog_sn, vchannel[i], id,"Camera");
					std::ostringstream ostr;
					pt::write_xml(ostr, proot, xs);
					std::string out_str;
					out_str = ostr.str();
					boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
					GB28181_DBG_PRINT(DBG_GB28181_DBG, "report start send\n");

					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					cbptr->need_send_ok = false; cbptr->msg_type = E_msg_sip_notify;
					cbptr->sip_resp_code = e_resp_ok;
					cbptr->subscribe_event = _catalog_event;
					cbptr->subscribe_callId = _catalog_callId;
					cbptr->from_tag = _catalog_from_tag;
					cbptr->to_tag = _catalog_to_tag;
					cbptr->alarm_notify = false;
				    tmp_notify_seq = cbptr->notify_catalog_seq;
					cbptr->notify_catalog_seq = tmp_notify_seq++;
					cbptr->_cb = HL_STRAND_BIND(&alarm_notify::close_internal, this);
					_send_catalog_func(s, cbptr);		
					proot.clear();
				}
				for (unsigned int i = 0; i < vchannel.size(); ++i) 
				{
					if(audio_id::instance()._vid.find(vchannel[i]) == audio_id::instance()._vid.end())
						continue;
					pt::ptree proot;
					std::string id = audio_id::instance()._vid[vchannel[i]];

					create_camer_tree(proot, sumNum, _catalog_sn, vchannel[i], id, "AudioOut");
					std::ostringstream ostr;
					pt::write_xml(ostr, proot, xs);
					std::string out_str;
					out_str = ostr.str();
					boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					cbptr->need_send_ok = false; cbptr->msg_type = E_msg_sip_notify;
					cbptr->sip_resp_code = e_resp_ok;
					cbptr->subscribe_event = _catalog_event;
					cbptr->subscribe_callId = _catalog_callId;
					cbptr->from_tag = _catalog_from_tag;
					cbptr->to_tag = _catalog_to_tag;
					cbptr->alarm_notify = false;
					cbptr->notify_catalog_seq = tmp_notify_seq++;
					cbptr->_cb = HL_STRAND_BIND(&alarm_notify::close_internal, this);
					_send_catalog_func(s, cbptr);
					proot.clear();
				}
			}
			void on_timeout()
			{
				if (_dead)
					return;
				
				if(_read_alarm_id >0)
					handle_alarm();
				if (_send_catalog_func)
					handle_catalog();
				start_timer();
			}

			void start_timer()
			{
				if (_dead)
					return;
                _timer.expires_from_now(std::chrono::seconds(1));
				_timer.async_wait(HL_STRAND_BIND(&alarm_notify::on_timeout, this));
			}

		public:

			alarm_notify(): _timer(get_strand())
			{
				_dead = false;
				_is_run = false;
				_sn = 1234;
				_subcri_frist = true;
			}

			void close_internal()
			{
				HL_STRAND_ENSURE(&alarm_notify::close_internal, this);
				if (_dead)
					return;
				_dead = true;
				
				_send_catalog_func = NULL;
				_is_run = false;
				if (_read_alarm_id != 0)
				{
					gb28181_interface::ReleaseAlarmListReaderID(_read_alarm_id);
					_read_alarm_id = 0;
				}
			}
			
			void start(const notify_info &nifo)
			{
				HL_STRAND_ENSURE(&alarm_notify::start,this,nifo);
				gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();

				GB28181_DBG_PRINT(DBG_GB28181_INFO, "alarm-notify start ch=%d, type=%d\n", nifo._ch, nifo._nte);
				if (nifo._nte == e_notify_guard)
				{
					_guard_info.insert(std::pair<int, notify_info>(nifo._ch,nifo));				
				}
				else if (nifo._nte == e_notify_subscribe)
				{
					_subscribe_info.insert(std::pair<int, notify_info>(nifo._ch, nifo));					
				}
				else if (nifo._nte == e_notiyf_catalog)
				{				
					gb28181_interface::ChnStatus_gb28181_e chnSt;
					for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
					{
						if (strlen(gb_config.channel_nvr_id[i]) > 0)
						{
							chnSt = gb28181_interface::get_channel_state(i);
							_dev_status.insert(std::pair<int, gb28181_interface::ChnStatus_gb28181_e>(i,chnSt));
						}
					}
					_catalog_event = nifo._subscribe_event;
					_catalog_callId = nifo._subscribe_callId;
					_send_catalog_func = nifo._resp_cb;
					_catalog_sn = nifo._sn;
					_catalog_from_tag = nifo._from_tag;
					_catalog_to_tag = nifo._to_tag;
				}
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "start type=%d, isrun=%d\n", nifo._nte, _is_run);
				if (_is_run)
					return;
				if (nifo._nte == e_notify_guard || nifo._nte == e_notify_subscribe)
				{
					_read_alarm_id = 0;
					gb28181_interface::RequestAlarmListReaderID(_read_alarm_id);
				}
				_is_run = true;
				_dead = false;
				start_timer();
			}
			
			void alarm_reset(int ch)
			{
				HL_STRAND_ENSURE(&alarm_notify::alarm_reset, this, ch);
				if(_subscribe_info.find(ch) != _subscribe_info.end())
					_subscribe_info[ch]._alarm_reset = true;
			}
			void stop_guard_alarm(int ch)
			{
				HL_STRAND_ENSURE(&alarm_notify::stop_guard_alarm, this, ch);
				_guard_info.erase(ch);
			}
			static alarm_notify &instance()
			{
				static alarm_notify st;
				return st;
			}
		};

		inline void handle_subscribe_alarm(const boost::property_tree::ptree &pr, msg_respon_func resp_cb, sip_head &shead)
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "alarm subscribe request\n");
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();

			int sn;
			std::string dev_id;
			std::string start_time, end_time, start_alarm_pri, end_alarm_pri, alarmMethod, alarmType;
			if (!get_xml_value(pr, sn, "Query.SN") || !get_xml_value(pr, dev_id, "Query.DeviceID"))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
				return;
			}
			if(!get_xml_value(pr, start_alarm_pri, "Query.StartAlarmPriority") )	
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error, StartAlarmPriority \n");
			if(!get_xml_value(pr, end_alarm_pri, "Query.EndAlarmPriority") )	
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error, EndAlarmPriority \n");
			if(!get_xml_value(pr, alarmMethod, "Query.AlarmMethod") )	
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error, AlarmMethod \n");
			if(!get_xml_value(pr, start_time, "Query.StartTime") )	
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error, StartTime \n");
			if(!get_xml_value(pr, end_time, "Query.EndTime") )	
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error, EndTime \n");

			int ch = -1;
			
			if(dev_id == gb_config.device_id )
			{
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					if (strlen(gb_config.channel_nvr_id[i]) > 0)
					{
						ch = i;
						time_t t1 = 0, t2 = 0;
						if (!start_time.empty() && !end_time.empty())
						{
							struct tm st, et;
							if (strptime(start_time.c_str(), "%Y-%m-%dT%H:%M:%S", &st))
							{
								t1 = mktime(&st);
							}
							if (strptime(end_time.c_str(), "%Y-%m-%dT%H:%M:%S", &et))
							{
								t2 = mktime(&et);
							}
						}

						if(shead.expires.find(":") != std::string::npos )
						{
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "the sip's expires = %s \n", shead.expires.c_str());
							std::string expires_tmp = shead.expires.substr(shead.expires.find(":"));
							std::string expires_tt = expires_tmp.substr(1);	
							int expires_value = atoi(expires_tt.c_str());
							if(expires_value == 0)
							{
								alarm_notify::instance().close_internal();
								GB28181_DBG_PRINT(DBG_GB28181_ERR, " unsubscribe sub_alarm! \n");
								return;
							}
						}
						else
						{
							std::string from_tag = shead.from.substr(shead.from.find("tag"));
							alarm_notify::notify_info info;
							info._nte = alarm_notify::e_notify_subscribe;
							info._resp_cb = resp_cb;
							info._ch = ch;
							info._start_time = t1;
							info._end_time = t2;
							info._subscribe_callId = shead.call_id;
							info._from_tag = from_tag;
							
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "the subcribe alarm from_tag =  %s, shead.call_id = %s\n", info._from_tag.c_str(), shead.call_id.c_str());
							alarm_notify::instance().start(info);	

						}
									
					}
				}
			}
			else
			{	
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					if (strcmp(gb_config.channel_nvr_id[i], dev_id.c_str()) == 0)
					{
						ch = i;
						break;
					}
				}
			}
			
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

			pt::ptree proot;
			pt::ptree &tree = proot.add_child("Response", pt::ptree());

			tree.put("CmdType", "Alarm");
			tree.put("SN", sn);
			tree.put("DeviceID", dev_id);
			if (ch == -1)
			{
				tree.put("Result","ERROR");
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "don't find did %s\n", dev_id.c_str());
			}
			else
			{
				tree.put("Result", "OK");
				if(dev_id != gb_config.device_id)
				{
					time_t t1 = 0, t2 = 0;
					if (!start_time.empty() && !end_time.empty())
					{
						struct tm st, et;
						if (strptime(start_time.c_str(), "%Y-%m-%dT%H:%M:%S", &st))
						{
							t1 = mktime(&st);
						}
						if (strptime(end_time.c_str(), "%Y-%m-%dT%H:%M:%S", &et))
						{
							t2 = mktime(&et);
						}
					}
					
					if(shead.expires.find(":") != std::string::npos )
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "the sip's expires = %s \n", shead.expires.c_str());
						std::string expires_tmp = shead.expires.substr(shead.expires.find(":"));
						std::string expires_tt = expires_tmp.substr(1);	
						int expires_value = atoi(expires_tt.c_str());
						if(expires_value == 0)
						{
							alarm_notify::instance().close_internal();
							GB28181_DBG_PRINT(DBG_GB28181_ERR, " unsubscribe sub_alarm! \n");
							return;
						}
					}
					else
					{
						
						alarm_notify::notify_info info;
						info._nte = alarm_notify::e_notify_subscribe;
						info._resp_cb = resp_cb;
						info._ch = ch;
						info._start_time = t1;
						info._end_time = t2;
						info._subscribe_callId = shead.call_id;
						alarm_notify::instance().start(info);
					}
					
				}
			}
			std::ostringstream ostr;
			pt::write_xml(ostr, proot, xs);
			std::string out_str;
			out_str = ostr.str();
			boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = false;
			cbptr->alarm_notify = true;
			cbptr->msg_type = E_msg_sip_respon;  
			cbptr->sip_resp_code = e_resp_ok;
			resp_cb(s, cbptr);
			return;		
		}

		inline void query_catalog(const boost::property_tree::ptree &pr, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			int sn;
			std::string dev_id;
			try
			{
				sn = pr.get<int>("Query.SN");
				dev_id = pr.get<std::string>("Query.DeviceID");
			}
			catch (std::exception&)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
				return;
			}
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request, support_broadcasttalk=%d\n", gb_config.support_broadcasttalk);
			hl::mutex::scoped_lock lock(audio_id::instance()._mut_vid);
			audio_id::instance()._vid.clear();
			if (strcmp(gb_config.device_id, dev_id.c_str()) == 0)
			{
				int sumNum = 0;
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					// 					if (gb28181_north::get_channel_state(i) != CHN_ONLINE)
					// 						continue;
					if (strlen(gb_config.channel_nvr_id[i]) > 0)
					{
						sumNum++;
						if (gb_config.support_broadcasttalk)
						{
							if (gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_HALF) || gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_FULL))
							{
								sumNum++;
								std::string aid = boost::str(boost::format("340200000013700000%02d") % (i + 1));
								audio_id::instance()._vid.emplace(std::pair<int, std::string>(i, aid));
							}
						}
					}
				}

				bool frist = true;
				const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

				if (sumNum == 0)
				{
					pt::ptree proot;
					create_camer_tree(proot, sumNum, sn, 0,dev_id, "Camera");
					std::ostringstream ostr;
					pt::write_xml(ostr, proot, xs);
					std::string out_str;
					out_str = ostr.str();
					boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					cbptr->need_send_ok = frist;
					cbptr->sip_resp_code = e_resp_ok;
					resp_cb(s, cbptr);
					return;
				}
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
// 					if (gb28181_north::get_channel_state(i) != CHN_ONLINE)
// 						continue;
					if (strlen(gb_config.channel_nvr_id[i]) > 0)
					{
						pt::ptree proot;
						std::string id = gb_config.channel_nvr_id[i];
						create_camer_tree(proot, sumNum, sn, i, id, "Camera");
						std::ostringstream ostr;
						pt::write_xml(ostr, proot, xs);
						std::string out_str;
						out_str = ostr.str();
						boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = frist;
						cbptr->sip_resp_code = e_resp_ok;
						resp_cb(s, cbptr);
						frist = false;
						proot.clear();
					}
				}
					for (BOOST_AUTO(it, audio_id::instance()._vid.begin()); it != audio_id::instance()._vid.end(); ++it)
					{
						pt::ptree proot;
						std::string id = it->second;

						create_camer_tree(proot, sumNum, sn, it->first, id , "AudioOut");
						std::ostringstream ostr;
						pt::write_xml(ostr, proot, xs);
						std::string out_str;
						out_str = ostr.str();
						boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = frist;
						cbptr->sip_resp_code = e_resp_ok;
						resp_cb(s, cbptr);
						frist = false;
						proot.clear();
					}			
			}
		}

		inline void subscribe_catalog(const boost::property_tree::ptree &pr,sip_head &head, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			int sn;
			std::string dev_id;
			try
			{
				sn = pr.get<int>("Query.SN");
				dev_id = pr.get<std::string>("Query.DeviceID");
			}
			catch (std::exception&)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
			}
			hl::mutex::scoped_lock lock(audio_id::instance()._mut_vid);
			audio_id::instance()._vid.clear();
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

			pt::ptree ptroot;
			std::ostringstream ostr;
			pt::ptree &proot = ptroot.add_child("Response", pt::ptree());

			proot.put("CmdType", "Catalog");
			proot.put("SN", sn);
			proot.put("DeviceID", dev_id);
			for (int i = 0; i < gb28181_interface::get_device_channel_num(); i++)
			{
				if (gb28181_interface::get_channel_state(i) != gb28181_interface::CHN_ONLINE)
					continue;
				if (strlen(gb_config.channel_nvr_id[i]) > 0)
				{
					if (gb_config.support_broadcasttalk)
					{
						if (gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_HALF) || gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_FULL))
						{
							std::string aid = boost::str(boost::format("340200000013700000%02d") % (i + 1));
							audio_id::instance()._vid.emplace(std::pair<int, std::string>(i, aid));
						}
					}
				}
			}
			if (strcmp(gb_config.device_id, dev_id.c_str()) == 0)
			{
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");

				std::string random_str;
				get_random(4, random_str);
				proot.put("Result", "OK");
				pt::write_xml(ostr, ptroot, xs);
				boost::shared_ptr< std::string > s = boost::make_shared<std::string>(ostr.str());
				boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
				cbptr->need_send_ok = false;
				cbptr->sip_resp_code = e_resp_ok;					
				GB28181_DBG_PRINT(DBG_GB28181_INFO, " random_str = %s\n",random_str.c_str());
				if(head.to.find("tag") != std::string::npos)
				{
					std::string getTag = head.to.substr(head.to.find("tag"));					
					random_str = getTag.substr(4);
					GB28181_DBG_PRINT(DBG_GB28181_INFO, " random_str = %s\n",random_str.c_str());
				}
				cbptr->to_tag = random_str;
				cbptr->msg_type = E_msg_sip_respon;

				resp_cb(s, cbptr);
				if(head.expires.find(":") != std::string::npos )
				{
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "the sip's expires = %s \n", head.expires.c_str());
					std::string expires_tmp = head.expires.substr(head.expires.find(":"));
					std::string expires_tt = expires_tmp.substr(1);	
					int expires_value = atoi(expires_tt.c_str());
					if(expires_value == 0)
					{
						alarm_notify::instance().close_internal();
						GB28181_DBG_PRINT(DBG_GB28181_ERR, " unsubscribe catalog! \n");
						return;
					}
				}
				
				alarm_notify::notify_info info;
				info._nte = alarm_notify::e_notiyf_catalog;
				info._resp_cb = resp_cb;
				info._subscribe_event = head.event;
				info._subscribe_callId = head.call_id;
				info._from_tag = head.from.substr(head.from.find("tag"));
				info._to_tag = random_str;
				info._sn = sn;
				info._start_time = 0;
				info._end_time = 0;	
				alarm_notify::instance().start(info);
				
				return;
	
			}
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");

			proot.put("Result", "ERROR");
			pt::write_xml(ostr, proot, xs);
			boost::shared_ptr< std::string > s = boost::make_shared<std::string>(ostr.str());
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = false;
			cbptr->msg_type = E_msg_sip_respon;
			cbptr->sip_resp_code = e_resp_bad_request;
			resp_cb(s, cbptr);
		}

		inline void handle_catalog_req(const boost::property_tree::ptree &pr, msg_respon_func resp_cb, sip_head &shead)
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");
			if (shead.msg_type == E_msg_sip_message)
				query_catalog(pr, resp_cb);
			else if (shead.msg_type == E_msg_sip_subscribe)
				subscribe_catalog(pr, shead, resp_cb);
		}

		inline void create_BasicParam_tree(pt::ptree &ptroot)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			char Longitude[16] = {0};
			char Latitude[16] = {0};
			gb28181_interface::GetLongandLatitude(0,Longitude, Latitude, true);
			pt::ptree &subtree = ptroot.add_child("BasicParam", pt::ptree());
			subtree.put("Name", "nvr");
			subtree.put("Expiration", gb_config.expires);
			subtree.put("HeartBeatInterval", gb_config.heartbeatTime);
			subtree.put("HeartBeatCount", gb_config.maxtimeouts);
			subtree.put("PositionCapability", 1);
			subtree.put("Longitude", Longitude);
			subtree.put("Latitude", Latitude);
		}

		inline void get_audio_config_tree(pt::ptree &ptroot, int ch)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			pt::ptree &subtree = ptroot.add_child("AudioParamConfig", pt::ptree());
			subtree.put("<xmlattr>.Num", 1);
			pt::ptree &it1 = subtree.add_child("Item", pt::ptree());
			if (gb_config.streamtype == MENC_TYPE_BIGSTREAM)
				it1.put("StreamName", "MainStream");
			else if (gb_config.streamtype == MENC_TYPE_SMALLSTREAM)
				it1.put("StreamName", "SubStream");
			int ret_ipcChn = gb28181_interface::get_TalkCh();
			if (ret_ipcChn >= 0 && 1 == gb28181_interface::get_ipc_AudioEncode(ret_ipcChn))
			{
				it1.put("AudioFormat", 1);
			}
			it1.put("AudioBitRate", 1);
			it1.put("SamplingRate", 1);
		}

		inline void get_video_config_tree(pt::ptree &ptroot, int ch)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request, ch=%d, streamtype=%d\n",ch, gb_config.streamtype);
			pt::ptree &subtree = ptroot.add_child("VideoParamConfig", pt::ptree());
			subtree.put("<xmlattr>.Num", 2);
			if (gb_config.streamtype == 0)
			{
				pt::ptree &it1 = subtree.add_child("Item", pt::ptree());

				it1.put("StreamName", "MainStream");
				gb28181_interface::Stream_gb28181_t gb_MainStream;
				gb28181_interface::get_MainStream_info(ch,gb_MainStream);
				if (gb_MainStream.videoEncType[ch] == 0)
					it1.put("VideoFormat", 2);
				else if (gb_MainStream.videoEncType[ch] == 1)
					it1.put("VideoFormat", 5);
				else  if (gb_MainStream.videoEncType[ch] == 2)
					it1.put("VideoFormat", 1);
				else
					it1.put("VideoFormat", 2);
				std::string res = get_resolution(gb_MainStream.resolution[ch].w, gb_MainStream.resolution[ch].h);
				it1.put("Resolution", res);
				it1.put("FrameRate", gb_MainStream.fps[ch]);
				it1.put("BitRateType", gb_MainStream.BitrateMode[ch]);
				int brt = gb28181_interface::GetStreamBitRates(0, gb_MainStream.bitrate[ch]);
				it1.put("VideoBitRate", brt);
			}
			else
			{
				pt::ptree &it2 = subtree.add_child("Item", pt::ptree());
				gb28181_interface::Stream_gb28181_t gb_SubStream ;
				gb28181_interface::get_SubStream_info(ch ,gb_SubStream);
				it2.put("StreamName", "SubStream");
				if (gb_SubStream.videoEncType[ch] == 0)
					it2.put("VideoFormat", 2);
				else if (gb_SubStream.videoEncType[ch] == 1)
					it2.put("VideoFormat", 5);
				else  if (gb_SubStream.videoEncType[ch] == 2)
					it2.put("VideoFormat", 1);
				else
					it2.put("VideoFormat", 2);
				std::string res = get_resolution(gb_SubStream.resolution[ch].w, gb_SubStream.resolution[ch].h);
				it2.put("Resolution", res);
				it2.put("FrameRate", gb_SubStream.fps[ch]);
				it2.put("BitRateType", gb_SubStream.BitrateMode[ch]);
				int brt = gb28181_interface::GetStreamBitRates(1, gb_SubStream.bitrate[ch]);
				it2.put("VideoBitRate", brt);
			}
		}

		inline void create_videoOpt_tree(pt::ptree &ptroot, int ch)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request, ch=%d\n",ch);
			gb28181_interface::FRONT_DEVS_ABILITY_GB_S abilitys;
			gb28181_interface::STREAM_RANGE_GB_S *pIpcstream = NULL;

			pt::ptree &subtree = ptroot.add_child("VideoParamOpt", pt::ptree());
			subtree.put("DownloadSpeed", "1");
			gb28181_interface::GetIpcAb(ch, abilitys);

			if (gb_config.streamtype == gb28181_interface::MENC_TYPE_BIGSTREAM && gb28181_interface::hasAbility(ch, gb28181_interface::ABILITY_TYPE_MAINSTREAM))
				pIpcstream = abilitys.DevAbilitys[ch].MainStream;
			else if (gb_config.streamtype == gb28181_interface::MENC_TYPE_SMALLSTREAM && gb28181_interface::hasAbility(ch, gb28181_interface::ABILITY_TYPE_SUBSTREAM))
				pIpcstream = abilitys.DevAbilitys[ch].SubStream;
			else
				return;

			std::string res;
			for (int j = 0; j < pIpcstream[0].num && j < 8; ++j)
			{
				if (res.empty())
					res += get_resolution(pIpcstream[0].Resolution[j].w, pIpcstream[0].Resolution[j].h);
				else
				{
					res += "\\";
					res += get_resolution(pIpcstream[0].Resolution[j].w, pIpcstream[0].Resolution[j].h);
				}
			}
			subtree.put("Resolution", res);
		}
		
		inline void handle_query_config_download(const boost::property_tree::ptree &pr, msg_respon_func resp_cb)
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			int sn;
			std::string dev_id;
			std::string ct;

			try
			{
				sn = pr.get<int>("Query.SN");
				dev_id = pr.get<std::string>("Query.DeviceID");
				ct = pr.get<std::string>("Query.ConfigType");
			}
			catch (std::exception&)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
				return;
			}
			
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request, the ConfigType = %s\n", ct.c_str());
			std::string out_str;
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

			if(gb_config.ipc_one_channel == 1)
			{
				if (strcmp(gb_config.device_id, dev_id.c_str()) == 0)
				{
					bool frist = false;
					if (strcmp(gb_config.channel_nvr_id[0], dev_id.c_str()) == 0)
					{
						pt::ptree proot;
						pt::ptree &tree = proot.add_child("Response", pt::ptree());
						tree.put("CmdType", "ConfigDownload");
						tree.put("SN", sn);
						tree.put("DeviceID", dev_id);
						tree.put("Result", "OK");
						if (ct.find("BasicParam") != std::string::npos)
						{
							create_BasicParam_tree(tree);
							frist = true;
						}
						if (ct.find("VideoParamOpt") != std::string::npos)
						{
							create_videoOpt_tree(tree, 0);
							frist = true;
							GB28181_DBG_PRINT(DBG_GB28181_ERR, " the VideoParamOpt chn =  %s\n", gb_config.channel_nvr_id[0]);
						}
						if (ct.find("SVACEncodeConfig") != std::string::npos)
						{
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "not impl\n");
						}
						if (ct.find("SVACDecodeConfig") != std::string::npos)
						{
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "not impl\n");
						}
						if (ct.find("VideoParamConfig") != std::string::npos)
						{
							get_video_config_tree(tree, 0);
							frist = true;
						}
						if (ct.find("AudioParamConfig") != std::string::npos)
						{
							get_audio_config_tree(tree, 0);
							frist = true;
						}
						if (!frist)
						{
							return;
						}
						std::ostringstream ostr;
						pt::write_xml(ostr, proot, xs);
						std::string out_str;
						out_str = ostr.str();
						boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = frist;
						cbptr->sip_resp_code = e_resp_ok;
						resp_cb(s, cbptr);
					}
					else
					{
						boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = false;
						cbptr->sip_resp_code = e_resp_forbidden;
						resp_cb(s, cbptr);
					}
				}
				else
					GB28181_DBG_PRINT(DBG_GB28181_ERR, " the config's device_id = %s , dev_id = %s \n", gb_config.device_id, dev_id.c_str());
			}
			else
			{
				if (strcmp(gb_config.device_id, dev_id.c_str()) == 0)
				{
					if (ct.find("BasicParam") != std::string::npos)
					{
						pt::ptree proot;
						pt::ptree &tree = proot.add_child("Response", pt::ptree());
						tree.put("CmdType", "ConfigDownload");
						tree.put("SN", sn);
						tree.put("DeviceID", dev_id);
						tree.put("Result", "OK");
						create_BasicParam_tree(tree);
						std::ostringstream ostr;
						pt::write_xml(ostr, proot, xs);
						std::string out_str;
						out_str = ostr.str();
						boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = true;
						cbptr->sip_resp_code = e_resp_ok;
						resp_cb(s, cbptr);
					}
					else
					{
						boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = false;
						cbptr->sip_resp_code = e_resp_forbidden;
						resp_cb(s, cbptr);
					}
					return;
				}
				else
				{
					bool frist = false;
					for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
					{
						if (strcmp(gb_config.channel_nvr_id[i], dev_id.c_str()) == 0)
						{
							pt::ptree proot;
							pt::ptree &tree = proot.add_child("Response", pt::ptree());
							tree.put("CmdType", "ConfigDownload");
							tree.put("SN", sn);
							tree.put("DeviceID", dev_id);
							tree.put("Result", "OK");
							if (ct.find("BasicParam") != std::string::npos)
							{
								create_BasicParam_tree(tree);
								frist = true;
							}
							if (ct.find("VideoParamOpt") != std::string::npos)
							{
								create_videoOpt_tree(tree, i);
								frist = true;
								GB28181_DBG_PRINT(DBG_GB28181_ERR, " the VideoParamOpt chn =  %s\n", gb_config.channel_nvr_id[i]);
							}
							if (ct.find("SVACEncodeConfig") != std::string::npos)
							{
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "not impl\n");
							}
							if (ct.find("SVACDecodeConfig") != std::string::npos)
							{
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "not impl\n");
							}
							if (ct.find("VideoParamConfig") != std::string::npos)
							{
								get_video_config_tree(tree, i);
								frist = true;
							}
							if (ct.find("AudioParamConfig") != std::string::npos)
							{
								get_audio_config_tree(tree, i);
								frist = true;
							}
							if (!frist)
							{
								return;
							}
							std::ostringstream ostr;
							pt::write_xml(ostr, proot, xs);
							std::string out_str;
							out_str = ostr.str();
							boost::shared_ptr< std::string > s = boost::make_shared<std::string>(out_str);
							boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
							cbptr->need_send_ok = frist;
							cbptr->sip_resp_code = e_resp_ok;
							resp_cb(s, cbptr);
							break;
						}
					}
				}
					
				
			}
			
		}

		void creat_preset_item(boost::property_tree::ptree &pte,  int ch)
		{
			pt::ptree &itm = pte.add_child("Item", pt::ptree());		
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "get location point = %d \n", ch);
			itm.put("PresetID", ch);
			itm.put("PresetName", ch);
		}
		
		
		inline void handle_query_preset(const boost::property_tree::ptree &pr, msg_respon_func resp_cb)
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();

			int sn;
			std::string dev_id;
			std::string ct;

			try
			{
				sn = pr.get<int>("Query.SN");
				dev_id = pr.get<std::string>("Query.DeviceID");
			}
			catch (std::exception&)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error\n");
				return;
			}
			std::string out_str;
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));

			for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
			{
				if (strlen(gb_config.channel_nvr_id[i]) > 0 &&
					strcmp(gb_config.channel_nvr_id[i], dev_id.c_str()) == 0)
				{
					int uPoint = 1;
					int uPause = 0;
					int criseTime = 0;
					std::vector<int> _preset_point;
					while (1)
					{
						if ((uPoint > MAX_CRUISE_POINT - 1) || (uPoint < 1))
						{
							break;
						}
						uPause = 0;
                        criseTime = gb28181_interface::get_ptzChnCruiseTime(i, uPoint);
						if (0 != criseTime)
						{	
							uPause = criseTime * 1000;
							if (uPause > 0)
								_preset_point.push_back(uPoint);
						}
						++uPoint;
					}	

					if(_preset_point.size() < 0)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "this is err the sum of preset points = %d  \n",_preset_point.size());
					}
					else	
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, " the sum of preset points = %d  \n",_preset_point.size());
					 	unsigned int k = 0, m =0;
						while(1)
						{
							m += 10;
							if(_preset_point.size() <= m)
								m = _preset_point.size();
							pt::ptree proot;
							pt::ptree &tree = proot.add_child("Response", pt::ptree());
							tree.put("CmdType", "PresetQuery");
							tree.put("SN", sn);
							tree.put("DeviceID", dev_id);
							tree.put("SumNum", _preset_point.size());
							pt::ptree &stree = tree.add_child("PresetList", pt::ptree());
							stree.put("<xmlattr>.Num", m-k);
							for(unsigned int j = k; j<m; ++j)
								creat_preset_item(stree,_preset_point[j]);
							std::ostringstream ostr;
							pt::write_xml(ostr, proot, xs);
							boost::shared_ptr< std::string > s = boost::make_shared<std::string>(ostr.str());
							boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
							if (k == 0)
								cbptr->need_send_ok = true;
							else
								cbptr->need_send_ok = false;
							cbptr->sip_resp_code = e_resp_ok;
							resp_cb(s, cbptr);
							if(m == _preset_point.size())
								break;
							else
								k += 10;
						}
					
					}
					break;
				}
			}
		}
		inline void handle_query_mobile_position(const boost::property_tree::ptree &pr, msg_respon_func resp_cb)
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request\n");
			boost::shared_ptr< std::string > s = boost::make_shared<std::string>();
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = false;
			cbptr->msg_type = E_msg_sip_respon;
			cbptr->sip_resp_code = e_resp_bad_request;
			resp_cb(s, cbptr);
		}

		inline void handle_response_alarm(const boost::property_tree::ptree &pr, msg_respon_func resp_cb , sip_head &shead )
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "handle_response_alarm\n");
			int sn;
			std::string dev_id, result;
			
			if (!get_xml_value(pr, sn, "Response.SN") || !get_xml_value(pr, dev_id, "Response.DeviceID"))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error, SN, DeviceID \n");
				return;
			}

			if(!get_xml_value(pr, result, "Response.Result") )	
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml value error, Result \n");
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "sn = %d, dev_id = %s\n", sn, dev_id.c_str());
										
			boost::shared_ptr< std::string > s  = boost:: make_shared<std::string>();
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = false;
			cbptr->alarm_notify = true;
			cbptr->msg_type = E_msg_sip_respon;  
			cbptr->sip_resp_code = e_resp_ok;
			resp_cb(s, cbptr);
			return;		
		}
		
		inline void handle_response_cmd(const std::string  &v, const boost::property_tree::ptree &tree, msg_respon_func resp_sb , sip_head &shead)
		{
			if( v == "Alarm")
				handle_response_alarm(tree, resp_sb,shead);	
			else
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "the response's message is not need to response!\n");
	
		}

		
		inline void handle_query_cmd(const std::string &v, const boost::property_tree::ptree &tree, msg_respon_func resp_cb, sip_head &shead)
		{
			if (v == "DeviceStatus")
			{
				handle_device_status(tree, resp_cb);
			}
			else if (v == "DeviceInfo")
			{
				handle_device_info(tree, resp_cb);
			}
			else if (v == "Catalog")
			{
				handle_catalog_req(tree, resp_cb, shead);
			}
			else if (v == "RecordInfo")
			{
				handle_record_info(tree, resp_cb,shead);
			}
			else if (v == "Alarm")
			{
				handle_subscribe_alarm(tree, resp_cb, shead);
			}
			else if (v == "ConfigDownload")
			{
				handle_query_config_download(tree, resp_cb);
			}
			else if (v == "PresetQuery")
			{
				handle_query_preset(tree, resp_cb);
			}
			else if (v == "MobilePosition")
			{
				handle_query_mobile_position(tree, resp_cb);
			}
			else if (v == "HomePositionQuery")
			{
				boost::shared_ptr< std::string > s = boost::make_shared<std::string>();
				boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
				cbptr->need_send_ok = 1;
				cbptr->sip_resp_code = e_resp_ok;
				resp_cb(s, cbptr);
			}
			else
			{
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "the cmd is not exist\n");
				handle_query_mobile_position(tree, resp_cb);
			}
		}
		
		inline void handle_control_record_cmd(const boost::property_tree::ptree &tree, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			std::string cmd;
			int sn;
			std::string dev_id;
			bool all_flag = false;
			
			if (!get_xml_value(tree, cmd, "Control.RecordCmd",false))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml-RecordCmd error\n");
				return;
			}
			if (!get_xml_value(tree, sn, "Control.SN",false))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml-SN error\n");
				return;
			}
			if (!get_xml_value(tree, dev_id, "Control.DeviceID",false))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml-DeviceID error\n");
				return;
			}
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "dev_id=%s,sn=%d\n",dev_id.c_str(), sn);
			pt::ptree proot;
			pt::ptree &subt = proot.add_child("Response", pt::ptree());
			subt.put("CmdType", "DeviceControl");
			subt.put("SN", sn);
			std::ostringstream ostr;
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
			bool is_ok = false;
			
			if (strcmp(dev_id.c_str(), gb_config.device_id) == 0)
			{
				all_flag = true;
			}
			
			{
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					if(all_flag)
					{
						if (strlen(gb_config.channel_nvr_id[i]) > 0)
							dev_id = gb_config.channel_nvr_id[i];
					}
					if (strlen(gb_config.channel_nvr_id[i]) > 0 &&
						strcmp(gb_config.channel_nvr_id[i], dev_id.c_str()) == 0)
					{
						gb28181_interface::RecordParam_gb_t Record_param ;
						gb28181_interface::get_RecordParam(i,Record_param);
						int ret = 0;
						if (cmd == "Record")
						{
							if (1 != Record_param.ChnCloseOrOpen[i])
							{
								//pstSysParm->RecordParam.RecordState[i] = 1;
								Record_param.ChnCloseOrOpen[i] = 1;
                           		ret = gb28181_interface::gb_SaveFlash((char *)gb_config.server_ip,(void *)&Record_param, gb28181_interface::RS_RecordParam);

                                if (ret == 0)
								{
									is_ok = true;
								}
								else
									is_ok = false;
							}
							else
							{
								is_ok = true;
							}
						}
						else if (cmd == "StopRecord")
						{
							if (0 != Record_param.ChnCloseOrOpen[i])
							{
								//pstSysParm->RecordParam.RecordState[i] = 0; 
								Record_param.ChnCloseOrOpen[i] = 0;
								ret = gb28181_interface::gb_SaveFlash((char *)gb_config.server_ip,(void *)&Record_param, gb28181_interface::RS_RecordParam);
								if (ret == 0)
								{
									is_ok = true;
								}
								else
									is_ok = false;
							}
							else
							{
								is_ok = true;
							}
						}			
					}
				}
			}
			if (is_ok)
			{
				subt.put("DeviceID", dev_id);
				subt.put("Result", "OK");
				pt::write_xml(ostr, proot, xs);
				boost::shared_ptr< std::string > ss = boost::make_shared<std::string>(ostr.str());
				boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
				cbptr->need_send_ok = 1;
				cbptr->sip_resp_code = e_resp_ok;
				resp_cb(ss, cbptr);
			}
			else
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");

				boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();
				boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
				cbptr->need_send_ok = 0;
				cbptr->sip_resp_code = e_resp_forbidden;
				resp_cb(sh, cbptr);
			}
		}

		int GBSpeed_ptz(unsigned char cmd)
		{
			if(cmd == 0)
				return 0;
			if(cmd >= 1 && cmd < 26)
				return 9;
			if(cmd >= 26 && cmd < 51)
				return 18;
			if(cmd >= 51 && cmd < 76)
				return 27;
			if(cmd >= 76 && cmd < 102)
				return 36;
			if(cmd >= 102 && cmd < 127)
				return 45;
			if(cmd >= 127 && cmd < 153)
				return 54;
			if(cmd >= 153 && cmd < 178)
				return 63;
			if(cmd >= 178 && cmd < 204)
				return 72;
			if(cmd >= 204 && cmd < 229)
				return 81;
			if(cmd >= 229 && cmd <= 255)
				return 90;
			return 0;
		}
		
		inline void ptz_ctrl(int ch, const std::vector<unsigned char> &cmd)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			gb28181_interface::PTZ_CTRL_INFO_GB_S info;
			bzero(&info,sizeof(info));
			gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_STOP, info);
			info.Channel = ch;
			if (EOK != strcpy_s(info.ip, sizeof(info.ip), gb_config.server_ip))
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "strcpy_s error!\n");
			
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "ptzcmd=%d\n",cmd[3]);
			switch (cmd[3])
			{
			case 0x20:
				info.Speed = GBSpeed_ptz(cmd[6]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_ZOOM_DEC, info);
				break;
			case 0x10:
				info.Speed =  GBSpeed_ptz(cmd[6]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_ZOOM_INC, info);
				break;
			case 0x8:
				info.Speed =  GBSpeed_ptz(cmd[5]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_UP, info);
				break;
			case 0x4:
				info.Speed =  GBSpeed_ptz(cmd[5]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_DOWN, info);
				break;
			case 0x2:
				info.Speed =  GBSpeed_ptz(cmd[4]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_LEFT, info);
				break;
			case 0x1:
				info.Speed =  GBSpeed_ptz(cmd[4]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_RIGHT, info);
				break;
			case 0x5:
				info.Speed = GBSpeed_ptz(sqrt(pow(cmd[4],2) + pow(cmd[5],2)));			
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_DOWNRIGHT, info);
				break;
			case 0x6:
				info.Speed = GBSpeed_ptz(sqrt(pow(cmd[4],2) + pow(cmd[5],2)));	
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_DOWNLEFT, info);
				break;
			case 0x0A:
				info.Speed = GBSpeed_ptz(sqrt(pow(cmd[4],2) + pow(cmd[5],2)));
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_UPLEFT, info);
				break; 
			case 0x9:
				info.Speed = GBSpeed_ptz(sqrt(pow(cmd[4],2) + pow(cmd[5],2)));
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_UPRIGHT, info);
				break;
			case 0x48:
				info.Speed =  GBSpeed_ptz(cmd[5]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_IRIS_DEC, info);
				break;
			case 0x44:
				info.Speed =  GBSpeed_ptz(cmd[5]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_IRIS_INC, info);
				break;
			case 0x42:
				info.Speed =  GBSpeed_ptz(cmd[5]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_FOCU_DEC, info);
				break;
			case 0x41:
				info.Speed =  GBSpeed_ptz(cmd[5]);
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_FOCU_INC, info);
				break;
			case 0x81:
				if (cmd[5] > 0 && cmd[5] < 256)
				{
					info.PresetNo = cmd[5];
                    int ret = gb28181_interface::set_ptzChnCruiseTime(ch, info.PresetNo, 3) ; 
					int ret_1 =  gb28181_interface::do_PtzPresetOperation(gb28181_interface::CMD_PTZ_SET_POINT, info);		
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "the PTZ Set preset point , ret_1 = %d, ret_2 = %d  \n", ret, ret_1);
				}
				break;
			case 0x82:
				if (cmd[5] > 0 && cmd[5] < 256)
				{
					info.PresetNo = cmd[5];
					int ret = gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_GOTO_POINT, info);
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "the PTZ call preset point , ch = %d ,ret = %d  \n",info.Channel, ret);
				}
				break;
			case 0x83:
				if (cmd[5] > 0 && cmd[5] < 256)
				{
					info.PresetNo = cmd[5];
					int ret = gb28181_interface::set_ptzChnCruiseTime(ch, info.PresetNo, 0) ; 
					int ret_1 =  gb28181_interface::do_PtzPresetOperation(gb28181_interface::CMD_PTZ_CLEAR_POINT, info);
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "the PTZ cancel preset point , ret = %d , ret_1 = %d \n", ret, ret_1);
				}
				break;
			case 0x84:
			case 0x85:
			case 0x86:
			case 0x87:
			case 0x88:
			#if 0
			case 0x89:
				PtzCtrlInfo.flag = 0;
				CIntfDomeManage::Instance()->CtrPtzMode(DOME_RSPRIVATE_CTRL_CMD_AUTOSCAN, &PtzCtrlInfo);
				break;
			#endif
			default:
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "not support,cmd[3]=%x\n",cmd[3]);
				
				break;

			case 0:
			case 0x40:
				gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_STOP, info);
				break;
			}
			
		}

		class home_pos :public hl::strand::cpu
		{
		private:
			struct home_pos_info
			{
				int _tick;
				int _time_out;
				int _pre_pos;
				bool _enable;
				home_pos_info()
				{
					_tick = 0;
					_time_out = 0;
					_pre_pos = 0;
					_enable = false;
				}
			};
			std::map<int, home_pos_info> _info;
			bool _dead;
			bool _run;

			boost::asio::steady_timer _guard_timer;

			void on_timeout()
			{
				BOOST_AUTO(it, _info.begin());
				BOOST_AUTO(im, _info.begin());
				while (im != _info.end())
				{
					it = im;
					im++;
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "tick=%d, timeout=%d, flag=%d, index=%d\n", 
						it->second._tick, it->second._time_out, it->second._enable, it->second._pre_pos);
					if ((it->second._tick)++ > it->second._time_out)
					{
						gb28181_interface::PTZ_CTRL_INFO_GB_S info;
						bzero(&info, sizeof(info));
						it->second._tick = 0;
						if (!it->second._enable)
						{
							info.PresetNo = it->second._pre_pos;
							gb28181_interface::set_ptzChnCruiseTime(info.Channel, info.PresetNo, 0) ; 
							gb28181_interface::do_PtzPresetOperation(gb28181_interface::CMD_PTZ_CLEAR_POINT, info);
							_info.erase(it->first);
							continue;
						}
						if (it->second._pre_pos > 0 && it->second._pre_pos < 255)
						{
							info.PresetNo = it->second._pre_pos;
							gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_GOTO_POINT, info);
						}
					}
				}
				start_timer();
			}
		public:
			home_pos() :_guard_timer(get_strand())
			{
				_dead = false;
				_run = false;
			}
			void start(int pre_pos, int t, int ch, bool efalg)
			{
				HL_STRAND_BIND(&home_pos::start, this, pre_pos, t, ch, efalg);
				if (ch > gb28181_interface::get_device_channel_num() || ch < 0)
					return;
				BOOST_AUTO(it, _info.find(ch));
				if (it != _info.end())
				{
					it->second._tick = 0;
					it->second._enable = efalg;
					it->second._pre_pos = pre_pos;
					it->second._time_out = t;
				}
				else
				{
					home_pos_info info;
					info._enable = efalg;
					info._pre_pos = pre_pos;
					info._time_out = t;

					_info.insert(std::pair<int, home_pos_info>(ch, info));
				}
				if (_run)
					return;
				_run = true;
				start_timer();
			}
			void reset_count(int ch)
			{
				HL_STRAND_BIND(&home_pos::reset_count, this, ch);
				if (_dead)
					return;
				BOOST_AUTO(it, _info.find(ch));
				if (it != _info.end())
				{
					it->second._tick = 0;
				}
			}
			void start_timer()
			{
				if (_dead)
					return;
                _guard_timer.expires_from_now(std::chrono::seconds(1));
				_guard_timer.async_wait(HL_STRAND_BIND(&home_pos::on_timeout, this));
			}

			static home_pos &instance()
			{
				static home_pos hpos;
				return hpos;
			}
		};

		inline void handle_control_ptz_cmd(const boost::property_tree::ptree &tree, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			std::string cmd;
			std::string dev_id;
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();

			try
			{
				cmd = tree.get<std::string>("Control.PTZCmd");
				//sn = tree.get<int>("Control.SN");
				dev_id = tree.get<std::string>("Control.DeviceID");
			}
			catch (std::exception& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
				return;
			}
			for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
			{
				std::string tmpstr = gb_config.channel_nvr_id[i];

				GB28181_DBG_PRINT(DBG_GB28181_INFO, "id =%s, len=%d,i=%d, c=%s, len=%d, cmd = %s, cmd_len =%d \n", dev_id.c_str(), dev_id.size(), i,
					tmpstr.c_str(), tmpstr.size(), cmd.c_str(), cmd.size());
				if (tmpstr == dev_id)
				{
					if(cmd.size() != 16)
					{						
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "the PTZCmd is error!\n");
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = 0;
						cbptr->sip_resp_code = e_resp_bad_request;
						resp_cb(sh, cbptr);
						return;
					}
					
					std::vector<char> in;
					for (unsigned int j = 0; j < cmd.size(); j++ )
					{
						in.push_back(cmd[j]);
					}

					std::vector<unsigned char> decode_buf;
					decode_buf.reserve(hl::crypto::hex::decode_out_size<unsigned char>(in));					

					if (hl::crypto::hex::decode(in, std::back_inserter(decode_buf)))
					{
						for ( unsigned int k = 0; k < decode_buf.size(); k++)
						{
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "vc[%d]=%x\n", k, decode_buf[k]);
						}
						home_pos::instance().reset_count(i);
						ptz_ctrl(i, decode_buf);
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = 1;
						cbptr->sip_resp_code = e_resp_ok;
						resp_cb(sh, cbptr);
						return;
					}
					break;
				}
			}
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 0;
			cbptr->sip_resp_code = e_resp_forbidden;
			resp_cb(sh, cbptr);
		}

		inline void handle_control_guard_cmd(const boost::property_tree::ptree &tree, msg_respon_func resp_cb, sip_head &shead)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			std::string cmd;
			int sn;
			std::string dev_id;
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();

			try
			{
				cmd = tree.get<std::string>("Control.GuardCmd");
				sn = tree.get<int>("Control.SN");
				dev_id = tree.get<std::string>("Control.DeviceID");
			}
			catch (std::exception& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
				return;
			}
			
			std::string devive_id = gb_config.device_id;
			if(dev_id == devive_id )
			{
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "id =%s, len=%d, sn=%d\n", dev_id.c_str(), dev_id.size(),sn);
				pt::ptree proot;
				std::ostringstream ostr;
				const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
				pt::ptree &subt = proot.add_child("Response", pt::ptree());
				subt.put("CmdType", "DeviceControl");
				subt.put("SN", sn);
				subt.put("DeviceID", dev_id);
				subt.put("Result", "OK");
				pt::write_xml(ostr, proot, xs);
				boost::shared_ptr< std::string > ss = boost::make_shared<std::string>(ostr.str());
				boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
				cbptr->need_send_ok = 1;
				cbptr->sip_resp_code = e_resp_ok;
				resp_cb(ss, cbptr);
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{	
					if (cmd == "SetGuard")//start alarm report
					{
						 GB28181_DBG_PRINT(DBG_GB28181_INFO, " ResetGuard!\n");
						 alarm_notify::notify_info info;
						 info._nte = alarm_notify::e_notify_guard;
						 info._resp_cb = resp_cb;
						 info._ch = i;
						 info._start_time = 0;
						 info._end_time = 0;
						 info._subscribe_callId = shead.call_id;
						alarm_notify::instance().start(info);
					}
					else if (cmd == "ResetGuard") // close alarm report
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, " ResetGuard!\n");
						alarm_notify::instance().stop_guard_alarm(i);
					}
				}
                return;
			}
			else
			{		
				for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					std::string devstr = gb_config.channel_nvr_id[i];
					if ( devstr == dev_id)
					{
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "id =%s, len=%d,i=%d, c=%s, sn=%d\n", dev_id.c_str(), dev_id.size(), i,
							devstr.c_str(),sn);

						pt::ptree proot;
						std::ostringstream ostr;
						const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
						pt::ptree &subt = proot.add_child("Response", pt::ptree());
						subt.put("CmdType", "DeviceControl");
						subt.put("SN", sn);
						subt.put("DeviceID", dev_id);
						subt.put("Result", "OK");
						pt::write_xml(ostr, proot, xs);
						boost::shared_ptr< std::string > ss = boost::make_shared<std::string>(ostr.str());
						boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
						cbptr->need_send_ok = 1;
						cbptr->sip_resp_code = e_resp_ok;
						resp_cb(ss, cbptr);
						if (cmd == "SetGuard")//start alarm report
						{
							 GB28181_DBG_PRINT(DBG_GB28181_INFO, " ResetGuard!\n");
							 alarm_notify::notify_info info;
							 info._nte = alarm_notify::e_notify_guard;
							 info._resp_cb = resp_cb;
							 info._ch = i;
							 info._start_time = 0;
							 info._end_time = 0;
							 info._subscribe_callId = shead.call_id;
							alarm_notify::instance().start(info);
						}
						else if (cmd == "ResetGuard") // close alarm report
						{

							GB28181_DBG_PRINT(DBG_GB28181_INFO, " ResetGuard!\n");
							alarm_notify::instance().stop_guard_alarm(i);
						}
						return;
					}
				}
			}
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 0;
			cbptr->sip_resp_code = e_resp_forbidden;
			resp_cb(sh, cbptr);
		}
		inline void handle_control_alarm_cmd(const boost::property_tree::ptree &tree, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			std::string cmd;
			std::string dev_id;
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();
			std::string alarm_method, alarm_type;
			try
			{
				cmd = tree.get<std::string>("Control.AlarmCmd");
				//sn = tree.get<int>("Control.SN");
				dev_id = tree.get<std::string>("Control.DeviceID");
				alarm_method = tree.get<std::string>("Control.Info.AlarmMethod");
				alarm_type = tree.get<std::string>("Control.Info.AlarmType");
			}
			catch (std::exception& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
				return;
			}
			boost::shared_ptr< std::string > ss = boost::make_shared<std::string>();
			for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
			{
				std::string tmpstr = gb_config.channel_nvr_id[i];
				if (tmpstr == dev_id)
				{
					if (cmd == "ResetAlarm")
						alarm_notify::instance().alarm_reset(i);

					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					cbptr->need_send_ok = 1;
					cbptr->sip_resp_code = e_resp_ok;
					resp_cb(ss, cbptr);
					return;
				}
			}
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 1;
			cbptr->sip_resp_code = e_resp_forbidden;
			resp_cb(ss, cbptr);
		}
		
		inline void handle_control_iframe_cmd(const boost::property_tree::ptree &tree, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			std::string cmd;
			std::string dev_id;
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();

			try
			{
				cmd = tree.get<std::string>("Control.IFameCmd");
				//sn = tree.get<int>("Control.SN");
				dev_id = tree.get<std::string>("Control.DeviceID");
			}
			catch (std::exception& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
				return;
			}

			boost::shared_ptr< std::string > ss = boost::make_shared<std::string>();
			bool ok = false;
			int i = 0;
			if (strcmp(dev_id.c_str(), gb_config.device_id) == 0)
			{
				ok = true;
			}
			else
			{
				for ( i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
				{
					std::string tmpstr = gb_config.channel_nvr_id[i];
					if (tmpstr == dev_id)
					{
						ok = true;
						break;
					}
				}
			}
			if (ok)
			{
				IFrame::instance().insert_IFrame(dev_id, true);
				boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
				cbptr->need_send_ok = 1;
				cbptr->sip_resp_code = e_resp_ok;
				resp_cb(ss, cbptr);
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "Iframe start\n");
			}
			else
			{
				boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
				cbptr->need_send_ok = 1;
				cbptr->sip_resp_code = e_resp_forbidden;
				resp_cb(ss, cbptr);
			}
		}

		inline void handle_control_dragzoom_in_cmd(const boost::property_tree::ptree &tree, msg_respon_func resp_cb)
		{
#if 0
			int sn = 0, Length = 0, Width = 0, midx = 0, midy = 0 ,lx =0, ly = 0;
			bool enable_flag = false;
			std::string dev_id;

			try
			{
				sn = tree.get<int>("Control.SN");
				dev_id = tree.get<std::string>("Control.DeviceID");
				Length = tree.get<int>("Control.DragZoomIn.Length");
				Width = tree.get<int>("Control.DragZoomIn.Width");
				midx = tree.get<int>("Control.DragZoomIn.MidPointX");
				midy = tree.get<int>("Control.DragZoomIn.MidPointY");
				lx = tree.get<int>("Control.DragZoomIn.LengthX");
				ly = tree.get<int>("Control.DragZoomIn.LengthY");
			}
			catch (std::exception& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
				return;
			}
			for (int i = 0; i < cfg_get_channel_num(); ++i)
			{
				std::string tmpstr = pgMainThread->m_pSysPara->GB28181Conf.channel_nvr_id[i];

				GB28181_DBG_PRINT(DBG_GB28181_INFO, "id =%s, len=%d,i=%d, c=%s, len=%d\n", dev_id.c_str(), dev_id.size(), i,
					tmpstr.c_str(), tmpstr.size());

				if (tmpstr == dev_id)
				{
// 					pt::ptree proot;
// 					std::ostringstream ostr;
// 					const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
// 					pt::ptree &subt = proot.add_child("Response", pt::ptree());
// 					subt.put("CmdType", "DeviceControl");
// 					subt.put("SN", sn);
// 					subt.put("DeviceID", dev_id);
// 					subt.put("Result", "OK");
// 					pt::write_xml(ostr, proot, xs);
// 					boost::shared_ptr< std::string > ss = boost::make_shared<std::string>(ostr.str());
// 					resp_cb(ss, true, e_resp_ok);

					return;
				}
			}
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 0;
			cbptr->sip_resp_code = e_resp_forbidden;
			resp_cb(sh, cbptr);
#endif
		}
		inline void handle_control_dragzoom_out_cmd(const boost::property_tree::ptree &tree, msg_respon_func resp_cb)
		{

		}


		inline void handle_control_homeposition_cmd(const boost::property_tree::ptree &tree, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			std::string cmd;
			int sn = 0, tm = 0, index = 0;
			bool enable_flag = false;
			std::string dev_id;

			try
			{
				sn = tree.get<int>("Control.SN");
				dev_id = tree.get<std::string>("Control.DeviceID");
				tm = tree.get<int>("Control.HomePosition.ResetTime");
				index = tree.get<int>("Control.HomePosition.PresetIndex");
				enable_flag = tree.get<bool>("Control.HomePosition.Enabled");
			}
			catch (std::exception& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
				return;
			}
			for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
			{
				std::string tmpstr = gb_config.channel_nvr_id[i];

				GB28181_DBG_PRINT(DBG_GB28181_INFO, "id =%s, len=%d,i=%d, c=%s\n", dev_id.c_str(), dev_id.size(), i,
					tmpstr.c_str());

				if (tmpstr == dev_id)
				{
					home_pos::instance().start(index, tm, i, enable_flag);
				
					gb28181_interface::PTZ_CTRL_INFO_GB_S info;
					bzero(&info, sizeof(info));
					if (index > 0 && index < 255 && enable_flag)
					{
						info.PresetNo = index;
						info.Channel = i;
						gb28181_interface::do_PtzControl(gb28181_interface::CMD_PTZ_GOTO_POINT, info);
					}

					pt::ptree proot;
					std::ostringstream ostr;
					const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
					pt::ptree &subt = proot.add_child("Response", pt::ptree());
					subt.put("CmdType", "DeviceControl");
					subt.put("SN", sn);
					subt.put("DeviceID", dev_id);
					subt.put("Result", "OK");
					pt::write_xml(ostr, proot, xs);
					boost::shared_ptr< std::string > ss = boost::make_shared<std::string>(ostr.str());
					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					cbptr->need_send_ok = 1;
					cbptr->sip_resp_code = e_resp_ok;
					resp_cb(ss, cbptr);

					return;
				}
			}
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 0;
			cbptr->sip_resp_code = e_resp_forbidden;
			resp_cb(sh, cbptr);
		}

		inline void handle_control_devconfig(const boost::property_tree::ptree &tree, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			int sn = 0, expir = 0, h_interval = 0, h_count = 0;
			std::string dev_id, dev_name;

			try
			{
				sn = tree.get<int>("Control.SN");
				dev_id = tree.get<std::string>("Control.DeviceID");
				dev_name = tree.get<int>("Control.BasicParam.Name");
				expir = tree.get<int>("Control.BasicParam.Expiration");
				h_interval = tree.get<bool>("Control.BasicParam.HearBeatInterval");
				h_count = tree.get<bool>("Control.BasicParam.HearBeatCount");
			}
			catch (std::exception& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
				return;
			}
			boost::shared_ptr< std::string > ss = boost::make_shared<std::string>();

			pt::ptree proot;
			std::ostringstream ostr;
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
			pt::ptree &subt = proot.add_child("Response", pt::ptree());
			subt.put("CmdType", "DeviceControl");
			subt.put("SN", sn);
			subt.put("DeviceID", dev_id);
			if (strcmp(dev_id.c_str(), gb_config.device_id) == 0)
			{
				std::string utf8name;
				gb2312_to_utf8((char*)dev_name.c_str(), utf8name);
				if (EOK != strcpy_s(gb_config.dev_name, sizeof(gb_config.dev_name), utf8name.c_str()))
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "strcpyerror\n");
				gb_config.expires = expir;
				gb_config.heartbeatTime = h_interval;
				gb_config.maxtimeouts = h_count;
				int ret = 0;
                if (0 == gb28181_interface::GB28181CheckPara(gb_config, false)) {
					gb28181_interface::gb_SaveFlash((char *)gb_config.server_ip,(void *)&gb_config, gb28181_interface::RS_GB28181);
                }

				if (ret == 0)
				{
					subt.put("Result", "OK");
					pt::write_xml(ostr, proot, xs);
					boost::shared_ptr< std::string > st = boost::make_shared<std::string>(ostr.str());
					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					cbptr->need_send_ok = 1;
					cbptr->sip_resp_code = e_resp_ok;
					resp_cb(st,cbptr);
				}
				else
				{
					subt.put("Result", "ERROR");
					pt::write_xml(ostr, proot, xs);
					boost::shared_ptr< std::string > st = boost::make_shared<std::string>(ostr.str());
					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					cbptr->need_send_ok = 1;
					cbptr->sip_resp_code = e_resp_bad_request;
					resp_cb(st, cbptr);
				}
				return;
			}
			else
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "not found did\n");
		}
		inline void handle_control_cmd(const std::string &v, const boost::property_tree::ptree &tree, const std::string &body, msg_respon_func resp_cb, sip_head &shead)
		{
			if (v == "DeviceControl")
			{
				//GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv request,body=%s\n",body.c_str());
				if (body.find("RecordCmd") != std::string::npos)
				{
					handle_control_record_cmd(tree, resp_cb);
				}
				else if (body.find("PTZCmd") != std::string::npos)
				{
					handle_control_ptz_cmd(tree, resp_cb);
				}
				else if (body.find("GuardCmd") != std::string::npos)
				{
					handle_control_guard_cmd(tree, resp_cb, shead);
				}
				else if (body.find("AlarmCmd") != std::string::npos)
				{
					handle_control_alarm_cmd(tree, resp_cb);
				}
				else if (body.find("IFameCmd") != std::string::npos)
				{
					handle_control_iframe_cmd(tree, resp_cb);
				}
				else if (body.find("DragZoomIn") != std::string::npos)
				{
					handle_control_dragzoom_in_cmd(tree, resp_cb);
				}
				else if (body.find("DragZoomOut") != std::string::npos)
				{
					handle_control_dragzoom_out_cmd(tree, resp_cb);
				}
				else if (body.find("HomePosition") != std::string::npos)
				{
					handle_control_homeposition_cmd(tree, resp_cb);
				}
				else if (body.find("Boot") != std::string::npos)
				{
					std::string cmd;
					int sn;
					std::string dev_id;
				
					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					try
					{
						cmd = tree.get<std::string>("Control.TeleBoot");
						sn = tree.get<int>("Control.SN");
						dev_id = tree.get<std::string>("Control.DeviceID");
					}
					catch (std::exception& e)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
						cbptr->need_send_ok = 0;
						cbptr->sip_resp_code = e_resp_forbidden;
						boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();
						resp_cb(sh, cbptr);
						return;
					}
					pt::ptree proot;
					std::ostringstream ostr;
					const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
					pt::ptree &subt = proot.add_child("Response", pt::ptree());
					subt.put("CmdType", "DeviceControl");
					subt.put("SN", sn);
					subt.put("DeviceID", dev_id);
					subt.put("Result", "OK");
					pt::write_xml(ostr, proot, xs);
					boost::shared_ptr< std::string > st = boost::make_shared<std::string>(ostr.str());
					cbptr->need_send_ok = 0;
					cbptr->sip_resp_code = e_resp_ok;
					resp_cb(st, cbptr);
                	gb28181_interface::RestartMachine();
				}
				else
				{
					boost::shared_ptr<std::string> ss = boost::make_shared<std::string>();
					boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
					cbptr->need_send_ok = 0;
					cbptr->sip_resp_code = e_resp_forbidden;
					resp_cb(ss, cbptr);
				}
			}
			else if (v == "DeviceConfig")
			{
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "devconfig\n");
				handle_control_devconfig(tree, resp_cb);
			}
		}

		inline void handle_Notify_cmd(const std::string &v, const boost::property_tree::ptree &tree, const std::string &body, msg_respon_func resp_cb)
		{
			gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
			std::string cmd;
			int sn;
			std::string src_id, trt_id;
			#if 0
			try
			{
				cmd = tree.get<std::string>("Notify.CmdType");
				sn = tree.get<int>("Notify.SN");
				src_id = tree.get<std::string>("Notify.SourceID");
				trt_id = tree.get<std::string>("Notify.TargetID");
			}
			catch (std::exception& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml error\n");
				return;
			}
			#endif
			
			if (!get_xml_value(tree, cmd, "Notify.CmdType",false))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml-Notify.CmdType error\n");
				return;
			}
			if (!get_xml_value(tree, sn, "Notify.SN",false))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml-Notify.SN error\n");
				return;
			}
			if (!get_xml_value(tree, src_id, "Notify.SourceID",false))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml-Notify.SourceID error\n");
				return;
			}
			if (!get_xml_value(tree, trt_id, "Notify.TargetID",false))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get xml-Notify.TargetID error\n");
				return;
			}
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "get xml cmd = %s, sn = %d, src_id = %s, trt_id = %s \n", cmd.c_str(), sn, src_id.c_str(), trt_id.c_str());
			
			pt::ptree proot;
			std::ostringstream ostr;
			const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
			pt::ptree &subt = proot.add_child("Response", pt::ptree());
			subt.put("CmdType","Broadcast");
			subt.put("SN", sn);
			subt.put("DeviceID", trt_id);
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			{
            #if defined(A01_PROJECT)
				CObjectLock lock(&pgMainThread->m_talkLock);
				if (-2 != pgMainThread->m_TalkCh)
				{
					subt.put("Result", "ERROR");
					cbptr->sip_resp_code = e_resp_bad_request;
				}
				else
            #endif
				{
					bool is_ok = false;
					for (int i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
					{
						hl::mutex::scoped_lock lock(audio_id::instance()._mut_vid);
						if (strlen(gb_config.channel_nvr_id[i]) > 0
							&&( strcmp(trt_id.c_str(), gb_config.channel_nvr_id[i]) == 0 || trt_id == audio_id::instance()._vid[i])
							&& (gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_HALF) || gb28181_interface::hasAbility(i, gb28181_interface::ABILITY_TYPE_TALK_FULL)))
						{
							is_ok = true;
							cbptr->dualk_id.dualk_ch = i;
							break;
						}
					}
					if (!is_ok)
					{
						if (strcmp(trt_id.c_str(), gb_config.device_id) == 0)
						{
							is_ok = true;
							cbptr->dualk_id.dualk_ch = gb28181_interface::get_device_channel_num();
						}
					}
					//is_ok = true;
					if (is_ok)
					{
						cbptr->sip_resp_code = e_resp_ok;
						subt.put("Result", "OK");
						cbptr->dualk_id.src_id = src_id;
						cbptr->dualk_id.tart_id = trt_id;
						//cbptr->dualk_id.tart_id = "34020000001320000001";
						cbptr->is_dualk = true;
					}
					else
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "nvr or ipc not support dualk\n");
						subt.put("Result", "ERROR");
						cbptr->sip_resp_code = e_resp_bad_request;
						cbptr->is_dualk = false;
					}
				}
			}
				
			pt::write_xml(ostr, proot, xs);
			boost::shared_ptr< std::string > st = boost::make_shared<std::string>(ostr.str());
			cbptr->msg_type = E_msg_sip_invite;
			cbptr->need_send_ok = 1;
			
			resp_cb(st, cbptr);
		}

	}


	namespace pt = boost::property_tree;

	inline void handle_xml_intf(boost::shared_ptr<std::string> body, msg_respon_func resp_cb, sip_head &shead)
	{
		pt::ptree tree;
		try
		{
			std::istringstream sism;
			sism.str(*body);
			pt::read_xml(sism, tree);
		}
		catch (std::exception& e)
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse xml failed:%s, body=%s\n", e.what(), body->c_str());
			return ;
		}
		std::string out;
		if (get_xml_value(tree, out,"Query.CmdType", false))
		{
			__detail::handle_query_cmd(out, tree, resp_cb, shead);
		}
		else if (get_xml_value(tree, out, "Control.CmdType", false))
		{
			__detail::handle_control_cmd(out, tree, *body, resp_cb, shead);
		}
		else if(get_xml_value(tree, out, "Notify.CmdType"))
		{
			__detail::handle_Notify_cmd(out, tree, *body, resp_cb);
		}
		else if(get_xml_value(tree, out, "Response.CmdType"))
		{
			__detail::handle_response_cmd(out,tree,resp_cb, shead);
		}
		else
			GB28181_DBG_PRINT(DBG_GB28181_ERR, " xml not found any valid keystr body=%s\n", body->c_str());

	}
	enum playback_ctrl_e
	{
		e_playback_stop = 0,
		e_playback_pause = 1,
		e_playback_play = 2,
		e_playback_scale,
		e_playback_seek,
		e_playback_seek_scale,
		e_playback_none,
	};
	struct play_info
	{
		std::string call_id;
		std::string ch_id;    //subject(gb28181 K index)
		std::string sender_sn;//subject(gb28181 K index)
		std::string server_id;//subject(gb28181 K index)
		std::vector<unsigned short> vpayload;
		std::string ssrc;
		std::string connect_type;
		std::string remote_ip;
		std::string local_ip;
		std::string dev_id;
		std::string transaction_type;
		std::string download_speed;
		msg_respon_func resp_cb;
		msg_respon_func playEnd_cb;
		boost::shared_ptr<cb_info> _cbinfo;
		bool is_udp;
		int play_type;  //0:preview,1:playback,3:download
		unsigned short  remote_port;
		unsigned short  send_port;
		unsigned short  dualk_port;

		unsigned int start_time;
		unsigned int end_time;
		int av_type; //0:audio+video,1:audio
		int ch;
		int dualk_ch;
		int encode_video_type;
		int width;
		int height;
		int framerate;
		int encode_audio_type;
		int samplerate;
		bool is_invite_control_streamtype;
		int stream_type;
		bool is_ipv4;
		bool is_bye;
		playback_ctrl_e pc;
		float scale;
		int range;
		int info_cseq;
		bool is_run;
		hl::mutex mut;
		unsigned long long audio_pts;
		int parse_sdp;
		play_info()
		{
			is_udp = true;
			play_type = 0;
			remote_port = 0;
			send_port = 55554;
			dualk_port = 55553;
			start_time = 0;
			end_time = 0;
			av_type = 0;
			ch = 0;
			dualk_ch = -1;
			encode_video_type = 0;
			width = 0;
			height = 0;
			framerate = 0;
			encode_audio_type = 0;
			samplerate = 0;
			stream_type = -1;
			is_ipv4 = true;
			is_bye = false;
			pc = e_playback_play;
			scale = 0;
			range = 0;
			info_cseq = 0;
			is_run = false;
			download_speed = "1";
			audio_pts = 0;
			is_invite_control_streamtype = false;
			parse_sdp = 0;
		}
	};
	class gb28181_play_ctrl
	{
		boost::container::map<std::string, boost::shared_ptr<play_info> > pinfo;
		hl::mutex _mut;
	public:
		bool erase_same_pinfo(const boost::shared_ptr<play_info> p)
		{	
			hl::mutex::scoped_lock lock(_mut);
			for (BOOST_AUTO(it, pinfo.begin()); it != pinfo.end(); ++it)
			{
				if ((it->second->play_type == p->play_type && it->second->ch == p->ch
					&& it->second->start_time == p->start_time 
					&& it->second->end_time == p->end_time)
					|| it->first == p->call_id )
				{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "the same req exist, ch=%d, pch=%d, itcid=%s, pcid=%s\n",
							it->second->ch, p->ch,
							it->first.c_str(),
							p->call_id.c_str());

						it->second->is_bye = true;
						pinfo.erase(it);
						return true;									
				}
			}
			return false;
		}
		boost::shared_ptr<play_info> get_play_info(const std::string &call_id)
		{
			hl::mutex::scoped_lock lock(_mut);
			BOOST_AUTO(it, pinfo.find(call_id));
			if ( it != pinfo.end())
			{
				return it->second;
			}
			return boost::shared_ptr<play_info>();
		}

		void insert_play_info(const std::string &call_id, const boost::shared_ptr<play_info> po)
		{
			hl::mutex::scoped_lock lock(_mut);
			BOOST_AUTO(it, pinfo.find(call_id));
			if (it != pinfo.end())
			{
				it->second = po;
			}
			else
			{
				pinfo.insert(std::pair<std::string, boost::shared_ptr<play_info> >(call_id, po));
			}
		}
		void erase_play_info(const std::string &call_id)
		{
			hl::mutex::scoped_lock lock(_mut);
			BOOST_AUTO(it, pinfo.find(call_id));
			if (it == pinfo.end())
			{
				return;
			}
			it->second->is_bye = true;
			pinfo.erase(it);
		}
		void clear_play_info()
		{
			hl::mutex::scoped_lock lock(_mut);
			for (BOOST_AUTO(it, pinfo.begin()); it != pinfo.end(); ++it)
			{
				it->second->is_bye = true;
			}
			pinfo.clear();
		}
	};

	inline static gb28181_play_ctrl &play_ctrl()
	{
		static 	gb28181_play_ctrl s_instance;
		return s_instance;
	}

	inline 	void get_playback_va_info(boost::shared_ptr<play_info> pinfo)
	{
		RfsFrameInterface *_prfs;
		RfsFrameInterface::FrameS _playbackframe;
		hl::json::document jdoc;
		_prfs = RfsFrameInterface::create();
		if (_prfs == NULL)
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "create reader failed\n");
			return;
		}
		RfsFrameInterface::SearchInfo parm;
		struct tm stm, etm;
		time_t Tmptime = 0;
		int ret = TimeZoneChange(gb28181_interface::get_NTP_TimeZone());

		Tmptime = pinfo->start_time + ret;
		gmtime_r(&Tmptime, &stm);
		parm.startTime.year = stm.tm_year + 1900;
		parm.startTime.month = stm.tm_mon + 1;
		parm.startTime.day = stm.tm_mday;
		parm.startTime.hour = stm.tm_hour;
		parm.startTime.minute = stm.tm_min;
		parm.startTime.second = stm.tm_sec;

		Tmptime = pinfo->end_time + ret;
		gmtime_r(&Tmptime, &etm);
		parm.endTime.year = etm.tm_year + 1900;
		parm.endTime.month = etm.tm_mon + 1;
		parm.endTime.day = etm.tm_mday;
		parm.endTime.hour = etm.tm_hour;
		parm.endTime.minute = etm.tm_min;
		parm.endTime.second = etm.tm_sec;

		parm.picflag = 0;
		parm.chn = pinfo->ch;
		parm.streamType = pinfo->stream_type;
		parm.recordType = 0xFFFFFFFF;
		parm.recordId = -1;
		parm.diskEventId = -1;
		if (_prfs->start(parm))
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "create reader failed\n");
			_prfs->release();
			return;
		}
		int count = 50;
		while (count--)
		{
			int s32Ret = _prfs->getFrame(_playbackframe);
			if (s32Ret != 0)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get data return\n");
				break;
			}
			else
			{
				const RSFrameHead *head = static_cast<const RSFrameHead *>(_playbackframe.pFrameHead);
				if (head == NULL)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get data error\n");
					break;
				}
				if (head->FrameType == RSIFrame)
				{
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "video-enc=%d\n", head->EncodeType);
					pinfo->encode_video_type = head->EncodeType;
					pinfo->width = head->VideoHead.Width;
					pinfo->height = head->VideoHead.Height;
					pinfo->framerate = head->VideoHead.FrameRate;
				}
				if (head->FrameType == RSAFrame)
				{
					pinfo->encode_audio_type = head->EncodeType;
					pinfo->samplerate = head->AudioHead.SampleRate;
				}
			}
		}
		if (_prfs != NULL)
			_prfs->release();
	}


	inline void get_va_info(const boost::shared_ptr<play_info> pinfo)
	{
		if(pinfo->play_type == 0)
		{
			boost::format f("gb28181_%1%_%2%_ch%3%_%4%_%5%");
			f % pinfo->ch_id % pinfo->stream_type % pinfo->ch % pinfo->remote_ip % pinfo->remote_port;

			hl::json::document doc;

			doc.AddMember("type", "av", doc.GetAllocator());
			hl::json::Value object_node_id(hl::json::kObjectType);
			object_node_id.AddMember("channel", pinfo->ch, doc.GetAllocator());
			object_node_id.AddMember("type", pinfo->stream_type, doc.GetAllocator());
			doc.AddMember("id", object_node_id, doc.GetAllocator());

			hl::json::Value object_node_info(hl::json::kObjectType);
			//hl::json::Value reader(f.str(),f.size(),doc.GetAllocator);
			rapidjson::GenericValue<rapidjson::UTF8<> > reader(f.str().c_str(), f.size(), doc.GetAllocator());
			//reader.SetString(f.str(), f.size(), doc.GetAllocator());
			object_node_info.AddMember("reader", reader, doc.GetAllocator());
			doc.AddMember("info", object_node_info, doc.GetAllocator());
			rs_buffer::asyn_read rd;
			if (!rd.start(doc))
			{
				return;
			}
			boost::tuple<hl::shared_buffer, hl::shared_buffer> encode_info = rd.get_encode_info();
			if (RSFrameHead *rh = (RSFrameHead*)encode_info.get<0>().data())
			{
				pinfo->encode_video_type = rh->EncodeType;
			}
			if (RSFrameHead *rh = (RSFrameHead*)encode_info.get<1>().data())
			{
				pinfo->encode_audio_type = rh->EncodeType;
			}
			
			rd.stop();
		}
		else if (pinfo->play_type == 1)
		{
			get_playback_va_info(pinfo);
		}
	}

	inline void handle_invite_intf( boost::shared_ptr<play_info> pinfo,  msg_respon_func resp_cb)
	{
		gb28181_interface::GB28181Param_interface_s gb_config = gb28181_interface::get_config_param();
		if(pinfo->parse_sdp == -1)
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "the invite's sdp parsed error\n");
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 0;
			cbptr->sip_resp_code = e_resp_bad_request;
			resp_cb(sh, cbptr);
			return;
		}
		int i;
		std::string tmpstr;
		for ( i = 0; i < gb28181_interface::get_device_channel_num(); ++i)
		{
			tmpstr = gb_config.channel_nvr_id[i];
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "i=%d, devcid=%s, reqcid=%s\n", i, gb_config.channel_nvr_id[i],
				pinfo->ch_id.c_str());

			if (tmpstr == pinfo->ch_id)
			{
				break;
			}
		}
		pinfo->ch = i;
		pinfo->send_port = gb_config.stream_port + i;
		pinfo->stream_type = gb_config.streamtype;
		if (pinfo->stream_type > 2 || pinfo->stream_type < 0)
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "param streamtype =%d, error\n", gb_config.streamtype);
			pinfo->stream_type = 1;
		}
		if (pinfo->remote_port == 0)
			pinfo->remote_port = gb_config.server_port;
		if (i == gb28181_interface::get_device_channel_num())
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "488 cfg_get_channel_num() = %d, i = %d ********** 1 ********\n", gb28181_interface::get_device_channel_num(), i);
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 0;
			cbptr->sip_resp_code = e_resp_not_accept;
			resp_cb(sh, cbptr);
			return;
		}

		gb28181_interface::ChnStatus_gb28181_e chnSt;
		chnSt = gb28181_interface::get_channel_state(i);
		gb28181_interface::Stream_gb28181_t gb_MainStream;
		gb28181_interface::get_MainStream_info(pinfo->ch, gb_MainStream);
		gb28181_interface::Stream_gb28181_t gb_SubStream;
		gb28181_interface::get_SubStream_info(pinfo->ch, gb_SubStream);
		if (chnSt != gb28181_interface::CHN_ONLINE
			|| (pinfo->av_type == 1 && gb_MainStream.audio[i] == 0))
		{
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "488  chnSt = %d, av_type = %d, audio = %d  i = %d************* 2 *************\n",chnSt, pinfo->av_type, gb_MainStream.audio[i],i);
			boost::shared_ptr<std::string> sh = boost::make_shared<std::string>();
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 0;
			cbptr->sip_resp_code = e_resp_not_accept;
			resp_cb(sh, cbptr);
			return;
		}

		get_va_info(pinfo);

		std::string out_str;
		out_str += "v=0\r\n";
		out_str += boost::str(boost::format("o=%1% 0 0 IN IP4 %2%\r\n")% pinfo->ch_id  % pinfo->local_ip);
		out_str += "s=hw_nvr\r\n";
		out_str += boost::str(boost::format("c=IN IP4 %1%\r\n")%pinfo->local_ip);
		if (pinfo->play_type == 0)
		{
			out_str += "t=0 0\r\n";
		}
		else if (pinfo->play_type == 1 || pinfo->play_type == 3)
		{
			RfsFrameInterface::SearchInfo parm;
			struct tm stm, etm;
			time_t Tmptime = 0;
			int ret = TimeZoneChange(gb28181_interface::get_NTP_TimeZone());

			Tmptime = pinfo->start_time + ret;
			gmtime_r(&Tmptime, &stm);
			parm.startTime.year = stm.tm_year + 1900;
			parm.startTime.month = stm.tm_mon + 1;
			parm.startTime.day = stm.tm_mday;
			parm.startTime.hour = stm.tm_hour;
			parm.startTime.minute = stm.tm_min;
			parm.startTime.second = stm.tm_sec;

			Tmptime = pinfo->end_time + ret;
			gmtime_r(&Tmptime, &etm);
			parm.endTime.year = etm.tm_year + 1900;
			parm.endTime.month = etm.tm_mon + 1;
			parm.endTime.day = etm.tm_mday;
			parm.endTime.hour = etm.tm_hour;
			parm.endTime.minute = etm.tm_min;
			parm.endTime.second = etm.tm_sec;

			GB28181_DBG_PRINT(DBG_GB28181_INFO, "req start %d.%d.%d:%d-%d-%d, end %d.%d.%d:%d-%d-%d, cid=%s\n",
				parm.startTime.year, parm.startTime.month, parm.startTime.day,
				parm.startTime.hour, parm.startTime.minute, parm.startTime.second,
				parm.endTime.year, parm.endTime.month, parm.endTime.day,
				parm.endTime.hour, parm.endTime.minute, parm.endTime.second, pinfo->call_id.c_str());

			out_str += boost::str(boost::format("t=%1% %2%\r\n") % pinfo->start_time %pinfo->end_time);
		}
		if (pinfo->av_type == 0)
		{
// 			if (pinfo->encode_video_type >= RSVideoEncodeH265)
// 			{
// 				out_str += boost::str(boost::format("m=video %1% %2% 108\r\n") % pinfo->send_port %pinfo->transaction_type);
// 				out_str += "a=rtpmap:108 H265/90000\r\n";
// 			}
// 			else
// 			{
				out_str += boost::str(boost::format("m=video %1% %2% 96\r\n") % pinfo->send_port %pinfo->transaction_type);
				out_str += "a=rtpmap:96 PS/90000\r\n";
			//}
		}
		else
		{
			out_str += boost::str(boost::format("m=audio %1% %2% 8\r\n") % pinfo->send_port %pinfo->transaction_type);
			if(gb28181_interface::get_ipc_AudioEncode(i) == 1)
				out_str += "a=rtpmap:8 PS/8000\r\n"; // G711A
			else if(gb28181_interface::get_ipc_AudioEncode(i) == 2)
				out_str += "a=rtpmap:0 PS/8000\r\n";// G711U
			else
				out_str += "a=rtpmap:8 PS/8000\r\n";
		}

		out_str += "a=sendonly\r\n";
		out_str += boost::str(boost::format("a=downloadspeed:%1%\r\n") % pinfo->download_speed);
		//out_str += boost::str(boost::format("a=rtpmap:%1% PS/90000\r\n")%pinfo->vpayload[0]);
		if (!pinfo->is_udp)
		{
			out_str += "a=setup:active\r\n";
		}
		play_ctrl().erase_same_pinfo(pinfo);
		
		play_ctrl().insert_play_info(pinfo->call_id, pinfo);
		
		if (pinfo->ssrc.empty())
		{
			if(pinfo->play_type == 0)
				pinfo->ssrc = boost::str(boost::format("010000100%1%") % pinfo->ch);
			else
				pinfo->ssrc = boost::str(boost::format("110000100%1%") % pinfo->ch);
		}
		out_str += boost::str(boost::format("y=%1%\r\n") % pinfo->ssrc);
		std::string res;
		int enc = 0, fps = 0, bitrateType = 0, brate = 0, audio = 0;
		if (pinfo->play_type == 0)
		{
			if (gb_config.streamtype == 0)
			{
				res = get_resolution(gb_MainStream.resolution[i].w, gb_MainStream.resolution[i].h);
				if (gb_MainStream.videoEncType[i] == 0)
					enc = 2;
				else if (gb_MainStream.videoEncType[i] == 1)
					enc = 5;
				fps = gb_MainStream.fps[i];
				bitrateType = gb_MainStream.bitrateType[i];

				if (bitrateType == 1)
					brate = gb28181_interface::GetStreamBitRates(0, gb_MainStream.bitrate[i]);
				else
					brate = gb_MainStream.CustomBitrate[i];
				audio = gb_MainStream.audio[i];
			}
			else
			{
				res = get_resolution(gb_SubStream.resolution[i].w, gb_SubStream.resolution[i].h);
				if (gb_SubStream.videoEncType[i] == 0)
					enc = 2;
				else if (gb_SubStream.videoEncType[i] == 1)
					enc = 5;
				fps = gb_SubStream.fps[i];
				bitrateType = gb_SubStream.bitrateType[i];
				if (bitrateType == 1)
					brate = gb28181_interface::GetStreamBitRates(1, gb_SubStream.bitrate[i]);
				else
					brate = gb_SubStream.CustomBitrate[i];
				audio = gb_SubStream.audio[i];
			}
			int audio_type = 1, audio_samplerate = 6, audio_bitrate = 1;
			if (audio)
			{
				if (gb28181_interface::get_ipc_AudioEncode(i) == 1 || gb28181_interface::get_ipc_AudioEncode(i) == 2)
				{
					audio_type = 1;
					audio_bitrate = 4;
					audio_samplerate = 1;
				}
				else
				{
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "audioenc=%d,notsupport\n", gb28181_interface::get_ipc_AudioEncode(i));
				}
			}

			if (audio)
				out_str += boost::str(boost::format("f=v/%1%/%2%/%3%/%4%/%5%a/%6%/%7%/%8%\r\n") % enc%res%fps%bitrateType%brate%audio_type%audio_bitrate%audio_samplerate);
			else
				out_str += boost::str(boost::format("f=v/%1%/%2%/%3%/%4%/%5%a///\r\n") % enc%res%fps%bitrateType%brate);
		}
		else
		{
			res = get_resolution(pinfo->width, pinfo->height);
			if (pinfo->encode_video_type <= RSVideoH264FFMPEG)
				enc = 2;
			else if (pinfo->encode_video_type >= RSVideoEncodeH265)
				enc = 5;
			if(pinfo->encode_audio_type == 0)
				out_str += boost::str(boost::format("f=v/%1%/%2%/%3%//a///\r\n") % enc%res%pinfo->framerate);
			else
				out_str += boost::str(boost::format("f=v/%1%/%2%/%3%//a/1/6/1\r\n") % enc%res%pinfo->framerate);
		}
		if(pinfo->is_invite_control_streamtype)
			out_str += boost::str(boost::format("a=streamnumber:%1%\r\n") % pinfo->stream_type);
		
		GB28181_DBG_PRINT(DBG_GB28181_INFO, "invite respon outstr=\n%s", out_str.c_str());

		pinfo->playEnd_cb = resp_cb;  
		boost::shared_ptr<std::string> ss = boost::make_shared<std::string>(out_str);
		boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
		pinfo->_cbinfo = cbptr;
		cbptr->need_send_ok = false;
		cbptr->msg_type = E_msg_sip_respon;
		cbptr->sip_resp_code = e_resp_ok;
		resp_cb(ss, cbptr);
	}

	class stream :public hl::strand::cpu, public boost::enable_shared_from_this<stream>,public boost::asio::coroutine
	{

	private:
		class c_udp : public hl::strand::cpu,public boost::enable_shared_from_this<c_udp>
			{
				hl::mutex _mtux;
				bool _is_open;
				int _use_count;
				boost::asio::steady_timer _timer;	
			public:
				boost::asio::ip::udp::socket _udpfd;
				boost::asio::ip::udp::socket _rtcp_udp;

				c_udp() :_timer(get_strand()), _udpfd(get_strand()),_rtcp_udp(get_strand())
				{
					_is_open = false;
					_use_count = 0;
				}
				~c_udp()
				{
					
				}
				void close_udp_sock()
				{
					hl::mutex::scoped_lock lock(_mtux);

					if (_use_count > 0)
						_use_count--;
					if (_use_count == 0)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "udp socket close\n");
						_udpfd.close();

						_is_open = false;
					}
				}
				void open_rtcp(std::string localip, int local_port)
				{
					boost::system::error_code recrcode, berror;
					boost::asio::ip::udp::endpoint endp =
						boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(localip), local_port+1);

					_rtcp_udp.open(boost::asio::ip::udp::v4(), recrcode);
					if (recrcode)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "udp socket open error\n");
					}
					_rtcp_udp.bind(endp, berror);
					if (berror)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "bind socket error\n");
						_rtcp_udp.close();
					}
				}
				bool open_udpsock( std::string localip, int local_port)
				{
					hl::mutex::scoped_lock lock(_mtux);
					if (_is_open)
					{
						_use_count++;
						return true;
					}
					boost::system::error_code recrcode, berror,seterror;
					boost::asio::ip::udp::endpoint endp =
						boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(localip), local_port);
					
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "local_ip=%s, sendp=%d\n", localip.c_str(), local_port);
					_udpfd.open(boost::asio::ip::udp::v4(), recrcode);
					if (recrcode)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "udp socket open error\n");
					
						return false;
					}
					_udpfd.set_option(boost::asio::ip::udp::socket::reuse_address(true), seterror);
					if(seterror)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "udp reuse_address error\n");
						return false;
					}
					_udpfd.bind(endp, berror);
					if (berror)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "bind socket error\n");
						_udpfd.close();
						return false;
					}
					//open_rtcp(localip, local_port);
					_is_open = true;
					_use_count++;
					return true;
				}
				static c_udp &instance()
				{
					static c_udp st;
					return st;
				}
			};
		
		void close_internal()
		{
			if (_dead)
				return;
			GB28181_DBG_PRINT(DBG_GB28181_ERR, "stream close\n");

			_dead = true;
			if (_pl->play_type == 0)
				_ar.stop();
			if (_prfs != NULL)
				_prfs->release();
			play_ctrl().erase_play_info(_call_id);

			if (_pl->is_udp)
			{
				_udp_fd->close_udp_sock();				
				return;
			}
				
			if(!get_map().empty())
				get_map().erase(_pl->remote_port);

			if (get_map().empty())
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "stream closed\n");

				boost::shared_ptr<stream> ptr = boost::shared_ptr<stream>();
				get_acceptr(0, ptr)->stop();
				get_acceptr(0, ptr).reset();
			}
			if (_socket_ptr)
				_socket_ptr->close();
		}

		void on_timeout()
		{
			if (_dead)
				return;
			if (_pl->is_bye)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "byebye\n");

				close_internal();
				return;
			}
			if (++_tickt > 5)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "timeout\n");
				close_internal();
				return;
			}
			start_timer();
		}

		void start_timer()
		{
			if (_dead)
				return;
            _timer.expires_from_now(std::chrono::seconds(1));
			_timer.async_wait(HL_STRAND_BIND(&stream::on_timeout, shared_from_this()));
		}

		void sended_cb(const boost::system::error_code& error, std::size_t bytes_transferred)
		{
			HL_STRAND_ENSURE(&stream::sended_cb, shared_from_this(),error,bytes_transferred);
			if (_dead)
				return;

			if (error)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "udp=%d,send error, %s, sendlen=%d, seq=%u,tf=%u!\n", _pl->is_udp, error.message().c_str(), _rtp_info.sendLen, _rtp_info.lastSn, bytes_transferred);
				close_internal();
				return;
			}

			_tickt = 0;
			if (_pl->play_type == 0)
			{
				send_preview_data();
			}
			else if (_pl->play_type == 1 || _pl->play_type == 3)
				send_playback_data();
		}

		boost::container::vector<boost::asio::const_buffer> prepare_for_send_msg(char *data, int len) const
		{
			boost::container::vector<boost::asio::const_buffer> mb;

			mb.reserve(1);
			boost::asio::const_buffer b1(data, len);
			mb.push_back(b1);
			return mb;
		}

		void send_preview_data()
		{
			if (_dead)
				return;
#include <boost/asio/yield.hpp>

			
			bool have_hisi_head;
			int audio_len;
			reenter(this)
			{
				while (1)
				{
					_pslen = 0;
					_market = 0;
					_sendpacklen = 0;
					_pos = 0;
				    have_hisi_head = false;
					audio_len = 0;
					pdata = static_cast<const char*>(_sbuf.data()) + sizeof(RSFrameHead);
					head = static_cast<const RSFrameHead*>(_sbuf.data());
					if (head->VideoHead.FrameRate > 0 && head->FrameType != RSAFrame)
						_pts += (90000 / head->VideoHead.FrameRate);
					else
					{
						if(_pl->audio_pts == 0)
						_audio_pts = random() % 100 + 123;
						else
						{
							unsigned int ptsdiff = (head->Pts - _pl->audio_pts) / 1000 * (head->AudioHead.SampleRate / 1000);
							_audio_pts += ptsdiff;
						}
						_pl->audio_pts = head->Pts;
						short* temp_audio_head = (short *)(pdata);
						if (temp_audio_head[0] == 0x0100 && temp_audio_head[1] == (short)((head->FrameSize - 4) >> 1))
							have_hisi_head = true;
						if (have_hisi_head)
						{
							pdata += 4;
							audio_len = _sbuf.size() - sizeof(RSFrameHead) - 4;
						}
						else
							audio_len = _sbuf.size() - sizeof(RSFrameHead);
					}
				
					if(__detail::IFrame::instance().get_IFrame(_pl->ch_id))
					{
						if (head->FrameType == RSIFrame)
						{		
							_pslen = pMsgManege->PESPacket_I_frame(pdata, _sbuf.size() - sizeof(RSFrameHead), _buf.get(), 25, 1280, 720, 7, (_pl->encode_video_type <= 2) ? 0 : 1, _pts);
							__detail::IFrame::instance().erase_IFrame(_pl->ch_id);						
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "find the IFrame,ch_id = %s!\n", _pl->ch_id.c_str());
						}
					}
					else
					{

						if (head->FrameType == RSAFrame)
						{
							_pslen = pMsgManege->PESPacket_Audio_frame(pdata, audio_len, _buf.get(), 0, _pts);
						}
						else if (head->FrameType == RSIFrame)
						{
							_pslen = pMsgManege->PESPacket_I_frame(pdata, _sbuf.size() - sizeof(RSFrameHead), _buf.get(), 25, 1280, 720, 7, (_pl->encode_video_type <= 2) ? 0 : 1, _pts);
						}
						else
							_pslen = pMsgManege->PESPacket_P_frame(pdata, _sbuf.size() - sizeof(RSFrameHead), _buf.get(), head->VideoHead.FrameRate, (_pl->encode_video_type <= 2) ? 0 : 1, _pts);

					}

					while (_pslen > 0)
					{
						_sendpacklen = (_pslen > NAL_FRAGMENTATION_SIZE_TE) ? NAL_FRAGMENTATION_SIZE_TE : _pslen;
						if (_pslen <= NAL_FRAGMENTATION_SIZE_TE)
							_market = 1;
						else
							_market = 0;
						if (_pl->is_udp)
							pMsgManege->RSlib_RTP_UdpPacket(_vbuf.data(), &_rtp_info, _pts, _rtp_info.lastSn, _market, 0, _sendpacklen, _buf.get() + _pos, _vbuf.size());
						else
							pMsgManege->RSlib_RTP_TcpPacket(_vbuf.data(), &_rtp_info, _pts, _rtp_info.lastSn, _market, 0, _sendpacklen, _buf.get() + _pos, _vbuf.size());

						_rtp_info.lastSn++;
                        if (_pl->is_udp)
							yield _udp_fd->_udpfd.async_send_to(prepare_for_send_msg(_vbuf.data(), _rtp_info.sendLen), _udp_end, HL_STRAND_BIND(&stream::sended_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
						else
							yield _socket_ptr->async_write(prepare_for_send_msg(_vbuf.data(), _rtp_info.sendLen), HL_STRAND_BIND(&stream::sended_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
                        _pslen -= _sendpacklen;
						_pos += _sendpacklen;
					}
					yield preview_handle();
				}
			}
#include <boost/asio/unyield.hpp>
		}
		
		void preveiw_read_callback_internal(const rs_buffer::weak_buffer& wb)
		{
			if (_dead)
				return;
			_sbuf = wb;
			const unsigned char *pos = static_cast<const unsigned char *>(_sbuf.data());
			if (pos == NULL)
			{
				//close_internal();
                GB28181_DBG_PRINT(DBG_GB28181_ERR, "the pos is null!\n");
				get_preview_reader();
				return;
			}
			const RSFrameHead *pHead = static_cast<const RSFrameHead *>(_sbuf.data());
			if (pHead->FrameType == 'M')
			{
				preview_handle();
				return;
			}
			if (_buf_len < _sbuf.size() + 2048)
			{
				_buf_len = _sbuf.size() + 2048;
				char *p = (char*)malloc(_buf_len);
				if (!p)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "malloc error\n");
					close_internal();
					return;
				}
				_buf = boost::shared_ptr<char>(p, &free);
			}
			_rtp_info.pt = _pl->vpayload[0];
			my_lexical_cast(_pl->ssrc, _rtp_info.ssrc);
			send_preview_data();
		}

		void preveiw_callback(const rs_buffer::weak_buffer& wb)
		{
			HL_STRAND_ENSURE(&stream::preveiw_callback, shared_from_this(), wb);
			preveiw_read_callback_internal(wb);
		}

		void preview_handle()
		{
            _ar.read(HL_STRAND_BIND(&stream::preveiw_callback, shared_from_this(), std::placeholders::_1));
		}
		void get_preview_reader()
		{
			if (_dead)
				return;
			_tickt = 0;
			using namespace rapidjson;
			static unsigned long long uuid;
			bool doc_flag = false;
			uuid++;
			boost::format f("gb28181_%1%_%2%_ch%3%_%4%_%5%");
			f % _pl->remote_ip.c_str() % _pl->remote_port % _pl->ch % _pl->stream_type % uuid;
			
			hl::json::document doc;
			hl::json::document doc_1;
			doc.AddMember("type", "av", doc.GetAllocator());
			hl::json::Value object_node_id(hl::json::kObjectType);
			object_node_id.AddMember("channel", _pl->ch, doc.GetAllocator());
			object_node_id.AddMember("type", _pl->stream_type, doc.GetAllocator());
			doc.AddMember("id", object_node_id, doc.GetAllocator());

			hl::json::Value object_node_info(hl::json::kObjectType);
			GenericValue<UTF8<> > reader(f.str().c_str(), f.size(), doc.GetAllocator());
			object_node_info.AddMember("reader", reader, doc.GetAllocator());
			doc.AddMember("info", object_node_info, doc.GetAllocator());

			if (!_ar.start(doc))
			{
				doc_flag = true;
				if(_pl->stream_type == 0)
					_pl->stream_type = 1;
				else
					_pl->stream_type = 0;				
				uuid++;	
				f % _pl->remote_ip.c_str() % _pl->remote_port % _pl->ch % _pl->stream_type % uuid;
				doc_1.AddMember("type", "av", doc_1.GetAllocator());
				hl::json::Value object_node_id_1(hl::json::kObjectType);
				object_node_id_1.AddMember("channel", _pl->ch, doc_1.GetAllocator());
				object_node_id_1.AddMember("type", _pl->stream_type, doc_1.GetAllocator());
				doc_1.AddMember("id", object_node_id_1, doc_1.GetAllocator());

				hl::json::Value object_node_info_1(hl::json::kObjectType);
				GenericValue<UTF8<> > reader(f.str().c_str(), f.size(), doc_1.GetAllocator());
				object_node_info_1.AddMember("reader", reader, doc_1.GetAllocator());
				doc_1.AddMember("info", object_node_info_1, doc_1.GetAllocator());
				GB28181_DBG_PRINT(DBG_GB28181_ERR, " change the preview's streamType = %d\n", _pl->stream_type);
				if(!_ar.start(doc_1))
				{
					close_internal();
					return;
				}
			}
			if(!doc_flag)
				hl::json::string jstr(doc);
			else
				hl::json::string jstr(doc_1);
			GB28181_DBG_PRINT(DBG_GB28181_INFO, " startreaddata\n");
			preview_handle();
		}
		void start_preview()
		{
			if (_pl->is_udp)
			{
				if(!_udp_fd->open_udpsock(_pl->local_ip, _pl->send_port))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get udpsocket error\n");
					close_internal();
					return;
				}
									
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "remote_ip=%s, sendp=%d\n", _pl->remote_ip.c_str(), _pl->remote_port);
				if(_pl->remote_ip.empty())
				{					
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "error, the remotr_ip is NULL!\n");
					return; 
				}
				_udp_end = boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(_pl->remote_ip), _pl->remote_port);

				get_preview_reader();
			}
			else
			{
				if (_pl->connect_type.empty())
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "unkonw type\n");
					return;
				}
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "ctype=%s, sendp=%d\n", _pl->connect_type.c_str(), _pl->send_port);
				if (_pl->connect_type == "active")
				{
					get_acceptr(_pl->remote_port, shared_from_this());
					//_accept_ptr = hl::acceptor::create(_pl->send_port, false,HL_STRAND_BIND(&stream::active_connect_come_internal,shared_from_this(),_1));
				}
				else if (_pl->connect_type == "passive")
				{
					if(_pl->remote_ip.empty())
					{					
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "error, the remotr_ip is NULL!\n");
						return; 
					}
					boost::asio::ip::tcp::endpoint endp =
						boost::asio::ip::tcp::endpoint(boost::asio::ip::address::from_string(_pl->remote_ip), _pl->remote_port);
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "tcp passvie start,connect rip=%s, rpo=%d\n", _pl->remote_ip.c_str(), _pl->remote_port);

					_socket_ptr = hl::socket::create();
                    _socket_ptr->get_sock().async_connect(endp,HL_STRAND_BIND(&stream::passive_connected,shared_from_this(), std::placeholders::_1));
				}
				else
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "don't konw ctype\n");
					return;
				}

			}
			start_timer();
		}


		void passive_connected(const boost::system::error_code& error)
		{
			if (error)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "connect error\n");
				close_internal();
				return;
			}
// 			BOOST_AUTO(endpoint, _socket_ptr->get_sock().local_endpoint());
// 			int _remote_port = endpoint.port();
			if (_dead)
				return;
			if (_pl->play_type == 0)
				get_preview_reader();
			else if (_pl->play_type == 1 || _pl->play_type == 3)
				create_playback_reader();
		}
		
		int get_playback_data()
		{
			int s32Ret = 0;
 GETAG:
			s32Ret = _prfs->getFrame(_playbackframe);
			if (s32Ret != 0)
			{
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "get data return\n");

				return 1;
			}
			else
			{
				head = static_cast<const RSFrameHead *>(_playbackframe.pFrameHead);
				if (head == NULL)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get data error\n");
					return 1;
				}
				if(head->FrameType != RSIFrame && head->FrameType != RSPFrame && head->FrameType != RSAFrame)
					goto GETAG;
				pdata = static_cast<const char *>(_playbackframe.pFrameHead) + sizeof(RSFrameHead);

			}
			if (_buf_len < head->FrameSize + sizeof(RSFrameHead) + 2048)
			{
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "oldlen=%u,newlen=%u\n", _buf_len, head->FrameSize + sizeof(RSFrameHead) + 2048);

				_buf_len = head->FrameSize + sizeof(RSFrameHead) + 2048;
				char *p = (char*)malloc(_buf_len);
				if (!p)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "malloc error\n");
					return 1;
				}

				_buf = boost::shared_ptr<char>(p, &free);
			}

			return 0;
		}
		void playback_ctrl_respon(playback_ctrl_e ct, int ecode = 200)
		{
			std::string rstr;
			switch (ecode)
			{
			case 200:
				rstr += "RTSP/1.0 200 OK\r\n";
				break;
			case 457:
				rstr += "RTSP/1.0 457 Invalid Range\r\n";
				break;
			default:
				break;
			}

			rstr += boost::str(boost::format("CSeq: %1%\r\n") % _pl->info_cseq);
			boost::shared_ptr<std::string> sstr = boost::make_shared<std::string>(rstr);
			boost::shared_ptr<cb_info> cbptr = boost::make_shared<cb_info>();
			cbptr->need_send_ok = 0;
			cbptr->sip_resp_code = e_resp_ok;
			_pl->resp_cb(sstr, cbptr);
		}
		bool _reget_data = false;
		int _count_frame = 0;
		float _sleep_total = 0;
		void send_playback_data()
		{
			if (_dead)
				return;
			_tickt = 0;
			bool have_hisi_head;
			int audio_len;
#include <boost/asio/yield.hpp>
			reenter(this)
			{
				while (!_pl->is_bye)
				{
					if (get_playback_data())
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "get data error\n");
						pt::ptree proot;
						std::ostringstream ostr;
						const pt::xml_writer_settings<pt::ptree::key_type> &xs = pt::xml_writer_settings<pt::ptree::key_type>((pt::ptree::key_type::value_type)(' '), 1, boost::property_tree::xml_parser::widen<pt::ptree::key_type>("GB2312"));
						pt::ptree &subt = proot.add_child("Notify", pt::ptree());
						subt.put("CmdType","MediaStatus");
						subt.put("SN", "8");
						subt.put("DeviceID", _pl->ch_id);
						subt.put("NotifyType", "121");
						pt::write_xml(ostr, proot, xs);
						boost::shared_ptr<std::string> st = boost::make_shared<std::string>(ostr.str());
						_pl->_cbinfo->need_send_ok = 0;
						_pl->_cbinfo->msg_type = E_msg_sip_notify_message;
						_pl->_cbinfo->MediaStatu_flag = true;
						_pl->playEnd_cb(st,_pl->_cbinfo);  
						close_internal();
						return;
					}
					_market = 0;
					_sendpacklen = 0;
					_pos = 0;
					have_hisi_head = false;
					audio_len = 0;
					if (head->FrameType == RSAFrame )
					{		
						_audio_pts += 320;
						_sleep_count = 0;
						short* temp_audio_head = (short *)(pdata);
						if (temp_audio_head[0] == 0x0100 && temp_audio_head[1] == (short)((head->FrameSize - 4) >> 1))
							have_hisi_head = true;
						if (have_hisi_head)
						{
							pdata += 4;
							audio_len = head->FrameSize - 4;
						}
						else
							audio_len = head->FrameSize;
						_sleep_count = 0;
					}
					else
					{
						if (_last_pts != 0)
						{
							_pts += 90 * (head->Pts - _last_pts) / 1000;
							_sleep_count = (head->Pts - _last_pts) / 1000;
							_sleep_count *= 0.7;
							_last_pts = head->Pts;
						}
						else
						{
							_last_pts = head->Pts;
							_sleep_count = 0;
						}
					}
					if(__detail::IFrame::instance().get_IFrame(_pl->ch_id))
					{
						if (head->FrameType == RSIFrame)
						{		
							_pslen = pMsgManege->PESPacket_I_frame(pdata, head->FrameSize, _buf.get(), 25, 1280, 720, 7, (head->EncodeType <= 2) ? 0 : 1, _pts);
							__detail::IFrame::instance().erase_IFrame(_pl->ch_id);						
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "find the IFrame,ch_id = %s!\n", _pl->ch_id.c_str());
						}
						else
							continue;
					}
					else
					{
						
						if (head->FrameType == RSAFrame)
						{
							_pslen = pMsgManege->PESPacket_Audio_frame(pdata, audio_len , _buf.get(), 0, _audio_pts);
						}
						else if (head->FrameType == RSIFrame)
						{
							_pslen = pMsgManege->PESPacket_I_frame(pdata, head->FrameSize, _buf.get(), 25, 1280, 720, 7, (head->EncodeType <= 2) ? 0 : 1, _pts);
						}
						else
							_pslen = pMsgManege->PESPacket_P_frame(pdata, head->FrameSize, _buf.get(), head->VideoHead.FrameRate, (head->EncodeType <= 2) ? 0 : 1, _pts);

					}
					
					while (!_pl->is_bye)
					{
						if (_pl->pc == e_playback_scale)
						{
							if (_pl->scale > 0 && _pl->scale <= 2 )
							{
								_sleep_count /= _pl->scale;
								if (_pl->resp_cb)
								{
									playback_ctrl_respon(e_playback_scale);
									hl::mutex::scoped_lock lock(_pl->mut);
									_pl->resp_cb = NULL;
								}

							}
							else
							{
								if (_pl->resp_cb)
								{
									playback_ctrl_respon(e_playback_scale);
									hl::mutex::scoped_lock lock(_pl->mut);
									_pl->resp_cb = NULL;
								}

								if(_pl->scale)
									_sleep_count /= _pl->scale;			
							}
						}
						else if (_pl->pc == e_playback_play)
						{
							if (_pl->resp_cb)
							{
								playback_ctrl_respon(e_playback_play);
								hl::mutex::scoped_lock lock(_pl->mut);
								_pl->resp_cb = NULL;
							}
						}
						else if (_pl->pc == e_playback_pause)
						{
							if (_pl->resp_cb)
							{
								playback_ctrl_respon(e_playback_pause);
								hl::mutex::scoped_lock lock(_pl->mut);
								_pl->resp_cb = NULL;
							}
							GB28181_DBG_PRINT(DBG_GB28181_INFO, "pause\n");
							yield start_playback_timer(1000);
							continue;
						}
						else if (_pl->pc == e_playback_seek)
						{
							if (_pl->resp_cb)
							{
							
								if (_pl->range)
								{
									struct tm stm;
									time_t Tmptime = 0;
									int ret = TimeZoneChange(gb28181_interface::get_NTP_TimeZone());

									Tmptime = _pl->start_time + ret + _pl->range;
									gmtime_r(&Tmptime, &stm);
									RfsFrameInterface::RecordTimeS parm;
									_pts = 90 * _pl->range*1000;
									parm.year = stm.tm_year + 1900;
									parm.month = stm.tm_mon + 1;
									parm.day = stm.tm_mday;
									parm.hour = stm.tm_hour;
									parm.minute = stm.tm_min;
									parm.second = stm.tm_sec;
									GB28181_DBG_PRINT(DBG_GB28181_INFO, " udp playback localport = %d,remoteport = %d, ch = %d, this = %p, seq =%d, pts = %d\n", _pl->send_port, _pl->remote_port,_pl->ch ,this, _rtp_info.lastSn, _pts);
									if (_prfs->seek(parm) < 0)
									{
										GB28181_DBG_PRINT(DBG_GB28181_ERR, "seek error\n");
										playback_ctrl_respon(e_playback_seek, 457);
										close_internal();
										return;
									}
									_last_pts = 0;
									_reget_data = true;
								}

								playback_ctrl_respon(e_playback_seek);
								hl::mutex::scoped_lock lock(_pl->mut);
								_pl->resp_cb = NULL;
								_pl->range = 0;
							}
						}
						else if (_pl->pc == e_playback_stop)
						{
							playback_ctrl_respon(e_playback_stop);

							close_internal();
							return;
						}
						else if (_pl->pc == e_playback_seek_scale)
						{
							if (_pl->resp_cb)
							{
								if (_pl->range)
								{
									struct tm stm;
									time_t Tmptime = 0;
									int ret = TimeZoneChange(gb28181_interface::get_NTP_TimeZone());

									Tmptime = _pl->start_time + ret + _pl->range;
									
									_pts = 90 * _pl->range*1000;
									gmtime_r(&Tmptime, &stm);
									RfsFrameInterface::RecordTimeS parm;

									parm.year = stm.tm_year + 1900;
									parm.month = stm.tm_mon + 1;
									parm.day = stm.tm_mday;
									parm.hour = stm.tm_hour;
									parm.minute = stm.tm_min;
									parm.second = stm.tm_sec;
									GB28181_DBG_PRINT(DBG_GB28181_INFO, " udp playback localport = %d,remoteport = %d, ch = %d, this = %p, seq =%d, pts = %d\n", _pl->send_port, _pl->remote_port,_pl->ch ,this, _rtp_info.lastSn, _pts);
									if (_prfs->seek(parm) < 0)
									{
										GB28181_DBG_PRINT(DBG_GB28181_ERR, "seek error\n");
										playback_ctrl_respon(e_playback_seek, 457);

										close_internal();
										return;
									}
									_last_pts = 0;
									_reget_data = true;
								}
								playback_ctrl_respon(e_playback_scale);
								hl::mutex::scoped_lock lock(_pl->mut);
								_pl->range = 0;
								_pl->resp_cb = NULL;
							}
							
							if (_pl->scale > 0  )
								_sleep_count /= _pl->scale;
						}
						break;
					}
					
					if (_reget_data)
					{
						_reget_data = false;
						continue;
					}
					if (_pl->play_type == 3)
					{
						if (atoi(_pl->download_speed.c_str()) > 0)
						{
							_sleep_count /= atoi(_pl->download_speed.c_str());
							if (head->FrameType == RSAFrame)
								_sleep_count /= atoi(_pl->download_speed.c_str());
						}
					}
					
					if (_sleep_count > 25 && _sleep_count < 10*1000 )
						yield start_playback_timer(_sleep_count);
				
					else if(  _sleep_count > 0 && _sleep_count < 26 )
					{
						_count_frame ++;
						_sleep_total = _sleep_count * _count_frame;
						if(_sleep_total > 25)
						{
							_count_frame = 0;
							yield start_playback_timer(_sleep_total);
						}
					}

					if (head->FrameType == RSIFrame)
						GB28181_DBG_PRINT(DBG_GB28181_INFO, "pc=%d,slep=%f, scal=%f, this=%p, cid=%s\n",
							_pl->pc, _sleep_count, _pl->scale, this, _call_id.c_str());
					while (_pslen > 0)
					{
						_sendpacklen = (_pslen > NAL_FRAGMENTATION_SIZE_TE) ? NAL_FRAGMENTATION_SIZE_TE : _pslen;
						if (_pslen <= NAL_FRAGMENTATION_SIZE_TE)
							_market = 1;
						else
							_market = 0;
						if (_pl->is_udp)
							pMsgManege->RSlib_RTP_UdpPacket(_vbuf.data(), &_rtp_info, (head->FrameType == RSAFrame) ? _audio_pts : _pts, _rtp_info.lastSn, _market, 0, _sendpacklen, _buf.get() + _pos, _vbuf.size());
						else
							pMsgManege->RSlib_RTP_TcpPacket(_vbuf.data(), &_rtp_info, (head->FrameType == RSAFrame) ? _audio_pts : _pts, _rtp_info.lastSn, _market, 0, _sendpacklen, _buf.get() + _pos, _vbuf.size());

						_rtp_info.lastSn++;
 
                        if (_pl->is_udp)
							yield _udp_fd->_udpfd.async_send_to(prepare_for_send_msg(_vbuf.data(), _rtp_info.sendLen), _udp_end, HL_STRAND_BIND(&stream::sended_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
						else
							yield _socket_ptr->async_write(prepare_for_send_msg(_vbuf.data(), _rtp_info.sendLen), HL_STRAND_BIND(&stream::sended_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
                        _pslen -= _sendpacklen;
						_pos += _sendpacklen;
					}
				}
			}
#include <boost/asio/unyield.hpp>
		}

		void create_playback_reader()
		{
			hl::json::document jdoc;
			_prfs = RfsFrameInterface::create();
			if (_prfs == NULL)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "create reader failed\n");
				close_internal();
				return;
			}
			RfsFrameInterface::SearchInfo parm;
			struct tm stm, etm;
			time_t Tmptime = 0;
			int ret = TimeZoneChange(gb28181_interface::get_NTP_TimeZone());

			Tmptime = _pl->start_time + ret;
			gmtime_r(&Tmptime, &stm);
			parm.startTime.year = stm.tm_year + 1900;
			parm.startTime.month = stm.tm_mon + 1;
			parm.startTime.day = stm.tm_mday;
			parm.startTime.hour = stm.tm_hour;
			parm.startTime.minute = stm.tm_min;
			parm.startTime.second = stm.tm_sec;

			Tmptime = _pl->end_time + ret;
			gmtime_r(&Tmptime, &etm);
			parm.endTime.year = etm.tm_year + 1900;
			parm.endTime.month = etm.tm_mon + 1;
			parm.endTime.day = etm.tm_mday;
			parm.endTime.hour = etm.tm_hour;
			parm.endTime.minute = etm.tm_min;
			parm.endTime.second = etm.tm_sec;

			GB28181_DBG_PRINT(DBG_GB28181_ERR, "StartTime = %d-%d-%d %d:%d:%d, EndTime = %d-%d-%d %d:%d:%d\n",
				parm.startTime.year, parm.startTime.month,parm.startTime.day, parm.startTime.hour, parm.startTime.minute,parm.startTime.second,
				parm.endTime.year, parm.endTime.month, parm.endTime.day, parm.endTime.hour, parm.endTime.minute, parm.endTime.second);
			parm.picflag = 0;
			parm.chn = _pl->ch;
			parm.streamType = _pl->stream_type;
			parm.recordType = 0xFFFFFFFF;
			parm.recordId = -1;
			parm.diskEventId = -1;
			if (_prfs->start(parm))
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "create reader failed\n");
				close_internal();
				return;
			}
			_pc = e_playback_play;

			_rtp_info.pt = _pl->vpayload[0];
			my_lexical_cast(_pl->ssrc, _rtp_info.ssrc);

			send_playback_data();
		}

		void start_playback()
		{
			if (_pl->is_udp)
			{
				if (!_udp_fd->open_udpsock(_pl->local_ip, _pl->send_port))
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "get udpsocket error\n");
					close_internal();
					return;
				}
				_udp_end = boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(_pl->remote_ip), _pl->remote_port);

				create_playback_reader();
			}
			else
			{
				if (_pl->connect_type == "active")
				{
					get_acceptr(_pl->remote_port, shared_from_this());

					//_accept_ptr = hl::acceptor::create(_pl->send_port, false, HL_STRAND_BIND(&stream::active_connect_come_internal, shared_from_this(), _1));
				}
				else
				{
					if(_pl->remote_ip.empty())
					{					
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "error, the remotr_ip is NULL!\n");
						return; 
					}
					boost::asio::ip::tcp::endpoint endp =
						boost::asio::ip::tcp::endpoint(boost::asio::ip::address::from_string(_pl->remote_ip), _pl->remote_port);

					_socket_ptr = hl::socket::create();
                    _socket_ptr->get_sock().async_connect(endp, HL_STRAND_BIND(&stream::passive_connected, shared_from_this(), std::placeholders::_1));
				}
			}
			start_timer();
		}

		void playback_control()
		{
			if (_dead)
				return;

			send_playback_data();
		}

		void start_playback_timer(unsigned int msec)
		{
			if (_dead)
				return;
            _playback_timer.expires_from_now(std::chrono::milliseconds(msec));
			_playback_timer.async_wait(HL_STRAND_BIND(&stream::playback_control, shared_from_this()));
		}
	private:
		bool _dead;
		hl::socket::ptr _socket_ptr;
		boost::asio::steady_timer _timer;
		std::string _call_id;
		boost::shared_ptr<play_info> _pl;
		boost::shared_ptr<c_udp> _udp_fd;
		rs_buffer::asyn_read _ar;
		boost::shared_ptr<char> _buf;
		unsigned int _buf_len;
		unsigned int _pts;
		unsigned int _audio_pts;

		rs_buffer::shared_buffer _sbuf;
		std::vector< char> _vbuf;
		int _tickt;
		RtpUdpSender_t _rtp_info;
		int _pslen;
		int _market;
		int _sendpacklen;
		const char *pdata;
		const RSFrameHead *head;
		unsigned long long _last_pts;
		unsigned int _pos;
		boost::asio::ip::udp::endpoint _udp_end;
		MsgManege *pMsgManege;
		RfsFrameInterface *_prfs;
		RfsFrameInterface::FrameS _playbackframe;
		boost::asio::steady_timer _playback_timer;
		float _sleep_count;
		playback_ctrl_e _pc;
	public:
		stream(const std::string &cid) :   _timer(get_strand()), _call_id(cid), _playback_timer(get_strand())
		{
			_dead = false;
			_buf_len = 0;
			_pts = 0;
			_audio_pts = 0;
			_vbuf.resize(NAL_FRAGMENTATION_SIZE_TE + 64, 0);
			_tickt = 0;
			_pslen = 0;
			_market = 0;
			_sendpacklen = 0;
			_last_pts = 0;
			pMsgManege = MsgManege::Instance();
			_prfs = NULL;
			_sleep_count = 30;
			_pc = e_playback_none;
			_udp_fd = boost::make_shared<c_udp>();
			if (EOK != memset_s(&_rtp_info, sizeof(RtpUdpSender_t), 0, sizeof(RtpUdpSender_t)))
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "memset_s error!\n");

			boost::shared_ptr<play_info> pl = play_ctrl().get_play_info(_call_id);
			if (!pl)
			{
				return;
			}
			_pl = pl;
		}
		~stream()
		{
			GB28181_DBG_PRINT(DBG_GB28181_INFO, " bye this=%p, cid=%s\n", this, _call_id.c_str());
		}
		void active_connect_come_internal(const hl::socket::ptr &p)
		{
			HL_STRAND_ENSURE(&stream::active_connect_come_internal, shared_from_this(), p);

			GB28181_DBG_PRINT(DBG_GB28181_INFO, "active start, ptype=%d\n", _pl->play_type);

			if (_dead)
				return;

			_socket_ptr = p;
			p->stop_security_timer();
			if (_pl->play_type == 0 )
				get_preview_reader();
			else if (_pl->play_type == 1 || _pl->play_type == 3)
				create_playback_reader();
		}

		void start()
		{
			HL_STRAND_ENSURE(&stream::start,shared_from_this());
			GB28181_DBG_PRINT(DBG_GB28181_INFO, " startthis=%p, cid=%s\n", this,_call_id.c_str());
			if (_pl->play_type == 0)
			{
				start_preview();
			}
			else if (_pl->play_type == 1 || _pl->play_type == 3)
			{
				start_playback();
			}
			else
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "not impl type=%d\n", _pl->play_type);
			}
		}
		private:

			static std::map<int, boost::shared_ptr<stream> > &get_map()
			{
				static std::map<int, boost::shared_ptr<stream> > pmap;
				return pmap;
			}

			static void active_connect_come(const hl::socket::ptr &p)
			{
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "active start\n");
				
				boost::shared_ptr<stream> sptr = get_map().find(p->remote_port())->second;
				if (sptr)
					sptr->active_connect_come_internal(p);
				else
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "not found sptr remoteport=%d\n", p->remote_port());
			}
			static hl::acceptor::ptr &get_acceptr(int port, const boost::shared_ptr<stream> ptr)
			{
				static hl::acceptor::ptr accept_ptr;
                if(!accept_ptr) {
                    accept_ptr = hl::acceptor::create(gb28181_interface::get_config_param().stream_port, false, HL_STRAND_BIND(&stream::active_connect_come, std::placeholders::_1));
                }
				if(port != 0)
					get_map().insert(std::pair<int, boost::shared_ptr<stream> >(port, ptr));
				return accept_ptr;
			}

			
	};
	class audio_broadcast :public hl::strand::cpu, public boost::enable_shared_from_this<audio_broadcast>, public boost::asio::coroutine
	{
	private:
		bool _dead;
		int _tickt;
		int _data_len;
		int _audio_frame_len;
		unsigned int _FrameNo;
		const char *_paudio;
		const char *_pdata;
		std::string _cid;
		std::vector<char> _recv_buf;
		std::vector<char> _frame_buf;
		boost::shared_ptr<play_info> _play_info_ptr;
		boost::asio::ip::udp::socket _udp_sock;
		hl::socket::ptr _tcp_socket_ptr;
		boost::asio::steady_timer _timer;
		boost::asio::ip::udp::endpoint _udp_end;

	public:
		audio_broadcast(const std::string &cid):_udp_sock(get_strand()),_timer(get_strand())
		{
			_dead = false;
			_tickt = 0;
			_data_len = 0;
			_audio_frame_len = 0;
			_FrameNo = 0;
			_paudio = NULL;
			_pdata = NULL;
			_play_info_ptr = play_ctrl().get_play_info(cid);
			if (!_play_info_ptr)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "playinfo not found\n");
				_dead = true;
			}
			_cid = cid;
		}
		void close_internal()
		{
			HL_STRAND_ENSURE(&audio_broadcast::close_internal,shared_from_this());
			if (_dead)
				return;
			_dead = true;
			if(_play_info_ptr->is_udp)
				_udp_sock.close();
			_timer.cancel();
			if (_tcp_socket_ptr)
				_tcp_socket_ptr->close();
// 			if (_play_info_ptr->dualk_ch == cfg_get_channel_num())
// 			{
// 				CMediaManage::Instance()->StopDualTalkDec(0);
// 			}
// 			else if (_play_info_ptr->dualk_ch == -1)
// 			{
// 
// 			}
// 			else
// 			{
// 				CIpcManage::Instance()->FStopDualtalk(_play_info_ptr->dualk_ch);
// 			}
// 			CObjectLock lock(&pgMainThread->m_talkLock);
// 			if (pgMainThread->m_TalkState == TALK_BUSY)
// 			{
// 				pgMainThread->m_TalkCh = -2;
// 				pgMainThread->m_TalkState = TALK_IDLE;
// 			}
			net_interface::chat_destroy();
			play_ctrl().erase_play_info(_cid);
		}
	private:
		void on_timeout()
		{
			if (_dead)
				return;
			if (_play_info_ptr->is_bye)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "dualktalk byebye\n");

				close_internal();
				return;
			}
			if (++_tickt > 5)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "dualktalk timeout\n");
				close_internal();
				return;
			}
			start_timer();
		}

		void start_timer()
		{
			if (_dead)
				return;
            _timer.expires_from_now(std::chrono::seconds(1));
			_timer.async_wait(HL_STRAND_BIND(&audio_broadcast::on_timeout, shared_from_this()));
		}
		int _parsed_len = 0; int _offset_len = 0;
		char* parse_rtp_pack()
		{
			
			int csrclen = 0, exheadlen = 0;
			if (_recved_len - _parsed_len < 2)
			{

				_offset_len =  _recved_len - _parsed_len;
				if(_offset_len > 0)
					memmove_s(_recv_buf.data(), _recv_buf.size(), _recv_buf.data()+_parsed_len, _offset_len);
				GB28181_DBG_PRINT(DBG_GB28181_DBG, "recv len=%d, _plen=%d, of=%d\n", _recved_len, _parsed_len, _offset_len);

				return NULL;
			}
			short *st = (short*)(_recv_buf.data() + _parsed_len);

			short rtplen = ntohs(st[0]);
			if (_recved_len - _parsed_len < rtplen + 2)
			{
				_offset_len = _recved_len - _parsed_len;
				if (_offset_len > 0)
					memmove_s(_recv_buf.data(), _recv_buf.size(), _recv_buf.data() + _parsed_len, _offset_len);
				GB28181_DBG_PRINT(DBG_GB28181_DBG, "recv len=%d, rtplen=%d, _plen=%d, of=%d\n", _recved_len, rtplen, _parsed_len, _offset_len);

				return NULL;
			}
			_parsed_len += 2;
			RtpHdr_t *rtpHead = (RtpHdr_t*)(_recv_buf.data()+_parsed_len);
			_data_len = rtplen;
			if (rtpHead->cc != 0)
			{
				csrclen = rtpHead->cc * 4;
				if (rtplen < 14 + csrclen)
				{
					GB28181_DBG_PRINT(DBG_GB28181_DBG, "recv len=%d, rtplen=%d\n", _data_len, rtplen);
					_offset_len = 0;
					return NULL;
				}
			}
			if (rtpHead->x != 0)
			{
				unsigned int *pex = (unsigned int*)(_recv_buf.data()+_parsed_len);
				exheadlen = ((ntohl(pex[3 + rtpHead->cc]) & 0xffff) + 1) * 4;
			}
			if (csrclen + exheadlen + 14 > _data_len)
			{
				_offset_len = 0;

				GB28181_DBG_PRINT(DBG_GB28181_DBG, "recv len=%d, rtplen=%d\n", _data_len, rtplen);
				return NULL;
			}

			char *databuf = _recv_buf.data() + 12 + csrclen + exheadlen + _parsed_len;
			_parsed_len += rtplen;
			if (rtpHead->p == 1)
			{
				int padinglen = _recv_buf[_parsed_len  - 1];
				_data_len -= padinglen;
			}
			//GB28181_DBG_PRINT(DBG_GB28181_INFO, "recv len=%d, rtplen=%d, csr=%d, exh=%d\n", _data_len, rtplen, csrclen,exheadlen);
			_data_len -= 12 + csrclen + exheadlen;
			if (_data_len < 0)
				return NULL;
			return databuf;
		}

		void parse_ps_header(char flag)
		{
			char PS_header[4] = { 0x00 , 0x00 , 0x01 , 0xBA };
			char PS_System_Header[4] = { 0x00 , 0x00 , 0x01 , 0xBB };
			char PS_Map_Header[4] = { 0x00 , 0x00 , 0x01 , 0xBC };
			char PS_Audio_Pes_Header[4] = { 0x00 , 0x00 , 0x01 , 0xC0 };
			if (_data_len < 4)
				return;
			switch (flag)
			{
			case 0xba:
				if (memcmp(_pdata, PS_header, 4) == 0)
				{
					if (_data_len < 14)
						return;
					int st = _pdata[13] & 0x07;
					_data_len -= (14 + st);
					_pdata += 14 + st;
				}
				break;
			case 0xbb:
				if (memcmp(_pdata, PS_System_Header, 4) == 0)
				{
					unsigned short *plen = (unsigned short*)(_pdata + 4);
					unsigned short hlen = ntohs(*plen);
					_data_len -= 6 + hlen;
					_pdata += 6 + hlen;
				}
				break;
			case 0xbc:
				if (memcmp(_pdata, PS_Map_Header, 4) == 0)
				{
					unsigned short *plen = (unsigned short*)(_pdata + 4);
					unsigned short hlen = ntohs(*plen);
					_data_len -= 6 + hlen;
					_pdata += 6 + hlen;
				}
				break;
			case 0xc0:
				if (memcmp(_pdata, PS_Audio_Pes_Header, 4) == 0)
				{
					unsigned short *plen = (unsigned short*)(_pdata + 4);
					unsigned short hlen = ntohs(*plen);
					_data_len -= 6 + hlen;
					int peslen = 0;
					if (_data_len > 0)
					{
						char pts_dts = _pdata[7] & 0xc0;
						char escr = _pdata[7] & 0x20;
						char esrate = _pdata[7] & 0x10;
						char dsm = _pdata[7] & 0x08;
						char addinfo = _pdata[7] & 0x04;
						char crc = _pdata[7] & 0x02;
						char ext = _pdata[7] & 0x01;
						if (pts_dts == 0xc0)
							peslen += 10;
						else if (pts_dts == 0x80)
							peslen += 5;

						if (escr == 0x20)
							peslen += 6;
						if (esrate == 0x10)
							peslen += 3;
						if (dsm == 0x8)
							peslen += 1;
						if (addinfo == 0x4)
							peslen += 1;
						if (crc == 0x2)
							peslen += 2;
						if (ext == 0x1)
						{
							peslen += _pdata[8];
						}
					}
					_audio_frame_len = hlen - peslen;
					_paudio = _pdata + 9 + peslen;
					_pdata += 6 + hlen;
				}
				break;
			default:
				break;
			}
			ps_pack_handle();
		}
		void ps_pack_handle()
		{
#include <boost/asio/yield.hpp>
			reenter(this)
			{
				while (1)
				{
					if (_data_len <= 0)
						return;
					yield parse_ps_header(0xba);
					yield parse_ps_header(0xbb);
					yield parse_ps_header(0xbc);
					yield parse_ps_header(0xc0);
					if (_data_len > 0 && _paudio)
					{
						handle_audio_frame();
					}
					else
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "dalen=%d,pd=null\n", _data_len);
						close_internal();
						return;
					}
				}
			}
#include <boost/asio/unyield.hpp>
		}

		void handle_audio_frame()
		{
// 			RSFrameHead sttmpHead = { 0 };
// 			sttmpHead.FrameSize = _audio_frame_len + 4;
// 			sttmpHead.FrameType = RSAFrame;
// 			sttmpHead.FrameNo = _FrameNo++;
// 			sttmpHead.EncodeType = RSAudioEncodeG711U;
// 			sttmpHead.Time = GetOsU64Time();
// 			sttmpHead.Pts = sttmpHead.Time;
// 			sttmpHead.AudioHead.SampleRate = 8000;
// 			sttmpHead.AudioHead.BitsPerSample = 16;
// 			sttmpHead.AudioHead.Channels = 1;
// 			sttmpHead.AudioHead.PackLen = sttmpHead.FrameSize;
// 			DBG_PRINT(LEVEL_INFO, "lenll=%d, dualk_ch=%d\n", _audio_frame_len, _play_info_ptr->dualk_ch);
// 
// 			_frame_buf.resize(_audio_frame_len + sizeof(RSFrameHead) + 4);
// 
// 			unsigned short *pu16tmpBuf = (unsigned short *)(_frame_buf.data() + sizeof(RSFrameHead));
// 			*pu16tmpBuf = 0x0100;
// 			*(pu16tmpBuf + 1) = _audio_frame_len >> 1;
// 
// 			int err = memcpy_s(_frame_buf.data() + sizeof(RSFrameHead) + 4, _audio_frame_len, _paudio, _audio_frame_len);
// 			if (err != EOK)
// 			{
// 				DBG_PRINT(LEVEL_ERR, "memcpy_s error!\n");
// 			}
			GB28181_DBG_PRINT(DBG_GB28181_DBG, "lenll=%d, dualk_ch=%d\n", _audio_frame_len, _play_info_ptr->dualk_ch);
			if (net_interface::chat_audio_data(_paudio, _audio_frame_len, G711_A) == -1)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "dalen=%d\n", _audio_frame_len);
				close_internal();
			}
			
		}
		int _recved_len = 0;
		void handle_receive(const boost::system::error_code& error,  int bytes_transferred)
		{
			if (_dead)
				return;
			if (error)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "get error\n");
				close_internal();
				return;
			}
			_tickt = 0;
			_recved_len = bytes_transferred;
			_recved_len += _offset_len;
			while (1)
			{

				_pdata = parse_rtp_pack();
				if (_pdata)
				{
					//ps_pack_handle();
					if (net_interface::chat_audio_data(_pdata, _data_len, G711_A) == -1)
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "dalen=%d\n", _audio_frame_len);
						close_internal();
						return;
					}
				}
				else
				{
					_parsed_len = 0;
					break;
				}
			}
			dualk_recv();
		}

		void dualk_recv()
		{
            if(_play_info_ptr->is_udp)
				_udp_sock.async_receive_from(boost::asio::mutable_buffer(_recv_buf.data(), E_max_rtp_len), _udp_end, HL_STRAND_BIND(&audio_broadcast::handle_receive, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			else
				_tcp_socket_ptr->async_read(boost::asio::mutable_buffer(_recv_buf.data()+_offset_len, E_max_rtp_len - _offset_len), HL_STRAND_BIND(&audio_broadcast::handle_receive, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}
public:
	void check_dualk()
	{
// 		{
// 			CObjectLock lock(&pgMainThread->m_talkLock);
// 			if (-2 != pgMainThread->m_TalkCh)
// 			{
// 				GB28181_DBG_PRINT(DBG_GB28181_ERR, "talk bussy\n");
// 				close_internal();
// 				return;
// 			}
// 			if (_play_info_ptr->dualk_ch == cfg_get_channel_num())
// 			{
// 				int ret = CMediaManage::Instance()->StartDualTalkDec(-1);
// 				if (0 != ret)
// 				{
// 					GB28181_DBG_PRINT(DBG_GB28181_ERR, "talk bussy\n");
// 					close_internal();
// 					return;
// 				}
// 				pgMainThread->m_TalkCh = -1;
// 				pgMainThread->m_TalkState = TALK_BUSY;
// 			}
// 			else if (_play_info_ptr->dualk_ch == -1)
// 			{
// 				GB28181_DBG_PRINT(DBG_GB28181_INFO, "not impl\n");
// 				close_internal();
// 				return;
// 			}
// 			else
// 			{
// 				int ret = CIpcManage::Instance()->FStartDualtalk(_play_info_ptr->dualk_ch, true, NULL);
// 				if (0 != ret)
// 				{
// 					GB28181_DBG_PRINT(DBG_GB28181_ERR, "talk bussy\n");
// 					close_internal();
// 					return;
// 				}
// 				pgMainThread->m_TalkCh = _play_info_ptr->dualk_ch;
// 				pgMainThread->m_TalkState = TALK_BUSY;
// 			}
// 		}

		_recv_buf.resize(E_max_rtp_len);
		dualk_recv();

	}
		void start_dualt()
		{
			HL_STRAND_ENSURE(&audio_broadcast::start_dualt, shared_from_this());
			if (_dead)
				return;
			start_timer();
			int ch = 0;
			if (_play_info_ptr->dualk_ch == gb28181_interface::get_device_channel_num()+1)
				ch = 0;
			else
				ch = _play_info_ptr->dualk_ch;
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "startdualttalk ch=%d\n", ch);

			if (net_interface::chat_create(ch) == -1)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "talk bussy ch=%d\n", ch);
				close_internal();
				return;
			}
			if (_play_info_ptr->is_udp)
			{
				boost::system::error_code recrcode, berror;
				boost::asio::ip::udp::endpoint endp =
					boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string(_play_info_ptr->local_ip), _play_info_ptr->dualk_port);

				_udp_sock.open(boost::asio::ip::udp::v4(), recrcode);
				if (recrcode)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "udp socket open error\n");
					return;
				}
				_udp_sock.bind(endp, berror);
				if (berror)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "bind socket error\n");
					return;
				}
				check_dualk();
			}
			else
			{
				if(_play_info_ptr->remote_ip.empty())
				{					
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "error, the remotr_ip is null\n");
					return; 
				}
				boost::asio::ip::tcp::endpoint endp =
					boost::asio::ip::tcp::endpoint(boost::asio::ip::address::from_string(_play_info_ptr->remote_ip), _play_info_ptr->remote_port);

				_tcp_socket_ptr = hl::socket::create();
                _tcp_socket_ptr->get_sock().async_connect(endp, HL_STRAND_BIND(&audio_broadcast::passive_connected, shared_from_this(), std::placeholders::_1));
			}
		}

		void passive_connected(const boost::system::error_code& error)
		{
			if (error)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "connect error");
				close_internal();
				return;
			}

			if (_dead)
				return;
			check_dualk();
		}
	};
		
	inline void handle_ack_msg_intf(const std::string &call_id)
	{
		boost::shared_ptr<play_info> pl = play_ctrl().get_play_info(call_id);
		if (!pl)
		{
			return;
		}
		if (!pl->is_run)
		{
			pl->is_run = true;
			boost::make_shared<stream>(call_id)->start();
		}
	}

}
