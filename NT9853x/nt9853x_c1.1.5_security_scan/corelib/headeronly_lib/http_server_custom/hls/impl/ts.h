#pragma once
#include <boost/crc.hpp>
#include <algorithm>

namespace hl
{
	namespace http_server_custom
	{
		namespace hls
		{
			namespace detail
			{
				typedef unsigned char           RS_U8;
				typedef unsigned short          RS_U16;
				typedef unsigned int            RS_U32;
				typedef unsigned long           RS_ULONG;
				typedef unsigned long long      RS_U64;

				typedef char                    RS_S8;
				typedef short                   RS_S16;
				typedef int                     RS_S32;
				typedef long                    RS_SLONG;
				typedef long long               RS_S64;

				typedef float                   RS_FLOAT;
				typedef double                  RS_DOUBLE;

				typedef RS_U64                  PTS_TIME;

				typedef unsigned long           SIZE_T;

				typedef unsigned char           BYTE;
				typedef unsigned short          WORD;
				typedef unsigned int            UINT;
				typedef unsigned long           DWORD;
				typedef bool                    BOOL;

#define TS_PACK_SIZE 188
#define PAT_PID   0x0000
#define PMT_PID   0x1000
#define PES_PID   0x0100
#define PES_A_PID 0x0101

				template <typename T>
				inline void ts_swap(T & t)
				{
					std::reverse((unsigned char*)& t, (unsigned char*)& t + sizeof(t));
				}

				inline void MakeTable(UINT* crc32_table)
				{
					for (UINT i = 0; i < 256; i++) {
						UINT k = 0;
						for (UINT j = (i << 24) | 0x800000; j != 0x80000000; j <<= 1) {
							k = (k << 1) ^ (((k ^ j) & 0x80000000) ? 0x04c11db7 : 0);
						}

						crc32_table[i] = k;
					}
				}
				inline UINT Crc32Calculate(BYTE* buffer, UINT size, UINT* crc32_table)
				{
					UINT crc32_reg = 0xFFFFFFFF;
					for (UINT i = 0; i < size; i++) {
						crc32_reg = (crc32_reg << 8) ^ crc32_table[((crc32_reg >> 24) ^ *buffer++) & 0xFF];
					}
					return crc32_reg;
				}

				template <typename T>
				inline UINT ts_crc32(const T& t)
				{
					static UINT crc32Table[256] = { 0 };
					MakeTable(crc32Table);
					return Crc32Calculate((BYTE*)& t, sizeof(t), crc32Table);
					// 			boost::crc_32_type crc32;
					// 			crc32.process_bytes((unsigned char*)&t, sizeof(t));
					// 			return crc32();
				}

#pragma pack(1) 
				typedef struct _TS_header
				{
					BYTE continuity_counter : 4;			  
					BYTE adaption_field_control : 2;		  
															  
					BYTE transport_scrambling_control : 2;	  
					WORD PID : 13;							  
					WORD transport_priority : 1;			  
					WORD payload_unit_start_indicator : 1;	  
															  
															  
					WORD transport_error_indicator : 1;		  
					BYTE sync_byte : 8;						  
				}TS_header;

				typedef struct _TS_PAT
				{
					  
					WORD PID : 13;						  
					WORD reserved3 : 3;					  
					WORD program_number : 16;			  
					BYTE last_section_number : 8;		  
					BYTE section_number : 8;			  
					BYTE current_next_indicator : 1;	  
					BYTE version_number : 5;			  
					BYTE reserved2 : 2;					  
					WORD transport_stream_id : 16;		  
					WORD section_length : 12;			  
					WORD reserved1 : 2;					  
					WORD zero : 1;						  
					WORD section_syntax_indicator : 1;	  
					BYTE table_id : 8;					  
				}TS_PAT;

				// 		typedef struct TS_PMT_Stream
				// 		{
				  
				// 			WORD reserved_1 : 4;		// 0x0f
				  
				// 			WORD reserved_1 : 3;		// 0x07
				  
				// 		}TS_PMT_Stream;

				typedef struct _TS_AUDIO_PMT
				{
					  
		  
		// 			WORD reserved_6_1 : 4;				// 0x0f
		  
		// 			WORD reserved_5_1 : 3;				// 0x07
		  

					WORD aES_info_length : 12;			  
					WORD areserved_6 : 4;				// 0x0f
					WORD aelementary_PID : 13;			  
					WORD areserved_5 : 3;				// 0x07
					BYTE astream_type : 8;				  

					WORD ES_info_length : 12;			  
					WORD reserved_6 : 4;				// 0x0f
					WORD elementary_PID : 13;			  
					WORD reserved_5 : 3;				// 0x07
					BYTE stream_type : 8;				  

					WORD program_info_length : 12;		  
					WORD reserved_4 : 4;				  
					WORD PCR_PID : 13;					  
														  
														  
					WORD reserved_3 : 3;				// 0x07  
					BYTE last_section_number : 8;		  
					BYTE section_number : 8;			  
					BYTE current_next_indicator : 1;	  
														  
					BYTE version_number : 5;			  
					BYTE reserved_2 : 2;				// 0x03  
					WORD program_number : 16;			  
					WORD section_length : 12;			  
					WORD reserved_1 : 2;				// 0x3  
					WORD zero : 1;						  
					WORD section_syntax_indicator : 1;	  
					BYTE table_id : 8;					  
				}TS_AUDIO_PMT;

				typedef struct _TS_PMT
				{
					  
					  
					// 			WORD reserved_6_1 : 4;				// 0x0f
					  
					// 			WORD reserved_5_1 : 3;				// 0x07
					  

					WORD ES_info_length : 12;			  
					WORD reserved_6 : 4;				// 0x0f
					WORD elementary_PID : 13;			  
					WORD reserved_5 : 3;				// 0x07
					BYTE stream_type : 8;				  

					WORD program_info_length : 12;		  
					WORD reserved_4 : 4;				  
					WORD PCR_PID : 13;					  
														  
														  
					WORD reserved_3 : 3;				// 0x07  
					BYTE last_section_number : 8;		  
					BYTE section_number : 8;			  
					BYTE current_next_indicator : 1;	  
														  
					BYTE version_number : 5;			  
					BYTE reserved_2 : 2;				// 0x03  
					WORD program_number : 16;			  
					WORD section_length : 12;			  
					WORD reserved_1 : 2;				// 0x3  
					WORD zero : 1;						  
					WORD section_syntax_indicator : 1;	  
					BYTE table_id : 8;					  
				}TS_PMT;

				typedef struct _TS_adaption
				{
					// 			WORD program_clock_reference_extension : 9;	
					// 			BYTE reserved_1 : 6;
					// 			RS_U64 program_clock_reference_base : 33;
								  
					BYTE adaptation_field_extension_flag : 1;
					BYTE transport_private_data_flag : 1;
					BYTE splicing_point_flag : 1;
					BYTE OPCR_flag : 1;
					BYTE PCR_flag : 1;
					BYTE elementary_stream_priority_indicator : 1;
					BYTE random_access_indicator : 1;
					BYTE discontinuity_indicator : 1;
					BYTE adaptation_field_length : 8;	  
				}TS_adaption;

				typedef struct _TS_PES
				{
					//RS_U64 dts : 40;
					RS_U64 pts : 40;
					RS_U64 pes_header_length : 8;		   
					RS_U64 flag2 : 8;					   
					RS_U64 flag1 : 8;					   
					WORD PES_packet_length : 16;	   
					UINT stream_id : 8;				   
					UINT pes_start_code_prefix : 24;   
				}TS_PES;

				  

#pragma pack() 
				BOOST_STATIC_ASSERT(sizeof(_TS_PMT) == 17);
				BOOST_STATIC_ASSERT(sizeof(_TS_AUDIO_PMT) == 22);
				BOOST_STATIC_ASSERT(sizeof(TS_PES) == 14);
#define PES_NAL 0x000000010901;

			}
		}
	}
}
