#pragma once

class SpeakerManage
{
public:
    static SpeakerManage *Instance()
    {
        static SpeakerManage obj;
        return &obj;
    }

    void Control(bool bOpen);

private:
    SpeakerManage();

    bool m_bEnable;          
    bool m_bWorkValue;       
    unsigned int m_u32Group; // GPIO group
    unsigned int m_u32Bit;   // GPIO bit
};
