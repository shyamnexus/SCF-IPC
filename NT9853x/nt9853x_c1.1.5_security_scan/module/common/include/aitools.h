#ifndef AITOOLS_H
#define AITOOLS_H

#include <boost/shared_ptr.hpp>
#include <hl/json.h>
#include "sgbytearray.h"
#include "sgbitarray.h"
#include "sgdatetime.h"
#include "sglist.h"
#include "rfs.h"
#include "commondef.h"
#include "bitoperation.h"
#include "aitypes.h"
#include "sharedvector.h"
#include "rs_securec.h"

#define NULL_AI_MODEL_VERSION 0xffffffff

enum FaceExpression_e
{
    FE_Expressionless,
    FE_Smile,
    FE_Laugh,
    FE_Max
};

enum GlassType_e
{
    GT_None,
    GT_Sunglasses,
    GT_NormalGlasses,
    GT_Max
};

enum Gender_e
{
    GD_Female,
    GD_Male,
    GD_Unknown,
    GD_Max
};

enum MouthMask_e
{
    MM_None,
    MM_MaskExist,
    MM_Max
};

enum HumanRace_e
{
    HR_Yellow,
    HR_White,
    HR_Black,
    HR_Arab,
    HR_RaceMax
};

enum ACSUserRole_e
{
    ACSUR_Admin,
    ACSUR_Normal,
    ACSUR_Visitor,
    ACSUR_Blocklist,
    ACSUR_Custom,
    ACSUR_MaxRoleCnt
};

enum ACSAuthType_e
{
    ACSAT_Face = 0x1,
    ACSAT_Card = 0x2,
    ACSAT_QRCode = 0x4,
    ACSAT_FullAuth = 0xff
};

enum ACSCardType_e {
    ACSCT_NormalCard = 0,
    ACSCT_PatrolCard = 1,
    ACSCT_DuressCard = 2,
    ACSCT_SuperCard = 3,
    ACSCT_DisabilityCard = 4,
    ACSCT_CardMax
};

enum ACSPhotoState_e {
    ACSPS_NoPhoto = 0,
    ACSPS_HasPoto = 1,
    ACSPS_StateMax
};

enum ACSCardState_e {
    ACSCS_NoCard = 0,
    ACSCS_HasCard = 1,
    ACSCS_StateMax
};

enum FaceAttrAlarmType_e
{
    FAAT_Close,
    FAAT_NoMask,
    FAAT_WearMask,
    FAAT_Max
};

struct AIFaceAttr
{
    AIFaceAttr() : Gender(-1), Age(-1), Expression(-1), Beauty(-1), Race(-1),
                   GlassType(-1), MouthMask(-1)
    {
    }

    int8_t Gender;
    int8_t Age;
    int8_t Expression;
    int8_t Beauty;
    int8_t Race;
    int8_t GlassType;
    int8_t MouthMask;
};

struct FaceInfo
{
    RS_S64 Id;
    RS_S64 GrpId;
    RS_U32 ModifyCnt;
    SGByteArray Name;
    SGByteArray Country;
    SGByteArray Nation;
    SGByteArray NativePos;
    SGByteArray IdCode;
    SGByteArray Occupaiton;
    SGByteArray Phone;
    SGByteArray Email;
    SGByteArray Domicile;
    SGByteArray Remark;
    SGByteArray MD5;
    SGVector<char> EnableChnAlarm;
    SharedCArray Image;    
    SharedCArray Feature;  
    RS_U32 FtVersion;      
    RS_U8 Sex;
    RS_U8 Age;
    RS_U8 unuse[6];
};

struct AlarmFaceInfo : FaceInfo
{
    RS_U64 StartTime;
    RS_U64 EndTime;
    AIFaceAttr SnapFaceAttr;
    SharedCArray SnapFaceImg;  
    SharedCArray SnapBodyImg;  
    SharedCArray SnapBgImg;    
    SharedCArray SnapFeature;  
    RS_U32 SnapFtVersion;      
    RS_U32 SnapId;
    RS_S32 AppearCnt;
    float Similarity;
    RS_U8 SnapChn;
    RS_U8 SnapScore;
    RS_U8 unuse1[6];
    RS_U32 SnapBgImgWidth;
    RS_U32 SnapBgImgHeight;
    std::vector<char> vImageInfo;
};

typedef std::shared_ptr<AlarmFaceInfo> AIAlarmFaceInfo;

struct ACSCardInfo
{
    ACSCardInfo() : Id(-1), UserId(-1), Type(0) { }

    int64_t Id;
    int64_t UserId;
    SGByteArray CardId;
    uint8_t Type;
};

struct ACSUserInfo
{
    ACSUserInfo()
        : Id(-1), ValidSdt(0), ValidEdt(0), FtVersion(NULL_AI_MODEL_VERSION),
          AuthFlags(0x0), ValidCount(-1), Gender(0), Role(0), SchedId(-1),
          Notify(0)
    { }

    int64_t Id;                  
    uint64_t ValidSdt;           
    uint64_t ValidEdt;           
    SGByteArray Uuid;            
    SGByteArray Name;            
    SGByteArray Floor;           
    SGByteArray Room;            
    SGByteArray QRCode;          
    SharedCArray SFeature;       
    SharedCArray Feature;        
    SharedCArray Photo;          
    SGList<ACSCardInfo> Cards;   
    uint32_t FtVersion;          
    uint16_t AuthFlags;          
    int16_t ValidCount;          
    uint8_t Gender;              
    uint8_t Role;                
    int8_t SchedId;              
    uint8_t Notify;              
};

struct AlarmAcsUserInfo : ACSUserInfo
{
    AlarmAcsUserInfo()
        : ACSUserInfo(), StartTime(0), EndTime(0), SnapFtVersion(NULL_AI_MODEL_VERSION),
          SnapId(0), Similarity(-1)
    { }

    RS_U64 StartTime;
    RS_U64 EndTime;
    SharedCArray SnapFaceImg;       
    SharedCArray SnapBgImg;         
    SharedCArray SnapFeature;       
    SharedCArray SnapSFeature;      
    RS_U32 SnapFtVersion;           
    RS_U32 SnapId;
    float Similarity;
};

struct PlateInfo
{
    SGByteArray Id;
    SGByteArray CarBrand;
    SGByteArray CarType;
    SGByteArray Owner;
    SGByteArray IdCode;
    SGByteArray Occupation;
    SGByteArray Phone;
    SGByteArray Domicile;
    SGByteArray Remark;
    SGVector<char> EnableChnAlarm;
    SharedCArray AudioFiles;
    SharedCArray AudioChns;
    SharedCArray AudioSchedule;
    RS_U32 GrpId;
    RS_U8 PlateColor;
    RS_U8 Sex;
};

struct AlarmPlateInfo : PlateInfo
{
    RS_U64 StartTime;
    RS_U64 EndTime;
    SGByteArray SnapId;
    SharedCArray PlateImg;
    SharedCArray BgImg;
    RS_U8 SnapChn;
    RS_U32 SnapBgImgWidth;
    RS_U32 SnapBgImgHeight;
    std::vector<char> vImageInfo;
};

typedef std::shared_ptr<AlarmPlateInfo> AIAlarmPlateInfo;

typedef struct
{
    RS_U8 StartHour;
    RS_U8 StartMinute;
    RS_U8 StartSecond;
    RS_U8 rev1;
    RS_U8 EndHour;
    RS_U8 EndMinute;
    RS_U8 EndSecond;
    RS_U8 rev2;
} VoicePromptsTm_t;

typedef struct
{
    bool _enable;
    int _start_time;
    int _end_time;
    int _weekday;
} ScheduleGroupData_t;

struct DLGroupConfig
{
    qint64 Id;                                         
    RS_S8 Name[128];                                   
    RS_U8 Policy;                                      
    RS_U8 DetectType;                                  
    RS_U8 Similarity;                                  
    RS_U8 bCanDel;                                     
    RS_U8 GrpSwitch;                                   
    RS_U8 AlarmSwitch;                                 
    RS_U8 ChnSwitch;                                   
    RS_U8 AlarmOutEnable;                              
    RS_U8 AlarmOutLink[MAX_CHN_NUM];                   
    RS_U8 AlarmOutTime[MAX_CHN_NUM];                   
    RS_U8 SendEmail;                                   
    RS_U8 UploadToFtp;                                 
    RS_U8 UploadToCloud;                               
    ScheduleGroupData_t AlarmSchedule[MAX_CHN_NUM][8]; 
};

typedef std::shared_ptr<DLGroupConfig> SharedDLGroup;

struct ExtraFaceInfo
{
    RS_S64 Id;
    RS_S64 FaceId;
    SharedCArray Image;
    SharedCArray Feature;
    RS_U32 FtVersion;
    RS_U32 unuse;
};

struct SnapedFaceInfo
{
    RS_S64 MatchedId;
    RS_U64 StartTime;
    RS_U64 EndTime;
    SGByteArray MatchedMD5;
    SharedCArray FaceImg;
    SharedCArray BodyImg;
    SharedCArray BgImg;
    SharedCArray Feature;
    float Similarity;
    AIDiskId_t Id;
    RS_U32 SnapId;
    RS_U32 FtVersion;
    RS_U8 Chn;
    RS_U8 Score;
    int8_t Gender;
    int8_t Age;
    int8_t Expression;
    int8_t Beauty;
    int8_t Race;
    int8_t GlassType;
    int8_t MouthMask;
};

typedef boost::shared_ptr<SnapedFaceInfo> SAISnapedFaceInfo;


struct SnapedAcsInfo
{
    RS_S64 UserId;
    RS_U64 StartTime;
    RS_U64 EndTime;
    SGByteArray CardId;
    SGByteArray QRCode;
    SharedCArray FaceImg;
    SharedCArray BodyImg;
    SharedCArray BgImg;
    SharedCArray Feature;
    SharedCArray SFeature;
    float Similarity;
    AIDiskId_t Id;
    RS_U32 SnapId;
    RS_U32 AuthFlags;
    RS_U32 EventType;
    RS_U32 FtVersion;
};

typedef std::shared_ptr<SnapedAcsInfo> SAISnapedAcsInfo;

struct FeatureInfo
{
    RS_S64 Id;
    RS_U32 FtVersion;
    SGByteArray MD5;
    SharedCArray Feature;
    SharedCArray SFeature;
    SGList<FeatureInfo> ExtraInfo;
};

struct ExtFeatureInfo
{
    RS_S64 FaceId;
    RS_U32 ExtId;
    RS_U32 FtVersion;
    SharedCArray Feature;
    RS_U8 bIsExtra;
    char unuse[3];
};

struct SnapedFeatureInfo
{
    AIDiskId_t Id;
    SharedCArray Feature;
    RS_U32 FtVersion;
};

struct SnapedObjInfo
{
    SnapedObjInfo() : StartTime(0), EndTime(0), GrpId(0xffffffff), Id(AIDiskId_t::null),
                      Chn(0), Type(0), SnapBgImgWidth(0), SnapBgImgHeight(0)
    {
    }

    RS_U64 StartTime;
    RS_U64 EndTime;
    AIDiskId_t Id;
    RS_U32 GrpId;
    RS_U32 SnapId;
    quint8 Chn;
    quint8 Type;
    SharedCArray ObjImg;
    SharedCArray BgImg;
    SGByteArray Plate;
    SGByteArray MatchedPlate;
    RS_U32 SnapBgImgWidth;
    RS_U32 SnapBgImgHeight;
    std::vector<char> vImageInfo;
};

typedef std::shared_ptr<SnapedObjInfo> SAISnapedObjInfo;

struct AcsDBSearchReq {
    SGByteArray Uuid;     
    SGByteArray Name;     
    SGByteArray CardId;   
    SGByteArray Floor;    
    SGByteArray Room;     
    uint8_t RoleFlags;    
    int8_t Gender;        
    int8_t PhotoState;    
    int8_t CardState;     
};


enum AICamPicType
{
    ACPT_Face = 0,
    ACPT_HumanBody = 1,
    ACPT_Vehicle = 2,
    ACPT_PIDHumanBody = 3,
    ACPT_PIDVehicle = 4,
    ACPT_LCDHumanBody = 5,
    ACPT_LCDVehicle = 6,
    ACPT_NonVehicle = 7,
    ACPT_PIDNonVehicle = 8,
    ACPT_LCDNonVehicle = 9,
    ACPT_LicensePlate = 10,
    ACPT_IntrusionHumanBody = 11,
    ACPT_IntrusionVehicle = 12,
    ACPT_IntrusionNonVehicle = 13,
    ACPT_RegionEntranceHumanBody = 14,
    ACPT_RegionEntranceVehicle = 15,
    ACPT_RegionEntranceNonVehicle = 16,
    ACPT_RegionExitingHumanBody = 17,
    ACPT_RegionExitingVehicle = 18,
    ACPT_RegionExitingNonVehicle = 19,
    ACPT_MULTITYPE = 23, 
    ACPT_Count
};

enum AIFunctionType
{
    ACPT_AI = 0,
    ACPT_AIPID = 1,
    ACPT_AILCD = 2,
    ACPT_AIPD = 3,
    ACPT_AIIntrusion = 4,
    ACPT_AIRegionEntrance = 5,
    ACPT_AIRegionExiting = 6,
    ACPT_AIMULTITYPE = 7,
    ACPT_AICount
};

enum FeatureCalcState
{
    FCS_CalcFailed = -1,
    FCS_NeedCalc = 0,
    FCS_Success = 1,
    FCS_NoFeature = 2,
    FCS_Calculating = 3,
    FCS_CalcFormat = 4,
    FCS_CalcRes = 5,
    FCS_CalcMem = 6
};

enum AIResultSortType
{
    ARST_Ascending,
    ARST_Descending,
    ARST_None,
    ARST_Max
};

enum AIPlateColor_e
{
    APC_Blue,
    APC_Green,
    APC_Yellow,
    APC_Black,
    APC_White,
    APC_Other,
    APC_Max
};

enum ACSEventType_e {
    ACSET_UnknownEvent,
    ACSET_DoorLocked,
    ACSET_DoorUnlocked,
    ACSET_RemainingOpenStarted,
    ACSET_RemainingOpenEnded,
    ACSET_RemainingCloseStarted,
    ACSET_RemainingCloseEnded,
    ACSET_FaceAuthPassed,
    ACSET_FaceAuthFailed,
    ACSET_CardNotFound,
    ACSET_CardAuthFailed,
    ACSET_CardAuthPassed,
    ACSET_FaceCardAuthPassed,
    ACSET_FaceCardAuthFailed,
    ACSET_QRCodeAuthPassed,
    ACSET_QRCodeAuthFailed,
    ACSET_DevTampered,
    ACSET_DevTamperingRecovered,
    ACSET_EventTypeCount
};

struct AICamSnapedInfo
{
    AICamSnapedInfo() : Chn(-1), Id(0), FtVersion(NULL_AI_MODEL_VERSION),
                        bDisappear(false), Score(0), PicType(0), BgImgWidth(0), BgImgHeight(0)
    {
        rs_memset_s(&StartTime, sizeof(record_time_t), 0, sizeof(record_time_t));
        rs_memset_s(&EndTime, sizeof(record_time_t), 0, sizeof(record_time_t));
		rs_memset_s(unuse, sizeof(unuse), 0, sizeof(unuse));
    }

    record_time_t StartTime;
    record_time_t EndTime;
    AIFaceAttr FaceAttr; 
    RS_S32 Chn;
    RS_U32 Id;
    RS_U32 FtVersion;
    SharedCArray FaceImg;
    SharedCArray BodyImg;
    SharedCArray CarImg;
    SharedCArray PlateImg;
    SharedCArray BgImg;
    SharedCArray Feature;
    SharedCArray SFeature;
    uint8_t bDisappear;
    uint8_t Score;
    uint8_t PicType;
    uint8_t unuse[5];
    RS_U32 BgImgWidth;
    RS_U32 BgImgHeight;
    std::vector<char> vImageInfo;
};

typedef boost::shared_ptr<AICamSnapedInfo> SAICamSnapedInfo;

struct AILogInfo
{
    RS_S64 Grp;
    RS_U64 Time;
    RS_U32 Chn;
    RS_U8 Type;
};

struct AISnapCache
{
    AISnapCache() : LastTime(0), Id(-1) {}

    SAICamSnapedInfo SInfo;
    SharedDLGroup Grp;
    RS_U64 LastTime;
    RS_S64 Id;
    SGByteArray UUId;
};

typedef std::shared_ptr<AISnapCache> SAISnapCache;

struct ACSCamSnapedInfo
{
    ACSCamSnapedInfo() : Id(0), FtVersion(NULL_AI_MODEL_VERSION)
    {
        rs_memset_s(&StartTime, sizeof(record_time_t), 0, sizeof(record_time_t));
        rs_memset_s(&EndTime, sizeof(record_time_t), 0, sizeof(record_time_t));
    }

    record_time_t StartTime;
    record_time_t EndTime;
    RS_U32 Id;
    RS_U32 FtVersion;
    SGByteArray CardId;
    SGByteArray QRCode;
    SharedCArray FaceImg;
    SharedCArray BgImg;
    SharedCArray Feature;
    SharedCArray SFeature;
};

typedef std::shared_ptr<ACSCamSnapedInfo> SACSCamSnapedInfo;

struct ACSSnapCache
{
    ACSSnapCache()
        : Id(-1), AuthFlags(0x0), AuthedTypes(0x0), Similarity(0),
          bMatched(false), bAuthPassed(false)
    { }

    SACSCamSnapedInfo SInfo;
    int64_t Id;
    uint32_t AuthFlags;
    uint32_t AuthedTypes;
    float Similarity;
    bool bMatched;
    bool bAuthPassed;
};

typedef std::shared_ptr<ACSSnapCache> SACSSnapCache;


struct AIShortFeature {
    AIShortFeature() { }
    AIShortFeature(const SharedCArray &sft)
    {
        if (sft.size() == 68)
            memcpy(buf, sft.constData(), sizeof(buf));
        else
            memset(buf, 0, sizeof(buf));
    }

    inline int size() const { return sizeof(buf); }

    char buf[68];
};

struct AI_LOG_INFO_HEAD
{
    RS_U32 InfoCount;
    AILogInfo Info[1];
};

struct AILogSearchReq
{
    quint64 StartTime;
    quint64 EndTime;
    SGBitArray ChnFlags;
    SGVector<qint64> Groups;
    quint8 Type;
};

struct AISnapSearchReq
{
    AISnapSearchReq()
        : StartTime(0), EndTime(0), SortType(0), bGetMatchedId(true)
    {
        rs_memset_s(&FaceAttr, sizeof(FaceAttr), 0, sizeof(FaceAttr));
    }

    quint64 StartTime;
    quint64 EndTime;
    SGBitArray ChnFlags;
    SGVector<qint64> FaceIds;
    SGVector<qint64> Groups;
    AIFaceSearchAttr FaceAttr;
    RS_U8 SortType;  
    RS_U8 bGetMatchedId;
};

struct ACSSnapSearchReq
{
    ACSSnapSearchReq()
        : StartTime(0), EndTime(0), SortType(0), bGetMatchedId(true)
    { }

    uint64_t StartTime;
    uint64_t EndTime;
    SGVector<int64_t> UserIds;
    RS_U8 SortType;  
    RS_U8 bGetMatchedId;
};


struct AIObjSearchReq
{
    AIObjSearchReq() : StartTime(0), EndTime(0), SortType(0) {}

    quint64 StartTime;
    quint64 EndTime;
    SGBitArray ChnFlags;
    SGVector<int> Types;
    SGVector<qint64> Groups;
    RS_U8 SortType;  
};

struct AIDBInfo
{
    quint64 SizeInBytes;
    SGByteArray MD5;
};

struct AIFaceCntInfo
{
    AIFaceCntInfo() : FaceInfoCnt(0), ExtraFaceCnt(0) {}

    quint32 FaceInfoCnt;
    quint32 ExtraFaceCnt;
};

struct AICount_t
{
    AICount_t() : SearchedCnt(0), UsedCnt(0), ResultCnt(0) {}
    AICount_t(int searchedCnt, int usedCnt, int resultCnt)
        : SearchedCnt(searchedCnt), UsedCnt(usedCnt), ResultCnt(resultCnt)
    {
    }

    RS_S32 SearchedCnt;
    RS_S32 UsedCnt;
    RS_S32 ResultCnt;
};

struct MCS_FEATURE_LIST_S {
    uint32_t featureLen;    
    uint32_t featureCount;  
    uint8_t *feature;       
    uint8_t *featureValid;  
    uint64_t *featureIndex; 
};

struct MCS_SEARCH_RESULT_S {
    uint64_t uiPrivateVar; 
    float ftConfidence;    
    uint32_t uiRsv;        
};

namespace AiTools
{
    char *convert(const SGByteArray &s, char *pBufStart, char *pBufCurPos, DATA_INFO_S &info);
    char *convert(const SharedCArray &dat, char *pBufStart, char *pBufCurPos, DATA_INFO_S &info);
    void convert(const DATA_INFO_S &info, char *pBuf, SharedCArray &dat);
    void convert(const DATA_INFO_S &info, char *pBuf, SGByteArray &s);
    void convert(const output_event_t &evt, event_detail &detail);
    void convert(const event_detail &detail, output_event_t &evt);
    inline bool isValidModelVersion(quint32 version)
    {
        return version != NULL_AI_MODEL_VERSION;
    }

    ////////////////////////////////////////////////////////////////////////////////
    class Document : public hl::json::document
    {
    public:
        void addMember(rapidjson::Value &v, const char *key, SharedCArray &s);
        void pushBack(rapidjson::Value &array, SharedCArray &s);
        void cache(const FaceInfo &face) { mFaces.append(face); }
        void cache(const AIAlarmFaceInfo &face) { mAlarmFaces.append(face); }
        void cache(const AIAlarmPlateInfo &plate) { mAlarmPlates.append(plate); }
        void cache(const SAISnapedFaceInfo &face) { mSFaces.append(face); }
        void cache(const SAISnapedObjInfo &obj) { mSObjs.append(obj); }
        void cache(SGList<FaceInfo> &faces) { mFaces = faces; }
        void cache(SGList<AIAlarmFaceInfo> &faces) { mAlarmFaces = faces; }
        void cache(SGList<ExtraFaceInfo> &faces) { mEFaces = faces; }
        void cache(SGList<SAISnapedFaceInfo> &faces) { mSFaces = faces; }
        void cache(SGList<SAISnapedObjInfo> &objs) { mSObjs = objs; }
        void cache(SGVector<SharedDLGroup> &grps) { mGroups = grps; }
        void cache(const SGVector<SGByteArray> &bas) { mByteArrays = bas; }
        void cache(const SGList<PlateInfo> &plates) { mPlates = plates; }
        void cache(const ACSUserInfo  &User) { mUsers.append(User); }
		void cache(SGList<ACSUserInfo> &Users) { mUsers = Users; }

    private:
        SGList<SharedCArray> mSCache;
        SGList<FaceInfo> mFaces;
        SGList<ExtraFaceInfo> mEFaces;
        SGList<AIAlarmFaceInfo> mAlarmFaces;
        SGList<AIAlarmPlateInfo> mAlarmPlates;
        SGList<SAISnapedFaceInfo> mSFaces;
        SGList<SAISnapedObjInfo> mSObjs;
        SGVector<SharedDLGroup> mGroups;
        SGList<PlateInfo> mPlates;
        SGList<ACSUserInfo> mUsers;
        SGVector<SGByteArray> mByteArrays;
    };

    typedef boost::shared_ptr<Document> SDocument;

    ////////////////////////////////////////////////////////////////////////////////

    SharedCArray base64Encode(const void *dat, int bytes);
    void base64Decode(SharedCArray &buf, const char *s, int size = -1);

    const char *toCStr(const SGByteArray &s);
    void toByteArray(const rapidjson::Value &fm, const char *key, SGByteArray &s);
    void toByteArray(const rapidjson::Value &fm, SGByteArray &s);
    RS_S64 toInt64(const rapidjson::Value &pv, const char *key, RS_S64 defVal);
    RS_U64 toUInt64(const rapidjson::Value &pv, const char *key, RS_U64 defVal);
    RS_U32 toUInt(const rapidjson::Value &pv, const char *key, RS_U32 defVal);
    RS_S32 toInt(const rapidjson::Value &pv, const char *key, RS_S32 defVal);
    float toFloat(const rapidjson::Value &pv, const char *key, float defVal);
    bool toBool(const rapidjson::Value &pv, const char *key, bool defVal);
    record_time_t toRecTime(const rapidjson::Value &pv, const char *key = NULL);
    DateTime_t toRsTime(const rapidjson::Value &pv, const char *key);
    bool toDiskId(AIDiskId_t &id, const rapidjson::Value &v);
    bool toFeatureID(AIFeatureID &id, const rapidjson::Value &v);

    void toJson(Document &doc, rapidjson::Value &pn, const FaceInfo &fc,
                bool bSimpleInfo = false, bool bGetMd5 = false);
    void toJson(Document &doc, rapidjson::Value &pn, const SGList<FaceInfo> &fcs,
                bool bSimpleInfo = false, bool bGetMd5 = false);
    void toJson(Document &doc, rapidjson::Value &fa, const AlarmFaceInfo &fc,
                bool bSimpleInfo = false, bool bGetMd5 = false);

    void toJson(Document &doc, rapidjson::Value &pn, const ExtraFaceInfo &fc);
    void toJson(Document &doc, rapidjson::Value &pn, const SGList<ExtraFaceInfo> &fcs);

    void toJson(Document &doc, rapidjson::Value &pla, const PlateInfo &pl);
    void toJson(Document &doc, rapidjson::Value &pn, const SGList<PlateInfo> &fcs);
    void toJson(Document &doc, rapidjson::Value &pla, const AlarmPlateInfo &pl);

    void toJson(Document &doc, rapidjson::Value &pn, const SnapedFaceInfo &fc,
                bool bSimpleInfo = false, bool bNeedTime = false);
    void toJson(Document &doc, rapidjson::Value &pn, SGList<SAISnapedFaceInfo> &fcs,
                bool bSimpleInfo = false, bool bNeedTime = false);

    void toJson(Document &doc, rapidjson::Value &pn, const SnapedObjInfo &obj,
                bool bSimpleInfo = false, bool bAlarmInfo = false);
    void toJson(Document &doc, rapidjson::Value &pn, SGList<SAISnapedObjInfo> &objs,
                bool bSimpleInfo = false);

    void toJson(Document &doc, rapidjson::Value &pn, const SharedDLGroup &grp,
                bool bSimpleInfo = false);
    void toJson(Document &doc, rapidjson::Value &pn, const SGVector<SharedDLGroup> &grps,
                bool bSimpleInfo = false);
    void toJson(Document &doc, rapidjson::Value &pn, const SGList<ACSUserInfo> &acs, bool bSimpleInfo = false);
    void toJson(Document &doc, rapidjson::Value &av, const ACSUserInfo &acs, bool bSimpleInfo = false);            
    
    SGList<FaceInfo> toFaces(rapidjson::Value &fa);
    SGList<ExtraFaceInfo> toExtraFaces(rapidjson::Value &fa);
    SGVector<SharedDLGroup> toGroups(rapidjson::Value &ga);
    SGList<FeatureInfo> toFeatures(rapidjson::Value &fa);
    SGList<PlateInfo> toPlates(rapidjson::Value &pla);
    SGList<ACSUserInfo> toACS(rapidjson::Value &pla, bool &forcemodifyimage);

    SGVector<char> toRawData(const SGList<FaceInfo> &faces);
    SGVector<char> toRawData(const SGList<ExtraFaceInfo> &faces);
    SGVector<char> toRawData(const FaceInfo &face);
    SGVector<char> toRawData(const AlarmFaceInfo &face);
    SGVector<char> toRawData(const ExtraFaceInfo &face);
    SGVector<char> toRawData(const SnapedObjInfo &obj);
    SGList<FaceInfo> toFaceList(FACE_INFO_LIST_S *pInfoList);
    SGList<ExtraFaceInfo> toExtraFaceList(FACE_INFO_LIST_S *pInfoList);
    SGList<PlateInfo> toPlateList(AI_INFO_LIST_S *pInfoList);

    int toAuthFlags(unsigned short AuthFlags);
    float featureCompare(const char *feat1, int len1, const char *feat2, int len2);

    float matching(const SharedCArray &f1, const SharedCArray &f2);
    int editDistanceOf(const SGString &rs, const SGString &cs, std::vector<int> &cache);

    void time_tToRecTime(time_t secs, record_time_t &recTime);
    void msecsToRecTime(RS_U64 msecs, record_time_t &recTime);
    RS_U64 recTimeToTime_t(const record_time_t &rt);
    RS_U64 dateTimeToTime_t(const DateTime_t &rt);
    void time_tToRsTime(time_t secs, DateTime_t &rsTime);

    SharedCArray readFile(const std::string &file, quint32 maxBytes = 10 * 1024 * 1024);

    bool aesEncrypt(const void *in, const char *key, void *out, int len);
    int aesDecrypt(const void *in, const char *key, void *out, int len);

    SGByteArray md5Of(const SharedCArray &dat);
    SGByteArray md5OfFile(const char *fName);
    SGByteArray md5OfFile(FILE *fp);

    class MD5Calc
    {
    public:
        MD5Calc();
        ~MD5Calc();

        void addData(const void *dat, quint32 len);
        SGByteArray finish();

    private:
        void _init();
        void _release();

        void *d;
    };

#if defined(_SUPPORT_INT_V3_)
    SharedCArray featureOfImage(const SharedCArray imgData);

    ////////////////////////////////////////////////////////////////////////////////
    /*!
      */
    bool compareFace(const SharedCArray &sft, const SGVector<AIShortFeature> &shortFts,
                     const SGVector<uint64_t> &ids, const SGVector<uchar> &sftValidStates,
                     SGVector<MCS_SEARCH_RESULT_S> &result, uint32_t topK = 0);
#endif
}

#endif // AITOOLFUNCS_H
