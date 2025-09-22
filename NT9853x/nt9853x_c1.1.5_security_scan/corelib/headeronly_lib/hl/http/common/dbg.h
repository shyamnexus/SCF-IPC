#pragma once
#include <hl/pp.h>

#include <boost/format.hpp>

#include <string>
#include <iostream>

#ifndef BOOST_PP_LOCAL_LIMITS
#define BOOST_PP_LOCAL_LIMITS (0, 19)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __HTTP_DBG_I(const std::string& module, const std::string& func, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%:%3%] : ") % module % func % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()

#endif

#define HTTP_DBG(module, ...)  __HTTP_DBG_I(module, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define HTTP_COMM(...)  HTTP_DBG("http_comm", ##__VA_ARGS__)

#define HTTP_CLIENT(...)  HTTP_DBG("http_client", ##__VA_ARGS__)

#define HTTP_SERVER(...)  HTTP_DBG("http_server", ##__VA_ARGS__)
