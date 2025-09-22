#include "mcuprotocol.h"

namespace mcuprotocol
{
    namespace importpack
    {

        const vector<unsigned char> &imGradepack::getpack()
        {
            return importMainMsgToStm;
        }

        unsigned short imGradepack::CheckSumHighOrder(const unsigned char *buff, int size, bool InStartFlag)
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

        int imGradepack::GetLowByte(int len)
        {
            int rlen = len & 0xff;
            return rlen;
        }

        int imGradepack::GetHighByte(int len)
        {
            int rlen = (len >> 8) & 0xff;
            return rlen;
        }

        int imGradepack::crc_ccitt(const unsigned char *pu8buf,int uLen)
        {
            unsigned short crc = 0;
            while (uLen-- > 0)
            {
                crc = upgradepack::stm_crc_table[(crc >> 8 ^ *pu8buf++) & 0xff] ^ (crc << 8); 
            }
            return crc;
        }

        void imGradepack::pack(const unsigned char* data, const unsigned int datalen, int curPacket)
        {
            sum_ret += CheckSumHighOrder(data, datalen, false);
            importMainMsgToStm[6] = GetLowByte(sum_ret);
            importMainMsgToStm[7] = GetHighByte(sum_ret);  	                       
            importMainMsgToStm[8] = GetLowByte(curPacket);
            importMainMsgToStm[9] = GetHighByte(curPacket);	 		               

            //DOMEDEBUG("OK-datalen%d-[0x%x]-[0x%x]-[0x%x]-[0x%x]",datalen,data[0],data[1],data[2],data[3]);
            rs_memcpy_s(&importMainMsgToStm[10], datalen, data, datalen);
            crc_ret = crc_ccitt(data, datalen);       
            importMainMsgToStm[522] = GetLowByte(crc_ret);
            importMainMsgToStm[523] = GetHighByte(crc_ret);
            che_ret = CheckSumHighOrder(importMainMsgToStm.data() ,524 , true);
            importMainMsgToStm[524] = GetLowByte(che_ret);

            if(1 == curPacket)
            {
                
                sum_ret = 0;
            }
        }
    }


    namespace detail
    {
        int importProtocol::importStmImpl(const char *pImportPackdata, int s32ImportPackdataLen)
        {
            if(nullptr == pImportPackdata || 0 >= s32ImportPackdataLen)
            {
                DEBUG("data is invalid");
                return -1;
            }
            bool importfg = true;
            int totalImportSize = 0, packets = 0, curPacket = 0;
            unsigned char subMsgToStm[UPGRADE_STM_SUBMSG_LEN] = {0};
            totalImportSize = s32ImportPackdataLen;
            packets = totalImportSize / UPGRADE_STM_SUBMSG_LEN  + ((totalImportSize%UPGRADE_STM_SUBMSG_LEN)? 1:0);
            //Add Import STM Head Msg to BUFFER 0-5
            importpack::imGradepack stImGradepack(packets);
            while(totalImportSize > 0)
            {
                ++curPacket;
                rs_memset_s(subMsgToStm, sizeof(subMsgToStm), 0xff, sizeof(subMsgToStm));
                if(totalImportSize > UPGRADE_STM_SUBMSG_LEN)
                {
                    rs_memcpy_s(&subMsgToStm, UPGRADE_STM_SUBMSG_LEN, pImportPackdata, UPGRADE_STM_SUBMSG_LEN);
                    pImportPackdata += UPGRADE_STM_SUBMSG_LEN;
                }
                else
                {
                    rs_memcpy_s(&subMsgToStm, UPGRADE_STM_SUBMSG_LEN, pImportPackdata, totalImportSize);
                }
                totalImportSize -= UPGRADE_STM_SUBMSG_LEN;
                stImGradepack.pack(subMsgToStm, UPGRADE_STM_SUBMSG_LEN, curPacket);
                if(0 != m_sender->send(stImGradepack.getpack().data(), UPGRADE_STM_MAINMSG_LEN))
                {
                    importfg = false;
                    break;
                }
            }

            return importfg ? 0 : -1;
        }
    }
}