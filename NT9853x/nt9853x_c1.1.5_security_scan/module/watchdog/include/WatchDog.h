#pragma once

class WatchDog
{
public:
    static WatchDog *Instance()
    {
        static WatchDog s_obj;
        return &s_obj;
    }

    bool open();
    bool setTimeOut(unsigned int u32Msec);
    bool reset();
    bool feed();
    bool close();

private:
    WatchDog();
    ~WatchDog();

    bool m_bEnable; 
};
