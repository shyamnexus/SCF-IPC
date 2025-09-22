#ifdef _WIN32
#pragma warning(push)
#pragma warning(disable:4244)
#pragma warning(disable:4309)
#endif

#include <boost/asio.hpp>
#include <functional>
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp> 
#include <boost/typeof/typeof.hpp>
#include <boost/chrono/time_point.hpp>
#include <boost/chrono/system_clocks.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/lexical_cast.hpp>

#include <map>
#include <list>
#include <queue>
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>

#include <hl/http/server.h>
#include <web/common/digest_server.h>

#define HLS_DBG(...)  HTTP_DBG("hls", ##__VA_ARGS__)

#include "impl/url.h"
#include <rs_common/RSFrame.h>
#include "impl/transer.h"
#include "impl/ts.h"
#include "hls.h"

#if HLS_STREAM_BUFFER
#include "impl/stream_buffer.h"
#elif HLS_RS_BUFFER 
#include <rs_buffer/rs_buffer.h>
#include <hl/json.h>
#else
BOOST_STATIC_ASSERT_MSG(false, "please define HLS_RS_BUFFER or HLS_STREAM_BUFFER in your Makefile");
#endif

namespace hl
{
	namespace http_server_custom
	{
		namespace hls
		{
			namespace detail
			{
#define TARGET_DURATION			(0.9 * 1000 * 1000)
#define MAX_SEGMENT_NUM			4
#define PRE_SEGMENT_NUM			(MAX_SEGMENT_NUM * 2)
#define MAX_DUR_FRAME_UTIME		(3 * 1000 * 1000) 

				typedef std::list<boost::shared_ptr<std::vector<unsigned char> > >  t_segment_frame;
				typedef std::function<void(const std::list<boost::shared_ptr<std::string> >&, unsigned long long)> t_m3u8file_callback;
				typedef std::function<void(const boost::shared_ptr<t_segment_frame>&)> t_segment_callback;
				typedef std::function<void(void *date, size_t len)> get_frame_callback;

				struct hls_tag {};

				inline std::vector<unsigned char>& Adj_default_value()
				{
					static std::vector<unsigned char> pack_adj(TS_PACK_SIZE, 0xff);
					return pack_adj;
				}

				struct Stream_id
				{
					unsigned int channel;
					unsigned int stream_type;
					bool has_audio;
				};

				struct Segment_frame_mng
				{
					unsigned char _pes_a_count;
					unsigned char _pes_count;
					unsigned char _pat_count;
					unsigned char _pmt_count;

					unsigned long long _current_ts;
					unsigned long long _compensate;

					bool _has_audio;

					Segment_frame_mng(bool has_audio) : _has_audio(has_audio)
					{
						_pat_count = 0x00;
						_pmt_count = 0x00;
						_pes_count = 0x00;
						_pes_a_count = 0x00;

						_current_ts = 0;
						_compensate = 0;
					}

					~Segment_frame_mng()
					{
				
					}

					std::map<unsigned long long, boost::shared_ptr<t_segment_frame> > segment_frame_all;

					void push(unsigned long long duration_time, const boost::shared_ptr<std::vector<unsigned char> >& frame)
					{
						_current_ts += (duration_time * 90 + _compensate) / 1000;
						_compensate = (duration_time * 90 + _compensate) % 1000;

						boost::shared_ptr<std::vector<unsigned char> > ts_frame = boost::make_shared<std::vector<unsigned char> >();
						ts_frame->reserve(frame->size() + 500);

						if ((--segment_frame_all.end())->second->empty())
						{
							//pack_sdt_frame(ts_frame);
							pack_pat_frame(ts_frame);
							pack_pmt_frame(ts_frame);
						}

						pack_pes_frame(ts_frame, frame);
						(--segment_frame_all.end())->second->push_back(ts_frame);
					}

					void add(unsigned long long seq)
					{
						if (segment_frame_all.size() > PRE_SEGMENT_NUM)
							segment_frame_all.erase(segment_frame_all.begin());

						segment_frame_all.insert(std::make_pair(seq, boost::make_shared<t_segment_frame>()));
					}

					void clear()
					{
						segment_frame_all.clear();
					}

					size_t size()
					{
						return segment_frame_all.size();
					}

					bool get(unsigned long long seq, boost::shared_ptr<t_segment_frame>& frame)
					{
						BOOST_AUTO(itor, segment_frame_all.find(seq));

						if (itor == segment_frame_all.end())
							return false;

						frame = itor->second;
						return true;
					}

					void write()
					{
						static int iiiseq = 0;
						iiiseq++;
						char ssseq[32];
						sprintf(ssseq, "/mnt/hls/test/%d.ts", iiiseq);

						std::ofstream writefile;
						writefile.open(ssseq, std::ios::app | std::ios::binary);

						std::cout << " write!!!!! " << (--(--segment_frame_all.end()))->second->size() << std::endl;
						BOOST_AUTO(itor, (--(--segment_frame_all.end()))->second->begin());
						while (itor != (--(--segment_frame_all.end()))->second->end())
						{
							writefile.write((const char*)((*itor)->data()), (*itor)->size());
							itor++;
						}
				
						writefile.close();
					}

					void pack_pes_frame(const boost::shared_ptr<std::vector<unsigned char> > &ts_frame,
						const boost::shared_ptr<std::vector<unsigned char> > &frame)
					{
						if (_pes_count > 0x0f)
							_pes_count = 0;

						if (_pes_a_count > 0x0f)
							_pes_a_count = 0;

						TS_header ts;

						//if (((RSFrameHead*)frame->data())->FrameType == RSIFrame)
						//{
							if (((RSFrameHead*)frame->data())->FrameType == RSAFrame)
								pack_ts(ts, PES_A_PID, _pes_a_count++, true, true);
							else
								pack_ts(ts, PES_PID, _pes_count++, true, true);
					

							ts_frame->insert(ts_frame->end(), (unsigned char*)&ts, (unsigned char*)&ts + sizeof(ts));

							TS_adaption ad;
							ad.adaptation_field_length = 7;
							ad.discontinuity_indicator = 0;
							if (((RSFrameHead*)frame->data())->FrameType == RSIFrame)
								ad.random_access_indicator = 1;
							else
								ad.random_access_indicator = 0;

							ad.elementary_stream_priority_indicator = 0;
							ad.PCR_flag = 1;
							ad.OPCR_flag = 0;
							ad.splicing_point_flag = 0;
							ad.transport_private_data_flag = 0;
							ad.adaptation_field_extension_flag = 0;
							ts_swap(ad);
							ts_frame->insert(ts_frame->end(), (unsigned char*)&ad, (unsigned char*)&ad + sizeof(ad));

							unsigned char pcr[6];


							unsigned long long pcr_base = _current_ts;// -63000;
							pcr[0] = (pcr_base >> 25) & 0xff;
							pcr[1] = (pcr_base >> 17) & 0xff;
							pcr[2] = (pcr_base >> 9) & 0xff;
							pcr[3] = (pcr_base >> 1) & 0xff;
							pcr[4] = (pcr_base & 0x1) << 7 | 0x7e;
							pcr[5] = 0;

							ts_frame->insert(ts_frame->end(), (unsigned char*)&pcr, (unsigned char*)&pcr + sizeof(pcr));
						//}
						//else
						//{
						//	pack_ts(ts, PES_PID, _pes_count++, false, true);
						//	ts_frame->insert(ts_frame->end(), (unsigned char*)&ts, (unsigned char*)&ts + sizeof(ts));
						//}

						TS_PES pes;
						pack_pes(pes, frame, ((RSFrameHead*)frame->data())->FrameType == RSAFrame);
						ts_frame->insert(ts_frame->end(), (unsigned char*)&pes, (unsigned char*)&pes + sizeof(pes));

						if ( ((RSFrameHead*)frame->data())->FrameType != RSAFrame)
						{
							ts_frame->push_back(0x00);
							ts_frame->push_back(0x00);
							ts_frame->push_back(0x00);
							ts_frame->push_back(0x01);
							ts_frame->push_back(0x09);
							ts_frame->push_back(0xf0);
						}

						unsigned int offset = sizeof(RSFrameHead);
						bool is_adaption = false;
						while (true)
						{
							unsigned int need_size = TS_PACK_SIZE - (ts_frame->size() % TS_PACK_SIZE);
							unsigned int rest_size = frame->size() - offset;

							if (rest_size >= need_size)
							{
								ts_frame->insert(ts_frame->end(), frame->begin() + offset, frame->begin() + offset + need_size);

								if (rest_size == need_size)
									break;

								offset += need_size;
							}
							else
							{
								unsigned int flag = need_size - rest_size - 1;
								if (flag == 0)
								{
									ts_frame->push_back(0x00);
								}
								else
								{
									ts_frame->push_back(flag);
									ts_frame->push_back(0x00);
									ts_frame->insert(ts_frame->end(), Adj_default_value().begin(),
										Adj_default_value().begin() + need_size - rest_size - 2);
								}

								ts_frame->insert(ts_frame->end(), frame->begin() + offset, frame->end());
								break;
							}

							if ((frame->size() - offset) < (TS_PACK_SIZE - sizeof(TS_header)))
							{
								is_adaption = true;
							}
						
							if (_pes_count > 0x0f)
								_pes_count = 0;

							if (_pes_a_count > 0x0f)
								_pes_a_count = 0;

							if (((RSFrameHead*)frame->data())->FrameType == RSAFrame)
								pack_ts(ts, PES_A_PID, _pes_a_count++, is_adaption);
							else
								pack_ts(ts, PES_PID, _pes_count++, is_adaption);

							ts_frame->insert(ts_frame->end(), (unsigned char*)&ts, (unsigned char*)&ts + sizeof(ts));

						}
					}

					void write_pts(unsigned char *q, int fourbits, unsigned long long pts)
					{
						int val;
						q += 4;

						val = fourbits << 4 | (((pts >> 30) & 0x07) << 1) | 1;
						*q-- = val;
						val = (((pts >> 15) & 0x7fff) << 1) | 1;
						*q-- = val >> 8;
						*q-- = val;
						val = (((pts)& 0x7fff) << 1) | 1;
						*q-- = val >> 8;
						*q = val;
					}

					void pack_pes(TS_PES& pes, const boost::shared_ptr<std::vector<unsigned char> > &frame, bool is_a_frame)
					{
						//unsigned int size = frame->size() - sizeof(RSFrameHead);

						pes.pes_start_code_prefix = 0x000001;

						if (is_a_frame)
							pes.stream_id = 0xc0;
						else
							pes.stream_id = 0xe0;

						pes.PES_packet_length = 0x00; //(size > 0xffff) ? 0 : size;
						pes.flag1 = 0x80;
						pes.flag2 = 0x80;
						pes.pes_header_length = 0x05;

						unsigned long long pts_dst = 0;
						//std::cout << (--segment_frame_all.end())->first << ":" << _current_ts << "\n";

						write_pts((unsigned char *)&pts_dst, 0x02, _current_ts);
						pes.pts = pts_dst;
						ts_swap(pes);
					}

					void pack_pmt_frame(const boost::shared_ptr<std::vector<unsigned char> >& ts_frame)
					{
						TS_header ts;
						if (_pmt_count > 0x0f)
							_pmt_count = 0;

						pack_ts(ts, PMT_PID, _pmt_count++, false, true);
						ts_frame->insert(ts_frame->end(), (unsigned char*)&ts, (unsigned char*)&ts + sizeof(ts));

						BYTE ts_adj = 0x00;
						ts_frame->insert(ts_frame->end(), (unsigned char*)&ts_adj, (unsigned char*)&ts_adj + sizeof(ts_adj));
		// 
		// 				TS_PMT pmt;
		// 				pack_pmt(pmt);
		// 				ts_frame->insert(ts_frame->end(), (unsigned char*)&pmt, (unsigned char*)&pmt + sizeof(pmt));
		// 
						UINT pmt_crc32 = 0;
 						if (_has_audio)
 						{
							TS_AUDIO_PMT apmt;
							pack_audio_pmt(apmt);
							ts_frame->insert(ts_frame->end(), (unsigned char*)&apmt, (unsigned char*)&apmt + sizeof(apmt));
							pmt_crc32 = ts_crc32(apmt);
						}
						else
						{
							TS_PMT pmt;
							pack_pmt(pmt);
							ts_frame->insert(ts_frame->end(), (unsigned char*)&pmt, (unsigned char*)&pmt + sizeof(pmt));
							pmt_crc32 = ts_crc32(pmt);
						}

						ts_swap(pmt_crc32);
						ts_frame->insert(ts_frame->end(), (unsigned char*)&pmt_crc32, (unsigned char*)&pmt_crc32 + sizeof(pmt_crc32));

						pack_adj(ts_frame);
					}
			
					void pack_audio_pmt(TS_AUDIO_PMT &apmt)
					{
						apmt.table_id = 0x02;
						apmt.section_syntax_indicator = 0x01;
						apmt.zero = 0x00;
						apmt.reserved_1 = 0x03;
						apmt.section_length = 0x17;
						apmt.program_number = 0x0001; // ?
						apmt.reserved_2 = 0x03;
						apmt.version_number = 0x00; // ?
						apmt.current_next_indicator = 0x01;
						apmt.section_number = 0x00;
						apmt.last_section_number = 0x00;
						apmt.reserved_3 = 0x07;
						apmt.PCR_PID = 0x0100;//0x1fff;//0x0100; // ?
						apmt.reserved_4 = 0x0f;
						apmt.program_info_length = 0x00; // ?

						apmt.stream_type = 0x1b; // 264
						//pmt.stream_type = 0x24; // 265 
						apmt.reserved_5 = 0x07;
						apmt.elementary_PID = 0x0100; // ?
						apmt.reserved_6 = 0x0f;
						apmt.ES_info_length = 0x00;

						apmt.astream_type = 0x0f; // 0x0f aac
						apmt.areserved_5 = 0x07;
						apmt.aelementary_PID = 0x0101; // ?
						apmt.areserved_6 = 0x0f;
						apmt.aES_info_length = 0x00;

						ts_swap(apmt);
					}

					void pack_pmt(TS_PMT& pmt)
					{
						pmt.table_id = 0x02;
						pmt.section_syntax_indicator = 0x01;
						pmt.zero = 0x00;
						pmt.reserved_1 = 0x03;
						pmt.section_length = 0x12;
						pmt.program_number = 0x0001; // ?
						pmt.reserved_2 = 0x03;
						pmt.version_number = 0x00; // ?
						pmt.current_next_indicator = 0x01;
						pmt.section_number = 0x00;
						pmt.last_section_number = 0x00;
						pmt.reserved_3 = 0x07;
						pmt.PCR_PID = 0x0100;//0x1fff;//0x0100; // ?
						pmt.reserved_4 = 0x0f;
						pmt.program_info_length = 0x00; // ?
						pmt.stream_type = 0x1b; // ?
						pmt.reserved_5 = 0x07;
						pmt.elementary_PID = 0x0100; // ?
						pmt.reserved_6 = 0x0f;
						pmt.ES_info_length = 0x00;


						ts_swap(pmt);
					}

					void pack_pat_frame(const boost::shared_ptr<std::vector<unsigned char> >& ts_frame)
					{
						TS_header ts;
						if (_pat_count > 0x0f)
							_pat_count = 0;

						pack_ts(ts, PAT_PID, _pat_count++, false, true);
						ts_frame->insert(ts_frame->end(), (unsigned char*)&ts, (unsigned char*)&ts + sizeof(ts));

						BYTE ts_adj = 0x00;
						ts_frame->insert(ts_frame->end(), (unsigned char*)&ts_adj, (unsigned char*)&ts_adj + sizeof(ts_adj));

						TS_PAT pat;
						pack_pat(pat);
						ts_frame->insert(ts_frame->end(), (unsigned char*)&pat, (unsigned char*)&pat + sizeof(pat));

						UINT pat_crc32 = ts_crc32(pat);
						ts_swap(pat_crc32);
						ts_frame->insert(ts_frame->end(), (unsigned char*)&pat_crc32, (unsigned char*)&pat_crc32 + sizeof(pat_crc32));

						pack_adj(ts_frame);
					}

					void pack_ts(TS_header& ts, unsigned int pid, unsigned char count, bool is_adaption = false, bool start = false)
					{
						ts.sync_byte = 0x47;
						ts.transport_error_indicator = 0;

						if (start)
							ts.payload_unit_start_indicator = 1;
						else
							ts.payload_unit_start_indicator = 0;

						ts.transport_priority = 0;
						ts.PID = pid;
						ts.transport_scrambling_control = 0;

						if (is_adaption)
							ts.adaption_field_control = 0x03;
						else
							ts.adaption_field_control = 0x01;

						ts.continuity_counter = count;

						ts_swap(ts);
					}

					void pack_pat(TS_PAT& pat)
					{
						pat.table_id = 0;
						pat.section_syntax_indicator = 1;
						pat.zero = 0;
						pat.reserved1 = 0x03;
						pat.section_length = 0x0d;
						pat.transport_stream_id = 0x0001;
						pat.reserved2 = 0x03;
						pat.version_number = 0;
						pat.current_next_indicator = 1;
						pat.section_number = 0;
						pat.last_section_number = 0;
						pat.program_number = 0x0001; // ?
						pat.reserved3 = 0x07;
						pat.PID = 0x1000;
						ts_swap(pat);
					}

					void pack_adj(const boost::shared_ptr<std::vector<unsigned char> >& ts_frame)
					{
						ts_frame->insert(ts_frame->end(), Adj_default_value().begin() + (ts_frame->size() % TS_PACK_SIZE),
							Adj_default_value().end());
					}
				};

				class Pts_reparation
				{
				public:
					Pts_reparation()
					{
						_tick_time = -1;
					}

					~Pts_reparation()
					{
				
					}

					void reparation(unsigned long long current_pts_time, unsigned long long& tick_time, unsigned long long& duration_time)
					{
						if (_tick_time == -1)
						{
							_tick_time = 0;
							_last_write_time = std::chrono::steady_clock::now();
							_last_pts_time = current_pts_time;
							duration_time = 0;
						}
						else
						{
							// pts ????3s, tick time ??? last_write_time ?? now write_time ???????
							if (current_pts_time < _last_pts_time || (current_pts_time - _last_pts_time) > MAX_DUR_FRAME_UTIME)
							{
								HLS_DBG("!!!!!!!!!!!!!!!!!!!!!!reparation pts time!!!!!!!!!!!!!!!!!!!!!");
								std::chrono::microseconds duration_us =
									std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - _last_write_time);

								duration_time = duration_us.count();
								_tick_time += duration_time;
							}
							else // pts С??3s, tick time ??? _last_pts_time ?? now pts ???????
							{
								duration_time = current_pts_time - _last_pts_time;
								_tick_time += duration_time;
							}
						}

						_last_write_time = std::chrono::steady_clock::now();
						_last_pts_time = current_pts_time;
						tick_time = _tick_time;
					}

				private:
					unsigned long long _last_pts_time;  // ms
					long long _tick_time; // ms
			
					std::chrono::steady_clock::time_point _last_write_time; // us
				};

				class TS_producer : public boost::asio::coroutine
				{
				private:
					Pts_reparation _pts_reparation;
					long long base_tick_time;

				public:
					TS_producer()
					{
						base_tick_time = -1;
					}

					~TS_producer()
					{

					}

					bool input(const boost::shared_ptr<std::vector<unsigned char> > &frame, Segment_frame_mng& segment_frame_mng)
					{
						unsigned long long current_tick_time;
						unsigned long long duration_time;

						_pts_reparation.reparation(((RSFrameHead*)frame->data())->Pts, current_tick_time, duration_time);
						segment_frame_mng.push(duration_time, frame);
				
						if (base_tick_time == -1)
							base_tick_time = current_tick_time;

						if (current_tick_time - base_tick_time >= TARGET_DURATION)
						{
							//segment_frame_mng.write();
							//DBG_HTTP_PRINT(0,"now, have one ts file\n");
							base_tick_time = -1;
							return true;
						}
						else
							return false;
					}
		#include <boost/asio/unyield.hpp>
				};

#ifdef HLS_TEST
				typedef test_hls frame_producer;
#elif HLS_RS_BUFFER
				class Frame_producer : public boost::enable_shared_from_this<Frame_producer>, public hl::strand::basic<hls_tag>
				{
				private:
					unsigned int _channel;
					unsigned int _stream_type;
					bool _dead;
					rs_buffer::asyn_read _ar;

					bool _last_is_265{};

				public:
					Frame_producer()
					{
						_dead = false;
					}

					~Frame_producer()
					{
		
					}

					void read_callback(const get_frame_callback& cb, const rs_buffer::weak_buffer& wb)
					{
						HL_STRAND_ENSURE(&Frame_producer::read_callback, shared_from_this(), cb, wb);

						if (_dead)
							return;

						rs_buffer::shared_buffer sb = wb;
						if (sb.data())
						{
							RSFrameHead* h = (RSFrameHead*)sb.data();
#if 0
							RSFrameHead* fh = h;
							if (fh->FrameType != RSAFrame)
							{
								printf("V:-->type=%c,encode_type = %d, time=%llu ,pts=%llu, framesize=%d, rate=%d, no = %u, h=%d, w=%d\n",
										fh->FrameType, fh->EncodeType, fh->Time, fh->Pts, fh->FrameSize,
										fh->VideoHead.FrameRate, fh->FrameNo, fh->VideoHead.Height, fh->VideoHead.Width);
							}
							else
							{
								printf("A:-->BitsPerSample = %d, Channels = %d, PackLen = %d, SampleRate = %d \n",
									fh->AudioHead.BitsPerSample, fh->AudioHead.Channels, fh->AudioHead.PackLen,
									fh->AudioHead.SampleRate);
							}
#endif

							if (h->FrameType != RSAFrame)
							{
								if (h->EncodeType == RSVideoEncodeH264 || h->EncodeType == RSVideoH264FFMPEG)
								{
									if (_last_is_265)
									{
										_last_is_265 = false;
										std::cout << _channel << "!!!!!!!!!!! hls: frame is 264 \n";
									}

									cb((void*)sb.data(), sb.size());
									return;
								}
								else
								{
									_last_is_265 = true;
									std::cout << _channel << "!!!!!!!!!!! hls: frame is 265 \n";
								}
							}
							else
							{
								if (!_last_is_265)
								{
									cb((void*)sb.data(), sb.size());
									return;
								}
							}
						}	
							
							
						if (sb.frame_info.access().IsObject())
						{
							rapidjson::StringBuffer  buffer;
							rapidjson::Writer<rapidjson::StringBuffer>  writer(buffer);
							sb.frame_info.access().Accept(writer);
							std::cout << "bHide :  " << buffer.GetString() << "\n";
						}

						_ar.read(std::bind(&Frame_producer::read_callback, shared_from_this(), cb, std::placeholders::_1));
						
					}

					void* start_stream(unsigned int channel, unsigned int stream_type)
					{
						_channel = channel;
						_stream_type = stream_type;
						HLS_DBG("hls start channel = %d, stream_type = %d\n", _channel, _stream_type);

						hl::json::document doc;
						doc.AddMember("type", "av", doc.GetAllocator());
						rapidjson::Value object_node_id(rapidjson::kObjectType);
						object_node_id.AddMember("channel", _channel, doc.GetAllocator());
						object_node_id.AddMember("type", stream_type, doc.GetAllocator());
						doc.AddMember("id", object_node_id, doc.GetAllocator());

						rapidjson::Value object_node_info(rapidjson::kObjectType);
						char reader[128];
						sprintf(reader, "hls_%d_%d_wicked", _channel, _stream_type);
						std::string s(reader);

						object_node_info.AddMember("reader", s, doc.GetAllocator());
						object_node_info.AddMember("before_time", 0, doc.GetAllocator());
						object_node_info.AddMember("is_before_iframe", false, doc.GetAllocator());
						doc.AddMember("info", object_node_info, doc.GetAllocator());
						_ar.start(doc);
						return (void *)1;
					}

					void stop_stream(void *)
					{
						HLS_DBG("hls stop channel = %d, stream_type = %d\n", _channel, _stream_type);

						if (!_dead)
						{
							_dead = true;
							_ar.stop();
						}
					}

					void get_frame(void *, const get_frame_callback& cb)
					{
						_ar.read(std::bind(&Frame_producer::read_callback, shared_from_this(), cb, std::placeholders::_1));
					}
				};

#elif HLS_STREAM_BUFFER
				class Frame_producer : public boost::enable_shared_from_this<Frame_producer>
				{
				private:
					stream_buffer::preview_reader _preview_reader;
					get_frame_callback _cb;
					boost::shared_ptr<Frame_producer> *_ref;

					bool _dead;

					unsigned int _chanal;
					unsigned int _stream_type;
					unsigned int _count;

				public:
					Frame_producer()
					{
						//HLS_DBG("create, create, create, create, create\n");
						_dead = false;
						_ref = NULL;
						_count = 0;
					}

					~Frame_producer()
					{
						//HLS_DBG("delete, delete, delete, delete, delete\n");
					}

					static void preview_notify_callback(void *user_parm)
					{
						//service::async_call(std::bind(&Frame_producer::preview_notify_callback_internal, boost::shared_ptr<Frame_producer>(), user_parm));

 						//BOOST_ASSERT(user_parm);
 						boost::shared_ptr<Frame_producer> ref = *(boost::shared_ptr<Frame_producer> *)user_parm;
 						service::async_call(std::bind(&Frame_producer::preview_notify_callback_internal, ref));
					}

					void preview_notify_callback_internal()
					{
						if (_dead)
							return;

						if (_cb)
							get_frame(NULL, _cb); 
					}

					void* start_stream(unsigned int chanal, unsigned int stream_type)
					{
						_chanal = chanal;
						_stream_type = stream_type;
		
						//HLS_DBG("create, create, create, create, create\n");
						_ref = new boost::shared_ptr<Frame_producer>(shared_from_this());
						HLS_DBG(", start_stream channel = %d, stream_type = %d\n", chanal, stream_type);
						stream_buffer::stream_id id(chanal, (stream_buffer::stream_type)stream_type);
						stream_buffer::preview_notify_parm pnp(&preview_notify_callback, _ref);
						_preview_reader = stream_buffer::start_preview(id, pnp);
						return (void *)_preview_reader;
					}

					void stop_stream(void *)
					{
						HLS_DBG("stop_stream\n");

						_dead = true;
						stream_buffer::stop_preview(_preview_reader);

						delete _ref;
						_ref = NULL;
					}

					void get_frame(void *, const get_frame_callback& cb)
					{
						stream_buffer::preview_guard pg(_preview_reader);

						if (pg.is_overwritten())
						{
							HLS_DBG("\n*******************************/n*/n*/n*   is_overwritten\n*\n*\n*******************************\n");
						}

						while (true)
						{
							RSFrameHead *fh = (RSFrameHead*)(pg.get_frame());
							if (fh)
							{
								//if (fh->FrameType == RSAFrame)
									//continue;

								BOOST_ASSERT(cb);

				#if 0 // add printf
								if (_count < 20)
								{
									_count++;
									printf("-->type=%c,encode_type = %d, time=%llu ,pts=%llu, framesize=%d, rate=%d, no = %u, h=%d, w=%d\n",
										fh->FrameType, fh->EncodeType, fh->Time, fh->Pts, fh->FrameSize,
										fh->VideoHead.FrameRate, fh->FrameNo, fh->VideoHead.Height, fh->VideoHead.Width);

									if (fh->FrameType == RSAFrame)
									{
										printf("-->BitsPerSample = %d, Channels = %d, PackLen = %d, SampleRate = %d \n",
											fh->AudioHead.BitsPerSample, fh->AudioHead.Channels, fh->AudioHead.PackLen,
											fh->AudioHead.SampleRate);
									}
								}
				#endif

								cb((void *)fh, fh->FrameSize + sizeof(RSFrameHead));
								_cb = NULL;
							}
							else
							{
								_cb = cb;
							}
							break;
						}
					}
				};

		
#endif	
				typedef Frame_producer frame_producer;
				class Data_producer : public boost::asio::coroutine, public boost::enable_shared_from_this<Data_producer>, public hl::strand::basic<hls_tag>
				{
					unsigned long long _last_a_frame;

				public:
					unsigned long long _need_notify_tick;
					boost::asio::steady_timer _notify_timer;
					std::map<std::string, unsigned long long> _client_etags;

		#if 0 // test add printf
					unsigned long long _test_seq;
		#endif

					Data_producer(const Stream_id& stream): _need_notify_tick(0), _notify_timer(get_strand()), stream_id(stream), 
						_dead(false), _tick(0), _seq(0), _segment_frame_mng(stream.has_audio),_timer(get_strand())
					{
						_frame_producer = boost::make_shared<frame_producer>();
						HLS_DBG("start stream channel %u, stream type %u\n", stream_id.channel, stream_id.stream_type);

						_last_a_frame = 0;
						//_test_seq = 0;
					}

					~Data_producer()
					{
						HLS_DBG("stop stream channel %u, stream type %u\n", stream_id.channel, stream_id.stream_type);
					}

					void go()
					{

						_handle = _frame_producer->start_stream(stream_id.channel, stream_id.stream_type);
						if (!_handle)
						{
							close();
							return;
						}

						go_internal();
						start_timer();
						start_notify_timer();
						_frame_producer->get_frame(_handle, std::bind(&Data_producer::on_device_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					}

					void start_notify_timer()
					{
						_notify_timer.expires_from_now(std::chrono::seconds(1));
						_notify_timer.async_wait(std::bind(&Data_producer::on_notify_timer, shared_from_this()));
					}

					void on_notify_timer()
					{
						if (_dead)
						{
							if (_need_notify_tick < 15)
								hls::notify(stream_id.channel, stream_id.stream_type, false);

							return;
						}

						_need_notify_tick++;

						if (_need_notify_tick == 15)
						{
							//if (stream_id.stream_type == 1)
								hls::notify(stream_id.channel, stream_id.stream_type, false);
							_m3u8_file.clear();
							_segment_frame_mng.clear();
							close();
						}
						else
						start_notify_timer();
					}

					std::string get_hls_id()
					{
						static unsigned long long hls_id = time(NULL);
						++hls_id;

						std::string id = boost::lexical_cast<std::string>(hls_id);

						_client_etags.insert(std::pair<std::string, unsigned long long>(id, _seq));

						return id;
					}

					void get_m3u8_file(size_t conn, const t_m3u8file_callback& m3u8file_cb, const std::string& hls_id)
					{
						if (_dead)
						{
							m3u8file_cb(std::list<boost::shared_ptr<std::string> >(), 0);
							return;
						}

						_need_notify_tick = 0;

				
						if (_m3u8_file.size() >= MAX_SEGMENT_NUM + 1 /*&& etag != _seq*/)
						{
							BOOST_AUTO(it, _client_etags.find(hls_id));
							if (it == _client_etags.end())
							{
								m3u8file_cb(std::list<boost::shared_ptr<std::string> >(), 0);
								return;
							}

							if (it->second != _seq)
							{
								it->second = _seq;
								m3u8file_cb(_m3u8_file, _seq);
							}
							else
							{
								_m3u8file_callback_queue.insert(std::pair<std::string, t_m3u8file_callback>(hls_id, m3u8file_cb));
							}
						}
						else
						{
							_m3u8file_callback_queue.insert(std::pair<std::string, t_m3u8file_callback>(hls_id, m3u8file_cb));
						}

						_req_tp = std::chrono::steady_clock::now();
					}

					void get_segment(const t_segment_callback& segment_cb, unsigned long long seq)
					{
		#if 0
						_test_seq++;
						if (seq != _test_seq)
						{
							HLS_DBG("shit, seq != _test_seq, seq = %lld, _test_seq = %lld\n", seq, _test_seq);
						}
		#endif
						if (_dead)
						{
							segment_cb(boost::make_shared<t_segment_frame>());
							return;
						}

						_need_notify_tick = 0;

						boost::shared_ptr<t_segment_frame> segment_frame;
						if (_segment_frame_mng.get(seq, segment_frame))
						{
							segment_cb(segment_frame);
						}
						else
						{
							HLS_DBG("find seq err!!!!!!!!!!, requst ts num = %lld\n", seq);
							segment_cb(boost::make_shared<t_segment_frame>());
						}

						_req_tp = std::chrono::steady_clock::now();
					}

					bool check_close(const std::chrono::steady_clock::time_point& now_tp)
					{
						std::chrono::seconds duration_ms =
							std::chrono::duration_cast<std::chrono::seconds>(now_tp - _req_tp);

						if (duration_ms.count() >= (MAX_SEGMENT_NUM + 2))
						{
							close();
							return true;
						}

						return false;
					}

					void close()
					{
						if (!_dead )
						{
							_dead = true;
							if (_handle)
							{
								_frame_producer->stop_stream((void*)_handle);
								_frame_producer.reset();
							}

							_timer.cancel();
							_notify_timer.cancel();
							_m3u8file_callback_queue.clear();
						}
					}
				private:
					void start_timer()
					{
						_timer.expires_from_now(std::chrono::seconds(1));
						_timer.async_wait(std::bind(&Data_producer::clear_data, shared_from_this()));
					}

					void clear_data()
					{
						if (_dead)
							return;

						_tick++;

						if (_tick == MAX_SEGMENT_NUM)
						{
							_m3u8_file.clear();
						}

						if (_tick == PRE_SEGMENT_NUM)
						{
							_segment_frame_mng.clear();
						}

						start_timer();
					}

					void go_internal(bool result = false)
					{
						if (_dead)
						{
							close();
							return;
						}

						if (!_seq)
						{
							//printf("[hls_tmp_printf Current Time : %ld.%ld] line: %d, generate ts, seq = %llu\n", get_now_time_s(), get_now_time_ms(), __LINE__, _seq);
							_segment_frame_mng.add(_seq + 1);
						}

						if (result)
						{
							generate_m3u8file();
							//printf("[hls_tmp_printf Current Time : %ld.%ld] line: %d, generate ts, seq = %llu\n", get_now_time_s(), get_now_time_ms(), __LINE__, _seq);
							_segment_frame_mng.add(_seq + 1);
						}
					}

					void generate_m3u8file()
					{
						_seq++;

						if (_m3u8_file.size() >= MAX_SEGMENT_NUM + 1)
							_m3u8_file.erase(++_m3u8_file.begin());

						std::string media_seq = boost::lexical_cast<std::string>((_seq >= MAX_SEGMENT_NUM)? (_seq - (MAX_SEGMENT_NUM - 1)): 1);
						std::string name = boost::lexical_cast<std::string>(_seq);
						std::string channel = boost::lexical_cast<std::string>(stream_id.channel);
						std::string stream_type = boost::lexical_cast<std::string>(stream_id.stream_type);

						//printf("[hls_tmp_printf Current Time : %ld.%ld] generate_m3u8file, seq = %llu\n", get_now_time_s(), get_now_time_ms(), _seq);

						if (_m3u8_file.empty())
							_m3u8_file.push_front(boost::make_shared<std::string>());

						_m3u8_file.front()->clear();
						_m3u8_file.front()->append("#EXTM3U\r\n")
							.append("#EXT-X-VERSION:3\r\n")
							.append("#EXT-X-TARGETDURATION:1\r\n")
							.append("#EXT-X-MEDIA-SEQUENCE:").append(media_seq);

						_m3u8_file.push_back(boost::make_shared<std::string>());
						_m3u8_file.back()->append("\r\n#EXTINF:0.920000,\r\n")
							.append(name).append(".ts");
							//.append("?channel=").append(channel).append("&stream_type=").append(stream_type);

						if (_m3u8_file.size() >= (MAX_SEGMENT_NUM + 1))
						{
							for(BOOST_AUTO(it, _m3u8file_callback_queue.begin()); it != _m3u8file_callback_queue.end(); ++it)
							{
								//_client_etags[it->first] = _seq;
								it->second(_m3u8_file, _seq);
							}

							_m3u8file_callback_queue.clear();
						}
					}

					void on_device_cb_internal(const boost::shared_ptr<std::vector<unsigned char> > &frame)
					{
						HL_STRAND_ENSURE(&Data_producer::on_device_cb_internal, shared_from_this(), frame);

						if (_dead)
						{
							close();
							return;
						}

						_tick = 0;

						RSFrameHead *h = (RSFrameHead *)frame->data();
						if (_segment_frame_mng.size() == 0)
						{
							//printf("[hls_tmp_printf Current Time : %ld.%ld] line: %d, generate ts, seq = %llu\n", get_now_time_s(), get_now_time_ms(), __LINE__, _seq);
							_segment_frame_mng.add(_seq);
						}

						if (!stream_id.has_audio)
						{
							//printf("!stream_id.has_audio\n");

							if (h->FrameType != RSAFrame)
								go_internal(_ts_producer.input(frame, _segment_frame_mng));

							_frame_producer->get_frame(_handle, std::bind(&Data_producer::on_device_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
							return;
						}

						if (h->FrameType == RSAFrame)
						{
							//printf("[ttttt]FrameType = %c, EncodeType = %d, frameNo = %u, frameSize = %u, pts = %llu, SampleRate = %d, Channels = %d, BitsPerSample = %d, PackLen = %d\n", 
							//		h->FrameType, h->EncodeType, h->FrameNo, h->FrameSize, h->Pts, h->AudioHead.SampleRate, h->AudioHead.Channels, h->AudioHead.BitsPerSample, h->AudioHead.PackLen);

							RSFrameHead *ah = (RSFrameHead *)frame->data();

							if (ah->EncodeType == AAC)
							{
								_aframe_list.push_back(frame);
								//printf("[lineeee] %d\n", __LINE__);
							}
							else
							{
								unsigned int hisi_head_size = 0;
								unsigned short *audio_pack = (unsigned short*)((unsigned char*)ah + sizeof(RSFrameHead));
								if (audio_pack[0] == 0x0100 && audio_pack[1] == (ah->AudioHead.PackLen - 4) >> 1)
										hisi_head_size = 4;

								unsigned int num = 1;
								if (ah->EncodeType == G711_A)
								{
									num = 2;
								}
								else if (ah->EncodeType == G726_16KBPS || ah->EncodeType == 0x24/*MEDIA_G726_16KBPS*/)
								{
									num = 8;
								}
								else if (ah->EncodeType == G726_32KBPS || ah->EncodeType == 0x26/*MEDIA_G726_32KBPS*/)
								{
									num = 4;
								}

								if (ah->FrameSize - hisi_head_size > 480 / num)
								{
									unsigned int all_size = ah->FrameSize;

									for(unsigned int offset = hisi_head_size; offset < all_size;)
									{
										boost::shared_ptr<std::vector<unsigned char> > aframe = boost::make_shared<std::vector<unsigned char> >();

										if (all_size - offset > 480 / num)
										{
											ah->FrameSize = 480 / num;
										}
										else
										{
											ah->FrameSize = all_size - offset;
										}
								
										ah->AudioHead.PackLen = ah->FrameSize;

										if (ah->Pts < _last_a_frame)
											ah->Pts = _last_a_frame + 1;
									
										_last_a_frame = ah->Pts;

										aframe->insert(aframe->end(), (unsigned char*)ah, (unsigned char*)ah + sizeof(RSFrameHead));
										aframe->insert(aframe->end(), 
													(unsigned char*)ah + sizeof(RSFrameHead) + offset, 
													(unsigned char*)ah + sizeof(RSFrameHead) + offset + ah->FrameSize);

										_aframe_list.push_back(aframe);

										offset += ah->FrameSize;
								
										auto aaaa = ah->FrameSize * 1000 * 1000 * num / (ah->AudioHead.SampleRate * ah->AudioHead.BitsPerSample / 8);
										ah->Pts += aaaa;
										ah->Time += aaaa;
									}
								}
								else
								{
									if (ah->Pts < _last_a_frame)
											ah->Pts = _last_a_frame + 1;
									
									_last_a_frame = ah->Pts;

									_aframe_list.push_back(frame);
								}
							}
						}	
						else
						{
							//printf("[ttttt]FrameType = %c, EncodeType = %d, frameNo = %u, frameSize = %u, pts = %llu\n", 
							//		h->FrameType, h->EncodeType, h->FrameNo, h->FrameSize, h->Pts);
							_vframe_list.push_back(frame);
						}

						while (!_vframe_list.empty() && !_aframe_list.empty())
						{
							//printf("_vframe_list.size() = %d, _aframe_list.size() = %d\n", _vframe_list.size(), _aframe_list.size());

							RSFrameHead* aframe = (RSFrameHead*)(*_aframe_list.begin())->data();
							RSFrameHead* vframe = (RSFrameHead*)(*_vframe_list.begin())->data();

							if (aframe->Pts > vframe->Pts)
							{
								//printf("FrameType = %c, frameNo = %u, frameSize = %u, pts = %llu\n", 
									//vframe->FrameType, vframe->FrameNo, vframe->FrameSize, vframe->Pts);

								go_internal(_ts_producer.input(*_vframe_list.begin(), _segment_frame_mng));
								_vframe_list.erase(_vframe_list.begin());
							}
							else
							{
								//printf("[ttttt]FrameType = %c, frameNo = %u, frameSize = %u, pts = %llu\n", 
									//aframe->FrameType, aframe->FrameNo, aframe->FrameSize, aframe->Pts);

								unsigned int has_hisi_head = 0;
								unsigned short *audio_pack = (unsigned short*)((unsigned char*)aframe + sizeof(RSFrameHead));
								if (audio_pack[0] == 0x0100 && audio_pack[1] == (aframe->AudioHead.PackLen - 4) >> 1)
									has_hisi_head = 4;

								boost::shared_ptr<std::vector<unsigned char> > transcode_aframe = boost::make_shared<std::vector<unsigned char> >();

								if (aframe->EncodeType == AAC)
								{
									//printf("[lineeee] %d, has_hisi_head = %d\n", __LINE__, has_hisi_head);
									transcode_aframe->insert(transcode_aframe->end(), (unsigned char*)aframe, (unsigned char*)aframe + sizeof(RSFrameHead));
									aframe->FrameSize -= has_hisi_head;
									transcode_aframe->insert(transcode_aframe->end(), (unsigned char*)aframe + sizeof(RSFrameHead) + has_hisi_head, (unsigned char*)aframe + sizeof(RSFrameHead) + aframe->FrameSize);
								}
								else
								{
									boost::shared_ptr<std::vector<char> > transcode_aframe_tmp =
									_transcoder.trans((char*)aframe + sizeof(RSFrameHead) + has_hisi_head, 
														aframe->FrameSize - has_hisi_head, 
														aframe);

									if (!transcode_aframe_tmp || transcode_aframe_tmp->empty())
									{
										_aframe_list.erase(_aframe_list.begin());
										continue;
									}

									//printf("[trans ok] FrameType = %c, frameNo = %u, frameSize = %u, pts = %llu\n", 
										//aframe->FrameType, aframe->FrameNo, aframe->FrameSize, aframe->Pts);
							
									aframe->FrameSize = transcode_aframe_tmp->size();

									transcode_aframe->insert(transcode_aframe->end(), (unsigned char*)aframe, (unsigned char*)aframe + sizeof(RSFrameHead));
									transcode_aframe->insert(transcode_aframe->end(), transcode_aframe_tmp->begin(), transcode_aframe_tmp->end());
								}

								go_internal(_ts_producer.input(transcode_aframe, _segment_frame_mng));
								_aframe_list.erase(_aframe_list.begin());
							}
						}

						_frame_producer->get_frame(_handle, std::bind(&Data_producer::on_device_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		#if 0
						while (_aframe_list.begin() != _aframe_list.end())
						{
							RSFrameHead* aframe = (RSFrameHead*)(*_aframe_list.begin())->data();
							if (h->Pts > aframe->Pts)
							{
								unsigned int has_hisi_head = 0;
								unsigned short *audio_pack = (unsigned short*)((unsigned char*)aframe + sizeof(RSFrameHead));
								if (audio_pack[0] == 0x0100 && audio_pack[1] == (aframe->AudioHead.PackLen - 4) >> 1)
									has_hisi_head = 4;

								boost::shared_ptr<std::vector<char> > transcode_aframe_tmp =
									_transcoder.trans((char*)aframe + sizeof(RSFrameHead) + has_hisi_head, 
									aframe->FrameSize - has_hisi_head);

								//static FILE* fp = fopen("audio_test.aac", "wb");
								//fwrite(transcode_aframe_tmp->data(), 1, transcode_aframe_tmp->size(), fp);

								if (transcode_aframe_tmp->empty())
								{
									_aframe_list.erase(_aframe_list.begin());
									continue;
								}

								boost::shared_ptr<std::vector<unsigned char> > transcode_aframe = boost::make_shared<std::vector<unsigned char> >();
								aframe->FrameSize = transcode_aframe_tmp->size();

								transcode_aframe->insert(transcode_aframe->end(), (unsigned char*)aframe, (unsigned char*)aframe + sizeof(RSFrameHead));
								transcode_aframe->insert(transcode_aframe->end(), transcode_aframe_tmp->begin(), transcode_aframe_tmp->end());
								go_internal(_ts_producer.input(transcode_aframe, _segment_frame_mng));
								_aframe_list.erase(_aframe_list.begin());
							}
							else
								break;
						}

						go_internal(_ts_producer.input(frame, _segment_frame_mng));
		#endif
					}

					void on_device_cb(void* data, size_t size)
					{
						boost::shared_ptr<std::vector<unsigned char> > frame = boost::make_shared<std::vector<unsigned char> >();
						frame->insert(frame->begin(), (unsigned char*)data, (unsigned char*)data + size);
						on_device_cb_internal(frame);
					}

				public:
					Stream_id stream_id;

				private:
					bool _dead;
					unsigned long long _tick;
					unsigned long long _seq;
					boost::shared_ptr<frame_producer> _frame_producer;
					std::chrono::steady_clock::time_point _req_tp;
		
					std::string _host;
					TS_producer _ts_producer;
					Segment_frame_mng _segment_frame_mng;
					boost::asio::steady_timer _timer;

					std::list<boost::shared_ptr<std::string> > _m3u8_file;
					std::map<std::string, t_m3u8file_callback> _m3u8file_callback_queue;
					void *_handle;
					std::list<boost::shared_ptr<std::vector<unsigned char> > > _aframe_list;
					std::list<boost::shared_ptr<std::vector<unsigned char> > > _vframe_list;
					transcoder _transcoder;
				};

				class Hls_net : public boost::asio::coroutine, public boost::enable_shared_from_this<Hls_net>, public hl::strand::basic<hls_tag>
				{
				public:
					Hls_net(const boost::shared_ptr<Data_producer>& m3u8, const Stream_id stream_id) :
						_m3u8(m3u8), _timer(get_strand()), _stream_id(stream_id)
					{
						_dead = false;
						_m3u8file = boost::make_shared<std::string>();
						_m3u8file->reserve(1024);
						_is_get_m3u8file = false;
						//HLS_DBG("start net, stream channel %u, stream type %u\n", _stream_id.channel, _stream_id.stream_type);
					}

					~Hls_net()
					{
						//HLS_DBG("stop net, stream channel %u, stream type %u\n", _stream_id.channel, _stream_id.stream_type);
					}

					std::string parse_hls_id(const std::string& uri)
					{
						const char *p = strstr(uri.c_str(), "/");
						if (!p)
							return "";

						for(;;)
						{
							const char *pp = strstr(p, "/");
							if (pp)
							{
								p = pp + 1;
								continue;
							}
						
							const char *p_back = strstr(p, "_live.m3u8");
							if (!p_back)
								return "";

							std::string id;
							id.assign(p, p_back);
							return id;
						}

						return "";
					}

		#include <boost/asio/yield.hpp>

					void hls_service_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
					{
						if (_dead || !result)
						{
							close();
							return;
						}

						reenter(this)
						{
		#ifdef HLS_TEST
							//if (!digest_auth(conn, _add_nest_head))
							//	return;
		#endif
							_conn = conn;

							conn->set_close_notify(HL_STRAND_BIND(&Hls_net::close, shared_from_this()));
		#ifdef HLS_TEST
							//conn->rep.add_header("Authorization-Info", _add_nest_head.c_str());
		#endif
							if (boost::algorithm::iends_with(conn->req.path(), "livetop.m3u8"))
							{
								static const char topm3u8[] =
								"#EXTM3U\r\n#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=100000,CODECS=\"avc1.4d401e\"\r\n";
								static const char top_audio_m3u8[] =
									"#EXTM3U\r\n#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=100000,CODECS=\"avc1.4d401e,mp4a.40.2\"\r\n";

								conn->rep->set_header("Content-Type", "application/x-mpegurl");

								if (_stream_id.has_audio)
								{
									std::string tmp_top_m3u8;
									tmp_top_m3u8.append(top_audio_m3u8).append(_m3u8->get_hls_id()).append("_live.m3u8");
									conn->rep->set_content(tmp_top_m3u8.c_str(), tmp_top_m3u8.size());
								}	
								else
								{
									std::string tmp_top_m3u8;
									tmp_top_m3u8.append(topm3u8).append(_m3u8->get_hls_id()).append("_live.m3u8");
									conn->rep->set_content(tmp_top_m3u8.c_str(), tmp_top_m3u8.size());
								}

								//printf("[hls_tmp_printf Current Time : %ld.%ld] request livetop, uri = %s\n", get_now_time_s(), get_now_time_ms(), conn->req.uri.c_str());

								conn->rep->set_header("Access-Control-Allow-Origin", "*");
								conn->write_reply();
							}
							else if (boost::algorithm::iends_with(conn->req.path(), "_live.m3u8"))
							{
								//printf("[hls_tmp_printf Current Time : %ld.%ld] request m3u8, uri = %s\n", get_now_time_s(), get_now_time_ms(), conn->req.uri.c_str());

 								start_time();

								try
								{
									_if_none_match = boost::lexical_cast<unsigned long long>(conn->req.get_header_value("If-None-Match"));
								}
								catch (boost::bad_lexical_cast&)
								{
									_if_none_match = 0;
								}

								yield _m3u8->get_m3u8_file((size_t)_conn.get(), std::bind(&Hls_net::m3u8file_callback, shared_from_this(), std::placeholders::_1, std::placeholders::_2), parse_hls_id(conn->req.path()));
								_is_get_m3u8file = true;
						

								if (_callback_code == ok)
								{
									conn->rep->set_header("Content-Type", "application/x-mpegurl"/*"application/vnd.apple.mpegurl"*/);
									conn->rep->set_content(_m3u8file->c_str(), _m3u8file->size());
									conn->rep->set_header("ETag", _etag);
								}
								else if (_callback_code == no_data)
								{
									conn->rep->set_code(conn->rep->service_unavailable);
									conn->rep->set_header("Retry-After", "1");
								}
								else if (_callback_code == no_change)
								{
									conn->rep->set_code(conn->rep->not_modified);
								}
								else
								{
									BOOST_ASSERT(false);
								}

								conn->rep->set_header("Access-Control-Allow-Origin", "*");
								conn->write_reply();
							}
							else if (boost::algorithm::iends_with(conn->req.path(), ".ts"))
							{
								//printf("[hls_tmp_printf Current Time : %ld.%ld] request ts, uri = %s\n", get_now_time_s(), get_now_time_ms(), conn->req.uri.c_str());

								yield _m3u8->get_segment(std::bind(&Hls_net::get_segment_callback, shared_from_this(), std::placeholders::_1), parse_seq());
								set_content_length();
								conn->rep->set_header("Content-Type", "video/mp2t");
								conn->rep->set_header("Access-Control-Allow-Origin", "*");
								yield conn->write_reply(HL_STRAND_BIND(&Hls_net::hls_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

								_segment_frame_itor = _segment_frame->begin();
								while (_segment_frame_itor != _segment_frame->end())
								{
									yield conn->write((const char*)(*_segment_frame_itor)->data(), (*_segment_frame_itor)->size(), HL_STRAND_BIND(&Hls_net::hls_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
									_segment_frame_itor++;
								}
							}
							else
							{
								conn->rep->set_code(conn->rep->not_found);
								conn->rep->set_header("Access-Control-Allow-Origin", "*");
								conn->write_reply();
							}

							close();
						}
					}
		#include <boost/asio/unyield.hpp>
				private:
					void start_time()
					{
						_timer.expires_from_now(std::chrono::seconds(12));
						_timer.async_wait(std::bind(&Hls_net::time_handle, shared_from_this()));
					}

					void time_handle()
					{
						if (_is_get_m3u8file || _dead)
							return;

						_callback_code = no_data;
						hls_service_sender(true, _conn, hl::http::server::message_type());
					}

					void set_content_length()
					{
						unsigned int length = 0;
						_segment_frame_itor = _segment_frame->begin();
						while (_segment_frame_itor != _segment_frame->end())
						{
							length += (*_segment_frame_itor)->size();
							_segment_frame_itor++;
						}

						//HLS_DBG("send length = %d\n", length);
						_conn->rep->set_content_length(length);
					}

					unsigned long long parse_seq()
					{
						unsigned long long seq = 0;
						do
						{
							const char *ts_end = strstr(_conn->req.path().c_str(), ".ts");
							if (!ts_end)
								break;

							char ts[16];
							for (unsigned int i = 0; i < 16; i++)
							{
								if ((*(--ts_end)) == '/')
								{
									std::reverse((unsigned char *)ts, (unsigned char*)ts + i);
									ts[i] = '\0';
									break;
								}
							
								ts[i] = (*ts_end);
							}

							//printf("ts = %s\n", ts);

							try
							{
								seq = boost::lexical_cast<unsigned long long>(ts);
								break;
							}
							catch (boost::bad_lexical_cast&)
							{
								std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
								break;
							}
						} while (false);

						return seq;
					}


					void m3u8file_callback(const std::list<boost::shared_ptr<std::string> >& m3u8file, unsigned long long seq/*,const std::string &etag*/)
					{
						if (_dead)
						{
							close();
							return;
						}

						do 
						{
							if (m3u8file.empty())
							{
								_callback_code = no_data;
								break;
							}


							_m3u8file->clear();
							BOOST_AUTO(itor, m3u8file.begin());
							while (itor != m3u8file.end())
							{
								_m3u8file->append(**itor);
								itor++;
							}

							_callback_code = ok;
							_etag.clear();
							_etag = boost::lexical_cast<std::string>(seq);
						} while (false);

						hls_service_sender(true, _conn, hl::http::server::message_type());
					}

					void get_segment_callback(const boost::shared_ptr<t_segment_frame>& segment_frame)
					{
						if (segment_frame->empty() || _dead)
						{
							close();
							return;
						}
						else
						{
							_segment_frame = segment_frame;
							hls_service_sender(true, _conn, hl::http::server::message_type());
						}
					}


				public:
					void close()
					{
						if (!_dead)
						{
							_dead = true;
							_timer.cancel();
							_conn->done(true);
							_conn.reset();
						}
					}

				private:
					bool _dead;
					hl::http::server::connection_ptr _conn;
					boost::shared_ptr<std::string> _m3u8file;
					std::string _etag;
					std::string _add_nest_head;
					boost::shared_ptr<Data_producer> _m3u8;
					std::list<boost::shared_ptr<std::vector<unsigned char> > >::iterator _segment_frame_itor;
					boost::shared_ptr<t_segment_frame> _segment_frame;
					boost::asio::steady_timer _timer;
					unsigned long long _if_none_match;
					bool _is_get_m3u8file;
		
				public:
					Stream_id _stream_id;

					enum
					{
						ok,
						no_data,
						no_change
					}_callback_code;
				};

				struct Producer_maneger : public hl::strand::basic<hls_tag>
				{
					Producer_maneger() : _is_pause(true)
					{

					}

					static Producer_maneger& default_instance()
					{
						static Producer_maneger o_o;
						return o_o;
					}

					void init(unsigned int max_stream)
					{
						HL_STRAND_ENSURE(&Producer_maneger::init, this, max_stream);
						_max_stream = max_stream;
					}

					void clear()
					{
						BOOST_ASSERT(_streams.size() <= _max_stream);

				
						for (BOOST_AUTO(itor, _streams.begin()); itor != _streams.end();)
						{
							if (itor->lock())
								itor->lock()->close();
							itor++;
						}
					

						for (BOOST_AUTO(itor, _hls_net.begin()); itor != _hls_net.end();)
						{
							if (itor->lock())
								itor->lock()->close();

							itor++;
						}

						_streams.clear();
						_hls_net.clear();
					}

					boost::shared_ptr<Data_producer> get_producer(Stream_id& stream)
					{
						BOOST_ASSERT(_streams.size() <= _max_stream);
						for (BOOST_AUTO(itor, _streams.begin()); itor != _streams.end();)
						{
							if (!itor->lock())
								itor = _streams.erase(itor);
							else
								itor++;
						}

						BOOST_AUTO(itor, _streams.begin());
						while (itor != _streams.end())
						{
							boost::shared_ptr<Data_producer> shared_dp = itor->lock();
							if ((shared_dp->stream_id.channel == stream.channel) && (shared_dp->stream_id.stream_type == stream.stream_type))
							{
								//if (stream.stream_type == 1)
								hls::notify(stream.channel, stream.stream_type, true);
								stream.has_audio = hls::stream_has_audio(stream.channel, stream.stream_type);
								return shared_dp;
							}

							itor++;
						}

						if (_streams.size() == _max_stream)
						{
							BOOST_AUTO(check_itor, _streams.begin());
							while (check_itor != _streams.end())
							{
								boost::shared_ptr<Data_producer> shared_dp = check_itor->lock();
								if (shared_dp->check_close(std::chrono::steady_clock::now())) // óD
								{
									_streams.erase(check_itor);
									break;
								}

								check_itor++;
							}
						}
					
						if (_streams.size() < _max_stream)
						{
							//if (stream.stream_type == 1)
							hls::notify(stream.channel, stream.stream_type, true);
							stream.has_audio = hls::stream_has_audio(stream.channel, stream.stream_type);
							boost::shared_ptr<Data_producer> t = boost::make_shared<Data_producer>(stream);
							t->go();
							_streams.push_back(t);
							return t;
						}

						return boost::shared_ptr<Data_producer>();
					}

					void pause(const std::function<void()>& cb)
					{
						HL_STRAND_ENSURE(&Producer_maneger::pause, this, cb);
						_is_pause = true;
						clear();

						if (cb)
							cb();
					}

					void hls_net_instance(const hl::http::server::connection_ptr& conn)
					{
						HL_STRAND_ENSURE(&Producer_maneger::hls_net_instance, this, conn);

						do
						{
							if (_is_pause)
							{
								if (!hls::continue_hls_server())
								{
									conn->rep->set_code(conn->rep->service_unavailable);
									break;
								}

								_is_pause = false;
							}

							Stream_id s;
 							if (!pares(conn->req.path().c_str(), s))
 							{
								conn->rep->set_code(conn->rep->not_found);
 								break; 
 							}

							if (s.channel == 0)
							{
								conn->rep->set_code(conn->rep->not_found);
 								break;
							}

							if (s.channel > 0)
							{
								s.channel--;
							}

							boost::shared_ptr<Data_producer> dp = get_producer(s);
					
							if (dp)
							{
								for (BOOST_AUTO(itor, _hls_net.begin()); itor != _hls_net.end();)
								{
									if (!itor->lock())
										itor = _hls_net.erase(itor);
									else
										itor++;
								}

								boost::shared_ptr<Hls_net> hn = boost::make_shared<Hls_net>(dp, s);
								_hls_net.push_back(hn);
								hn->hls_service_sender(true, conn, hl::http::server::message_type());
								return;
							}

							conn->rep->set_code(conn->rep->service_unavailable);
						} while (false);
				
						conn->rep->set_header("Access-Control-Allow-Origin", "*");
						conn->write_reply();
						conn->done(false);
					}
				private:

					bool pares(const char *src, Stream_id &dst)
					{
						unsigned char channel[65];
						memset(channel, 0, 65);
						char tmp_channel[65] = { 0 };
						std::string str_src(src);
						std::string str_dts = deescapeURL(str_src);
						int n = sscanf(str_dts.c_str(), "/hls/live/%64s", tmp_channel);
						const char *q = strstr(tmp_channel, "/");
						if (!q || n != 1)
							return false;

						memcpy(channel, tmp_channel, q - tmp_channel);
						n += sscanf(q, "/%u/", &dst.stream_type);

						//if (n != 2)
						//	return false;

						bool has_channel = false;
						dst.channel = hls::get_channel(channel, has_channel, dst.stream_type);
						return has_channel;
					}

					bool _is_pause;
					std::list<boost::weak_ptr<Data_producer> > _streams;
					std::list<boost::weak_ptr<Hls_net> > _hls_net;
					unsigned int _max_stream;
				};

				static bool digest_auth(const hl::http::server::connection_ptr& conn, std::string &s)
				{
					bool is_invok_auth2 = false;
					user_auth::auth_result_2 ar2 = digest_server::authenticate(conn->req.get_header_value("authorization"), s, conn->req.method(), conn->remote_ip(), is_invok_auth2, parse_details::rfc2617, parse_details::protocol::onvif);
					if (ar2.result != user_auth::RES_OK)
					{
						if (is_invok_auth2)
							conn->rep->set_code(conn->rep->bad_request);
						else
						{
							conn->rep->set_code(conn->rep->unauthorized);
							conn->rep->set_header("WWW-Authenticate", s.c_str());
						}

						conn->rep->set_header("Access-Control-Allow-Origin", "*");
						conn->write_reply(NULL, false);
						return false;
					}

					return true;
				}

				static void on_data_callback(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					if (!result)
						return;

					Producer_maneger::default_instance().hls_net_instance(conn);
				}

				static void hls_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, bool need_auth)
				{
					if (need_auth)
					{
						std::string add_nest_head;
						if (!digest_auth(conn, add_nest_head))
							return;

						conn->rep->set_header("Authorization-Info", add_nest_head.c_str());
					}

					conn->set_data_callback(HL_STRAND_BIND(on_data_callback, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					conn->auth_result(true, true);
				}

				static void pause_hls_server_internal(const std::function<void()>& cb)
				{
					Producer_maneger::default_instance().pause(cb);
				}
			}

			void pause_hls_server(const std::function<void()>& cb)
			{
				detail::pause_hls_server_internal(cb);
			}

			//URL : http://ip:port/hls/live/1/0/livetop.m3u8
			//URL : http://ip:port/hls/live/1/0/live.m3u8
			//URL : http://ip:port/hls/live/1/0/1.ts
			void register_hls_service(bool is_internal, unsigned int max_stream, bool need_auth, const std::vector<std::string>& server_name)
			{
				std::cout << "[" << __FILE__ << "]" << "welcome to use hls library!!! (V171221)" << std::endl;
				detail::Producer_maneger::default_instance().init(max_stream);
				hl::http::server::register_request_handler("/hls/live", HL_STRAND_BIND(detail::hls_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, need_auth), is_internal, 1024 * 1024, false, need_auth, server_name);
			}
		}
	}
}

#ifdef _WIN32
#pragma warning(pop)
#endif
