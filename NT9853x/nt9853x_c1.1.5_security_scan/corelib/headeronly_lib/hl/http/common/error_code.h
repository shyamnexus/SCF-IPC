#pragma once

#include <string>

namespace hl
{
	namespace http
	{
		class error_codes
		{
		public:
			enum
			{
				OK = 0,
				URL_PARSE_ERR = 100,
			};

		private:

			unsigned int _type;
			std::string _category;

			void set_category(unsigned int type)
			{
				switch (type)
				{
				case OK:
				{
					break;
				}
				case URL_PARSE_ERR:
				{
					_category.assign("URL_PARSE_ERR");
					break;
				}
				default:
					break;
				}
			}

		public:

			explicit error_codes() : _type(0)
			{

			}

			explicit error_codes(unsigned int type) : _type(type)
			{
				set_category(type);
			}

			void assign(unsigned int type)
			{
				set_category(type);
			}

			unsigned int type()
			{
				return _type;
			}

			std::string message() const
			{
				return _category;
			}

			bool operator()() const
			{
				return !_category.empty();
			}
		};
	}
}
