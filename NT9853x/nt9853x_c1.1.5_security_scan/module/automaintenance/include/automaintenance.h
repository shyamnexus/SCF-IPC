#ifndef __AUTOMAINTENANCE_H__
#define __AUTOMAINTENANCE_H__

class AutoMaintenance
{
public:
    static AutoMaintenance *Instance() { static AutoMaintenance obj; return &obj; }

    void InitAutoMaintenance();
    void CheckAutoMaintenance();
    void CalculateTimeInterval();
    void UpdataStartSecond();    

private:
    AutoMaintenance() {}
    ~AutoMaintenance() {}

    unsigned long long m_u64StartSecond;        
    unsigned long long m_u64TotalSecond;        
    unsigned int m_u32TimeInterval[2];          

};

#endif

