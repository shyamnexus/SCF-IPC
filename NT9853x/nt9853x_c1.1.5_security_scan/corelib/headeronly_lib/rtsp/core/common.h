#pragma once

#include <boost/static_assert.hpp>
#ifndef _WIN32
#include <netinet/in.h>
#else
#include <winsock2.h>
#endif

#include <rs_common/RSFrame.h>

namespace rtsp
{
	enum status_code
	{
		SWITCHING_PROTOCOLS = 101,
		OK = 200,
		CREATED = 201,
		ACCEPTED = 202,
		NON_AUTHORITATIVE_INFORMATION = 203,
		NO_CONTENT = 204,
		RESET_CONTENT = 205,
		PARTIAL_CONTENT = 206,
		MULTIPLE_CHOICES = 300,
		MOVED_PERMANENTLY = 301,
		FOUND = 302,
		SEE_OTHER = 303,
		NOT_MODIFIED = 304,
		USE_PROXY = 305,
		TEMPORARY_REDIRECT = 307,
		BAD_REQUEST = 400,
		UNAUTHORIZED = 401,
		PAYMENT_REQUIRED = 402,
		FORBIDDEN = 403,
		NOT_FOUND = 404,
		METHOD_NOT_ALLOWED = 405,
		NOT_ACCEPTABLE = 406,
		PROXY_AUTHENTICATION_REQUIRED = 407,
		REQUEST_TIMEOUT = 408,
		CONFLICT = 409,
		GONE = 410,
		LENGTH_REQUIRED = 411,
		PRECONDITION_FAILED = 412,
		PAYLOAD_TOO_LARGE = 413,
		URI_TOO_LONG = 414,
		UNSUPPORTED_MEDIA_TYPE = 415,
		RANGE_NOT_SATISFIABLE = 416,
		EXPECTATION_FAILED = 417,
		UPGRADE_REQUIRED = 426,
		INTERNAL_SERVER_ERROR = 500,
		NOT_IMPLEMENTED = 501,
		BAD_GATEWAY = 502,
		SERVICE_UNAVAILABLE = 503,
		GATEWAY_TIMEOUT = 504,
		HTTP_VERSION_NOT_SUPPORTED = 505
	};
	
	enum method_type
	{
		OPTIONS = 0,
		DESCRIBE,
		SETUP,
		SETUP_VIDEO,
		SETUP_AUDIO,
		PLAY,
		PAUSE,
		TEARDOWN,
		ANNOUNCE,
		GET_PARAMETER,
		GET_PARAMETER_TALK,
		RECORD,
		REDIRECT,
		SET_PARAMETER,
		SET_PARAMETER_TALK,
		PARSE_ERROR,
		DESCRIBE_TALK,
		SETUP_TALK,
		PLAY_TALK,
		TEARDOWN_TALK,
		METHOD_TYPE_MAX
	};

	enum video_stream_type
	{
		H264 = 0,
		H265,
		JPEG
	};

	enum nalu_type_h264
	{
		NAL_UNKNOWN = 0,
		NAL_SLICE = 1,
		NAL_SLICE_DPA = 2,
		NAL_SLICE_DPB = 3,
		NAL_SLICE_DPC = 4,
		NAL_SLICE_IDR = 5,
		NAL_SEI = 6,
		NAL_SPS = 7,
		NAL_PPS = 8,
		NAL_AUD = 9,
		NAL_END_OF_SEQ = 10,
		NAL_FILLER = 12,
		FRAGMENTATION_UNIT_A = 28,
	};

	enum nalu_type_h265 {
		HEVC_NAL_TRAIL_N = 0,
		HEVC_NAL_TRAIL_R = 1,
		HEVC_NAL_TSA_N = 2,
		HEVC_NAL_TSA_R = 3,
		HEVC_NAL_STSA_N = 4,
		HEVC_NAL_STSA_R = 5,
		HEVC_NAL_RADL_N = 6,
		HEVC_NAL_RADL_R = 7,
		HEVC_NAL_RASL_N = 8,
		HEVC_NAL_RASL_R = 9,
		HEVC_NAL_VCL_N10 = 10,
		HEVC_NAL_VCL_R11 = 11,
		HEVC_NAL_VCL_N12 = 12,
		HEVC_NAL_VCL_R13 = 13,
		HEVC_NAL_VCL_N14 = 14,
		HEVC_NAL_VCL_R15 = 15,
		HEVC_NAL_BLA_W_LP = 16,
		HEVC_NAL_BLA_W_RADL = 17,
		HEVC_NAL_BLA_N_LP = 18,
		HEVC_NAL_IDR_W_RADL = 19,
		HEVC_NAL_IDR_N_LP = 20,
		HEVC_NAL_CRA_NUT = 21,
		HEVC_NAL_IRAP_VCL22 = 22,
		HEVC_NAL_IRAP_VCL23 = 23,
		HEVC_NAL_RSV_VCL24 = 24,
		HEVC_NAL_RSV_VCL25 = 25,
		HEVC_NAL_RSV_VCL26 = 26,
		HEVC_NAL_RSV_VCL27 = 27,
		HEVC_NAL_RSV_VCL28 = 28,
		HEVC_NAL_RSV_VCL29 = 29,
		HEVC_NAL_RSV_VCL30 = 30,
		HEVC_NAL_RSV_VCL31 = 31,
		HEVC_NAL_VPS = 32,
		HEVC_NAL_SPS = 33,
		HEVC_NAL_PPS = 34,
		HEVC_NAL_AUD = 35,
		HEVC_NAL_EOS_NUT = 36,
		HEVC_NAL_EOB_NUT = 37,
		HEVC_NAL_FD_NUT = 38,
		HEVC_NAL_SEI_PREFIX = 39,
		HEVC_NAL_SEI_SUFFIX = 40,
		NAL_UNIT_RESERVED_41,
		NAL_UNIT_RESERVED_42,
		NAL_UNIT_RESERVED_43,
		NAL_UNIT_RESERVED_44,
		NAL_UNIT_RESERVED_45,
		NAL_UNIT_RESERVED_46,
		NAL_UNIT_RESERVED_47,
		NAL_UNIT_UNSPECIFIED_48,
		NAL_UNIT_UNSPECIFIED_49,
		NAL_UNIT_UNSPECIFIED_50,
		NAL_UNIT_UNSPECIFIED_51,
		NAL_UNIT_UNSPECIFIED_52,
		NAL_UNIT_UNSPECIFIED_53,
		NAL_UNIT_UNSPECIFIED_54,
		NAL_UNIT_UNSPECIFIED_55,
		NAL_UNIT_UNSPECIFIED_56,
		NAL_UNIT_UNSPECIFIED_57,
		NAL_UNIT_UNSPECIFIED_58,
		NAL_UNIT_UNSPECIFIED_59,
		NAL_UNIT_UNSPECIFIED_60,
		NAL_UNIT_UNSPECIFIED_61,
		NAL_UNIT_UNSPECIFIED_62,
		NAL_UNIT_UNSPECIFIED_63,
		NAL_UNIT_INVALID
	};

#pragma pack(1)
	struct rtp_tcp_head
	{
		unsigned char magic;
		unsigned char channel;

		unsigned short length_h()
		{
			return ntohs(_length);
		}

		void length_n(unsigned short len)
		{
			_length = htons(len);
		}

	private:
		unsigned short _length;
	};
	BOOST_STATIC_ASSERT(sizeof(rtp_tcp_head) == 4);

	struct	rtp_header
	{
		unsigned char		cc : 4;		/*number of extend header*/
		unsigned char		x : 1;		/*extend header size*/
		unsigned char		p : 1;
		unsigned char		v : 2;

		unsigned char		pt : 7;
		unsigned char		m : 1;

		unsigned short  seq_h()
		{
			return ntohs(_seq);
		}

		void  seq_n(unsigned short seq)
		{
			_seq = htons(seq);
		}

		unsigned int  ts_h()
		{
			return ntohl(_ts);
		}

		void  ts_n(unsigned int ts)
		{
			_ts = htonl(ts);
		}

		unsigned int  ssrc_h()
		{
			return ntohl(_ssrc);
		}

		void  ssrc_n(unsigned int ssrc)
		{
			_ssrc = htonl(ssrc);
		}

	private:
		unsigned short  _seq;        	/* sequence number */
		unsigned int		_ts;          	/* timestamp */
		unsigned int		_ssrc;		/* synchronization source */
		//unsigned int  	csrc[1];	/* optional CSRC list */
	};
	BOOST_STATIC_ASSERT(sizeof(rtp_header) == 12);

	struct nalu_header_h264
	{
		unsigned char type : 5;
		unsigned char nri : 2;
		unsigned char f : 1;
	};
	BOOST_STATIC_ASSERT(sizeof(nalu_header_h264) == 1);

	struct fu_header_h264
	{
		unsigned char type : 5;
		unsigned char r : 1;
		unsigned char e : 1;
		unsigned char s : 1;
	}; 
	BOOST_STATIC_ASSERT(sizeof(fu_header_h264) == 1);

	struct nalu_header_h265
	{
		unsigned short tid : 3;
		unsigned short layerid : 6;
		unsigned short type : 6;
		unsigned short f : 1;
	}; 
	BOOST_STATIC_ASSERT(sizeof(nalu_header_h265) == 2);

	struct fu_header_h265
	{
		unsigned char type : 6;
		unsigned char e : 1;
		unsigned char s : 1;
	};
	BOOST_STATIC_ASSERT(sizeof(fu_header_h265) == 1);

	struct jpeg_main_header
	{
		struct bc //bit-contianer
		{
			unsigned int fragment_offset : 24;
			unsigned int type_specific : 8;
		}bc;
		unsigned char type;
		unsigned char q;
		unsigned char width;
		unsigned char height;
	};
	BOOST_STATIC_ASSERT(sizeof(jpeg_main_header) == 8);

	struct jpeg_restart_marker_header
	{
	private:
		unsigned short _restart_interval;
	public:
		unsigned short restart_interval_h()
		{
			return ntohs(_restart_interval);
		}

		void restart_interval_n(unsigned short interval)
		{
			_restart_interval = htons(interval);
		}
		unsigned short retart_count : 14;
		unsigned short l : 1;
		unsigned short f : 1;
	};
	BOOST_STATIC_ASSERT(sizeof(jpeg_restart_marker_header) == 4);

	struct jpeg_q_table_header
	{
		unsigned char mbz;
		unsigned char precision;
		unsigned short length_h()
		{
			return ntohs(_length);
		}

		void length_n(unsigned short len)
		{
			_length = htons(len);
		}

	private:
		unsigned short _length;
	};
	BOOST_STATIC_ASSERT(sizeof(jpeg_q_table_header) == 4);

#if 1
	struct rtcp_head
	{
		unsigned  char rc : 5; //reception report count
		unsigned  char p : 1; // padding
		unsigned  char v : 2; 

		unsigned  char pt; // sr==200, rr==201, sdes==202
		unsigned  short len; 
	};

	struct report_block_type
	{
		unsigned int ssrc;
		unsigned int lost_num:24;  
		unsigned int fraction_lost:8;
		unsigned int highest_seq; //extended highest sequence number received 

		// J(i) = J(i-1) + (|D(i-1, i)| - J(i-1))/16
		// D(i, j) = (Rj - Ri) - (Sj - Si)
		unsigned int inter_jitter; // interarrival jitter

	
		unsigned int lsr; // last SR

		
		unsigned int dlsr; // delay since last SR
	};

	struct rtcp_rr
	{
		rtcp_head head;
		unsigned int sender_ssrc;
		report_block_type report_block; 
	//	unsigned int extensions;
	};

	struct sdes
	{
		rtcp_head head;
		unsigned int chunk_ssrc; 
	};

	struct sender_info
	{
		unsigned long long ntp_ts;
		unsigned int rtp_ts;
		unsigned int pack_cout;
		unsigned int octet_cout;
	};
#endif
#pragma pack() 
}