#pragma once

// #define  BOOST_ASIO_HAS_STD_CHRONO // ca9 chrono
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/write.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/function.hpp>
#include <boost/make_shared.hpp>
#include <boost/bind/protect.hpp>
#include <boost/utility/string_view.hpp>
#include <boost/shared_array.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/chrono.hpp>
#include <boost/foreach.hpp>


#include <boost/archive/iterators/base64_from_binary.hpp>
#include <boost/archive/iterators/binary_from_base64.hpp>
#include <boost/archive/iterators/transform_width.hpp>

#include <hl/smart_buffer.h>
#include <hl/json.h>
#include <hl/uuid_generator.h>
#include <web/common/digest_client.h>
#include <web/common/base64.h>
#include <chrono>
#include <regex>
#include <rtsp/client/client.h>
#include <rtsp/core/common.h>
#include <rtsp/core/msg_parse.h>

#ifndef _WIN32 
// getpwuid
#include <pwd.h> 
#include <sys/types.h>
#endif


namespace rtsp
{
	namespace rtsp_client
	{
		enum error_type
		{
			MSG_SEND_ERR = 0,
			MSG_PARSE_ERR,
			STREAM_DATA_PARSE_ERR,
			NETWORK_ERR,
			NETWORK_TIMEOUT,
			CSEQ_ERR,
			RESPONSE_CONTENT_ERR,
			USER_OR_PSWD_ERR,
			BUFFER_USEUP,
			ERROR_TYPE_MAX
		};

		enum keepalive_type
		{
			SETPARAMETER,
			GETPARAMETER,
			SENDRTCP,
		};
		////////////////////// end of internal_common////////////////////////////


		/////////////////////////////message handler///////////////////////////////////////

		enum response_check_result
		{
			SUCC = 0,
			ERR,
			NEED_AUTH,
			NO_TALK
		};

		struct audio_encode_type
		{
			unsigned int sample_rate;
			unsigned int bit_width;
			unsigned int coder;			
			std::string aac_fmtp{}; // ���ҽ�����ʽΪaacʱʹ��

			audio_encode_type(unsigned int br = 0, unsigned int bw = 0, unsigned int cd = 0) : sample_rate(br), bit_width(bw), coder(cd) {}
		};

		
		struct talk_stream_info
		{
			std::string session;
			std::string control_uri;
			//char pt;
			unsigned int ssrc;			
			//std::vector<audio_encode_type> encode_types;
			std::vector<client::rtpmap> rtpmaps;
		};

		struct audio_stream_info
		{
			bool audio_flag;
			audio_encode_type encode_type;
			std::string control_uri;
			unsigned int rtp_pt{ 0 };
			int channel[2]{2,3};
			unsigned int ssrc{ 0 };

			audio_stream_info() : audio_flag(false) {}
		};

		struct video_stream_info
		{
			std::string type;
			std::string control_uri;
			unsigned int rtp_pt{ 0 };
			int channel[2]{0, 1};
			unsigned int ssrc{ 0 };
		};

		struct stream_info
		{
			unsigned int timeout;
			std::string session;
			video_stream_info video;
			audio_stream_info audio;
			std::string sps;
			std::string pps;
			std::string vps;

			stream_info() : timeout(0) {}
		};
		
		/////////////////////////////end of message handler///////////////////////////////////////


		/////////////////////////////stream handler///////////////////////////////////////

		struct state_flags
		{
			bool new_frame;
			bool new_stream_info;
			bool buffer_extended;

			state_flags() : new_frame(true), new_stream_info(false), buffer_extended(false) {}
		};

		struct pos_view
		{
			unsigned int begin;
			unsigned int len;
			pos_view(unsigned int b, unsigned int l) : begin(b), len(l) {}
		};

#pragma pack(1)
		struct nalu_parse_result
		{
			unsigned char is_complete : 1;
			unsigned char slice_start : 1;
			unsigned char slice_end : 1;
			unsigned char frame_end : 1;
			unsigned char vps : 1;
			unsigned char sps : 1;
			unsigned char pps : 1;
			unsigned char aggregation : 1;

			unsigned char frame_type;
			unsigned short width;
			unsigned short height;
			nalu_header_h264 nal_h_264;
			nalu_header_h265 nal_h_265;

			nalu_parse_result()
			{
#ifdef _WIN32
				std::fill((char*)this, (char*)this + sizeof(nalu_parse_result), 0);
#else
				memset_s(this, sizeof(nalu_parse_result), 0, sizeof(nalu_parse_result));
#endif
			}
		};
#pragma pack() 
		BOOST_STATIC_ASSERT(sizeof(nalu_parse_result) == 9);

		// T-REC-H.264-200503-S
		struct sps_h264
		{
			struct cursor
			{
				unsigned char*p;			 		// pointer of buffer
				unsigned int len;		// buffer length
				unsigned int bitpos;	// parse bit offset of buffer
				bool valid;				// parse result

				cursor() : p(NULL), len(0), bitpos(0), valid(false) {}
			};
			cursor _cursor;
			
			enum ColorFormat
			{
				YUV_UNKNOWN = -1,     //!< Unknown color format
				YUV400 = 0,     //!< Monochrome
				YUV420 = 1,     //!< 4:2:0
				YUV422 = 2,     //!< 4:2:2
				YUV444 = 3,     //!< 4:4:4
			};

			static const unsigned int MAXIMUMVALUEOFcpb_cnt = 32;
			struct hrd_parameters_t
			{
				unsigned int cpb_cnt_minus1;                                   // ue(v)
				unsigned int bit_rate_scale;                                   // u(4)
				unsigned int cpb_size_scale;                                   // u(4)
				unsigned int bit_rate_value_minus1[MAXIMUMVALUEOFcpb_cnt];  // ue(v)
				unsigned int cpb_size_value_minus1[MAXIMUMVALUEOFcpb_cnt];  // ue(v)
				unsigned int cbr_flag[MAXIMUMVALUEOFcpb_cnt];  // u(1)
				unsigned int initial_cpb_removal_delay_length_minus1;          // u(5)
				unsigned int cpb_removal_delay_length_minus1;                  // u(5)
				unsigned int dpb_output_delay_length_minus1;                   // u(5)
				unsigned int time_offset_length;                               // u(5)
			};

			struct vui_seq_parameters_t
			{
				bool      aspect_ratio_info_present_flag;                   // u(1)
				unsigned int aspect_ratio_idc;                               // u(8)
				unsigned int sar_width;                                    // u(16)
				unsigned int sar_height;                                   // u(16)
				bool      overscan_info_present_flag;                       // u(1)
				bool      overscan_appropriate_flag;                      // u(1)
				bool      video_signal_type_present_flag;                   // u(1)
				unsigned int video_format;                                   // u(3)
				bool      video_full_range_flag;                          // u(1)
				bool      colour_description_present_flag;                // u(1)
				unsigned int colour_primaries;                             // u(8)
				unsigned int transfer_characteristics;                     // u(8)
				unsigned int matrix_coefficients;                          // u(8)
				bool      chroma_location_info_present_flag;                // u(1)
				unsigned int  chroma_sample_loc_type_top_field;               // ue(v)
				unsigned int  chroma_sample_loc_type_bottom_field;            // ue(v)
				bool      timing_info_present_flag;                         // u(1)
				unsigned int num_units_in_tick;                              // u(32)
				unsigned int time_scale;                                     // u(32)
				bool      fixed_frame_rate_flag;                          // u(1)
				bool      nal_hrd_parameters_present_flag;                  // u(1)
				hrd_parameters_t nal_hrd_parameters;                      // hrd_paramters_t
				bool      vcl_hrd_parameters_present_flag;                  // u(1)
				hrd_parameters_t vcl_hrd_parameters;                      // hrd_paramters_t
				// if ((nal_hrd_parameters_present_flag || (vcl_hrd_parameters_present_flag))
				bool      low_delay_hrd_flag;                             // u(1)
				bool      pic_struct_present_flag;                        // u(1)
				bool      bitstream_restriction_flag;                       // u(1)
				bool      motion_vectors_over_pic_boundaries_flag;        // u(1)
				unsigned int max_bytes_per_pic_denom;                        // ue(v)
				unsigned int max_bits_per_mb_denom;                          // ue(v)
				unsigned int log2_max_mv_length_vertical;                    // ue(v)
				unsigned int log2_max_mv_length_horizontal;                  // ue(v)
				unsigned int num_reorder_frames;                             // ue(v)
				unsigned int max_dec_frame_buffering;                        // ue(v)
			};

			struct seq_parameter_set_rbsp_t
			{
				unsigned int profile_idc;                                      // u(8)
				bool   constrained_set0_flag;                            // u(1)
				bool   constrained_set1_flag;                            // u(1)
				bool   constrained_set2_flag;                            // u(1)
				bool   constrained_set3_flag;                            // u(1)
				unsigned  int level_idc;                                        // u(8)
				unsigned  int seq_parameter_set_id;                             // ue(v)
				unsigned  int chroma_format_idc;                                // ue(v)

				bool   seq_scaling_matrix_present_flag;                   // u(1)
				int       seq_scaling_list_present_flag[12];                 // u(1)
				int       ScalingList4x4[6][16];                             // se(v)
				int       ScalingList8x8[6][64];                             // se(v)
				bool   UseDefaultScalingMatrix4x4Flag[6];
				bool   UseDefaultScalingMatrix8x8Flag[6];

				unsigned int bit_depth_luma_minus8;                            // ue(v)
				unsigned int bit_depth_chroma_minus8;                          // ue(v)
				unsigned int log2_max_frame_num_minus4;                        // ue(v)
				unsigned int pic_order_cnt_type;
				// if( pic_order_cnt_type == 0 )
				unsigned int log2_max_pic_order_cnt_lsb_minus4;                 // ue(v)
				// else if( pic_order_cnt_type == 1 )
				bool delta_pic_order_always_zero_flag;               // u(1)
				int     offset_for_non_ref_pic;                         // se(v)
				int     offset_for_top_to_bottom_field;                 // se(v)
				unsigned int num_ref_frames_in_pic_order_cnt_cycle;          // ue(v)
				// for( i = 0; i < num_ref_frames_in_pic_order_cnt_cycle; i++ )
				int   offset_for_ref_frame[256];   // se(v)
				unsigned int num_ref_frames;                                   // ue(v)
				bool   gaps_in_frame_num_value_allowed_flag;             // u(1)
				unsigned int pic_width_in_mbs_minus1;                          // ue(v)
				unsigned int pic_height_in_map_units_minus1;                   // ue(v)
				bool   frame_mbs_only_flag;                              // u(1)
				// if( !frame_mbs_only_flag )
				bool   mb_adaptive_frame_field_flag;                   // u(1)
				bool   direct_8x8_inference_flag;                        // u(1)
				bool   frame_cropping_flag;                              // u(1)
				unsigned int frame_cropping_rect_left_offset;                // ue(v)
				unsigned int frame_cropping_rect_right_offset;               // ue(v)
				unsigned int frame_cropping_rect_top_offset;                 // ue(v)
				unsigned int frame_cropping_rect_bottom_offset;              // ue(v)
				bool   vui_parameters_present_flag;                      // u(1)
				vui_seq_parameters_t vui_seq_parameters;                  // vui_seq_parameters_t
				unsigned  separate_colour_plane_flag;                       // u(1)
			};

			inline unsigned int Ue()
			{		
				if (!_cursor.valid || _cursor.bitpos > _cursor.len*8)
				{
					_cursor.valid = false;
					return 0;
				}
				
				// Calculate the number of 0bits
				unsigned int nZeroNum = 0;
				while (_cursor.bitpos < _cursor.len * 8)
				{
					if (_cursor.p[_cursor.bitpos / 8] & (0x80 >> (_cursor.bitpos % 8)))
					{
						break;
					}
					nZeroNum++;
					_cursor.bitpos++;
				}
				_cursor.bitpos++;


				// result:codeNum = 2^leadingZeroBits ? 1 + read_bits( leadingZeroBits )
				unsigned long dwRet = 0;
				for (unsigned int i = 0; i < nZeroNum; i++)
				{
					dwRet <<= 1;
					if (_cursor.p[_cursor.bitpos / 8] & (0x80 >> (_cursor.bitpos % 8)))
					{
						dwRet += 1;
					}
					_cursor.bitpos++;
				}
				
				return (1 << nZeroNum) - 1 + dwRet;
			}
	
			inline int Se()
			{
				int UeVal = Ue();
				double k = UeVal;
				int nValue = ceil(k / 2);//ceil is to find the smallest integer that is not less than a given real number, that is, ceil(2)=ceil(1.2)=cei(1.5)=2.00
				if (UeVal % 2 == 0)
					nValue = -nValue;
				return nValue;
			}

			inline long long u(unsigned int BitCount)
			{
				if (!_cursor.valid || _cursor.bitpos > _cursor.len*8)
				{
					_cursor.valid = false;
					return 0;
				}
			
				long long dwRet = 0;
				for (unsigned int i = 0; i < BitCount; i++)
				{
					dwRet <<= 1;
					if (_cursor.p[_cursor.bitpos / 8] & (0x80 >> (_cursor.bitpos % 8)))
					{
						dwRet += 1;
					}
					_cursor.bitpos++;
				}
				return dwRet;
			}
			
			inline void Scaling_List(int* scalingList, int sizeOfScalingList, bool& UseDefaultScalingMatrix)
			{
				int j, scanj;
				int delta_scale, lastScale, nextScale;

				static const unsigned char ZZ_SCAN[16] =
				{ 0,  1,  4,  8,  5,  2,  3,  6,  9, 12, 13, 10,  7, 11, 14, 15
				};

				static const unsigned char ZZ_SCAN8[64] =
				{ 0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5,
				   12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
				   35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
				   58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
				};

				lastScale = 8;
				nextScale = 8;

				for (j = 0; j < sizeOfScalingList; j++)
				{
					scanj = (sizeOfScalingList == 16) ? ZZ_SCAN[j] : ZZ_SCAN8[j];

					if (nextScale != 0)
					{
						//delta_scale = se_v (   "   : delta_sl   "                           , s);
						delta_scale = Se();
						nextScale = (lastScale + delta_scale + 256) % 256;
						UseDefaultScalingMatrix = (bool)(scanj == 0 && nextScale == 0);
					}

					scalingList[scanj] = (nextScale == 0) ? lastScale : nextScale;
					lastScale = scalingList[scanj];
				}
			}

			inline void InitVUI(seq_parameter_set_rbsp_t* sps)
			{
				sps->vui_seq_parameters.matrix_coefficients = 2;
			}

			inline void ReadHRDParameters(hrd_parameters_t* hrd)
			{
				//  Bitstream *s = p->bitstream;
				unsigned int SchedSelIdx;

				hrd->cpb_cnt_minus1 = Ue();
				hrd->bit_rate_scale = u(4);
				hrd->cpb_size_scale = u(4);

				for (SchedSelIdx = 0; SchedSelIdx <= hrd->cpb_cnt_minus1 && SchedSelIdx < MAXIMUMVALUEOFcpb_cnt; SchedSelIdx++)
				{
					hrd->bit_rate_value_minus1[SchedSelIdx] = Ue();
					hrd->cpb_size_value_minus1[SchedSelIdx] = Ue();
					hrd->cbr_flag[SchedSelIdx] = u(1);
				}

				hrd->initial_cpb_removal_delay_length_minus1 = u(5);
				hrd->cpb_removal_delay_length_minus1 = u(5);
				hrd->dpb_output_delay_length_minus1 = u(5);
				hrd->time_offset_length = u(5);
			}


			inline void ReadVUI(seq_parameter_set_rbsp_t* sps)
			{
				// Bitstream *s = p->bitstream;
				if (sps->vui_parameters_present_flag)
				{
					sps->vui_seq_parameters.aspect_ratio_info_present_flag = (bool)u(1);
					if (sps->vui_seq_parameters.aspect_ratio_info_present_flag)
					{
						sps->vui_seq_parameters.aspect_ratio_idc = u(8);
						if (255 == sps->vui_seq_parameters.aspect_ratio_idc)
						{
							sps->vui_seq_parameters.sar_width = u(16);
							sps->vui_seq_parameters.sar_height = u(16);
						}
					}

					sps->vui_seq_parameters.overscan_info_present_flag = (bool)u(1);
					if (sps->vui_seq_parameters.overscan_info_present_flag)
					{
						sps->vui_seq_parameters.overscan_appropriate_flag = (bool)u(1);
					}

					sps->vui_seq_parameters.video_signal_type_present_flag = (bool)u(1);
					if (sps->vui_seq_parameters.video_signal_type_present_flag)
					{
						sps->vui_seq_parameters.video_format = (unsigned int)u(3);
						sps->vui_seq_parameters.video_full_range_flag = (bool)u(1);
						sps->vui_seq_parameters.colour_description_present_flag = (bool)u(1);
						if (sps->vui_seq_parameters.colour_description_present_flag)
						{
							sps->vui_seq_parameters.colour_primaries = (unsigned int)u(8);
							sps->vui_seq_parameters.transfer_characteristics = (unsigned int)u(8);
							sps->vui_seq_parameters.matrix_coefficients = (unsigned int)u(8);
						}
					}
					sps->vui_seq_parameters.chroma_location_info_present_flag = (bool)u(1);
					if (sps->vui_seq_parameters.chroma_location_info_present_flag)
					{
						sps->vui_seq_parameters.chroma_sample_loc_type_top_field = Ue();
						sps->vui_seq_parameters.chroma_sample_loc_type_bottom_field = Ue();
					}
					sps->vui_seq_parameters.timing_info_present_flag = (bool)u(1);
					if (sps->vui_seq_parameters.timing_info_present_flag)
					{
						sps->vui_seq_parameters.num_units_in_tick = (unsigned int)u(32);
						sps->vui_seq_parameters.time_scale = (unsigned int)u(32);
						sps->vui_seq_parameters.fixed_frame_rate_flag = (bool)u(1);
					}
					sps->vui_seq_parameters.nal_hrd_parameters_present_flag = (bool)u(1);
					if (sps->vui_seq_parameters.nal_hrd_parameters_present_flag)
					{
						ReadHRDParameters(&(sps->vui_seq_parameters.nal_hrd_parameters));
					}
					sps->vui_seq_parameters.vcl_hrd_parameters_present_flag = (bool)u(1);
					if (sps->vui_seq_parameters.vcl_hrd_parameters_present_flag)
					{
						ReadHRDParameters(&(sps->vui_seq_parameters.nal_hrd_parameters));
					}
					if (sps->vui_seq_parameters.nal_hrd_parameters_present_flag || sps->vui_seq_parameters.vcl_hrd_parameters_present_flag)
					{
						sps->vui_seq_parameters.low_delay_hrd_flag = (bool)u(1);
					}
					sps->vui_seq_parameters.pic_struct_present_flag = (bool)u(1);
					sps->vui_seq_parameters.bitstream_restriction_flag = (bool)u(1);
					if (sps->vui_seq_parameters.bitstream_restriction_flag)
					{
						sps->vui_seq_parameters.motion_vectors_over_pic_boundaries_flag = (bool)u(1);
						sps->vui_seq_parameters.max_bytes_per_pic_denom = Ue();
						sps->vui_seq_parameters.max_bits_per_mb_denom = Ue();
						sps->vui_seq_parameters.log2_max_mv_length_horizontal = Ue();
						sps->vui_seq_parameters.log2_max_mv_length_vertical = Ue();
						sps->vui_seq_parameters.num_reorder_frames = Ue();
						sps->vui_seq_parameters.max_dec_frame_buffering = Ue();
					}
				}
			}
			
			inline void ProcessSPS(seq_parameter_set_rbsp_t* sps)
			{
				unsigned int i;
				_cursor.valid = true;
				
				sps->profile_idc = (unsigned int)u(8);
				sps->constrained_set0_flag = (bool)u(1);//(buf[1] & 0x80)>>7;
				sps->constrained_set1_flag = (bool)u(1);//(buf[1] & 0x40)>>6;
				sps->constrained_set2_flag = (bool)u(1);//(buf[1] & 0x20)>>5;
				sps->constrained_set3_flag = (bool)u(1);//(buf[1] & 0x10)>>4;
				u(4); // reserved_zero

				sps->level_idc = u(8);
				sps->seq_parameter_set_id = Ue();
				sps->chroma_format_idc = 1;
				sps->bit_depth_luma_minus8 = 0;
				sps->bit_depth_chroma_minus8 = 0;
				//img->lossless_qpprime_flag   = 0;
				sps->separate_colour_plane_flag = 0;

				if (sps->profile_idc == 100 || sps->profile_idc == 110 ||
					sps->profile_idc == 122 || sps->profile_idc == 144)
				{

					sps->chroma_format_idc = Ue();
					if (sps->chroma_format_idc == 3)
					{
						sps->separate_colour_plane_flag = u(1);
					}
					sps->bit_depth_luma_minus8 = Ue();
					sps->bit_depth_chroma_minus8 = Ue();
					u(1); // qpprime_y_zero_transform_bypass_flag
					sps->seq_scaling_matrix_present_flag = (bool)u(1);

					//int seq_scaling_list_present_flag[8];
					if (sps->seq_scaling_matrix_present_flag)
					{
						// unsigned int n_ScalingList = (sps->chroma_format_idc != YUV444) ? 8 : 12;
						for (int i = 0; i < 8; i++)
						{
							sps->seq_scaling_list_present_flag[i] = u(1);
							if (sps->seq_scaling_list_present_flag[i])
							{
								Scaling_List(sps->ScalingList4x4[i % 6], i < 6 ? 16 : 64, sps->UseDefaultScalingMatrix4x4Flag[i % 6]);
							}
						}
					}
				}
				sps->log2_max_frame_num_minus4 = Ue();
				sps->pic_order_cnt_type = Ue();

				if (sps->pic_order_cnt_type == 0)
					sps->log2_max_pic_order_cnt_lsb_minus4 = Ue();
				else if (sps->pic_order_cnt_type == 1)
				{
					sps->delta_pic_order_always_zero_flag = (bool)u(1);
					sps->offset_for_non_ref_pic = Se();
					sps->offset_for_top_to_bottom_field = Se();
					sps->num_ref_frames_in_pic_order_cnt_cycle = Ue();
					for (i = 0; i < sps->num_ref_frames_in_pic_order_cnt_cycle && i < 256; i++)
						sps->offset_for_ref_frame[i] = Se();
				};
				sps->num_ref_frames = Ue();
				sps->gaps_in_frame_num_value_allowed_flag = (bool)u(1);
				sps->pic_width_in_mbs_minus1 = Ue();
				sps->pic_height_in_map_units_minus1 = Ue();
				sps->frame_mbs_only_flag = (bool)u(1);

				if (!sps->frame_mbs_only_flag)
				{
					sps->mb_adaptive_frame_field_flag = (bool)u(1);
				}
				sps->direct_8x8_inference_flag = (bool)u(1);
				sps->frame_cropping_flag = (bool)u(1);
				if (sps->frame_cropping_flag)
				{
					sps->frame_cropping_rect_left_offset = Ue();
					sps->frame_cropping_rect_right_offset = Ue();
					sps->frame_cropping_rect_top_offset = Ue();
					sps->frame_cropping_rect_bottom_offset = Ue();
				}
				sps->vui_parameters_present_flag = (bool)u(1);

				InitVUI(sps);
				ReadVUI(sps);
			}
			
			inline void ParseSPS(unsigned char* pbuf, unsigned int len, seq_parameter_set_rbsp_t* sps)
			{
				if (sps == NULL || len == 0 ) 
					return;

				_cursor.p = pbuf;
				_cursor.len = len;
				ProcessSPS(sps);

			}

			bool parse_w_h_from_sps(unsigned char* pbuf, unsigned int len, unsigned short& width, unsigned short& height)
			{
				if (!pbuf || len == 0)
					return false;

				seq_parameter_set_rbsp_t sps;
#ifdef _WIN32
				std::fill((char*)&sps, (char*)&sps + sizeof(sps), 0);
#else
				memset_s(&sps, sizeof(sps), 0, sizeof(sps));
#endif
				ParseSPS(pbuf, len, &sps);
				if (sps.frame_mbs_only_flag)
				{
					width = ((sps.pic_width_in_mbs_minus1 + 1) * 16) - sps.frame_cropping_rect_left_offset * 2 - sps.frame_cropping_rect_right_offset * 2;
					height = ((2 - sps.frame_mbs_only_flag) * (sps.pic_height_in_map_units_minus1 + 1) * 16) - (sps.frame_cropping_rect_top_offset * 2) - (sps.frame_cropping_rect_bottom_offset * 2);
				}
				else
				{
					width = (sps.pic_width_in_mbs_minus1 + 1) * 16;
					height = (sps.pic_height_in_map_units_minus1 + 1) * 16;
					if (height == 1088 || height == 608)
					{
						height -= 8;
					}
				}

				if (!width || !height)
					return false;
				return true;
			}
		};

		// T-REC-H.265-201906-S 
		struct sps_h265
		{
			struct vc_params_t
			{
				int width;
				int height;
				int profile;
				int level;
				int nal_length_size;
				vc_params_t() : width(0), height(0), profile(0), level(0), nal_length_size(0)
				{
				}
			};

			class NALBitstream
			{
			public:
				NALBitstream() : m_data(NULL), m_len(0), m_idx(0), m_bits(0), m_byte(0), m_zeros(0) {};
				NALBitstream(void* data, int len) { Init(data, len); };
				void Init(void* data, int len) { m_data = (char*)data; m_len = len; m_idx = 0; m_bits = 0; m_byte = 0; m_zeros = 0; };


				char GetBYTE()
				{
					if (m_idx >= m_len)
						return 0;
					char b = m_data[m_idx++];

					// to avoid start-code emulation, a char 0x03 is inserted
					// after any 00 00 pair. Discard that here.
					if (b == 0)
					{
						m_zeros++;
						if ((m_idx < m_len) && (m_zeros == 2) && (m_data[m_idx] == 0x03))
						{

							m_idx++;
							m_zeros = 0;
						}
					}

					else
					{
						m_zeros = 0;
					}
					return b;
				};

				unsigned long GetBit()
				{
					if (m_bits == 0)
					{
						m_byte = GetBYTE();
						m_bits = 8;
					}
					m_bits--;
					return (m_byte >> m_bits) & 0x1;
				};

				unsigned long GetWord(int bits)
				{
					unsigned long u = 0;
					while (bits > 0)
					{
						u <<= 1;
						u |= GetBit();
						bits--;
					}
					return u;
				};
				unsigned long GetUE()
				{
					// Exp-Golomb entropy coding: leading zeros, then a one, then
					// the data bits. The number of leading zeros is the number of
					// data bits, counting up from that number of 1s as the base.
					// That is, if you see
					//      0001010
					// You have three leading zeros, so there are three data bits (010)
					// counting up from a base of 111: thus 111 + 010 = 1001 = 9
					int zeros = 0;
					while (m_idx < m_len && GetBit() == 0) zeros++;
					return GetWord(zeros) + ((1 << zeros) - 1);
				};


				signed long GetSE()
				{
					// same as UE but signed.
					// basically the unsigned numbers are used as codes to indicate signed numbers in pairs
					// in increasing value. Thus the encoded values
					//      0, 1, 2, 3, 4
					// mean
					//      0, 1, -1, 2, -2 etc
					unsigned long UE = GetUE();
					bool positive = UE & 1;
					signed long SE = (UE + 1) >> 1;
					if (!positive)
					{
						SE = -SE;
					}
					return SE;
				};

			private:
				char* m_data;
				int m_len;
				int m_idx;
				int m_bits;
				char m_byte;
				int m_zeros;
			};


			inline bool  rsParseSequenceParameterSet(char* data, int size, vc_params_t& params)
			{
				if (data == NULL || size < 20)
				{
					return false;
				}

				NALBitstream bs(data, size);

				// seq_parameter_set_rbsp()
				bs.GetWord(4);// sps_video_parameter_set_id
				int sps_max_sub_layers_minus1 = bs.GetWord(3); // "The value of sps_max_sub_layers_minus1 shall be in the range of 0 to 6, inclusive."
				if (sps_max_sub_layers_minus1 > 6)
				{
					return false;
				}
				bs.GetWord(1);// sps_temporal_id_nesting_flag
				// profile_tier_level( sps_max_sub_layers_minus1 )
				{
					bs.GetWord(2);// general_profile_space
					bs.GetWord(1);// general_tier_flag
					params.profile = bs.GetWord(5);// general_profile_idc
					bs.GetWord(32);// general_profile_compatibility_flag[32]
					bs.GetWord(1);// general_progressive_source_flag
					bs.GetWord(1);// general_interlaced_source_flag
					bs.GetWord(1);// general_non_packed_constraint_flag
					bs.GetWord(1);// general_frame_only_constraint_flag
					bs.GetWord(44);// general_reserved_zero_44bits
					params.level = bs.GetWord(8);// general_level_idc
					unsigned char sub_layer_profile_present_flag[6] = { 0 };
					unsigned char sub_layer_level_present_flag[6] = { 0 };
					for (int i = 0; i < sps_max_sub_layers_minus1; i++) {
						sub_layer_profile_present_flag[i] = bs.GetWord(1);
						sub_layer_level_present_flag[i] = bs.GetWord(1);
					}
					if (sps_max_sub_layers_minus1 > 0) {
						for (int i = sps_max_sub_layers_minus1; i < 8; i++) {
							bs.GetWord(2); //reserved_zero_2bits
						}
					}
					for (int i = 0; i < sps_max_sub_layers_minus1; i++) {
						if (sub_layer_profile_present_flag[i]) {
							bs.GetWord(2);// sub_layer_profile_space[i]
							bs.GetWord(1);// sub_layer_tier_flag[i]
							bs.GetWord(5);// sub_layer_profile_idc[i]
							bs.GetWord(32);// sub_layer_profile_compatibility_flag[i][32]
							bs.GetWord(1);// sub_layer_progressive_source_flag[i]
							bs.GetWord(1);// sub_layer_interlaced_source_flag[i]
							bs.GetWord(1);// sub_layer_non_packed_constraint_flag[i]
							bs.GetWord(1);// sub_layer_frame_only_constraint_flag[i]
							bs.GetWord(44);// sub_layer_reserved_zero_44bits[i]
						}
						if (sub_layer_level_present_flag[i]) {
							bs.GetWord(8);// sub_layer_level_idc[i]
						}
					}
				}
				unsigned long sps_seq_parameter_set_id = bs.GetUE(); // "The  value  of sps_seq_parameter_set_id shall be in the range of 0 to 15, inclusive."
				if (sps_seq_parameter_set_id > 15) {
					return false;
				}
				unsigned long chroma_format_idc = bs.GetUE(); // "The value of chroma_format_idc shall be in the range of 0 to 3, inclusive."
				if (sps_seq_parameter_set_id > 3) {
					return false;
				}
				unsigned int separate_colour_plane_flag = 0;
				if (chroma_format_idc == 3) {
					bs.GetWord(1);// separate_colour_plane_flag
				}
				params.width = bs.GetUE(); // pic_width_in_luma_samples
				params.height = bs.GetUE(); // pic_height_in_luma_samples
				if (bs.GetWord(1)) {// conformance_window_flag
					unsigned int  conf_win_left_offset = bs.GetUE();
					unsigned int  conf_win_right_offset = bs.GetUE(); 
					unsigned int  conf_win_top_offset = bs.GetUE();
					unsigned int  conf_win_bottom_offset = bs.GetUE();

					unsigned int sub_width_c = (((1 == chroma_format_idc) || (2 == chroma_format_idc)) && (0 == separate_colour_plane_flag)) ? 2 : 1;
					unsigned int sub_height_c = ((1 == chroma_format_idc) && (0 == separate_colour_plane_flag)) ? 2 : 1;
					params.width -= sub_width_c * (conf_win_right_offset + conf_win_left_offset);
					params.height -= sub_height_c * (conf_win_bottom_offset + conf_win_top_offset);
				}
				unsigned long bit_depth_luma_minus8 = bs.GetUE();
				unsigned long bit_depth_chroma_minus8 = bs.GetUE();
				if (bit_depth_luma_minus8 != bit_depth_chroma_minus8) {
					return false;
				}

				return true;
			}

#if 0
			int main(int argc, char* argv[])
			{
				vc_params_t params = { 0 };
				char Sps[34] = { 0X42,0X01,0X01,0X01,0X60,0X00,
					0X00,0X03,0X00,0Xb0,0X00,0X00,0X03,0X00,
					0X00,0X03,0X00,0X5b,0XA0,0X02,0X80,0X80,
					0X2d,0X16,0X36,0Xb9,0X24,0Xcb,0Xd3,0x70,0x10,0x10, 0x10, 0x08 };
				rsParseSequenceParameterSet(Sps, 41, params);
				printf("%d-%d-%d\n", params.width, params.height, params.level);

				return 0;
			}
#endif

		};


		// rfc2435
		struct jpeg
		{
			inline unsigned char* MakeDRIHeader(unsigned char* p, int dri)
			{
				*p++ = 0xff;
				*p++ = 0xdd;            /* DRI */
				*p++ = 0x0;             /* length msb */
				*p++ = 4;               /* length lsb */
				*p++ = dri >> 8;        /* dri msb */
				*p++ = dri & 0xff;      /* dri lsb */
				return (p);
			}

			inline unsigned char* MakeQuantHeader(unsigned char* p, unsigned char* qt, int tableNo)
			{

				*p++ = 0xff;
				*p++ = 0xdb;            /* DQT */
				*p++ = 0;               /* length msb */
				*p++ = 67;              /* length lsb */
				*p++ = tableNo;
				memcpy_s(p, 64, qt, 64);
				return (p + 64);
			}

			inline unsigned char* MakeHuffmanHeader(unsigned char* p, const unsigned char* codelens, int ncodes,
				const unsigned char* symbols, int nsymbols, int tableNo,
				int tableClass)
			{
				*p++ = 0xff;
				*p++ = 0xc4;            /* DHT */
				*p++ = 0;               /* length msb */
				*p++ = 3 + ncodes + nsymbols; /* length lsb */
				*p++ = (tableClass << 4) | tableNo;
				memcpy_s(p, ncodes, codelens, ncodes);
				p += ncodes;
				memcpy_s(p, nsymbols, symbols, nsymbols);
				p += nsymbols;
				return (p);
			}

			inline  int av_clip(int a, int amin, int amax)
			{

				if (a < amin) return amin;
				else if (a > amax) return amax;
				else               return a;
			}

			inline void create_default_qtables(unsigned char* qtables, unsigned char  q)
			{
				static const unsigned char default_quantizers[128] = {
					/* luma table */
					16,  11,  12,  14,  12,  10,  16,  14,
					13,  14,  18,  17,  16,  19,  24,  40,
					26,  24,  22,  22,  24,  49,  35,  37,
					29,  40,  58,  51,  61,  60,  57,  51,
					56,  55,  64,  72,  92,  78,  64,  68,
					87,  69,  55,  56,  80,  109, 81,  87,
					95,  98,  103, 104, 103, 62,  77,  113,
					121, 112, 100, 120, 92,  101, 103, 99,

					/* chroma table */
					17,  18,  18,  24,  21,  24,  47,  26,
					26,  47,  99,  66,  56,  66,  99,  99,
					99,  99,  99,  99,  99,  99,  99,  99,
					99,  99,  99,  99,  99,  99,  99,  99,
					99,  99,  99,  99,  99,  99,  99,  99,
					99,  99,  99,  99,  99,  99,  99,  99,
					99,  99,  99,  99,  99,  99,  99,  99,
					99,  99,  99,  99,  99,  99,  99,  99
				};

				int factor = q;
				int i;

				factor = av_clip(q, 1, 99);

				if (q < 50)
					q = 5000 / factor;
				else
					q = 200 - factor * 2;

				for (i = 0; i < 128; i++) {
					int val = (default_quantizers[i] * q + 50) / 100;

					/* Limit the quantizers to 1 <= q <= 255. */
					val = av_clip(val, 1, 255);
					qtables[i] = val;
				}
			}

			inline unsigned int jpeg_create_header(unsigned char* p, unsigned int type, unsigned int w,
				unsigned int h, unsigned char* qtable, int nb_qtable, int dri)
			{
				static const unsigned char lum_dc_codelens[16] = {
					  0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0,
				};

				static const unsigned char lum_dc_symbols[12] = {
					  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
				};

				static const unsigned char lum_ac_codelens[16] = {
					  0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d,
				};

				static const unsigned char lum_ac_symbols[162] = {
					  0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12,
					  0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07,
					  0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08,
					  0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0,
					  0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0a, 0x16,
					  0x17, 0x18, 0x19, 0x1a, 0x25, 0x26, 0x27, 0x28,
					  0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
					  0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
					  0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59,
					  0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69,
					  0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79,
					  0x7a, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
					  0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98,
					  0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7,
					  0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6,
					  0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5,
					  0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4,
					  0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2,
					  0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea,
					  0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8,
					  0xf9, 0xfa,
				};

				static const unsigned char chm_dc_codelens[16] = {
					  0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
				};

				static const unsigned char chm_dc_symbols[12] = {
					  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, };


				static const unsigned char chm_ac_codelens[16] = {
					  0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77,
				};

				static const unsigned char chm_ac_symbols[162] = {
					  0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21,
					  0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71,
					  0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91,
					  0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0,
					  0x15, 0x62, 0x72, 0xd1, 0x0a, 0x16, 0x24, 0x34,
					  0xe1, 0x25, 0xf1, 0x17, 0x18, 0x19, 0x1a, 0x26,
					  0x27, 0x28, 0x29, 0x2a, 0x35, 0x36, 0x37, 0x38,
					  0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
					  0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
					  0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68,
					  0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78,
					  0x79, 0x7a, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
					  0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96,
					  0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5,
					  0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4,
					  0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3,
					  0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2,
					  0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda,
					  0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9,
					  0xea, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8,
					  0xf9, 0xfa,
				};

				

				unsigned char* start = p;
				int i;
				w <<= 3;
				h <<= 3;

				*p++ = 0xff;
				*p++ = 0xd8;

				for (i = 0; i < nb_qtable; i++)
				{
					p = MakeQuantHeader(p, qtable + 64 * i, i);
				}

				if (dri)
				{
					p = MakeDRIHeader(p, dri);
				}

				*p++ = 0xff;
				*p++ = 0xc0;            /* SOF */
				*p++ = 0;               /* length msb */
				*p++ = 17;              /* length lsb */
				*p++ = 8;               /* 8-bit precision */
				*p++ = h >> 8;          /* height msb */
				*p++ = h;               /* height lsb */
				*p++ = w >> 8;          /* width msb */
				*p++ = w;               /* wudth lsb */
				*p++ = 3;               /* number of components */
				*p++ = 1;               /* comp 0 */
				if (type == 0 || type == 64)
					*p++ = 0x21;    /* hsamp = 2, vsamp = 1 */ /* 64-���ݴ� */ 
				else
					*p++ = 0x22;    /* hsamp = 2, vsamp = 2 */
				*p++ = 0;               /* quant table 0 */
				*p++ = 2;               /* comp 1 */
				*p++ = 0x11;            /* hsamp = 1, vsamp = 1 */
				*p++ = (nb_qtable == 2 ? 1 : 0);               /* quant table  */
				*p++ = 3;               /* comp 2 */
				*p++ = 0x11;            /* hsamp = 1, vsamp = 1 */
				*p++ = (nb_qtable == 2 ? 1 : 0);               /* quant table  */

				/*DHT start*/
				p = MakeHuffmanHeader(p, lum_dc_codelens,
					sizeof(lum_dc_codelens),
					lum_dc_symbols,
					sizeof(lum_dc_symbols), 0, 0);
				p = MakeHuffmanHeader(p, lum_ac_codelens,
					sizeof(lum_ac_codelens),
					lum_ac_symbols,
					sizeof(lum_ac_symbols), 0, 1);
				p = MakeHuffmanHeader(p, chm_dc_codelens,
					sizeof(chm_dc_codelens),
					chm_dc_symbols,
					sizeof(chm_dc_symbols), 1, 0);
				p = MakeHuffmanHeader(p, chm_ac_codelens,
					sizeof(chm_ac_codelens),
					chm_ac_symbols,
					sizeof(chm_ac_symbols), 1, 1);

				*p++ = 0xff;
				*p++ = 0xda;            /* SOS */
				*p++ = 0;               /* length msb */
				*p++ = 12;              /* length lsb */
				*p++ = 3;               /* 3 components */
				*p++ = 1;               /* comp 0 */
				*p++ = 0;               /* huffman table 0 */
				*p++ = 2;               /* comp 1 */
				*p++ = 0x11;            /* huffman table 1 */
				*p++ = 3;               /* comp 2 */
				*p++ = 0x11;            /* huffman table 1 */
				*p++ = 0;               /* first DCT coeff */
				*p++ = 63;              /* last DCT coeff */
				*p++ = 0;               /* sucessive approx. */

				return (p - start); //at most 701
			}
		};

		struct jpeg_parse_result
		{
			boost::shared_array<unsigned char> phead;
			unsigned int head_len;
			unsigned short width;
			unsigned short height;

			jpeg_parse_result() : head_len(0), width(0), height(0)
			{
			}
		};
		
		
		enum running_status
		{
			INIT = 0,
			CONNECTED,
			OPTIONOK,
			DESCRIBEOK,
			SETUPVIDEOOK,
			SETUPAUDIOOK,
			SENTPLAY,
			STREAMING,
			HEARTBEATSTARTED,
		};

		struct dbg_info
		{
			unsigned int channel;
			unsigned int stream_type;
		};	
		
		/////////////////////////////end of stream handler///////////////////////////////////////


		///////////////////////////////callbacks/////////////////////////////////////////////

		typedef hl::strand::callback<void(void)> timeout_cb_type;
		typedef hl::strand::callback<void(error_type)> report_cb_type;
		typedef std::function<void(const boost::system::error_code&, bool)> connected_cb_type;

		///////////////////////////////end of callbacks/////////////////////////////////////////////


		///////////////////////////////internal classes/////////////////////////////////////////////

		template <typename T>
		struct cb_adaptor
		{
		private:
			T _bind_fun;

		public:
			cb_adaptor (T bind_fun) : _bind_fun(bind_fun) {}

			void operator()(const boost::system::error_code& error_code, bool endpoint_empty) const
			{
				_bind_fun(error_code, endpoint_empty);
			}

			void operator()(const boost::system::error_code& error_code, const boost::asio::ip::tcp::endpoint&) const
			{
				(*this)(error_code, false);
			}

		
		};

		struct customization_
		{
			customization_() {}
			customization_(unsigned int c) : _custom(c) {}

			void set(client::customization value) {
			    _custom |= static_cast<unsigned int>(value);
			}

			bool has(client::customization value) {
			    return (_custom & static_cast<unsigned int>(value)) != 0;
			}

		private:
			unsigned int _custom{0};
		};

		class connection_http: public boost::enable_shared_from_this<connection_http>, public hl::strand::cpu, public boost::asio::coroutine
		{
			typedef std::function<void(const boost::system::error_code&, bool)> internal_connected_cb_type;
			typedef std::function<void(const boost::system::error_code&)> internal_send_cb_type;
			typedef std::function<void(const char*, size_t len)> internal_recv_cb_type;

			class conn_impl : public boost::enable_shared_from_this<conn_impl>, public hl::strand::cpu, public boost::asio::coroutine
			{
				bool _dead;
				boost::asio::ip::tcp::resolver _resolver;
				boost::asio::ip::tcp::socket _socket;
				bool _over_ssl;
				boost::asio::ssl::context _ctx;
				boost::asio::ssl::stream<boost::asio::ip::tcp::socket> _socket_ssl;
				std::string _host;
				std::string _port;
				std::string _send_buff;
				std::vector<char> _recv_buff;
				size_t _recv_len;

				internal_connected_cb_type _cb_connected;
				internal_send_cb_type _cb_send;
				internal_recv_cb_type _cb_recv;
				dbg_info _dbg;

				void connect()
				{
					_resolver.async_resolve(_host, _port, std::bind(&conn_impl::on_resolve, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				}

				void on_resolve(const boost::system::error_code& error, const boost::asio::ip::tcp::resolver::results_type& endpoints)
				{
					if (error || endpoints.empty())
					{
						if (error)
							RTSP_CLIENT_DBG("chn%1%-stream%2% resolve error:%3%", _dbg.channel, _dbg.stream_type, error.message());
						else
							RTSP_CLIENT_DBG("chn%1%-stream%2% endpoints is empty!!%", _dbg.channel, _dbg.stream_type);

						if (_cb_connected)
							_cb_connected(error, endpoints.empty());

						return;
					}

					if (_over_ssl)
						boost::asio::async_connect(_socket_ssl.lowest_layer(), endpoints, std::bind(&conn_impl::on_conncet, shared_from_this(), std::placeholders::_1));
					else
						boost::asio::async_connect(_socket.lowest_layer(), endpoints, std::bind(&conn_impl::on_conncet, shared_from_this(), std::placeholders::_1));
				}

				void on_conncet(const boost::system::error_code& error)
				{
					if (_dead)
						return;

					if (error)
					{
						if (_cb_connected)
							_cb_connected(error, false);
						return;
					}

					if (_over_ssl)
						_socket_ssl.async_handshake(boost::asio::ssl::stream_base::client, std::bind(&conn_impl::on_shake, shared_from_this(), std::placeholders::_1));
					else
						go();
				}

				void on_shake(const boost::system::error_code& error)
				{
					if (_dead)
						return;

					if (error)
					{
						if (_cb_connected)
							_cb_connected(error, false);
						return;
					}

					go();
				}

				void send_request()
				{
#ifdef DBG
					RTSP_CLIENT_DBG("chn%1%-stream%2% send: \n %3%", _dbg.channel, _dbg.stream_type, _send_buff);
#endif
					if (_over_ssl)
						boost::asio::async_write(_socket_ssl, boost::asio::buffer(_send_buff), std::bind(&conn_impl::call_cb_send, shared_from_this(), std::placeholders::_1));
					else
						boost::asio::async_write(_socket, boost::asio::buffer(_send_buff), std::bind(&conn_impl::call_cb_send, shared_from_this(), std::placeholders::_1));
				}

				void call_cb_send(const boost::system::error_code& error)
				{
					if (_dead)
						return;

					_cb_send(error);
				}


				#include <boost/asio/yield.hpp>
				void go(const boost::system::error_code& error = boost::system::error_code(), size_t bytes_transferred = 0)
				{
					if (_dead)
						return;

					if (error)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% error:%3%", _dbg.channel, _dbg.stream_type, error.message());

						if (_cb_recv)
							_cb_recv(NULL, 0);
						return;
					}

					reenter(this)
					{				
						try
						{
							_socket_ssl.set_verify_mode(boost::asio::ssl::verify_none);
							_socket_ssl.set_verify_callback(boost::asio::ssl::rfc2818_verification(_host));
						}
						catch (boost::system::error_code & ec)
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% socket_ssl error:%3%", _dbg.channel, _dbg.stream_type, ec.message());
						}

						yield connect();
						if (_cb_connected)
						{
							yield _cb_connected(boost::system::error_code(), false);
						}

						for (;;)
						{
							if (_over_ssl)
								yield _socket_ssl.async_read_some(boost::asio::buffer(&_recv_buff[_recv_len], _recv_buff.size() - _recv_len - 1),
									std::bind(&conn_impl::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
							else
								yield _socket.async_read_some(boost::asio::buffer(&_recv_buff[_recv_len], _recv_buff.size() - _recv_len - 1),
									std::bind(&conn_impl::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

							_recv_len += bytes_transferred;

							_recv_buff[_recv_len] = '\0';
							if (!strstr(_recv_buff.data(), "\r\n\r\n"))
								continue;

							std::cout << _recv_buff.data() << std::endl;
							if (_cb_recv)
								_cb_recv(_recv_buff.data(), _recv_len);

							yield return;
						}
					}
				}
				#include <boost/asio/unyield.hpp>


			public:
				conn_impl(const dbg_info& dbg, const std::string& host, const std::string& port, bool over_ssl) : _dead(false),
					_resolver(get_strand()), _socket(get_strand()), _over_ssl(over_ssl), _ctx(boost::asio::ssl::context::sslv23), _socket_ssl(get_strand(), _ctx),
					_host(host), _port(port), _dbg(dbg)
				{
					_recv_buff.resize(4096);
					_recv_len = 0;

					if (!SSL_set_tlsext_host_name(_socket_ssl.native_handle(), _host.c_str()))
						std::cout << "SSL_set_tlsext_host_name fail";
				}

#ifdef DBG
				~conn_impl()
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% ~conn_impl", _dbg.channel, _dbg.stream_type);
				}
#endif

				boost::asio::ip::tcp::socket& get_socket()
				{
					return _socket;
				}

				boost::asio::ssl::stream<boost::asio::ip::tcp::socket>& get_socket_ssl()
				{
					return _socket_ssl;
				}

				void start(const internal_connected_cb_type& cb)
				{
					_cb_connected = cb;
					go();
				}

				void send(const std::string& msg, const internal_send_cb_type& cb)
				{
					_send_buff = msg;
					_cb_send = cb;

					send_request();
				}

				void recv(const internal_recv_cb_type& cb)
				{
					_cb_recv = cb;
					_recv_len = 0;

					go();
				}

				void close()
				{
					if (_dead)
						return;

					_dead = true;
					try
					{
						_socket.close();
						_socket_ssl.lowest_layer().close();
					} 
					catch (const std::exception& ec)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% socket close error:%3%", _dbg.channel, _dbg.stream_type, ec.what());
					}
					_cb_connected = NULL;
					_cb_send = NULL;
					_cb_recv = NULL;
				}
			};

			bool _dead;
			boost::shared_ptr<conn_impl> _get;
			boost::shared_ptr<conn_impl> _post;
			std::string _url;
			std::string _session_cookie;

			connected_cb_type _cb_connected;
			dbg_info _dbg;

			void connect_get()
			{
				_get->start(std::bind(&connection_http::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void on_connect(const boost::system::error_code& error, bool endpoints_empty)
			{
				if (_dead)
					return;

				if (error || endpoints_empty)
				{
					if (_cb_connected)
						_cb_connected(error, endpoints_empty);
					return;
				}

				go();
			}

			void  send_get()
			{
				boost::format msg("GET %1% HTTP/1.0\r\n"\
					"CSeq: 1\r\n"\
					"x-sessioncookie: %2%\r\n"\
					"Accept: application/x-rtsp-tunnelled\r\n"\
					"Cache-Control: no-cache\r\n"\
					"Pragma: no-cache\r\n\r\n");
				msg% _url% _session_cookie;

				_get->send(msg.str(), std::bind(&connection_http::on_send, shared_from_this(), std::placeholders::_1));
			}

			void on_send(const boost::system::error_code& error)
			{
				if (_dead)
					return;

				if (error)
				{
					if (_cb_connected)
						_cb_connected(error, false);
					return;
				}

				go();
			}

			void recv_get()
			{
				_get->recv(std::bind(&connection_http::on_recv_get, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void on_recv_get(const char* str, size_t len)
			{
				if (_dead)
					return;

				if (!str)
				{
					if (_cb_connected)
						_cb_connected(boost::system::error_code(), true);
				}

				boost::string_view sv(str, len);
				BOOST_AUTO(ir_len, boost::find_first(sv, "200 OK"));
				if (ir_len.empty())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% invalid response of get streaming request", _dbg.channel, _dbg.stream_type);

					if (_cb_connected)
						_cb_connected(boost::system::error_code(), true);
					return;
				}

				go();
			}

			void connect_post()
			{
				_post->start(std::bind(&connection_http::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void send_post()
			{
				boost::format msg("POST %1% HTTP/1.0\r\n"\
					"CSeq: 1\r\n"\
					"x-sessioncookie: %2%\r\n"\
					"Content-Type: application/x-rtsp-tunnelled\r\n"\
					"Pragma: no-cache\r\n"\
					"Cache-Control: no-cache\r\n"\
					"Content-Length: 32767\r\n"\
					"Expires: Sun, 9 Jan 1972 00:00:00 GMT\r\n\r\n");
				msg% _url% _session_cookie;

				_post->send(msg.str(), std::bind(&connection_http::on_send, shared_from_this(), std::placeholders::_1));
			}


#include <boost/asio/yield.hpp>
			void go(const boost::system::error_code& error = boost::system::error_code(), size_t bytes_transferred = 0)
			{
				if (_dead)
					return;

				if (error)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% error:%3%", _dbg.channel, _dbg.stream_type, error.message());
					close();
					return;
				}

				reenter(this)
				{
					yield connect_get();
					yield send_get();
					yield recv_get();

					yield connect_post();
					yield send_post();

					if (_cb_connected)
						_cb_connected(boost::system::error_code(), false);
				}
			}
#include <boost/asio/unyield.hpp>

		public:
			connection_http(const dbg_info& dbg) :_dead(false), _session_cookie(hl::uuid_generator::gen()), _dbg(dbg)
			{
				
			}

#ifdef DBG
			~connection_http()
			{
				RTSP_CLIENT_DBG("chn%1%-stream%2% ~connection_http", _dbg.channel, _dbg.stream_type);
			}
#endif

			void connect(const std::string& host, const std::string& port, const std::string& url, bool over_ssl, const connected_cb_type& cb)
			{
				_url = url;
				_get = boost::make_shared<conn_impl>(_dbg, host, port, over_ssl);
				_post = boost::make_shared<conn_impl>(_dbg, host, port, over_ssl);

				_cb_connected = cb;
				go();
			}

			boost::asio::ip::tcp::socket& get_read_socket()
			{
				return _get->get_socket();
			}

			boost::asio::ip::tcp::socket& get_write_socket()
			{
				return _post->get_socket();
			}

			boost::asio::ssl::stream<boost::asio::ip::tcp::socket>& get_read_socket_ssl()
			{
				return _get->get_socket_ssl();
			}

			boost::asio::ssl::stream<boost::asio::ip::tcp::socket>& get_write_socket_ssl()
			{
				return _post->get_socket_ssl();
			}

			void close()
			{
				if (_dead)
					return;
					
				_dead = true;
				_get->close();
				_post->close();
				_cb_connected = NULL;
			}
		};

		class connection : public boost::enable_shared_from_this<connection>, public hl::strand::cpu
		{
			bool _dead;
			client::transmission_mode _trans_mode;
			boost::asio::ip::tcp::resolver _resolver;
			boost::asio::ip::tcp::socket _socket;
			boost::asio::steady_timer _timer;
			unsigned int _tick;
			unsigned int _timeout;
			timeout_cb_type _timeout_cb;
			dbg_info _dbg;

			boost::shared_ptr<connection_http> _impl_https;

			template <typename ConnectHandler>
			void on_http_connect(const boost::system::error_code& error_code, bool endpoints_empty, const ConnectHandler& handler)
			{
				if (_dead)
					return;

				handler(error_code, endpoints_empty);
			}

			template <typename ConnectHandler>
			void on_resolve(const boost::system::error_code& error_code, boost::asio::ip::tcp::resolver::results_type endpoints, const ConnectHandler& handler)
			{
				if (_dead)
					return;

				if (error_code || endpoints.empty())
				{
					handler(error_code, endpoints.empty());
					stop();
					return;
				}

				boost::asio::async_connect(_socket.lowest_layer(), endpoints, handler);
			}

			template <typename SendHandler>
			void on_send(const boost::_bi::protected_bind_t<SendHandler>& handler, const boost::system::error_code& error_code)
			{
				if (_dead)
					return;

				// _tick = 0; // rtcp 5s����һ��
				handler(error_code);
			}

			template <typename RecvHandler>
			void on_recv(const boost::_bi::protected_bind_t<RecvHandler>& handler, const boost::system::error_code& error_code, size_t bytes_transferred)
			{
				if (_dead)
					return;

				_tick = 0;
				handler(error_code, bytes_transferred);
			}

			void on_timeout()
			{
				if (_dead)
					return;

				if (++_tick < _timeout)
				{
					_timer.expires_after(std::chrono::seconds(1));
					_timer.async_wait(HL_STRAND_BIND(&connection::on_timeout, shared_from_this()));
					return;
				}

				if (_timeout_cb) _timeout_cb();
				// stop();
			}

		public:
			connection(const dbg_info& dbg, client::transmission_mode trans_mode, const timeout_cb_type& timeout_cb, unsigned int time = 10)
				: _dead(false), _trans_mode(trans_mode), _resolver(get_strand()), _socket(get_strand()), _timer(get_strand()), _tick(0), _dbg(dbg)
			{
				_timeout_cb = timeout_cb;
				_timeout = time;
			}

#ifdef DBG
			~connection()
			{
				RTSP_CLIENT_DBG("chn%1%-stream%2% ~connection", _dbg.channel, _dbg.stream_type);
			}
#endif

			void stop()
			{
				HL_STRAND_ENSURE(&connection::stop, shared_from_this());
				
				if (_dead)
					return;
				
				try
				{
					if (_socket.is_open())
						RTSP_CLIENT_DBG("chn%1%-stream%2% stop, local_port=%3%", _dbg.channel, _dbg.stream_type, _socket.local_endpoint().port());
				}
				catch (const std::exception & ec)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% getport error=:%3%", _dbg.channel, _dbg.stream_type, ec.what());
				}

				_dead = true;
				try
				{
					_resolver.cancel();
				}
				catch (const std::exception & ec)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% _resolver.cancel error:%3%", _dbg.channel, _dbg.stream_type, ec.what());
				}
				
				try
				{
					_timer.cancel();
					_socket.close();
				}
				catch (const std::exception & ec)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% close error:%3%", _dbg.channel, _dbg.stream_type, ec.what());
				}				
				_timeout_cb = NULL;
				if (_impl_https)
					_impl_https->close();
			}

			template <typename ConnectHandler>
			void connect(const std::string& host, const std::string& port, const std::string& url, const ConnectHandler& handler)
			{
				HL_STRAND_INVOKE_SOCKET_OP(&connection::connect<ConnectHandler>, shared_from_this(), host, port, url, handler);

				if (_trans_mode == client::OVER_HTTP || _trans_mode == client::OVER_HTTPS)
				{
					_impl_https = boost::make_shared<connection_http>(_dbg);
					_impl_https->connect(host, port, url, _trans_mode == client::OVER_HTTPS, HL_STRAND_BIND(&connection::on_http_connect<ConnectHandler>,
						shared_from_this(), std::placeholders::_1, std::placeholders::_2, handler));
				}
				else
					_resolver.async_resolve(host, port, HL_STRAND_BIND(&connection::on_resolve<ConnectHandler>,
						shared_from_this(), std::placeholders::_1, std::placeholders::_2, handler));

				_timer.expires_after(std::chrono::seconds(1));
				_timer.async_wait(HL_STRAND_BIND(&connection::on_timeout, shared_from_this()));
			}

			template <typename Buffer, typename SendHandler>
			void send(const Buffer& buffer, const SendHandler& handler)
			{
				HL_STRAND_INVOKE_SOCKET_OP((&connection::send<Buffer, SendHandler>), shared_from_this(), buffer, handler);

				if (_trans_mode == client::OVER_HTTPS)
					boost::asio::async_write(_impl_https->get_write_socket_ssl(), buffer, HL_STRAND_BIND(&connection::on_send<SendHandler>,
						shared_from_this(), boost::protect(handler), std::placeholders::_1));
				else if (_trans_mode == client::OVER_HTTP)
					boost::asio::async_write(_impl_https->get_write_socket(), buffer, HL_STRAND_BIND(&connection::on_send<SendHandler>,
						shared_from_this(), boost::protect(handler), std::placeholders::_1));
				else
					boost::asio::async_write(_socket, buffer, HL_STRAND_BIND(&connection::on_send<SendHandler>,
						shared_from_this(), boost::protect(handler), std::placeholders::_1));
			}

			template <typename Buffer, typename RecvHandler>
			void receive(const Buffer& buffer, const RecvHandler& handler)
			{
				HL_STRAND_INVOKE_SOCKET_OP((&connection::receive<Buffer, RecvHandler>), shared_from_this(), buffer, handler);

				if (_trans_mode == client::OVER_HTTPS)
					_impl_https->get_read_socket_ssl().async_read_some(buffer, HL_STRAND_BIND(&connection::on_recv<RecvHandler>,
						shared_from_this(), boost::protect(handler), std::placeholders::_1, std::placeholders::_2));
				else if (_trans_mode == client::OVER_HTTP)
					_impl_https->get_read_socket().async_read_some(buffer, HL_STRAND_BIND(&connection::on_recv<RecvHandler>,
						shared_from_this(), boost::protect(handler), std::placeholders::_1, std::placeholders::_2));
				else
					_socket.async_read_some(buffer, HL_STRAND_BIND(&connection::on_recv<RecvHandler>,
						shared_from_this(), boost::protect(handler), std::placeholders::_1, std::placeholders::_2));
			}
		}; // connection
		typedef boost::shared_ptr<connection> conn_ptr;

		class message_handler : public boost::enable_shared_from_this<message_handler>
		{
			boost::shared_ptr<helper::header_parser> _parser;
			std::string _send_content;
			unsigned int _cseq;

			client::connect_param _conn_param;
			std::string _response_body;
			stream_info _stream_info;
			talk_stream_info _stream_info_talk;
			keepalive_type _keepalive_type;

			bool _need_auth;
			std::string _server_auth_info;
			std::string _auth_info;
			dbg_info _dbg;
			std::string _digest_reuse;

			bool base64_encode(std::string& input)
			{
				typedef boost::archive::iterators::base64_from_binary<boost::archive::iterators::transform_width<std::string::const_iterator, 6, 8> > Base64EncodeIterator;
				std::stringstream result;
				try
				{
					std::copy(Base64EncodeIterator(input.begin()), Base64EncodeIterator(input.end()), std::ostream_iterator<char>(result));
				}
				catch (...)
				{
					std::cout << "Base64 encode error!!!!\n";
					return false;
				}

				size_t equal_count = (3 - input.length() % 3) % 3;
				for (size_t i = 0; i < equal_count; i++)
				{
					result.put('=');
				}

				input = result.str();
				return input.empty() == false;
			}

			bool base64_decode(std::string& input)
			{
				typedef boost::archive::iterators::transform_width<boost::archive::iterators::binary_from_base64<std::string::const_iterator>, 8, 6> Base64DecodeIterator;
				std::stringstream result;

				try
				{
					int end = input.size() - 1;
					if (input[end] == '=')
					{
						input.erase(end);
						end--;

						if (input[end] == '=')
						{
							input.erase(end);
						}
					}

					std::copy(Base64DecodeIterator(input.begin()), Base64DecodeIterator(input.end()), std::ostream_iterator<char>(result));
				}
				catch (...)
				{
					std::cout << "Base64 decode error!!!!\n";
					return false;
				}

				input = result.str();
				return input.empty() == false;
			}
			
			typedef std::pair<std::string, std::string> field_type;
			void build_head_field(const std::string& method_type, const std::vector<field_type>& fields, const std::string& uri = "")
			{
				boost::format msg("%1% %2% RTSP/1.0\r\n"\
					"CSeq: %3%\r\n");
				msg% method_type % (uri.empty() ? _conn_param.uri : uri) % ++_cseq;
				_send_content = msg.str();

				BOOST_FOREACH(const field_type & field, fields)
				{
					_send_content.append(field.first);
					_send_content.append(": ");
					_send_content.append(field.second);
					_send_content.append("\r\n");
				}
				_send_content.append("\r\n");

#ifdef DBG
				RTSP_CLIENT_DBG("chn%1%-stream%2% Send msg: %3%", _dbg.channel, _dbg.stream_type, _send_content);
#endif

				if (_conn_param.trans_mode == client::OVER_HTTP || _conn_param.trans_mode == client::OVER_HTTPS)
					base64_encode(_send_content);
			}

			void save_server_auth()
			{
				_server_auth_info = _parser->get_header_value("www-authenticate");
			}

			std::string parse_server_auth_info(bool& no_digest)
			{
				std::string auth_md5;
				std::string auth_sha256;
				no_digest = true;

				std::vector<std::string> server_auth;
				if (_server_auth_info.find(";") != std::string::npos)
					server_auth = split(_server_auth_info, ';');
				else
					server_auth.push_back(_server_auth_info);

				for (auto it = server_auth.begin(); it != server_auth.end(); it++)
				{
					if (it->find("Basic") != std::string::npos)
						continue;
					if (it->find("Digest") != std::string::npos)
						no_digest = false;
					if (it->find("algorithm") == std::string::npos || it->find("MD5", it->find("algorithm")) != std::string::npos)
						auth_md5 = *it;
					if ((it->find("algorithm") != std::string::npos) && (it->find("SHA-256", it->find("algorithm")) != std::string::npos))
						auth_sha256 = *it;
				}

				// if (_conn_param.support_md5 && !auth_md5.empty())
					return auth_md5;
				/*else if (!auth_sha256.empty())
					return auth_sha256;
				else
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% get auth failed. md5_swh=%3%, svr_info:%4%, authmd5:%5%, authsha256:%6%, ",
						_dbg.channel, _dbg.stream_type, (int)_conn_param.support_md5, _server_auth_info, auth_md5, auth_sha256);
					return std::string();
				}*/

			}

			void get_auth_info(const std::string& method_type, const std::string& uri = "")
			{
				if (!_server_auth_info.size())
					return;

				bool no_digest = true;
				std::string server_auth = parse_server_auth_info(no_digest);
				if (!no_digest && server_auth.empty())
					return;

				if (no_digest)
				{
					if (_auth_info.empty())
					{
						std::string auth = boost::str(boost::format("%1%:%2%") % _conn_param.usrname % _conn_param.pswd);
						_auth_info = "Basic ";
						_auth_info += web::base64::encode(auth.c_str(), auth.size());
					}
				}
				else
				{
					std::map < std::string, std::string > map_challengeDetails;
					_auth_info.clear();

					std::string challenge;
					if (_digest_reuse.empty())
						challenge = server_auth;

					//if (_conn_param.support_md5)
						digest_client::response(challenge, _conn_param.usrname, _conn_param.pswd, _conn_param.host,
							uri.empty() ? _conn_param.uri : uri, method_type, _auth_info, _digest_reuse, parse_details::rfc_ver::rfc2069);
					//else
					//	digest_client::response(challenge, _conn_param.usrname, _conn_param.pswd, _conn_param.host,
					//		uri.empty() ? _conn_param.uri : uri, method_type, _auth_info, _digest_reuse, parse_details::rfc_ver::rfc7616_sha256_only);
				}
			}

			template <typename SendHandler>
			void send_option(const conn_ptr& conn, const SendHandler& cb)
			{
				build_head_field("OPTIONS", std::vector<field_type>());
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_option_auth(const conn_ptr& conn, const SendHandler& cb)
			{
				save_server_auth();
				get_auth_info("OPTIONS");
				std::vector<field_type> fields;
				fields.emplace_back(field_type("Authorization", _auth_info));
				build_head_field("OPTIONS", fields);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}
			
			template <typename SendHandler>	
			void send_describe(const conn_ptr& conn, const SendHandler& cb, bool talk = false)
			{
				std::vector<field_type> fields;
				fields.emplace_back(field_type("Accept", "application/sdp"));
				if (talk)
					fields.emplace_back(field_type("Require", "www.onvif.org/ver20/backchannel"));
				if (_need_auth)
				{
					get_auth_info("DESCRIBE", _stream_info.video.control_uri);
					fields.emplace_back(field_type("Authorization", _auth_info));
				}
				build_head_field("DESCRIBE", fields);

				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_describe_auth(const conn_ptr& conn, const SendHandler& cb, bool talk = false)
			{
				if (_need_auth && _server_auth_info.empty())
				{
					save_server_auth();
				}
				get_auth_info("DESCRIBE");
				std::vector<field_type> fields;
				fields.emplace_back(field_type("Authorization", _auth_info));
				fields.emplace_back(field_type("Accept", "application/sdp"));
				if (talk)
					fields.emplace_back(field_type("Require", "www.onvif.org/ver20/backchannel"));
				build_head_field("DESCRIBE", fields);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_setup_video(const conn_ptr& conn, const SendHandler& cb)
			{
				std::vector<field_type> fields;
				if (_need_auth)
				{
					get_auth_info("SETUP");// _stream_info.video.control_uri
					fields.emplace_back(field_type("Authorization", _auth_info));
				}
				fields.emplace_back(field_type("Transport", "RTP/AVP/TCP;unicast;interleaved=0-1"));
				build_head_field("SETUP", fields, _stream_info.video.control_uri);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_setup_audio(const conn_ptr& conn, const SendHandler& cb)
			{
				std::vector<field_type> fields;
				if (_need_auth)
				{
					get_auth_info("SETUP"); // _stream_info.audio.control_uri
					fields.emplace_back(field_type("Authorization", _auth_info));
				}
				fields.emplace_back(field_type("Transport", "RTP/AVP/TCP;unicast;interleaved=2-3"));
				if (!_stream_info.session.empty())
					fields.emplace_back(field_type("Session", _stream_info.session));
				build_head_field("SETUP", fields, _stream_info.audio.control_uri);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_setup_talk(const conn_ptr& conn, const SendHandler& cb)
			{
				std::vector<field_type> fields;
				if (_need_auth)
				{
					get_auth_info("SETUP"); // _stream_info_talk.control_uri
					fields.emplace_back(field_type("Authorization", _auth_info));
				}
				fields.emplace_back(field_type("Transport", "RTP/AVP/TCP;unicast;interleaved=4-5"));
				fields.emplace_back(field_type("Require", "www.onvif.org/ver20/backchannel"));
				build_head_field("SETUP", fields, _stream_info_talk.control_uri);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_play_talk(const conn_ptr& conn, const SendHandler& cb)
			{
				std::vector<field_type> fields;
				if (_need_auth)
				{
					get_auth_info("PLAY");
					fields.emplace_back(field_type("Authorization", _auth_info));
				}
				fields.emplace_back(field_type("Session", _stream_info_talk.session));
				fields.emplace_back(field_type("Require", "www.onvif.org/ver20/backchannel"));
				build_head_field("PLAY", fields);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_play(const conn_ptr& conn, const SendHandler& cb)
			{
				std::vector<field_type> fields;
				if (_need_auth)
				{
					get_auth_info("PLAY");
					fields.emplace_back(field_type("Authorization", _auth_info));
				}
				fields.emplace_back(field_type("Session", _stream_info.session));
				fields.emplace_back(field_type("Range", "npt=0.000-"));
				build_head_field("PLAY", fields);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_set_parameter(const conn_ptr& conn, const SendHandler& cb, bool is_talk=false)
			{
				std::vector<field_type> fields;
				if (_need_auth)
				{
					get_auth_info("SET_PARAMETER");
					fields.emplace_back(field_type("Authorization", _auth_info));
				}
				fields.emplace_back(field_type("Session", is_talk? _stream_info_talk.session :_stream_info.session));
				build_head_field("SET_PARAMETER", fields);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			template <typename SendHandler>
			void send_get_parameter(const conn_ptr& conn, const SendHandler& cb, bool is_talk = false)
			{
				std::vector<field_type> fields;
				if (_need_auth)
				{
					get_auth_info("GET_PARAMETER");
					fields.emplace_back(field_type("Authorization", _auth_info));
				}
				fields.emplace_back(field_type("Session", is_talk ? _stream_info_talk.session : _stream_info.session));
				build_head_field("GET_PARAMETER", fields);
				conn->send(boost::asio::buffer(_send_content.c_str(), _send_content.length()), cb);
			}

			struct describe_responses_info
			{
				std::string m;
				std::string control;
				std::vector<std::string> rtpmaps;
				bool sendonly;

				describe_responses_info() : sendonly(false) {}
			};

			void parse_describe_info(bool talk = false)
			{
				{
					std::string old_uri = _conn_param.uri;
					std::string content_base = _parser->get_header_value("content-base");
					if (content_base.empty())
						;
					else if (content_base.find("rtsp://") == std::string::npos)
						_conn_param.uri = "rtsp://" + _conn_param.host + ":" + _conn_param.port + content_base;
					else
						_conn_param.uri = content_base;
					if (_conn_param.uri.find_last_of("/") == _conn_param.uri.size() - 1)
						_conn_param.uri.erase(_conn_param.uri.size() - 1);

					if (old_uri != _conn_param.uri)
						RTSP_CLIENT_DBG("chn%1%-stream%2% uri change to %3% from %4%", _dbg.channel, _dbg.stream_type, _conn_param.uri, old_uri);
				}

				std::vector<std::string> lines;
				std::string one_line;
				for (BOOST_AUTO(it, _response_body.begin()); it != _response_body.end(); it++)
				{
					if (*it != '\r' && *it != '\n')
						one_line.push_back(*it);
					else
					{
						if ((*it == '\r') && (it++ == _response_body.end() || *it != '\n'))
							break;

						if (one_line.empty())
							continue;

						lines.emplace_back(one_line);
						one_line.clear();
					}
				}

				std::vector<describe_responses_info> infos;
				_stream_info.audio.audio_flag = false;
				std::string fmtp;
				std::string fmtp_aac;
				BOOST_FOREACH(const std::string & line, lines)
				{
					if (line[0] == 'm')
					{
						infos.emplace_back(describe_responses_info());
						infos.back().m = line;
						continue;
					}

					if (infos.size() && line.find("a=control") != std::string::npos)
					{
						infos.back().control = line;
						continue;
					}

					if (line.find("a=fmtp") != std::string::npos)
					{
						if (infos.size() && !infos.back().m.empty() && infos.back().m.find("m=video") != std::string::npos)
							fmtp = line;
						else if (infos.size() && !infos.back().m.empty() && infos.back().m.find("m=audio") != std::string::npos)
							fmtp_aac = line;
						continue;
					}

					if (infos.size() && line.find("a=rtpmap") != std::string::npos)
					{
						infos.back().rtpmaps.emplace_back(line);
						continue;
					}

					if (infos.size() && line.find("a=sendonly") != std::string::npos)
					{
						infos.back().sendonly = true;
						continue;
					}				
				}

				// sps+pps+vps
				std::string sprop_psets = "sprop-parameter-sets=";
				std::string sprop_sps = "sprop-sps=";
				size_t pos_psets = fmtp.find(sprop_psets);
				size_t pos_sps = fmtp.find(sprop_sps);

				if (pos_psets != std::string::npos) // 264
				{
					pos_psets += sprop_psets.size();
					size_t pos_spr_end = fmtp.find(";", pos_psets);
					if (pos_spr_end == std::string::npos)
						pos_spr_end = fmtp.size();

					fmtp.assign(fmtp, pos_psets, pos_spr_end - pos_psets);
					// std::cout << fmtp;

					size_t pos_sep = fmtp.find(",");
					if (pos_sep == std::string::npos)
					{
						_stream_info.sps = fmtp;
					}
					else
					{
						_stream_info.sps = std::string(fmtp, 0, pos_sep);
						_stream_info.pps = std::string(fmtp, pos_sep + 1, fmtp.size() - pos_sep - 1);
					}

					// std::cout << "sps:" << _stream_info.sps << " pps:" << _stream_info.pps << std::endl;
					if (!_stream_info.sps.empty())
						base64_decode(_stream_info.sps);
					if (!_stream_info.pps.empty())
						base64_decode(_stream_info.pps);
				}
				else if (pos_sps != std::string::npos) // 265
				{
					pos_sps += sprop_sps.size();
					size_t pos_end = fmtp.find(";", pos_sps);
					if (pos_end == std::string::npos)
						pos_end = fmtp.size();

					_stream_info.sps = std::string(fmtp, pos_sps, pos_end - pos_sps);
					// std::cout << "sps:" << _stream_info.sps << std::endl;

					std::string sprop_vps = "sprop-vps=";
					size_t pos_vps = fmtp.find(sprop_vps);
					if (pos_vps != std::string::npos)
					{
						pos_vps += sprop_vps.size();
						pos_end = fmtp.find(";", pos_vps);
						if (pos_end == std::string::npos)
							pos_end = fmtp.size();

						_stream_info.vps = std::string(fmtp, pos_vps, pos_end - pos_vps);
						// std::cout << "vps:" << _stream_info.vps << std::endl;
					}

					std::string sprop_pps = "sprop-pps=";
					size_t pos_pps = fmtp.find(sprop_pps);
					if (pos_pps != std::string::npos)
					{
						pos_pps += sprop_pps.size();
						pos_end = fmtp.find(";", pos_pps);
						if (pos_end == std::string::npos)
							pos_end = fmtp.size();

						_stream_info.pps = std::string(fmtp, pos_pps, pos_end - pos_pps);
						// std::cout << "pps:" << _stream_info.pps << std::endl;
					}

					if (!_stream_info.sps.empty())
						base64_decode(_stream_info.sps);
					if (!_stream_info.pps.empty())
						base64_decode(_stream_info.pps);
					if (!_stream_info.vps.empty())
						base64_decode(_stream_info.vps);
				}

				enum
				{
					RTSP_G711_A = 0x01,
					RTSP_G711_U = 0x02,
					RTSP_G726_16KBPS = 0x04,  /* 16kbps G.726, see RFC3551.txt  4.5.4 G726-16 */
					RTSP_G726_24KBPS = 0x05,  /* 24kbps G.726, see RFC3551.txt  4.5.4 G726-24 */
					RTSP_G726_32KBPS = 0x06,  /* 32kbps G.726, see RFC3551.txt  4.5.4 G726-32 */
					RTSP_G726_40KBPS = 0x07,  /* 40kbps G.726, see RFC3551.txt  4.5.4 G726-40 */
					RTSP_AT_10116 = 0x19,  /* 8kbps 10116 rfc1890*/
					RTSP_AT_G721 = 0x1a,  /* 8kbps G721  rfc1890 */
					RTSP_AT_GSM = 0x1b,  /* 8kbps Gsm   rfc1890 */
					RTSP_AT_LPC = 0x1c,  /* 8kbps lpc   rfc1890 */
					RTSP_AT_G722 = 0x1e,  /* 8kbps G722  rfc1890 */
					RTSP_AT_G728 = 0x1f,  /* 8kbps G728  rfc1890 */
				};

				BOOST_FOREACH(const describe_responses_info & info, infos)
				{
					if (info.m.find("video") != std::string::npos)
					{
						if (!info.control.empty() && info.control.find_first_of(":") != std::string::npos)
						{
							if (info.control.find("rtsp://") != std::string::npos)
								_stream_info.video.control_uri = std::string(info.control.c_str() + info.control.find_first_of(":") + 1);
							else
								_stream_info.video.control_uri = _conn_param.uri + "/" + std::string(info.control.c_str() + info.control.find_first_of(":") + 1);
						}

						if (info.rtpmaps.size() && !info.rtpmaps[0].empty())
						{
							int pos_s = 0;
							int pos_e = 0;
							int end = 0;
							if (info.rtpmaps[0].find(":") != std::string::npos)
							{
								pos_s = info.rtpmaps[0].find(":");
								pos_e = info.rtpmaps[0].find(" ", pos_s);
								end = info.rtpmaps[0].find("/", pos_e);
							}

							try
							{
								if (pos_s > 0 && pos_e > 0 && pos_e > pos_s)
									_stream_info.video.rtp_pt = stoi(std::string(info.rtpmaps[0].c_str() + pos_s + 1, pos_e - pos_s - 1));
							}
							catch (const std::exception& ec) {
								RTSP_CLIENT_DBG("chn%1%-stream%2% %3% failed, %4%(%5%,%6%,%7%)", _dbg.channel, _dbg.stream_type, 
									ec.what(), info.rtpmaps[0].c_str(), info.rtpmaps[0].size(), pos_s, pos_e);
							}

							if (pos_e > 0 && end > 0 && end > pos_e)
								_stream_info.video.type = std::string(info.rtpmaps[0].c_str() + pos_e + 1, end - pos_e - 1);
						}
						else
						{
							std::vector<std::string> tmp = split(info.m, ' ');
							unsigned int plt = tmp.size() >= 4 ? boost::lexical_cast<int>(tmp[3]) : 0;
							if (plt == 26)
								_stream_info.video.type = "JPEG";
						}
					}
					else if (info.m.find("audio") != std::string::npos)
					{						
						if (info.control.find_first_of(":") != std::string::npos)
						{
							std::string tmp_uri;
							if (info.control.find("rtsp://") != std::string::npos)
								tmp_uri = std::string(info.control.c_str() + info.control.find_first_of(":") + 1);
							else
								tmp_uri = _conn_param.uri + "/" + std::string(info.control.c_str() + info.control.find_first_of(":") + 1);

							if (talk && info.sendonly)
								_stream_info_talk.control_uri = tmp_uri;
							else if (_stream_info.audio.control_uri.empty())
							{
								_stream_info.audio.audio_flag = true;
								_stream_info.audio.control_uri = tmp_uri;
							}
						}
						
						std::vector<std::string> tmp = split(info.m, ' ');
						std::vector<int> plts;
						try
						{
							for (size_t i = 3; i<tmp.size(); i++)
							{
								plts.emplace_back(boost::lexical_cast<int>(tmp[i]));
							}
						}
						catch (boost::bad_lexical_cast)
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% plt parse error:%3%", _dbg.channel, _dbg.stream_type, info.m);
						}

						unsigned int tmp_sample_rate = 8000;
						unsigned int tmp_bit_width = 16;
						unsigned int tmp_coder = 0;
						int counter = plts.size();
						int plt = counter>0 ? plts[0] : 96;
						_stream_info.audio.rtp_pt = plt;
						unsigned int i = 0;
						do
						{
							int pt_n = 0;
							std::string pt_str;
							std::regex regex("a=rtpmap:(\\d+) (\\w+[-\\w+]*)/(\\d+)(/(\\d+))*");
							std::smatch match;
							int chn_n = 1;

							if (info.rtpmaps.size()>i && !info.rtpmaps[i].empty() && std::regex_search(info.rtpmaps[i], match, regex)) {
								try{
									pt_n = std::stoi(match[1]);
								} catch (const std::exception& ec) {
									RTSP_CLIENT_DBG("chn%1%-stream%2% match1 failed: %3%, %4%(%5%)",
										_dbg.channel, _dbg.stream_type, ec.what(), info.rtpmaps[i], match.size());
								}

								pt_str = match[2];

								try {
									tmp_sample_rate = std::stoi(match[3]);
								} catch (const std::exception& ec) {
									RTSP_CLIENT_DBG("chn%1%-stream%2% match3 failed: %3%, %4%(%5%)",
										_dbg.channel, _dbg.stream_type, ec.what(), info.rtpmaps[i], match.size());
								}

								if (match.size() == 6 && match[5].matched)
								{
									try {
										chn_n = std::stoi(match[5]);
									} catch (const std::exception& ec) {
										RTSP_CLIENT_DBG("chn%1%-stream%2% match1 failed: %3%, %4%(%5%)",
											_dbg.channel, _dbg.stream_type, ec.what(), info.rtpmaps[i], match.size());
									}
									if (chn_n)
										tmp_sample_rate /= chn_n;
								}

								RTSP_CLIENT_DBG("chn%1%-stream%2% rtpmap=%3%, parse pt=%4% %5%, sample=%6%, chn_n=%7%", 
									_dbg.channel, _dbg.stream_type, info.rtpmaps[i], pt_n, pt_str, tmp_sample_rate, chn_n);
							}
							else
							{
								RTSP_CLIENT_DBG("chn%1%-stream%2% rtpmap[%4%]=%3%, parse failed", _dbg.channel, _dbg.stream_type, ((info.rtpmaps.size() > i && !info.rtpmaps[i].empty()) ? info.rtpmaps[i] : "null"), i);
								break;
							}

							if (plt < 96)
							{							
								if (plt == 0) {
									tmp_coder = RTSP_G711_U;
								} else if (plt == 1) {
									tmp_coder = RTSP_AT_10116;
								} else if (plt == 2) {
									tmp_coder = RTSP_AT_G721;
								} else if (plt == 3) {
									tmp_coder = RTSP_AT_GSM;
								} else if (plt == 7) {
									tmp_coder = RTSP_AT_LPC;
								} else if (plt == 8) {
									tmp_coder = RTSP_G711_A;
								} else if (plt == 9) {
									tmp_coder = RTSP_AT_G722;
								} else if (plt == 15) {
									tmp_coder = RTSP_AT_G728;
								} else if (plt == 11) {
									tmp_coder = RSAudioEncodePCM;
								} else {
									tmp_coder = 0;
									tmp_sample_rate = 0;
									tmp_bit_width = 0;
									RTSP_CLIENT_DBG("chn%1%-stream%2% audio coder error", _dbg.channel, _dbg.stream_type);
								}
							}
							else
							{
								if (pt_str.empty())
								{
									tmp_coder = 0;
									tmp_sample_rate = 0;
									tmp_bit_width = 0;
									RTSP_CLIENT_DBG("chn%1%-stream%2% audio coder error", _dbg.channel, _dbg.stream_type);
								}

								std::transform(pt_str.begin(), pt_str.end(), pt_str.begin(), ::tolower);
								if (pt_str.find("g726-16") != std::string::npos) {
									tmp_coder = RTSP_G726_16KBPS;
								}
								else if (pt_str.find("pcmu") != std::string::npos) {
									tmp_coder = RTSP_G711_U;
								}
								else if (pt_str.find("pcma") != std::string::npos) {
									tmp_coder = RTSP_G711_A;
								}
								else if (pt_str == "g726-24") {
									tmp_coder = RTSP_G726_24KBPS;
									tmp_bit_width = 24;
								}
								else if (pt_str == "g726-32") {
									tmp_coder = RTSP_G726_32KBPS;
									tmp_bit_width = 32;
								}
								else if (pt_str == "g726-40") {
									tmp_coder = RTSP_G726_40KBPS;
									tmp_bit_width = 40;
								}
								else if (pt_str.find("mpeg4-generic") != std::string::npos){
									tmp_coder = AAC;
									_stream_info.audio.encode_type.aac_fmtp = fmtp_aac;									
								}
								/*
								else if (ptmp == "mpeg4-generic/16000/1")
							{
								_stream_info.audio.audioCoder = AAC;
								_stream_info.audio.audioBitRate = 16000;
								_stream_info.audio.audioBitWidth = 16;
							}
							else if (ptmp == "mpeg4-generic/32000/1")
							{
								_stream_info.audio.audioCoder = AAC;
								_stream_info.audio.audioBitRate = 32000;
								_stream_info.audio.audioBitWidth = 16;
							}
							else if (ptmp == "mpeg4-generic/44100/1")
							{
								_stream_info.audio.audioCoder = AAC;
								_stream_info.audio.audioBitRate = 44100;
								_stream_info.audio.audioBitWidth = 16;
							}
							else if (ptmp == "mpeg4-generic/48000/1")
							{
								_stream_info.audio.audioCoder = AAC;
								_stream_info.audio.audioBitRate = 48000;
								_stream_info.audio.audioBitWidth = 16;
							}
							
							
							else if (ptmp == "G7221/16000")
							{
								// _stream_info.audio.audioCoder = undefined;
								_stream_info.audio.audioBitRate = 16000;
								_stream_info.audio.audioBitWidth = 16;
							}
							else if (ptmp == "G7221/32000")
							{
								// _stream_info.audio.audioCoder = undefined;
								_stream_info.audio.audioBitRate = 32000;
								_stream_info.audio.audioBitWidth = 16;
							}
							else if (ptmp == "MPA/90000")
							{
								//_stream_info.audio.audioCoder = undefined;
								_stream_info.audio.audioBitRate = 90000;
								_stream_info.audio.audioBitWidth = 16;
							}	*/else {
									tmp_coder = 0;
									tmp_sample_rate = 0;
									tmp_bit_width = 0;
									RTSP_CLIENT_DBG("chn%1%-stream%2% unkown audio coder:%3%!!", 
										_dbg.channel, _dbg.stream_type, info.rtpmaps[i]);
								}
							}

							if (talk && info.sendonly)
							{
							//	_stream_info_talk.encode_types.push_back(audio_encode_type(tmp_sample_rate, tmp_bit_width, tmp_coder));
							//	_stream_info_talk.pt = plt;
								_stream_info_talk.rtpmaps.emplace_back(pt_n, pt_str, tmp_sample_rate);
							}
							else
							{
								if (!tmp_coder && !tmp_sample_rate && !tmp_bit_width)
									_stream_info.audio.audio_flag = false;
								else
								{
									_stream_info.audio.encode_type.coder = tmp_coder;
									_stream_info.audio.encode_type.sample_rate = tmp_sample_rate;
									_stream_info.audio.encode_type.bit_width = tmp_bit_width;
								}
								break;
							}

							i++;
						}while(counter-- > 0);
					}
				}
			}

			bool check_describe_info(bool talk)
			{
				if (_stream_info.video.control_uri.empty())
					return false;

				if (_stream_info.video.type.empty() ||
					(_stream_info.video.type != "JPEG" && _stream_info.video.type != "H264" && _stream_info.video.type != "H265"))
					return false;

				if (talk && _stream_info_talk.control_uri.empty())
					return false;

				return true;
			}

			void trim(std::string& s)
			{
				size_t index = 0;
				if (!s.empty())
				{
					while ((index = s.find(' ', index)) != std::string::npos)
					{
						s.erase(index, 1);
					}
				}
			}

			void parse_setup_info(bool talk = false, bool is_video = true)
			{
				std::string value = _parser->get_header_value("session");
				if (value.empty())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% session field parse error!!", _dbg.channel, _dbg.stream_type);
					_stream_info.session.clear();
					_stream_info.timeout = 0;
					return;
				}

				int pos = value.find(";");
				if (talk)
				{
					if (pos <= 0)
						_stream_info_talk.session = value;
					else
						_stream_info_talk.session = std::string(value.c_str(), pos);
					
					_stream_info_talk.ssrc = 0;
					std::string transport = _parser->get_header_value("transport");
					if (!transport.empty())
					{
						trim(transport);
						size_t pos_ssrc = transport.find("ssrc=");
						if (pos_ssrc != std::string::npos)
							sscanf_s(transport.c_str()+ pos_ssrc, "ssrc=%x", &_stream_info_talk.ssrc);					
					}
					return;
				}
				
				if (!talk)
				{
					std::string transport = _parser->get_header_value("transport");
					if (!transport.empty())
					{
						trim(transport);
						size_t pos_interleaved = transport.find("interleaved=");
						if (pos_interleaved != std::string::npos)
						{
							if (is_video)
								sscanf_s(transport.c_str()+ pos_interleaved, "interleaved=%d-%d", &_stream_info.video.channel[0], &_stream_info.video.channel[1]);
							else
								sscanf_s(transport.c_str() + pos_interleaved, "interleaved=%d-%d", &_stream_info.audio.channel[0], &_stream_info.audio.channel[1]);							
						}
						size_t pos_ssrc = transport.find("ssrc=");
						if (pos_ssrc != std::string::npos)
						{
							if (is_video)
								sscanf_s(transport.c_str() + pos_ssrc, "ssrc=%x", &_stream_info.video.ssrc);
							else
								sscanf_s(transport.c_str() + pos_ssrc, "ssrc=%x", &_stream_info.audio.ssrc);
						}
					}
				}
				
				if (pos <= 0)
				{
					_stream_info.session = value;
					_stream_info.timeout = 0;
					return;
				}

				_stream_info.session = std::string(value.c_str(), pos);
				size_t pos_t = value.find("timeout=") + sizeof("timeout=") - 1;
				try
				{
					_stream_info.timeout = boost::lexical_cast<unsigned int>(std::string(value.c_str() + pos_t));
				}
				catch (boost::bad_lexical_cast)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% setup timeout value parse error", _dbg.channel, _dbg.stream_type);
					_stream_info.timeout = 60;
				}
			}

			bool check_setup_info(bool talk = false)
			{
				if (talk ? _stream_info_talk.session.empty() : _stream_info.session.empty())
					return false;
				else
					return true;
			}

			bool isSubset(const std::set<std::string>& dest, const std::vector<std::string>& sub) 
			{
				if (dest.size() < sub.size()) {
					return false;
				}

				for (BOOST_AUTO(it_sub, sub.begin()); it_sub != sub.end(); it_sub++)
				{
					if (dest.find(*it_sub) == dest.end())
						return false;
				}

				return true;
			}

			std::vector<std::string> split(const std::string& strtem, char c)
			{
				std::vector<std::string> strvec;

				std::string::size_type pos1, pos2;
				pos2 = strtem.find(c);
				pos1 = 0;
				while (std::string::npos != pos2)
				{

					strvec.emplace_back(strtem.substr(pos1, pos2 - pos1));

					pos1 = pos2 + 1;
					pos2 = strtem.find(c, pos1);
				}
				strvec.emplace_back(strtem.substr(pos1));
				return strvec;
			}

			std::set<std::string> split_option_public(const std::string& str)
			{
				std::set<std::string> ret;
				std::string sub;
				std::string::size_type pos1, pos2;
				pos2 = str.find(",");
				pos1 = 0;
				while (std::string::npos != pos2)
				{
					sub = str.substr(pos1, pos2 - pos1);
					sub.erase(0, sub.find_first_not_of(" "));
					sub.erase(sub.find_last_not_of(" ") + 1);
					ret.insert(sub);

					pos1 = pos2 + 1;
					pos2 = str.find(",", pos1);
				}

				sub = str.substr(pos1, pos2 - pos1);
				sub.erase(0, sub.find_first_not_of(" "));
				sub.erase(sub.find_last_not_of(" ") + 1);
				ret.insert(sub);

				return ret;
			}

			response_check_result check_option()
			{
				try
				{
					if (boost::lexical_cast<int>(_parser->status_code()) == 401)
					{
						_need_auth = true;
						return NEED_AUTH;
					}
				}
				catch (boost::bad_lexical_cast)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% option status code parse error", _dbg.channel, _dbg.stream_type);
					return ERR;
				}

				if (!helper::status_code_parser(_parser->status_code()))
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% option status code error, status=%3%", 
						_dbg.channel, _dbg.stream_type, _parser->status_code());
					return ERR;
				}

				std::vector<std::string> list;
				list.emplace_back("DESCRIBE");
				list.emplace_back("PLAY");
				list.emplace_back("SETUP");
				// list.emplace_back("GET_PARAMETER");
				std::set<std::string> funcs = split_option_public(_parser->get_header_value("public"));
				if (funcs.size() && isSubset(funcs, list))
				{
					if (funcs.find("SET_PARAMETER") != funcs.end())
						_keepalive_type = SETPARAMETER;
					else if (funcs.find("GET_PARAMETER") != funcs.end())
						_keepalive_type = GETPARAMETER;
					else
						_keepalive_type = SENDRTCP;
						
					return SUCC;
				}
				else
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% option response error, public:%3%", 
						_dbg.channel, _dbg.stream_type, _parser->get_header_value("public"));
					return ERR;
				}
			}

			response_check_result check_describe(bool talk = false)
			{
				if (check_describe_info(talk))
					return SUCC;

				try
				{
					int sc = boost::lexical_cast<int>(_parser->status_code()) ;
					if (sc == 401)
					{
						_need_auth = true;
						return NEED_AUTH;
					}
					else if (sc == 551)
					{
						return NO_TALK;
					}
				}
				catch (boost::bad_lexical_cast)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% describe status code parse error", _dbg.channel, _dbg.stream_type);
					return ERR;
				}


				if (SUCC == check_status_code())
				{
					parse_describe_info(talk);
					if (check_describe_info(talk))
						return SUCC;
					else if (talk)
						return NO_TALK;
				}

				RTSP_CLIENT_DBG("chn%1%-stream%2% describe response error, status=%3%, body:%4%",
					_dbg.channel, _dbg.stream_type, _parser->status_code(), _response_body);
				return ERR;
			}

			response_check_result check_setup(bool is_video)
			{
				if (SUCC == check_status_code())
				{
					parse_setup_info(false, is_video);
					if (check_setup_info())
						return SUCC;
				}

				RTSP_CLIENT_DBG("chn%1%-stream%2% setup response error, status=%3%, session:%4%",
					_dbg.channel, _dbg.stream_type, _parser->status_code(), _parser->get_header_value("session"));
				return ERR;
			}

			response_check_result check_setup_talk()
			{
				try
				{
					int sc = boost::lexical_cast<int>(_parser->status_code()) ;
					if (sc == 401)
					{
						_need_auth = true;
						return NEED_AUTH;
					}
				}
				catch (boost::bad_lexical_cast)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% describe status code parse error", _dbg.channel, _dbg.stream_type);
					return ERR;
				}


				if (SUCC == check_status_code())
				{
					parse_setup_info(true);
					if (check_setup_info(true))
						return SUCC;
				}

				RTSP_CLIENT_DBG("chn%1%-stream%2% setup talkback response error, status=%3%, body:%4%",
					_dbg.channel, _dbg.stream_type, _parser->status_code(), _response_body);
				return ERR;
			}

			response_check_result check_status_code()
			{
				if (!helper::status_code_parser(_parser->status_code()))
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% response status error, status=%3%",
						_dbg.channel, _dbg.stream_type, _parser->status_code());
					return ERR;
				}
				else
					return SUCC;
			}

		public:
			message_handler(const client::connect_param& param, const dbg_info& dbg)
				: _cseq(0), _conn_param(param), _need_auth(false), _dbg(dbg)
			{
				_conn_param.uri = "rtsp://" + _conn_param.host + ":" + _conn_param.port + _conn_param.uri;

				if (param.trans_mode == client::OVER_HTTP || param.trans_mode == client::OVER_HTTPS)
					_cseq = 1;
			}

#ifdef DBG
			~message_handler()
			{
				RTSP_CLIENT_DBG("chn%1%-stream%2% ~message_handler", _dbg.channel, _dbg.stream_type);
			}
#endif

			template <typename SendHandler>
			void send_request(method_type type, const conn_ptr& conn, const SendHandler& cb, bool auth = false)
			{
				switch (type)
				{
				case OPTIONS:
				{
					if (auth)
						send_option_auth(conn, cb);
					else
						send_option(conn, cb);
					break;
				}
				case DESCRIBE:
				{
					if (auth)
						send_describe_auth(conn, cb);
					else
						send_describe(conn, cb);
					break;
				}				
				case DESCRIBE_TALK:
				{
					if (auth)
						send_describe_auth(conn, cb, true);
					else
						send_describe(conn, cb, true);
					break;
				}
				case SETUP_VIDEO:
				{
					send_setup_video(conn, cb);
					break;
				}
				case SETUP_AUDIO:
				{
					send_setup_audio(conn, cb);
					break;
				}
				case SETUP_TALK:
				{
					send_setup_talk(conn, cb);
					break;
				}
				case PLAY:
				{
					send_play(conn, cb);
					break;
				}
				case PLAY_TALK:
				{
					send_play_talk(conn, cb);
					break;
				}
				case GET_PARAMETER:
				{
					send_get_parameter(conn, cb);
					break;
				}
				case SET_PARAMETER:
				{
					send_set_parameter(conn, cb);
					break;
				}
				case GET_PARAMETER_TALK:
				{
					send_get_parameter(conn, cb, true);
					break;
				}
				case SET_PARAMETER_TALK:
				{
					send_set_parameter(conn, cb, true);
					break;
				}
				default:
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% unknown send order", _dbg.channel, _dbg.stream_type);
					_send_content.clear();
					conn->stop();
					break;
				}
				}
			}

			int parse(const hl::buffer_view& msg)
			{
				boost::tribool result;
				const char* pbody;
				_parser = boost::make_shared<helper::header_parser>();
				boost::tie(result, pbody) = _parser->parse((char*)msg.data(), msg.size());
				if (!result || boost::indeterminate(result))
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% response parse error", _dbg.channel, _dbg.stream_type);
					return -1;
				}

				int len = msg.size() - (pbody - (const char*)msg.data());
				if (len)
					_response_body = std::string(pbody, len);

				return msg.size();
			}

			bool is_cur_cseq()
			{
				std::string cseq_str = _parser->get_header_value("cseq");
				std::string tmp;
				BOOST_FOREACH(char& c, cseq_str)
				{
					if (helper::header_parser::is_num(c))
						tmp += c;
					else
						break;
				}
				if (!tmp.empty() && boost::lexical_cast<unsigned int>(tmp) == _cseq)
					return true;

				RTSP_CLIENT_DBG("chn%1%-stream%2% cseq error, _cseq:%3%, rec_cseq:%4%", 
					_dbg.channel, _dbg.stream_type, _cseq, tmp);
				return false;
			}

			bool has_audio()
			{
				return _stream_info.audio.audio_flag;
			}

			stream_info get_stream_info()
			{
				return _stream_info;
			}

			talk_stream_info get_talk_stream_info()
			{
				return _stream_info_talk;
			}

			keepalive_type get_keepalive_type()
			{
				return _keepalive_type;
			}

			std::string video_type()
			{
				return _stream_info.video.type;
			}

			response_check_result check(method_type type)
			{
				switch (type)
				{
				case OPTIONS:
				{
					return check_option();
				}
				case DESCRIBE_TALK:
				{
					return check_describe(true);
				}
				case DESCRIBE:
				{
					return check_describe();
				}
				case SETUP_VIDEO:
				{
					return check_setup(true);
				}
				case SETUP_AUDIO:
				{
					return check_setup(false);
				}
				case SETUP_TALK:
				{
					return check_setup_talk();
				}
				case PLAY_TALK:
				case PLAY:
				{
					return check_status_code();
				}
				default:
				{
					return ERR;
				}
				}
			}
		}; // message_handler


		class steam_handler_nalu
		{
			enum rtp_payload_type
			{
				SINGLE_NALU = 0,
				MULTI_NALU,
				INCOMPLETE_NALU,
				PASS_NALU,
				ERROR_DATA
			};

			hl::buffer_view _buff;
			unsigned int _begin;
			unsigned int _end;
			video_stream_type _type;
			nalu_parse_result _result;
			std::map<std::string, pos_view> _aggregation_list;
			dbg_info _dbg;

			rtp_payload_type parse_nalu_head_h264(unsigned char& nalu_type)
			{
				HL_CALL_STACK_FRAME("parse_nalu_head_h264 start");
				
				if (_begin + sizeof(nalu_header_h264) > _buff.size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%!!!", 
						_dbg.channel, _dbg.stream_type, _begin, _buff.size());
					return ERROR_DATA;
				}

				nalu_header_h264* pnalu = (nalu_header_h264*)((char*)_buff.data() + _begin);

				if (pnalu->f)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% nalu head err, nalu.f=%3%, discard nalu !!!", 
						_dbg.channel, _dbg.stream_type, (int)pnalu->f);
					_begin += sizeof(nalu_header_h264);
					return PASS_NALU;
				}

				nalu_type = pnalu->type;
				rtp_payload_type payload_type = ERROR_DATA;
				if (nalu_type >= 1 && nalu_type <= 23)
					payload_type = SINGLE_NALU;
				else if (nalu_type >= 24 && nalu_type <= 27)
					payload_type = MULTI_NALU;
				else if (nalu_type == 28 || nalu_type == 29)
					payload_type = INCOMPLETE_NALU;
				else
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% nalu head err, nalu_type=%3%!!!", 
						_dbg.channel, _dbg.stream_type, (int)nalu_type);
					payload_type = ERROR_DATA;
				}

				_result.nal_h_264 = *pnalu;
				_begin += sizeof(nalu_header_h264);
				
				HL_CALL_STACK_FRAME("parse_nalu_head_h264 end");
				return payload_type;
			}

			rtp_payload_type parse_nalu_head_h265(unsigned char& nalu_type)
			{
				HL_CALL_STACK_FRAME("parse_nalu_head_h265 start");
				
				if (_begin + sizeof(nalu_header_h265) > _buff.size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%!!!", 
						_dbg.channel, _dbg.stream_type, _begin, _buff.size());
					return ERROR_DATA;
				}

				unsigned short tmp = ntohs(*(unsigned short*)((char*)_buff.data() + _begin));
				nalu_header_h265* pnalu = (nalu_header_h265*)&tmp;

				if (pnalu->f)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% nalu head err, nalu.f=%3%, discard nalu !!!", 
						_dbg.channel, _dbg.stream_type, (int)pnalu->f);
					_begin += sizeof(nalu_header_h265);
					return PASS_NALU;
				}

				nalu_type = pnalu->type;
				rtp_payload_type payload_type;

				if (nalu_type >= 48 && nalu_type <= 63)
					payload_type = INCOMPLETE_NALU;
				else
					payload_type = SINGLE_NALU;

				_result.nal_h_265 = *pnalu;
				_begin += sizeof(nalu_header_h265);
				
				HL_CALL_STACK_FRAME("parse_nalu_head_h265 end");
				return payload_type;
			}

			bool parse_stap_a_h264()
			{
				HL_CALL_STACK_FRAME("parse_fu_head_h264 start");

				if (_begin + sizeof(unsigned short) > _buff.size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%!!!",
						_dbg.channel, _dbg.stream_type, _begin, _buff.size());
					return false;
				}

				_aggregation_list.clear();
				unsigned short psize = 0;
				unsigned int tmp_begin = _begin;
				for (;;)
				{
					_begin = tmp_begin + psize + (psize? sizeof(unsigned short):0);
					tmp_begin = _begin;

					if (_begin == _end)
						break;

					psize = ntohs(*((unsigned short*)((char*)_buff.data() + _begin)));
					// printf("*psize=%d, %d\n", psize, _end-_begin);
					if ((_begin + psize) > _end)
						break;

					unsigned char nalu_type;
					_begin += sizeof(unsigned short);
					rtp_payload_type payload_type = parse_nalu_head_h264(nalu_type);
					if (payload_type == PASS_NALU)
					{
						continue;
					}
					else if (payload_type != SINGLE_NALU)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, err type(%3%-%4%) in aggregation packet",
							_dbg.channel, _dbg.stream_type, (int)payload_type, (int)nalu_type);
						break;
					}

					// see also backup_sps_pps()
					unsigned int len = psize - sizeof(nalu_header_h264);
					if (NAL_SPS == nalu_type)
					{						
						if (!parse_sps_h264_((char*)_buff.data() + _begin, len, _result.width, _result.height))
							continue;

						_aggregation_list.emplace("sps", pos_view(_begin - sizeof(nalu_header_h264), len));
					}
					else if (NAL_PPS == nalu_type)
					{
						_aggregation_list.emplace("pps", pos_view(_begin - sizeof(nalu_header_h264), len));
					}
					else
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% unkown type(%3%-%4%) in aggregation packet",
							_dbg.channel, _dbg.stream_type, (int)payload_type, (int)nalu_type);
						return false;
					}
				}


				HL_CALL_STACK_FRAME("parse_fu_head_h264 end");
				return true;
			}

			bool parse_fu_head_h264()
			{
				HL_CALL_STACK_FRAME("parse_fu_head_h264 start");
				
				if (_begin + sizeof(fu_header_h264) > _buff.size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%!!!", 
						_dbg.channel, _dbg.stream_type, _begin, _buff.size());
					return false;
				}

				fu_header_h264* phead = (fu_header_h264*)((char*)_buff.data() + _begin);

				if (phead->r)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% FU-A head parse error: r is not 0", _dbg.channel, _dbg.stream_type);
					return false;
				}

				if (NAL_SLICE_IDR == phead->type)
					_result.frame_type = 'I';
				else
					_result.frame_type = 'P';

				if (phead->s)
					_result.slice_start = 1;

				if (phead->e)
				{
					_result.slice_end = 1;
					_result.frame_end = 1;
				}

				_result.nal_h_264.type = phead->type;
				_begin += sizeof(fu_header_h264);

				HL_CALL_STACK_FRAME("parse_fu_head_h264 end");
				return true;
			}

			bool parse_fu_head_h265()
			{
				HL_CALL_STACK_FRAME("parse_fu_head_h265 start");
				
				if (_begin + sizeof(fu_header_h265) > _buff.size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%!!!", 
						_dbg.channel, _dbg.stream_type, _begin, _buff.size());
					return false;
				}

				fu_header_h265* phead =(fu_header_h265*)((char*)_buff.data() + _begin);

				if (HEVC_NAL_IDR_W_RADL == phead->type)
					_result.frame_type = 'I';
				else
					_result.frame_type = 'P';

				if (phead->s)
					_result.slice_start = 1;

				if (phead->e)
				{
					_result.slice_end = 1;
					_result.frame_end = 1;
				}

				_result.nal_h_265.type = phead->type;
				_begin += sizeof(fu_header_h265);

				HL_CALL_STACK_FRAME("parse_fu_head_h265 end");
				return true;
			}

			bool parse_sps_h264_(char* data, size_t len, unsigned short& width, unsigned short& height)
			{
				if (!sps_h264().parse_w_h_from_sps((unsigned char*)data, len, width, height))
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% sps parse error", _dbg.channel, _dbg.stream_type);
					return false;
				}
				return true;
			}

			bool parse_sps_h264()
			{
				HL_CALL_STACK_FRAME("parse_sps_h264 start");

				if (_begin >= _end || _end > _buff.size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, end=%4%, buffsize=%5%!!!",
						_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size());
					return false;
				}

				if (!parse_sps_h264_((char*)_buff.data() + _begin, _end - _begin, _result.width, _result.height))
					return false;

				HL_CALL_STACK_FRAME("parse_sps_h264 end");
				return true;
			}

			bool parse_sps_h265_(char* data, size_t len, unsigned short& width, unsigned short& height)
			{
				sps_h265::vc_params_t params;
				if (!sps_h265().rsParseSequenceParameterSet(data, len, params))
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% sps parse error", _dbg.channel, _dbg.stream_type);
					return false;
				}

				width = params.width;
				height = params.height;

				return true;
			}

			bool parse_sps_h265()
			{
				HL_CALL_STACK_FRAME("parse_sps_h265 start");

				if (_begin >= _end || _end > _buff.size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, end=%4%, buffsize=%5%!!!",
						_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size());
					return false;
				}

				if (!parse_sps_h265_((char*)_buff.data() + _begin, _end - _begin, _result.width, _result.height))
					return false;

				HL_CALL_STACK_FRAME("parse_sps_h265 end");
				return true;
			}

		public:
			steam_handler_nalu(const dbg_info& dbg) : _begin(0), _end(0), _type(H264), _dbg(dbg)
			{
			}

			boost::tribool start(video_stream_type type, const hl::buffer_view& buff, unsigned int& begin, unsigned int& end, nalu_parse_result& result)
			{
				HL_CALL_STACK_FRAME("nalu parse start");
				
				_type = type;
				_buff = buff;
				_begin = begin;
				_end = end;
				unsigned char nalu_type;
				rtp_payload_type pl_type;

				if (H264 == _type)
				{
					pl_type = parse_nalu_head_h264(nalu_type);
					switch (pl_type)
					{
					case SINGLE_NALU:
					{
						_result.is_complete = true;
						if (NAL_SPS == nalu_type)
						{
							if (!parse_sps_h264())
								return false;
							_result.sps = 1;
						}
						else if (NAL_PPS == nalu_type)
						{
							_result.pps = 1;
						}
						else if (NAL_SLICE_IDR == nalu_type)
						{
							_result.frame_type = 'I';
							_result.frame_end = 1;
						}
						else if (NAL_SLICE == nalu_type)
						{
							_result.frame_type = 'P';
							_result.frame_end = 1;
						}
						else if (nalu_type < NAL_SLICE || nalu_type > FRAGMENTATION_UNIT_A)
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% unkown sigle nalu type=%3%!!!",
								_dbg.channel, _dbg.stream_type, (int)nalu_type);
							return false;
						}

						break;
					}
					case INCOMPLETE_NALU:
					{
						if (FRAGMENTATION_UNIT_A == nalu_type)
						{
							_result.is_complete = false;
							if (!parse_fu_head_h264())
								return false;
						}
						else
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% unkown incomplete nalu type=%3%!!!", 
								_dbg.channel, _dbg.stream_type, (int)nalu_type);
							return false;
						}
						break;
					}
					case PASS_NALU:
					{
						begin = _begin;
						end = _end;
						return boost::indeterminate;
					}
					case MULTI_NALU:
					{
						_result.aggregation = true;
						parse_stap_a_h264();
						break;
					}
					default:
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% unkown nalu pack=%3%!!!", 
								_dbg.channel, _dbg.stream_type, (int)pl_type);
						return false;
					}
					}
				}
				else
				{
					pl_type = parse_nalu_head_h265(nalu_type);
					switch (pl_type)
					{
					case SINGLE_NALU:
					{
						_result.is_complete = true;

						if (HEVC_NAL_SPS == nalu_type)
						{
							if (!parse_sps_h265())
								return false;

							_result.sps = 1;
						}
						else if (HEVC_NAL_VPS == nalu_type)
						{
							_result.vps = 1;
						}
						else if (HEVC_NAL_PPS == nalu_type)
						{
							_result.pps = 1;
						}
						else if (HEVC_NAL_IDR_N_LP == nalu_type || HEVC_NAL_IDR_W_RADL == nalu_type)
						{
							_result.frame_type = 'I';
							_result.frame_end = 1;
						}
						else if (HEVC_NAL_TRAIL_N == nalu_type || HEVC_NAL_TRAIL_R == nalu_type)
						{
							_result.frame_type = 'P';
							_result.frame_end = 1;
						}
						else if (nalu_type < HEVC_NAL_TRAIL_N || nalu_type >= NAL_UNIT_INVALID)
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% unkown sigle nalu type=%3%!!!", 
								_dbg.channel, _dbg.stream_type, (int)nalu_type);
							return false;
						}

						break;
					}
					case INCOMPLETE_NALU:
					{
						if (NAL_UNIT_UNSPECIFIED_49 == nalu_type)
						{
							_result.is_complete = false;
							if (!parse_fu_head_h265())
								return false;
						}
						else
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% unkown incomplete nalu type=%3%!!!", 
								_dbg.channel, _dbg.stream_type, (int)nalu_type);
							return false;
						}
						break;
					}
					case PASS_NALU:
					{
						begin = _begin;
						end = _end;
						return boost::indeterminate;
					}
					default:
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% unkown nalu pack=%3%!!!", 
								_dbg.channel, _dbg.stream_type, (int)pl_type);
						return false;
					}
					}
				}

				result = _result;
				begin = _begin;
				end = _end;
				
				HL_CALL_STACK_FRAME("nalu parse end");
				return true;
			}

			bool parse_wh_from_sps(std::vector<char>& sps, bool is_h264, unsigned short& width, unsigned short& height)
			{
				if (is_h264)
					return parse_sps_h264_((char*)sps.data() + sizeof(nalu_header_h264), sps.size(), width, height);
				else
					return parse_sps_h265_((char*)sps.data() + sizeof(nalu_header_h265), sps.size(), width, height);
			}

			void get_aggregation_list(std::map<std::string, pos_view>& m)
			{
				m = _aggregation_list;
			}
		}; // steam_handler_nalu


		class stream_handler_jpeg
		{
			hl::buffer_view _buff;
			unsigned int _begin;
			jpeg_parse_result _result;
			dbg_info _dbg;

			bool parse()
			{
				HL_CALL_STACK_FRAME("parse jpeg start");
				if (_begin + sizeof(jpeg_main_header) > _buff.size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%!!!", 
						_dbg.channel, _dbg.stream_type, _begin, _buff.size());
					return false;
				}

				int* ptmp = (int*)((char*)_buff.data() + _begin);
				int tmp = ntohl(*ptmp);
				jpeg_main_header main_head;
				memcpy_s(&main_head, sizeof(main_head), (char*)_buff.data() + _begin, sizeof(jpeg_main_header));
				memcpy_s(&main_head.bc, sizeof(tmp), &tmp, sizeof(tmp));
				_begin += sizeof(jpeg_main_header);

				bool has_restart_head;
				if (main_head.type >= 0 && main_head.type <= 63)
				{
					has_restart_head = false;
				}
				else if (main_head.type >= 64 && main_head.type <= 127)
				{
					has_restart_head = true;
				}
				else
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% Unimplemented RTP / JPEG type %3%", 
						_dbg.channel, _dbg.stream_type, (int)main_head.type);
					return false;
				}
				_result.width = main_head.width << 3;
				_result.height = main_head.height << 3;

				jpeg_restart_marker_header* phead_rm = NULL;
				if (has_restart_head)
				{
					if (_begin + sizeof(jpeg_restart_marker_header) > _buff.size())
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%!!!", 
							_dbg.channel, _dbg.stream_type, _begin, _buff.size());
						return false;
					}

					phead_rm = (jpeg_restart_marker_header*)((char*)_buff.data() + _begin);
					_begin += sizeof(jpeg_restart_marker_header);
				}

				if (main_head.bc.fragment_offset == 0)
				{
					int qtable_num = 0;
					unsigned char qtables[128] = {0}; // two table:64*2
					if (main_head.q > 127)
					{
						
						if (_begin + sizeof(jpeg_q_table_header) > _buff.size())
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%!!!", 
								_dbg.channel, _dbg.stream_type, _begin, _buff.size());
							return false;
						}
	
						jpeg_q_table_header* phead_qt = (jpeg_q_table_header*)((char*)_buff.data() + _begin);
						_begin += sizeof(jpeg_q_table_header);

						if (_begin + phead_qt->length_h() > _buff.size())
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, buffsize=%4%, len=%5%!!!", 
								_dbg.channel, _dbg.stream_type, _begin, _buff.size(), phead_qt->length_h());
							return false;
						}
						if (phead_qt->length_h() > sizeof(qtables))
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% length of q table overflow:%3% ", _dbg.channel, _dbg.stream_type, phead_qt->length_h());
							return false;
						}
						
						memcpy_s(qtables, sizeof(qtables), (void*)((char*)_buff.data() + _begin), phead_qt->length_h());
						_begin += phead_qt->length_h();
						qtable_num = phead_qt->length_h() / 64;
					}
					else
					{
						if (main_head.q >= 1 && main_head.q <= 99)
						{
							jpeg().create_default_qtables(qtables, main_head.q);
							qtable_num = 2;
						}
						else
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% Reserved q value: %3%", _dbg.channel, _dbg.stream_type, main_head.q);
							return false;
						}
					}

					_result.phead = boost::shared_array<unsigned char>(new unsigned char[1024]);
					_result.head_len = jpeg().jpeg_create_header(_result.phead.get(), main_head.type, main_head.width, main_head.height, qtables, qtable_num,  phead_rm ? phead_rm->restart_interval_h() : 0);
				}
				else
				{
					_result.head_len = 0;
				}

				HL_CALL_STACK_FRAME("parse jpeg end");
				return true;
			}

		public:
			stream_handler_jpeg(const dbg_info& dbg) : _dbg(dbg) {}

			bool start(const hl::buffer_view& buff, unsigned int& begin, jpeg_parse_result& result )
			{
				_buff = buff;
				_begin = begin;

				if (parse())
				{
					result = _result;
					begin = _begin;
					return true;
				}
				else
					return false;
			}
		}; // stream_handler_jpeg


		class stream_handler :public boost::asio::coroutine, public boost::enable_shared_from_this<stream_handler>
		{
			struct uncomplete_frame
			{
				unsigned char is_complete_nalu : 1;
				unsigned char slice_start : 1;
				unsigned char reserve : 6;
				unsigned int begin;
				unsigned int len;
				nalu_header_h264 nal_h_264;
				nalu_header_h265 nal_h_265;

				uncomplete_frame()
				{
#ifdef _WIN32
					std::fill((char*)this, (char*)this + sizeof(uncomplete_frame), 0);
#else
					memset_s(this, sizeof(uncomplete_frame), 0, sizeof(uncomplete_frame));
#endif
			}
		};

			struct rs_head_info
			{
				unsigned short width;
				unsigned short height;
				unsigned int timestamp;

				unsigned int frame_num_video;
				unsigned int frame_num_audio;
				unsigned int frame_size;
				unsigned char frame_type;
				audio_encode_type audio;

				rs_head_info() : width(0), height(0), timestamp(0), frame_num_video(0),
					frame_num_audio(0), frame_size(0), frame_type(0)
				{}
			};

			struct rtcp_rr_pack
			{
				rtp_tcp_head head_tcp;
				rtcp_rr head_rtcp_rr;
				sdes    head_sdes;

				rtcp_rr_pack(unsigned char channel)
				{
					head_tcp.magic = '$';
					head_tcp.channel = channel;

					head_rtcp_rr.head.v = 2;
					head_rtcp_rr.head.p = 0;
					head_rtcp_rr.head.rc = 1;
					head_rtcp_rr.head.pt = 201;
					head_rtcp_rr.head.len = htons(sizeof(rtcp_rr) / 4 - 1);
					head_rtcp_rr.sender_ssrc = hl::uuid_generator::gen_n();// htonl(time(NULL));
					head_rtcp_rr.report_block.fraction_lost = 0;//Ŀǰȱ��sr�����������㣬��д��
					head_rtcp_rr.report_block.lost_num = 0x00ffffff;
					head_rtcp_rr.report_block.lsr = htonl(0);
					head_rtcp_rr.report_block.dlsr = htonl(0);

					head_sdes.head.v = 2;
					head_sdes.head.p = 0;
					head_sdes.head.rc = 1; // sdes.sc
					head_sdes.head.pt = 202;
					head_sdes.chunk_ssrc = head_rtcp_rr.sender_ssrc;
				}
			};

			hl::buffer_view _buff;
			std::vector<uncomplete_frame> _nalus;
			unsigned int _begin;
			unsigned int _end;
			unsigned int _parse_pos;
			unsigned int _use_pos;

			video_stream_type _video_type;
			rs_head_info _rs_head_info;
			RSFrameHead _rs_head;
			char _start_sequence[4] = { 0,0,0,1 };
			char _start_sequence_3[3] = { 0,0,1 };
			char _start_sequence_1[1] = { 0 };
			unsigned short _audio_head[2];
			std::string _adts;

			bool _jpeg_end;
			boost::shared_array<unsigned char> _jpeg_phead;
			unsigned int _jpeg_head_len;
			bool _audio_flag;
			bool _new_frame;
			bool _interrupt_flag{false};
			
			std::vector<char> _vps;
			std::vector<char> _sps;
			std::vector<char> _pps;
			dbg_info _dbg;
			
			unsigned int _v_pt{ 0 };
			unsigned int _a_pt{ 0 };
			customization_ _custom;
			int _channel_v[2]{ 0, 1 };
			int _channel_a[2]{ 2, 3 };
			
			unsigned int _v_ssrc{ 0 };
			unsigned int _a_ssrc{ 0 };
			
			rtcp_rr_pack _video_rtcp_pack;
			rtcp_rr_pack _audio_rtcp_pack;
			
			struct last_seq_info
			{
				unsigned int seq;
				unsigned int begin;
				unsigned int end;
				unsigned int parse;
				unsigned int size;
			}_last;

			struct pack_info
			{
				unsigned int begin{0};
				unsigned int end{0};
				unsigned int parse_pos{0};
				unsigned char channel{0};
				bool valid{ 0 };
			}_next_pack;

			struct preview_info
			{
				pack_info next_pack;
				bool this_mark;
				char this_type;
				bool ts_chg;
				bool type_chg;
			}_preview;
			
			unsigned int _filter_count{ 0 };
			
			std::string get_usrname()
			{
#ifndef _WIN32
				uid_t userid;
				struct passwd* pwd;
				userid = getuid();
				pwd = getpwuid(userid);
				return std::string(pwd->pw_name);
#else // _WIN32
				char buf[256];
				DWORD dwSize = 256;
				GetUserNameA(buf, &dwSize);
				return std::string(buf);
#endif
			}

			int get_one_packet(unsigned char& channel)
			{
				int ret = 0;
				pack_info cur_pack;
				if (!_next_pack.valid) //first pack
				{
					//for (;;)
					//{
					//	if ((ret = parse_pack(cur_pack)))
					//		return ret; //0 is succ
					//	_parse_pos = cur_pack.parse_pos;

					//	rtp_header* prtp_head = (rtp_header*)((char*)_buff.data() + cur_pack.begin);
					//	if (check_filter(prtp_head))
					//		continue;

					//	break;
					//}

					get_next_pack(cur_pack);
					_next_pack = cur_pack; // if get_next_pack failed this time,then get next from cur_pack next time
				}
				else
				{
					cur_pack = _next_pack;
				}

				_parse_pos = cur_pack.parse_pos;
				pack_info valid_next_pack; // means not filter pack
				// preview the next valid video pack to make frame mark
				if (cur_pack.channel == _channel_v[0])
				{	
					pack_info old_next_pack = _next_pack;
					for (;;)
					{
						// if ((ret = get_next_vaild_pack()))
						if ((ret = get_next_pack(_next_pack)))
						{
							_next_pack = old_next_pack;
							return ret; //0 is succ
						}

						if (cur_pack.channel != _next_pack.channel)
						{
							if (!valid_next_pack.valid)
								valid_next_pack = _next_pack;
							continue;
						}

						if (!valid_next_pack.valid)
							valid_next_pack = _next_pack;

						rtp_header* prtp_head = (rtp_header*)((char*)_buff.data() + cur_pack.begin);
						rtp_header* prtp_head_next = (rtp_header*)((char*)_buff.data() + _next_pack.begin);
						_preview.next_pack = _next_pack;
						_preview.ts_chg = (prtp_head->ts_h() != prtp_head_next->ts_h());
						_preview.this_mark = prtp_head->m;

						break;
					}
				}

				// get next pack
				if (valid_next_pack.valid)
					_next_pack = valid_next_pack;				
				else
				{
					// if ((ret = get_next_vaild_pack()))
					if ((ret = get_next_pack(_next_pack)))
						return ret; //0 is succ
				}

				_begin = cur_pack.begin;
				_end = cur_pack.end;
				_parse_pos = cur_pack.parse_pos;
				channel = cur_pack.channel;

				_last.begin = _begin;
				_last.end = _end;
				_last.parse = _parse_pos;
				_last.size = _buff.size();		

				HL_CALL_STACK_FRAME("get_one_packet end");
				return 0;
			}

			int get_next_pack(pack_info& pack)
			{
				int ret = 0;
				for (;;)
				{
					if ((ret = parse_pack(pack)))
						return ret; //0 is succ
					_parse_pos = pack.parse_pos;

					rtp_header* prtp_head_next = (rtp_header*)((char*)_buff.data() + pack.begin);
					if (!(!_v_ssrc || (prtp_head_next->ssrc_h() == _v_ssrc) || (_audio_flag && (!_a_ssrc || (prtp_head_next->ssrc_h() == _a_ssrc)))))
						continue;

					if (check_filter(prtp_head_next))
						continue;

					break;
				}
				return ret;
			}

			int get_next_vaild_pack()
			{
				int ret = 0;
				for (;;)
				{
					if ((ret = parse_pack(_next_pack)))
						return ret; //0 is succ
					_parse_pos = _next_pack.parse_pos;

					rtp_header* prtp_head_next = (rtp_header*)((char*)_buff.data() + _next_pack.begin);
					if (check_filter(prtp_head_next))
						continue;

					break;
				}	
				return ret;
			}

			bool check_filter(rtp_header* prtp_head)
			{
				if (_custom.has(client::customization::filter_pt) && ((unsigned int)prtp_head->pt != _v_pt && (unsigned int)prtp_head->pt != _a_pt))
				{
					if (_filter_count++ % 20 == 0)
						RTSP_CLIENT_DBG("chn%1%-stream%2% unkown pt:%3%, v:%4%, a:%5%, seq:%6%, c:%7%",
							_dbg.channel, _dbg.stream_type, (unsigned int)prtp_head->pt, _v_pt, _a_pt, prtp_head->seq_h(), _filter_count);
					return true;
				}

				return false;
			}
			
			int parse_pack(pack_info& pack)
			{
				HL_CALL_STACK_FRAME("parse_pack start");

				rtp_tcp_head* prtp_tcp_head = NULL;
				for (;;)
				{
					if (_parse_pos + sizeof(rtp_tcp_head) >= _buff.size())
					{
						//RTSP_CLIENT_DBG("there is no data in buffer");
						return _buff.size();
					}

					const char* pbuff = (char*)_buff.data() + _parse_pos;
					prtp_tcp_head = (rtp_tcp_head*)pbuff;
					if (prtp_tcp_head->magic != 0x24) // heartbeat
					{
						if (strncmp("RTSP", pbuff, 4) != 0)
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% magic error, p=%3%,b=%4%, e=%5%, l=%6%, ls=%7%, lb=%8%, le=%9%, lp=%10%, ll=%11% ",
								_dbg.channel, _dbg.stream_type, _parse_pos, _begin, _end, _buff.size(), _last.seq, _last.begin, _last.end, _last.parse, _last.size);
							return -1;
						}

						boost::string_view sv((char*)_buff.data() + _parse_pos, _buff.size() - _parse_pos);

						BOOST_AUTO(ir, boost::find_first(sv, "\r\n\r\n"));
						if (ir.empty())
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% uncomplete rtsp msg, len=%3%, ls=%4%, lb=%5%, le=%6%, lp=%7%, ll=%8%",
								_dbg.channel, _dbg.stream_type, _buff.size() - _parse_pos, _last.seq, _last.begin, _last.end, _last.parse, _last.size);
							return _buff.size();
						}
						int len = (ir.end() - pbuff);
						boost::string_view sv_len((char*)_buff.data() + _parse_pos, len);
						BOOST_AUTO(ir_len, boost::find_first(sv_len, "Content-Length:"));
						if (!ir_len.empty())
						{
							unsigned int body_len = 0;
							sscanf_s(ir_len.end(), "%*[^0-9]%i", &body_len);
							len += body_len;
						}

					#ifdef DBG
						rtp_header* prtp_head_next = (rtp_header*)((char*)_buff.data() + _next_pack.begin);
						RTSP_CLIENT_DBG("seq:%1%,%2%", _last.seq, prtp_head_next->seq_h());
					#endif
						_parse_pos += len;
						pack.parse_pos = _parse_pos;
						// pack.channel = 'R';
						continue;
					}

					break;
				}

				if (_parse_pos + sizeof(rtp_tcp_head) + prtp_tcp_head->length_h() >= _buff.size())
					return _buff.size();

				pack.begin = _parse_pos + sizeof(rtp_tcp_head);
				pack.end = pack.begin + prtp_tcp_head->length_h();
				pack.parse_pos = pack.end;
				pack.channel = prtp_tcp_head->channel;
				pack.valid = true;

				HL_CALL_STACK_FRAME("parse_pack start");
				return 0;
			}

			bool preview_next_pack()
			{
				HL_CALL_STACK_FRAME("preview_next_pack start");

				if (H264 == _video_type)
				{
					nalu_header_h264* pnalu = (nalu_header_h264*)((char*)_buff.data() + _preview.next_pack.begin + sizeof(rtp_header));
					if (_preview.this_type == 'I' && NAL_SLICE == pnalu->type)
						_preview.type_chg = true;

					return true;
				}
				else if (H265 == _video_type)
				{
					unsigned short tmp = ntohs(*(unsigned short*)((char*)_buff.data() + _preview.next_pack.begin + sizeof(rtp_header)));
					nalu_header_h265* pnalu = (nalu_header_h265*)&tmp;

					if (_preview.this_type == 'I' && (HEVC_NAL_TRAIL_N == pnalu->type || HEVC_NAL_TRAIL_R == pnalu->type))
						_preview.type_chg = true;

					return true;
				}

				return false;

				HL_CALL_STACK_FRAME("preview_next_pack end");
			}

			bool parse_rtp_packet(unsigned int& timestamp, unsigned int& ssrc)
			{
				HL_CALL_STACK_FRAME("parse_rtp_packet start");
				if (_begin + sizeof(rtp_header) >= _end)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, end=%4%, buffsize=%5%!!! ls=%6%, lb=%7%, le=%8%, lp=%9%, ll=%10%", 
						_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size(), _last.seq, _last.begin, _last.end, _last.parse, _last.size );
					return false;
				}

				char* pbuff = (char*)_buff.data();
				rtp_header* prtp_head = (rtp_header*)(pbuff+_begin);
				_begin += sizeof(rtp_header);

				if (prtp_head->v != 2) // two bit: 1.0
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% rtsp version error, ls=%3%, lb=%4%, le=%5%, lp=%6%, ll=%7%", 
						_dbg.channel, _dbg.stream_type, _last.seq, _last.begin, _last.end, _last.parse, _last.size);
					return false;
				}

				if (prtp_head->p)
				{
					int padding = pbuff[_end - 1];
					_end -= padding;

					if (_end <= _begin)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% wrong padding value:%3%, ls=%4%, lb=%5%, le=%6%, lp=%7%, ll=%8%", 
							_dbg.channel, _dbg.stream_type, padding, _last.seq, _last.begin, _last.end, _last.parse, _last.size);
						return false;
					}
				}

				if (prtp_head->cc)
				{
					_begin += (int)(prtp_head->cc) * 4;
					if (_begin >= _end )
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% wrong cc value:%3%, ls=%4%, lb=%5%, le=%6%, lp=%7%, ll=%8%", 
							_dbg.channel, _dbg.stream_type, (int)(prtp_head->cc), _last.seq, _last.begin, _last.end, _last.parse, _last.size);
						return false;
					}
				}
					

				if (prtp_head->x)
				{
					unsigned short extend_length = ntohs((unsigned short)(*(unsigned short*)(pbuff + _begin + 2)));
					_begin += 4 + extend_length * 4;
					if (_begin >= _end )
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% wrong extend_length:%3%, ls=%4%, lb=%5%, le=%6%, lp=%7%, ll=%8%", 
							_dbg.channel, _dbg.stream_type, extend_length, _last.seq, _last.begin, _last.end, _last.parse, _last.size);
						return false;
					}
				}

				_jpeg_end = prtp_head->m;
				timestamp = prtp_head->ts_h();
				ssrc = prtp_head->ssrc_h();
				_last.seq = prtp_head->seq_h();
				HL_CALL_STACK_FRAME("parse_rtp_packet end");
				return true;
			}

			bool parse_sub_str(const std::string & src, const std::string & sub, std::string & dest)
			{
				size_t startPos = src.find(sub);
				if (startPos != std::string::npos) {
					startPos += sub.size();
					size_t endPos = src.find(';', startPos);
					if (endPos == std::string::npos) {
						endPos = src.size();
					}

					dest = src.substr(startPos, endPos - startPos);

					return true;
				}
				return false;
			}

			void parse_aac_config(int configValue, int& sampleRateIndex, int& channelConfig) 
			{
			//	int configValue = std::stoi(config, nullptr, 16);
				sampleRateIndex = (configValue & 0x0780) >> 7;
				channelConfig = (configValue & 0x0078) >> 3;
			}

			bool has_adts(const unsigned char* data, int dataSize) {
				if (dataSize < 2) {
					return false;
				}

				return ((data[0] == 0xFF) && ((data[1]  == 0xF0) || (data[1] == 0xF1)));
			}

			void build_adts(unsigned char* data, int dataSize, 
				int sampleRateIndex, int channelConfig, int profile, int packetLen) 
			{
				if (dataSize < 7)
					return;

				// syncword=12 + ID=1 + layer=2 + protection_absent=1  ==16  
				// profile2 + sample4 + private1 + channel1(3=1+2) ==8
				// channel2 + original1 + home 1 ==4
				// copyrigt2 + aac_frame_length13 + adts_buffer_fullness11 + number_of_raw_data_blocks_in_frame2 ==28
				// FF F1 6C 40 52 DF FC

				data[0] = 0xFF; // syncword8
				data[1] = 0xF1; // syncword4 and ID1, layer2, protection absent1; protection_absent��0��CRCУ�飬1û��CRCУ��
				data[2] = (profile<< 6) + (sampleRateIndex << 2) + (channelConfig >> 2); // profile2, sampling frequency index and private bit
				data[3] = ((channelConfig & 0x3) << 6) + ((packetLen & 0x7ff) >> 11); // chn2,ori1,home1,copyright_identification_bit 1, copyright_identification_start 1,len2(frame_length 13=2+8+3)
				data[4] = (packetLen & 0x7ff) >> 3; // len8
				data[5] = ((packetLen & 0x7) << 5) | 0x1f; // len3 and number of raw data blocks 5
				data[6] = 0xFC; // buffer fullness and number of raw data blocks
			}

			int get_sample(int s)
			{
				const int sample[] = { 96000,88200,64000,48000,44100,32000,24000,22050,16000,12000,11025,8000,7350 };
				unsigned int i = 0;
				for (; i < sizeof(sample) / sizeof(int); i++)
					if (sample[i] == s)
						break;
				return i;
			}

			bool parse_au(unsigned char* rtpData, int rtpDataSize, std::string& adts)
			{
				if (rtpData[0] == 0xff)
					return false; // adts, no auhead

				int auHeaderLen = ((rtpData[0] << 8) | rtpData[1])/8; // /8bit�����ֽ�
			//	unsigned char* auData = rtpData + auHeaderLen + 2; // 2-au_header_lenռ�ֽ���
			//	int auDataSize = rtpDataSize - auHeaderLen - 2;

				int all_head_len = 2 + auHeaderLen;
				int currentAUSize = ((rtpData[2] << 8) | rtpData[2+1]) / 8;
				if (all_head_len + currentAUSize != rtpDataSize)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% au len error: auHeaderLen=%3%, currentAUSize=%4%, rtpDataSize=%5%",
						_dbg.channel, _dbg.stream_type, auHeaderLen, currentAUSize, rtpDataSize);
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse au failed, begin=%3%, end=%4%, buffsize=%5%!!!ls=%6%, lb=%7%, le=%8%, lp=%9%, ll=%10%",
						_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size(), _last.seq, _last.begin, _last.end, _last.parse, _last.size);
					return false;
				}				

				if (!has_adts(rtpData+ all_head_len, rtpDataSize- all_head_len))
				{					
					int aac_config = (0x1 << 11) + (get_sample(_rs_head_info.audio.sample_rate) << 7) + (((_rs_head_info.audio.bit_width/16)) << 3); // profile=1,sample=8(16000),channel=1
					int aac_profile = 1;
					if (_rs_head_info.audio.aac_fmtp.size())
					{
						std::string config_str = "";
						std::string profile_str = "";

						if (parse_sub_str(_rs_head_info.audio.aac_fmtp, "config=", config_str))
							sscanf(config_str.c_str(), "%x", &aac_config); //aac_config = std::stoi(config_str);
						try
						{
							if (parse_sub_str(_rs_head_info.audio.aac_fmtp, "Profile=", profile_str))
								aac_profile = std::stoi(profile_str);
						}
						catch (const std::exception& ec) {
							RTSP_CLIENT_DBG("chn%1%-stream%2% %3% failed, %4%, %5%", _dbg.channel, _dbg.stream_type,
								ec.what(), _rs_head_info.audio.aac_fmtp, profile_str);
						}
					}

					int sampleRateIndex;
					int channelConfig;
					parse_aac_config(aac_config, sampleRateIndex, channelConfig);
					adts.resize(7); // (protection_absent == 0 ? 9 : 7)
					build_adts((unsigned char*)adts.data(), adts.size(), sampleRateIndex, channelConfig, aac_profile, 7+currentAUSize);
				}

				_begin += (2 + auHeaderLen);

				return true;

				// https://www.rfc-editor.org/rfc/rfc3640.html#page-12
				// �ݲ����Ƕ��auƴ����Ҫ��֡
				// // ADTSͷ������
				// #define ADTS_HEADER_LEN 7
				// // AUͷ������
				// #define AU_HEADER_LEN 2
				//for (int i = 0; i < auHeaderLen; i += AU_HEADER_LEN) {
				//	int currentAUSize = ((rtpData[2 + i] << 8) | rtpData[2 + i + 1])/8;

				//	addADTSHeader(*outData + i * ADTS_HEADER_LEN, currentAUSize);

				//	// ����AU����
				//	memcpy(*outData + i * ADTS_HEADER_LEN + ADTS_HEADER_LEN, auData, currentAUSize);

				//	// ����AU���ݵ�λ��
				//	auData += currentAUSize;
				//}
			}

			bool parse_aac()
			{
				return parse_au((unsigned char*)_buff.data() + _begin, _end - _begin, _adts);
			}

			bool audio_handle(std::vector<hl::buffer_view>& frame)
			{
				HL_CALL_STACK_FRAME("audio_handle start");
				if (_begin >= _end)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, end=%4%, buffsize=%5%!!!ls=%6%, lb=%7%, le=%8%, lp=%9%, ll=%10%", 
						_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size(), _last.seq, _last.begin, _last.end, _last.parse, _last.size);
					return false;
				}

				if (_rs_head_info.audio.coder == AAC)
				{
					parse_aac();
				}

				build_frame(frame, true);
				if (_nalus.empty()) // audio_interrupt
					_use_pos = _parse_pos;
				else
					RTSP_CLIENT_DBG("chn%1%-stream%2% audio_interrupt size=%3% use=%4%, parse=%5%", _dbg.channel, _dbg.stream_type, _nalus.size(), _use_pos, _parse_pos);

				HL_CALL_STACK_FRAME("audio_handle end");
				return true;
			}

			bool video_handle(std::vector<hl::buffer_view>& frame, bool& end_flag, bool& stream_flag)
			{
				HL_CALL_STACK_FRAME("video_handle start");
				if (JPEG == _video_type)
				{
					jpeg_parse_result result;
					stream_handler_jpeg handler_jpeg(_dbg);

					if (!handler_jpeg.start(_buff, _begin, result))
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, end=%4%, buffsize=%5%!!!ls=%6%, lb=%7%, le=%8%, lp=%9%, ll=%10%", 
							_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size(), _last.seq, _last.begin, _last.end, _last.parse, _last.size);
						return false;
					}

					if (_begin >= _end)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, end=%4%, buffsize=%5%!!!ls=%6%, lb=%7%, le=%8%, lp=%9%, ll=%10%", 
							_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size(), _last.seq, _last.begin, _last.end, _last.parse, _last.size);
						return false;
					}

					parse_result_jpeg(result, end_flag, stream_flag);
				}
				else
				{
					nalu_parse_result result;
					steam_handler_nalu handler_nalu(_dbg);
					boost::tribool ret = handler_nalu.start(_video_type, _buff, _begin, _end, result);
					if (!ret)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, end=%4%, buffsize=%5%!!!ls=%6%, lb=%7%, le=%8%, lp=%9%, ll=%10%", 
							_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size(), _last.seq, _last.begin, _last.end, _last.parse, _last.size);
						return false;
					}
					else if (ret)
					{
						if (_begin > _end || _end > _buff.size())
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% parse pos error, begin=%3%, end=%4%, buffsize=%5%!!!ls=%6%, lb=%7%, le=%8%, lp=%9%, ll=%10%",
								_dbg.channel, _dbg.stream_type, _begin, _end, _buff.size(), _last.seq, _last.begin, _last.end, _last.parse, _last.size);
							return false;
						}

						if (_begin == _end && !result.aggregation) // no content(eg:end of seq)
							return true;

						std::map<std::string, pos_view> list;
						if (result.aggregation)
							handler_nalu.get_aggregation_list(list);
						if (H264 == _video_type)
							parse_result_h264_h265(result, end_flag, stream_flag, true, list);
						else
							parse_result_h264_h265(result, end_flag, stream_flag, false, list);
					}
					else// if (ret == boost::indeterminate)
						return true;
				}

				if (end_flag)
				{
					build_frame(frame);
					_use_pos = _parse_pos;
				}

				HL_CALL_STACK_FRAME("video_handle end");
				return true;
			}

			void parse_result_jpeg(const jpeg_parse_result& result, bool& end_flag, bool& stream_flag)
			{
				if (result.head_len)
				{
					_jpeg_phead = result.phead;
					_jpeg_head_len = result.head_len;
					_rs_head_info.frame_size += _jpeg_head_len;
				}

				uncomplete_frame frame;
				size_t len = _end - _begin;
				_rs_head_info.frame_size += len;
				frame.begin = _begin;
				frame.len = len;
				_nalus.emplace_back(frame);

				if (_jpeg_end)
				{
					end_flag = true;
					_rs_head_info.frame_type = 'I';
					
					if (_rs_head_info.width != result.width || _rs_head_info.height != result.height)
						stream_flag = true;
					_rs_head_info.width = result.width;
					_rs_head_info.height = result.height;	
				}
				else
				{
					end_flag = false;
				}
			}

			enum set_type
			{
				vps,
				sps,
				pps
			};

			void parse_result_h264_h265(const nalu_parse_result& result, bool& end_flag, 
				bool& stream_flag, bool is_264, std::map<std::string, pos_view>& aggregation_list)
			{
				if ((result.width && _rs_head_info.width != result.width) || (result.height && _rs_head_info.height != result.height))
				{
#ifdef DBG
					RTSP_CLIENT_DBG("chn%1%-stream%2% dimensions change: (%3%, %4%)->(%5%, %6%)", 
						_dbg.channel, _dbg.stream_type, _rs_head_info.width, _rs_head_info.height, result.width, result.height);
#endif
					stream_flag = true;
					_rs_head_info.width = result.width;
					_rs_head_info.height = result.height;
				}

				if (result.aggregation)
				{
					for (auto& m : aggregation_list)
					{
						if (m.first == "sps")
						{
							_sps.resize(m.second.len);
							memcpy_s((char*)_sps.data(), _sps.size(), (char*)_buff.data() + m.second.begin, m.second.len);
						}
						else if (m.first == "pps")
						{
							_pps.resize(m.second.len);
							memcpy_s((char*)_pps.data(), m.second.len, (char*)_buff.data() + m.second.begin, m.second.len);
						}
					}
				}
				else if (result.is_complete)
				{
					if (result.vps)
						backup_sps_pps(is_264, vps);
					else if (result.sps)
						backup_sps_pps(is_264, sps);
					else if (result.pps)
						backup_sps_pps(is_264, pps);
					else
						is_264 ? backup_data_h264(result.nal_h_264, true) : backup_data_h265(result.nal_h_265, true);
				}
				else
				{
					if (result.slice_start)
						is_264 ? backup_data_h264(result.nal_h_264, false, true) : backup_data_h265(result.nal_h_265, false, true);
					else
						is_264 ? backup_data_h264(result.nal_h_264) : backup_data_h265(result.nal_h_265);
				}

				end_flag = result.frame_end & _preview.this_mark;
				if (result.frame_type == 'I' && end_flag)
				{
					_preview.this_type = result.frame_type;
					preview_next_pack(); // if change type, then end
					end_flag &= (_preview.ts_chg | _preview.type_chg);
				}

				if (_new_frame && result.frame_type)
				{
					_new_frame = false;
					_rs_head_info.frame_type = result.frame_type;
				}
			}

			void backup_sps_pps(bool is_264, set_type type)
			{
				size_t nal_len = 0;
				if (is_264)
					nal_len += _end - _begin + sizeof(nalu_header_h264);
				else
					nal_len += _end - _begin + sizeof(nalu_header_h265);				
				
				char *p = NULL;
				if (type == vps)
				{
					_vps.resize(nal_len);
					p = (char*)_vps.data();

				}
				else if (type == sps)
				{
					_sps.resize(nal_len);
					p = (char*)_sps.data();
				}
				else
				{
					_pps.resize(nal_len);
					p = (char*)_pps.data();
				}	

				if (is_264)
					memcpy_s(p, nal_len, (char*)_buff.data() + _begin - sizeof(nalu_header_h264), nal_len);
				else
					memcpy_s(p, nal_len, (char*)_buff.data() + _begin - sizeof(nalu_header_h265), nal_len);
			}
			
			void backup_data_h264(const nalu_header_h264& nalu_head, bool is_complete_nalu = false, bool is_slice_start = false)
			{
				uncomplete_frame frame;
				backup_data_impl(frame, sizeof(nalu_head), is_complete_nalu, is_slice_start);
				frame.nal_h_264 = nalu_head;
				_nalus.emplace_back(frame);
			}

			void backup_data_h265(const nalu_header_h265& nalu_head, bool is_complete_nalu = false, bool is_slice_start = false)
			{
				uncomplete_frame frame;
				backup_data_impl(frame, sizeof(nalu_head), is_complete_nalu, is_slice_start);

				const nalu_header_h265* p = &nalu_head;
				unsigned short tmp = *(unsigned short*)p;
				tmp = htons(tmp);
				p = (nalu_header_h265*)&tmp;
				frame.nal_h_265 = *p;
				_nalus.emplace_back(frame);
			}

			void backup_data_impl(uncomplete_frame& frame, unsigned char head_size, bool is_complete_nalu, bool is_slice_start)
			{
				if (is_complete_nalu || is_slice_start)
					_rs_head_info.frame_size += head_size;

				size_t len = _end - _begin;
				_rs_head_info.frame_size += len;

				frame.is_complete_nalu = is_complete_nalu;
				frame.slice_start = is_slice_start;
				frame.begin = _begin;
				frame.len = len;
			}

			void add_start_sequence_to_frame(std::vector<hl::buffer_view>& frame, char* data)
			{
				size_t ss_len = sizeof(_start_sequence);
				boost::string_view sv_s(_start_sequence, ss_len);

				size_t ss_len_3 = sizeof(_start_sequence_3);
				boost::string_view sv_s_3(_start_sequence_3, ss_len_3);

				boost::string_view  sv_d = boost::string_view(data, ss_len);
				boost::string_view  sv_d_3 = boost::string_view(data, ss_len_3);
				RSFrameHead* phead = (RSFrameHead*)frame[0].data();

				if (sv_d == sv_s) // has 0001
					;
				else if (sv_d_3 == sv_s_3) // has 001
				{
					frame.emplace_back(hl::buffer_view(&_start_sequence_1, sizeof(_start_sequence_1)));					
					phead->FrameSize += 1;
				}
				else // no start_sequence
				{
					frame.emplace_back(hl::buffer_view(&_start_sequence, ss_len));
					phead->FrameSize += 4;
				}					
			}

			void add_xps_to_frame(std::vector<hl::buffer_view>& frame, std::vector<char>& xps)
			{	
				RSFrameHead* phead = (RSFrameHead*)frame[0].data();
				if (xps.size())
				{
					add_start_sequence_to_frame(frame, (char*)xps.data());
					frame.emplace_back(hl::buffer_view(xps.data(), xps.size()));
					phead->FrameSize += xps.size();
				}
			}

			void handle_xps(std::vector<hl::buffer_view>& frame)
			{
				add_xps_to_frame(frame, _vps);
				add_xps_to_frame(frame, _sps);
				add_xps_to_frame(frame, _pps);
			}


			void build_frame(std::vector<hl::buffer_view>& frame, bool is_audio = false)
			{
				HL_CALL_STACK_FRAME("build_frame start");
				
				build_rsframe_head(is_audio);
				frame.clear();
				frame.emplace_back(hl::buffer_view(&_rs_head, sizeof(_rs_head))); // �Ƿ�����0001/001ͷ��vps/sps/pps��֡ͷ���Ⱥ�����Ҫ����

				if (is_audio)
				{
					/*
					* ���ں�˼ͷ��aac���ͣ�
					* 1. ��˼ͷռ4���ֽڣ��Ǻ�˼оƬ��Ҫ��Ĭ�������ϵģ�����Э�����ʱ��ͳһ���ӣ���
					*	1.1 ���������ֽڣ�ֱ���á�����>>1����ʵ���Ǻ�׼ȷ
					*		���ݺ�˼�ĵ������ֽ�Ϊ��֡ѭ�������������ֽ�Ϊ�����ݾ��ɳ��ȡ���
					*		���ݾ��ɳ��� = (ÿ֡�������� �C ����Ԥ���������)/ѹ���� + ���Ԥ��֡ͷ���ȡ�
					*		�á�����>>1��ֻƥ��g711�����ö���:���������ǳ��ȣ�ѹ������2��������0��
					* 2. AAC���͵Ĵ����Ǻ��������ӵģ���ӽ��û�жԽӹ���˼ƽ̨������webû�ж�aac���������жϣ�����ͷ�����޷��������룻
					* 	���վ����޸�Ϊ��AAC���Ͳ����Ӻ�˼ͷ���������ͱ�����״����
					*/
					if (_rs_head_info.audio.coder == AAC)
					{
						// _audio_head[1] = (_end - _begin + _adts.size()) >> 1;
						// frame.emplace_back(hl::buffer_view(&_audio_head, sizeof(_audio_head)));
						if (_adts.size())
							frame.emplace_back(hl::buffer_view(_adts.data(), _adts.size()));
					}
					else
					{
						_audio_head[1] = (_end - _begin) >> 1;
						frame.emplace_back(hl::buffer_view(&_audio_head, sizeof(_audio_head)));
					}
					
					frame.emplace_back(hl::buffer_view((char*)_buff.data() + _begin, _end - _begin));
				}
				else
				{
					if (RSVideoEncodeJPEG == _rs_head.EncodeType)
					{
						frame.emplace_back(hl::buffer_view(_jpeg_phead.get(), _jpeg_head_len));
					}

					if ('I' == _rs_head.FrameType)
					{
						handle_xps(frame);

						bool no_start_nal = true;
						for (auto &nalu : _nalus)
						{
							if (nalu.slice_start)
								no_start_nal = false;
						}
						if (_nalus.size() && no_start_nal && _rs_head.EncodeType != RSVideoEncodeJPEG)
							RTSP_CLIENT_DBG("chn%1%-stream%2% not found start nalu: frame=%3%, size=%4%",
								_dbg.channel, _dbg.stream_type, _rs_head.FrameNo, _nalus.size());
					}

					bool slice_start = false;
					BOOST_FOREACH(uncomplete_frame & nalu, _nalus)
					{
						if (!nalu.is_complete_nalu && nalu.slice_start)
						{
							slice_start = true;
						}

						if (nalu.is_complete_nalu || slice_start)
						{
							slice_start = false;

							add_start_sequence_to_frame(frame, (char*)_buff.data() + nalu.begin);	

							if (H264 == _video_type)
								frame.emplace_back(hl::buffer_view(&nalu.nal_h_264, sizeof(nalu.nal_h_264)));
							else
								frame.emplace_back(hl::buffer_view(&nalu.nal_h_265, sizeof(nalu.nal_h_265)));
						}

						frame.emplace_back(hl::buffer_view((char*)_buff.data() + nalu.begin, nalu.len));
					}
				}

				HL_CALL_STACK_FRAME("build_frame end");
			}

			void build_rsframe_head(bool is_audio = false)
			{
				_rs_head.FrameTag = *(unsigned int*)"RSFm";
				_rs_head.Channel = 0;  

				time_t secTime2 = 0;
				struct tm ptmpTime = { 0 };
				struct timeval realtime;
				unsigned long long tmpt;

#ifndef _WIN32
				gettimeofday(&realtime, NULL);
				tmpt = realtime.tv_sec;
				gmtime_r(&realtime.tv_sec, &ptmpTime);
				secTime2 = mktime(&ptmpTime);
				_rs_head.Time = (tmpt * 2 - secTime2) * 1000000 + (unsigned long long)realtime.tv_usec;
#endif

				if (is_audio)
				{
					_rs_head.FrameType = 'A';
					_rs_head.FrameNo = _rs_head_info.frame_num_audio++;
					if (_rs_head_info.audio.coder == AAC)
					{
						_rs_head.FrameSize = _end - _begin;
						if (_adts.size())
							_rs_head.FrameSize += _adts.size();
					}
					else
						_rs_head.FrameSize = _end - _begin + 4; //4 is length of audio head info for hisi
					_rs_head.EncodeType = _rs_head_info.audio.coder;
					_rs_head.AudioHead.SampleRate = _rs_head_info.audio.sample_rate;
					_rs_head.AudioHead.BitsPerSample = _rs_head_info.audio.bit_width;
					_rs_head.AudioHead.PackLen = _rs_head.FrameSize;
					_rs_head.AudioHead.Channels = 1;
					// _rs_head.Pts = (unsigned long long)_rs_head_info.timestamp * 1000 / 8;
					if (_rs_head_info.audio.sample_rate == 0)
						_rs_head_info.audio.sample_rate = 8000;
					else if (_rs_head_info.audio.sample_rate < 100)
						_rs_head_info.audio.sample_rate *= 1000; // It could be in units of K
					_rs_head.Pts = (unsigned long long)_rs_head_info.timestamp * 1000 / (_rs_head_info.audio.sample_rate/1000);
				}
				else
				{
					_rs_head.FrameNo = _rs_head_info.frame_num_video++;
					_rs_head.FrameType = _rs_head_info.frame_type;
					_rs_head.VideoHead.System = 1;
					_rs_head.VideoHead.Width = _rs_head_info.width;
					_rs_head.VideoHead.Height = _rs_head_info.height;
					_rs_head.FrameSize = _rs_head_info.frame_size;
					if (H264 == _video_type)
						_rs_head.EncodeType = RSVideoH264FFMPEG;
					else if (H265 == _video_type)
						_rs_head.EncodeType = RSVideoH265FFMPEG;
					else if (JPEG == _video_type)
						_rs_head.EncodeType = RSVideoEncodeJPEG;
					_rs_head.Pts = (unsigned long long)_rs_head_info.timestamp * 1000 / 90;
				}
			}

			void build_rtcp_rr_pack(std::vector<char>& rtcp, bool video)
			{
				static unsigned char sdesbegin = 1;
				static unsigned char sdesend = 0;
				std::string usrname = get_usrname();
				unsigned char len = usrname.size();
				rtcp.resize(sizeof(rtcp_rr_pack) + 3 * sizeof(sdesbegin) + usrname.size());

				rtcp_rr_pack* p_pack = NULL;
				if (video)
					p_pack = &_video_rtcp_pack;
				else
					p_pack = &_audio_rtcp_pack;

				p_pack->head_rtcp_rr.report_block.inter_jitter = htonl(time(NULL) >> 21);
				p_pack->head_tcp.length_n(sizeof(rtcp_rr) + sizeof(sdes) + 3 * sizeof(sdesbegin) + usrname.size());
				p_pack->head_sdes.head.len = htons(((sizeof(sdes) + 3 * sizeof(sdesbegin) + usrname.size()) + 4) / 4 - 1);
				memcpy_s(rtcp.data(), sizeof(rtcp_rr_pack), p_pack, sizeof(rtcp_rr_pack));
				memcpy_s(rtcp.data() + sizeof(rtcp_rr_pack), sizeof(sdesbegin), &sdesbegin, sizeof(sdesbegin));
				memcpy_s(rtcp.data() + sizeof(rtcp_rr_pack) + sizeof(sdesbegin), sizeof(len), &len, sizeof(len));
				memcpy_s(rtcp.data() + sizeof(rtcp_rr_pack) + sizeof(sdesbegin) + sizeof(len), usrname.size(), usrname.c_str(), usrname.size());
				memcpy_s(rtcp.data() + sizeof(rtcp_rr_pack) + sizeof(sdesbegin) + sizeof(len) + usrname.size(), sizeof(sdesend), &sdesend, sizeof(sdesend));
			}

			void clear_backup()
			{
				_nalus.clear();
				_rs_head_info.frame_size = 0;
			}

			unsigned int move_buffer_data()
			{
				HL_CALL_STACK_FRAME("move_buffer_data start");

				unsigned int len = _buff.size() - _use_pos;
				memmove_s((void*)_buff.data(), _buff.size(), (char*)_buff.data() + _use_pos, len);

				BOOST_FOREACH(uncomplete_frame & nalu, _nalus)
				{
					if (nalu.begin < _use_pos)
						RTSP_CLIENT_DBG("chn%1%-stream%2% error _use_pos=%3%, begin=%4%", _dbg.channel, _dbg.stream_type, _use_pos, nalu.begin);

					nalu.begin -= _use_pos;
				}
				_parse_pos -= _use_pos;
				_next_pack.begin -= _use_pos;
				_next_pack.end -= _use_pos;
				_next_pack.parse_pos -= _use_pos;
				_use_pos = 0;

				HL_CALL_STACK_FRAME("move_buffer_data end");
				return len;
			}

		public:
			stream_handler(const client::connect_param& param, const dbg_info& dbg)
				: _begin(0), _end(0), _parse_pos(0), _use_pos(0),
				_jpeg_end(false), _jpeg_head_len(0), _audio_flag(param.audio_flag), 
				_new_frame(false), _dbg(dbg), _custom(param.custom),
				_video_rtcp_pack(1), _audio_rtcp_pack(3)
			{
#ifndef _WIN32
				memset_s(&_rs_head, sizeof(_rs_head), 0, sizeof(_rs_head));
#else
				std::fill((char*)&_rs_head, (char*)&_rs_head + sizeof(_rs_head), 0);
#endif

				_audio_head[0] = 0x0100;

				_vps.clear();
				_sps.clear();
				_pps.clear();

				_dbg.channel = param.channel;
				_dbg.stream_type = param.stream_type;

#ifdef DBG_FROM_FILE
				_video_type = H265;
#endif
			}

#ifdef DBG
			~stream_handler()
			{
				RTSP_CLIENT_DBG("chn%1%-stream%2% ~stream_handler", _dbg.channel, _dbg.stream_type);
			}
#endif

			void set_stream_info(const stream_info& stream_info)
			{
				if (stream_info.video.type == "JPEG")
					_video_type = JPEG;
				else if (stream_info.video.type == "H265")
					_video_type = H265;
				else
					_video_type = H264;

				if (!stream_info.sps.empty())
				{
					_sps.resize(stream_info.sps.size());
					memcpy_s((char*)_sps.data(), stream_info.sps.size(), stream_info.sps.c_str(), stream_info.sps.size());
					steam_handler_nalu(_dbg).parse_wh_from_sps(_sps, _video_type == H264 ? true : false, _rs_head_info.width, _rs_head_info.height);
					RTSP_CLIENT_DBG("chn%1%-stream%2% w&h parse from sps:(%3%, %4%)", _dbg.channel, _dbg.stream_type, _rs_head_info.width, _rs_head_info.height);
				}

				if (!stream_info.pps.empty())
				{
					_pps.resize(stream_info.pps.size());
					memcpy_s((char*)_pps.data(), stream_info.pps.size(), stream_info.pps.c_str(), stream_info.pps.size());
				}

				if (!stream_info.vps.empty())
				{
					_vps.resize(stream_info.vps.size());
					memcpy_s((char*)_vps.data(), stream_info.vps.size(), stream_info.vps.c_str(), stream_info.vps.size());
				}

				_rs_head_info.audio = stream_info.audio.encode_type;
				_v_pt = stream_info.video.rtp_pt;
				_a_pt = stream_info.audio.rtp_pt;

				_channel_v[0] = stream_info.video.channel[0];
				_channel_v[1] = stream_info.video.channel[1];
				_channel_a[0] = stream_info.audio.channel[0];
				_channel_a[1] = stream_info.audio.channel[1];
				
				_v_ssrc = stream_info.video.ssrc;
				_a_ssrc = stream_info.audio.ssrc;
			}

			void get_video_dimensions(unsigned int& width, unsigned int& height)
			{
				width = _rs_head_info.width;
				height = _rs_head_info.height;
			}

			void get_rtcp_content(std::vector<char>& rtcp, bool send_video_rtcp = true)
			{
				build_rtcp_rr_pack(rtcp, send_video_rtcp);
			}

			unsigned int get_parse_pos()
			{
				return _parse_pos;
			}

			int parse(const hl::buffer_view& data, std::vector<hl::buffer_view>& frame, state_flags& state_flags, const std::string& video_type = "")
			{
				HL_CALL_STACK_FRAME("stream parse start");

				_buff = data;
				if (state_flags.new_frame && !_interrupt_flag)
				{
					_new_frame = true;
					clear_backup();
				}

				for (;;)
				{
					unsigned char channel = 255;
					unsigned int ssrc = 0;
					int ret = get_one_packet(channel);
					if (ret < 0)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% rtp_tcp_head parse error, ls=%3%, lb=%4%, le=%5%, lp=%6%, ll=%7%", 
							_dbg.channel, _dbg.stream_type, _last.seq, _last.begin, _last.end, _last.parse, _last.size);
						return -1;
					}
					else if (ret > 0)
					{
						//RTSP_CLIENT_DBG("uncomplete frame data");
						if (_use_pos == 0)
						{
							return data.size();
						}
						else
						{
							return move_buffer_data();
						}
					}
					else
					{
						if ('R' == channel) // rtsp pack
							continue;
					}

					
					if (channel == _channel_v[1] || channel == _channel_a[1]) // rtcp
					{
						continue;
					}
					else if (!parse_rtp_packet(_rs_head_info.timestamp, ssrc))
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% rtsp head parse error, ls=%3%, lb=%4%, le=%5%, lp=%6%, ll=%7%", 
							_dbg.channel, _dbg.stream_type, _last.seq, _last.begin, _last.end, _last.parse, _last.size);
						return -2;
					}

					if (channel == _channel_v[0])
					{
						bool end_flag = false;
						_video_rtcp_pack.head_rtcp_rr.report_block.ssrc = htonl(ssrc);
						_video_rtcp_pack.head_rtcp_rr.report_block.highest_seq = htonl((1 << 16) + _last.seq);
						if (!video_handle(frame, end_flag, state_flags.new_stream_info))
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% video_handle error, ls=%3%, lb=%4%, le=%5%, lp=%6%, ll=%7%", 
								_dbg.channel, _dbg.stream_type, _last.seq, _last.begin, _last.end, _last.parse, _last.size);
							return -3;
						}

						if (end_flag)
						{
							if (_interrupt_flag)
								_interrupt_flag = false;
							break;
						}
					}
					else if (channel == _channel_a[0] || channel == 4)
					{
						if (_audio_flag)
						{
							_audio_rtcp_pack.head_rtcp_rr.report_block.ssrc = htonl(ssrc);
							_audio_rtcp_pack.head_rtcp_rr.report_block.highest_seq = htonl((1 << 16) + _last.seq);
							if (!audio_handle(frame))
							{
								RTSP_CLIENT_DBG("chn%1%-stream%2% audio_handle error, ls=%3%, lb=%4%, le=%5%, lp=%6%, ll=%7%", 
									_dbg.channel, _dbg.stream_type, _last.seq, _last.begin, _last.end, _last.parse, _last.size);
								return -3;
							}
							if (_nalus.size())
								_interrupt_flag = true;
							break;
						}
						else
							continue;
					}
					else
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% unknown channel value:%3%(v:%9%-%10%, a:%11%-%12%), ls=%4%, lb=%5%, le=%6%, lp=%7%, ll=%8%",
							_dbg.channel, _dbg.stream_type, (int)channel, _last.seq, _last.begin, _last.end, _last.parse, _last.size,
							_channel_v[0], _channel_v[1], _channel_a[0], _channel_a[1]);
						return -4;
					}
				}

				HL_CALL_STACK_FRAME("stream parse end");
				return 0;
			}
		}; //stream_handler

		class talkback_handler : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<talkback_handler>
		{
			struct tcp_rtp_pack
			{
				rtp_tcp_head head_tcp;
				rtp_header head_rtp;
				
				tcp_rtp_pack()
				{
					head_tcp.magic = '$';
					head_tcp.channel = 4;

					head_rtp.cc = 0;
					head_rtp.x = 0;
					head_rtp.p = 0;
					head_rtp.v = 2;
					head_rtp.m = 1;
					head_rtp.seq_n(time(NULL));
					head_rtp.ts_n(time(NULL));
				}
			};

			enum class talk_status : char
			{
				INIT,
				CONNECT,
				OPTION,
				DESCRIB,
				SETUP,
				PLAY,
				READ
			};

			struct talk_data
			{
				talk_data(hl::shared_buffer& d, int p) :data(d), pt(p) {}

				hl::shared_buffer data;
				int pt;
			};

			bool _dead{false};
			tcp_rtp_pack _tcp_rtp_pack;
			conn_ptr _conn;
			boost::shared_ptr<std::vector<char> > _recv_buffer;
			std::vector<char> _send_buffer;
			bool _talk_only{ false };
			bool _sending{ false };
			unsigned char _pt{ 8 };//g711a
			std::deque<talk_data> _talk_only_data_buffer;
			message_handler _message_handler;
			talk_status _status;
			unsigned int _seq;
			rs_buffer::asyn_read _reader;

			boost::asio::steady_timer _timer;
		//	boost::asio::steady_timer _rtcp_timer;
		//	std::vector<char> _rtcp_buffer;

			dbg_info _dbg;
			client::connect_param _conn_param;
			client::talkback_cb_type _cb;

			void init_connect()
			{
				cb_adaptor<BOOST_TYPEOF(HL_STRAND_BIND(&talkback_handler::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2)) > a(HL_STRAND_BIND(&talkback_handler::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				_conn->connect(_conn_param.host, _conn_param.port, _conn_param.uri, a);
			}

			void on_connect(const boost::system::error_code& error_code, bool endpoint_empty = false)
			{
				if (_dead)
					return;

				if (error_code || endpoint_empty)
				{
					if (error_code)
						RTSP_CLIENT_DBG("chn%1%-stream%2% error_code:%3%", _dbg.channel, _dbg.stream_type, error_code.message());
					else
						RTSP_CLIENT_DBG("chn%1%-stream%2% endpoints is empty", _dbg.channel, _dbg.stream_type);
				
					stop(true);
					return;
				}

				_recv_buffer = boost::make_shared<std::vector<char> >();
				_recv_buffer->resize(4096);
				go();
			}

			void send_request(method_type type, bool auth = false)
			{
				_message_handler.send_request(type, _conn, HL_STRAND_BIND(&talkback_handler::on_send_request, shared_from_this(), std::placeholders::_1), auth);
			}

			void on_send_request(const boost::system::error_code& error_code)
			{
				if (_dead)
					return;

				if (error_code)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% error_code:%3%", _dbg.channel, _dbg.stream_type, error_code.message());
					stop(true);
					return;
				}

				receive();
			}

			void receive(unsigned int recv_pos = 0)
			{
				_conn->receive(boost::asio::buffer(_recv_buffer->data() + recv_pos, _recv_buffer->size() - recv_pos), 
					HL_STRAND_BIND(&talkback_handler::on_recv, shared_from_this(), std::placeholders::_1, std::placeholders::_2, recv_pos));
			}

			void on_recv(const boost::system::error_code& error_code, size_t bytes_transferred, unsigned int recv_pos = 0)
			{
				if (_dead)
					return;

				if (error_code)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% error_code:%3%", _dbg.channel, _dbg.stream_type, error_code.message());
					stop(true);
					return;
				}
				
				if (bytes_transferred == 0)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% bytes_transferred==0", _dbg.channel, _dbg.stream_type);
					receive(recv_pos);
					return;
				}


				if (_status >= talk_status::PLAY)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% recv rtcp%3%, pass", _dbg.channel, _dbg.stream_type, bytes_transferred);
					return;
				}

				recv_pos += bytes_transferred;

				if (recv_pos >= _recv_buffer->size())
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% rtsp response content error", _dbg.channel, _dbg.stream_type);
					stop(true);
					return;
				}

				if (strncmp("RTSP", _recv_buffer->data(), 4))
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% wrong  rtsp response recv_pos=%3%, bytes_transferred=%4%, _recv_buffer=%5%", _dbg.channel, _dbg.stream_type, 
						recv_pos, bytes_transferred, _recv_buffer->size());
					stop(true);
					return;
				}

				*(_recv_buffer->data() + recv_pos) = '\0';
				char* pbody = strstr(_recv_buffer->data(), "\r\n\r\n");
				if (!pbody)
				{
					receive(recv_pos);
					return;
				}

				if (char* cl = strstr(_recv_buffer->data(), "Content-Length:"))
				{
					unsigned int body_len = 0;
					sscanf_s(cl, "%*[^0-9]%i", &body_len);
					if ((recv_pos - (pbody - _recv_buffer->data() + sizeof("\r\n\r\n") - 1)) < body_len)
					{
						receive(recv_pos);
						return;
					}
				}

				HL_CALL_STACK_FRAME("before msg parse");

#ifdef DBG
				RTSP_CLIENT_DBG("chn%1%-stream%2%, recv:%3%", _dbg.channel, _dbg.stream_type, _recv_buffer->data());
#endif
				int ret = _message_handler.parse(hl::buffer_view(_recv_buffer->data(), recv_pos));
				if (ret < 0)
				{
					stop(true);
					return;
				}

				if (!_message_handler.is_cur_cseq())
				{
					stop(true);
					return;
				}

				HL_CALL_STACK_FRAME("after msg parse");

				go();
				return;
			}

			void start_buffer_read()
			{
				hl::json::document doc;
				doc.AddMember("type", "dualtalk", doc.GetAllocator());

				rapidjson::Value object_node_id(rapidjson::kObjectType);
				object_node_id.AddMember("talkType", "cam-write", doc.GetAllocator());
				object_node_id.AddMember("channel", _conn_param.channel, doc.GetAllocator());
				doc.AddMember("id", object_node_id, doc.GetAllocator());

				rapidjson::Value object_node_info(rapidjson::kObjectType);
				object_node_info.AddMember("reader", "onvif_talk", doc.GetAllocator());
				object_node_info.AddMember("before_time", 0, doc.GetAllocator());
				doc.AddMember("info", object_node_info, doc.GetAllocator());

				HL_CALL_STACK_FRAME("before reader start");
				_reader.start(doc);
				_reader.read(std::bind(&talkback_handler::on_read_data, shared_from_this(), std::placeholders::_1));
				HL_CALL_STACK_FRAME("after reader start");
				_status = talk_status::READ;
			}

			void on_read_data(const rs_buffer::weak_buffer& wb)
			{
				HL_STRAND_ENSURE(&talkback_handler::on_read_data, shared_from_this(), wb);
				
				if (_dead)
					return;

				rs_buffer::shared_buffer sb = wb;
				if (sb.data())
				{
					HL_CALL_STACK_FRAME("before send data call");
					send_data(hl::buffer_view(sb.data(), sb.size()));
					HL_CALL_STACK_FRAME("after send data call");
				}
				else
				{
					HL_CALL_STACK_FRAME("before reader read(onread)");
					_reader.read(std::bind(&talkback_handler::on_read_data, shared_from_this(), std::placeholders::_1));
					HL_CALL_STACK_FRAME("after reader read(onread)");
				}
			}

			void deque_data_handle()
			{
				if (_dead)
					return;

				if (_sending)
					return;

				if (_talk_only_data_buffer.empty())
					return;

				_sending = true;
				send_data(hl::buffer_view(_talk_only_data_buffer.begin()->data.data(), _talk_only_data_buffer.begin()->data.size()), _talk_only_data_buffer.begin()->pt);
			}

			void send_data(const hl::buffer_view& bv, int pt = -1)
			{
				if (_dead)
					return;

				RSFrameHead* phead = (RSFrameHead*)bv.data();
				if (!phead)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% phead is null !!!", _dbg.channel, _dbg.stream_type);
					stop();
					return;
				}

				struct hisi_audio_head
				{
					unsigned short hd;
					unsigned short len;
				};

#if 0

				// maybe 1rs_head+n*audio
				unsigned int pack_count = (bv.size() - sizeof(RSFrameHead) + phead->AudioHead.PackLen - 1) / phead->AudioHead.PackLen;
				if (bv.size() - sizeof(RSFrameHead) != phead->AudioHead.PackLen * pack_count)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% size err: pack_count=%3%, bv=%4%, hl=%5%",
						_dbg.channel, _dbg.stream_type, pack_count, bv.size(), phead->AudioHead.PackLen);

					HL_CALL_STACK_FRAME("before reader read(onread)");
					_reader.read(std::bind(&talkback_handler::on_read_data, shared_from_this(), std::placeholders::_1));
					HL_CALL_STACK_FRAME("after reader read(onread)");
					return;
				}

				unsigned int hisi_len = 0;
				// check hisihead
				hisi_audio_head* hisih_p = (hisi_audio_head*)((char*)bv.data() + sizeof(RSFrameHead)); // 00 01 len>>1
				if (hisih_p->hd == 256 && hisih_p->len == (phead->AudioHead.PackLen - sizeof(hisi_audio_head)) >> 1)
					hisi_len = 4;

				unsigned int pack_data_len = phead->AudioHead.PackLen - hisi_len;
				_send_buffer.resize((sizeof(rtp_tcp_head) + sizeof(rtp_header) + pack_data_len) * pack_count);

				unsigned int begin_pos = 0;
				char* pSrc = (char*)phead + sizeof(RSFrameHead);
				char* pDst = NULL;
				for (unsigned int i = 0; i < pack_count; i++)
				{
					_tcp_rtp_pack.head_tcp.length_n(sizeof(rtp_header) + pack_data_len);
					_tcp_rtp_pack.head_rtp.seq_n(_seq++);
					_tcp_rtp_pack.head_rtp.ts_n(phead->Pts * 8 / 1000);
					_tcp_rtp_pack.head_rtp.pt = 8; //g711a(ʵ�����ݵĸ�ʽд���ˣ��޷�����sdp���ṩ��)
					_tcp_rtp_pack.head_rtp.ssrc_n(_message_handler.get_talk_stream_info().ssrc);

					memcpy_s(_send_buffer.data() + begin_pos, sizeof(rtp_tcp_head), &_tcp_rtp_pack.head_tcp, sizeof(rtp_tcp_head));
					memcpy_s(_send_buffer.data() + begin_pos + sizeof(rtp_tcp_head), sizeof(rtp_header), &_tcp_rtp_pack.head_rtp, sizeof(rtp_header));
					memcpy_s(_send_buffer.data() + begin_pos + sizeof(rtp_tcp_head) + sizeof(rtp_header), pack_data_len, pSrc + hisi_len, pack_data_len);

					pSrc += phead->AudioHead.PackLen;
					begin_pos += sizeof(rtp_tcp_head) + sizeof(rtp_header) + pack_data_len;
				}

#else
				// maybe 1rs_head+n*audio
				unsigned int pack_count = (bv.size() - sizeof(RSFrameHead) + phead->AudioHead.PackLen - 1) / phead->AudioHead.PackLen;
				if (bv.size() - sizeof(RSFrameHead) != phead->AudioHead.PackLen * pack_count)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% size err: pack_count=%3%, bv=%4%, hl=%5%",
						_dbg.channel, _dbg.stream_type, pack_count, bv.size(), phead->AudioHead.PackLen);

					HL_CALL_STACK_FRAME("before reader read(onread)");
					_reader.read(std::bind(&talkback_handler::on_read_data, shared_from_this(), std::placeholders::_1));
					HL_CALL_STACK_FRAME("after reader read(onread)");
					return;
				}

				unsigned int hisi_len = 0;
				// check hisihead
				hisi_audio_head* hisih_p = (hisi_audio_head*)((char*)bv.data() + sizeof(RSFrameHead)); // 00 01 len>>1
				if (hisih_p->hd == 256 && hisih_p->len == (phead->AudioHead.PackLen - sizeof(hisi_audio_head)) >> 1)
					hisi_len = 4;

				unsigned int body_len = bv.size() - sizeof(RSFrameHead) - hisi_len * pack_count;
				_tcp_rtp_pack.head_tcp.length_n(sizeof(rtp_header) + body_len);
				_tcp_rtp_pack.head_rtp.seq_n(_seq++);
				_tcp_rtp_pack.head_rtp.ts_n(phead->Pts * 8 / 1000);
				_tcp_rtp_pack.head_rtp.pt = (pt==-1?_pt:pt);//8; //g711a(ʵ�����ݵĸ�ʽд���ˣ��޷�����sdp���ṩ��)
				_tcp_rtp_pack.head_rtp.ssrc_n(_message_handler.get_talk_stream_info().ssrc);

				_send_buffer.resize(sizeof(rtp_tcp_head) + sizeof(rtp_header) + body_len);
				memcpy_s(_send_buffer.data(), sizeof(rtp_tcp_head), &_tcp_rtp_pack.head_tcp, sizeof(rtp_tcp_head));
				memcpy_s(_send_buffer.data() + sizeof(rtp_tcp_head), sizeof(rtp_header), &_tcp_rtp_pack.head_rtp, sizeof(rtp_header));

				char* pSrc = (char*)phead + sizeof(RSFrameHead);
				char* pDst = (char*)_send_buffer.data() + sizeof(rtp_tcp_head) + sizeof(rtp_header);

#ifdef DBG
				RTSP_CLIENT_DBG("chn%1%-stream%2% pack_count=%3%, body_len=%6%, bv=%4%, hl=%5%",
					_dbg.channel, _dbg.stream_type, pack_count, bv.size(), phead->AudioHead.PackLen, body_len);
#endif

				for (unsigned int i = 0; i < pack_count; i++)
				{
					memcpy_s(pDst, body_len, pSrc + hisi_len, phead->AudioHead.PackLen - hisi_len);
					pSrc += phead->AudioHead.PackLen;
					pDst += phead->AudioHead.PackLen - hisi_len;
					body_len -= (phead->AudioHead.PackLen - hisi_len);
				}
#endif

#ifdef DBG
				RTSP_CLIENT_DBG("chn%1%-stream%2% send audio%3%, %4%", _dbg.channel, _dbg.stream_type, _send_buffer.size(), bv.size());
#endif
				HL_CALL_STACK_FRAME("before send");
				_conn->send(boost::asio::buffer(_send_buffer.data(), _send_buffer.size()),
					HL_STRAND_BIND(&talkback_handler::on_send_audio, shared_from_this(), std::placeholders::_1));  
				HL_CALL_STACK_FRAME("after reader start");
			}

			void on_send_audio(const boost::system::error_code& error)
			{
				if (_dead)
					return;

				if (error)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% error_code:%3%", _dbg.channel, _dbg.stream_type, error.message());
					if (_cb)
						_cb(client::SEND_ERR);

					stop();
					return;
				}

				if (_talk_only)
				{
					_talk_only_data_buffer.pop_front();
					_sending = false;

					deque_data_handle();
				}
				else
				{
					HL_CALL_STACK_FRAME("before send data");
					_reader.read(std::bind(&talkback_handler::on_read_data, shared_from_this(), std::placeholders::_1));
					HL_CALL_STACK_FRAME("after send data");
				}
			}

			void on_timeout()
			{
				if (_dead)
					return;

				if (_status >= talk_status::PLAY)
					return;

				RTSP_CLIENT_DBG("chn%1%-stream%2% connect timeout", (int)_dbg.channel, (int)_dbg.stream_type);
				stop(true);
				return;
			}


#include <boost/asio/yield.hpp>	
			void go()
			{
				if (_dead)
					return;

				reenter(this)
				{
					yield init_connect();
					_status = talk_status::CONNECT;

					yield send_request(OPTIONS);
					if (_message_handler.check(OPTIONS) == NEED_AUTH)
					{
						yield send_request(OPTIONS, true);
						if (_message_handler.check(OPTIONS) == NEED_AUTH)
						{
							stop(true);
							return;
						}
					}
					if (_message_handler.check(OPTIONS) != SUCC)
					{
						stop(true);
						return;
					}
					_status = talk_status::OPTION;

					yield send_request(DESCRIBE_TALK);
					if (_message_handler.check(DESCRIBE_TALK) == NEED_AUTH)
					{
						yield send_request(DESCRIBE_TALK, true);
					}

					if (_message_handler.check(DESCRIBE_TALK) != SUCC)
					{
						if (_message_handler.check(DESCRIBE_TALK) == NO_TALK)
							RTSP_CLIENT_DBG("chn%1%-stream%2% Talk Unsupported", (int)_dbg.channel, (int)_dbg.stream_type);
						else
							RTSP_CLIENT_DBG("chn%1%-stream%2% talkback describe reponse error", (int)_dbg.channel, (int)_dbg.stream_type);
						stop(true);
						return;
					}

					_status = talk_status::DESCRIB;
					yield send_request(SETUP_TALK);
					if (_message_handler.check(SETUP_TALK) != SUCC)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% talkback setup reponse error", (int)_dbg.channel, (int)_dbg.stream_type);
						stop(true);
						return;
					}

					_status = talk_status::SETUP;
					yield send_request(PLAY_TALK);
					if (_message_handler.check(PLAY_TALK) != SUCC)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% talkback play reponse error", (int)_dbg.channel, (int)_dbg.stream_type);
						stop(true);
						return;
					}

					RTSP_CLIENT_DBG("chn%1%-stream%2% talkback conn okkk", _dbg.channel, _dbg.stream_type);

					_status = talk_status::PLAY;
					HL_CALL_STACK_FRAME("before start ok cb");
					if (_cb)
						_cb(client::START_OK);
					HL_CALL_STACK_FRAME("after start ok cb");

				//	if (_conn_param.heartb == client::heartbeat_type::RTSP)
						setup_heart_timer();
					/*else
						set_up_rtcp();*/

					if (_talk_only)
						deque_data_handle();
					else
					start_buffer_read();
				}
			
			}
#include <boost/asio/unyield.hpp>

			void setup_heart_timer(bool start_only = true)
			{
				if (_dead)
					return;

				if (!start_only)
				{
					if (_message_handler.get_keepalive_type() == SETPARAMETER)
						send_request(SET_PARAMETER_TALK, false);
					else if (_message_handler.get_keepalive_type() == GETPARAMETER)
						send_request(GET_PARAMETER_TALK, false);
					else
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% no set_parameter, no get_parameter!!!!!", _dbg.channel, _dbg.stream_type);
						return;
					}
				}
				if (start_only)
					RTSP_CLIENT_DBG("chn%1%-stream%2%  timeout:%3% seconds", _dbg.channel, _dbg.stream_type, _message_handler.get_stream_info().timeout);
				unsigned int timeout = (_message_handler.get_stream_info().timeout) / 3;
				timeout = timeout > 10 ? timeout : 11; // _conn timeout at 10s
				_timer.expires_after(std::chrono::seconds(timeout));
				_timer.async_wait(HL_STRAND_BIND(&talkback_handler::setup_heart_timer, shared_from_this(), false));
			}

			/*void set_up_rtcp(bool start_only = true)
			{
				if (_dead)
					return;

				if (!start_only)
					send_rtcp(true);

				_rtcp_timer.expires_after(std::chrono::seconds(5));
				_rtcp_timer.async_wait(HL_STRAND_BIND(&process::set_up_rtcp, shared_from_this(), false));
			}

			void send_rtcp(bool is_video)
			{
				_stream_handler.get_rtcp_content(_rtcp_buffer, is_video);
				_conn->send(boost::asio::buffer(_rtcp_buffer.data(), _rtcp_buffer.size()), HL_STRAND_BIND(&process::on_send_request, shared_from_this(), METHOD_TYPE_MAX, std::placeholders::_1, is_video));
			}*/


		public:
			talkback_handler(const dbg_info& dbg, const client::connect_param param, const client::talkback_cb_type& cb)
				: _dead(false), _message_handler(param, dbg), _status(talk_status::INIT), _seq(_tcp_rtp_pack.head_rtp.seq_h()), 
				_timer(get_strand()), _dbg(dbg), _conn_param(param), _cb(cb)
			{
			}

#ifdef DBG
			~talkback_handler()
			{
				RTSP_CLIENT_DBG("chn%1%-stream%2% ~talkback_handler", (int)_dbg.channel, (int)_dbg.stream_type);
			}
#endif

			void start()
			{
				HL_STRAND_ENSURE(&talkback_handler::start, shared_from_this());
				
				if (_conn)
					return;

				_conn = boost::make_shared<connection>(_dbg, client::OVER_TCP, HL_STRAND_BIND(&talkback_handler::on_timeout, shared_from_this()));	
				go();
			}

			void stop(bool conn_err = false)
			{
				HL_STRAND_ENSURE(&talkback_handler::stop, shared_from_this(), conn_err);
				
				if (_dead)
					return;

				static const char* str_status[] = { "init", "conn", "option", "desc","setup", "play", "read" };
				RTSP_CLIENT_DBG("chn%1%-stream%2% %5% talk_stop(%3%):%4%", _dbg.channel, _dbg.stream_type, conn_err? "err":"out", 
					str_status[(int)_status], (_talk_only ? "~~talkonly~~" : ""));

				_dead = true;
				if (conn_err && _cb)
					_cb(client::START_ERR);

				_cb = NULL;
				if (_conn)
				{	
					HL_CALL_STACK_FRAME("before conn close");
					_conn->stop();
					_conn.reset();
					HL_CALL_STACK_FRAME("after conn close");
				}

				HL_CALL_STACK_FRAME("before reader stop");
				_reader.stop();
				HL_CALL_STACK_FRAME("after reader stop");

				_talk_only_data_buffer.clear();

				RTSP_CLIENT_DBG("chn%1%-stream%2% stop 1111", _dbg.channel, _dbg.stream_type);
			}

			void set_talk_only(bool b)
			{
				_talk_only = b;
			}

			void set_rtp_type(unsigned char t)
			{
				_pt = t;
				RTSP_CLIENT_DBG("chn%1%-stream%2% set pt=%3%", _dbg.channel, _dbg.stream_type, (int)_pt);
			}

			void send(const hl::shared_buffer& data, int pt)
			{
				HL_STRAND_ENSURE(&talkback_handler::send, shared_from_this(), data, pt);

				hl::shared_buffer sb(data);
				_talk_only_data_buffer.emplace_back(sb, pt);
				deque_data_handle();
			}

			std::vector<client::rtpmap> get_rtpmaps()
			{
				return _message_handler.get_talk_stream_info().rtpmaps;
			}
		};
		typedef boost::shared_ptr<talkback_handler> talkback_handler_ptr;


		class process : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<process>
		{
			bool _dead;
			conn_ptr _conn;
			message_handler _message_handler;
			stream_handler _stream_handler;
			boost::asio::steady_timer _timer;
			boost::asio::steady_timer _rtcp_timer;
			std::vector<char> _rtcp_buffer;
			hl::buffer_view _recv_data;
			boost::shared_ptr<std::vector<char> > _recv_buffer;
			std::vector<hl::buffer_view> _frame_data;
			unsigned int _max_frame_size;
			state_flags _state_flags;
			talkback_handler_ptr _talk;

			client::connect_param _conn_param;
			client::connect_param_talk _param_talk;
			bool _talk_only{ false };
			report_cb_type _report_cb;
			client::state_cb_type _state_cb;
			client::stream_info_cb_type _stream_info_cb;
			bool _report_has_audio{false};
			customization_ _custom;

			dbg_info _dbg;
			unsigned int _dbg_heartbeats;
			running_status _dbg_cur_status;
			unsigned long _dbg_recv_len;
			unsigned int _dbg_frame_num;

			enum{ _MAX_BUFFER_SIZE = 1024*1024*2};

			void init_connect()
			{
				cb_adaptor<BOOST_TYPEOF(HL_STRAND_BIND(&process::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2)) > a(HL_STRAND_BIND(&process::on_connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				_conn->connect(_conn_param.host, _conn_param.port, _conn_param.uri, a);
			}

			void on_connect(const boost::system::error_code& error_code, bool endpoint_empty = false)
			{
				if (_dead)
					return;

				if (error_code || endpoint_empty)
				{
					if (error_code)
						RTSP_CLIENT_DBG("chn%1%-stream%2% error_code:%3%", _dbg.channel, _dbg.stream_type, error_code.message());
					else
						RTSP_CLIENT_DBG("chn%1%-stream%2% connect error(http) or endpoints is empty(tcp) ", _dbg.channel, _dbg.stream_type);

					close(NETWORK_ERR);
					return;
				}

				_recv_buffer = boost::make_shared<std::vector<char> >();
				_recv_buffer->resize(200 * 1024);
				go();
			}

			void send_request(method_type type, bool auth = false, unsigned int recv_pos = 0)
			{
				_message_handler.send_request(type, _conn, HL_STRAND_BIND(&process::on_send_request, shared_from_this(), type, std::placeholders::_1, false), auth);
			}

			void on_send_request(method_type type, const boost::system::error_code& error_code, bool flag = false)
			{
				if (_dead)
					return;

				if (error_code)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% error_code:%3%", _dbg.channel, _dbg.stream_type, error_code.message());
					close(MSG_SEND_ERR);
					return;
				}

				if (PLAY == type)
					_dbg_cur_status = SENTPLAY;

				if (GET_PARAMETER == type || SET_PARAMETER == type)
				{
					_dbg_heartbeats++;
						return;
				}

				if (_conn_param.heartb == client::heartbeat_type::RTCP && METHOD_TYPE_MAX == type)
				{
					_dbg_heartbeats++;
					if (flag && (_conn_param.audio_flag && _message_handler.has_audio())) // flag==video
						send_rtcp(false);
					else
						set_rtcp_timer();
					return;
				}

				HL_CALL_STACK_FRAME("receive data");
				receive();
			}

			void receive(unsigned int recv_pos = 0)
			{
				if (recv_pos == _recv_buffer->size())
				{
					if (_recv_buffer->size() == _MAX_BUFFER_SIZE)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% The received data has reached the maximum buffer value-%3%", _dbg.channel, _dbg.stream_type, _MAX_BUFFER_SIZE);
						close(BUFFER_USEUP);
						return;
					}
					else if (_recv_buffer->size() <= (_MAX_BUFFER_SIZE) / 2)
						_recv_buffer->resize(_recv_buffer->size() * 2);
					else
						_recv_buffer->resize(_MAX_BUFFER_SIZE);

					_state_flags.buffer_extended = true;
				}
				else if (_max_frame_size)
				{
					_recv_buffer->resize(_max_frame_size);
					_recv_buffer->shrink_to_fit();
					_max_frame_size = 0;
				}

				_conn->receive(boost::asio::buffer(_recv_buffer->data() + recv_pos, _recv_buffer->size() - recv_pos),
					HL_STRAND_BIND(&process::on_recv, shared_from_this(), std::placeholders::_1, std::placeholders::_2, recv_pos));
			}

			void on_recv(const boost::system::error_code& error_code, size_t bytes_transferred, unsigned int recv_pos = 0)
			{
				if (_dead)
					return;

				if (error_code)
				{
					HL_CALL_STACK_FRAME("on_recv err");
					RTSP_CLIENT_DBG("chn%1%-stream%2% error_code:%3%", _dbg.channel, _dbg.stream_type, error_code.message());
					close(NETWORK_ERR);
					return;
				}

				recv_pos += bytes_transferred;
				HL_CALL_STACK_FRAME("before rtsp msg");
				if (_dbg_cur_status < STREAMING && _dbg_cur_status != SENTPLAY)
				{
					if (recv_pos >= _recv_buffer->size())
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% rtsp response content error", _dbg.channel, _dbg.stream_type);
						close(RESPONSE_CONTENT_ERR);
						return;
					}

					if (strncmp("RTSP", _recv_buffer->data(), 4))
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% wrong  rtsp response", _dbg.channel, _dbg.stream_type);
						close(MSG_PARSE_ERR);
						return;
					}

					*(_recv_buffer->data() + recv_pos) = '\0';
					char* pbody = strstr(_recv_buffer->data(), "\r\n\r\n");
					if (!pbody)
					{
						receive(recv_pos);
						return;
					}

					if (char* cl = strstr(_recv_buffer->data(), "Content-Length:"))
					{
						unsigned int body_len = 0;
						sscanf_s(cl, "%*[^0-9]%i", &body_len);
						if ((recv_pos - (pbody - _recv_buffer->data() + sizeof("\r\n\r\n") - 1)) < body_len)
						{
							receive(recv_pos);
							return;
						}
					}

					HL_CALL_STACK_FRAME("before msg parse");

#ifdef DBG
					RTSP_CLIENT_DBG("chn%1%-stream%2%, recv:%3%", _dbg.channel, _dbg.stream_type, _recv_buffer->data());
#endif
					int ret = _message_handler.parse(hl::buffer_view(_recv_buffer->data(), recv_pos));
					if (ret < 0)
					{
						close(MSG_PARSE_ERR);
						return;
					}

					if (!_message_handler.is_cur_cseq())
					{
						close(CSEQ_ERR);
						return;
					}

					HL_CALL_STACK_FRAME("after msg parse");

					go(ret);
					return;
				}
				else if (_dbg_cur_status == SENTPLAY)
					_dbg_cur_status = STREAMING;
				HL_CALL_STACK_FRAME("after rtsp msg");

				_dbg_recv_len += bytes_transferred;
				_recv_data = hl::buffer_view(_recv_buffer->data(), recv_pos);
				go(recv_pos);
			}

#ifdef DBG_FROM_FILE
			void receive_from_file(unsigned int recv_pos = 0)
			{
				if (recv_pos == _recv_buffer->size())
				{
					if (_recv_buffer->size() == _MAX_BUFFER_SIZE)
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% The received data has reached the maximum buffer value-%3%", _dbg.channel, _dbg.stream_type, _MAX_BUFFER_SIZE);
						close(BUFFER_USEUP);
						return;
					}
					else if (_recv_buffer->size() <= (_MAX_BUFFER_SIZE) / 2)
						_recv_buffer->resize(_recv_buffer->size() * 2);
					else
						_recv_buffer->resize(_MAX_BUFFER_SIZE);

					_state_flags.buffer_extended = true;
				}
				else if (_max_frame_size)
				{
					_recv_buffer->resize(_max_frame_size);
					_recv_buffer->shrink_to_fit();
					_max_frame_size = 0;
				}

				static bool stop = false;
				if (!stop)
				{
					FILE* f = fopen("stream.data", "rb");
					if (f == NULL)
					{
						RTSP_CLIENT_DBG("open file failed");
						return;
					}

					static int read_file_pos = 0;
					int s_ret = fseek(f, read_file_pos, SEEK_SET);
					if (s_ret != 0)
						printf("\033[32m  seek err \033[0m\n");


					int bytes_transferred = fread(_recv_buffer->data() + recv_pos, 1, _recv_buffer->size() - recv_pos, f);
					if (bytes_transferred == 0)
					{
						printf("\033[32m  fwrite chnfilename  ERR TEST\033[0m\n");
						stop = true;
					}

					read_file_pos += bytes_transferred;
					recv_pos += bytes_transferred;
					_dbg_recv_len += bytes_transferred;
					_recv_data = hl::buffer_view(_recv_buffer->data(), recv_pos);
					go(recv_pos);
				}

				
			}
#endif

			int parse_stream()
			{
				HL_CALL_STACK_FRAME("parse_stream start");

				int pos = _stream_handler.parse(_recv_data, _frame_data, _state_flags, _message_handler.video_type());
				HL_CALL_STACK_FRAME("parse_stream end");
				if (pos < 0)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% data parse error, ret=%3%", _dbg.channel, _dbg.stream_type, pos);
					close(STREAM_DATA_PARSE_ERR);
				}
				/*else
				{
					go(pos);
				}*/

				return pos;
			}

			void setup_heart_timer(unsigned int recv_pos, bool start_only = true)
			{
				if (_dead)
					return;

				if (!start_only)
				{
					if (_message_handler.get_keepalive_type() == SETPARAMETER)
						send_request(SET_PARAMETER, false, recv_pos);
					else if (_message_handler.get_keepalive_type() == GETPARAMETER)
						send_request(GET_PARAMETER, false, recv_pos);
					else
					{
						RTSP_CLIENT_DBG("chn%1%-stream%2% no set_parameter, no get_parameter!!!!!", _dbg.channel, _dbg.stream_type);
						return;
					}
				}
				if(start_only)
					RTSP_CLIENT_DBG("chn%1%-stream%2%  timeout:%3% seconds", _dbg.channel, _dbg.stream_type, _message_handler.get_stream_info().timeout);
				unsigned int timeout = (_message_handler.get_stream_info().timeout) / 3;
				timeout = timeout>10 ? timeout : 11; // _conn timeout at 10s
				_timer.expires_after(std::chrono::seconds(timeout));
				_timer.async_wait(HL_STRAND_BIND(&process::setup_heart_timer, shared_from_this(), recv_pos, false));
			}
			
			void set_up_rtcp()
			{
				if (_dead)
					return;

			//	if (!start_only)
					send_rtcp(true);

				// set_up_rtcp--send_rtcp--on_send_request--[send_rtcp_audio--on_send_request]--set_rtcp_timer--set_up_rtcp
			}

			void set_rtcp_timer()
			{
				_rtcp_timer.expires_after(std::chrono::seconds(5));
				_rtcp_timer.async_wait(HL_STRAND_BIND(&process::set_up_rtcp, shared_from_this()));
			}

			void send_rtcp(bool is_video)
			{
				_stream_handler.get_rtcp_content(_rtcp_buffer, is_video);
				_conn->send(boost::asio::buffer(_rtcp_buffer.data(), _rtcp_buffer.size()), HL_STRAND_BIND(&process::on_send_request, shared_from_this(), METHOD_TYPE_MAX, std::placeholders::_1, is_video));
			}

			void build_video_info(client::stream_param& param)
			{
				_stream_handler.get_video_dimensions(param.width, param.height);
				param.encode = _message_handler.get_stream_info().video.type;
			}

			void send_stream_info(unsigned int recv_pos = 0)
			{
				HL_CALL_STACK_FRAME("before send_stream_info");

				if (!_stream_info_cb)
				{
					go(recv_pos);
					HL_CALL_STACK_FRAME("after send_stream_info1");
					return;
				}

				client::stream_param param;
				build_video_info(param);

				HL_CALL_STACK_FRAME("report stream_info");
				_stream_info_cb(param);

				_state_flags.new_stream_info = false;
				go(recv_pos);

				HL_CALL_STACK_FRAME("after send_stream_info");
			}

			void report_audio()
			{
				HL_CALL_STACK_FRAME("before report_audio");
				if (!_stream_info_cb)
					return;

				client::stream_param param;
				param.type = client::stream_param::report_type::HAS_AUDIO;
				param.has_audio = 1;
				HL_CALL_STACK_FRAME("call report_audio");
				_stream_info_cb(param);

				_report_has_audio = true;
				HL_CALL_STACK_FRAME("after report_audio");
			}

			void write_buffer()
			{
				HL_CALL_STACK_FRAME("write_buffer start");

				RSFrameHead* pstHeadInfo = (RSFrameHead*)_frame_data.begin()->data();
				pstHeadInfo->Channel = _conn_param.channel;
				pstHeadInfo->StreamType = _conn_param.stream_type;
				if (pstHeadInfo->FrameType != 'A')
				{
					pstHeadInfo->VideoHead.FrameRate = _conn_param.frame_rate;
					if (_conn_param.fisheye_flag || pstHeadInfo->VideoHead.Height == pstHeadInfo->VideoHead.Width)
						pstHeadInfo->VideoHead.bFishEye = 1;

					if (_conn_param.refFrame_flag)
						pstHeadInfo->VideoHead.bRefFrame = 1;
				}
				
				if (pstHeadInfo->FrameType == 'A')
				{
					// �����Խ�
					if (_talk)
					{
						if (_conn_param.write_cb_talk)
							_conn_param.write_cb_talk(_frame_data);
						else if (_conn_param.p_write_id_talk)
							_conn_param.p_write_id_talk->write(_frame_data.data(), _frame_data.size());
					}

					// ���Խ�
					if (_talk_only && _param_talk.write_cb)
						_param_talk.write_cb(_frame_data);

					// �ϱ��Ƿ����֧����Ƶ(��Щipc onvif��ȡ�Ĳ�׼)
					if (pstHeadInfo->FrameType == 'A' && !_report_has_audio)
						report_audio();
				}
				

				if (pstHeadInfo->FrameType == 'A' && !_report_has_audio)
					report_audio();				

				if (_conn_param.write_cb)
					_conn_param.write_cb(_frame_data);
				else if (_conn_param.p_write_id)
					_conn_param.p_write_id->write(_frame_data.data(), _frame_data.size());

				HL_CALL_STACK_FRAME("write_buffer end");
			}

			void set_frame_flags()
			{
				HL_CALL_STACK_FRAME("set_frame_flags start");

				if (_state_flags.buffer_extended)
				{
					_max_frame_size = _stream_handler.get_parse_pos();
					_state_flags.buffer_extended = false;
				}
			
				_state_flags.new_frame = true;
				_frame_data.clear();

				_dbg_frame_num++;
				
				HL_CALL_STACK_FRAME("set_frame_flags end");
			}

			void on_talkonly_ret(client::talkback_result_type t)
			{
				HL_CALL_STACK_FRAME("on_talkonly_ret start");

				if (_dead)
					return;

				switch (t)
				{
				case client::START_OK:

					if (_param_talk.audio_info_cb)
					{
						HL_CALL_STACK_FRAME("audio_info_cb start");
						_param_talk.audio_info_cb(_talk->get_rtpmaps());
						HL_CALL_STACK_FRAME("audio_info_cb end");
					}

					if (_param_talk.report_cb)
					{
						HL_CALL_STACK_FRAME("report_cb start");
						_param_talk.report_cb(client::connect_state_talk::RTSP_CONNECT_SUCC_SEND);
						HL_CALL_STACK_FRAME("report_cb end");
					}						

					//_stream_handler.set_talk_only(true);
					break;
				case client::START_ERR:
				case client::SEND_ERR:
					RTSP_CLIENT_DBG("chn%1%-stream%2% talkonly link error, close.", _dbg.channel, _dbg.stream_type);
					close(NETWORK_ERR);
					break;
				default:
					break;
				}

				HL_CALL_STACK_FRAME("on_talkonly_ret end");
			}

#include <boost/asio/yield.hpp>
			void go(unsigned int recv_pos = 0)
			{
				if (_dead)
					return;

				response_check_result result;
				int parse_pos = 0;
				reenter(this)
				{
#ifdef DBG_FROM_FILE
					_recv_buffer = boost::make_shared<std::vector<char> >();
					_recv_buffer->resize(200 * 1024);

					for (;;)
					{
						yield receive_from_file(recv_pos);

						for (;;)
						{
							parse_pos = parse_stream();
							if (parse_pos < 0)
							{
								RTSP_CLIENT_DBG("chn%1%-stream%2% parse err return", _dbg.channel, _dbg.stream_type);
								return;
							}
							recv_pos = parse_pos;

							if (!_frame_data.size())
							{
								_state_flags.new_frame = false;
								break;
							}

							if (_state_flags.new_stream_info)
							{
								yield send_stream_info();
							}

							write_buffer();
							set_frame_flags();
						}
					}
#endif


					yield init_connect();
					_dbg_cur_status = CONNECTED;

					yield send_request(OPTIONS);
					if (_message_handler.check(OPTIONS) == NEED_AUTH)
					{
						yield send_request(OPTIONS, true);
						if (_message_handler.check(OPTIONS) == NEED_AUTH)
						{
							close(USER_OR_PSWD_ERR);
							return;
						}
					}
					if (_message_handler.check(OPTIONS) != SUCC)
					{
						close(RESPONSE_CONTENT_ERR);
						return;
					}
					_dbg_cur_status = OPTIONOK;

					yield send_request(DESCRIBE);
					if (_message_handler.check(DESCRIBE) == NEED_AUTH)
					{
						yield send_request(DESCRIBE, true);
						if (_message_handler.check(DESCRIBE) == NEED_AUTH)
						{
							close(USER_OR_PSWD_ERR);
							return;
						}
					}

					result = _message_handler.check(DESCRIBE);
					if (result != SUCC)
					{
						if (result != NO_TALK)
						{
							close(RESPONSE_CONTENT_ERR);
							return;
						}

						yield send_request(DESCRIBE);
						if (_message_handler.check(DESCRIBE) != SUCC)
						{
							close(RESPONSE_CONTENT_ERR);
							return;
						}
					}
					_dbg_cur_status = DESCRIBEOK;

					if (!_talk_only)
					{
						yield send_request(SETUP_VIDEO);
						if (_message_handler.check(SETUP_VIDEO) != SUCC)
						{
							close(RESPONSE_CONTENT_ERR);
							return;
						}
						_dbg_cur_status = SETUPVIDEOOK;
					}

					if (_conn_param.audio_flag && _message_handler.has_audio())
					{
						yield send_request(SETUP_AUDIO);
						if (_message_handler.check(SETUP_AUDIO) != SUCC)
						{
							close(RESPONSE_CONTENT_ERR);
							return;
						}
					}
					_dbg_cur_status = SETUPAUDIOOK;

					yield send_request(PLAY);
					if (_dbg_cur_status != STREAMING && _message_handler.check(PLAY) != SUCC)
					{
						close(RESPONSE_CONTENT_ERR);
						return;
					}
					_dbg_cur_status = STREAMING;

					if (_conn_param.heartb == client::heartbeat_type::RTSP)
					setup_heart_timer(recv_pos);
					else
						set_rtcp_timer(); // set_up_rtcp();
					_dbg_cur_status = HEARTBEATSTARTED;

					if (_state_cb)
					{
						HL_CALL_STACK_FRAME("report state(succ)");
						_state_cb(client::RTSP_CONNECT_SUCC);
					}
						
					RTSP_CLIENT_DBG("chn%1%-stream%2% connect succ", _dbg.channel, _dbg.stream_type);

					if (_talk_only)
					{
						talk_start(HL_STRAND_BIND(&process::on_talkonly_ret, shared_from_this(), std::placeholders::_1));
					}

					_stream_handler.set_stream_info(_message_handler.get_stream_info());
					yield send_stream_info(recv_pos);

					for (;;)
					{
						yield receive(recv_pos);

						for (;;)
						{
							parse_pos = parse_stream();
							if (parse_pos < 0)
							{
								RTSP_CLIENT_DBG("chn%1%-stream%2% parse err return", _dbg.channel, _dbg.stream_type);
								return;
							}
							recv_pos = parse_pos;

							if (!_frame_data.size())
							{
								_state_flags.new_frame = false;
								break;
							}

							if (_state_flags.new_stream_info)
							{
								yield send_stream_info();
							}

							write_buffer();
							set_frame_flags();
						}
					}
				}
			} // go
#include <boost/asio/unyield.hpp>

			void close(error_type err = ERROR_TYPE_MAX)
			{
				if (_dead)
					return;
				_dead = true;

				static const char* str_status[] = {"init", "conn", "opt", "desc","setupv", "setupa", "sentplay", "streaming", "heartb"};
				static const char* str_err[] = {"send", "msgparse", "stmparse", "neterr", "timeout", "cseq", "response", "usrpsw", "bfuseup", "outside"};

				std::string ip(_conn_param.host, _conn_param.host.find(".", _conn_param.host.find(".") + 1) + 1);
				RTSP_CLIENT_DBG("chn%1%-stream%2% %10% process-close:%3%, status:%4%, err:%5%, recvlen:%6%, frame_num:%7%, heartbeat:%8%, interval:%9%", 
					_dbg.channel, _dbg.stream_type, ip, 
					str_status[_dbg_cur_status], str_err[err], _dbg_recv_len, 
					_dbg_frame_num, _dbg_heartbeats, ((_message_handler.get_stream_info().timeout) / 3 ? (_message_handler.get_stream_info().timeout) / 3 : 20), 
					(_talk_only ? "~~talkonly~~" : ""));

				if (err < ERROR_TYPE_MAX)
				{
					HL_CALL_STACK_FRAME("close report");

					if (_report_cb)
						_report_cb(err);


					if (_state_cb)
					{
						HL_CALL_STACK_FRAME("report state(error)");
						if (err == USER_OR_PSWD_ERR)
							_state_cb(client::RTSP_CONNECT_ERR_PSWD);
						else if (_custom.has(client::customization::reconnect_1s) && err == STREAM_DATA_PARSE_ERR)
							RTSP_CLIENT_DBG("chn%1%-stream%2% STREAM_DATA_PARSE_ERR drop cb", _dbg.channel, _dbg.stream_type);
						else
							_state_cb(client::RTSP_CONNECT_ERR);
					}

					if (_talk_only && _param_talk.report_cb)
					{
						HL_CALL_STACK_FRAME("report state_talkonly(error)");
						
						if (err == USER_OR_PSWD_ERR)
							_param_talk.report_cb(client::connect_state_talk::RTSP_CONNECT_ERR_PSWD);
						else
						{
							RTSP_CLIENT_DBG("chn%1%-stream%2% call connect_state_talk::RTSP_CONNECT_ERR_NET ", _dbg.channel, _dbg.stream_type);
							_param_talk.report_cb(client::connect_state_talk::RTSP_CONNECT_ERR_NET);
						}
					}						
				}

				HL_CALL_STACK_FRAME("close internal s");
				if (_conn)
				{
					_conn->stop();
					_conn.reset();
				}

				if (_talk)
				{
					_talk->stop();
				}
				
				HL_CALL_STACK_FRAME("close internal e");
				_timer.cancel();
				_report_cb = NULL;
				_state_cb = NULL;
				_stream_info_cb = NULL;
			} // close

		public:
			process(const client::connect_param& param, const dbg_info& dbg, const report_cb_type& cb) : _dead(false), 
				_message_handler(param, dbg), _stream_handler(param, dbg), _timer(get_strand()), _rtcp_timer(get_strand()),_max_frame_size(0),
				_conn_param(param), _report_cb(cb), _state_cb(param.state_cb), _stream_info_cb(param.stream_info_cb), _custom(param.custom),
				_dbg(dbg), _dbg_heartbeats(0), _dbg_cur_status(INIT), _dbg_recv_len(0), _dbg_frame_num(0)
			{
			}

#ifdef DBG
			~process()
			{
				RTSP_CLIENT_DBG("chn%1%-stream%2% ~process", _dbg.channel, _dbg.stream_type);
			}
#endif

			void start()
			{
				HL_STRAND_ENSURE(&process::start, shared_from_this());

				_conn = boost::make_shared<connection>(_dbg, _conn_param.trans_mode, HL_STRAND_BIND(&process::close, shared_from_this(), NETWORK_TIMEOUT));
				go();
			}

			void stop()
			{
				HL_STRAND_ENSURE(&process::stop, shared_from_this());

				close();
			}

			void talk_start(const client::talkback_cb_type& cb)
			{
				HL_STRAND_ENSURE(&process::talk_start, shared_from_this(), cb);

				if (_talk)
				{
					_talk->stop();
				}

				_talk = boost::make_shared<talkback_handler>(_dbg, _conn_param, cb);
				if (_talk_only)
				{
					_talk->set_talk_only(true);
					_talk->set_rtp_type(_param_talk.rtp_type);
				}
				_talk->start();
			}

			void talk_stop()
			{
				HL_STRAND_ENSURE(&process::talk_stop, shared_from_this());

				if (_talk)
				{
					_talk->stop();
					_talk.reset();
				}
			}

			void set_talk_param(const client::connect_param_talk& param)
			{
				HL_STRAND_ENSURE(&process::set_talk_param, shared_from_this(), param);

				_talk_only = true;
				_param_talk = param;
			}

			void talk_send(const hl::shared_buffer& data, int pt)
			{
				HL_STRAND_ENSURE(&process::talk_send, shared_from_this(), data, pt);

				if (_talk)
				{
					_talk->send(data, pt);
				}
			}
		}; // process
		typedef boost::shared_ptr<process> conn_process_ptr;

		///////////////////////////////end of internal classes/////////////////////////////////////////////


		class client_impl : public hl::strand::cpu, public boost::enable_shared_from_this<client_impl>
		{
			bool _dead;
			conn_process_ptr _process;
			client::connect_param _param;
			client::connect_param_talk _param_talk;
			bool _talk_only{ false };
			boost::asio::steady_timer _timer;
			customization_ _custom;
			dbg_info _dbg;

			void on_report(error_type type)
			{
				if (_dead)
					return;

				if (_talk_only)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% talkonly error, connect close", _dbg.channel, _dbg.stream_type);
					close();
					return; // �ϲ�ͳһ��������
				}
				
				unsigned int retry_t = 5;
				switch (type)
				{
				case USER_OR_PSWD_ERR:
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% username or password error, connect close", _dbg.channel, _dbg.stream_type);
					close();
					return;
				}
				case ERROR_TYPE_MAX:
				{
					close();
					return;
				}
				case STREAM_DATA_PARSE_ERR:
				{
					if (_custom.has(client::customization::reconnect_1s))
					{
						retry_t = 1;
						RTSP_CLIENT_DBG("chn%1%-stream%2% stream parse error, reconnect after 1s...", _dbg.channel, _dbg.stream_type);
						break;
					}
				}
				case MSG_PARSE_ERR:
				case RESPONSE_CONTENT_ERR:
				case MSG_SEND_ERR:
				case NETWORK_ERR:
				case NETWORK_TIMEOUT:
				case CSEQ_ERR:
				case BUFFER_USEUP:
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% Link error, reconnect after 5s...", _dbg.channel, _dbg.stream_type);
					break;
				}

				default:
				{
					break;
				}
				}

				_process->stop();
				_process.reset();
				if (_param.trans_mode == client::OVER_HTTP || _param.trans_mode == client::OVER_HTTPS)
				{
					RTSP_CLIENT_DBG("chn%1%-stream%2% wrong over http, try to connect over tcp", _dbg.channel, _dbg.stream_type);
					_param.trans_mode = client::OVER_TCP;
					_param.port = "554";
				}			


				_timer.expires_after(std::chrono::seconds(retry_t));
				_timer.async_wait(HL_STRAND_BIND(&client_impl::on_timer, shared_from_this()));
			}

			void on_timer()
			{
				if (_dead)
					return;

				init_connect();
			}

			void init_connect()
			{
				static const char* str_trans_mode[] = { "tcp", "http", "https"};
				static const char* str_heartbeat[] = { "rtsp", "rtcp" };
				std::string ip(_param.host, _param.host.find(".", _param.host.find(".") + 1) + 1);
				std::string uri(_param.uri, _param.uri.find(".", _param.uri.find(".") + 1) + 1);
				RTSP_CLIENT_DBG("[c12se_241217]%12% chn%1%-stream%2%, framerate=%3%, audio=%4%, url=%5%:%6%#%7%, over%8%, ref=%9%, fish=%10%, heart=%11%, cus=%13%",
					_dbg.channel, _dbg.stream_type, (int)_param.frame_rate, 
					(int)_param.audio_flag, ip, _param.port, 
					uri, str_trans_mode[_param.trans_mode], (int)_param.refFrame_flag, 
					(int)_param.fisheye_flag, str_heartbeat[(int)_param.heartb], (_talk_only?"~~talkonly~~":""),
					_param.custom);

				_process = boost::make_shared<process>(_param, _dbg, HL_STRAND_BIND(&client_impl::on_report, shared_from_this(), std::placeholders::_1));				
				if (_talk_only)
				{
					_process->set_talk_param(_param_talk);
				}
				_process->start();
			}

		public:
			client_impl() : _dead(false), _timer(get_strand())
			{
			}

#ifdef DBG
			~client_impl()
			{
				RTSP_CLIENT_DBG("chn%1%-stream%2% ~client_impl", (int)_param.channel, (int)_param.stream_type);
			}
#endif

			// ����ͨ��������
			void connect(const client::connect_param& param)
			{
				HL_STRAND_ENSURE(&client_impl::connect, shared_from_this(), param);

				if (_dead)
					return;

				_param = param;
				_custom = _param.custom;
				_dbg.channel = _param.channel;
				_dbg.stream_type = _param.stream_type;
				init_connect();
			}

			// ����Ƶֻ�Խ���������
			void connect_talkonly(const client::connect_param& cparam, const client::connect_param_talk& param)
			{
				HL_STRAND_ENSURE(&client_impl::connect_talkonly, shared_from_this(), cparam, param);

				if (_dead)
					return;

				_talk_only = true;
				_param_talk = param;
				connect(cparam);
			}

			

			void close()
			{
				HL_STRAND_ENSURE(&client_impl::close, shared_from_this());

				if (_dead)
					return;
				_dead = true;

				std::string ip(_param.host, _param.host.find(".", _param.host.find(".") + 1) + 1);
				RTSP_CLIENT_DBG("chn%1%-stream%2% rtsp client close : %3%",
					_dbg.channel, _dbg.stream_type, ip);

				if (_process)
				{
					_process->stop();
					_process.reset();
				}

				_timer.cancel();
			}

			void talk_start(const client::talkback_cb_type& cb)
			{
				HL_STRAND_ENSURE(&client_impl::talk_start, shared_from_this(), cb);

				RTSP_CLIENT_DBG("chn%1%-stream%2% talk start", _dbg.channel, _dbg.stream_type);

				if (_process)
					_process->talk_start(cb);
				else
				{
					RTSP_CLIENT_DBG("talk_start err, _process=null" );
					if (cb)
						cb(client::talkback_result_type::START_ERR);
				}
			}

			void talk_stop()
			{
				HL_STRAND_ENSURE(&client_impl::talk_stop, shared_from_this());

				RTSP_CLIENT_DBG("chn%1%-stream%2% talk stop", _dbg.channel, _dbg.stream_type);

				if (_process)
					_process->talk_stop();
			}

			void talk_send(const hl::shared_buffer& data, int pt)
			{
				HL_STRAND_ENSURE(&client_impl::talk_send, shared_from_this(), data, pt);

				if (_process)
					_process->talk_send(data, pt);
			}
		}; // client_impl
	}

	void client::param_cp(const connect_param_talk& from, connect_param& to)
	{
		to.host = from.host;
		to.port = from.port;
		to.uri = from.uri;
		to.usrname = from.usrname;
		to.pswd = from.pswd;
		to.channel = from.channel;
		to.stream_type = from.stream_type;
	}

	// ����ͨ��������
	void client::connect(const connect_param& param)
	{
		HL_STRAND_ENSURE(&client::connect, shared_from_this(), param);

		close();

		_impl = boost::make_shared<rtsp_client::client_impl>();
		_impl->connect(param);
	}

	// ����Ƶֻ�Խ���������
	void client::connect_talkonly(const connect_param_talk& param)
	{
		HL_STRAND_ENSURE(&client::connect_talkonly, shared_from_this(), param);

		close();

		connect_param cparam;
		param_cp(param, cparam);
		cparam.trans_mode = transmission_mode::OVER_TCP;
		cparam.frame_rate = 0;
		cparam.audio_flag = 1;
		cparam.support_talkback = 1;
		cparam.state_cb = nullptr;
		cparam.stream_info_cb = nullptr;
		cparam.p_write_id = nullptr;
		cparam.p_write_id_talk = nullptr;

		_impl = boost::make_shared<rtsp_client::client_impl>();
		_impl->connect_talkonly(cparam, param);
	}

	// ��������Ƶֻ�Խ���������
	void client::talkonly_send(const hl::shared_buffer& data, int pt)
	{
		HL_STRAND_ENSURE(&client::talkonly_send, shared_from_this(), data, pt);

		if (_impl)
			_impl->talk_send(data, pt);
	}

	// ��������Ƶֻ�Խ���������
	void client::talkonly_stop()
	{
		HL_STRAND_ENSURE(&client::talkonly_stop, shared_from_this());

		if (_impl)
			_impl->talk_stop();
		close();
	}

	void client::close()
	{
		HL_STRAND_ENSURE(&client::close, shared_from_this());

		if (_impl)
		{
			_impl->close();
			_impl.reset();
		}
	}

	void client::talk_start(const talkback_cb_type& cb)
	{
		HL_STRAND_ENSURE(&client::talk_start, shared_from_this(), cb);

		if (_impl)
			_impl->talk_start(cb);
		else
		{
			RTSP_CLIENT_DBG("talk_start err, _impl=null" );
			if (cb)
				cb(START_ERR);
		}
	}

	void client::talk_stop()
	{
		HL_STRAND_ENSURE(&client::talk_stop, shared_from_this());

		if (_impl)
			_impl->talk_stop();
	}
}//rtsp
