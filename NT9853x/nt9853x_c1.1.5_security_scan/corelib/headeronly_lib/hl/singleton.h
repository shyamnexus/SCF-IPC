#pragma once

namespace hl
{
	template <typename T, typename Tag = T>
	class singleton
	{
		struct creator
		{
			creator()
			{
				singleton<T, Tag>::instance();
			}

			void do_nothing() { }
		};

		static creator s_creator;

		singleton();

		~singleton()
		{

		}

	public:
		static T& instance()
		{
			static T obj;
			s_creator.do_nothing();
			return obj;
		}
	};

	template <typename T, typename Tag>
	typename singleton<T, Tag>::creator singleton<T, Tag>::s_creator;
}
