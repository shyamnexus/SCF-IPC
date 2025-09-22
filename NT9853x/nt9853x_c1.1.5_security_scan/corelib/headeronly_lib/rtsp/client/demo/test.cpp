#define  BOOST_ASIO_HAS_STD_CHRONO 
#define DEBUG_HL_CALL_STACK
#ifdef _WIN32
#pragma comment(lib, "libcurl.lib")
#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")
#endif

#ifndef _WIN32
#include <hl/version_check/boost_impl.h>
#endif
#include <hl/version_check/rapidjson_impl.h>
#include <rs_buffer/rs_buffer_impl.h>
#include <hl/version_check/curl_impl.h>
#ifndef _WIN32
#include <hl/version_check/openssl_impl.h>
#endif

#include <boost/algorithm/string/find.hpp>

// #define DBG_FROM_FILE // H264 ? H265
#define DBG
// #define TALKONLY 

//#include "../client.h"
#include "../client_impl.h"
#include <hl/net_driver.h>


#define CHANNEL_NUM 1
rs_buffer::asyn_read mSReader[CHANNEL_NUM];
rs_buffer::sync_write g_sync_writeid[CHANNEL_NUM];


rtsp::client_ptr c[CHANNEL_NUM];


void error_callback(const std::string& s)
{
	std::cout << "error_callback: " << std::endl;
}

void write_file(const rs_buffer::weak_buffer& wb, int id)
{
	std::string filename;
	filename = "file" + boost::lexical_cast<std::string>(id);
	FILE* f = fopen(filename.c_str(), "ab+");
	if (f == NULL)
	{
		RTSP_CLIENT_DBG("open file failed");
		return;
	}

	rs_buffer::shared_buffer sb = wb;
	if (sb.data())
	{
		RSFrameHead head;
		memcpy_s(&head, sizeof(head), sb.data(), sizeof(head));
		//if (head.FrameType != 'A')
		{
			printf("FrameNo:%d FrameType:%c Size:%d Ptz:%llu\n",
				head.FrameNo, head.FrameType, head.FrameSize, head.Pts);
		}

		int ret = fwrite(sb.data(), sb.size(), 1, f);
		if (ret <= 0)
		{
			RTSP_CLIENT_DBG("fwrite nalu data failed");
			fclose(f);
			return;
		}
	}

	fclose(f);
	mSReader[id].read(HL_STRAND_BIND(write_file, std::placeholders::_1, id));  // xixi
}

void state_cb(rtsp::client::connect_state state)
{
	std::cout << "state_cb: " << state << std::endl;
}

void stream_info_cb(rtsp::client::stream_param stream_param)
{
	if (stream_param.type == rtsp::client::stream_param::report_type::STREAM)
		std::cout << "[stream_info_cb]width:" << stream_param.width << " height:" << stream_param.height << std::endl;
	else if (stream_param.type == rtsp::client::stream_param::report_type::HAS_AUDIO)
		std::cout << "has_audio:" << stream_param.has_audio << std::endl;
}

void talk_cb(rtsp::client::talkback_result_type t)
{
	std::cout << "talkback_result_type: " << t << std::endl;
}

inline void get_string_from_json_value(rapidjson::Value& json, int size, const char* keys[], std::string* strs[])
{
	for (int k = 0; k < size; k++)
	{
		// std::cout << keys[k] << std::endl;
		if (json.HasMember(keys[k]) && json[keys[k]].IsString())
			*strs[k] = json[keys[k]].GetString();
	}
}

void read_param(rtsp::client::connect_param& param)
{
	FILE* f = fopen("config.json", "rb");
	if (f == NULL)
	{
		RTSP_CLIENT_DBG("Open config file failed!", "config");
		return;
	}

	char buff[10240] = { 0 };
	int rd_len = fread(buff, sizeof(buff), 1, f);
	fclose(f);
	if (rd_len < 0)
	{
		RTSP_CLIENT_DBG("Read config file failed!", "config");
		return;
	}

	rapidjson::Document doc;
	doc.Parse(buff, sizeof(buff));
	do
	{
		if (!doc.IsObject())
			break;

		const char* keys[] = { "usrname", "port", "host", "pswd", "uri" };
		std::string* strs[] = { &param.usrname, &param.port,&param.host,&param.pswd,&param.uri };
		get_string_from_json_value(doc, sizeof(keys) / sizeof(char*), keys, strs);

		if (doc.HasMember("audio") && doc["audio"].IsBool())
			param.audio_flag = doc["audio"].GetBool();
		if (doc.HasMember("trans_mode") && doc["trans_mode"].IsInt())
			param.trans_mode = (rtsp::client::transmission_mode)(doc["trans_mode"].GetInt());
		else
			param.trans_mode = rtsp::client::OVER_TCP;

	} while (0);
}
#if defined(TALKONLY)
void send_talkonly()
{
	FILE* f = fopen("send.g711", "rb");
	if (f == NULL)
	{
		RTSP_CLIENT_DBG("open send.g711 failed");
		return;
	}

	int read_file_pos = 0;
	for (int i = 0;; i++)
	{
		hl::shared_buffer sb;
		sb.allocate(200);

		RSFrameHead rshead;
		memset(&rshead, 0, sizeof(rshead));
		memcpy((void*)&rshead, "RSFmA", 5);
		rshead.AudioHead.PackLen = sb.size() - sizeof(rshead);
		static unsigned long long pts = time(0);
		rshead.Pts = pts;


		int s_ret = fseek(f, read_file_pos, SEEK_SET);
		if (s_ret != 0)
		{
			printf("\033[32m  seek err \033[0m\n");
			break;
		}

		pts += 20;
		memcpy((void*)sb.data(), &rshead, sizeof(rshead));

		int bytes_transferred = fread((char*)sb.data() + sizeof(rshead), 1, rshead.AudioHead.PackLen, f);
		if (bytes_transferred == 0)
		{
			printf("\033[32m  fwrite chnfilename  ERR TEST\033[0m\n");
			break;
		}
		read_file_pos += bytes_transferred;

		if (c[0])
		{
			c[0]->talkonly_send(sb);

			printf("\033[32m  send(%d) %d read_file_pos=%d \033[0m\n", i, sb.size(), read_file_pos);
		}
	}

	fclose(f);
}


void on_report_talkonly(rtsp::client::connect_state_talk state)
{
	if (state == rtsp::client::connect_state_talk::RTSP_CONNECT_SUCC_SEND)
	{
		//	std::thread t(boost::bind(&send));
		//	t.detach();
		send_talkonly();
		printf("connect succ \n");
	}
	;// send();
}

void on_recv_talkonly(std::vector<hl::buffer_view> frame)
{
	if (frame.empty())
	{
		printf("!!!!no data!!!\n");
		return;
	}

	RSFrameHead* pstHeadInfo = (RSFrameHead*)frame.begin()->data();
	if (pstHeadInfo->FrameType != 'A')
		return;


	FILE* f = fopen("file0", "ab+");
	if (f == NULL)
	{
		RTSP_CLIENT_DBG("open file failed");
		return;
	}

	for (auto data : frame)
	{
		int ret = fwrite(data.data(), data.size(), 1, f);
		if (ret <= 0)
		{
			RTSP_CLIENT_DBG("fwrite nalu data failed");
			fclose(f);
			return;
		}
	}
	fclose(f);
	printf("FrameNo:%d FrameType:%c Pts:%llu \n", pstHeadInfo->FrameNo, pstHeadInfo->FrameType, pstHeadInfo->Pts);
}
#endif
int main()
{
	FILE* f = fopen("file0", "wb+");
	fclose(f);

	rs_buffer::init(CHANNEL_NUM * 1024 * 1024 * 10, NULL);
	

#if defined(TALKONLY)

	rtsp::client::connect_param cparam;
	read_param(cparam);
	rtsp::client::connect_param_talk param;

	for (int i = 1; i <= CHANNEL_NUM; i++)
	{
		c[i - 1] = boost::make_shared<rtsp::client>();

		/*param.host = "172.16.8.184";
		param.port = "8000";
		param.uri = "/MainStream?username=admin&password=b79310c35ff2f5101d5b942de0738d6c";
		param.usrname = "admin";
		param.pswd = "tm1234";*/
		param.host = cparam.host;
		param.port = cparam.port;
		param.uri = cparam.uri;
		param.usrname = cparam.usrname;
		param.pswd = cparam.pswd;
		param.rtp_type = 9;
		param.report_cb = HL_STRAND_BIND(&on_report_talkonly, std::placeholders::_1);
		param.write_cb = HL_STRAND_BIND(&on_recv_talkonly, std::placeholders::_1);

		c[i - 1]->connect_talkonly(param);
	}


	//ho::thread::sleep(8000);
	//c[0]->talkonly_stop();

	//ho::thread::sleep(3000);

	/*c[0]->shutdown();
	c[0] = nullptr;

	rtsp::global_shutdown();*/

#else

	rtsp::client::connect_param param;
	for (int i = 1; i <= CHANNEL_NUM; i++)
	{
		hl::json::document doc_w;
		doc_w.AddMember("type", "av", doc_w.GetAllocator());
		rapidjson::Value object_node(rapidjson::kObjectType);
		object_node.AddMember("channel", i, doc_w.GetAllocator());
		object_node.AddMember("streamType", i % 2, doc_w.GetAllocator());
		doc_w.AddMember("id", object_node, doc_w.GetAllocator());
		g_sync_writeid[i - 1].start(doc_w);

		c[i - 1] = boost::make_shared<rtsp::client>();

#if 0	 
		param.usrname = "admin";
		if (i == 1 || i == 2)
		{
			param.port = "554";
			/*param.host = "172.16.10.235";
			param.pswd = "user12345";*/
			/*param.host = "172.16.10.237";
			param.pswd = "media";*/
			/* param.host = "172.16.10.36";
			 param.pswd = "HuaWei123";*/
			 /*param.host = "172.16.11.6";
			 param.pswd = "admin123.";*/

			 /* param.host = "172.16.10.249";
			  param.pswd = "1";*/

			  /*param.host = "172.16.11.47";
			  param.pswd = "hdadmin";*/

			  /*param.host = "172.20.54.52";
			   param.pswd = "admin321";
			   param.uri = "/cam/realmonitor?channel=1&subtype=0&unicast=true&proto=Onvif";*/

			   /*param.host = "172.20.54.41";
			   param.pswd = "admin12345";
			   param.uri = "/Streaming/Channels/101?transportmode=unicast&profile=Profile_1";*/

			   /*param.host = "172.20.1.128";
			   param.pswd = "admin123.";
			   param.uri = "/ch01/0";*/

			   /*param.host = "172.20.56.24";
			   param.pswd = "1q1q1q1q1q";
			   param.uri = "/Streaming/Channels/101?transportmode=unicast&profile=Profile_1";*/

			   /* param.host = "73.255.177.87";
				param.pswd = "GWWn6Xu65x";
				param.usrname = "ghpueo0002";
				param.uri = "/mpeg/media.amp";*/

				/*param.host = "172.20.31.144";
				param.pswd = "123456";
				param.uri = "/ch01.264?dev=1"; */


				//	 auto starttime = std::chrono::steady_clock::now();
				//	 (unsigned int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - starttime).count()

					// if (i == 1)
						 //param.uri = "rtsp://172.16.10.249:554/stream1";
						 // param.uri = "rtsp://172.16.11.47:554/ch01/1";				 
						 //param.uri = "rtsp://172.16.10.94/Streaming/Channels/102?transportmode=unicast&profile=Profile_1";
						 //param.uri = "rtsp://172.16.10.36/LiveMedia/ch1/Media2";
						 //param.uri = "rtsp://172.16.10.239:554/Streaming/Channels/101?transportmode=unicast&profile=Profile_1";
						 //param.uri = "/Streaming/Channels/101?transportmode=unicast&profile=Profile_1";
					// else
						 //param.uri = "rtsp://172.16.10.94/Streaming/Channels/101?transportmode=unicast&profile=Profile_1";
						 //param.uri = "rtsp://172.16.10.36/LiveMedia/ch1/Media1";
						// param.uri = "rtsp://172.16.11.47:554/ch01/0";
						// param.uri = "rtsp://172.16.10.249:554/stream1?username=admin&password=E10ADC3949BA59ABBE56E057F20F883E"; 
						//param.uri = "rtsp://172.16.10.239:554/Streaming/Channels/101?transportmode=unicast&profile=Profile_1"; 
						//param.uri = "/Streaming/Channels/101?transportmode=unicast&profile=Profile_1"; 

		}
		else
		{
			param.host = "172.16.10.36";
			param.port = "554";
			param.pswd = "huawei123";
			if (i % 2 == 1)
				param.uri = "rtsp://172.16.10.36:554/LiveMedia/ch1/Media1";
			else
				param.uri = "rtsp://172.16.10.36:554/LiveMedia/ch1/Media2";
		}
#endif

		// param.uri = "rtsp://172.16.10.235:554//Streaming/Channels/101?transportmode=unicast&profile=Profile_1";
		 //param.uri = "/LiveMedia/ch1/Media1";
		 //param.uri = "rtsp://172.16.10.237:554/ch01/0";
		// param.uri = "rtsp://172.16.10.36/Streaming/Channels/101?transportmode=unicast&profile=Profile_1";
	 /*else
		 param.uri = "rtsp://172.16.10.36:554/LiveMedia/ch1/Media2";*/
		 // param.usrname = "admin";
		  //param.pswd = "2019";
		  //param.pswd = "huawei123";

		read_param(param);
		param.frame_rate = 25;
		param.channel = i;
		param.stream_type = 0;
		// param.audio_flag = 1;
		param.refFrame_flag = 0;
		param.heartb = rtsp::client::heartbeat_type::RTCP;
		// param.trans_mode = rtsp::client::OVER_TCP;
		 // param.trans_mode = rtsp::client::OVER_HTTPS;
		 //param.data_cb = HL_STRAND_GLOBAL_BIND(&write_buffer, std::placeholders::_1, std::placeholders::_2, i - 1); //HL_STRAND_GLOBAL_BIND
		param.state_cb = HL_STRAND_BIND(state_cb, std::placeholders::_1);
		param.stream_info_cb = HL_STRAND_BIND(stream_info_cb, std::placeholders::_1);
		param.p_write_id = &g_sync_writeid[i - 1];
		c[i - 1]->connect(param);

		hl::json::document doc;
		doc.AddMember("type", "av", doc.GetAllocator());
		rapidjson::Value object_node_id(rapidjson::kObjectType);
		object_node_id.AddMember("channel", i, doc.GetAllocator());
		object_node_id.AddMember("streamType", i % 2, doc.GetAllocator());
		doc.AddMember("id", object_node_id, doc.GetAllocator());

		rapidjson::Value object_node_info(rapidjson::kObjectType);
		object_node_info.AddMember("reader", "l_preview", doc.GetAllocator());
		object_node_info.AddMember("before_time", 0, doc.GetAllocator());

		doc.AddMember("info", object_node_info, doc.GetAllocator());
		mSReader[i - 1].start(doc);
		mSReader[i - 1].read(HL_STRAND_BIND(write_file, std::placeholders::_1, i - 1));
	}

	/*for (;;)
	{
		ho::thread::sleep(3000);
		c[0]->close();
		c[0]->connect(param);
	}*/

	/* for (;;)
	 {
		ho::thread::sleep(5000);
		c[0]->talk_stop();
		c[0]->talk_start(HL_STRAND_BIND(talk_cb, std::placeholders::_1));
	 }*/

	 /*ho::thread::sleep(3000);
	 c[0]->close();
	 c[0]->connect(param);*/

#endif

	while (1)
		ho::thread::sleep(1000);


	return 0;
}

