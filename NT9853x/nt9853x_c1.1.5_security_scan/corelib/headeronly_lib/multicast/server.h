#pragma once

#include <sl/std/functional>
#include <string>

namespace multicast_server
{
        typedef std::function<void(std::string&, unsigned int delay)> reply_handle;
        typedef std::function<void(const std::string&, const reply_handle&, const std::string& net_card)>
            register_multi_handle;

        void register_service(const unsigned short& tag,
            const register_multi_handle& cb);

        bool server_status();

}  // namespace multicast_server
