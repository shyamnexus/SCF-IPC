#pragma once

class CommonDevFuncs
{
public:
    static CommonDevFuncs* Instance() { static CommonDevFuncs s_obj; return &s_obj; }

    void initCommonConfig();
    unsigned int getPirValue();
    void getHalVersion(char *ubootVer, char *kernelVer, char *rootfsVer);
    void initTP2802Device();
    void configTP2802Device(bool toNtsc);

public:
    CommonDevFuncs()
    {}
    ~CommonDevFuncs()
    {}

private:
    /* pir */
    inline void checkPirValue(unsigned int &val);

    /* devhal version */
    inline int checkDevhalVersion(char *ubootVer, char *kernelVer, char *rootfsVer);

    /* read serial data */
    inline int getSerialData(unsigned char* data);

    /* config tp2800 */
    inline int initTp2802();
    inline void deinitTp2802();
    inline int configTp2802(bool toNtsc);

};

