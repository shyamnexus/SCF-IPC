#include "mcuprotocol.h"

namespace mcuprotocol
{
    namespace viscapack
    {
        const vector<char> &ViscaCmd::getcode() const
        {
            return ctrlCode;
        }

        const bool& ViscaCmd::islegalcode() const
        {
            return islegal;
        }

        void ViscaCmd::serialize(DOME_OPERA_CTRL_CMD_E ControlType, int arg1)
        {
            if(cmdtype != viscacmd_p)
            {
                DOMEDEBUG(DBG_LEVE_WRN, "serialize code unformat");
                return;
            }

            if(ControlType == DOME_OPERA_PTZCTR_IRLEDTYPE || ControlType == DOME_OPERA_PTZCTR_LENS_TYPE)
            {
                DOMEDEBUG(DBG_LEVE_ALWAYS, "serialize ControlType:%d, arg:%d", ControlType, arg1);
            }

            if(ctrlCode.size() == 7)
            {
                ctrlCode[2] = (arg1 >> 12) & 0x0f;
                ctrlCode[3] = (arg1 >> 8) & 0x0f;
                ctrlCode[4] = (arg1 >> 4) & 0x0f;
                ctrlCode[5] = (arg1 >> 0) & 0x0f;
            }
            else if(ctrlCode.size() == 4)
            {
                DOMEDEBUG(DBG_LEVE_WRN, "serialize code len 4 !!");
            }
        }

        void ViscaCmd::deserialization(cmdarg& parseContent)
        {
            if(cmdtype != viscacmd_d)
            {
                DOMEDEBUG(DBG_LEVE_WRN, "deserialization code unformat");
                return;
            }
            parseContent.tag = DOME_OPERA_PTZCTR_MAX;
            if(islegal)
            {
                parseContent.cmdtype = ctrlCode[1];
                if (parseContent.cmdtype == mcuup_inquiry_no_9)
                {
                    switch (ctrlCode[3])
                    {
                    case MCUREP_ZOOM_DIR_CMD: 
                    {
                        parseContent.tag = DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ;
                    }
                    break;
                    case MCUREP_FOCUS_DIR_CMD: 
                    {
                        parseContent.tag = DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ;
                    }
                    break;
                    case MCUREP_AUTO_FOCUS_CMD: 
                    {
                        parseContent.tag = DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_MODE_INQ;
                    }
                    break;
                    case MCUREP_TYPE_LENS_DOME:
                    {
                        DOMEDEBUG(DBG_LEVE_ALWAYS, "mcu need <lens> type !!");
                        parseContent.tag = DOME_OPERA_PTZCTR_LENS_TYPE;
                    }
                    break;
                    case MCUREP_TYPE_LED_DOME:
                    {
                        DOMEDEBUG(DBG_LEVE_ALWAYS, "mcu need <led> type !!");
                        parseContent.tag = DOME_OPERA_PTZCTR_IRLEDTYPE;
                    }
                    break;
                    case 0x28: 
                    {
                        parseContent.tag = DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_NEAR_LIMIT_INQ;
                    }
                    break;
                    default:
                        DOMEDEBUG(DBG_LEVE_WRN, "data error, cmd=0x%x", ctrlCode[3]);
                        break;
                    }
                }
                else if(parseContent.cmdtype == mcuup_command_no_1)
                {
                    switch (ctrlCode[3])
                    {
                    case MCUREP_ZOOM_CMD:
                    {
                        if (ctrlCode[4] >= 0x20 && ctrlCode[4] < 0x28) // zoom in
                        {
                            // RS_S32 speed = ctrlCode[4] - 0x20 + 1;	// speed=[1,8]
                            parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMIN;
                        }
                        else if (ctrlCode[4] >= 0x30 && ctrlCode[4] < 0x38) // zoom out
                        {
                            // RS_S32 speed = ctrlCode[4] - 0x30 + 1;	// speed=[1,8]
                            parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT;
                        }
                        else if (ctrlCode[4] == 0x00) // stop
                        {
                            parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP;
                        }
                    }
                    break;
                    case MCUREP_ZOOM_DIR_CMD:
                    {
                        parseContent.zoomPos = (ctrlCode[4] & 0x0f) << 12;
                        parseContent.zoomPos |= (ctrlCode[5] & 0x0f) << 8;
                        parseContent.zoomPos |= (ctrlCode[6] & 0x0f) << 4;
                        parseContent.zoomPos |= (ctrlCode[7] & 0x0f) << 0;

						parseContent.focusPos = (ctrlCode[8] & 0x0f) << 12;
                        parseContent.focusPos |= (ctrlCode[9] & 0x0f) << 8;
                        parseContent.focusPos |= (ctrlCode[10] & 0x0f) << 4;
                        parseContent.focusPos |= (ctrlCode[11] & 0x0f) << 0;
                        parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION;
                        parseContent.mucSetOpera = 1;
                    }
                    break;
                    case MCUREP_FOCUS_CMD:
                    {
                        if (ctrlCode[4] >= 0x20 && ctrlCode[4] < 0x28) // focus far
                        {
                            // RS_S32 speed = ctrlCode[4] - 0x20 + 1;	// speed=[1,8]
                            parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_FAR;
                        }
                        else if (ctrlCode[4] >= 0x30 && ctrlCode[4] < 0x38) // focus near
                        {
                            // RS_S32 speed = ctrlCode[4] - 0x30 + 1;	// speed=[1,8]
                            parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_NEAR;
                        }
                        else if (ctrlCode[4] == 0x00) // stop
                        {
                            parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP;
                        }
                    }
                    break;
                    case MCUREP_FOCUS_DIR_CMD:
                    {
                        parseContent.focusPos = (ctrlCode[4] & 0x0f) << 12;
                        parseContent.focusPos |= (ctrlCode[5] & 0x0f) << 8;
                        parseContent.focusPos |= (ctrlCode[6] & 0x0f) << 4;
                        parseContent.focusPos |= (ctrlCode[7] & 0x0f) << 0;
                        parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION;
                    }
                    break;
                    case MCUREP_ONE_PUSH_FOCUS:
                    {
                        parseContent.tag = DOME_OPERA_CTRLENS_FOCUS_ONEPUSH;
                    }
                    break;
                    case MCUREP_ICR_CMD: 
                    {
                        if (ctrlCode[5] == 0x00)
                        {
                            parseContent.photValue = 1;
                        }
                        else if (ctrlCode[5] == 0x01)
                        {
                            parseContent.photValue = 0;
                        }
                        parseContent.tag = DOME_OPERA_CTRDOME_UP_ICR;
                    }
                    break;
                    case MCUREP_FIRMWARE_VERSION:
                    {
                        char mcuVersion[16] = {0};
                        char mcuDateTime[64] = {0};
                        rs_sprintf_s(mcuVersion, sizeof(mcuVersion), "%d.%d.%d", ctrlCode[4], ctrlCode[5], ctrlCode[6]);
                        if (mcuVersion[0] == '1')
                        {
                            parseContent.mcuType = DOME_MCY_TYPE_E::DOME_MCU_TYPE_STM32;
                        }
                        else if (mcuVersion[0] == '6')
                        {
                            parseContent.mcuType = DOME_MCY_TYPE_E::DOME_MCU_TYPE_N32;
                        }
                        rs_memcpy_s(parseContent.mcuVersion, sizeof(parseContent.mcuVersion), mcuVersion, sizeof(parseContent.mcuVersion));
                        if(ctrlCode.size() >= 12)
                        {
                            rs_sprintf_s(mcuDateTime, sizeof(mcuDateTime), "20%d-%02d-%02d %02d:%02d", ctrlCode[7], ctrlCode[8], ctrlCode[9], ctrlCode[10], ctrlCode[11]);
                        }
                        rs_memcpy_s(parseContent.mcuDateTime, sizeof(parseContent.mcuDateTime), mcuDateTime, sizeof(parseContent.mcuDateTime));
                        parseContent.addrDialing = ctrlCode[12]; 
						parseContent.tag = DOME_OPERA_CTRDOME_UP_FIRMWARE_VERSION;
                    }
                    break;
                    case MCUREP_POS_RAD:
                    {
                        parseContent.posRadh = (double)(ctrlCode[4] * 100 + ctrlCode[5] + (double)((double)ctrlCode[6] / 100)) * PI / 180;
                        if (ctrlCode[7] == 128)
                        {
                            parseContent.posRadv = -(double)(ctrlCode[8] + (double)((double)ctrlCode[9] / 100)) * PI / 180;
                        }
                        else
                        {
                            parseContent.posRadv = (double)(ctrlCode[7] * 100 + ctrlCode[8] + (double)((double)ctrlCode[9] / 100)) * PI / 180;
                        }
                        parseContent.tag = DOME_OPERA_CTRDOME_UP_POS_RAD;
                    }
                    break;
                    case MCUREP_UPGRADE_STATE: 
                    {
                        parseContent.upgradeFg = ctrlCode[4];
                        parseContent.tag = DOME_OPERA_CTRDOME_UP_UPGRADE_STATE;
                    }
                    break;
                    case MCUREP_REPORT_CRUISE_TIME: 
                    {
                        parseContent.panBeltTimesIncrement = (ctrlCode[7] & 0x0f) << 12;
                        parseContent.panBeltTimesIncrement |= (ctrlCode[6] & 0x0f) << 8;
                        parseContent.panBeltTimesIncrement |= (ctrlCode[5] & 0x0f) << 4;
                        parseContent.panBeltTimesIncrement |= (ctrlCode[4] & 0x0f) << 0;
                        parseContent.tiltBeltTimesIncrement = (ctrlCode[11] & 0x0f) << 12;
                        parseContent.tiltBeltTimesIncrement |= (ctrlCode[10] & 0x0f) << 8;
                        parseContent.tiltBeltTimesIncrement |= (ctrlCode[9] & 0x0f) << 4;
                        parseContent.tiltBeltTimesIncrement |= (ctrlCode[8] & 0x0f) << 0;
                        parseContent.tag = DOME_OPERA_CTRDOME_UP_REPORT_CRUISE_TIME;
                    }
                    break;
					case MCUREP_PRESET_STATUS_DOME:
                    {
                        parseContent.presetPos = (ctrlCode[4] & 0x0f);
						parseContent.presetPos |= (ctrlCode[5] & 0x0f) << 4;
                        parseContent.tag = DOME_OPERA_CTRDOME_UP_PRESET_STATUS_DOME;
                    }
                    break;
                    case 0x38: 
                    case 0x28: 
                    case 0x3D: 
                    default:
                        DOMEDEBUG(DBG_LEVE_WRN, "nouse data error, cmd=0x%x", ctrlCode[3]);
                        break;
                    }
                }
                else if(parseContent.cmdtype == mcuup_export_no_5)
                {
                    rs_memcpy_s(parseContent.mcuDateParameter, sizeof(parseContent.mcuDateParameter), ctrlCode.data(), sizeof(parseContent.mcuDateParameter));
                    parseContent.tag = DOME_OPERA_CTRDOME_UP_MCU_EXPORT_DATA;
                }
            }
            return ;
        }
    };


    namespace detail
    {
        std::shared_ptr<viscapack::ViscaCmd> viscaProtocol::packMgs(const vector<int>& cmdwitharg)
        {
            if(0 != cmdwitharg.size())
            {
                int potocollen = 0;
                switch(cmdwitharg[0])
                {
                    case DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ:
                    case DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_POS_INQ:
                    case DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ:
                    case DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_NEAR_LIMIT_INQ:
                    case DOME_OPERA_PTZCTR_LENS_TYPE:
                    case DOME_OPERA_PTZCTR_IRLEDTYPE:
                        potocollen = domerpotocollen7;
                        break;
                    case DOME_OPERA_PTZCTR_SONYRESPOND_POWER_INQ:
                    case DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_MODE_INQ:
                    case DOME_OPERA_PTZCTR_SONYRESPOND_D_ZOOM_CSMODE_INQ:
                    case DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_MODE_INQ:
                        potocollen = domerpotocollen4;
                        break;
                    default:
                        DOMEDEBUG(DBG_LEVE_WRN, "cmdwitharg:%d", cmdwitharg[0]);
                        break;
                }
                if(0 != potocollen)
                {
                    std::shared_ptr<viscapack::ViscaCmd> ptrviscaCmd = std::make_shared<viscapack::ViscaCmd>(m_id, potocollen);
                    ptrviscaCmd->serialize(static_cast<DOME_OPERA_CTRL_CMD_E>(cmdwitharg[0]), cmdwitharg[1]);
                    return ptrviscaCmd;
                }
            }
            DOMEDEBUG(DBG_LEVE_ERR, "cmdcode is empty visca packMgs fail !!!");
            return std::shared_ptr<viscapack::ViscaCmd>();
        }

        void viscaProtocol::sendeMgs(const vector<int>& cmdwitharg)
        {
            auto ptrMsg = packMgs(cmdwitharg);
            if(ptrMsg)
            {
                const vector<char>& Msgcode = ptrMsg->getcode();
                if(Msgcode.size() != 0)
                {
                    m_sender->send(Msgcode.data(), Msgcode.size());
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_ERR, "visca mgs empty !!!");
                }
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "visca packMgs fail !!!");
            }
        }

        void viscaProtocol::startRecv()
        {
            if (!m_Thread)
            {
                m_brun = true;
                m_Thread = std::make_shared<std::thread>(protocolProcess, this);
            }

        }

        void viscaProtocol::stopRecv()
        {
            if(m_Thread)
            {
                m_brun = false;
                m_Thread->join();
                m_Thread.reset();
            }
            return;
        }

        void viscaProtocol::printfcode(const vector<char>& pcode)
        {
            if(g_s32debugLeve == DBG_LEVE_MSG)
            {
                DOMEDEBUG(DBG_LEVE_MSG, "szptzrecvbuf_ttyAMA2=");
                for (size_t i = 0; i < pcode.size(); i++)
                {
                    if(0xff == pcode[i] && pcode[1] != Viscapack::mcuup_export_no_5)
                    {
                        printf(" [0x%x]\n", pcode[i]);
                        break;
                    }
                    else if(0xff == pcode[i] && pcode[1] == Viscapack::mcuup_export_no_5  && i==31)
                    {
                        printf(" [0x%x]\n", pcode[i]);
                        break;
                    }
                    else
                    {
                        printf(" [0x%x]", pcode[i]);
                    }
                }
            }
        }


        void viscaProtocol::parseMsg(const vector<char>& code)
        {
            printfcode(code);
            viscapack::ViscaCmd viscaCmd(code);
            viscapack::cmdarg arg = {};
            viscaCmd.deserialization(arg);
            if(DOME_OPERA_PTZCTR_MAX != arg.tag)
            {
                m_updatafunc(&arg, sizeof(viscapack::cmdarg));
            }
        }


        void viscaProtocol::protocolProcess(void *param)
        {
            prctl(PR_SET_NAME, "dome_visca_protocolProcess");
            viscaProtocol *viscaprotocolThread = static_cast<viscaProtocol *>(param);
            viscaprotocolThread->viscaRecvCmdFromMcuTask();
        }

        void viscaProtocol::viscaRecvCmdFromMcuTask()
        {
            ::fd_set fs;
            if(!m_reader)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "visca reader no init !!!");
                return;
            }
            int viscaReadFd = m_reader->getfd();
            if(0 == viscaReadFd)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "visca reader fd is empty !!!");
                return;
            }
            vector<char> szptzrecvbuf_ttyAMA2(domemaxrecvlen64, 0);
            while (m_brun)
            {
                FD_ZERO(&fs);
                FD_SET(viscaReadFd, &fs);
                int s32SelectRet = ::select(viscaReadFd + 1, &fs, 0, 0, NULL);
                if (s32SelectRet > 0)
                {
                    if (FD_ISSET(viscaReadFd, &fs))
                    {
                        if (serialtocol::READ_OK == m_reader->receive(szptzrecvbuf_ttyAMA2.data(), domemaxrecvlen64))
                        {
                            parseMsg(szptzrecvbuf_ttyAMA2);
                            rs_memset_s(szptzrecvbuf_ttyAMA2.data(), domemaxrecvlen64, 0, domemaxrecvlen64);
                        }
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_ERR, "Select Error:%s!", strerror(errno));
                    }
                }
            }
        }
    }
}