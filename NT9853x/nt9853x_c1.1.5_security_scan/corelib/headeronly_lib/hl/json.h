#pragma once

#include <hl/smart_buffer.h>
#include <rapidjson/document.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h> 
#include <boost/array.hpp>

namespace hl
{
	namespace json
	{
		using ::rapidjson::kObjectType;
		using ::rapidjson::kArrayType;
		using ::rapidjson::Value;

		namespace __detail
		{
			typedef ::rapidjson::MemoryPoolAllocator<> Allocator;

			class compact_string
			{
			public:
				compact_string(const Value& v, size_t initial_capacity = 1024) : _buf(NULL, initial_capacity)
				{
					if (!v.IsNull())
					{
						::rapidjson::Writer< ::rapidjson::StringBuffer> w(_buf);
						v.Accept(w);
					}
				}

				~compact_string() {}

				const char *data() const
				{
					return _buf.GetString();
				}

				size_t size() const
				{
					return _buf.GetSize();
				}

				operator std::string() const
				{
					return std::string(data(), size());
				}

				operator boost::string_view() const
				{
					return boost::string_view(data(), size());
				}

			private:
				::rapidjson::StringBuffer _buf;
			};
		}

		typedef __detail::compact_string string;
	}

	namespace json
	{
		class document : public ::rapidjson::Document
		{
			boost::array<char, (16 << 10)> _buf;
			__detail::Allocator _allocator;

		public:
			document() : ::rapidjson::Document(&_allocator), _allocator(_buf.data(), _buf.size())
			{
				SetObject();
			}

			using ::rapidjson::Document::Parse;

			template <typename View>
			typename boost::enable_if<is_data_view<View>, document&>::type Parse(const View& v)
			{
				Parse(static_cast<const char *>(v.data()), v.size());
				return *this;
			}

			~document() {}

			operator hl::shared_buffer() const
			{
				return string(*this);
			}
		};

		inline const Value& null_value()
		{
			static Value s_instance;
			return s_instance;
		}

		class shared_value
		{
		public:
			BOOST_DEFAULTED_FUNCTION(shared_value(), {})

			shared_value(const Value& v)
			{
				*this = v;
			}

			~shared_value() {}

			void operator=(const Value& v)
			{
				reset();
				if (v.IsNull())
					return;

				document d;
				d.CopyFrom(v, d.GetAllocator());

				_d = boost::make_shared<data>(d.GetAllocator().Size(), v);
			}

			const Value& access() const
			{
				if (_d)
					return _d->access();
				return null_value();
			}

			operator const Value&() const
			{
				return access();
			}

			operator hl::shared_buffer() const
			{
				return string(access());
			}

			void reset()
			{
				_d.reset();
			}

		private:
			class data
			{
				__detail::Allocator _a;
				::rapidjson::Document _d;

			public:
				data(size_t s, const Value& v) : _a(s), _d(&_a)
				{
					_d.CopyFrom(v, _a);
				}

				~data() {}

				const Value& access() const
				{
					return _d;
				}
			};
			
			boost::shared_ptr<const data> _d;
		};	

		inline const Value& get(const Value& o, Value::StringRefType member_name)
		{
			Value::ConstMemberIterator it;
			if (o.IsObject() && (it = o.FindMember(Value(member_name))) != o.MemberEnd())
				return it->value;

			return null_value();
		}

		template <typename T>
		inline bool get(const Value& o, Value::StringRefType member_name, T& v)
		{
			const Value& mv = get(o, member_name);
			if (!mv.Is<T>())
				return false;

			v = mv.Get<T>();
			return true;
		}

		inline bool get(const Value& o, Value::StringRefType member_name, boost::string_view& v)
		{
			const Value& mv = get(o, member_name);
			if (!mv.IsString())
				return false;

			v = boost::string_view(mv.GetString(), mv.GetStringLength());
			return true;
		}

		inline bool get(const Value& o, Value::StringRefType member_name, hl::buffer_view& v)
		{
			boost::string_view sv;
			if (!get(o, member_name, sv))
				return false;

			v = sv;
			return true;
		}

		inline bool get(const Value& o, Value::StringRefType member_name, hl::shared_buffer& v)
		{
			boost::string_view sv;
			if (!get(o, member_name, sv))
				return false;

			v = sv;
			return true;
		}
	}
}