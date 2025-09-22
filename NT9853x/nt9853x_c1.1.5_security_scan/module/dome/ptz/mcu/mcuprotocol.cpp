#include "mcuprotocol.h"
#include "dome_ptzctrl.h"


namespace mcuprotocol
{
    namespace serialtocol
    {
        void serial::setBaudRate(int fd, int speed)
        {
            int   i;
            int   status;
            int speed_arr[] = { B38400, B19200, B9600, B4800, B2400, B1200, B300,
                B38400, B19200, B9600, B4800, B2400, B1200, B300, };
            int name_arr[] = {38400,  19200,  9600,  4800,  2400,  1200,  300,
                38400,  19200,  9600, 4800, 2400, 1200,  300, };
            struct termios   Opt;
            ::tcgetattr(fd, &Opt);	
            for ( i = 0;  i < int(sizeof(speed_arr) / sizeof(int));  i++)
            {
                if  (speed == name_arr[i])
                {
                    ::tcflush(fd, TCIOFLUSH);	
                    ::cfsetispeed(&Opt, speed_arr[i]);	
                    ::cfsetospeed(&Opt, speed_arr[i]);	
                    
                    status = ::tcsetattr(fd, TCSANOW, &Opt);
                    if  (status != 0)
                    {
                        perror("tcsetattr fd1");
                        return;
                    }
                    ::tcflush(fd,TCIOFLUSH);
                }
            }
        }

        int serial::open()
        {
            if(!m_bopen)
            {
                if(!openPort())
                {
                    perror("openPort error");
                }
                else
                {
                    if(!setPortopt())
                    {
                        perror("set_opt error");
                    }
                    else
                    {
                        m_bopen = true;
                        return 0;
                    }
                }
            }
            DOMEDEBUG(DBG_LEVE_ERR, "dev serial cfg fail !!");
            return -1;
        }

        int serial::close()
        {
            if(m_bopen)
            {
                m_bopen = false;
                ::close(m_s32fd);
            }
            return 0;
        }

        int serial::send(const void *pbuf, const unsigned int buflen)
        {
            if(m_bopen && isWriteOK())
            {
                if (m_s32fd == 0 || pbuf == nullptr || buflen == 0)
                {
                    return -1;
                }

                {
                    if(g_s32debugLeve == DBG_LEVE_MSG)
                    {
                        DOMEDEBUG(DBG_LEVE_MSG,"serial send:");
                        for (int i = 0; i< buflen; i++)
                        {
                            printf("%02x ",(((unsigned char*)pbuf)[i]));
                        }
                        printf("\r\n");
                    }
                    std::lock_guard<std::mutex> lock(m_writelock);
                    if (::write(m_s32fd, pbuf, buflen) < 0)
                    {
                        return -2;
                    }
                }
            }
            else
            {
                return -3;
            }
            return 0;
        }

        int serial::receive(void *pbuf, unsigned int buflen)
        {
            int recvlen = 0;
            bool recvfinish = false;
            if(m_bopen && isReadOK())
            {
                std::lock_guard<std::mutex> lock(m_readlock);
                do
                {
                    recvlen = ::read(m_s32fd, m_szbuf, domemaxrecvlen1);
                    if (1 == recvlen)
                    {

                        if (m_szbuf[0] == 0x81 && m_recvbuf[1] != Viscapack::mcuup_export_no_5)
                        {
                            m_recvlen = 0;
                        }
                        else if (m_szbuf[0] == 0xff && m_recvbuf[1] != Viscapack::mcuup_export_no_5)
                        {
                            recvfinish = true;
                        }
                       else if (m_szbuf[0] == 0xff && m_recvbuf[1] == Viscapack::mcuup_export_no_5  && m_recvlen == 31)
                        {
                            
                            //DOMEDEBUG(DBG_LEVE_ALWAYS, "receive MCUREP_PARAMETER_EXPORT!");
                            recvfinish = true;
                            
                        }
                        else if (m_recvlen > buflen)
                        {
                            
                            DOMEDEBUG(DBG_LEVE_ERR, "err visca receive data!");
                            recvfinish = true;
                        }
                        //if(m_recvbuf[1] == Viscapack::mcuup_export_no_5)
                          //DEBUG("\033[1;31;40m<%s>(%d)[ljr]++++++++++++++++++++++++++++++\033[0m\n", __func__, __LINE__);
                        
                        m_recvbuf[m_recvlen++] = m_szbuf[0];
                        m_szbuf[0] = 0x00;
                    }
                } while (recvlen == 1 && !recvfinish);

                if (recvfinish)
                {
                    if(m_recvlen <= buflen)
                    {
                        rs_memcpy_s(pbuf, m_recvlen, m_recvbuf, m_recvlen);
                        rs_memset_s(m_szbuf, domemaxrecvlen1, 0 ,domemaxrecvlen1);
                        rs_memset_s(m_recvbuf, domemaxrecvlen128, 0 ,domemaxrecvlen128);
                        return READ_OK;
                    }
                }
                else
                {
                    return READ_INTERRUPT;
                }
            }

            m_recvlen = 0;
            rs_memset_s(m_szbuf, domemaxrecvlen1, 0 ,domemaxrecvlen1);
            rs_memset_s(m_recvbuf, domemaxrecvlen128, 0 ,domemaxrecvlen128);
            return READ_FAIL;
        }

        bool serial::chkSerialCfg(const SerialCfg_T& stDomeSerialCfg)
        {
            if(stDomeSerialCfg.bits != 8 || stDomeSerialCfg.baudrate != Serialtocol::BAUDRATE_9600 || stDomeSerialCfg.event != 'N' || stDomeSerialCfg.stopb != 1)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "err SerialCfg {:%s :%d :%d :%d :%d :%d}!", stDomeSerialCfg.devpath,stDomeSerialCfg.bits,stDomeSerialCfg.event,stDomeSerialCfg.stopb,stDomeSerialCfg.rdwr,stDomeSerialCfg.baudrate);
                return false;
            }
            return true;
        }

        bool serial::openPort()
        {
            if(!chkSerialCfg(m_stserialcfg))
            {
                return false;
            }

            if (m_stserialcfg.devpath == NULL)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "serial dev path null !!");
                return false;
            }

            int modes = 0;
            if(m_stserialcfg.rdwr == JURISDICTION_ORD)
            {
                modes = O_RDONLY;
            }
            else if(m_stserialcfg.rdwr == JURISDICTION_OWR)
            {
                modes = O_WRONLY;
            }
            else if(m_stserialcfg.rdwr == JURISDICTION_RDWR)
            {
                modes = O_RDWR;
            }

            m_s32fd = ::open(m_stserialcfg.devpath, modes|O_NOCTTY|O_NDELAY);//
            if (m_s32fd <= 0)
            {
                perror("Can't Open Serial Port");
                return false;
            }

            if(::fcntl(m_s32fd, F_SETFL, 0) < 0)
            {
                ::close(m_s32fd);
                m_s32fd = 0;
                perror("fcntl failed\n");
                return false;
            }

            if(::isatty(STDIN_FILENO) == 0)
            {
                // ::close(m_s32fd);
                // m_s32fd = 0;
                DOMEDEBUG(DBG_LEVE_INFO, "standard input is not a terminal device");
                // return false;
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_INFO, "isatty success!");
            }
            return true;
        }

        bool serial::setPortopt()
        {
            if(m_s32fd == 0)
            {
                return false;
            }

            struct termios newtio, oldtio;
            memset(&newtio, 0, sizeof(newtio));
            memset(&oldtio, 0, sizeof(oldtio));

            if (::tcgetattr(m_s32fd, &oldtio) != 0)
            {
                perror("SetupSerial 1");
                return false;
            }

            newtio.c_cflag |= CLOCAL | CREAD;
            newtio.c_cflag &= ~CSIZE;
            switch (m_stserialcfg.bits)
            {
            case 7:
                newtio.c_cflag |= CS7;
                break;
            case 8:
                newtio.c_cflag |= CS8;
                break;
            }
            switch (m_stserialcfg.event)
            {
            case 'O': 
                newtio.c_cflag |= PARENB;
                newtio.c_cflag |= PARODD;
                newtio.c_iflag |= (INPCK | ISTRIP);
                break;
            case 'E': 
                newtio.c_iflag |= (INPCK | ISTRIP);
                newtio.c_cflag |= PARENB;
                newtio.c_cflag &= ~PARODD;
                break;
            case 'N': 
                newtio.c_cflag &= ~PARENB;
                break;
            }
            switch (m_stserialcfg.baudrate)
            {
            case BAUDRATE_1200:
                ::cfsetispeed(&newtio, B1200);
                ::cfsetospeed(&newtio, B1200);
                break;
            case BAUDRATE_2400:
                ::cfsetispeed(&newtio, B2400);
                ::cfsetospeed(&newtio, B2400);
                break;
            case BAUDRATE_4800:
                ::cfsetispeed(&newtio, B4800);
                ::cfsetospeed(&newtio, B4800);
                break;
            case BAUDRATE_9600:
                ::cfsetispeed(&newtio, B9600);
                ::cfsetospeed(&newtio, B9600);
                break;
            case BAUDRATE_115200:
                ::cfsetispeed(&newtio, B115200);
                ::cfsetospeed(&newtio, B115200);
                break;
            default:
                ::cfsetispeed(&newtio, B9600);
                ::cfsetospeed(&newtio, B9600);
                break;
            }
            if (m_stserialcfg.stopb == 1)
            {
                newtio.c_cflag &= ~CSTOPB;
            }
            else if (m_stserialcfg.stopb == 2)
            {
                newtio.c_cflag |= CSTOPB;
            }

            newtio.c_cc[VTIME] = 0;
            newtio.c_cc[VMIN] = 0;
            ::tcflush(m_s32fd, TCIFLUSH);
            if( 0 != memcmp(&newtio, &oldtio, sizeof(termios)))
            {
                if (::tcsetattr(m_s32fd, TCSANOW, &newtio) != 0)
                {
                    perror("com set error");
                    return false;
                }
            }

            return true;
        }

        inline bool serial::isWriteOK()
        {
            if(m_stserialcfg.rdwr == JURISDICTION_ORD || m_stserialcfg.rdwr == JURISDICTION_NONE)
            {
                return false;
            }
            return true;
        }

        inline bool serial::isReadOK()
        {
            if(m_stserialcfg.rdwr == JURISDICTION_OWR || m_stserialcfg.rdwr == JURISDICTION_NONE)
            {
                return false;
            }
            return true;
        }
    };

};


void McuProtocolHandle::init(const DomeSerialCfg_T& stDomeSerialCfg)
{
    if(!m_binit)
    {
        initSerial(stDomeSerialCfg);
        m_binit = true;
    }
}

void McuProtocolHandle::start()
{
    if(m_binit)
    {
        if(m_ptrVisca && m_ptrPelco && m_ptrUpgrader)
        {
            m_bstart = true;
            m_ptrVisca->startRecv();
        }
        else
        {
            m_bstart = false;
        }
    }
}

void McuProtocolHandle::initSerial(const DomeSerialCfg_T& stDomeSerialCfg)
{
    if(!m_binit)
    {
        if(0 == strlen(WRITE_SERIAL_DEVPATH) || 0 == strlen(READ_SERIAL_DEVPATH))
        {
            DOMEDEBUG(DBG_LEVE_ERR, "serial path is empty !!!");
            return;
        }

        Serialtocol::SerialCfg_T stSerialCfg;
        stSerialCfg.devpath = WRITE_SERIAL_DEVPATH;
        stSerialCfg.bits = stDomeSerialCfg.bits;
        stSerialCfg.event = stDomeSerialCfg.event;
        stSerialCfg.stopb = stDomeSerialCfg.stopb;
        stSerialCfg.rdwr  = Serialtocol::JURISDICTION_RDWR;//R
        if(stDomeSerialCfg.baudrate == 1200)
        {
            stSerialCfg.baudrate =  Serialtocol::BAUDRATE_1200;
        }
        else if(stDomeSerialCfg.baudrate == 2400)
        {
            stSerialCfg.baudrate =  Serialtocol::BAUDRATE_2400;
        }
        else if(stDomeSerialCfg.baudrate == 4800)
        {
            stSerialCfg.baudrate =  Serialtocol::BAUDRATE_4800;
        }
        else if(stDomeSerialCfg.baudrate == 115200)
        {
            stSerialCfg.baudrate =  Serialtocol::BAUDRATE_115200;
        }
        else
        {
            stSerialCfg.baudrate =  Serialtocol::BAUDRATE_9600;
        }

        auto serialer =  std::make_shared<Serialtocol::serial>(stSerialCfg);
        if(0 != serialer->open())
        {
            DOMEDEBUG(DBG_LEVE_ERR, "open serial fail!!!");
            return;
        }
        auto viscaReader = serialer;
        auto pelcoSender = serialer;

        stSerialCfg.devpath = READ_SERIAL_DEVPATH;
        serialer = std::make_shared<Serialtocol::serial>(stSerialCfg);
        if(0 != serialer->open())
        {
            DOMEDEBUG(DBG_LEVE_ERR, "open serial fail!!!");
            return;
        }

        auto viscaSender = serialer;

        if(viscaReader && viscaSender && !m_ptrVisca)
        {
            m_ptrVisca = std::make_shared<ViscaProtocol>(0xFE, viscaSender, viscaReader, std::bind(&McuProtocolHandle::recvCmd, this, std::placeholders::_1,std::placeholders::_2));
        }

        if(pelcoSender && !m_ptrPelco)
        {
            m_ptrPelco = std::make_shared<PelcoProtocol>(0xFE, pelcoSender);
            m_ptrUpgrader = std::make_shared<UpgradeProtocol>(pelcoSender);
            m_ptrimport = std::make_shared<ImportProtocol>(pelcoSender);
        }
    }
    return;
}

void McuProtocolHandle::recvCmd(const void* addr, const size_t& size)
{
    if(m_bstart)
    {
        Viscapack::cmdarg cmd;
        rs_memcpy_s(&cmd, sizeof(Viscapack::cmdarg), addr, sizeof(Viscapack::cmdarg));
        ptzctrl::Instance()->domeControl(cmd);
    }
}

void McuProtocolHandle::sendCodeToMcu(const vector<int>& code)
{
    if(m_bstart)
    {
        /*vector<int> icode;
        std::for_each(code.begin(), code.end(), [&icode](const char &d)
        {
            icode.push_back(d);
        });*/
        m_ptrPelco->sendeMgs(code);
    }
}

void McuProtocolHandle::repCodeToMcu(const vector<int>& code)
{
    if(m_bstart)
    {
        /*vector<int> icode;
        std::for_each(code.begin(), code.end(), [&icode](const char &d)
        {
            icode.push_back(d);
        });*/
        m_ptrVisca->sendeMgs(code);
    }
}

int McuProtocolHandle::upgradeStm(const char *pUpgradePackdata, int s32UpgradePackdataLen)
{
    if(m_bstart)
    {
        return m_ptrUpgrader->upgradeStmImpl(pUpgradePackdata, s32UpgradePackdataLen);
    }
    DOMEDEBUG(DBG_LEVE_ERR, "upgrade fail !!!");
    return -1;
}

int McuProtocolHandle::importStm(const char *pImportPackdata, int s32ImportPackdataLen)
{
    if(m_bstart)
    {
        return m_ptrimport->importStmImpl(pImportPackdata, s32ImportPackdataLen);
    }
    DOMEDEBUG(DBG_LEVE_ERR, "upgrade fail !!!");
    return -1;
}

