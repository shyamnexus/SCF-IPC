#ifndef FEATURECALCULATOR_H
#define FEATURECALCULATOR_H

#ifdef _SUPPORT_INT_V3_

#include "taskqueue.h"
#include "sglist.h"
#include "aitools.h"
#include "httpapi_session.h"


typedef boost::function<void(const SAICamSnapedInfo &,int)> AIFeatureCalcCB;
typedef std::function<void(const SACSCamSnapedInfo &,int)> ACSFeatureCalcCB;

class FeatureCalculator
{
public:
    struct ImageFeature {
        SharedCArray Image;
        SharedCArray Feature;
        SharedCArray SFeature;
        quint32 FtVersion;
    };

    static void init();
    static void check(bool bImmediately = false);
    static int featureOfImage(const SharedCArray &imgData,
                              SharedCArray &feature,
                              quint32 &ftVersion);
    static int featureOfImage(const SharedCArray &imgData, SharedCArray &feature,
                              quint32 &ftVersion, SharedCArray &sfeature);
    static SGVector<int> calcFeatures(SGList<FaceInfo> &faces);
    static SGVector<int> calcFeatures(SGList<ExtraFaceInfo> &extFaces);
    static SGVector<int> calcFeatures(SGList<ImageFeature> &images);
    static void calcFeature(const SAICamSnapedInfo &info, const AIFeatureCalcCB &cb);
    static void calcFeature(const SACSCamSnapedInfo &info, const ACSFeatureCalcCB &cb);
    static bool calcShortFeature(const SharedCArray &lFeature, SharedCArray &sFeature);

private:
    struct CalcReqInfo;
    class NetCalc : public TaskQueue
    {
        friend class FeatureCalculator;

    public:
        NetCalc(int chn, quint32 version);
        ~NetCalc() { wait(); }

        int channelId() const { return mChnId; }
        bool bad() const { return m_bBad; }
        void addTask(CalcReqInfo *pReq, int index);
        void addTask(const SAICamSnapedInfo &info, const AIFeatureCalcCB &cb);

    private:
        enum TaskType_e {
            TT_SyncCalc,
            TT_SnapFaceCalc,
            TT_Count
        };

        struct CalcTask : Task {
            CalcTask(TaskType_e t) : TType(t) {}

            TaskType_e TType;
        };

        struct SyncCalcTask : CalcTask {
            SyncCalcTask() : CalcTask(TT_SyncCalc) {}

            CalcReqInfo *pReq;
            int Index;
        };

        struct SnapFeatureCalcTask : CalcTask {
            SnapFeatureCalcTask() : CalcTask(TT_SnapFaceCalc) {}

            SAICamSnapedInfo Info;
            AIFeatureCalcCB Cb;
        };

        int calc(const SharedCArray &img, SharedCArray &feature, RS_U32 &ftVersion);
        int processTask(Task *t);
        const char *threadName() const { return "NetCalc"; }

        int mChnId;
        int mErrCnt;
        quint32 mVersion;
        bool m_bBad;
    };

    typedef boost::shared_ptr<NetCalc> SNetCalc;

    struct CalcReqInfo {
        CalcReqInfo()
        {
            pthread_mutex_init(&locker, NULL);
            pthread_cond_init(&changed, NULL);
			pImages = NULL;
			pCalcs = NULL;
        }

        void lock() { pthread_mutex_lock(&locker); }
        void unlock() { pthread_mutex_unlock(&locker); }
        void wait() { pthread_cond_wait(&changed, &locker); }
        void notify() { pthread_cond_signal(&changed); }

        SGVector<int> results;
        SGList<ImageFeature> *pImages;
        SGList<SNetCalc> *pCalcs;
        pthread_mutex_t locker;
        pthread_cond_t changed;
    };

    FeatureCalculator();

    void checkIfNeedUpdateCalcs();
    void updateCalcs();
    void sortCalcs(SGList<SNetCalc> &calcs);
    SGList<SNetCalc> validateCalcs(bool bSortResult = true);
    int calcFeatureByLocal(ImageFeature &fInfo);
    int calcFeatureByLocal(const SAICamSnapedInfo &info);
    int calcFeatureByLocal(const SACSCamSnapedInfo &info);

    static int judgeImgValide(const SharedCArray &vtImage);
    static bool getJpgImageSize(const char *pcImage, int iLen, int &iWidth, int &iHeight);
    static void releaseCalc(NetCalc *c) { ApiSessionManage::instanc()->AddMsgTask(c); }

    SGList<SNetCalc> mCalcs;
    pthread_rwlock_t mCalcLocker;
    quint32 mLocalFaceVersion;
    quint32 mDelayCheckCnt;
    bool m_bNeedUpdateCalcs;

    static FeatureCalculator *m_pSelf;
};
#endif

#endif // FEATURECALCULATOR_H
