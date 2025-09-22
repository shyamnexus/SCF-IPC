#pragma once
#include <boost/smart_ptr/enable_shared_from_this.hpp>
#include <boost/asio/ip/tcp.hpp>

#include <boost/asio/steady_timer.hpp>
#include <boost/asio/buffer.hpp>
#include <map>
#include <queue>
#include <thread>
#include <private_protocol/net_stream.h>
#include <hl/mutex.h>
#include <securec/securec.h>
#include <boost/lexical_cast.hpp>
#include <boost/container/vector.hpp>
#include "hl/json.h"
#include "hl/crypto/aes_256_gcm.h"
#include <iostream>
#include <rs_common/RSFrame.h>
#include "rs_buffer/rs_buffer.h"
#include "rs_common/rfsframe.h"
#include <hl/expiration.h>
#include <web/login/login.h>
#include <web/key_manager/key_manager.h>
#include <hl/crypto/hex.h>
#include "usermanage.h"
#define PRIVATE_PRINT(pszModeName, pszFmt, ...)                                                       \
	do                                                                                                \
	{                                                                                                 \
		fprintf(stderr, "[%s][%s] line[%d] " pszFmt, pszModeName, __func__, __LINE__, ##__VA_ARGS__); \
		fflush(stderr);                                                                               \
	} while (0)

#define DBG_PRIVATE 5
#define DBG_PRIVATE_ERR 1
#define DBG_PRIVATE_DBG 6

#if (DBG_PRIVATE == 0)
#define PRIVATE_DBG_PRINT(u32Level, pszFmt, ...)
#else
#define PRIVATE_DBG_PRINT(u32Level, pszFmt, ...)                 \
	do                                                           \
	{                                                            \
		if (DBG_PRIVATE >= u32Level)                             \
		{                                                        \
			PRIVATE_PRINT("PRIVATE_NET", pszFmt, ##__VA_ARGS__); \
		}                                                        \
	} while (0)
#endif

namespace private_protocol
{
	namespace __detail
	{
		// struct __stream_stag
		// typedef hl::strand::basic<__stream_stag> cpu_stream;
		using boost::asio::ip::tcp;
		struct backend_t
		{
			typedef std::pair<boost::asio::io_context *, std::string> thread_param_type;
			std::vector<std::shared_ptr<boost::asio::io_context>> _io_contexts;
			static
#ifdef _WIN32
				DWORD WINAPI
				thread_fun(void *p)
			{
				static_cast<boost::asio::io_context *>(p)->run();
				return 0;
			}
#else
				void *
				thread_fun(void *p)
			{

				thread_param_type *pp = (thread_param_type *)p;

				prctl(PR_SET_NAME, pp->second.c_str());

				__HL_CALL_STACK_THREAD(pp->second.c_str());
				pp->first->run();
				return 0;
			}
#endif

			backend_t()
			{
				size_t thread_num = std::thread::hardware_concurrency() * 2;
				do
				{
					_io_contexts.emplace_back(std::make_shared<boost::asio::io_context>());
					boost::asio::io_context *_ioc = _io_contexts.back().get();
					_ioc->get_executor().on_work_started();
#ifdef _WIN32
					CreateThread(NULL, 0, &thread_fun, _ioc, 0, NULL);
#else
					char namebuf[16] = {0};
					sprintf_s(namebuf, sizeof(namebuf),"stream_serv_%d", thread_num);
					thread_param_type *p = new thread_param_type(_ioc, std::string(namebuf));
					pthread_t h;
					pthread_create(&h, NULL, &thread_fun, p);
#endif
				} while (--thread_num);
			}
			~backend_t() {}
			static backend_t &get_backend()
			{
				static backend_t ss_backend;
				return ss_backend;
			}
			static int thread_num()
			{
				return get_backend()._io_contexts.size();
			}
			static std::shared_ptr<boost::asio::io_context> get_io_context(unsigned id)
			{
				return get_backend()._io_contexts[id % thread_num()];
			}
		};
		class ThreadBalancer
		{
		private:
			std::vector<int> _object_counts;
			hl::mutex _mx;

		public:
			ThreadBalancer(int R) : _object_counts(R, 0)
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ThreadBalancer init, threads num: %d\n", R);
			}
			int getThreadId()
			{
				hl::mutex::scoped_lock lock(_mx);
				int tmp = _object_counts[0];
				int j = 0;
				  
				for (unsigned int i = 1; i < _object_counts.size(); i++)
				{
					if (_object_counts[i] < tmp)
					{
						j = i;
						tmp = _object_counts[i];
					}
				}
				  
				_object_counts[j]++;
				PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, "threadid %d, threads num: %d\n", j, _object_counts[j]);
				return j;
			}

			void remove_Object(int threadId)
			{
				hl::mutex::scoped_lock lock(_mx);
				  
				_object_counts[threadId]--;
			}

			static ThreadBalancer &getInstance()
			{
				static ThreadBalancer instance(backend_t::thread_num());
				return instance;
			}
		};
#define STREAM_THREAD_ENSURE(...)                         \
	if (!_ioc->get_executor().running_in_this_thread())   \
	{                                                     \
		boost::asio::post(*_ioc, std::bind(__VA_ARGS__)); \
		return;                                           \
	}

		typedef enum
		{
			MsgNetPreview = 1,
			MsgNetPlayback = 2,
			MsgNetDownload,
			MsgNetFrameSendComplete,
			MsgNetNeedMoreFrame,
			MsgNetNoFrameData,
			MsgNetFileEnd,
			MsgNetFrameData,
			MsgNetHeartBeat,
			MsgNetSayHello,
			MsgNetDualtalk,
			MsgNetBreakDowload, // 12
			MsgNetUnkown,
		} net_msg_type_E;

		enum
		{
			re_ok = 200,
			re_session_id_not_found = 400,
			re_check_id_not_found = 401,
			re_key_id_not_found,
			re_json_format_invalid,
			re_no_frame_data,
			re_dec_failed,
			re_msg_type_error,
			re_get_rand_id_failed,
			re_no_authority,
			re_no_resource,
			re_close_direct,
			re_talk_busy,
			re_talk_fail,
			re_no_bandwidth,
			re_playback_mutex,
		};

		typedef enum
		{
			STREAM_TYPE_MAIN = 0,
			STREAM_TYPE_SUB,
			STREAM_TYPE_MOBILE,
			STREAM_TYPE_DUALTALK_WITH_DEV,
			STREAM_TYPE_ZEROCH,
			STREAM_TYPE_REPORT,
			STREAM_TYPE_DUALTALK_WITH_IPC,
			STREAM_TYPE_PVIEWMAX
		} STREAMTYPE_E;

		typedef enum
		{
			PLAY_REVERSE_I_SIZ = -7,
			PLAY_REVERSE_I_FIVE = -6,
			PLAY_REVERSE_I_FOUR,
			PLAY_REVERSE_I_THREE,
			PLAY_REVERSE_I_TWO,
			PLAY_REVERSE_I_ONE,				// reverse one I frame
			PLAY_REVERSE_I_CONTINUOUS = -1, // reverse I frame
			PLAY_TYPE_NORMAL = 0,			// all I frame and P frame
			PLAY_TYPE_I_CONTINUOUS = 1,		// Continuous I frame
			PLAY_TYPE_I_SKIP_ONE = 2,		// Skip one I frame
			PLAY_TYPE_I_SKIP_TWO = 3,		// Skip two I frame
			PLAY_TYPE_I_SKIP_THREE = 4,		// Skip three I frame
			PLAY_TYPE_I_SKIP_FOUR = 5,		// Skip four I frame
			PLAY_TYPE_I_SKIP_FIVE = 6,		// Skip five I frame
			PLAY_TYPE_I_SKIP_SIX = 7,		// Skip six I frame
			PLAY_TYPE_I_SKIP_SEVEN = 8,		// Skip seven I frame
			PLAY_TYPE_I_SKIP_EIGHT = 9,		// Skip eight I frame
		} PlaySpeedCtrl_E;

		typedef std::function<void()> notify_cbfun;

		struct cnet_session_node
		{
			std::string check_id;
			boost::container::vector<unsigned char> encdec_key;

			std::string login_id;
			std::string key_id;
			std::string client_ip;
			std::string req_param;
			notify_cbfun close_func;
			// notify_cbfun timer_func;
			bool is_working;
			int user_id;
			unsigned int tcount;
			int bussine_type;
			cnet_session_node()
			{
				is_working = false;
				user_id = -1;
				tcount = 0;
				bussine_type = MsgNetUnkown;
			}
		};
		class cnet_session_manage : public hl::strand::cpu
		{
		public:
			boost::asio::steady_timer _ctimer;
			std::map<std::string, cnet_session_node> _snode;
			unsigned short _session_time_out;
			hl::mutex _m;

			cnet_session_manage() : _ctimer(get_strand())
			{
				_session_time_out = 60;
				start_timer();
			}

			void on_timer()
			{
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it, tmp;
				for (it = _snode.begin(); it != _snode.end();)
				{
					// it->second.timer_func();

					tmp = it++;
					if (++(tmp->second.tcount) >= _session_time_out)
					{
						_snode.erase(tmp);
					}
				}
				start_timer();
			}
			void start_timer()
			{
				_ctimer.expires_from_now(std::chrono::seconds(1));
				_ctimer.async_wait(std::bind(&cnet_session_manage::on_timer, this));
			}
			bool insert_session_node(std::string &sid, cnet_session_node &cnode)
			{
				hl::mutex::scoped_lock lock(_m);
				BOOST_AUTO(Insert_Pair, _snode.insert(std::pair<std::string, cnet_session_node>(sid, cnode)));
				if (Insert_Pair.second == true)
				{
					return true;
				}
				else
				{
					return false;
				}
			}

			bool reset_tcount(const std::string &sid)
			{
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it;
				it = _snode.find(sid);
				if (it != _snode.end())
				{
					it->second.tcount = 0;
					return true;
				}
				return false;
			}

			void earse_sid(const std::string &sid)
			{
				HL_STRAND_ENSURE(&cnet_session_manage::earse_sid, this, sid)
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it;
				it = _snode.find(sid);

				if (it != _snode.end())
				{
					if (it->second.close_func)
						it->second.close_func();
					_snode.erase(it);
				}
			}

			bool reset_state(std::string &sid)
			{
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it;
				it = _snode.find(sid);
				if (it != _snode.end())
				{
					it->second.is_working = false;
					it->second.close_func = NULL;
					// it->second.timer_func = NULL;
					it->second.req_param.clear();
					return true;
				}
				return false;
			}

			void set_bussine_type(std::string &sid, int tp)
			{
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it;
				it = _snode.find(sid);
				if (it != _snode.end())
					it->second.bussine_type = tp;
			}

			bool had_client_playbackordownload(std::string &sid)
			{
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it, sit;
				sit = _snode.find(sid);
				if (it == _snode.end())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "sid=%s notfind\n", sid.c_str());
					return false;
				}
				for (it = _snode.begin(); it != _snode.end(); it++)
				{
					if ((it->second.bussine_type == MsgNetPlayback || it->second.bussine_type == MsgNetDownload) && it->second.is_working)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "playbacksid=%s, login_id=%s, %s\n",
										  sid.c_str(), it->second.login_id.c_str(), sit->second.login_id.c_str());
						if (it->second.login_id != sit->second.login_id)
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "had clientplayback\n");

							return true;
						}
					}
				}
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "no clientplayback\n");
				return false;
			}

			bool get_sid_info(int &uid, std::string &cid, std::string &loginId, std::string &ip, boost::container::vector<unsigned char> &enckey, notify_cbfun cb, const std::string &sid)
			{
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it;
				it = _snode.find(sid);
				if (it != _snode.end())
				{
					if (it->second.is_working && it->second.close_func)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "close-same-sid=%s, \n", sid.c_str());

						it->second.close_func();
					}
					enckey = it->second.encdec_key;
					cid = it->second.check_id;
					loginId = it->second.login_id;
					uid = it->second.user_id;
					ip = it->second.client_ip;
					it->second.is_working = true;
					it->second.close_func = cb;

					return true;
				}
				return false;
			}
			bool find_req_param(const std::string &req_param, std::string &outsid, std::string &login_id)
			{
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it;
				for (it = _snode.begin(); it != _snode.end(); it++)
				{
					if (it->second.req_param == req_param && it->second.login_id == login_id)
					{
						outsid = it->first;
						return true;
					}
				}
				return false;
			}

			void update_req_param(const std::string &sid, const std::string &req_param)
			{
				hl::mutex::scoped_lock lock(_m);
				std::map<std::string, cnet_session_node>::iterator it;
				it = _snode.find(sid);
				if (it != _snode.end())
				{
					it->second.req_param = req_param;
				}
			}

			static cnet_session_manage &instance()
			{
				static cnet_session_manage s_instance;
				return s_instance;
			}
		};
		//
		// 		class tick_transfer_all_t
		// 		{
		// 			boost::shared_ptr<unsigned long long> _tick;
		// 		public:
		// 			tick_transfer_all_t(const boost::shared_ptr<unsigned long long>& tick) : _tick(tick)
		// 			{
		//
		// 			}
		//
		// 			typedef std::size_t result_type;
		// 			std::size_t operator()(const boost::system::error_code& err, std::size_t size)
		// 			{
		// 				*_tick = 0;
		// 				return boost::asio::transfer_all()(err, size);
		// 			}
		// 		};

		inline bool enc_msg_body(const hl::shared_buffer &hstr, const hl::shared_buffer &bstr, hl::shared_buffer &outbuf, boost::container::vector<unsigned char> &vkid)
		{
			if (vkid.empty())
				return true;
			hl::buffer_view thdd(hstr.data(), hstr.size());

			boost::container::vector<hl::buffer_view> vaad;

			vaad.push_back(thdd);
			std::size_t enc_len = hl::crypto::aes_256_gcm::encrypt_out_len(bstr.size());

			unsigned char *pout = static_cast<unsigned char *>(outbuf.allocate(enc_len));
			if (!pout)
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "enc failed\n");
				return false;
			}
			std::size_t enc_ret = hl::crypto::aes_256_gcm::encrypt(
				vkid.data(), vkid.size(),
				bstr.data(), bstr.size(),
				pout, enc_len, vaad);
			if (!enc_ret)
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "enc failed\n");
				return false;
			}

			return true;
		}

		class msg_buf
		{
		public:
			enum
			{
				e_enc_len = 256,
				e_max_req_msg_len = 1024,
				e_max_data_len = 1024 * 1024,
				e_msg_tag = 1733578829 // "MPTg"
			};

		private:
			struct msg_prefix
			{
				unsigned int tag, header_len, json_body_len, total_len;
				msg_prefix() : tag(e_msg_tag), header_len(0), json_body_len(0), total_len(0)
				{
				}

				bool is_valid_req()
				{
					return (tag == e_msg_tag && header_len && json_body_len && header_len + json_body_len <= e_max_req_msg_len && total_len <= e_max_data_len);
				}
			} _prefix;

			hl::shared_buffer _header;
			hl::shared_buffer _json_body;
			hl::shared_buffer _enc_data;
			hl::shared_buffer _data;

			bool allocate_buf(unsigned int len, hl::shared_buffer &sb, boost::asio::mutable_buffer &mb)
			{
				void *p = sb.allocate(len);
				if (!p)
					return false;
				mb = boost::asio::buffer(p, len);
				return true;
			}

		public:
			boost::asio::mutable_buffer get_prefix_buf()
			{
				return boost::asio::buffer(&_prefix, sizeof(_prefix));
			}

			bool prepare_for_recv_msg(boost::container::vector<boost::asio::mutable_buffer> &buffers)
			{
				if (!_prefix.is_valid_req())
					return false;
				if (_prefix.total_len > _prefix.header_len + _prefix.json_body_len)
				{
					buffers.resize(3);
					return (allocate_buf(_prefix.header_len, _header, buffers[0]) && allocate_buf(_prefix.json_body_len, _json_body, buffers[1]) && allocate_buf(_prefix.total_len - (_prefix.header_len + _prefix.json_body_len), _enc_data, buffers[2]));
				}
				else
				{
					buffers.resize(2);
					return (allocate_buf(_prefix.header_len, _header, buffers[0]) && allocate_buf(_prefix.json_body_len, _json_body, buffers[1]));
				}
			}

			const hl::shared_buffer &get_header() const
			{
				return _header;
			}

			const hl::shared_buffer &get_body() const
			{
				return _json_body;
			}
			const hl::shared_buffer &get_enc_data() const
			{
				return _enc_data;
			}
			hl::shared_buffer &get_enc_data()
			{
				return _enc_data;
			}

			const hl::shared_buffer &get_data() const
			{
				return _data;
			}
			hl::shared_buffer &get_data()
			{
				return _data;
			}
			hl::shared_buffer &get_header()
			{
				return _header;
			}

			hl::shared_buffer &get_body()
			{
				return _json_body;
			}

			bool set_msg(const hl::shared_buffer &header, const hl::shared_buffer &body, boost::container::vector<unsigned char> &enc_dec_key)
			{
				_prefix.header_len = static_cast<unsigned int>(header.size());
				_header = header;
				if (!enc_dec_key.empty())
				{
					hl::shared_buffer outbuf;
					if (!enc_msg_body(header, body, outbuf, enc_dec_key))
						return false;
					_prefix.json_body_len = static_cast<unsigned int>(outbuf.size());
					_json_body = outbuf;
				}
				else
				{
					_prefix.json_body_len = static_cast<unsigned int>(body.size());
					_json_body = body;
				}
				_prefix.total_len = _prefix.json_body_len + _prefix.header_len;
				return true;
			}

			bool set_msg(const hl::shared_buffer &header, const hl::shared_buffer &json_body, const hl::shared_buffer &need_enc_data, const hl::shared_buffer &data, boost::container::vector<unsigned char> &enc_dec_key)
			{
				_prefix.header_len = static_cast<unsigned int>(header.size());
				_header = header;
				if (!enc_dec_key.empty())
				{
					hl::shared_buffer outbuf, outbuf2;
					if (!enc_msg_body(header, json_body, outbuf, enc_dec_key))
						return false;
					_prefix.json_body_len = static_cast<unsigned int>(outbuf.size());
					_json_body = outbuf;

					if (need_enc_data.size() > 0)
					{
						if (!enc_msg_body(header, need_enc_data, outbuf2, enc_dec_key))
							return false;
					}
					_prefix.total_len = static_cast<unsigned int>(outbuf2.size()) + _prefix.json_body_len + static_cast<unsigned int>(data.size()) + _prefix.header_len;
					_enc_data = outbuf2;
					_data = data;
				}
				else
				{
					_prefix.json_body_len = json_body.size();
					_json_body = json_body;
					_prefix.total_len = _prefix.json_body_len + static_cast<unsigned int>(data.size()) + _prefix.header_len;
					_data = data;
				}
				return true;
			}
			boost::container::vector<boost::asio::const_buffer> _send_mb;
			void adjuest_send_mb(std::size_t sendlen)
			{
				std::size_t len = 0, offsetlen = 0;
				bool calc = true;
				boost::container::vector<boost::asio::const_buffer> tmp_mb;
				tmp_mb.reserve(5);
				auto it = _send_mb.begin();
				for (; it != _send_mb.end(); it++)
				{
					if (calc)
					{
						len += it->size();
						if (sendlen <= len)
						{
							offsetlen = len - sendlen;
							calc = false;
						}
						if (offsetlen == 0)
							continue;
					}
					if (!calc)
					{
						if (offsetlen > 0)
						{
							boost::asio::const_buffer cbuf((const char *)it->data() + (it->size() - offsetlen), offsetlen);
							tmp_mb.push_back(cbuf);
							offsetlen = 0;
						}
						else
						{
							boost::asio::const_buffer cbuf(it->data(), it->size());
							tmp_mb.push_back(cbuf);
						}
					}
				}
				_send_mb.clear();
				if (!calc)
					_send_mb = tmp_mb;
			}

			boost::container::vector<boost::asio::const_buffer> prepare_for_send_msg()
			{
				_send_mb.reserve(5);
				boost::asio::const_buffer b1(&_prefix, sizeof(_prefix));
				_send_mb.push_back(b1);
				boost::asio::const_buffer b2(_header.data(), _header.size());
				_send_mb.push_back(b2);
				boost::asio::const_buffer b3(_json_body.data(), _json_body.size());
				_send_mb.push_back(b3);
				if (_enc_data.size() > 0)
				{
					boost::asio::const_buffer b4(_enc_data.data(), _enc_data.size());
					_send_mb.push_back(b4);
				}
				if (_data.size() > 0)
				{
					boost::asio::const_buffer b5(_data.data(), _data.size());
					_send_mb.push_back(b5);
				}

				return _send_mb;
			}
		};

		inline bool dec_msg_body(msg_buf &mbuf, boost::container::vector<unsigned char> &kid)
		{
			if (kid.empty())
				return true;
			hl::buffer_view thdd(mbuf.get_header().data(), mbuf.get_header().size());

			boost::container::vector<hl::buffer_view> vaad;

			vaad.push_back(thdd);

			std::size_t dec_ret = hl::crypto::aes_256_gcm::decrypt(
				kid.data(), kid.size(),
				mbuf.get_body().data(), mbuf.get_body().size(),
				const_cast<void *>(mbuf.get_body().data()), mbuf.get_body().size(),
				vaad);
			if (!dec_ret)
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "dec failed\n");
				return false;
			}
			mbuf.get_body() = hl::shared_buffer(mbuf.get_body().data(), dec_ret, mbuf.get_body());

			return true;
		}

		typedef hl::strand::callback<void()> msg_sended_cb;
		typedef std::function<void()> data_read_timeout_cb;

		struct send_queue_node
		{
			msg_buf msg;
			msg_sended_cb sended_cb;
			bool _close_delay;
			send_queue_node()
			{
				_close_delay = false;
			}
		};
		typedef std::function<void(unsigned int, const msg_buf &)> msg_handle_cbfun;
		class base_link;
		typedef boost::shared_ptr<base_link> base_link_ptr;
		struct regist_msg_handle
		{
			typedef std::function<void(const msg_buf &, const std::string &, unsigned short, base_link_ptr)> handle_func;
			std::map<int, handle_func> _msg_handle_map;
			hl::mutex _mtx;
			bool register_msg(int msg_value, const handle_func &f)
			{
				hl::mutex::scoped_lock lock(_mtx);
				BOOST_AUTO(pairib, _msg_handle_map.insert(std::pair<int, handle_func>(msg_value, f)));
				if (!pairib.second)
					return false;
				return true;
			}

			static regist_msg_handle &instance()
			{
				static regist_msg_handle s_instance;
				return s_instance;
			}
		};

		class base_link : public boost::enable_shared_from_this<base_link>
		{
			bool _dead;
			bool _is_writing;
			unsigned long long _send_heartbeat_tick;
			bool _has_recved_hello;
			bool _will_be_closed;
			bool _business_has_started;
			int _business_type;
			msg_handle_cbfun _cbfun;
			notify_cbfun _close_cbfunc;
			data_read_timeout_cb _read_timeout_cb;
			std::queue<send_queue_node> _send_queue;
			msg_buf _recv_msg_buf;
			hl::socket::ptr _easy_sock;
			boost::asio::steady_timer _timer;
			unsigned int _read_tick = 0;

			boost::shared_ptr<void> _id_info_ptr;
			hl::expiration::notify_id _notify_key_id;
			hl::expiration::notify_id _notify_login_id;
			std::string _req_param;

		public:
			int _thread_id = 0;
			std::string _login_id;
			boost::container::vector<unsigned char> _encdec_key;
			std::string _session_id;
			std::string _key_id;
			std::string _check_id;
			unsigned int _mseq;
			int _user_index;
			unsigned int _read_data_tick;
			std::shared_ptr<boost::asio::io_context> _ioc;

			base_link(const hl::socket::ptr &sptr, int thread_id)
				: _easy_sock(sptr), _timer(*backend_t::get_io_context(thread_id))
			{
				_dead = false;
				_is_writing = false;
				_send_heartbeat_tick = 0;
				_has_recved_hello = false;
				_will_be_closed = false;
				_business_has_started = false;
				_cbfun = NULL;
				_close_cbfunc = NULL;
				_mseq = 0;
				_user_index = -1;
				_business_type = MsgNetUnkown;
				_read_data_tick = 0;
				_thread_id = thread_id;
				_ioc = backend_t::get_io_context(thread_id);
			}
			~base_link()
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "bye bye, _session_id=%s, this=%p, _business_type=%d,tid=%d\n", _session_id.c_str(), this, _business_type, _thread_id);
				ThreadBalancer::getInstance().remove_Object(_thread_id);
			}
			void set_read_timeout_cb(data_read_timeout_cb cbf)
			{
				STREAM_THREAD_ENSURE(&base_link::set_read_timeout_cb, shared_from_this(), cbf);
				if (_dead)
					return;
				_read_timeout_cb = cbf;
			}

			void set_msghandle_cb(msg_handle_cbfun cbf)
			{
				STREAM_THREAD_ENSURE(&base_link::set_msghandle_cb, shared_from_this(), cbf);
				if (_dead)
					return;
				_cbfun = cbf;
			}
			void set_close_cbfunc(notify_cbfun cbf)
			{
				STREAM_THREAD_ENSURE(&base_link::set_close_cbfunc, shared_from_this(), cbf);
				if (_dead)
					return;

				_close_cbfunc = cbf;
			}
			void send_json_msg(int msg_type, int ecode, msg_sended_cb fcb, int ch = -1)
			{
				STREAM_THREAD_ENSURE(&base_link::send_json_msg, shared_from_this(), msg_type, ecode, fcb, ch);
				if (_dead)
					return;
				hl::json::document jhead;
				jhead.AddMember("msg_type", msg_type, jhead.GetAllocator());
				if (_encdec_key.empty())
				{
					jhead.AddMember("result", ecode, jhead.GetAllocator());
				}
				hl::json::string hstr(jhead);

				hl::json::document jbody;
				jbody.AddMember("result", ecode, jbody.GetAllocator());
				if (msg_type == MsgNetDualtalk && ecode == re_ok)
				{
					if (net_interface::need_enc_stream(ch, 3, _login_id) && msg_buf::e_enc_len > 0 && net_interface::protocol_need_encrypto())
						jbody.AddMember("encrypt_length", msg_buf::e_enc_len, jbody.GetAllocator());
					else
						jbody.AddMember("encrypt_length", 0, jbody.GetAllocator());
				}

				hl::json::string bstr(jbody);

				send_queue_node snode;
				if (!snode.msg.set_msg(hstr, bstr, _encdec_key))
					return;

				if (ecode != re_ok)
					_will_be_closed = true;
				if (ecode != re_ok && ecode != re_close_direct)
					snode._close_delay = true;
				snode.sended_cb = fcb;
				start_write(snode);
			}

			void go()
			{
				STREAM_THREAD_ENSURE(&base_link::go, shared_from_this());
				if (_dead)
					return;
				boost::system::error_code ecd;

				_easy_sock->get_sock().non_blocking(true, ecd);
				// if (ecd)
				// 	PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "error =%s\n", ecd.message().c_str());
				// PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, "baselink=%p, port=%d, ip=%s, tid=%d\n", this, _easy_sock->remote_port(), _easy_sock->remote_ip().c_str(), _thread_id);

				go_start();
			}

			void close()
			{
				STREAM_THREAD_ENSURE(&base_link::close, shared_from_this());
				if (_dead)
					return;
				PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

				close_internal();
			}

			void start_write(send_queue_node &snode)
			{
				STREAM_THREAD_ENSURE(&base_link::start_write, shared_from_this(), snode);

				if (_dead)
					return;
				_send_queue.push(snode);
				net_try_write();
			}

			int parse_json_body(const msg_buf &msgbuf, int msgtype)
			{
				hl::json::document hdoc;
				if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(static_cast<const char *>(msgbuf.get_body().data()), msgbuf.get_body().size()).HasParseError())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "this=%p,josn=%s\n", this, (const char *)msgbuf.get_body().data());
					return re_json_format_invalid;
				}
				if (!hdoc.IsObject())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "this=%p,josn=%s\n", this, (const char *)msgbuf.get_body().data());

					return re_json_format_invalid;
				}
				if (_has_recved_hello)
				{
					std::string check_id;
					hl::json::get(hdoc, "check_id", check_id);

					if (_check_id != check_id)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ckeckid error,_mseq=%u,  type=%d, mycid=%s, remotecid=%s\n", _mseq, msgtype, _check_id.c_str(), check_id.c_str());

						return re_close_direct;
					}
				}

				unsigned int tseq;
				if (!hl::json::get(hdoc, "seq", tseq))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "this=%p,josn=%s\n", this, (const char *)msgbuf.get_body().data());

					return re_json_format_invalid;
				}
				if (_has_recved_hello)
				{
					if (_mseq + 1 != tseq)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "seq error,_mseq=%u, tseq=%u , type=%d\n", _mseq, tseq, msgtype);
						return re_close_direct;
					}
				}
				_mseq = tseq;
				return re_ok;
			}

			void close_same_param_req(const std::string &prefix, int channel, int streamtype, unsigned int type_or_id = 0, unsigned int record_id = 0)
			{
				return;
				STREAM_THREAD_ENSURE(&base_link::close_same_param_req, shared_from_this(), prefix, channel, streamtype, type_or_id, record_id);

				boost::format f("%1%_%2%_%3%_%4%_%5%");
				f % prefix.c_str() % channel % streamtype % type_or_id % record_id;
				std::string old_sid;
				_req_param = f.str();

				if (cnet_session_manage::instance().find_req_param(_req_param, old_sid, _login_id))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "close same req=%s, oldsid=%s\n", _req_param.c_str(), old_sid.c_str());

					cnet_session_manage::instance().earse_sid(old_sid);
				}
				cnet_session_manage::instance().update_req_param(_session_id, _req_param);
			}

		private:
			bool parse_json_head(std::string &kid, std::string &sid, int &msg_type)
			{
				hl::json::document hdoc;
				if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(static_cast<const char *>(_recv_msg_buf.get_header().data()), _recv_msg_buf.get_header().size()).HasParseError())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "dddjson format error=%d\n", hdoc.GetParseError());
					return false;
				}
				if (!hdoc.IsObject())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "json ffformat error,msg\n");
					return false;
				}
				hl::json::get(hdoc, "session_id", sid);

				hl::json::get(hdoc, "key_id", kid);

				if (!hl::json::get(hdoc, "msg_type", msg_type))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "json format 5error,msg=%s\n", static_cast<const char *>(_recv_msg_buf.get_header().data()));
					return false;
				}
				return true;
			}

			bool create_say_hello_resp(std::string &kid, std::string &sid, send_queue_node &snode)
			{
				hl::json::document jhead;
				jhead.AddMember("msg_type", MsgNetSayHello, jhead.GetAllocator());
				hl::json::string hstr(jhead);

				hl::json::document jbody;
				if (!kid.empty())
					jbody.AddMember("key_id", kid, jbody.GetAllocator());
				if (!sid.empty())
					jbody.AddMember("session_id", sid, jbody.GetAllocator());

				jbody.AddMember("check_id", _check_id, jbody.GetAllocator());
				hl::json::string bstr(jbody);
				if (!snode.msg.set_msg(hstr, bstr, _encdec_key))
					return false;
				return true;
			}

			bool handle_say_hello(std::string &kid, std::string &sid)
			{

				if (!kid.empty())
				{
					_id_info_ptr = hl::expiration::get(web::key_manager::get_scope(), kid, _notify_key_id, NULL);
					if (!_id_info_ptr)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "kid not find basethis=%p\n", this);
						send_json_msg(MsgNetSayHello, re_key_id_not_found, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return false;
					}

					web::key_manager::info *key_info = static_cast<web::key_manager::info *>(_id_info_ptr.get());
					if (!key_info || key_info->key.empty())
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "key not find, basethis=%p\n", this);
						send_json_msg(MsgNetSayHello, re_key_id_not_found, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return false;
					}
					_id_info_ptr = hl::expiration::get(web::login::get_scope(), key_info->sesseion_id, _notify_login_id, NULL);
					if (!_id_info_ptr)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "id not find, basethis=%p\n", this);

						send_json_msg(MsgNetSayHello, re_close_direct, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return false;
					}
					else
					{
						web::login::user_info *login_info = static_cast<web::login::user_info *>(_id_info_ptr.get());
						if (_easy_sock->remote_ip() != login_info->peer_ip)
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ip not valide basethis=%p\n", this);

							send_json_msg(MsgNetSayHello, re_close_direct, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
							return false;
						}
					}

					const hl::expiration::expired_notify_t expir_funcb = HL_STRAND_BIND(&base_link::close_earse_sid, shared_from_this());
					hl::expiration::get(web::login::get_scope(), key_info->sesseion_id, _notify_login_id, expir_funcb);

					boost::container::vector<unsigned char> ctmp(hl::crypto::aes_256_gcm::e_key_len, 0);

					if (RAND_bytes(ctmp.data(), hl::crypto::aes_256_gcm::e_key_len) != 1)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "get randbyte error,basethis=%p\n", this);
						send_json_msg(MsgNetSayHello, re_get_rand_id_failed, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return false;
					}

					_check_id = hl::crypto::hex::encode(ctmp);
					cnet_session_node cnode;

					cnode.check_id = _check_id;
					cnode.login_id = key_info->sesseion_id;

					if (net_interface::protocol_need_encrypto())
						cnode.encdec_key = key_info->key;
					cnode.is_working = false;
					cnode.close_func = HL_STRAND_BIND(&base_link::close_internal, shared_from_this());
					// cnode.timer_func = HL_STRAND_BIND(&base_link::on_timer, shared_from_this());
					if (net_interface::protocol_need_encrypto())
						_encdec_key = key_info->key;

					_login_id = key_info->sesseion_id;
					_user_index = boost::lexical_cast<int>(key_info->user_id.data(), key_info->user_id.size());
					cnode.user_id = _user_index;
					cnode.key_id = kid;
					cnode.client_ip = _easy_sock->remote_ip();
					_key_id = kid;

					boost::container::vector<unsigned char> tmp_id(hl::crypto::aes_256_gcm::e_key_len, 0);

					if (RAND_bytes(tmp_id.data(), hl::crypto::aes_256_gcm::e_key_len) != 1)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "get randbyte error basethis=%p\n", this);
						send_json_msg(MsgNetSayHello, re_get_rand_id_failed, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return false;
					}
					sid = hl::crypto::hex::encode(tmp_id);

					if (!cnet_session_manage::instance().insert_session_node(sid, cnode))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "sid exist, basethis=%p\n", this);
						send_json_msg(MsgNetSayHello, re_get_rand_id_failed, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return false;
					}
					_session_id = sid;
				}
				else
				{
					if (sid.empty())
					{
						close_internal();
						return false;
					}
					std::string cip;
					if (!cnet_session_manage::instance().get_sid_info(_user_index, _check_id, _login_id, cip, _encdec_key, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()), sid))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "sid :%s not find, basethis=%p\n", sid.c_str(), this);
						send_json_msg(MsgNetSayHello, re_session_id_not_found, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return false;
					}
					if (cip != _easy_sock->remote_ip())
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ip not find basethis=%p\n", this);

						send_json_msg(MsgNetSayHello, re_close_direct, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return false;
					}

					cnet_session_manage::instance().reset_tcount(sid);
					_session_id = sid;

					const hl::expiration::expired_notify_t expir_funcb = HL_STRAND_BIND(&base_link::close_earse_sid, shared_from_this());
					hl::expiration::get(web::login::get_scope(), _login_id, _notify_login_id, expir_funcb);
				}
				if (!dec_msg_body(_recv_msg_buf, _encdec_key))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

					close_internal();
					return false;
				}
				int ret = parse_json_body(_recv_msg_buf, MsgNetSayHello);
				if (ret == re_json_format_invalid)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);
					send_json_msg(MsgNetSayHello, re_json_format_invalid, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
					return false;
				}
				else if (ret == re_close_direct)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);
					close_internal();
					return false;
				}

				send_queue_node snd;
				if (!create_say_hello_resp(kid, sid, snd))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

					close_internal();
					return false;
				}

				snd.sended_cb = NULL;
				start_write(snd);
				return true;
			}

			void handle_msg(const boost::system::error_code &error, size_t bytes_transferred)
			{
				STREAM_THREAD_ENSURE(&base_link::handle_msg, shared_from_this(), error, bytes_transferred);
				if (_dead || _will_be_closed)
					return;
				if (error)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);
					close_internal();
					return;
				}
				std::string kid, sid;
				int msg_type = 0;
				if (!parse_json_head(kid, sid, msg_type))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

					send_json_msg(MsgNetSayHello, re_json_format_invalid, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
					return;
				}

				if (!_has_recved_hello)
				{
					if (_easy_sock->is_max_connection_count())
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

						send_json_msg(MsgNetSayHello, re_no_resource, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return;
					}
					if (msg_type != MsgNetSayHello)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

						close_internal();
						return;
					}
					if (!handle_say_hello(kid, sid))
					{
						return;
					}
					_has_recved_hello = true;
					recv_msg();
					return;
				}
				if (!dec_msg_body(_recv_msg_buf, _encdec_key))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

					close_internal();
					return;
				}

				if (msg_type == MsgNetHeartBeat)
				{
					int ret = parse_json_body(_recv_msg_buf, MsgNetHeartBeat);
					if (ret == re_json_format_invalid)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

						send_json_msg(msg_type, re_json_format_invalid, HL_STRAND_BIND(&base_link::close_internal, shared_from_this()));
						return;
					}
					else if (ret == re_close_direct)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

						close_internal();
						return;
					}
					cnet_session_manage::instance().reset_tcount(sid);
					if (_business_type != MsgNetPreview)
						hl::expiration::flush_expired(web::login::get_scope(), _login_id);
					else
					{
						if (net_interface::keep_preview(_user_index))
							hl::expiration::flush_expired(web::login::get_scope(), _login_id);
					}
				}
				else
				{
					if (_cbfun)
					{
						cnet_session_manage::instance().reset_tcount(sid);

						_cbfun(msg_type, _recv_msg_buf);
						recv_msg();
						return;
					}
					if (_business_has_started)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "sid :%s  basethis=%p\n", sid.c_str(), this);
						close_internal();
						return;
					}
					_easy_sock->stop_security_timer();

					regist_msg_handle::instance()._msg_handle_map[msg_type](_recv_msg_buf, _easy_sock->remote_ip(), _easy_sock->remote_port(), shared_from_this());
					cnet_session_manage::instance().set_bussine_type(sid, msg_type);
					_business_has_started = true;
					_business_type = msg_type;
				}
				recv_msg();
			}

			void handle_prefix(const boost::system::error_code &error, size_t bytes_transferred)
			{
				STREAM_THREAD_ENSURE(&base_link::handle_prefix, shared_from_this(), error, bytes_transferred);
				if (_dead)
					return;
				if (error)
				{
					// PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d, ec=%s, port=%d\n",
					// 				  this, _business_type, error.message().c_str(), _easy_sock->remote_port());

					close_internal();
					return;
				}
				boost::container::vector<boost::asio::mutable_buffer> mbuf;
				_read_tick = 0;
				if (!_recv_msg_buf.prepare_for_recv_msg(mbuf))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

					close_internal();
					return;
				}
				start_read(mbuf, HL_STRAND_BIND(&base_link::handle_msg, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void recv_msg()
			{
				if (_dead)
					return;
				start_read(_recv_msg_buf.get_prefix_buf(), HL_STRAND_BIND(&base_link::handle_prefix, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void go_start()
			{

				start_timer();
				recv_msg();
			}

			void close_internal()
			{
				STREAM_THREAD_ENSURE(&base_link::close_internal, shared_from_this());
				if (!_dead)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "client port=%d, basethis=%p\n", _easy_sock->remote_port(), this);
					_dead = true;
					hl::expiration::erase_notify(web::login::get_scope(), _login_id, _notify_login_id);

					if (_close_cbfunc)
						_close_cbfunc();
					cnet_session_manage::instance().reset_state(_session_id);
					while (!_send_queue.empty())
						_send_queue.pop();

					_easy_sock->close();
					//_timer.cancel();
					_cbfun = NULL;
					_close_cbfunc = NULL;
					return;
				}
			}
			void close_earse_sid()
			{
				STREAM_THREAD_ENSURE(&base_link::close_earse_sid, shared_from_this());
				if (_dead)
					return;
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "basethis=%p close sid=%s,reqparam=%s\n", this, _session_id.c_str(), _req_param.c_str());

				cnet_session_manage::instance().earse_sid(_session_id);
			}

			template <typename Buffers, typename F>
			void start_read(const Buffers &buffers, const F &f)
			{
				if (_dead)
					return;
				_easy_sock->async_read(buffers, f);
			}

			void on_write(const boost::system::error_code &error, size_t bytes_transferred)
			{
				STREAM_THREAD_ENSURE(&base_link::on_write, shared_from_this(), error, bytes_transferred);
				if (_dead)
					return;
				if (error)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "start close basethis=%p\n", this);
					close_internal();
					return;
				}
				msg_sended_cb fcb = _send_queue.front().sended_cb;

				_send_queue.pop();
				_is_writing = false;
				net_try_write();

				if (fcb)
					fcb();
			}

			void handle_write(boost::system::error_code ec)
			{
				STREAM_THREAD_ENSURE(&base_link::handle_write, shared_from_this(), ec);
				if (_dead)
					return;
				if (_send_queue.front().msg._send_mb.empty())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "emypt\n");
					net_try_write();
					return;
				}
				if (!ec)
					reactor_write();
				else if (ec == boost::asio::error::would_block)
					_easy_sock->get_sock().async_wait(tcp::socket::wait_write, HL_STRAND_BIND(&base_link::handle_write, shared_from_this(), std::placeholders::_1));
				else
				{
					// PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "basethis=%p close ec=%s\n", this, ec.message().c_str());
					close_internal();
				}
			}
			void reactor_write()
			{
				boost::system::error_code ecd;
				std::size_t len = 0;

				len = _easy_sock->get_sock().write_some(_send_queue.front().msg._send_mb, ecd);

				if (len > 0)
				{
					_send_queue.front().msg.adjuest_send_mb(len);
					if (_send_queue.front().msg._send_mb.empty())
					{
						msg_sended_cb fcb = _send_queue.front().sended_cb;

						_send_queue.pop();
						_is_writing = false;
						net_try_write();

						if (fcb)
							fcb();
					}
					else
					{
						_easy_sock->get_sock().async_wait(tcp::socket::wait_write, HL_STRAND_BIND(&base_link::handle_write, shared_from_this(), std::placeholders::_1));
					}
				}
				else
				{
					_easy_sock->get_sock().async_wait(tcp::socket::wait_write, HL_STRAND_BIND(&base_link::handle_write, shared_from_this(), std::placeholders::_1));
				}
			}
			void net_try_write()
			{
				if (_dead)
					return;
				if (_send_queue.empty() || _is_writing)
				{
					return;
				}

				_is_writing = true;
				if (_send_queue.front()._close_delay)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, "startclose basethis=%p, _business_type=%d\n", this, _business_type);
					_easy_sock->async_write(_send_queue.front().msg.prepare_for_send_msg(), HL_STRAND_BIND(&base_link::on_write, shared_from_this(), std::placeholders::_1, std::placeholders::_2), _send_queue.front()._close_delay);
					return;
				}
				_send_queue.front().msg.prepare_for_send_msg();
				reactor_write();
				if (_will_be_closed)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

					close_internal();
				}
			}

			void on_timer()
			{
				STREAM_THREAD_ENSURE(&base_link::on_timer, shared_from_this());
				if (_dead)
					return;

				start_timer();

				unsigned int c_heartbeat_duration = 5;

				if (++_read_tick > 3 * c_heartbeat_duration)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose basethis=%p, _business_type=%d\n", this, _business_type);

					close_internal();
					return;
				}

				if (++_send_heartbeat_tick >= c_heartbeat_duration)
				{
					_send_heartbeat_tick = 0;
					// PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "param=%s, wite=%d\n", _req_param.c_str(), _is_writing);
					if (!_is_writing)
					{
						send_json_msg(MsgNetHeartBeat, re_ok, NULL);
					}
				}
				if (_read_timeout_cb)
				{
					if (++_read_data_tick > c_heartbeat_duration * 10)
					{
						_read_data_tick = 0;
						_read_timeout_cb();
					}
				}
			}
			void start_timer()
			{
				_timer.expires_from_now(std::chrono::seconds(1));
				_timer.async_wait(std::bind(&base_link::on_timer, shared_from_this()));
			}
		};

		inline void create_log_json(hl::json::document &doc, int chn, int uid, const std::string &ip, const std::string &stime = "", const std::string &etime = "",
									const std::string &sdate = "", const std::string &edate = "")
		{
			hl::json::Value av(hl::json::kArrayType);
			av.PushBack(chn, doc.GetAllocator());
			doc.AddMember("chn", av, doc.GetAllocator());
			if (!stime.empty() && !sdate.empty())
				doc.AddMember("startTime", sdate + " " + stime, doc.GetAllocator());
			if (!etime.empty() && !edate.empty())
				doc.AddMember("endTime", edate + " " + etime, doc.GetAllocator());
			doc.AddMember("userID", uid, doc.GetAllocator());
			doc.AddMember("ip", ip, doc.GetAllocator());
		}

		class net_priview : public boost::enable_shared_from_this<net_priview>
		{
		public:
			rs_buffer::asyn_read _ar;
			unsigned int _channel;
			unsigned int _straemType;
			std::string _client_ipaddr;
			unsigned short _client_port;
			int _msgtype;
			base_link_ptr _clink_ptr;
			bool _dead;
			bool _accept_no_encrypted_frame;
			std::string _unique_id;
			uint64_t _index_time = 0;
			std::shared_ptr<boost::asio::io_context> _ioc;
			net_priview(const base_link_ptr &cptr, const std::string &cipaddr, const unsigned short cpt)
			{
				_channel = 0;
				_straemType = 0;
				_dead = false;
				_client_ipaddr = cipaddr;
				_client_port = cpt;
				_clink_ptr = cptr;
				_msgtype = 0;
				_accept_no_encrypted_frame = false;
				_ioc = cptr->_ioc;
			}
			~net_priview()
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "bye bye,port=%d,prevthis=%p\n", _client_port, this);
			}

			void handle_preveiw_msg(const msg_buf &msgbuf)
			{
				STREAM_THREAD_ENSURE(&net_priview::handle_preveiw_msg, shared_from_this(), msgbuf);
				hl::json::document hdoc;
				int ret = re_ok;
				net_interface::stream_connect_success(_client_ipaddr, 0, _straemType);
				if (!net_interface::stream_check_connect(_client_ipaddr, 0, _straemType))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "stream_check_connect failed\n");
					ret = re_no_resource;
					goto MSGHEND;
				}
				if (hdoc.Parse(static_cast<const char *>(msgbuf.get_body().data()), msgbuf.get_body().size()).HasParseError())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "jsoninvalid prevthis=%p\n", this);

					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hdoc.IsObject())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "jsoninvalid prevthis=%p\n", this);

					ret = re_json_format_invalid;
					goto MSGHEND;
				}

				if (!parse_msg(hdoc))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "jsoninvalid prevthis=%p\n", this);

					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (_straemType == 0 && net_interface::GetDevicePlaybackState())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart prevthis=%p\n", this);

					ret = re_playback_mutex;
					goto MSGHEND;
				}
				_clink_ptr->close_same_param_req("preview", _channel, _straemType);
				if (!UserManage::instance()->canPreview(_clink_ptr->_user_index, _channel))
				{
					ret = re_no_authority;
				}

			MSGHEND:
				_clink_ptr->set_close_cbfunc(std::bind(&net_priview::close_internal, shared_from_this()));
				_clink_ptr->set_read_timeout_cb(std::bind(&net_priview::close_internal, shared_from_this()));

				if (ret == re_ok)
					_clink_ptr->send_json_msg(MsgNetPreview, ret, HL_STRAND_BIND(&net_priview::active_preview, shared_from_this()));
				else
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart prevthis=%p\n", this);

					_clink_ptr->send_json_msg(MsgNetPreview, ret, HL_STRAND_BIND(&net_priview::close_internal, shared_from_this()));
				}
				return;
			}
			void active_preview()
			{
				STREAM_THREAD_ENSURE(&net_priview::active_preview, shared_from_this());

				if (_dead)
					return;
				net_interface::actiave_chn_preview(_channel, _straemType, HL_STRAND_BIND(&net_priview::preview_start, shared_from_this(), std::placeholders::_1));
			}

		private:
			void close_internal()
			{
				STREAM_THREAD_ENSURE(&net_priview::close_internal, shared_from_this());
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart prevthis=%p, cip=%s, stp=%d\n", this, _client_ipaddr.c_str(), _straemType);

				if (!_dead)
				{
					net_interface::stream_connect_break(_client_ipaddr, 0, _straemType);
					_dead = true;
					net_interface::OutputBandwidthControl::instance()->release_output_bandwidth(_unique_id);
					_ar.stop();
					_clink_ptr->close();
					_clink_ptr.reset();
				}
			}

			bool parse_msg(hl::json::document &hdoc)
			{
				if (!hl::json::get(hdoc, "channel", _channel))
				{
					return false;
				}
				std::string tmp;
				if (!hl::json::get(hdoc, "stream_mode", tmp))
				{
					return false;
				}
				if (tmp == "Mainstream")
					_straemType = 0;
				else if (tmp == "Substream")
					_straemType = 1;
				else if (tmp == "Mobilestream")
				{
					_straemType = 2;
				}
				else if (tmp == "Fourthstream")
				{
					_straemType = 6;
				}
				else if (tmp == "Reportstream")
				{
					_straemType = STREAM_TYPE_REPORT;
				}
				else
					return false;

				unsigned int tseq;
				if (!hl::json::get(hdoc, "seq", tseq))
				{
					return false;
				}
				if (++_clink_ptr->_mseq != tseq)
				{
					return false;
				}

				if (!hl::json::get(hdoc, "check_id", tmp))
				{
					return false;
				}
				_index_time = 0;
				hl::json::get(hdoc, "accept_no_encrypted_frame", _accept_no_encrypted_frame);
				hl::json::get(hdoc, "index_time", _index_time);

				if (tmp != _clink_ptr->_check_id)
					return false;
				return true;
			}

			void send_preview_data(boost::shared_ptr<send_queue_node> &snode)
			{
				if (_dead)
					return;
				_clink_ptr->start_write(*snode);
			}

			void preveiw_read_callback_internal(const rs_buffer::weak_buffer &wb)
			{
				if (_dead)
					return;
				rs_buffer::shared_buffer swb;
				swb = wb;
				const unsigned char *pos = static_cast<const unsigned char *>(swb.data());
				if (pos == NULL)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "---get data error,prevthis=%p\n", this);
					// close_internal();
					preview_handle();
					return;
				}
				const hl::json::Value &hdoc = swb.frame_info.access();
				bool t = false, tflag = false;
				hl::shared_buffer tmp_i;
				const void *ptd = swb.data();
				if (hl::json::get(hdoc, "bHide", t))
				{
					if (t)
					{
						tflag = true;
						tmp_i.allocate(swb.size());
						memcpy((void *)tmp_i.data(), pos, swb.size());
						RSFrameHead *pHead = (RSFrameHead *)(tmp_i.data());
						pHead->bHide = true;
						uint64_t pts, tm;
						if (hl::json::get(hdoc, "pts", pts))
						{
							if (pts > 1000)
								pHead->Pts = pts - 1000;
						}
						if (hl::json::get(hdoc, "time", tm))
						{
							if (tm > 1000)
								pHead->Time = tm - 1000;
						}
						ptd = tmp_i.data();
						PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, "---get hidedata,prevthis=%p,ftype=%c, fno=%u, pts=%llu,oldpts=%llu\n",
										  this, pHead->FrameType, pHead->FrameNo, pHead->Pts, pts);
					}
				}
				hl::json::document jhead;
				jhead.AddMember("msg_type", MsgNetFrameData, jhead.GetAllocator());
				hl::json::string hstr(jhead);

				boost::shared_ptr<send_queue_node> snode = boost::make_shared<send_queue_node>();
				if (!snode)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "make_shared data error, prevthis=%p\n", this);

					close_internal();
					return;
				}
				const RSFrameHead *pHead = static_cast<const RSFrameHead *>(swb.data());

				if (!net_interface::need_send_audio(_clink_ptr->_user_index))
				{
					if (pHead->FrameType == RSAFrame)
					{
						preview_handle();
						return;
					}
				}
				if (net_interface::need_enc_stream(_channel, _straemType, _clink_ptr->_login_id) && msg_buf::e_enc_len > 0 && pHead->FrameType != RSPFrame && !_clink_ptr->_encdec_key.empty())
				{
					int enclen = 0;
					hl::shared_buffer frame_data;
					if (swb.size() > msg_buf::e_enc_len && (pHead->FrameType == RSIFrame || pHead->FrameType == RSVirIFrame))
					{
						enclen = msg_buf::e_enc_len;
						const char *pdata = static_cast<const char *>(ptd) + enclen;
						if (tflag)
						{
							hl::shared_buffer tmp_data(pdata, swb.size() - enclen, tmp_i);
							frame_data = tmp_data;
						}
						else
						{
							hl::shared_buffer tmp_data(pdata, swb.size() - enclen, swb);
							frame_data = tmp_data;
						}
					}
					else
					{
						enclen = swb.size();
					}

					hl::json::document jbody;
					jbody.AddMember("encrypt_length", hl::crypto::aes_256_gcm::encrypt_out_len(enclen), jbody.GetAllocator());
					jbody.AddMember("index_time", (uint64_t)swb.index_time, jbody.GetAllocator());
					hl::json::string bstr(jbody);
					hl::shared_buffer enc_data;
					if (tflag)
					{
						hl::shared_buffer e_data(ptd, enclen, tmp_i);
						enc_data = e_data;
					}
					else
					{
						hl::shared_buffer e_data(swb.data(), enclen, swb);
						enc_data = e_data;
					}

					if (!snode->msg.set_msg(hstr, bstr, enc_data, frame_data, _clink_ptr->_encdec_key))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "set data error prevthis=%p\n", this);

						close_internal();
						return;
					}
				}
				else
				{
					hl::shared_buffer body, null_body;
					hl::json::document jbody;
					jbody.AddMember("encrypt_length", 0, jbody.GetAllocator());
					jbody.AddMember("index_time", (uint64_t)swb.index_time, jbody.GetAllocator());
					hl::json::string bstr(jbody);
					boost::container::vector<unsigned char> null_key;
					if (tflag)
					{
						hl::shared_buffer e_data(ptd, swb.size(), tmp_i);
						body = e_data;
					}
					else
					{
						hl::shared_buffer e_data(ptd, swb.size(), swb);
						body = e_data;
					}
					if (!snode->msg.set_msg(hstr, bstr, null_body, body, _clink_ptr->_encdec_key))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "set data error prevthis=%p\n", this);

						close_internal();
						return;
					}
				}
				_clink_ptr->_read_data_tick = 0;

				snode->sended_cb = HL_STRAND_BIND(&net_priview::preview_handle, shared_from_this());
				send_preview_data(snode);
			}

			void preveiw_read_callback(const rs_buffer::weak_buffer &wb)
			{
				STREAM_THREAD_ENSURE(&net_priview::preveiw_read_callback, shared_from_this(), wb);
				preveiw_read_callback_internal(wb);
			}

			void preview_handle()
			{
				STREAM_THREAD_ENSURE(&net_priview::preview_handle, shared_from_this());
				if (_dead)
					return;
				if (_straemType == 0 && net_interface::GetDevicePlaybackState())
				{
					_clink_ptr->send_json_msg(MsgNetPreview, re_playback_mutex, HL_STRAND_BIND(&net_priview::close_internal, shared_from_this()));
					return;
				}
				_ar.read(std::bind(&net_priview::preveiw_read_callback, shared_from_this(), std::placeholders::_1));
			}

			void preview_start(bool ret)
			{
				STREAM_THREAD_ENSURE(&net_priview::preview_start, shared_from_this(), ret);

				if (_dead)
					return;
				if (!ret)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "active failed, prevthis=%p\n", this);
					close_internal();
					return;
				}
				using namespace rapidjson;
				static unsigned long long preggsuid;
				preggsuid++;
				boost::format f("IE_%1%_%2%_ch%3%_%4%_%5%");
				f % _client_ipaddr.c_str() % _client_port % _channel % _straemType % preggsuid;
				_unique_id = f.str();
				hl::json::document doc;

				doc.AddMember("type", "av", doc.GetAllocator());
				hl::json::Value object_node_id(hl::json::kObjectType);
				object_node_id.AddMember("channel", _channel, doc.GetAllocator());
				object_node_id.AddMember("type", _straemType, doc.GetAllocator());
				doc.AddMember("id", object_node_id, doc.GetAllocator());

				hl::json::Value object_node_info(hl::json::kObjectType);
				// hl::json::Value reader(f.str(),f.size(),doc.GetAllocator);
				GenericValue<UTF8<>> reader(f.str().c_str(), f.size(), doc.GetAllocator());
				// reader.SetString(f.str(), f.size(), doc.GetAllocator());
				object_node_info.AddMember("reader", reader, doc.GetAllocator());
				if (_index_time != 0)
				{
					object_node_info.AddMember("index_time", _index_time, doc.GetAllocator());
					object_node_info.AddMember("it_next", true, doc.GetAllocator());
				}
				doc.AddMember("info", object_node_info, doc.GetAllocator());

				net_interface::BandwidthInfo binfo;
				binfo.optType = 0;
				binfo.channel = _channel;
				binfo.streamType = _straemType;
				if (!net_interface::OutputBandwidthControl::instance()->request_output_bandwidth(_unique_id, binfo))
				{
					_clink_ptr->send_json_msg(MsgNetPreview, re_no_bandwidth, HL_STRAND_BIND(&net_priview::close_internal, shared_from_this()));
					return;
				}
				if (!_ar.start(doc))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "get reader error prevthis=%p\n", this);

					close_internal();
					return;
				}

				preview_handle();
			}
		};
		class net_playback_download : public boost::enable_shared_from_this<net_playback_download>
		{
		public:
			RfsFrameInterface *_prfs;
			RfsFrameInterface::FrameS _playbackframe;
			unsigned int _channel;
			unsigned int _straemType;
			std::string _startTime;
			std::string _start_date;
			std::string _endTime;
			std::string _end_date;
			std::string _client_ipaddr;
			unsigned short _client_port;
			unsigned int _needFrameNums;
			int _playSpeed;
			unsigned int _recordType;
			unsigned int _recordTypeEx[4];   
			unsigned int _haveSendFrames;
			unsigned int _record_id;
			unsigned int _disk_event_id;
			int _msgtype;
			base_link_ptr _clink_ptr;
			bool _dead;
			std::string _unique_id;
			bool _by_time;
			std::vector<std::string> _str_recored_type;
			std::shared_ptr<boost::asio::io_context> _ioc;
			unsigned int _dst_flag;
			net_playback_download(const base_link_ptr &cptr, const std::string &cipaddr, const unsigned short cpt)
			{
				_channel = 0;
				_straemType = 0;
				_playSpeed = 0;
				_prfs = NULL;
				_needFrameNums = 0;
				_recordType = 0;
				_haveSendFrames = 0;
				_dead = false;
				_client_ipaddr = cipaddr;
				_client_port = cpt;
				_clink_ptr = cptr;
				_disk_event_id = 0;
				_record_id = 0;
				_msgtype = 0;
				_by_time = false;
				_ioc = cptr->_ioc;
				memset(_recordTypeEx, 0, sizeof(_recordTypeEx));
				_dst_flag = 0;
			}
			~net_playback_download()
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " bye bye port=%d, breadthis=%p\n", _client_port, this);
			}

			void handle_playback_msg(const msg_buf &msgbuf, int msg_type)
			{
				STREAM_THREAD_ENSURE(&net_playback_download::handle_playback_msg, shared_from_this(), msgbuf, msg_type);
				if (_dead)
					return;

				hl::json::document hdoc;
				int ret = re_ok;
				if (!net_interface::stream_check_connect(_client_ipaddr, 1, _straemType))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "stream_check_connect failed\n");
					ret = re_no_resource;
					goto MSGHEND;
				}
				net_interface::stream_connect_success(_client_ipaddr, 1, _straemType);
				_msgtype = msg_type;
				if (hdoc.Parse(static_cast<const char *>(msgbuf.get_body().data()), msgbuf.get_body().size()).HasParseError())
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hdoc.IsObject())
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!parse_msg(hdoc))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "start_time", _startTime))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "end_time", _endTime))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "start_date", _start_date))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "end_date", _end_date))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}

				if (!hl::json::get(hdoc, "need_frame_num", _needFrameNums))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "dst_flag", _dst_flag))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "not found dst_flag port=%d\n", _client_port);
				}
				{
					const hl::json::Value &rtype_arr = hl::json::get(hdoc, "rec_type_arr");
					if (rtype_arr.IsArray())
					{
						if (rtype_arr.Size() <= 0)
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "rtype_arr invalid\n");
						}
						else
						{
							_str_recored_type.clear();
							for (unsigned int i = 0; i < rtype_arr.Size(); i++)
								_str_recored_type.push_back(rtype_arr[i].GetString());
						}
					}
					else
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "rtype_arr not found\n");
				}
				if (msg_type == MsgNetDownload)
				{
					if (!hl::json::get(hdoc, "disk_event_id", _disk_event_id))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "not found id port=%d\n", _client_port);
						_by_time = true;
					}
					if (!hl::json::get(hdoc, "record_id", _record_id))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "not found rid port=%d\n", _client_port);
						_by_time = true;
					}
					if (!hl::json::get(hdoc, "record_type", _recordType))
					{
						ret = re_json_format_invalid;
						goto MSGHEND;
					}
					const hl::json::Value &rTypeExarr = hl::json::get(hdoc, "record_type_ex");
					if (rTypeExarr.IsArray())
					{
						if ((rTypeExarr.Size() <= 0) || (rTypeExarr.Size() > 4))
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "recordtypeex invalid\n");
						}
						else
						{
							for (unsigned int i = 0; i < rTypeExarr.Size(); i++)
								_recordTypeEx[i] = rTypeExarr[i].GetUint();
						}
					}

					_clink_ptr->close_same_param_req("download", _channel, _straemType, _disk_event_id, _record_id);

					if (!UserManage::instance()->canBackup(_clink_ptr->_user_index, _channel))
					{
						ret = re_no_authority;
					}
				}
				else
				{
					if (!hl::json::get(hdoc, "play_speed", _playSpeed))
					{
						ret = re_json_format_invalid;
						goto MSGHEND;
					}
					if (!hl::json::get(hdoc, "record_type", _recordType))
					{
						ret = re_json_format_invalid;
						goto MSGHEND;
					}
					const hl::json::Value &rTypeExarr1 = hl::json::get(hdoc, "record_type_ex");
					if (rTypeExarr1.IsArray())
					{
						if ((rTypeExarr1.Size() <= 0) || (rTypeExarr1.Size() > 4))
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "recordtypeex invalid\n");
						}
						else
						{
							for (unsigned int i = 0; i < rTypeExarr1.Size(); i++)
								_recordTypeEx[i] = rTypeExarr1[i].GetUint();
						}
					}

					//_clink_ptr->close_same_param_req("playback", _channel, _straemType, _recordType);

					if (!UserManage::instance()->canPlayback(_clink_ptr->_user_index, _channel))
					{
						ret = re_no_authority;
					}
				}

				if (net_interface::client_playback_mutex())
				{
					if (cnet_session_manage::instance().had_client_playbackordownload(_clink_ptr->_session_id))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "had client pbordw, closestart port=%d, breakthis=%p\n", _client_port, this);
						// 					_clink_ptr->send_json_msg(_msgtype, re_playback_mutex, HL_STRAND_BIND(&net_playback_download::close_internal, shared_from_this()));
						ret = re_no_bandwidth;
					}
				}
				if(!UserManage::instance()->getAuthResult(_clink_ptr->_user_index,_clink_ptr->_login_id))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "auth failed, closestart port=%d, breakthis=%p\n", _client_port, this);
					ret = re_no_authority;
				}
			MSGHEND:
				_clink_ptr->set_close_cbfunc(HL_STRAND_BIND(&net_playback_download::close_internal, shared_from_this()));

				if (ret == re_ok)
					_clink_ptr->send_json_msg(msg_type, ret, HL_STRAND_BIND(&net_playback_download::go_playback, shared_from_this()));
				else
				{
					int result = RE_OPERATE_FAILED;
					switch (ret)
					{
					case re_no_authority:
						result = RE_AUTH_FAILED;
						break;
					case re_json_format_invalid:
						result = RE_PARAMETER_ERROR;
						break;
					}
					hl::json::document jdoc;
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);

					net_interface::writelog(LT_RECORD, (msg_type == MsgNetDownload ? RLT_BACKUP : RLT_PLAYBACK), result, jdoc);
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ret=%d, breakthis=%p\n", ret, this);
					_clink_ptr->send_json_msg(msg_type, ret, HL_STRAND_BIND(&net_playback_download::close_internal, shared_from_this()));
				}

				return;
			}

		private:
			void close_internal()
			{
				STREAM_THREAD_ENSURE(&net_playback_download::close_internal, shared_from_this());

				if (!_dead)
				{
					_dead = true;
					// 					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "port=%d, this=%p, sid=%s, _pfs=%p\n", _client_port, this, _clink_ptr->_session_id.c_str(), _prfs);
					net_interface::stream_connect_break(_client_ipaddr, 1, _straemType);

					_clink_ptr->close();

					_clink_ptr.reset();

					net_interface::OutputBandwidthControl::instance()->release_output_bandwidth(_unique_id);
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "port=%d, breakthis=%p, _pfs=%p\n", _client_port, this, _prfs);

					if (_prfs != NULL)
					{
						_prfs->release();
					}
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "port=%d, breakthis=%p, _pfs=%p\n", _client_port, this, _prfs);
				}
			}

			bool parse_msg(hl::json::document &hdoc)
			{
				if (!hl::json::get(hdoc, "channel", _channel))
				{
					return false;
				}
				std::string tmp;
				if (!hl::json::get(hdoc, "stream_mode", tmp))
				{
					return false;
				}
				if (tmp == "Mainstream")
					_straemType = 0;
				else if (tmp == "Substream")
					_straemType = 1;
				else if (tmp == "Mobilestream")
				{
					_straemType = 2;
				}
				else if (tmp == "Zerostream")
				{
					_straemType = 4;
				}
				else
					return false;

				unsigned int tseq;
				if (!hl::json::get(hdoc, "seq", tseq))
				{
					return false;
				}
				if (++_clink_ptr->_mseq != tseq)
				{
					return false;
				}

				if (!hl::json::get(hdoc, "check_id", tmp))
				{
					return false;
				}

				if (tmp != _clink_ptr->_check_id)
					return false;
				return true;
			}

			int file_download_start(std::string &sTime, std::string &eTime, int playspeed, unsigned int recType)
			{
				hl::json::document jdoc;
				_prfs = RfsFrameInterface::create();
				if (_prfs == NULL)
				{
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_MEMORY_NOT_ENOUGH, jdoc);
					return -1;
				}
				struct tm stm, etm;
				if (strptime(sTime.c_str(), "%m/%d/%YT%H:%M:%S", &stm) == NULL)
				{
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_PARAMETER_ERROR, jdoc);
					return -1;
				}
				if (strptime(eTime.c_str(), "%m/%d/%YT%H:%M:%S", &etm) == NULL)
				{
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_PARAMETER_ERROR, jdoc);
					return -1;
				}
				if (_by_time)
				{
					RfsFrameInterface::SearchInfo parm;
					parm.startTime.year = stm.tm_year + 1900;
					parm.startTime.month = stm.tm_mon + 1;
					parm.startTime.day = stm.tm_mday;
					parm.startTime.hour = stm.tm_hour;
					parm.startTime.minute = stm.tm_min;
					parm.startTime.second = stm.tm_sec;
					parm.endTime.year = etm.tm_year + 1900;
					parm.endTime.month = etm.tm_mon + 1;
					parm.endTime.day = etm.tm_mday;
					parm.endTime.hour = etm.tm_hour;
					parm.endTime.minute = etm.tm_min;
					parm.endTime.second = etm.tm_sec;

					parm.picflag = 0;
					parm.chn = _channel;
					parm.streamType = _straemType;
					parm.recordType = recType;
					parm.dstFlag = _dst_flag;
					parm.record_type_arry = _str_recored_type;
					for (int i = 0; i < 4; i++)
						parm.newRecordType[i] = _recordTypeEx[i];
					if (_prfs->start(parm))
					{
						return 0;
					}
				}
				else
				{

					RfsFrameInterface::RfsEventIndexS parm;
					parm.start_time.year = stm.tm_year + 1900;
					parm.start_time.month = stm.tm_mon + 1;
					parm.start_time.day = stm.tm_mday;
					parm.start_time.hour = stm.tm_hour;
					parm.start_time.minute = stm.tm_min;
					parm.start_time.second = stm.tm_sec;
					parm.end_time.year = etm.tm_year + 1900;
					parm.end_time.month = etm.tm_mon + 1;
					parm.end_time.day = etm.tm_mday;
					parm.end_time.hour = etm.tm_hour;
					parm.end_time.minute = etm.tm_min;
					parm.end_time.second = etm.tm_sec;

					parm.chn = _channel;

					parm.record_id = _record_id;
					parm.disk_event_id = _disk_event_id;

					if (_prfs->start(parm, parm.start_time, parm.end_time))
					{
						return 0;
					}
				}
				return 1;
			}

			int playback_start(std::string &sTime, std::string &eTime, int playspeed, unsigned int recType)
			{
				hl::json::document jdoc;
				_prfs = RfsFrameInterface::create();
				if (_prfs == NULL)
				{
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_MEMORY_NOT_ENOUGH, jdoc);
					return -1;
				}
				RfsFrameInterface::SearchInfo parm;
				struct tm stm, etm;
				if (strptime(sTime.c_str(), "%m/%d/%YT%H:%M:%S", &stm) == NULL)
				{
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_PARAMETER_ERROR, jdoc);
					return -1;
				}
				if (strptime(eTime.c_str(), "%m/%d/%YT%H:%M:%S", &etm) == NULL)
				{
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_PARAMETER_ERROR, jdoc);
					return -1;
				}
				if (playspeed < 0)
				{
					parm.startTime.year = stm.tm_year + 1900;
					parm.startTime.month = stm.tm_mon + 1;
					parm.startTime.day = stm.tm_mday;
					parm.startTime.hour = stm.tm_hour;
					parm.startTime.minute = stm.tm_min;
					parm.startTime.second = stm.tm_sec;
					parm.endTime.year = etm.tm_year + 1900;
					parm.endTime.month = etm.tm_mon + 1;
					parm.endTime.day = etm.tm_mday;
					parm.endTime.hour = etm.tm_hour;
					parm.endTime.minute = etm.tm_min;
					parm.endTime.second = etm.tm_sec;
				}
				else
				{
					parm.startTime.year = stm.tm_year + 1900;
					parm.startTime.month = stm.tm_mon + 1;
					parm.startTime.day = stm.tm_mday;
					parm.startTime.hour = stm.tm_hour;
					parm.startTime.minute = stm.tm_min;
					parm.startTime.second = stm.tm_sec;
					parm.endTime.year = etm.tm_year + 1900;
					parm.endTime.month = etm.tm_mon + 1;
					parm.endTime.day = etm.tm_mday;
					parm.endTime.hour = etm.tm_hour;
					parm.endTime.minute = etm.tm_min;
					parm.endTime.second = etm.tm_sec;
				}
				// 				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "sttime=%s,endtime=%s,ch=%d,type=%d,rec=%x\n", sTime.c_str(), eTime.c_str(), _channel, _straemType, recType);
				// 				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "sm=%d,sd=%d, em=%d,ed=%d\n", parm.startTime.month, parm.startTime.day, parm.endTime.month, parm.endTime.day);
				parm.picflag = 0;
				parm.chn = _channel;
				parm.streamType = _straemType;
				parm.recordType = recType;
				parm.recordId = -1;
				parm.diskEventId = -1;
				parm.dstFlag = _dst_flag;
				parm.record_type_arry = _str_recored_type;
				for (int i = 0; i < 4; i++)
					parm.newRecordType[i] = _recordTypeEx[i];
				if (_prfs->start(parm))
				{
					return 0;
				}

				if (playspeed < 0)
					_prfs->seek(parm.endTime);

				_prfs->setStat(playspeed);
				return 1;
			}

			int get_playback_data(const char *&dataptr, unsigned int &datalen)
			{
				int s32Ret = 0;
				RSFrameHead *phead = NULL;
			DATA_GET_AG:
				s32Ret = _prfs->getFrame(_playbackframe);
				if (s32Ret != 0)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ret=%d, breakthis=%p\n", s32Ret, this);
					return MsgNetNoFrameData;
				}
				else
				{
					phead = static_cast<RSFrameHead *>(_playbackframe.pFrameHead);
					if (phead == NULL)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ret=%d,pheadnull breakthis=%p\n", s32Ret, this);

						return MsgNetFileEnd;
					}
					else
					{
						if (!net_interface::need_send_audio(_clink_ptr->_user_index))
						{
							if (phead->FrameType == RSAFrame)
							{
								goto DATA_GET_AG;
							}
						}
						datalen = phead->FrameSize + sizeof(RSFrameHead);
						dataptr = static_cast<const char *>(_playbackframe.pFrameHead);
					}
				}
				return MsgNetFrameData;
			}

			void playback_handle()
			{
				STREAM_THREAD_ENSURE(&net_playback_download::playback_handle, shared_from_this());

				if (_dead)
					return;
				if (net_interface::GetDevicePlaybackState())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart port=%d, breakthis=%p\n", _client_port, this);

					_clink_ptr->send_json_msg(_msgtype, re_playback_mutex, HL_STRAND_BIND(&net_playback_download::close_internal, shared_from_this()));
					return;
				}

				if (_haveSendFrames == _needFrameNums)
				{
					_clink_ptr->send_json_msg(MsgNetFrameSendComplete, re_ok, NULL);
					return;
				}
				else if (_haveSendFrames < _needFrameNums)
				{
					const char *pos = NULL;
					unsigned int datalen = 0;
					int ret = get_playback_data(pos, datalen);

					if (ret != MsgNetFrameData)
					{
						_clink_ptr->send_json_msg(ret, re_ok, NULL);
						return;
					}
					hl::json::document jhead;
					jhead.AddMember("msg_type", ret, jhead.GetAllocator());
					hl::json::string hstr(jhead);

					send_queue_node snode;

					const RSFrameHead *pHead = (const RSFrameHead *)(pos);

					if (net_interface::need_enc_stream(_channel, _straemType, _clink_ptr->_login_id) && msg_buf::e_enc_len > 0 && pHead->FrameType != RSPFrame && !_clink_ptr->_encdec_key.empty())
					{
						int enclen = 0;
						hl::shared_buffer frame_data;
						if (datalen > msg_buf::e_enc_len && (pHead->FrameType == RSIFrame || pHead->FrameType == RSVirIFrame))
						{
							enclen = msg_buf::e_enc_len;
							const char *pdata = pos + enclen;
							hl::shared_buffer tmp_data(pdata, datalen - enclen, pdata);
							frame_data = tmp_data;
						}
						else
						{
							enclen = datalen;
						}

						hl::json::document jbody;
						jbody.AddMember("encrypt_length", hl::crypto::aes_256_gcm::encrypt_out_len(enclen), jbody.GetAllocator());
						hl::json::string bstr(jbody);

						hl::shared_buffer enc_data(pos, enclen, pos);

						if (!snode.msg.set_msg(hstr, bstr, enc_data, frame_data, _clink_ptr->_encdec_key))
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart port=%d, breakthis=%p\n", _client_port, this);

							close_internal();
							return;
						}
					}
					else
					{
						hl::shared_buffer body(pos, datalen, pos), null_body;
						hl::json::document jbody;
						jbody.AddMember("encrypt_length", 0, jbody.GetAllocator());
						hl::json::string bstr(jbody);
						boost::container::vector<unsigned char> null_key;
						// PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "enc=%d\n", 0);

						if (!snode.msg.set_msg(hstr, bstr, null_body, body, _clink_ptr->_encdec_key))
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart port=%d, breakthis=%p\n", _client_port, this);

							close_internal();
							return;
						}
					}

					snode.sended_cb = HL_STRAND_BIND(&net_playback_download::playback_handle, shared_from_this());
					_clink_ptr->start_write(snode);
				}

				_haveSendFrames++;
			}

			void recv_msg_handle(unsigned int msgtype, const msg_buf &mbuf)
			{
				STREAM_THREAD_ENSURE(&net_playback_download::recv_msg_handle, shared_from_this(), msgtype, mbuf);
				if (_dead)
					return;
				int ret = _clink_ptr->parse_json_body(mbuf, MsgNetDownload);
				if (ret == re_json_format_invalid)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart port=%d, breakthis=%p\n", _client_port, this);

					_clink_ptr->send_json_msg(msgtype, re_json_format_invalid, HL_STRAND_BIND(&net_playback_download::close_internal, shared_from_this()));
					return;
				}
				else if (ret == re_close_direct)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "re_close_direct breakthis=%p\n", this);

					close_internal();
					return;
				}
				if (_msgtype == MsgNetDownload)
					hl::expiration::flush_expired(web::key_manager::get_scope(), _clink_ptr->_key_id); //????????????id?????

				switch (msgtype)
				{
				case MsgNetNeedMoreFrame:
					if (_haveSendFrames >= _needFrameNums)
					{
						_haveSendFrames = 0;
						playback_handle();
					}
					break;
				default:
					break;
				}
			}
			void go_playback()
			{
				STREAM_THREAD_ENSURE(&net_playback_download::go_playback, shared_from_this());

				if (_dead)
					return;

				std::string st = _start_date + "T" + _startTime;
				std::string ed = _end_date + "T" + _endTime;
				static int unique_i;
				net_interface::BandwidthInfo binfo;
				boost::format f("cplayback_%1%_%2%_ch%3%_%4%_%5%");
				f % _client_ipaddr.c_str() % _client_port % _channel % _record_id % (++unique_i);
				_unique_id = f.str();
				int sret = -1;
				if (_msgtype == MsgNetDownload)
				{
					sret = file_download_start(st, ed, _playSpeed, _recordType);
					if (sret != -1)
					{
						binfo.optType = 1;
						binfo.channel = _channel;
						binfo.streamType = _straemType;
						binfo.usedBandwidth = 3 * 10240;
						if (!net_interface::OutputBandwidthControl::instance()->request_output_bandwidth(_unique_id, binfo))
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "re_no_bandwidth closestart port=%d, breakthis=%p\n", _client_port, this);

							_clink_ptr->send_json_msg(MsgNetDownload, re_no_bandwidth, HL_STRAND_BIND(&net_playback_download::close_internal, shared_from_this()));
							return;
						}
					}
				}
				else
				{
					sret = playback_start(st, ed, _playSpeed, _recordType);
					if (sret != -1)
					{
						binfo.optType = 1;
						binfo.channel = _channel;
						binfo.streamType = _straemType;
						binfo.usedBandwidth = _prfs->aveBitrate();
						if (!net_interface::OutputBandwidthControl::instance()->request_output_bandwidth(_unique_id, binfo))
						{
							PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "re_no_bandwidth closestart port=%d, breakthis=%p\n", _client_port, this);

							_clink_ptr->send_json_msg(MsgNetPlayback, re_no_bandwidth, HL_STRAND_BIND(&net_playback_download::close_internal, shared_from_this()));
							return;
						}
					}
				}
				if (net_interface::GetDevicePlaybackState())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "re_playback_mutex-closestart port=%d, breakthis=%p\n", _client_port, this);
					_clink_ptr->send_json_msg(_msgtype, re_playback_mutex, HL_STRAND_BIND(&net_playback_download::close_internal, shared_from_this()));
					return;
				}

				if (sret == -1)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart port=%d, breakthis=%p\n", _client_port, this);

					close_internal();
					return;
				}
				else if (sret == 0)
				{
					_clink_ptr->send_json_msg(MsgNetNoFrameData, re_ok, NULL);
					return;
				}
				hl::json::document jdoc;
				create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
				net_interface::writelog(LT_RECORD, (_msgtype == MsgNetDownload ? RLT_BACKUP : RLT_PLAYBACK), RE_OPERATE_SUCCESS, jdoc);

				playback_handle();
				_clink_ptr->set_msghandle_cb(std::bind(&net_playback_download::recv_msg_handle, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
		};

		typedef std::function<void(int, int, int)> start_dualtalk_handle_fcb;
		class net_daultalk : public boost::enable_shared_from_this<net_daultalk>
		{
		public:
			rs_buffer::asyn_read _ar;
			int _channel;
			bool _dead;
			std::string _client_ipaddr;
			unsigned short _client_port;
			unsigned int _audio_Type;
			int _msgtype;
			base_link_ptr _clink_ptr;
			int _unique_id;
			bool _analogy_ch;
			bool _speaker_ch;
			std::shared_ptr<boost::asio::io_context> _ioc;
			start_dualtalk_handle_fcb _sdc;
			bool _is_start ;
			hl::mutex _mutex;
			net_daultalk(const base_link_ptr &cptr, const std::string &cipaddr, const unsigned short cpt)
			{
				_channel = -1;
				_dead = false;
				_client_ipaddr = cipaddr;
				_client_port = cpt;
				_audio_Type = 0;
				_msgtype = 0;
				_clink_ptr = cptr;
				_unique_id = 0;
				_ioc = cptr->_ioc;
				_analogy_ch = false;
				_speaker_ch = false;
				_sdc = NULL;
				_is_start = false;
			}
			~net_daultalk()
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " bye bye port=%d\n", _client_port);
			}

			void start_dualtalk_handle_f(int dualtalkRet, int chn, int uid)
			{
				STREAM_THREAD_ENSURE(&net_daultalk::start_dualtalk_handle_f, shared_from_this(), dualtalkRet, chn, uid);
				if(_dead)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "-dead bye bye port=%d,this=%p\n", _client_port,this);
					return;
				}
					
				if(chn == _channel && uid == _unique_id)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "dulktalk--port=%d,this=%p,dulret=%d\n", _client_port,this, dualtalkRet);
					if (dualtalkRet < 0)
					{
						if (dualtalkRet == -1)
							_clink_ptr->send_json_msg(_msgtype, re_talk_busy, HL_STRAND_BIND(&net_daultalk::close_internal, shared_from_this()));
						else
							_clink_ptr->send_json_msg(_msgtype, re_talk_fail, HL_STRAND_BIND(&net_daultalk::close_internal, shared_from_this()));
						return;
					}
					_clink_ptr->send_json_msg(_msgtype, re_ok, HL_STRAND_BIND(&net_daultalk::dualtalk_start, shared_from_this()), _channel);
				}
			}

			void handle_dualtalk_msg(const msg_buf &msgbuf)
			{
				STREAM_THREAD_ENSURE(&net_daultalk::handle_dualtalk_msg, shared_from_this(), msgbuf);
				if (_dead)
					return;

				_msgtype = MsgNetDualtalk;
				hl::json::document hdoc;
				int ret = re_ok;
				if (hdoc.Parse(static_cast<const char *>(msgbuf.get_body().data()), msgbuf.get_body().size()).HasParseError())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid\n");

					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hdoc.IsObject())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid\n");

					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!parse_msg(hdoc))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid\n");

					ret = re_json_format_invalid;
					goto MSGHEND;
				}

				_clink_ptr->close_same_param_req("dualtalk", _channel, _audio_Type, _audio_Type);

				// 				if (!UserManage::instance()->canDaultalk(_clink_ptr->_user_index, _channel))
				// 				{
				// 					ret = re_no_authority;
				// 				}
				if (!UserManage::instance()->judgeAuthority(_clink_ptr->_user_index, UserManage::GA_AudioCtrl))
				{
					ret = re_no_authority;
				}
			MSGHEND:
				_clink_ptr->set_close_cbfunc(HL_STRAND_BIND(&net_daultalk::close_internal, shared_from_this()));
				_clink_ptr->set_msghandle_cb(std::bind(&net_daultalk::dualtalk_recv_msg_handle, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				_sdc = std::bind(&net_daultalk::start_dualtalk_handle_f, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
				static int dual_id;
				
				if (ret == re_ok)
				{
					hl::mutex::scoped_lock lock(_mutex);
					_unique_id = ++dual_id;
					if (_speaker_ch)
					{
						net_interface::speaker_dualtalk(_channel, _unique_id);
					}
					_is_start = true;
					net_interface::start_dualtalk(_channel, _unique_id, _sdc);
				}
				else
				{
					// 					int result = RE_OPERATE_FAILED;
					// 					switch (ret)
					// 					{
					// 					case re_no_authority:
					// 						result = RE_AUTH_FAILED;
					// 						break;
					// 					case re_json_format_invalid:
					// 						result = RE_PARAMETER_ERROR;
					// 						break;
					// 					}
					// 					hl::json::document jdoc;
					// 					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					//
					// 					net_interface::writelog(LT_RECORD, msg_type, result, jdoc);

					_clink_ptr->send_json_msg(_msgtype, ret, HL_STRAND_BIND(&net_daultalk::close_internal, shared_from_this()));
				}

				return;
			}

		private:
			void close_internal()
			{
				STREAM_THREAD_ENSURE(&net_daultalk::close_internal, shared_from_this());
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "startclose dualktalk=%p,  port=%d , _unique_id=%d\n",this,  _client_port,_unique_id);
				if (!_dead)
				{
					_dead = true;
					_clink_ptr->close();
					_clink_ptr.reset();
					_ar.stop();
					_sdc = NULL;
					if(_is_start)
					net_interface::end_dualtalk(_channel, _unique_id);
					_is_start = false;
				}
			}

			bool parse_msg(hl::json::document &hdoc)
			{
				hl::json::get(hdoc, "channel", _channel);
				hl::json::get(hdoc, "analogy_channel", _analogy_ch);
				hl::json::get(hdoc, "speaker_channel", _speaker_ch);
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "speaker_ch=%d\n", _speaker_ch);
				unsigned int tseq;
				if (!hl::json::get(hdoc, "seq", tseq))
				{
					return false;
				}
				if (++_clink_ptr->_mseq != tseq)
				{
					return false;
				}
				std::string tmp;
				if (!hl::json::get(hdoc, "check_id", tmp))
				{
					return false;
				}

				if (tmp != _clink_ptr->_check_id)
					return false;
				return true;
			}

			void send_dualtalk_data(boost::shared_ptr<send_queue_node> &snode)
			{
				if (_dead)
					return;
				_clink_ptr->start_write(*snode);
			}

			void dualtalk_read_callback_internal(const rs_buffer::weak_buffer &wb)
			{
				if (_dead)
					return;
				if (net_interface::close_dualtalk_by_ui())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "re_close_direct, port=%d,this=%p\n", _client_port,this);

					_clink_ptr->send_json_msg(_msgtype, re_close_direct, HL_STRAND_BIND(&net_daultalk::close_internal, shared_from_this()));
					close_internal();
					return;
				}
				rs_buffer::shared_buffer swb;
				swb = wb;
				const unsigned char *pos = static_cast<const unsigned char *>(swb.data());
				if (pos == NULL)
				{
					dualtalk_handle();
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "conntine read nulldata port=%d\n", _client_port);

					// close_internal();
					return;
				}
				_clink_ptr->_read_data_tick = 0;

				hl::json::document jhead;
				jhead.AddMember("msg_type", MsgNetFrameData, jhead.GetAllocator());
				hl::json::string hstr(jhead);

				boost::shared_ptr<send_queue_node> snode = boost::make_shared<send_queue_node>();
				if (!snode)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "re_close_direct port=%d\n", _client_port);

					close_internal();
					return;
				}
				const RSFrameHead *pHead = static_cast<const RSFrameHead *>(swb.data());
				if (pHead->FrameType == RSAFrame)
				{
					// dualtalk_handle();
					// return;
					// PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "getaudiosenddualdata\n");
				}
				// PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "read-fno=%u\n",pHead->FrameNo);
				if (net_interface::need_enc_stream(_channel, 3, _clink_ptr->_login_id) && msg_buf::e_enc_len > 0 && pHead->FrameType != RSPFrame && !_clink_ptr->_encdec_key.empty())
				{
					int enclen = 0;
					hl::shared_buffer frame_data;
					if (swb.size() > msg_buf::e_enc_len && (pHead->FrameType == RSIFrame || pHead->FrameType == RSVirIFrame))
					{
						enclen = msg_buf::e_enc_len;
						const char *pdata = static_cast<const char *>(swb.data()) + enclen;
						hl::shared_buffer tmp_data(pdata, swb.size() - enclen, swb);
						frame_data = tmp_data;
					}
					else
					{
						enclen = swb.size();
					}

					hl::json::document jbody;
					jbody.AddMember("encrypt_length", hl::crypto::aes_256_gcm::encrypt_out_len(enclen), jbody.GetAllocator());
					hl::json::string bstr(jbody);

					hl::shared_buffer enc_data(swb.data(), enclen, swb);

					if (!snode->msg.set_msg(hstr, bstr, enc_data, frame_data, _clink_ptr->_encdec_key))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "re_close_direct, port=%d\n", _client_port);

						close_internal();
						return;
					}
				}
				else
				{
					hl::shared_buffer body(swb.data(), swb.size(), swb), null_body;
					hl::json::document jbody;
					jbody.AddMember("encrypt_length", 0, jbody.GetAllocator());
					hl::json::string bstr(jbody);
					boost::container::vector<unsigned char> null_key;

					if (!snode->msg.set_msg(hstr, bstr, null_body, body, _clink_ptr->_encdec_key))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "re_close_direct, port=%d\n", _client_port);

						close_internal();
						return;
					}
				}

				snode->sended_cb = HL_STRAND_BIND(&net_daultalk::dualtalk_handle, shared_from_this());
				send_dualtalk_data(snode);
			}

			void dualtalk_read_callback(const rs_buffer::weak_buffer &wb)
			{
				if (_dead)
					return;
				STREAM_THREAD_ENSURE(&net_daultalk::dualtalk_read_callback, shared_from_this(), wb);
				dualtalk_read_callback_internal(wb);
			}

			void dualtalk_handle()
			{
				STREAM_THREAD_ENSURE(&net_daultalk::dualtalk_handle, shared_from_this());
				if (_dead)
					return;
				_ar.read(std::bind(&net_daultalk::dualtalk_read_callback, shared_from_this(), std::placeholders::_1));
			}

			void dualtalk_start()
			{
				using namespace rapidjson;
				if (_dead)
					return;
				static unsigned long long preggsuid;
				preggsuid++;
				boost::format f("IE_%1%_%2%_ch%3%_%4%_%5%");

				hl::json::document doc;
				doc.AddMember("type", "dualtalk", doc.GetAllocator());
				hl::json::Value object_node_id(hl::json::kObjectType);

				if (_speaker_ch)
				{
					object_node_id.AddMember("talkType", "speaker", doc.GetAllocator());
					object_node_id.AddMember("channel", 0, doc.GetAllocator());
					f % _client_ipaddr.c_str() % _client_port % 0 % 3 % preggsuid;
				}
				else
				{

					if (net_interface::CheckIsDevdualtalk(_channel)) //_channel == -1
					{
						object_node_id.AddMember("talkType", "dev", doc.GetAllocator());
						object_node_id.AddMember("channel", 0, doc.GetAllocator());
						f % _client_ipaddr.c_str() % _client_port % 0 % 3 % preggsuid;
					}
					else
					{
						object_node_id.AddMember("talkType", "cam", doc.GetAllocator());
						object_node_id.AddMember("channel", _channel, doc.GetAllocator());
						f % _client_ipaddr.c_str() % _client_port % _channel % 3 % preggsuid;
					}
				}
				//  				f % _client_ipaddr.c_str() % _client_port % _channel % 3 % preggsuid;
				//
				// 				doc.AddMember("type", "av", doc.GetAllocator());
				// 				hl::json::Value object_node_id(hl::json::kObjectType);
				// 				object_node_id.AddMember("channel", 0, doc.GetAllocator());
				// 				object_node_id.AddMember("type", 0, doc.GetAllocator());

				doc.AddMember("id", object_node_id, doc.GetAllocator());
				hl::json::Value object_node_info(hl::json::kObjectType);
				GenericValue<UTF8<>> reader(f.str().c_str(), f.size(), doc.GetAllocator());
				object_node_info.AddMember("reader", reader, doc.GetAllocator());
				object_node_info.AddMember("before_time", 0, doc.GetAllocator());
				object_node_info.AddMember("is_before_iframe", false, doc.GetAllocator());
				doc.AddMember("info", object_node_info, doc.GetAllocator());

				hl::json::string str(doc);
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "reqjson=%s\n", str.data());

				if (!_ar.start(doc))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "start close port=%d\n", _client_port);
					close_internal();
					return;
				}
				
				_clink_ptr->set_read_timeout_cb(std::bind(&net_daultalk::read_data_timeout_handle, shared_from_this()));
				dualtalk_handle();
			}
			void read_data_timeout_handle()
			{
				if (_dead)
					return;
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "read data timeout\n");
			}
			inline bool dec_data_body(const msg_buf &mbuf, boost::container::vector<unsigned char> &kid, unsigned int enc_len, hl::shared_buffer &out)
			{
				if (kid.empty())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " enc key empty\n");
					return true;
				}
				if (_dead)
					return false;
				hl::buffer_view thdd(mbuf.get_header().data(), mbuf.get_header().size());
				boost::container::vector<hl::buffer_view> vaad;
				vaad.push_back(thdd);

				int len = mbuf.get_enc_data().size();
				int dec_len = hl::crypto::aes_256_gcm::decrypt_out_len(enc_len);
				hl::shared_buffer tmpbuf;
				void *tmp_buf = tmpbuf.allocate(dec_len);
				if (!tmp_buf)
					return false;
				void *t_buf = const_cast<void *>(mbuf.get_enc_data().data());
				char *out_buf = static_cast<char *>(t_buf) + enc_len - dec_len;

				// PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " len = %d, dec_len=%d, enc_len=%d\n", len, dec_len, enc_len);

				std::size_t dec_ret = hl::crypto::aes_256_gcm::decrypt(
					kid.data(), kid.size(),
					mbuf.get_enc_data().data(), enc_len,
					tmp_buf, dec_len,
					vaad);
				if (!dec_ret)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "dec failed\n");
					return false;
				}
				memcpy(out_buf, tmp_buf, dec_len);
				// PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "dec len =%d\n", dec_ret);
				out = hl::shared_buffer(out_buf, len - enc_len + dec_len, mbuf.get_enc_data());
				return true;
			}
			int parse_json_body(const msg_buf &msgbuf, int &enc_len)
			{
				hl::json::document hdoc;
				if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(static_cast<const char *>(msgbuf.get_body().data()), msgbuf.get_body().size()).HasParseError())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid\n");

					return re_json_format_invalid;
				}
				if (!hdoc.IsObject())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid\n");

					return re_json_format_invalid;
				}

				unsigned int tseq;
				if (!hl::json::get(hdoc, "seq", tseq))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid\n");

					return re_json_format_invalid;
				}

				if (_clink_ptr->_mseq + 1 != tseq)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "seq error,_mseq=%u, tseq=%u \n", _clink_ptr->_mseq, tseq);
					return re_close_direct;
				}

				_clink_ptr->_mseq = tseq;

				if (!hl::json::get(hdoc, "encrypt_length", enc_len))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid\n");

					return re_json_format_invalid;
				}
				return re_ok;
			}
			void dualtalk_recv_msg_handle(unsigned int msgtype, const msg_buf &mbuf)
			{
				if (_dead)
					return;

				int enc_len;
				int ret = parse_json_body(mbuf, enc_len);
				if (ret != re_ok)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " close port=%d\n", _client_port);
					_clink_ptr->send_json_msg(MsgNetDualtalk, ret, HL_STRAND_BIND(&net_daultalk::close_internal, shared_from_this()));
					return;
				}
				hl::expiration::flush_expired(web::key_manager::get_scope(), _clink_ptr->_key_id);
				hl::shared_buffer out_buf;
				if (enc_len > 0)
					dec_data_body(mbuf, _clink_ptr->_encdec_key, enc_len, out_buf);
				else
					out_buf = mbuf.get_enc_data();
				PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, " enc_len=%d, datalen=%d\n", enc_len, out_buf.size());

				net_interface::dualtalk_data_handle(out_buf.data(), out_buf.size(), _channel, _unique_id);
			}
		};

		inline void start_preview(const msg_buf &msgbuf, const std::string &a, unsigned short p, base_link_ptr cptr)
		{
			boost::shared_ptr<net_priview> stream_prt = boost::make_shared<net_priview>(cptr, a, p);

			if (stream_prt == NULL)
			{
				return;
			}
			stream_prt->handle_preveiw_msg(msgbuf);
		}
		inline void start_playback(const msg_buf &msgbuf, const std::string &a, unsigned short p, base_link_ptr cptr, int msg_type)
		{
			boost::shared_ptr<net_playback_download> stream_prt = boost::make_shared<net_playback_download>(cptr, a, p);

			if (stream_prt == NULL)
			{
				return;
			}
			stream_prt->handle_playback_msg(msgbuf, msg_type);
		}
		inline void start_dualtalk(const msg_buf &msgbuf, const std::string &a, unsigned short p, base_link_ptr cptr)
		{
			boost::shared_ptr<net_daultalk> stream_prt = boost::make_shared<net_daultalk>(cptr, a, p);

			if (stream_prt == NULL)
			{
				return;
			}
			stream_prt->handle_dualtalk_msg(msgbuf);
		}

		 
		class net_break_playback_download : public boost::enable_shared_from_this<net_break_playback_download>
		{
		public:
			RfsFrameInterface *_pfs;
			RfsFrameInterface::FrameS _playbackframe;
			unsigned int _channel;
			unsigned int _straemType;
			std::string _startTime;
			std::string _start_date;
			std::string _endTime;
			std::string _end_date;
			std::string _client_ipaddr;
			unsigned short _client_port;
			bool _need_data;   
			unsigned int _recordType;
			base_link_ptr _clink_ptr;
			bool _dead;
			std::string _unique_id;
			std::shared_ptr<boost::asio::io_context> _ioc;
			net_break_playback_download(const base_link_ptr &cptr, const std::string &cipaddr, const unsigned short cpt)
			{
				_channel = 0;
				_straemType = 0;
				_pfs = NULL;
				_need_data = 1;   
				_recordType = 0;
				_dead = false;
				_client_ipaddr = cipaddr;
				_client_port = cpt;
				_clink_ptr = cptr;
				_ioc = _clink_ptr->_ioc;
			}
			~net_break_playback_download()
			{
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " bye bye port=%d,this=%p\n", _client_port, this);
			}

			 
			void handle_playback_msg(const msg_buf &msgbuf)
			{
				STREAM_THREAD_ENSURE(&net_break_playback_download::handle_playback_msg, shared_from_this(), msgbuf);
				if (_dead)
					return;

				hl::json::document hdoc;
				int ret = re_ok;
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "this=%p,port=%d\n", this, _client_port);
				if (hdoc.Parse(static_cast<const char *>(msgbuf.get_body().data()), msgbuf.get_body().size()).HasParseError())
				{
					ret = re_json_format_invalid;   
					goto MSGHEND;
				}
				if (!hdoc.IsObject())
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!parse_msg(hdoc))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				/*jsonbody*/
				if (!hl::json::get(hdoc, "channel", _channel))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "stream_type", _straemType))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "record_type", _recordType))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "start_date", _start_date))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "start_time", _startTime))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "end_date", _end_date))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}
				if (!hl::json::get(hdoc, "end_time", _endTime))
				{
					ret = re_json_format_invalid;
					goto MSGHEND;
				}

				if (!UserManage::instance()->canPlayback(_clink_ptr->_user_index, _channel))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart,this=%p \n", this);

					ret = re_no_authority;   
				}

			MSGHEND:
				_clink_ptr->set_close_cbfunc(std::bind(&net_break_playback_download::close_internal, shared_from_this()));

				if (ret == re_ok)
					_clink_ptr->send_json_msg(MsgNetBreakDowload, ret, HL_STRAND_BIND(&net_break_playback_download::go_nb_download, shared_from_this()));
				else
				{
					int result = RE_OPERATE_FAILED;
					switch (ret)
					{
					case re_no_authority:
						result = RE_AUTH_FAILED;
						break;
					case re_json_format_invalid:
						result = RE_PARAMETER_ERROR;
						break;
					}

					hl::json::document jdoc;
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);

					net_interface::writelog(LT_RECORD, (RLT_PLAYBACK), result, jdoc);
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart,this=%p \n", this);

					_clink_ptr->send_json_msg(MsgNetBreakDowload, ret, HL_STRAND_BIND(&net_break_playback_download::close_internal, shared_from_this()));
				}
				return;
			}

		private:
			void close_internal()
			{
				STREAM_THREAD_ENSURE(&net_break_playback_download::close_internal, shared_from_this());

				if (!_dead)
				{
					_dead = true;
					net_interface::stream_connect_break(_client_ipaddr, 1, _straemType);

					_clink_ptr->close();
					_clink_ptr.reset();

					net_interface::OutputBandwidthControl::instance()->release_output_bandwidth(_unique_id);
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "port=%d, this=%p\n", _client_port, this);

					if (_pfs != NULL)
					{
						_pfs->release();
					}
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "port=%d, this=%p, _pfs=%p\n", _client_port, this, _pfs);
				}
			}

			 
			bool parse_msg(hl::json::document &hdoc)
			{
				unsigned int tseq;
				if (!hl::json::get(hdoc, "seq", tseq))
				{
					return false;
				}
				if (++_clink_ptr->_mseq != tseq)
				{
					return false;
				}

				std::string tmp;
				if (!hl::json::get(hdoc, "check_id", tmp))
				{
					return false;
				}
				if (tmp != _clink_ptr->_check_id)
					return false;
				return true;
			}

			 
			int file_download_start(std::string &sTime, std::string &eTime, unsigned int recType)
			{
				hl::json::document jdoc;
				if (_pfs)
					_pfs->release();
				_pfs = RfsFrameInterface::create();
				if (_pfs == NULL)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "pppnul, this=%p\n", this);
					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_MEMORY_NOT_ENOUGH, jdoc);
					return -1;
				}
				PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "st->%s, et=%s\n", sTime.c_str(), eTime.c_str());
				struct tm stm, etm;
				if (strptime(sTime.c_str(), "%m/%d/%YT%H:%M:%S", &stm) == NULL)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "pppnul, this=%p\n", this);

					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_PARAMETER_ERROR, jdoc);
					return -1;
				}
				if (strptime(eTime.c_str(), "%m/%d/%YT%H:%M:%S", &etm) == NULL)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "pppnul, this=%p\n", this);

					create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_PARAMETER_ERROR, jdoc);
					return -1;
				}

				RfsFrameInterface::SearchPeriodInfo parm;
				parm.startTime.year = stm.tm_year + 1900;
				parm.startTime.month = stm.tm_mon + 1;
				parm.startTime.day = stm.tm_mday;
				parm.startTime.hour = stm.tm_hour;
				parm.startTime.minute = stm.tm_min;
				parm.startTime.second = stm.tm_sec;
				parm.endTime.year = etm.tm_year + 1900;
				parm.endTime.month = etm.tm_mon + 1;
				parm.endTime.day = etm.tm_mday;
				parm.endTime.hour = etm.tm_hour;
				parm.endTime.minute = etm.tm_min;
				parm.endTime.second = etm.tm_sec;

				parm.chn = _channel;
				parm.streamType = _straemType;
				parm.recordType = recType;
				if (_pfs->start(parm))
				{
					return 0;
				}

				return 1;
			}
			bool _need_new_req = false;
			 
			int get_playback_data(const char *&dataptr, unsigned int &datalen)
			{
				int s32Ret = 0;
				RSFrameHead *phead = NULL;
				s32Ret = _pfs->getFrame(_playbackframe, true);
				if (s32Ret != 0)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ret=%d,this=%p\n", s32Ret, this);
					_need_new_req = true;
					return MsgNetNoFrameData;
				}
				else
				{
					phead = static_cast<RSFrameHead *>(_playbackframe.pFrameHead);
					if (phead == NULL)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "ret=%d,pheadnull this=%p\n", s32Ret, this);
						_need_new_req = true;
						return MsgNetFileEnd;
					}
					else
					{
						datalen = phead->FrameSize + sizeof(RSFrameHead);
						dataptr = static_cast<const char *>(_playbackframe.pFrameHead);
					}
				}
				return MsgNetFrameData;
			}

			 
			void nb_download_handle()
			{
				STREAM_THREAD_ENSURE(&net_break_playback_download::nb_download_handle, shared_from_this());

				if (_dead)
					return;
				if (net_interface::GetDevicePlaybackState())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart, this=%p\n", this);

					_clink_ptr->send_json_msg(MsgNetBreakDowload, re_playback_mutex, HL_STRAND_BIND(&net_break_playback_download::close_internal, shared_from_this()));
					return;
				}
				if (!_need_data)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "not need data, this=%p\n", this);

					_clink_ptr->send_json_msg(MsgNetNeedMoreFrame, re_ok, NULL);

					return;
				}

				if (_need_new_req)
					return;

				const char *pos = NULL;
				unsigned int datalen = 0;
				int ret = get_playback_data(pos, datalen);

				if (ret != MsgNetFrameData)
				{
					_clink_ptr->send_json_msg(ret, re_ok, NULL);
					return;
				}

				hl::json::document jhead;
				jhead.AddMember("msg_type", ret, jhead.GetAllocator());
				hl::json::string hstr(jhead);

				send_queue_node snode;

				const RSFrameHead *pHead = (const RSFrameHead *)(pos);

				if (net_interface::need_enc_stream(_channel, _straemType, _clink_ptr->_login_id) && msg_buf::e_enc_len > 0 && pHead->FrameType != RSPFrame && !_clink_ptr->_encdec_key.empty())
				{
					int enclen = 0;
					hl::shared_buffer frame_data;
					if (datalen > msg_buf::e_enc_len && (pHead->FrameType == RSIFrame || pHead->FrameType == RSVirIFrame))
					{
						enclen = msg_buf::e_enc_len;
						const char *pdata = pos + enclen;
						hl::shared_buffer tmp_data(pdata, datalen - enclen, pdata);
						frame_data = tmp_data;
					}
					else
					{
						enclen = datalen;
					}

					hl::json::document jbody;
					jbody.AddMember("encrypt_length", hl::crypto::aes_256_gcm::encrypt_out_len(enclen), jbody.GetAllocator());
					hl::json::string bstr(jbody);

					hl::shared_buffer enc_data(pos, enclen, pos);
					PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, "pHead->FrameType=%c, no=%u, datalen=%d\n", pHead->FrameType, pHead->FrameNo, datalen);

					if (!snode.msg.set_msg(hstr, bstr, enc_data, frame_data, _clink_ptr->_encdec_key))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart, this=%p\n", this);

						close_internal();
						return;
					}
				}
				else
				{
					hl::shared_buffer body(pos, datalen, pos), null_body;
					hl::json::document jbody;
					jbody.AddMember("encrypt_length", 0, jbody.GetAllocator());
					hl::json::string bstr(jbody);
					boost::container::vector<unsigned char> null_key;
					PRIVATE_DBG_PRINT(DBG_PRIVATE_DBG, "pHead->FrameType=%c, no=%u, datalen=%d\n", pHead->FrameType, pHead->FrameNo, datalen);

					if (!snode.msg.set_msg(hstr, bstr, null_body, body, _clink_ptr->_encdec_key))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart, this=%p\n", this);

						close_internal();
						return;
					}
				}

				snode.sended_cb = HL_STRAND_BIND(&net_break_playback_download::nb_download_handle, shared_from_this());
				_clink_ptr->start_write(snode);
			}

			 
			int parse_json_body(const msg_buf &msgbuf, unsigned int mt)
			{
				hl::json::document hdoc;
				if (hdoc.Parse<rapidjson::kParseStopWhenDoneFlag>(static_cast<const char *>(msgbuf.get_body().data()), msgbuf.get_body().size()).HasParseError())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid, msgtype=%u,this=%p\n", mt, this);

					return re_json_format_invalid;
				}
				if (!hdoc.IsObject())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid, msgtype=%u,this=%p\n", mt, this);

					return re_json_format_invalid;
				}

				unsigned int tseq;
				if (!hl::json::get(hdoc, "seq", tseq))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, " re_json_format_invalid, msgtype=%u,this=%p\n", mt, this);

					return re_json_format_invalid;
				}

				if (_clink_ptr->_mseq + 1 != tseq)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "seq error,_mseq=%u, tseq=%u,this=%p \n", _clink_ptr->_mseq, tseq, this);
					return re_close_direct;
				}

				_clink_ptr->_mseq = tseq;

				if (hl::json::get(hdoc, "need_data", _need_data))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d,this=%p\n", _need_data, mt, _client_port, this);
					return re_ok;
				}
				else
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d, this=%p\n", _need_data, mt, _client_port, this);

				int ret = re_ok;
				if (!hl::json::get(hdoc, "channel", _channel))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d, this=%p\n", _need_data, mt, _client_port, this);

					ret = re_json_format_invalid;
					return ret;
				}
				if (!hl::json::get(hdoc, "stream_type", _straemType))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d, this=%p\n", _need_data, mt, _client_port, this);

					ret = re_json_format_invalid;
					return ret;
				}
				if (!hl::json::get(hdoc, "record_type", _recordType))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d, this=%p\n", _need_data, mt, _client_port, this);

					ret = re_json_format_invalid;
					return ret;
				}
				if (!hl::json::get(hdoc, "start_date", _start_date))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d, this=%p\n", _need_data, mt, _client_port, this);

					ret = re_json_format_invalid;
					return ret;
				}
				if (!hl::json::get(hdoc, "start_time", _startTime))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d, this=%p\n", _need_data, mt, _client_port, this);

					ret = re_json_format_invalid;
					return ret;
				}
				if (!hl::json::get(hdoc, "end_date", _end_date))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d, this=%p\n", _need_data, mt, _client_port, this);

					ret = re_json_format_invalid;
					return ret;
				}
				if (!hl::json::get(hdoc, "end_time", _endTime))
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "needdata=%d, msgtype=%u,port=%d, this=%p\n", _need_data, mt, _client_port, this);

					ret = re_json_format_invalid;
					return ret;
				}
				_need_data = true;

				return re_ok;
			}
			 
			void recv_msg_handle(unsigned int msgtype, const msg_buf &mbuf)
			{
				STREAM_THREAD_ENSURE(&net_break_playback_download::recv_msg_handle, shared_from_this(), msgtype, mbuf);
				if (_dead)
					return;

				int ret = parse_json_body(mbuf, msgtype);
				if (ret == re_json_format_invalid)   
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart this=%p, port=%d\n", this, _client_port);

					  
					_clink_ptr->send_json_msg(msgtype, re_json_format_invalid, HL_STRAND_BIND(&net_break_playback_download::close_internal, shared_from_this()));
					return;
				}
				else if (ret == re_close_direct)   
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart this=%p, port=%d\n", this, _client_port);

					close_internal();
					return;
				}

				hl::expiration::flush_expired(web::key_manager::get_scope(), _clink_ptr->_key_id);

				switch (msgtype)
				{
				case MsgNetNeedMoreFrame:
					if (_need_data)
					{
						nb_download_handle();
					}
					break;
				case MsgNetBreakDowload:
				{
					std::string st = _start_date + "T" + _startTime;
					std::string ed = _end_date + "T" + _endTime;

					if (_unique_id.empty())
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "_unique_id empty, this=%p \n", this);

						close_internal();
						return;
					}

					int sret = -1;
					sret = file_download_start(st, ed, _recordType);
					if (sret == -1)
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart,this=%p \n", this);

						close_internal();
						return;
					}
					else if (sret == 0)
					{
						_clink_ptr->send_json_msg(MsgNetNoFrameData, re_ok, NULL);
						return;
					}
					_need_new_req = false;

					nb_download_handle();
				}
				break;
				default:
					break;
				}
			}

			 
			void go_nb_download()
			{
				STREAM_THREAD_ENSURE(&net_break_playback_download::go_nb_download, shared_from_this());

				if (_dead)
					return;

				std::string st = _start_date + "T" + _startTime;
				std::string ed = _end_date + "T" + _endTime;
				static int unique_i;
				net_interface::BandwidthInfo binfo;
				boost::format f("cplayback_%1%_%2%_ch%3%_%4%_%5%"); // printf
				f % _client_ipaddr.c_str() % _client_port % _channel % _recordType % (++unique_i);
				_unique_id = f.str();
				int sret = -1;

				sret = file_download_start(st, ed, _recordType);
				if (sret != -1)
				{
					binfo.optType = 1;
					binfo.channel = _channel;
					binfo.streamType = _straemType;
					binfo.usedBandwidth = 3 * 10240;
					if (!net_interface::OutputBandwidthControl::instance()->request_output_bandwidth(_unique_id, binfo))
					{
						PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart,this=%p \n", this);
						_clink_ptr->send_json_msg(MsgNetBreakDowload, re_no_bandwidth, HL_STRAND_BIND(&net_break_playback_download::close_internal, shared_from_this()));
						return;
					}
				}

				if (net_interface::GetDevicePlaybackState())
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart,this=%p \n", this);

					_clink_ptr->send_json_msg(MsgNetBreakDowload, re_playback_mutex, HL_STRAND_BIND(&net_break_playback_download::close_internal, shared_from_this()));
					return;
				}

				if (sret == -1)
				{
					PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "closestart,this=%p \n", this);

					close_internal();
					return;
				}
				else if (sret == 0)
				{
					_clink_ptr->send_json_msg(MsgNetNoFrameData, re_ok, NULL);
					return;
				}
				hl::json::document jdoc;
				create_log_json(jdoc, _channel, _clink_ptr->_user_index, _client_ipaddr, _startTime, _endTime, _start_date, _end_date);
				net_interface::writelog(LT_RECORD, (RLT_PLAYBACK), RE_OPERATE_SUCCESS, jdoc);

				nb_download_handle();
				_clink_ptr->set_msghandle_cb(std::bind(&net_break_playback_download::recv_msg_handle, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
		};

		 
		inline void start_break_playback(const msg_buf &msgbuf, const std::string &a, unsigned short p, base_link_ptr cptr)
		{
			boost::shared_ptr<net_break_playback_download> stream_ptr = boost::make_shared<net_break_playback_download>(cptr, a, p);

			if (stream_ptr == NULL)
			{
				return;
			}
			stream_ptr->handle_playback_msg(msgbuf);
		}

		void private_stream_service::start_single_link(const hl::socket::ptr &es_sock)
		{

			int id = ThreadBalancer::getInstance().getThreadId();
			base_link_ptr _slink_ptr = base_link_ptr(new base_link(es_sock, id));
			if (_slink_ptr)
			{
				_slink_ptr->go();
			}
		}

		private_stream_service::private_stream_service() : _old_http_switch(false), _old_https_switch(false)
		{
			regist_msg_handle::instance().register_msg(MsgNetPreview, std::bind(start_preview, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
			regist_msg_handle::instance().register_msg(MsgNetPlayback, std::bind(start_playback, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, MsgNetPlayback));
			regist_msg_handle::instance().register_msg(MsgNetDownload, std::bind(start_playback, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, MsgNetDownload));
			regist_msg_handle::instance().register_msg(MsgNetDualtalk, std::bind(start_dualtalk, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));

			 
			regist_msg_handle::instance().register_msg(MsgNetBreakDowload, std::bind(start_break_playback, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
		}

		void private_stream_service::start(bool http_switch, unsigned short http_port, bool https_switch, unsigned short https_port)
		{
			PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "---start-- \n");
			HL_STRAND_ENSURE(&private_stream_service::start, this, http_switch, http_port, https_switch, https_port);

			if (_old_http_port != http_port)
			{
				hl::protocol_adapter::instance().unregister_handle("MPTg", _old_http_port);
			}
			if (_old_https_port != https_port)
			{
				hl::protocol_adapter::instance().unregister_handle("MPTg", _old_https_port);
			}

			if (http_switch)
				hl::protocol_adapter::instance().register_handle("MPTg", HL_STRAND_BIND(&private_stream_service::start_single_link, this, std::placeholders::_1), http_port);

			if (https_switch)
				hl::protocol_adapter::instance().register_handle("MPTg", HL_STRAND_BIND(&private_stream_service::start_single_link, this, std::placeholders::_1), https_port);

			if (!http_switch)
				hl::protocol_adapter::instance().unregister_handle("MPTg", _old_http_port);
			if (!https_switch)
				hl::protocol_adapter::instance().unregister_handle("MPTg", _old_https_switch);

			_old_http_switch = http_switch;
			_old_http_port = http_port;
			_old_https_switch = https_switch;
			_old_https_port = https_port;
		}

		void private_stream_service::stop(bool http, bool https)
		{
			PRIVATE_DBG_PRINT(DBG_PRIVATE_ERR, "stop \n");
			HL_STRAND_ENSURE(&private_stream_service::stop, this, http, https);
			if (http)
				hl::protocol_adapter::instance().unregister_handle("MPTg", _old_http_port);

			if (https)
				hl::protocol_adapter::instance().unregister_handle("MPTg", _old_https_port);
		}

	}
}
