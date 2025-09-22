#ifndef HUMANFACEMANAGER_H
#define HUMANFACEMANAGER_H

#ifdef _SUPPORT_INT_V3_
#include "sgvector.h"
#include "sglist.h"
#include "sgmap.h"
#include "taskqueue.h"
#include "aitools.h"
#include "sgbitarray.h"
#include "softtimer.h"

class FaceAlarmManager : public TaskQueue
{
public:
    static void Init();

    static void AddFaces(const SGList<SAICamSnapedInfo> &faces, bool bCalcFeature = false)
    {
        if (m_pSelf)
            m_pSelf->_addFaces(faces, bCalcFeature);
    }

    static void AddFace(const SAICamSnapedInfo &face, bool bCalcFeature = false)
    {
        if (m_pSelf)
            m_pSelf->_addFace(face, bCalcFeature);
    }

    static RS_FLOAT FaceRecogComPare(RS_FLOAT *pfFeatA, RS_U32 u32LensA, RS_FLOAT *pfFeatB, RS_U32 u32LensB)
    {
        return m_pSelf ? m_pSelf->_FaceRecogComPare(pfFeatA, u32LensA, pfFeatB, u32LensB) : 0;
    }

    static void reloadGroupInfo();
    static void checkFaceModel();
    static void reconfigFaceModel();

private:
    FaceAlarmManager();

    struct IdentifyFace
    {
        ~IdentifyFace()
        {
            for (int i = 0; i < ExtFaces.size(); i++)
                delete ExtFaces[i];
        }

        RS_S64 Id;
        RS_U32 FtVersion;
        SGByteArray MD5;
        SharedCArray Feature;
        SGVector<IdentifyFace *> ExtFaces;
    };

    struct AIAlarmGroup
    {
    	AIAlarmGroup():FaceId(-1), Similarity(0)
    	{}
		
        ~AIAlarmGroup()
        {
            for (int i = 0; i < Faces.size(); i++)
                delete Faces[i];
        }

        RS_S64 FaceId;     
        float Similarity;  
        SGByteArray MD5;   
        SGVector<IdentifyFace *> Faces;
        SharedDLGroup GrpCfg;
    };

    struct TaskInfo : public Task
    {
        TaskInfo() : bWithAlarmGrp(false), bNeedCalcFeature(false)
		{}

        AIAlarmGroup alarmGrp;
        SAICamSnapedInfo Face;
        bool bWithAlarmGrp;
        bool bNeedCalcFeature;
    };

    void loadGroupInfo();
    void processFaceReport(const SAICamSnapedInfo &faceInfo, const AIAlarmGroup &grpInfo);
    void processFaceReport(const SAICamSnapedInfo &faceInfo);
    void processFRAlarm(const SAICamSnapedInfo &faceInfo, const AIAlarmGroup &GrpInfo);
    void processFAATAlarm(const SAICamSnapedInfo &info);
    void _addFaces(const SGList<SAICamSnapedInfo> &faces, bool bCalcFeature);
    void _addFace(const SAICamSnapedInfo &face, bool bCalcFeature);
    float matching(const SharedCArray &f1, const SharedCArray &f2);
    void saveFace(const SAISnapCache &fCache);
    void copyIfValid(const AIFaceAttr &from, AIFaceAttr &to);
    void sendEmail(const AlarmFaceInfo &fc, const SharedDLGroup &grpCfg, const record_time_t &tim);
	void push(const AlarmFaceInfo &fc, const SharedDLGroup &grpCfg, const record_time_t &tim);
    void validateCaches();
    RS_FLOAT _FaceRecogComPare(RS_FLOAT *pfFeatA, RS_U32 u32LensA, RS_FLOAT *pfFeatB, RS_U32 u32LensB);
    inline RS_U64 keyOf(const SAICamSnapedInfo &info) const
    {
        return (RS_U64(info->Chn) << 32) | info->Id;
    }

    int processTask(Task *t);
    void taskDroped(Task *t);
    const char *threadName() const { return "FaceAlarmManager"; }
	bool alreadyMatched(RS_U64 faceId);

    pthread_rwlock_t mDataLocker;
    SGVector<AIAlarmGroup *> mGroups;
    SGMap<RS_U64, SAISnapCache> mFaces;
    SGMap<RS_U64, RS_U64> mFaceEndSecs;
	SGMap<RS_U64, RS_U64> mMatchedFaces;
    SharedTimer mCacheCheckTimer;
    bool m_bReloadLater;

    static FaceAlarmManager *m_pSelf;
};
#endif

#endif // HUMANFACEMANAGER_H
