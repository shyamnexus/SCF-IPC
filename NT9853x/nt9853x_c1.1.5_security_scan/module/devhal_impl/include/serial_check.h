#pragma once

#if defined(_SDK_NT98525_) || defined(_SDK_NT98528_) || defined(_SDK_NT98529_)
#define NEED_READ_SERIAL (true)
#define MCU_READ_SERIAL_DEVPATH "/dev/ttyS1"
#define CHECK_SERIAL_CMD "cat /proc/tty/driver/nvt_serial | head -n 3 | tail -n 1 | awk '{print $6}'"
#elif defined(_SDK_SC379G_128M_)
#define NEED_READ_SERIAL (true)
#define MCU_READ_SERIAL_DEVPATH "/dev/ttyS3"
#define CHECK_SERIAL_CMD "cat /proc/tty/driver/ss_uart | head -n 4 | tail -n 1 | awk '{print $5}'"
#else
#define NEED_READ_SERIAL (false)
#define MCU_READ_SERIAL_DEVPATH ""
#define CHECK_SERIAL_CMD ""
#endif

class Serialcheck
{
public:
    static Serialcheck *Instance()
    {
        static Serialcheck obj;
        return &obj;
    }

    Serialcheck() : _enable(false), m_s32fd(0) {}
    ~Serialcheck() {}
    
    template <bool need>
    void Open();

    int Init();
    bool IsRxData();
    void Deinit();

private:
    bool _enable;
    int m_s32fd;
};
