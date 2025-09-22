#include <sys/types.h>
#include <dirent.h>
#include <string.h>
#include "./include/sensor_list.h"
#include "./include/chip_sensor_define.h"
#include "./include/bitoperation.h"
#include "./include/rs_securec.h"
#include "pub_device.h"

namespace ipccommon
{
    namespace sensor
    {
        std::vector<std::string> filelist::getFileList(const std::string &path)
        {
            std::vector<std::string> list;
            list.clear();

            DIR *dp = NULL;
            struct dirent *dirp = NULL;
            if ((dp = opendir(path.c_str())) == NULL)
            {
                return list;
            }

            while ((dirp = readdir(dp)) != NULL)
            {
                if (dirp->d_type == DT_DIR)
                {
                    list.push_back(static_cast<std::string>(dirp->d_name));
                }
            }

            closedir(dp);
            return list;
        }

        void filelist::dealWithCheck(const std::string filename, unsigned int u32SensorList[4])
        {
            if (filename == "IMX307" || filename == "imx307")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX307_2M);
            }
            else if (filename == "IMX335")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX335);
            }
            else if (filename == "IMX415" || filename == "imx415")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX415);
            }
            else if (filename == "OS05A20" || filename == "os05a20")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OS05A20);
            }
            else if (filename == "OV12895") // 33X
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OV12895_9M);
            }
            else if (filename == "ov12895") // NT
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OV12895_12M);
            }
            else if (filename == "SC200AI" || filename == "sc200ai")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC2330);
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC200AI);
            }
            else if (filename == "SC500AI" || filename == "sc500ai")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC500AI);
            }
            else if (filename == "SC2315")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC2315_2M);
            }
            else if (filename == "SC8238" || filename == "sc8238")
            {
              SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC8238_4K);
            }
			else if(filename == "OS08C10" || filename == "os08c10")
            {
			  SET_BIT_UNINT(&u32SensorList[0],  SENSOR_OS08C10); 
            }
            else if (filename == "SC5238")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC5235);
            }
            else if (filename == "SC2336")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC2336);
            }
            else if (filename == "SP2305")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SP2305_2M);
            }
            else if (filename == "sc4210")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC4210);
            }
            else if (filename == "libsns_imx178_5m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX178_5M);
            }
            else if (filename == "libsns_imx178_3m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX178_3M);
            }
            else if (filename == "libsns_imx178_2m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX178_2M);
            }
            else if (filename == "libsns_ar0330_3M.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_AR0330_3M);
            }
            else if (filename == "libsns_ar0330_2M.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_AR0330_DC_2M);
            }
            else if (filename == "libsns_imx185.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX185);
            }
            else if (filename == "libsns_ov4689_4M.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OV4689_4M);
            }
            else if (filename == "libsns_ar0130_3M.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_AR0130);
            }
            else if (filename == "libsns_imx136.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX136);
            }
            else if (filename == "libsns_imx123.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX123);
            }
            else if (filename == "libsns_imx117.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX117);
            }
            else if (filename == "libsns_ar0230.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_AR0230);
            }
            else if (filename == "libsns_ov5658_5m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OV5658_5M);
            }
            else if (filename == "libsns_imx274.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX274);
            }
            else if (filename == "libsns_imx226.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX226_9M); /* 3000 x 3000 */
            }
            else if (filename == "libsns_imx290.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX290);
            }
            else if (filename == "libsns_imx323.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX323);
            }
            else if (filename == "libsns_imx326_5m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX326_5M);
            }
            else if ((filename == "libsns_sc5035.so") || (filename == "libsns_sc5035_5M.so"))
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC5035_5M);
            }
            else if (filename == "libsns_sc2135.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC2135_2M);
            }
            else if (filename == "libsns_ov12895_8m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OV12895_8M);
            }
            else if (filename == "libsns_sc2235.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC2235_2M);
            }
            else if (filename == "libsns_imx385.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX385);
            }
            else if (filename == "libsns_scmars_4m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SCMARS_4M);
            }
            else if (filename == "libsns_sc3235.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC3235);
            }
            else if (filename == "libsns_sc5335.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC5335);
            }
            else if (filename == "libsns_sc2238h.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC2238H_2M);
            }
            else if (filename == "libsns_gc2033.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_GC2033);
            }
            else if (filename == "libsns_os02k10.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OS02K10);
            }
            else if (filename == "libsns_sc2239.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC2239);
            }
            else if (filename == "libsns_os12d40_12m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OS12D40_12M);
            }
            else if(filename == "sc850sl" || filename == "SC850SL")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC850SL);
            }
            else if (filename == "libsns_ov12895_9m.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OV12895_9M);
            }
            else if (filename == "libsns_os04a10.so")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_OS04A10);
            }
			else if(filename == "libsns_sc500ai_slave.so")
			{
				SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC500AI_SLAVE);
			}
            else if(filename == "SP8235" || filename == "sp8235")
			{
				SET_BIT_UNINT(&u32SensorList[0], SENSOR_SP8235);
			}
            else if(filename == "SC401AI" || filename == "sc401ai")
			{
				SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC401AI);
			}
            else if (filename == "SC4336P" || filename == "sc4336p")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC4336P);
            }
            else if(filename == "SC5338" || filename == "sc5338")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC5338);
            }
            else if(filename == "imx676")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_IMX676);
            }
            else if(filename == "sc835hai")
            {
                SET_BIT_UNINT(&u32SensorList[0], SENSOR_SC835HAI);
            }
		}
		
        void filelist::checkSensorSupport(const std::string path, unsigned int u32SensorList[4])
        {
            rs_memset_s(u32SensorList, sizeof(unsigned int) * 4, 0, sizeof(unsigned int) * 4);
            do
            {
                if (path.empty())
                {
                    break;
                }

                std::vector<std::string> file_list = getFileList(path);
                if (!file_list.size())
                {
                    break;
                }

                std::vector<std::string>::iterator iter = file_list.begin();
                do
                {
                    if (!iter->empty())
                    {
                        dealWithCheck(*iter, u32SensorList);
                    }
                } while (++iter != file_list.end());

                return;
            } while (0);
            return;
        }
    }
}
