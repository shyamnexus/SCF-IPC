#pragma once

#include <hl/pp.h>

#include <boost/format.hpp>

#include <string>
#include <iostream>

// #define DBG

#define BOOST_PP_LOCAL_LIMITS (0, 19)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __ONVIF_DISCOVERY_DBG_I(const std::string& module, const std::string& func, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%:%3%] : ") % module % func % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()

#define ONVIF_DISCOVERY_DBG(module, ...)  __ONVIF_DISCOVERY_DBG_I(module, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define DISCOVERY_DBG(...) ONVIF_DISCOVERY_DBG("ONVIF_DISCOVERY", ##__VA_ARGS__)
#define DISCOVERY_CLIENT_DBG(...) ONVIF_DISCOVERY_DBG("ONVIF_DISCOVERY_CLIENT", ##__VA_ARGS__)
#define DISCOVERY_SERVER_DBG(...) ONVIF_DISCOVERY_DBG("ONVIF_DISCOVERY_SERVER", ##__VA_ARGS__)