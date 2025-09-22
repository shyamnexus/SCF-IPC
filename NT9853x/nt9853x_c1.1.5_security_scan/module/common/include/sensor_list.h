#pragma once
#include <vector>
#include <string>
#include <hl/singleton.h>

namespace ipccommon
{
    namespace sensor
    {
        class filelist
        {
            std::vector<std::string> getFileList(const std::string& path);
            void dealWithCheck(const std::string filename, unsigned int u32SensorList[4]);
        public:
            filelist()	{}

        	static filelist& instance() { return hl::singleton<filelist>::instance(); }
            void checkSensorSupport(const std::string path, unsigned int u32SensorList[4]);
        };
    }
}
