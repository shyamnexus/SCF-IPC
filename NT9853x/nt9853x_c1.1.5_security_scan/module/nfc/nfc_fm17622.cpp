#if defined(__PLATFORM_NT9853X__) && defined(_SUPPORT_NFC_)

#include "nfc_fm17622.h"
#include "devhal.h"
#include "rs_securec.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <vector>
#include <sstream>

static int g_s32DevFd = -1;            
static unsigned char g_u8ATQA[2] = {}; 
static unsigned char g_u8UID[4] = {};  
static unsigned char g_u8BCC = 0;
static unsigned char g_u8SAK = 0; 
 static bool WriteRegister(unsigned char u8Addr, unsigned char u8Data)
{
    const std::vector<unsigned char> vWrite{u8Addr, u8Data};

    i2c_msg stMsg{};
    stMsg.addr = READER_I2C_ADDRESS;
    stMsg.len = vWrite.size();
    stMsg.buf = (unsigned char *)vWrite.data();

    i2c_rdwr_ioctl_data stData{};
    stData.nmsgs = 1;
    stData.msgs = &stMsg;

    int s32Ret = ioctl(g_s32DevFd, I2C_RDWR, (unsigned long)&stData);
    if (s32Ret < 0)
    {
        CDEBUG(DBG_COLOR_RED, "ioctl failed, s32Ret = %d, u8Addr = 0x%X, u8Data = 0x%X",
               s32Ret, u8Addr, u8Data);
        return false;
    }

    return true;
}
 static bool ReadRegister(unsigned char u8Addr, unsigned char &u8Data)
{
    i2c_msg stMsg{};
    stMsg.addr = READER_I2C_ADDRESS;
    stMsg.len = 1;
    stMsg.buf = &u8Addr;

    i2c_rdwr_ioctl_data stData{};
    stData.nmsgs = 1;
    stData.msgs = &stMsg;

    
    int s32Ret = ioctl(g_s32DevFd, I2C_RDWR, (unsigned long)&stData);
    if (s32Ret < 0)
    {
        CDEBUG(DBG_COLOR_RED, "ioctl failed, s32Ret = %d, u8Addr = 0x%X", s32Ret, u8Addr);
        return false;
    }

    stMsg.flags = 1;
    stMsg.buf = &u8Data;

    
    s32Ret = ioctl(g_s32DevFd, I2C_RDWR, (unsigned long)&stData);
    if (s32Ret < 0)
    {
        CDEBUG(DBG_COLOR_RED, "ioctl failed, s32Ret = %d, u8Addr = 0x%X", s32Ret, u8Addr);
        return false;
    }

    return true;
}
 static bool ModifyRegister(unsigned char u8Addr, unsigned char u8Mask, unsigned char u8Value)
{
    unsigned char u8RegisterValue = 0;

    
    if (false == ReadRegister(u8Addr, u8RegisterValue))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed, u8Addr = 0x%X", u8Addr);
        return false;
    }

    if (u8Value)
        u8RegisterValue |= u8Mask;
    else
        u8RegisterValue &= ~u8Mask;

    
    if (false == WriteRegister(u8Addr, u8RegisterValue))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed, u8Addr = 0x%X", u8Addr);
        return false;
    }

    return true;
}



static bool SoftReset()
{
    unsigned char u8Value = 0;

    
    if (false == WriteRegister(JREG_COMMAND, CMD_SOFT_RESET))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    
    usleep(2000);

    
    if ((false == ReadRegister(JREG_COMMAND, u8Value)) || (u8Value != 0x20))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed, u8Value = 0x%X", u8Value);
        return false;
    }

    return true;
}



static bool InitReaderA()
{
    // Force 100ASK = 1
    if (false == ModifyRegister(JREG_TXAUTO, 0x40, 1))
    {
        CDEBUG(DBG_COLOR_RED, "ModifyRegister failed");
        return false;
    }

    // Config GSN; Config ModGSN
    if (false == WriteRegister(JREG_GSN, (GSNON_A << 4)))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Config GSP
    if (false == WriteRegister(JREG_CWGSP, GSP_A))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Initiator = 1
    if (false == WriteRegister(JREG_CONTROL, 0x10))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Config RxGain
    if (false == WriteRegister(JREG_RFCFG, (RXGAIN_A << 4)))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Config MinLevel; Config CollLevel
    if (false == WriteRegister(JREG_RXTRESHOLD, (MINLEVEL_A << 4) | COLLLEVEL_A))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    return true;
}



static int WakeupReaderA()
{
    // Disable TxCRC
    if (false == WriteRegister(JREG_TXMODE, 0))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return -1;
    }

    // Disable RxCRC
    if (false == WriteRegister(JREG_RXMODE, 0))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return -1;
    }

    // command = Idel
    if (false == WriteRegister(JREG_COMMAND, CMD_IDLE))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return -1;
    }

    // Clear FIFO
    if (false == WriteRegister(JREG_FIFOLEVEL, JBIT_FLUSHFIFO))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return -1;
    }

    if (false == WriteRegister(JREG_FIFODATA, 0x52))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return -1;
    }

    // command = Transceive
    if (false == WriteRegister(JREG_COMMAND, CMD_TRANSCEIVE))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return -1;
    }

    // Start Send
    if (false == WriteRegister(JREG_BITFRAMING, 0x87))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return -1;
    }

    usleep(1000);
    unsigned char u8Value = 0;

    if (false == ReadRegister(JREG_FIFOLEVEL, u8Value))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed");
        return -1;
    }
    else if (u8Value == 0)
    {
        return 0;
    }
    else if (u8Value != 2)
    {
        CDEBUG(DBG_COLOR_RED, "u8Value = %d invaild", u8Value);
        return -1;
    }

    if (false == ReadRegister(JREG_FIFODATA, g_u8ATQA[0]))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed");
        return -1;
    }

    if (false == ReadRegister(JREG_FIFODATA, g_u8ATQA[1]))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed");
        return -1;
    }

    return 1;
}



static bool AntiCollReaderA()
{
    // Disable TxCRC
    if (false == WriteRegister(JREG_TXMODE, 0))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Disable RxCRC
    if (false == WriteRegister(JREG_RXMODE, 0))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // command = Idel
    if (false == WriteRegister(JREG_COMMAND, CMD_IDLE))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Clear FIFO
    if (false == WriteRegister(JREG_FIFOLEVEL, JBIT_FLUSHFIFO))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    if (false == WriteRegister(JREG_FIFODATA, 0x93))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    if (false == WriteRegister(JREG_FIFODATA, 0x20))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // command = Transceive
    if (false == WriteRegister(JREG_COMMAND, CMD_TRANSCEIVE))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Start Send
    if (false == WriteRegister(JREG_BITFRAMING, 0x80))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    usleep(2000);
    unsigned char u8Value = 0;

    if ((false == ReadRegister(JREG_FIFOLEVEL, u8Value)) || (u8Value != 5))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed");
        return false;
    }

    for (int i = 0; i < 4; i++)
    {
        if (false == ReadRegister(JREG_FIFODATA, g_u8UID[i]))
        {
            CDEBUG(DBG_COLOR_RED, "ReadRegister failed");
            return false;
        }
    }

    if (false == ReadRegister(JREG_FIFODATA, g_u8BCC))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed");
        return false;
    }

    if ((g_u8UID[0] ^ g_u8UID[1] ^ g_u8UID[2] ^ g_u8UID[3]) != g_u8BCC)
    {
        CDEBUG(DBG_COLOR_RED, "Invaild data, g_u8UID = (0x%X, 0x%X, 0x%X, 0x%X), g_u8BCC = 0x%X",
               g_u8UID[0], g_u8UID[1], g_u8UID[2], g_u8UID[3], g_u8BCC);
        return false;
    }

    return true;
}



static bool SelectReaderA()
{
    // Enable TxCRC
    if (false == WriteRegister(JREG_TXMODE, 0x80))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Enable RxCRC
    if (false == WriteRegister(JREG_RXMODE, 0x80))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // command = Idel
    if (false == WriteRegister(JREG_COMMAND, CMD_IDLE))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Clear FIFO
    if (false == WriteRegister(JREG_FIFOLEVEL, JBIT_FLUSHFIFO))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    if (false == WriteRegister(JREG_FIFODATA, 0x93))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    if (false == WriteRegister(JREG_FIFODATA, 0x70))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    for (int i = 0; i < 4; i++)
    {
        if (false == WriteRegister(JREG_FIFODATA, g_u8UID[i]))
        {
            CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
            return false;
        }
    }

    if (false == WriteRegister(JREG_FIFODATA, g_u8BCC))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // command = Transceive
    if (false == WriteRegister(JREG_COMMAND, CMD_TRANSCEIVE))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    // Start Send
    if (false == WriteRegister(JREG_BITFRAMING, 0x80))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    usleep(2000);
    unsigned char u8Value = 0;

    if ((false == ReadRegister(JREG_FIFOLEVEL, u8Value)) || (u8Value != 1))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed");
        return false;
    }

    if (false == ReadRegister(JREG_FIFODATA, g_u8SAK))
    {
        CDEBUG(DBG_COLOR_RED, "ReadRegister failed");
        return false;
    }

    return true;
}
 static bool SetCarrierWave(int s32Mode)
{
    if (false == WriteRegister(JREG_TXCONTROL, 0x80))
    {
        CDEBUG(DBG_COLOR_RED, "WriteRegister failed");
        return false;
    }

    if (s32Mode == TX1_TX2_CW_DISABLE)
    {
        if (false == ModifyRegister(JREG_TXCONTROL, JBIT_TX1RFEN | JBIT_TX2RFEN, 0))
        {
            CDEBUG(DBG_COLOR_RED, "ModifyRegister failed");
            return false;
        }
    }
    else if (s32Mode == TX1_TX2_CW_ENABLE)
    {
        if (false == ModifyRegister(JREG_TXCONTROL, JBIT_TX1RFEN | JBIT_TX2RFEN, 1))
        {
            CDEBUG(DBG_COLOR_RED, "ModifyRegister failed");
            return false;
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Not match s32Mode = %d", s32Mode);
        return false;
    }

    usleep(5000);

    return true;
}



unsigned int nfc_fm17622::ReadData()
{
    if (false == SoftReset())
    {
        CDEBUG(DBG_COLOR_RED, "SoftReset failed");
        return 0;
    }

    if (false == InitReaderA())
    {
        CDEBUG(DBG_COLOR_RED, "InitReaderA failed");
        return 0;
    }

    if (false == SetCarrierWave(TX1_TX2_CW_ENABLE))
    {
        CDEBUG(DBG_COLOR_RED, "SetCarrierWave failed");
        return 0;
    }

    int s32Ret = WakeupReaderA();
    if (s32Ret != 1)
    {
        if (s32Ret < 0)
            CDEBUG(DBG_COLOR_RED, "WakeupReaderA failed");

        if (false == SetCarrierWave(TX1_TX2_CW_DISABLE))
            CDEBUG(DBG_COLOR_RED, "SetCarrierWave failed");

        return 0;
    }

    if (false == AntiCollReaderA())
    {
        CDEBUG(DBG_COLOR_RED, "AntiCollReaderA failed");

        if (false == SetCarrierWave(TX1_TX2_CW_DISABLE))
            CDEBUG(DBG_COLOR_RED, "SetCarrierWave failed");

        return 0;
    }

    if (false == SelectReaderA())
    {
        CDEBUG(DBG_COLOR_RED, "SelectReaderA failed");

        if (false == SetCarrierWave(TX1_TX2_CW_DISABLE))
            CDEBUG(DBG_COLOR_RED, "SetCarrierWave failed");

        return 0;
    }

    unsigned int u32Data = 0;

    for (int i = 0; i < sizeof(g_u8UID); i++)
        u32Data |= ((int)g_u8UID[i]) << (8 * (sizeof(g_u8UID) - i - 1));

    return u32Data;
}



bool nfc_fm17622::Init()
{
    
    if (g_s32DevFd < 0)
    {
        g_s32DevFd = open(DEV_NAME, O_RDWR);
        if (g_s32DevFd < 0)
        {
            CDEBUG(DBG_COLOR_RED, "open %s failed", DEV_NAME);
            return false;
        }
    }

    
    IPC_HAL_GPIO_Open();
    IPC_HAL_GPIO_SetDir(NPD_GROUPNUM, NPD_BITNUM, 1);
    IPC_HAL_GPIO_SetBit(NPD_GROUPNUM, NPD_BITNUM, 0);
    usleep(1000);
    IPC_HAL_GPIO_SetBit(NPD_GROUPNUM, NPD_BITNUM, 1);

    DEBUG("g_s32DevFd = %d", g_s32DevFd);
    return true;
}



bool nfc_fm17622::DeInit()
{
    
    if (g_s32DevFd >= 0)
    {
        close(g_s32DevFd);
        g_s32DevFd = -1;
    }

    DEBUG("ok");
    return true;
}

#endif
