#pragma once

#include <boost/core/enable_if.hpp>
#include <boost/type_traits/is_same.hpp>
#include <boost/tti/has_member_function.hpp>
#include <boost/utility/string_view.hpp>
#include <boost/smart_ptr/make_shared.hpp>
#include <boost/smart_ptr/weak_ptr.hpp>
#include <algorithm>

namespace hl
{
	namespace __smart_buffer_detail
	{
		BOOST_TTI_HAS_MEMBER_FUNCTION(data)
		BOOST_TTI_HAS_MEMBER_FUNCTION(size)

		template <typename T>
		struct is_data_view : boost::mpl::bool_<
			(has_member_function_data<T, const char *, boost::mpl::vector<>, boost::function_types::const_qualified>::value ||
				has_member_function_data<T, const void *, boost::mpl::vector<>, boost::function_types::const_qualified>::value)
			&& has_member_function_size<T, size_t, boost::mpl::vector<>, boost::function_types::const_qualified>::value
		> {};
	}
	
	using __smart_buffer_detail::is_data_view;

	class buffer_view
	{
		const void *_data;
		size_t _size;

	public:
		buffer_view() : _data(NULL), _size(0) {}

		buffer_view(const void *data, size_t size)
		{
			set(data, size);
		}

		template <typename View>
		buffer_view(const View& v, typename boost::enable_if<is_data_view<View> >::type * = NULL)
		{
			set(v.data(), v.size());
		}

		~buffer_view() {}

		void set(const void *data, size_t size)
		{
			if (data && size)
			{
				_data = data;
				_size = size;
			}
			else
			{
				_data = NULL;
				_size = 0;
			}
		}

		template <typename View>
		typename boost::enable_if<is_data_view<View> >::type set(const View& v)
		{
			set(v.data(), v.size());
		}

		const void *data() const
		{
			return _data;
		}

		size_t size() const
		{
			return _size;
		}

		template <typename T>
		typename boost::disable_if<boost::is_same<T, char>, const T *>::type data() const
		{
			return static_cast<const T *>(_data);
		}

		operator std::string() const
		{
			return std::string(static_cast<const char *>(_data), _size);
		}

		operator boost::string_view() const
		{
			return boost::string_view(static_cast<const char *>(_data), _size);
		}
	};

	class shared_buffer
	{
		friend class weak_buffer;

		boost::shared_ptr<const void> _data;
		size_t _size;

		template <typename T>
		struct null_deleter
		{
			T _owner;

			null_deleter(const T& owner) : _owner(owner) {}

			~null_deleter() {}

			template <typename U>
			void operator()(U *) const {}
		};

	public:
		shared_buffer() : _size(0) {}

		shared_buffer(const boost::shared_ptr<const void>& data, size_t size)
		{
			set(data, size);
		}

		template <typename T>
		shared_buffer(const void *data, size_t size, const T& owner)
		{
			set(data, size, owner);
		}

		shared_buffer(const void *data, size_t size)
		{
			set(data, size);
		}

		template <typename View>
		shared_buffer(const View& v, typename boost::enable_if<is_data_view<View> >::type * = NULL)
		{
			set(v.data(), v.size());
		}

		~shared_buffer() {}

		void reset()
		{
			_data.reset();
			_size = 0;
		}

		void set(const boost::shared_ptr<const void>& data, size_t size)
		{
			if (data && size)
			{
				_data = data;
				_size = size;
			}
			else
				reset();
		}

		template <typename T>
		void set(const void* data, size_t size, const T& owner)
		{
			if (data && size)
			{
				_data = boost::shared_ptr<const void>(data, null_deleter<T>(owner));
				_size = size;
			}
			else
				reset();
		}

		void set(const void* data, size_t size)
		{
			reset();

			if (data && size)
			{
				unsigned char* p = static_cast<unsigned char *>(malloc(size));
				if (!p)
					return;
				const unsigned char *src = static_cast<const unsigned char *>(data);
				std::copy(src, src + size, p);

				_data = boost::shared_ptr<unsigned char>(p, &free);
				_size = size;
			}
		}

		template <typename View>
		typename boost::enable_if<is_data_view<View> >::type set(const View& v)
		{
			set(v.data(), v.size());
		}

		void *allocate(size_t size)
		{
			reset();

			if (!size)
				return NULL;

			void *p = malloc(size);
			if (!p)
				return NULL;

			_data = boost::shared_ptr<const void>(p, &free);
			_size = size;
			return p;
		}

		const void *data() const
		{
			return _data.get();
		}

		size_t size() const
		{
			return _size;
		}

		template <typename T>
		typename boost::disable_if<boost::is_same<T, char>, const T *>::type data() const
		{
			return static_cast<const T *>(_data.get());
		}

		operator std::string() const
		{
			return std::string(static_cast<const char *>(_data.get()), _size);
		}

		operator boost::string_view() const
		{
			return boost::string_view(static_cast<const char *>(_data.get()), _size);
		}
	};

	class weak_buffer
	{
		boost::weak_ptr<const void> _data;
		size_t _size;

	public:
		weak_buffer() : _size(0) {}

		weak_buffer(const shared_buffer& sb) : _data(sb._data), _size(sb._size) {}

		~weak_buffer() {}

		void operator=(const shared_buffer& sb)
		{
			_data = sb._data;
			_size = sb._size;
		}

		operator shared_buffer() const
		{
			return shared_buffer(_data.lock(), _size);
		}

		void reset()
		{
			_data.reset();
			_size = 0;
		}
	};
}