#pragma once
#include <string>

#include <curl/curl.h>

namespace hl
{
	namespace http
	{
		inline std::string unescape(const std::string& s)
		{
			CURL* curl = curl_easy_init();
			std::string d;
			int out_len = 0;
			char* p = curl_easy_unescape(curl, s.c_str(), s.size(), &out_len);

			if (p)
			{
				d.assign(p, out_len);
				curl_free(p);
				p = NULL;
			}

			curl_easy_cleanup(curl);
			return d;
		}

		inline std::string escape(const std::string& s)
		{
			CURL* curl = curl_easy_init();
			std::string d;
			char* p = curl_easy_escape(curl, s.c_str(), s.size());

			if (p)
			{
				d.assign(p);
				curl_free(p);
				p = NULL;
			}

			curl_easy_cleanup(curl);
			return d;
		}
	}
}
