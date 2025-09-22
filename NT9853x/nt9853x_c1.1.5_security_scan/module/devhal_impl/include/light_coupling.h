#pragma once

#ifdef __PLATFORM_NT9852X__
#define VER_GPIO_LIGHTCOUPLING_GROUP 1
#define VER_GPIO_LIGHTCOUPLING_BIT 8
#define HOR_GPIO_LIGHTCOUPLING_GROUP 1
#define HOR_GPIO_LIGHTCOUPLING_BIT 9
#else
#define VER_GPIO_LIGHTCOUPLING_GROUP 1
#define VER_GPIO_LIGHTCOUPLING_BIT 8
#define HOR_GPIO_LIGHTCOUPLING_GROUP 1
#define HOR_GPIO_LIGHTCOUPLING_BIT 9
#endif

class lightcoupling
{
public:
    static lightcoupling *Instance()
    {
        static lightcoupling obj;
        return &obj;
    }

    lightcoupling() : _enable(false) {}
    ~lightcoupling() {}

    void Init();
    bool CheckHor();
    bool CheckVer();

private:
    bool _enable;
};
