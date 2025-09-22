#pragma once

#include <hl/mutex.h>
#include <hl/strand.h>
#include <boost/container/map.hpp>
#include <boost/container/vector.hpp>
#include <boost/container/list.hpp>
#include <string>
#include <list>
#include <map>

#include <boost/typeof/typeof.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>
#include  <boost/make_shared.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/foreach.hpp>
#include <boost/enable_shared_from_this.hpp>

namespace hl
{
	namespace expiration
	{
		typedef hl::strand::callback<void(const std::string&)> expired_notify_t;
		struct notify_id
		{
			std::list<boost::shared_ptr<expired_notify_t> >::iterator cit;
			boost::weak_ptr<expired_notify_t> weak_notify;
		};

		namespace __detail
		{
			class item 
			{
				boost::shared_ptr<void> _value;
				std::list<boost::shared_ptr<expired_notify_t> > _notifys;

				unsigned long long _tick;
				size_t _expired_time;
				bool _is_no_expired;

			public:
				std::string destroy_reason;

				item(const boost::shared_ptr<void>& value, size_t expired_time, const std::string& default_destroy_reason) : _value(value), _tick(0), _expired_time(expired_time), destroy_reason(default_destroy_reason)
				{
					if (expired_time)
						_is_no_expired = false;
					else
						_is_no_expired = true;
				}

				boost::shared_ptr<void> get(bool is_flush)
				{
					if (is_flush)
						_tick = 0;

					return _value;
				}

				bool is_expired()
				{
					if (_is_no_expired)
						return false;

					if (++_tick >= _expired_time)
						return true;

					return false;
				}

				void flush_expired()
				{
					_tick = 0;
				}

				void up_expired_time(size_t t)
				{
					_tick = 0;

					if (t == 0)
						_is_no_expired = true;
					else
					{
						_is_no_expired = false;
						_expired_time = t;
					}
				}

				notify_id insert(const expired_notify_t& expiration_notify)
				{
					notify_id nid;
					nid.cit = _notifys.insert(_notifys.end(), boost::make_shared<expired_notify_t>(expiration_notify));
					nid.weak_notify = *nid.cit;
					return nid;
				}

				void erase(const notify_id& nid)
				{
					if (!nid.weak_notify.lock())
						return;

					_notifys.erase(nid.cit);
				}

				~item()
				{
					BOOST_FOREACH(const boost::shared_ptr<expired_notify_t>& notify, _notifys)
					{
						(*notify)(destroy_reason);
					}
				}
			};

			class impl : public hl::strand::cpu
			{
				std::map<std::string, std::map<std::string, item> > _store;
				hl::mutex _mutex;

				boost::asio::steady_timer _timer;

				void on_timer()
				{
					hl::mutex::scoped_lock lock(_mutex);

					std::map<std::string, std::map<std::string, item> >::iterator _store_it = _store.begin();
					for (; _store_it != _store.end(); ++_store_it)
					{
						for (std::map<std::string, item>::iterator item_it = _store_it->second.begin(); item_it != _store_it->second.end(); )
						{
							if (item_it->second.is_expired())
							{
								item_it = _store_it->second.erase(item_it);
								continue;
							}

							++item_it;
						}
					}

					strat_timer();
				}

				void strat_timer()
				{
					_timer.expires_after(boost::asio::chrono::seconds(1));
					_timer.async_wait(HL_STRAND_BIND(&impl::on_timer, this));
				}

				void destroy_nolock(const std::string& scope, const std::string& key, const std::string& destroy_reason = "")
				{
					BOOST_AUTO(_store_it, _store.find(scope));
					if (_store_it == _store.end())
						return;

					BOOST_AUTO(item_it, _store_it->second.find(key));
					if (item_it == _store_it->second.end())
						return;

					item_it->second.destroy_reason = destroy_reason;
					_store_it->second.erase(item_it);
				}

			public:
				impl() : _timer(get_strand())
				{
					strat_timer();
				}
				
				bool create(const std::string& scope, const std::string& key, const boost::shared_ptr<void>& value, size_t expired_time, const expired_notify_t& expired_notify, const std::string& default_destroy_reason)
				{
					hl::mutex::scoped_lock lock(_mutex);

					BOOST_AUTO(it, _store[scope].find(key));
					if (it != _store[scope].end())
						return false;

					BOOST_AUTO(pairib, _store[scope].insert(std::pair<std::string, item>(key, item(value, expired_time, default_destroy_reason))));
					if (!pairib.second)
						return false;

					if (expired_notify)
						pairib.first->second.insert(expired_notify);

					return true;
				}

				boost::shared_ptr<void> get(const std::string& scope, const std::string& key, notify_id& nid, const expired_notify_t& expired_notify, bool is_flush)
				{
					hl::mutex::scoped_lock lock(_mutex);

					BOOST_AUTO(_store_it, _store.find(scope));
					if (_store_it == _store.end())
						return boost::shared_ptr<void>();

					BOOST_AUTO(_item_it, _store_it->second.find(key));
					if (_item_it == _store_it->second.end())
						return boost::shared_ptr<void>();

					if (expired_notify)
					{
						nid = _item_it->second.insert(expired_notify);
					}

					return _item_it->second.get(is_flush);
				}

				void flush_expired(const std::string& scope, const std::string& key)
				{
					hl::mutex::scoped_lock lock(_mutex);

					BOOST_AUTO(_store_it, _store.find(scope));
					if (_store_it == _store.end())
						return;

					BOOST_AUTO(_item_it, _store_it->second.find(key));
					if (_item_it == _store_it->second.end())
						return;

					_item_it->second.flush_expired();
				}

				void erase_notify(const std::string& scope, const std::string& key, const notify_id& nid)
				{
					hl::mutex::scoped_lock lock(_mutex);

					BOOST_AUTO(_store_it, _store.find(scope));
					if (_store_it == _store.end())
						return;

					BOOST_AUTO(_item_it, _store_it->second.find(key));
					if (_item_it == _store_it->second.end())
						return;

					_item_it->second.erase(nid);
				}

				void destroy(const std::string& scope, const std::string& key, const std::string& destroy_reason = "")
				{
					hl::mutex::scoped_lock lock(_mutex);
					destroy_nolock(scope, key, destroy_reason);
				}

				void up_expired_time(const std::string& scope, const std::string& key, size_t time)
				{
					hl::mutex::scoped_lock lock(_mutex);

					BOOST_AUTO(_store_it, _store.find(scope));
					if (_store_it == _store.end())
						return;

					BOOST_AUTO(_item_it, _store_it->second.find(key));
					if (_item_it == _store_it->second.end())
						return;

					_item_it->second.up_expired_time(time);
				}

				static impl& instance()
				{
					static impl s_impl;
					return s_impl;
				}
			};
		}

		inline bool create(const std::string& scope, const std::string& key, const boost::shared_ptr<void>& value, size_t expired_time, const expired_notify_t& expired_notify = NULL, const std::string& default_destroy_reason = "")
		{
			HL_CALL_STACK_FRAME_LINE();
			return __detail::impl::instance().create(scope, key, value, expired_time, expired_notify, default_destroy_reason);
		}

		inline const boost::shared_ptr<void> get(const std::string& scope, const std::string& key, notify_id& nid, const expired_notify_t& expired_notify = NULL, bool is_flush = true)
		{
			HL_CALL_STACK_FRAME_LINE();
			return __detail::impl::instance().get(scope, key, nid, expired_notify, is_flush);
		}

		inline void flush_expired(const std::string& scope, const std::string& key)
		{
			HL_CALL_STACK_FRAME_LINE();
			__detail::impl::instance().flush_expired(scope, key);
		}

		inline void erase_notify(const std::string& scope, const std::string& key, const notify_id& nid)
		{
			HL_CALL_STACK_FRAME_LINE();
			__detail::impl::instance().erase_notify(scope, key, nid);
		}

		inline void destroy(const std::string& scope, const std::string& key, const std::string& destroy_reason = "")
		{
			HL_CALL_STACK_FRAME_LINE();
			__detail::impl::instance().destroy(scope, key, destroy_reason);
		}

		inline void up_expired_time(const std::string& scope, const std::string& key, size_t time)
		{
			HL_CALL_STACK_FRAME_LINE();
			__detail::impl::instance().up_expired_time(scope, key, time);
		}
	}
}
