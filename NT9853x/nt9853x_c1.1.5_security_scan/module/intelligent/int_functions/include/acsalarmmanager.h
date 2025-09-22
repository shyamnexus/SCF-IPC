#ifndef ACSALARMMANAGER_H
#define ACSALARMMANAGER_H


#ifdef _SUPPORT_INT_V3_
#include "sgvector.h"
#include "sglist.h"
#include "sgmap.h"
#include "taskqueue.h"
#include "aitools.h"
#include "softtimer.h"


class ACSAlarmManager : public TaskQueue
{
public:
    static void Init();

    static void addFace(const SACSCamSnapedInfo &face, bool bCalcFeature = false)
    { if (m_pSelf) m_pSelf->_addFace(face, bCalcFeature); }

    static void addCard(const SGByteArray &cid)
    { if (m_pSelf) m_pSelf->_addCard(cid); }

    static void addQRCode(const SGByteArray &code)
    { if (m_pSelf) m_pSelf->_addQRCode(code); }

    static void reloadAcsUserInfo();

private:
    ACSAlarmManager();

    struct TaskInfo : public Task {
        TaskInfo() : bNeedCalcFeature(false) { }

        SACSCamSnapedInfo Info;
        bool bNeedCalcFeature;
    };

    void loadAcsUserInfo();
    void _addFace(const SACSCamSnapedInfo &face, bool bCalcFeature);
    void _addCard(const SGByteArray &cid);
    void _addQRCode(const SGByteArray &code);
    void copyIfNeeded(const SACSCamSnapedInfo &from, SACSCamSnapedInfo &to);
    void copyIfNeeded(const record_time_t &from, record_time_t &to, bool bCopyMin);
    void saveSnapUser(const SACSSnapCache &fCache);
    void authenticate(const SACSSnapCache &fCache);
    void push(const AlarmAcsUserInfo &fc);
    void clearFaceCache();
    SGByteArray uuidOfQRcode(const SGByteArray &qs);

    int processTask(Task *t);
    void taskDroped(Task *t);
    const char *threadName() const { return "ACSAlarmManager"; }
    bool alreadyMatched(RS_U64 faceId);

    pthread_rwlock_t mDataLocker;
    SGVector<AIShortFeature> mSFeatures;
    SGVector<uint64_t> mUserIds;
    SGVector<uchar> mSFtValid;
    SACSSnapCache mFaceCache;
    SACSSnapCache mCardCache;
    SACSSnapCache mQRCodeCache;
    bool m_bReloadUsersLater;

    static ACSAlarmManager *m_pSelf;
};
#endif

#endif // ACSALARMMANAGER_H
