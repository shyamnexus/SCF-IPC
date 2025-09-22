#include "serial_check.h"
#include <unistd.h>
#include <sys/types.h>
#include <fcntl.h>
#include <termios.h>
#include <hl/net_driver.h>
#include "rs_securec.h"

template <bool need>
void Serialcheck::Open()
{
    if (need)
    {
        m_s32fd = open(MCU_READ_SERIAL_DEVPATH, O_RDWR | O_NOCTTY | O_NDELAY); //
        if (m_s32fd <= 0)
        {
            perror("Can't Open Serial Port");
            return;
        }

        if (fcntl(m_s32fd, F_SETFL, 0) < 0)
        {
            close(m_s32fd);
            m_s32fd = 0;
            perror("fcntl failed\n");
            return;
        }

        isatty(STDIN_FILENO);
        if (m_s32fd == 0)
        {
            return;
        }

        struct termios newtio, oldtio;
        rs_memset_s(&newtio, sizeof(newtio), 0, sizeof(newtio));
        rs_memset_s(&oldtio, sizeof(newtio), 0, sizeof(oldtio));

        if (tcgetattr(m_s32fd, &oldtio) != 0)
        {
            perror("SetupSerial 1");
            return;
        }

        newtio.c_cflag |= CLOCAL | CREAD;
        newtio.c_cflag &= ~CSIZE;
        newtio.c_cflag |= CS8;
        newtio.c_cflag &= ~PARENB;
        cfsetispeed(&newtio, B9600);
        cfsetospeed(&newtio, B9600);
        newtio.c_cflag &= ~CSTOPB;

        newtio.c_cc[VTIME] = 0;
        newtio.c_cc[VMIN] = 0;
        tcflush(m_s32fd, TCIFLUSH);
        if (0 != memcmp(&newtio, &oldtio, sizeof(termios)))
        {
            if (tcsetattr(m_s32fd, TCSANOW, &newtio) != 0)
            {
                perror("com set error");
                return;
            }
        }
        _enable = true;
    }
}

int Serialcheck::Init()
{
    if (!_enable)
    {
        Open<NEED_READ_SERIAL>();
        if (_enable)
        {
            return 0;
        }
    }

    return -1;
}

bool Serialcheck::IsRxData()
{
    if (_enable)
    {
        int c = 8;
        while (c--)
        {
            FILE *_rxcfp;
			_rxcfp = popen(CHECK_SERIAL_CMD, "r");
            if (_rxcfp)
            {
                int rx_value = 0;
#if defined(_SDK_SC379G_128M_)
                fscanf(_rxcfp, "tx:%d", &rx_value);
#else
                fscanf(_rxcfp, "rx:%d", &rx_value);
#endif
                pclose(_rxcfp);
                _rxcfp = nullptr;
                if (rx_value >= 5)
                {
                    return true;
                }
            }
            ho::thread::sleep(1000);
        }
    }
    return false;
}

void Serialcheck::Deinit()
{
    if (_enable)
    {
        if (m_s32fd)
        {
            close(m_s32fd);
            m_s32fd = 0;
        }
        _enable = false;
    }
}
