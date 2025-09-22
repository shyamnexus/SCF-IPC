#pragma once

class afkey
{
public:
    static afkey *Instance()
    {
        static afkey obj;
        return &obj;
    }

    afkey() : _enable(false) {}
    ~afkey() {}

    int Init();
    unsigned char readkey();

private:
    bool _enable;
};
