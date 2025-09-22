#pragma once
#include <map>
#include <thread>
#include <array>


class IrLight
{
public:
    static IrLight *Instance()
    {
        static IrLight obj;
        return &obj;
    }

    void Init(unsigned char u8Near, unsigned char u8Far, bool bEnforcer);
    void CtrlNear(unsigned char u8Index, unsigned char u8Value);
    void CtrlFar(unsigned char u8Index, unsigned char u8Value);

private:
    struct HalInfo_S
    {
        unsigned char u8CtrlType; 

        
        int s32GpioGroup{-1};
        int s32GpioBit{-1};

        
        int s32PwmNum{-1};
    };

    std::map<unsigned char, HalInfo_S> m_mapNear{}; 
    std::map<unsigned char, HalInfo_S> m_mapFar{};  
};


class VisibleLight
{
public:
    static VisibleLight *Instance()
    {
        static VisibleLight obj;
        return &obj;
    }

    void Init(unsigned char u8Near, unsigned char u8Far);
    void CtrlNear(unsigned char u8Index, unsigned char u8Value);
    void CtrlFar(unsigned char u8Index, unsigned char u8Value);

private:
    struct HalInfo_S
    {
        unsigned char u8CtrlType; 

        
        int s32GpioGroup{-1};
        int s32GpioBit{-1};

        
        int s32PwmNum{-1};
    };

    std::map<unsigned char, HalInfo_S> m_mapNear{}; 
    std::map<unsigned char, HalInfo_S> m_mapFar{};  
};


class EnforcerLight
{
public:
    static EnforcerLight *Instance()
    {
        static EnforcerLight obj;
        return &obj;
    }

    void Init();
    void CtrlRed(bool bEnable);
    void CtrlBlue(bool bEnable);

private:
    struct HalInfo_S
    {
        
        int s32GpioGroup{-1};
        int s32GpioBit{-1};
    };

    HalInfo_S m_stRed{};  
    HalInfo_S m_stBlue{}; 
};
