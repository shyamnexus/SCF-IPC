#pragma once

#ifdef __PLATFORM_NT9852X__
#define GPIO_FAN_GROUP 2
#define GPIO_FAN_BIT 12
#else
#define GPIO_FAN_GROUP 2 
#define GPIO_FAN_BIT 12
#endif

class defogfan
{
public:
    static defogfan *Instance()
    {
        static defogfan obj;
        return &obj;
    }

    defogfan() : _enable(false) {}
    ~defogfan() {}

    void Init();
    void Open();
    void Close();

private:
    bool _enable;
};
