#pragma once
#include "impl.h"

namespace rs_dash
{
	class playback_handler : public hl::strand::cpu, public boost::enable_shared_from_this<playback_handler>, public boost::asio::coroutine
	{
	private:
		bool _dead;
		unsigned int _time;
		boost::shared_ptr<impl> _handler_v;
		boost::shared_ptr<impl> _handler_a;
		boost::asio::steady_timer _timer;

		search_param _start_param;
		handler_start_cb_type _start_cb;
		handler_timeout_cb_type _timeout_cb;
		int _bandwidth{0};

		void on_impl_start(handle_result_type result, int bandwidth)
		{
			if (_dead)
				return;

			printf("\033[0;31m cdp [%s][%d] result:%d \033[0;39m \n", __func__, __LINE__, (int)result);
			if (START_OK == result)
			{
				_bandwidth = bandwidth;
				go();
				return;
			}

			if (_start_cb)
			{
				_start_cb(result, 0);
				_start_cb = NULL;
				close();
				return;
			}
		}

		void on_timer()
		{
			if (_dead)
				return;

			if (_time++ == 6)
			{
				DASH_PLAYBACK_DBG("time out");
				close();
				return;
			}
			timing_handle();
		}

		void timing_handle()
		{
			_timer.expires_after(boost::asio::chrono::milliseconds(5 * 1000));
			_timer.async_wait(HL_STRAND_BIND(&playback_handler::on_timer, shared_from_this()));
		}

#include <boost/asio/yield.hpp>	
		void go()
		{
			if (_dead)
				return;

			reenter(this)
			{
				timing_handle();

				yield _handler_v->start(_start_param, HL_STRAND_BIND(&playback_handler::on_impl_start, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				yield _handler_a->start(_start_param, HL_STRAND_BIND(&playback_handler::on_impl_start, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				if (_start_cb)
				{
					_start_cb(START_OK, _bandwidth);
					_start_cb = NULL;
				}
			}

		}
#include <boost/asio/unyield.hpp>

	public:
		playback_handler() : _dead(false), _time(0), _handler_v(boost::make_shared<impl>()), _handler_a(boost::make_shared<impl>(true)), _timer(get_strand())
		{

		}

		~playback_handler()
		{
			DASH_PLAYBACK_DBG("~playback_handler");
		}

		void start(const search_param& param, const handler_start_cb_type& start_cb, const handler_timeout_cb_type& timeout_cb)
		{
			HL_STRAND_ENSURE(&playback_handler::start, shared_from_this(), param, start_cb, timeout_cb);
			if (_dead)
				return;

			_start_param = param;
			_start_cb = start_cb;
			_timeout_cb = timeout_cb;
			go();
		}

		void close()
		{
			HL_STRAND_ENSURE(&playback_handler::close, shared_from_this());

			if (_dead)
				return;

			_dead = true;
			_timer.cancel();
			if (_handler_v)
			{
				_handler_v->close(OUTSIDE_CLOSE);
			}
			if (_handler_a)
			{
				_handler_a->close(OUTSIDE_CLOSE);
			}
			if (_timeout_cb)
			{
				_timeout_cb();
				_timeout_cb = NULL;
			}

			_start_cb = NULL;
		}

		void keep_alive()
		{
			HL_STRAND_ENSURE(&playback_handler::keep_alive, shared_from_this());
			if (_dead)
				return;

			_time = 0;
		}

		void send_mpd(const std::string& id, const web::reply_handle_type& handle)
		{
			HL_STRAND_ENSURE(&playback_handler::send_mpd, shared_from_this(), id, handle);
			if (_dead)
				return;

			_handler_v->send_mpd(id, handle);
		}

		void send_video_init(const web::reply_handle_type& handle, const handler_send_cb_type& cb)
		{
			HL_STRAND_ENSURE(&playback_handler::send_video_init, shared_from_this(), handle, cb);
			if (_dead)
				return;

			_handler_v->send_init(handle, cb);
		}

		void send_audio_init(const web::reply_handle_type& handle, const handler_send_cb_type& cb)
		{
			HL_STRAND_ENSURE(&playback_handler::send_audio_init, shared_from_this(), handle, cb);
			if (_dead)
				return;

			_handler_a->send_init(handle, cb);
		}

		void send_video_seg(unsigned int restart, unsigned int seg, bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, const handler_send_cb_type& cb)
		{
			HL_STRAND_ENSURE(&playback_handler::send_video_seg, shared_from_this(), restart, seg, result, conn, body, cb);
			if (_dead)
				return;

			_handler_v->send_seg(restart, seg, result, conn, body, cb);
		}

		void send_audio_seg(unsigned int restart, unsigned int seg, bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, const handler_send_cb_type& cb)
		{
			HL_STRAND_ENSURE(&playback_handler::send_audio_seg, shared_from_this(), restart, seg, result, conn, body, cb);
			if (_dead)
				return;

			_handler_a->send_seg(restart, seg, result, conn, body, cb);
		}
	};
	typedef boost::shared_ptr<playback_handler> playback_handler_ptr;
}
