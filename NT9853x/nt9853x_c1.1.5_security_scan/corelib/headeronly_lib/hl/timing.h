#pragma once

#include <hl/context.h>
#include <boost/asio/steady_timer.hpp>
#include <boost/intrusive/list.hpp>

namespace hl
{
	namespace timing
	{
		class timer : public hl::context::object
		{
			typedef std::function<void(timer)> Handler;

			struct impl : public hl::context::object_impl<impl>
			{
				boost::asio::steady_timer _t;
				unsigned long long _circle;

				impl() : _t(get_io_context()), _circle(1)
				{

				}

				void once(unsigned long long milliseconds, const Handler& h)
				{
					stop();
					_t.expires_after(boost::asio::chrono::milliseconds(milliseconds));
					_t.async_wait(std::bind(&impl::on_once, shared_from_this(), _circle, h));
				}

				void on_once(unsigned long long circle, const Handler& h)
				{
					if (circle == _circle)
						h(shared_from_this());
				}

				void period(unsigned long long milliseconds, const Handler & h)
				{
					stop();
					start_period(milliseconds, h);
				}

				void start_period(unsigned long long milliseconds, const Handler & h)
				{
					_t.expires_after(boost::asio::chrono::milliseconds(milliseconds));
					_t.async_wait(std::bind(&impl::on_period, shared_from_this(), _circle, milliseconds, h));
				}

				void on_period(unsigned long long circle, unsigned long long milliseconds, const Handler & h)
				{
					if (circle == _circle)
					{
						h(shared_from_this());
						if (circle == _circle)
							start_period(milliseconds, h);
					}
				}

				void stop(const StopedHandler & h = NULL)
				{
					++_circle;
					_t.cancel();
					call_stoped_handler(h);
				}
			};

			impl::ptr _p;

			timer(const impl::ptr & p) : _p(p)
			{

			}

		public:
			timer() : _p(boost::make_shared<impl>())
			{

			}

			void once(unsigned long long milliseconds, const Handler & h)
			{
				call_in_main(_p, &impl::once, milliseconds, h);
			}

			void period(unsigned long long milliseconds, const Handler & h)
			{
				call_in_main(_p, &impl::period, milliseconds, h);
			}

			void stop(const StopedHandler & h = NULL)
			{
				call_in_main(_p, &impl::stop, h);
			}
		};

		class tick : public hl::context::object
		{
			typedef std::function<void(tick)> Handler;

			struct impl : public hl::context::object_impl<impl>
			{
				unsigned long long _expires_after;
				unsigned long long _expires_at;
				Handler _h;
				ptr _self;
				boost::intrusive::list_member_hook<> _hook;

				struct manager
				{
					typedef boost::intrusive::list<
						impl,
						boost::intrusive::member_hook<impl, boost::intrusive::list_member_hook<>, & impl::_hook>,
						boost::intrusive::constant_time_size<false>
					> list_type;
					list_type _list;
					unsigned long long _count;
					list_type::iterator _it;

					manager() : _count(1), _it(_list.end())
					{
						hl::timing::timer().period(499, std::bind(&manager::on_timer, this));
					}

					void on_timer()
					{
						++_count;
						if (_count % 2)
							return;

						for (_it = _list.begin(); _it != _list.end();)
						{
							if (_it->_expires_at <= _count)
							{
								_it->_expires_at = 0;
								impl& tmp = *_it;
								_it = _list.erase(_it);
								tmp.on_tick();
							}
							else
								++_it;
						}
					}

					static manager& instance()
					{
						static manager s_manager;
						return s_manager;
					}

					void add(impl* p)
					{
						bool need_link = !p->_expires_at;
						p->_expires_at = _count + p->_expires_after / 500;
						if (need_link)
							_list.push_front(*p);
					}

					void reset(impl* p)
					{
						if (p->_expires_at)
							p->_expires_at = _count + p->_expires_after / 500;
					}

					void del(impl* p)
					{
						if (!p->_expires_at)
							return;
						if (p == _it.operator->())
							++_it;
						_list.erase(_list.iterator_to(*p));
						p->_expires_at = 0;
					}
				};

				impl() : _expires_at(0)
				{

				}

				void once(unsigned long long milliseconds, const Handler& h)
				{
					_expires_after = milliseconds;
					_h = h;
					_self = shared_from_this();
					manager::instance().add(this);
				}

				void on_tick()
				{
					Handler h(_h);
					ptr p = shared_from_this();

					_h = NULL;
					_self.reset();

					h(p);
				}

				void reset()
				{
					manager::instance().reset(this);
				}

				void stop(const StopedHandler& h = NULL)
				{
					manager::instance().del(this);
					call_stoped_handler(h);
				}
			};

			impl::ptr _p;

			tick(const impl::ptr& p) : _p(p)
			{

			}

		public:
			tick() : _p(boost::make_shared<impl>())
			{

			}

			void once(unsigned long long milliseconds, const Handler& h)
			{
				call_in_main(_p, &impl::once, milliseconds, h);
			}

			void reset()
			{
				call_in_main(_p, &impl::reset);
			}

			void stop(const StopedHandler& h = NULL)
			{
				call_in_main(_p, &impl::stop, h);
			}
		};
	}
}
