#ifndef CLOUDIMAGESNAPER_H
#define CLOUDIMAGESNAPER_H

#include "taskqueue.h"

class CloudImageSnaper : public TaskQueue
{
public:
    static CloudImageSnaper *self() { return m_pSelf; }
    static void Init();   
    static void SnapImage(int chn = 0)
    { if (m_pSelf) m_pSelf->_snapImage(chn); }

    static void SnapImage(const std::vector<int> chns)
    { if (m_pSelf) m_pSelf->_snapImage(chns); }

private:
    struct SnapTask : public Task {
        int ChnIndex;
    };

    CloudImageSnaper();

    void _snapImage(int chn);
    void _snapImage(const std::vector<int> chns);

    int processTask(Task *t);
    const char *threadName() const { return "CloudImageSnaper"; }

    static CloudImageSnaper *m_pSelf;
};

#endif // CLOUDIMAGESNAPER_H
