#include "mcuprotocol.h"

namespace mcuprotocol
{
    namespace upgradepack
    {

        const vector<unsigned char> &upGradepack::getpack()
        {
            return mainMsgToStm;
        }

        unsigned short upGradepack::CheckSumHighOrder(const unsigned char *buff, int size, bool InStartFlag)
        {
            unsigned short cs = 0;
            while (size--)
            {
                cs += buff[size];
                if((size == 1) && InStartFlag)       
                {
                    break;
                }
            }
            return cs;
        }

        int upGradepack::GetLowByte(int len)
        {
            int rlen = len & 0xff;
            return rlen;
        }

        int upGradepack::GetHighByte(int len)
        {
            int rlen = (len >> 8) & 0xff;
            return rlen;
        }

        int upGradepack::crc_ccitt(const unsigned char *pu8buf,int uLen)
        {
            unsigned short crc = 0;
            while (uLen-- > 0)
            {
                crc = stm_crc_table[(crc >> 8 ^ *pu8buf++) & 0xff] ^ (crc << 8);
            }
            return crc;
        }

        void upGradepack::pack(const unsigned char* data, const unsigned int datalen, int curPacket)
        {
            sum_ret += CheckSumHighOrder(data, datalen, false);
            mainMsgToStm[6] = GetLowByte(sum_ret);
            mainMsgToStm[7] = GetHighByte(sum_ret);  	                       
            mainMsgToStm[8] = GetLowByte(curPacket);
            mainMsgToStm[9] = GetHighByte(curPacket);	 		               

            //DOMEDEBUG("OK-datalen%d-[0x%x]-[0x%x]-[0x%x]-[0x%x]",datalen,data[0],data[1],data[2],data[3]);
            rs_memcpy_s(&mainMsgToStm[10], datalen, data, datalen);
            crc_ret = crc_ccitt(data, datalen);       
            mainMsgToStm[522] = GetLowByte(crc_ret);
            mainMsgToStm[523] = GetHighByte(crc_ret);
            che_ret = CheckSumHighOrder(mainMsgToStm.data() ,524 , true);
            mainMsgToStm[524] = GetLowByte(che_ret);

            if(1 == curPacket)
            {
                
                sum_ret = 0;
            }
        }
    }


    namespace detail
    {
        int upgradeProtocol::upgradeStmImpl(const char *pUpgradePackdata, int s32UpgradePackdataLen)
        {
            if(nullptr == pUpgradePackdata || 0 >= s32UpgradePackdataLen)
            {
                DEBUG("data is invalid");
                return -1;
            }
            bool upgradefg = true;
            int totalUpgradeSize = 0, packets = 0, curPacket = 0;
            unsigned char subMsgToStm[UPGRADE_STM_SUBMSG_LEN] = {0};
            totalUpgradeSize = s32UpgradePackdataLen;
            packets = totalUpgradeSize / UPGRADE_STM_SUBMSG_LEN  + ((totalUpgradeSize%UPGRADE_STM_SUBMSG_LEN)? 1:0);
            //Add Upgrade STM Head Msg to BUFFER 0-5
            upgradepack::upGradepack stupGradepack(packets);
            while(totalUpgradeSize > 0)
            {
                ++curPacket;
                rs_memset_s(subMsgToStm, sizeof(subMsgToStm), 0xff, sizeof(subMsgToStm));
                if(totalUpgradeSize > UPGRADE_STM_SUBMSG_LEN)
                {
                    rs_memcpy_s(&subMsgToStm, UPGRADE_STM_SUBMSG_LEN, pUpgradePackdata, UPGRADE_STM_SUBMSG_LEN);
                    pUpgradePackdata += UPGRADE_STM_SUBMSG_LEN;
                }
                else
                {
                    rs_memcpy_s(&subMsgToStm, UPGRADE_STM_SUBMSG_LEN, pUpgradePackdata, totalUpgradeSize);
                }
                totalUpgradeSize -= UPGRADE_STM_SUBMSG_LEN;
                stupGradepack.pack(subMsgToStm, UPGRADE_STM_SUBMSG_LEN, curPacket);
                if(0 != m_sender->send(stupGradepack.getpack().data(), UPGRADE_STM_MAINMSG_LEN))
                {
                    upgradefg = false;
                    break;
                }
            }

            return upgradefg ? 0 : -1;
        }
    }
}