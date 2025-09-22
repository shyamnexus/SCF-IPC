#ifndef CLOUDPRO_H
#define CLOUDPRO_H

#include "commondef.h"
#if defined(CLOUDSTORAGEV2)
#include <string>
#include <vector>
#include "rslock.h"
#include "snapfunctions.h"

class CloudPro
{
private:
    static const int mMaxCnt = 64;//100*MAX_CHN_NUM;
    static const int mRmCnt = mMaxCnt/10;
    static CloudPro *mpCloudPro;
    std::string mPath;
    int mCount;
    RsMuteLock mLock;
    bool mStat;

    std::string getFileName(int chn, const DateTime_t &stTime);
#if 0
    unsigned long long getFreeSpace();
#endif
    void updateFiles();

public:
    struct ReStart
    {
        CloudPro &mPro;
        ReStart(CloudPro &pro):mPro(pro){mPro.stop();}
        ~ReStart(){mPro.start();}
    };

    CloudPro();
    static CloudPro *instance();
    int write(int chn, void *pData, int size);
    void stop();
    void start();
};
#endif
#endif // CLOUDPRO_H

