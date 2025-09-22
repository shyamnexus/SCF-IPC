#pragma once

#if defined(__PLATFORM_MTK_SSC327DE__)
#define GPIO_PIR_GROUP 62
#define GPIO_PIR_BIT 0
#elif defined(__PLATFORM_MTK_SSC339G__)
#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
#define GPIO_PIR_GROUP 11
#else
#define GPIO_PIR_GROUP 12
#endif
#define GPIO_PIR_BIT 0
#elif defined(__PLATFORM_MTK_SSC369G__)
#define GPIO_PIR_BIT 0
#elif defined(__PLATFORM_MTK_SSC379G__)
#define GPIO_PIR_GROUP 12
#define GPIO_PIR_BIT 0
#elif defined(__PLATFORM_MTK_SSC335X__)
#define GPIO_PIR_GROUP 79
#define GPIO_PIR_BIT 0
#elif defined(__PLATFORM_NT9852X__)
#define GPIO_PIR_GROUP 0
#define GPIO_PIR_BIT 7
#else // __PLATFORM_HISILICON__
#if defined(_SDK_HI_3516CV500_) || defined(_SDK_HI_3516DV300_)
#define GPIO_PIR_GROUP 9
#define GPIO_PIR_BIT 7
#elif defined(_SDK_HI_3516EV300_)
#define GPIO_PIR_GROUP 1
#define GPIO_PIR_BIT 3
#elif defined(_SDK_HI_3516EV200_) || defined(_SDK_HI_3518EV300_)
#define GPIO_PIR_GROUP 7
#define GPIO_PIR_BIT 1
#elif defined(_SDK_HI_3519V101_)
#define GPIO_PIR_GROUP 1
#define GPIO_PIR_BIT 7
#endif
#endif

class pir
{
public:
    static pir *Instance()
    {
        static pir obj;
        return &obj;
    }

    pir() : _enable(false) {}
    ~pir() {}

    void CheckPirValue(unsigned int &val);

private:
    bool _enable;
};
