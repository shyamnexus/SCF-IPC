#include "commondevfunc.h"
#include "pir.h"
#include "tp2802.h"

void CommonDevFuncs::initCommonConfig()
{

}

unsigned int CommonDevFuncs::getPirValue()
{
    unsigned int u32Value = 0;
    checkPirValue(u32Value);
    return u32Value;
}

void CommonDevFuncs::getHalVersion(char *ubootVer, char *kernelVer, char *rootfsVer)
{
    checkDevhalVersion(ubootVer, kernelVer, rootfsVer);
}

void CommonDevFuncs::initTP2802Device()
{
    initTp2802();
}

void CommonDevFuncs::configTP2802Device(bool toNtsc)
{
    configTp2802(toNtsc);
}

inline void CommonDevFuncs::checkPirValue(unsigned int &val)
{
    return pir::Instance()->CheckPirValue(val);
}

inline int CommonDevFuncs::checkDevhalVersion(char *ubootVer, char *kernelVer, char *rootfsVer)
{
    return 0;
}

inline int CommonDevFuncs::getSerialData(unsigned char* data)
{
    return 0;
}

inline int CommonDevFuncs::initTp2802()
{
    return tp2802::Instance()->Init();
}

inline void CommonDevFuncs::deinitTp2802()
{
    return tp2802::Instance()->Deinit();
}

inline int CommonDevFuncs::configTp2802(bool toNtsc)
{
    return tp2802::Instance()->Config(toNtsc);
}

