#include "mcuprotocol.h"

namespace mcuprotocol
{
    namespace pelcopack
    {
        const vector<char> &PelcoCmd::getcode() const
        {
            return ctrlCode;
        }

        const bool& PelcoCmd::islegalcode() const
        {
            return islegal;
        }

        void PelcoCmd::serialize(DOME_OPERA_CTRL_CMD_E ControlType, int arg1, int arg2)
        {
            if(ctrlCode.size() == domerpotocollen7)
            {
                if (ControlType == DOME_OPERA_PTZCTR_COMPOSE)
                {
                    char ptz_compose = (arg1 & 0x0000003f);
                    ctrlCode[2] = 0;
                    ctrlCode[3] = 0;
                    if (ptz_compose & 0x10)
                    {
                        ctrlCode[3] = 0x40; // zoom out
                    }
                    else if (ptz_compose & 0x20)
                    {
                        ctrlCode[3] = 0x20; // zoom in
                    }
                    ptz_compose &= 0x0f;
                    ptz_compose <<= 1;
                    ctrlCode[3] += ptz_compose;
                    ctrlCode[4] = (arg1 & 0x0000ff00) >> 8;
                    ctrlCode[5] = (arg1 & 0x00ff0000) >> 16;

                    ctrlCode[4] = ctrlCode[4] * 63 / 255;
                    ctrlCode[5] = ctrlCode[5] * 63 / 255;
                }
                else
                {
                    auto cmdInfo = datactrl::Instance()->GetPelcoArgMap().find(ControlType);
                    if(cmdInfo == datactrl::Instance()->GetPelcoArgMap().end())
                    {
                        islegal = false;
//                        DOMECDEBUG(DBG_COLOR_PURPLE, "ControlType: %d, nofind cmdinfo!!!");
                        return ;
                    }
                    //PelcoCmdParm_T cmdInfo = argmap[ControlType];
                    if(ControlType == DOME_OPERA_PTZCTR_IRIS_OPEN || ControlType == DOME_OPERA_PTZCTR_IRIS_CLOSE || ControlType == DOME_OPERA_PTZCTR_FOCUS_NEAR)
                    {
                        ctrlCode[2] = cmdInfo->second.maincode;
                    }
                    else
                    {
                        if(ControlType == DOME_OPERA_PTZCTR_RECALL)
                        {
                            ctrlCode[3] = arg2;
                        }
                        else
                        {
                            ctrlCode[3] = cmdInfo->second.maincode;
                        }
                    }

                    if (0 != std::get<0>(cmdInfo->second.argpos))
                    {
                        ctrlCode[std::get<0>(cmdInfo->second.argpos)] = arg1;
                    }

                    if (0 != std::get<1>(cmdInfo->second.argpos))
                    {
                        ctrlCode[std::get<1>(cmdInfo->second.argpos)] = arg2;
                    }
                }

                checksum();

                DOMEDEBUG(DBG_LEVE_INFO, "ControlType: %d, CtrlCode:%02x %02x %02x %02x %02x %02x %02x", ControlType,
                    ctrlCode[0], ctrlCode[1], ctrlCode[2], ctrlCode[3], ctrlCode[4], ctrlCode[5], ctrlCode[6]);
            }
        }

        void PelcoCmd::serialize(DOME_OPERA_CTRL_CMD_E ControlType, int argX1, int argY1, int argX2, int argY2)
        {
            if(ctrlCode.size() == domerpotocollen13)
            {
                ctrlCode[0] = 0xFF;
                ctrlCode[1] = 0xFE;
                ctrlCode[2] = 0;
                ctrlCode[3] = 0xea;

                ctrlCode[4] = argX1 & 0xff;
                ctrlCode[5] = (argX1 >> 8) & 0xff;
                ctrlCode[6] = argY1 & 0xff;
                ctrlCode[7] = (argY1 >> 8) & 0xff;

                ctrlCode[8] = argX2 & 0xff;
                ctrlCode[9] = (argX2 >> 8) & 0xff;
                ctrlCode[10] = argY2 & 0xff;
                ctrlCode[11] = (argY2 >> 8) & 0xff;

                checksum();
                DOMEDEBUG(DBG_LEVE_INFO, "ControlType:3DPTZ , CtrlCode:%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x",
                                (ctrlCode[0] & 0xFF), (ctrlCode[1] & 0xFF), (ctrlCode[2] & 0xFF), (ctrlCode[3] & 0xFF), \
                                (ctrlCode[4] & 0xFF), (ctrlCode[5] & 0xFF), (ctrlCode[6] & 0xFF), (ctrlCode[7] & 0xFF), \
                                (ctrlCode[8] & 0xFF), (ctrlCode[9] & 0xFF), (ctrlCode[10] & 0xFF), (ctrlCode[11] & 0xFF), (ctrlCode[12] & 0xFF));
            }
        }

        void PelcoCmd::checksum()
        {
            for (unsigned int i = 1; i < ctrlCode.size() - static_cast<unsigned int>(1); i++)
            {
                ctrlCode[ctrlCode.size() - 1] += ctrlCode[i];
            }
        }

    };


    namespace detail
    {
        void pelcoProtocol::sendeMgs(const vector<int>& cmdwitharg)
        {
            if(!cmdwitharg.empty())
            {
                auto ptrMsg = packMgs(cmdwitharg);
                if(ptrMsg && ptrMsg->islegalcode())
                {
                    const vector<char>& Msgcode = ptrMsg->getcode();
                    if(!Msgcode.empty())
                    {
                        if(0 != m_sender->send(Msgcode.data(), Msgcode.size()))
                        {
                            DOMEDEBUG(DBG_LEVE_ERR, "pelco send mgs fail !!!");
                            return;
                        }
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_ERR, "pelco mgs empty !!!");
                        return;
                    }
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_ERR, "pelco packMgs fail !!!");
                    return;
                }
            }
        }

        void pelcoProtocol::parseMsg()
        {
            return;
        }

        std::shared_ptr<pelcopack::PelcoCmd> pelcoProtocol::packMgs(const vector<int>& cmdwitharg)
        {
            if(0 == cmdwitharg.size())
            {
                DOMEDEBUG(DBG_LEVE_ERR, "cmdcode is empty pelco packMgs fail !!!");
                return std::shared_ptr<pelcopack::PelcoCmd>();
            }

            int potocollen = 0;
            if(cmdwitharg.size() == 3)
            {
                potocollen = domerpotocollen7;
            }
            else if(cmdwitharg.size() == 5)
            {
                potocollen = domerpotocollen13;
            }
            std::shared_ptr<pelcopack::PelcoCmd> ptrpelcoCmd = std::make_shared<pelcopack::PelcoCmd>(m_id, potocollen);

            if(cmdwitharg.size() == 3)
            {
                ptrpelcoCmd->serialize(static_cast<DOME_OPERA_CTRL_CMD_E>(cmdwitharg[0]), cmdwitharg[1], cmdwitharg[2]);
            }
            else if(cmdwitharg.size() == 5)
            {
                ptrpelcoCmd->serialize(static_cast<DOME_OPERA_CTRL_CMD_E>(cmdwitharg[0]), cmdwitharg[1], cmdwitharg[2], cmdwitharg[3], cmdwitharg[4]);
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "packMgs lens err !!!");
            }

            return ptrpelcoCmd;
        }
    }
}