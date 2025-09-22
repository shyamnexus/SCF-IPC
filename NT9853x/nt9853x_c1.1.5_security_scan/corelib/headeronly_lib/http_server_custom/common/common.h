#pragma once
#include <hl/smart_buffer.h>
#include <boost/archive/iterators/base64_from_binary.hpp>
#include <boost/archive/iterators/binary_from_base64.hpp>
#include <boost/archive/iterators/transform_width.hpp>

namespace hl
{
	namespace http_server_custom
	{
		/**
			return 0 success

		**/

		inline hl::shared_buffer  Base64Decode(const void* input, size_t size)
		{
			if (!input || size % 4 != 0)
				return hl::shared_buffer();

			typedef boost::archive::iterators::transform_width<boost::archive::iterators::binary_from_base64\
				<const unsigned char*>, 8, 6> Base64DecodeIter;

			size_t buf_size = size / 4 * 3;
			char* p;
			const unsigned char* input_end = (const unsigned char*)input + size;
			char* buf = (char*)malloc(buf_size);
			boost::shared_ptr<void> ret(buf, &free);

			try
			{
				p = std::copy(Base64DecodeIter(input),
					Base64DecodeIter(input_end),
					buf);
			}
			catch (...)
			{
				return hl::shared_buffer();
			}

			size_t real_size = p - buf;
			real_size -= *(input_end - 1) == '=';
			real_size -= *(input_end - 2) == '=';

			return hl::shared_buffer(ret, real_size);
		}

		inline void ParseClientBase(const char* AuthorData, char* pUsername, char* pPasswd)
		{
			size_t pos;
			hl::shared_buffer s = Base64Decode((const void*)AuthorData, strlen(AuthorData));
			std::string basicstr = std::string((const char*)(s.data()), s.size());
			if ((pos = basicstr.find(":")) != std::string::npos)
			{
				std::string puser, passwd;
				puser.assign(basicstr, 0, pos);
				passwd.assign(basicstr, pos + 1, basicstr.size());
				snprintf(pUsername, 32, "%s", puser.c_str());
				snprintf(pPasswd, 32, "%s", passwd.c_str());
			}
		}
	}
}