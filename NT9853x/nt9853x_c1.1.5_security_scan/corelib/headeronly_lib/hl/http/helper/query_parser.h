#pragma once

#include <string>
#include <hl/http/helper/expression.h>
#include <hl/http/helper/escape.h>

namespace hl
{
	namespace http
	{
		namespace helper
		{
			template<class T>
			inline void query_parser(const char* query, T& t)
			{
				if (!query)
					return;

				const char* start = NULL;

				while (*query != '\0')
				{
					start = query;
					while (*query != '\0' && *query != '&')
						++query;

					query_field field;
					if (!query_field_parser(std::string(start, query), field))
						return;

					t[unescape(field.key)] = unescape(field.value);

					if (*query == '\0')
						return;

					++query;
				}

				return;
			}
		}
	}
}
