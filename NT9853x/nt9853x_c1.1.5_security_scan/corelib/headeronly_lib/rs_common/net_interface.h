#pragma once

#include <map>
#include <hl/json.h>
#include <hl/strand.h>
#include <boost/asio/ip/udp.hpp>

namespace net_interface{
        enum user_type{
            WEB_USER,
            ONVIF_USER,
        };
        enum auth_switch{
            rtsp_client,
            rtsp_server,
            gb28181_client,
            onvif_client,
        };
	struct netinfo {
        uint64_t devTypeULL;
        int webport;
        int mediaPort;
        int chnNum;
        int netMode;
        uint32_t deviceId;
        uint16_t rtspPort;
		unsigned char ipaddr[4];
		unsigned char netmask[4];
		unsigned char gateway[4]; 
		unsigned char dns[4]; 
		unsigned char macaddr[6];
        char devType[36];
        char devName[36];
        char devVer[36];
        char hostName[36];
        char manufacture[36];
        char p2pId[40];
		int  getcustomvalue;
		uint32_t sys_channel_num;
		char isfirstlogin;
		unsigned char  iInpincount;
		unsigned char  iOutpincount;
		char  itwoaudio;
	};
    struct auth_param {
        unsigned short channel; // 0-nvr
        unsigned short subtype;
        int type; // 0-preview 1-playback 2-dualtalk
        std::string token;
    };

	typedef std::function<void(int, int, int)> start_dualtalk_handle_fcb;

	  
	void get_dev_net_interfaces(const char *netintfname, netinfo *info);
	int getcustom();

	void writelog(const int maintype, const int subtype, const int result, const hl::json::document& value);
	
	void getnetwork(netinfo *info);
	
	bool need_enc_stream(unsigned ch, int stream_type, std::string login_id = "");
	bool keep_preview(int user_index);
	
	void write_auditlog(std::string logstr, int userId, const char* ip,
                        std::string resource, user_type type);
    bool rtsp_session_token_auth(const auth_param &para, std::string &sessionId);
    int chat_create(int channel);
    int chat_destroy();
    int chat_audio_data(const char* data, int len, unsigned char encode_type);
    bool chk_md5_switch(int type);
    bool chk_sha256_switch(int type);
	
	void dualtalk_data_handle(const void *data, int data_len, int ch,int uid);
	void speaker_dualtalk(int ch, int handle);
	bool CheckIsDevdualtalk(int ch);
	
	void start_dualtalk(int ch, int handle, start_dualtalk_handle_fcb sdc);

	void end_dualtalk(int ch, int handle);
	
	bool close_dualtalk_by_ui(); 

    int curDualtalkChn();

	bool protocol_need_encrypto();

    bool need_send_audio(int user_index);

	bool forced_ipc_iframe(int ch, int stream_type);

	bool SmartHome_token_Verify(std::string uri);

	 
	bool login_check(std::string remoteip);
	void login_connect_success(std::string remoteip, std::string localip = "");
	void login_connect_break(std::string remoteip);
	 
	bool stream_check_connect(std::string remoteip, int type, int streamtype);
	void stream_connect_success(std::string remoteip, int type, int streamtype);
	void stream_connect_break(std::string remoteip, int type, int streamtype);

	bool rtsp_check_connect(std::string remoteip, int type, int streamtype);
	void rtsp_connect_success(std::string remoteip, int type, int streamtype);
	void rtsp_connect_break(std::string remoteip, int type, int streamtype);
	void rtsp_multicast_endpoint(int channel, int type,  int encoder_type, boost::asio::ip::udp::endpoint& endpoint, unsigned int& ttl);


    bool rtsp_streaming_bandwidth (std::string remoteip, unsigned short port, int channel, int type, bool exit, bool is_req_video, bool is_req_audio);
    bool rtsp_playback_bandwidth(std::string remoteip, unsigned short port, int channel, int type, bool is_exit, unsigned int bandwidth);
	
	bool dash_streaming_bandwidth (std::string remoteip, unsigned short port, int channel, int type, bool is_exit);
    bool dash_playback_bandwidth(std::string remoteip, unsigned short port, int channel, int type, bool is_exit, unsigned int bandwidth);	
	
	bool getKIAndEncryptType(std::string& KI, int& type); //0 CBC128 ;1 CBC256

	typedef hl::strand::callback<void(bool)> preview_active_cb;
	
	  
	void actiave_chn_preview(int chn, unsigned int type, preview_active_cb cb);
	//**********************Output Bandwidth Control************************
	struct BandwidthInfo
	{
		int channel;
		int optType;				  
		int usedBandwidth;			  
		int streamType;				  

		BandwidthInfo():usedBandwidth(0) {}
	};

	  
	class OutputBandwidthControl
	{
	public:
		OutputBandwidthControl() { pthread_rwlock_init(&m_rwLock, NULL); }
		~OutputBandwidthControl() { pthread_rwlock_destroy(&m_rwLock); }

		static void Init();
		static OutputBandwidthControl* instance();

		bool request_output_bandwidth(std::string& id, BandwidthInfo& info);   
		void release_output_bandwidth(std::string& id);

	private:
		bool calUsedBandwidth(BandwidthInfo& info);

		static int m_freeBandwidth;		  
		std::map<std::string, BandwidthInfo> m_bandwidthList;

		pthread_rwlock_t m_rwLock;
		static OutputBandwidthControl* m_pSelf;
	};

	//******************************Playback********************************
	/** 
   
   
	*/
	bool GetDevicePlaybackState();

	//******************************Playback********************************
	/**
	*
	* @return     1: enable client playback mutex
	*/
	bool client_playback_mutex();
}

