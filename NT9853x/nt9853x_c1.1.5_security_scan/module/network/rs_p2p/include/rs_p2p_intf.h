#include <string>
#include <vector>

namespace app_interface
{
    namespace rs_p2p_intf
    {
        std::vector<std::string> get_device_ip_address();
    }
}

namespace app_agent
{
    void dev_status_change();

    void app_agent_server_start();
}
