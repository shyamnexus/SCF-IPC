#pragma once
#include <openssl/evp.h>  
#include <openssl/bio.h>  
#include <openssl/buffer.h>    

#include <algorithm>
#include <string>
#include <boost/container/vector.hpp>

namespace web
{
	namespace base64
	{
		inline std::string byte_to_hexstr(const boost::container::vector<unsigned char> &bvc)
		{
			std::string outstr;

			boost::container::vector<char> buf(4, 0);

			for (unsigned int i = 0; i < bvc.size(); i++)
			{
				sprintf_s(buf.data(), buf.size(), "%02x", bvc[i]);
				outstr += buf.data();
			}

			return outstr;
		}
		inline std::string encode(const char *buffer, int length, bool newLine = false)
		{
			BIO *bmem = NULL;
			BIO *b64 = NULL;
			BUF_MEM *bptr = NULL;

			b64 = BIO_new(BIO_f_base64());
			if (!newLine) {
				BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
			}
			bmem = BIO_new(BIO_s_mem());
			b64 = BIO_push(b64, bmem);
			BIO_write(b64, buffer, length);
			BIO_flush(b64);
			BIO_get_mem_ptr(b64, &bptr);
			//BIO_set_close(b64, BIO_NOCLOSE);

			std::string buf;
			buf.reserve(bptr->length + 1);
			buf.resize(bptr->length);
			std::copy(bptr->data, bptr->data + bptr->length, &buf.at(0));

			BIO_free_all(b64);

			return buf;
		}

		// base64 ����
		inline std::string decode(const char *input, int length, bool newLine = false)
		{
			BIO *b64 = NULL;
			BIO *bmem = NULL;

			std::string buffer;
			buffer.resize(length);
			std::fill(buffer.begin(), buffer.end(), (unsigned char)0);

			b64 = BIO_new(BIO_f_base64());
			if (!newLine) {
				BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
			}
			bmem = BIO_new_mem_buf(input, length);
			bmem = BIO_push(b64, bmem);
			int len = BIO_read(bmem, &buffer.at(0), length);
			BIO_free_all(bmem);
			if (len < 0)
				return std::string();

			std::string res(buffer.c_str(), len);

			return res;
		}
	}
}
