#include <hl/smart_buffer.h>

// #include <boost/convert.hpp>
// #include <boost/convert/strtol.hpp>
// #include <boost/convert/stream.hpp>
#include <boost/typeof/typeof.hpp>
//#include <boost/detail/lightweight_test.hpp>

#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>  
#include <rapidjson/stringbuffer.h>

#include <iostream>
#include <queue>

#include <rs_buffer/rs_buffer.h>
#include <hl/net_driver.h>

namespace rs_buffer_stat
{
    struct _chack_pthread;
    typedef ho::net_service2<_chack_pthread> chack_service;
    
    struct chacker
    {
        static void chack()
        {
            ho::thread::sleep(1000 * 5);

            for (;;)
            {
                ho::thread::sleep(1000 * 5);

                {
                    hl::json::document doc;
                    rs_buffer::get_buffer_info(doc);
                    rapidjson::StringBuffer  buffer;
                    rapidjson::Writer<rapidjson::StringBuffer>  writer(buffer);
                    doc.Accept(writer);
                    std::cout << "buffer_info :  " << buffer.GetString() << "\n";
                }

                {
                    hl::json::document doc;
                    rs_buffer::get_streams_info(doc);
                    rapidjson::StringBuffer  buffer;
                    rapidjson::Writer<rapidjson::StringBuffer>  writer(buffer);
                    doc.Accept(writer);
                    std::cout << "stream_info : " << buffer.GetString() << "\n";
                }

                {
                    hl::json::document doc;
                    rs_buffer::get_force_info(doc);
                    rapidjson::StringBuffer  buffer;
                    rapidjson::Writer<rapidjson::StringBuffer>  writer(buffer);
                    doc.Accept(writer);
                    std::cout << "force_info :  " << buffer.GetString() << "\n";
                }
            }
        }

        chacker()
        {
            chack_service::get_io_service().post(&chack);
        }

        static chacker& instance()
		{
			return hl::singleton<chacker>::instance();
		}
    };
}
