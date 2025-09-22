#pragma once

class tp2802
{
public:
    static tp2802 *Instance()
    {
        static tp2802 obj;
        return &obj;
    }

    tp2802() : _enable(false) {}
    ~tp2802() {}

    int Init();
    void Deinit();
    int Config(bool _ntsc);

private:
    bool _enable;
};
