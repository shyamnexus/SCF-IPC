#ifndef AIFILEMANAGER_H
#define AIFILEMANAGER_H

#ifdef _SUPPORT_INT_V3_
#include <sgbitarray.h>
#include <sglist.h>
#include <sgmap.h>
#include "aitools.h"

struct SnapedFaceResult {
    SGList<SAISnapedFaceInfo> Faces;
    RS_S32 TotalCount;
};

struct SnapedObjResult {
    SGList<SAISnapedObjInfo> Objects;
    RS_S32 TotalCount;
};

class MainThread;
class AIDBEngine;
class AIFileManager
{
public:
    static void ProcessRequest(const SGVector<char> &msg);
    static void StopSearchForUi(char *pMsgData);

	SGMap<RS_S64, RS_U32> cacheDbFacesFeature(const SGVector<qint64> &ids, FILE *fp);
	SGList<FeatureInfo> getDbFeatureFormCache(const SGMap<RS_S64, RS_U32> &ftPos, FILE *fp, 
 												const SGVector<qint64> &faceIds, int start, int count);
    AIFaceCntInfo searchDbFaces(const FaceInfo &cond);
    SGVector<qint64> matchAddedFaces(const SGVector<qint64> &grps, SGVector<AIDiskId_t> &snapFts, int similarity);
    AICount_t searchSnapedFaces(const record_time_t &start, const record_time_t &end,
                             			const SGVector<qint64> &grps, const SGBitArray &chns,
                             			const AIFaceSearchAttr &attr, SGList<FeatureInfo> &features,
                             			int similarity, bool bGetMatchedId, int sortType = ARST_Ascending);
    AICount_t searchSnapedObjects(const record_time_t &start, const record_time_t &end, const SGBitArray &chns, const SGVector<int> &types);
    AICount_t searchSnapedPlates(const record_time_t &start, const record_time_t &end,
                                			const SGVector<qint64> &grps, const SGBitArray &chns,
                                			const SGVector<SGByteArray> &platesId, int maxErrCharCnt,
                                			int sortType = ARST_Ascending);
    SGList<FaceInfo> getDbFaces(int start, int count, bool bSimpleInfo, bool bWithImage, bool bWithFeature);
    SGList<FaceInfo> getDbFaces(const SGVector<RS_S64> &ids, bool bSimpleInfo, bool bWithImage, bool bWithFeature);
    SnapedFaceResult getSnapedFaces(int start, int count, bool bWithFaceImg, bool bWithBodyImg, bool bWithBgImg, bool bWithFeature, bool bSortForTime = true);
    SGList<SAISnapedFaceInfo> getSnapedFaces(const SGVector<AIDiskId_t> &ids, bool bWithFaceImg, bool bWithBodyImg, bool bWithBgImg, bool bWithFeature);
    SGVector<AIFeatureID> getSnapedFeaturesId(int start, int count);
    SnapedObjResult getSnapedObjects(int start, int count, bool bWithObjImg, bool bWithBgImg);
    SGList<SAISnapedObjInfo> getSnapedObjects(const SGVector<AIDiskId_t> &ids, bool bWithObjImg, bool bWithBgImg);
    qint64 searchLog(const AILogSearchReq &req);
	AIFaceReportInfo searchFaceReport(const AISnapSearchReq &req);
    SGList<AILogInfo> getLogs(int start, int count);
    SGVector<int> getLogOverview(const SGVector<qint64> &startSecs, const SGBitArray &chns, quint32 typeFlags);
    SGVector<AIFilterInfo> filterSnapedFaces(const AIFeatureID &filter, const SGVector<AIFeatureID> &ftIdxs, quint32 intervalSecs, quint32 similarity);

    void stopSearch();
    void releaseCache();
    int cacheSize();

    AIFileManager();

private:
	struct FaceFtHeader {
        RS_U64 FaceId;
        RS_U32 FtBytes;
        RS_U32 Unuse;
    };
    
    class SnapSearchCache
    {
    public:
        SnapSearchCache()
        { 
            m_bSortForTime = 1;
        }
        
        void reserve(int cnt)
		{
			mIds.reserve(cnt);
			mPos.reserve(cnt);
			mMatchedFaces.reserve(cnt);
			mSimilarities.reserve(cnt);
		}

        void clear()
        {
            mIds.clear();
            mPos.clear();
            mMatchedFaces.clear();
            mSimilarities.clear();
            m_bSortForTime = 1;
        }

        void append(const AIDiskId_t &id, RS_S64 matchedFace = -1,
                    float similarity = -1, RS_U32 sTime = 0)
        {
            mIds.append(id);
            mPos.append(sTime > 0 ? sTime : mIds.size() - 1);
            mMatchedFaces.append(matchedFace >= 0 ? matchedFace : 0);
            mSimilarities.append((similarity >= 0 && matchedFace >= 0) ? similarity : -1);
        }

        int size() const
        { return mIds.size(); }

        const AIDiskId_t &id(int idx) const
        { return mIds[idx]; }

        const SGVector<AIDiskId_t> &ids() const
        { return mIds; }

        RS_S64 matchedFace(int idx) const
        { return mSimilarities[idx] >= 0 ? mMatchedFaces[idx] : -1LL; }

        float similarity(int idx) const
        { return mSimilarities[idx]; }

        void sortByType(bool bSortForTime);

    private:
        SGVector<AIDiskId_t> mIds;
        SGVector<RS_U32> mPos;
        SGVector<RS_U32> mMatchedFaces;
        SGVector<float> mSimilarities;

        bool m_bSortForTime;
    };

    class ObjectSearchCache
    {
    public:
        ObjectSearchCache()
            : m_bMatched(false)
        { }

        void setMatched(bool yes)
        {
            m_bMatched = yes;
        }

        void clear()
        {
            mIds.clear();
            mMatchedIds.clear();
            m_bMatched = false;
        }

        void append(const AIDiskId_t &id, const SGByteArray &matchedId = SGByteArray())
        {
            mIds.append(id);
            mMatchedIds.append(matchedId);
        }

        int size() const
        { return mIds.size(); }

        bool matched() const
        { return m_bMatched; }

        const SGVector<AIDiskId_t> &ids() const
        { return mIds; }

        SGByteArray matchedId(int idx) const
        { return mMatchedIds[idx]; }

    private:
        SGVector<AIDiskId_t> mIds;
        SGVector<SGByteArray> mMatchedIds;
        bool m_bMatched;
    };

    void searchSnapedFaces(const SGVector<char> &msg);
    float featureCompare(const FeatureInfo &info, const SharedCArray &feature, RS_U32 ftVersion);
    float featureCompare(const SnapedFeatureInfo &info, const SharedCArray &feature, RS_U32 ftVersion);

    static AIFileManager *selector();
    static AIFileManager *playback();

    FaceInfo mDBSearchCond;
    AILogSearchReq mLogSearchCond;
    AISnapSearchReq mSnapFaceReq;
    SnapSearchCache mSearchCache;
    ObjectSearchCache mObjIdCaches;
    MainThread *m_pMt;
    AIDBEngine *m_pDb;
    bool m_bNeedStop;

    static AIFileManager *m_pSelector;
    static AIFileManager *m_pPlayback;
};
#endif
#endif // AIFILEMANAGER_H

