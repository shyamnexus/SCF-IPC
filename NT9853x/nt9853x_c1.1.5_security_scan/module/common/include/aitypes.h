#pragma once

struct AIDiskId_t {
    inline bool operator ==(const AIDiskId_t &o) const
    { return memcmp(this, &o, sizeof(o)) == 0; }

    inline bool operator !=(const AIDiskId_t &o) const
    { return memcmp(this, &o, sizeof(o)) != 0; }

    bool isNull() const
    { return *this == null; }

    char buf[12];
    static AIDiskId_t null;
};

typedef AIDiskId_t AIFeatureID;

struct DATA_INFO_S {
    RS_U32 Offset;
    RS_U32 Size;
};

struct FACE_INFO_S {
    RS_S64 Id;
    RS_S64 GrpId;
    RS_S32 ModifyCnt;
    RS_U32 FtVersion;
    DATA_INFO_S Name;
    DATA_INFO_S Country;
    DATA_INFO_S Nation;
    DATA_INFO_S Native;
    DATA_INFO_S IdCode;
    DATA_INFO_S Occupaiton;
    DATA_INFO_S Phone;
    DATA_INFO_S Email;
    DATA_INFO_S Domicile;
    DATA_INFO_S Remark;
    DATA_INFO_S EnableChnAlarm;
    DATA_INFO_S Image;
    DATA_INFO_S Feature;
    RS_U8 Sex;
    RS_U8 Age;
    RS_U8 unuse[4];
};

struct ALARM_FACE_INFO_S {
    RS_S64 Id;
    RS_S64 GrpId;
    RS_U64 StartTime;
    RS_U64 EndTime;
    DATA_INFO_S Name;
    DATA_INFO_S Country;
    DATA_INFO_S Nation;
    DATA_INFO_S Native;
    DATA_INFO_S IdCode;
    DATA_INFO_S Occupaiton;
    DATA_INFO_S Phone;
    DATA_INFO_S Email;
    DATA_INFO_S Domicile;
    DATA_INFO_S Remark;
    DATA_INFO_S DBFaceImg;
    DATA_INFO_S SnapFaceImg;
    DATA_INFO_S SnapBodyImg;
    DATA_INFO_S SnapBgImg;
    DATA_INFO_S DBFaceFeature;
    DATA_INFO_S SnapFaceFeature;
    float  Similarity;
    RS_U32 SnapId;
    RS_S32 AppearCnt;
    RS_U32 DBFtVersion;
    RS_U32 SnapFtVersion;
    RS_U8 SnapChn;
    RS_U8 SnapScore;
    int8_t Gender;
    int8_t Age;
    int8_t Expression;
    int8_t Beauty;
    int8_t Race;
    int8_t GlassType;
    int8_t MouthMask;
    RS_U8 unuse[3];
};

struct EXTRA_FACE_INFO_S {
    RS_S64 Id;
    RS_S64 FaceId;
    DATA_INFO_S Image;
    DATA_INFO_S Feature;
    RS_U32 FtVersion;
    RS_U32 unuse;
};

struct PLATE_INFO_S {
    DATA_INFO_S Id;
    DATA_INFO_S CarBrand;
    DATA_INFO_S CarType;
    DATA_INFO_S Owner;
    DATA_INFO_S IdCode;
    DATA_INFO_S Occupation;
    DATA_INFO_S Phone;
    DATA_INFO_S Domicile;
    DATA_INFO_S Remark;
    DATA_INFO_S EnableChnAlarm;
    DATA_INFO_S AudioFiles;
    DATA_INFO_S AudioChns;
    DATA_INFO_S AudioSchedule;
    RS_U32 GrpId;
    RS_U8 PlateColor;
    RS_U8 Sex;
    RS_U8 unuse[2];
};

struct ALARM_PLATE_INFO_S {
    DATA_INFO_S Id;
    DATA_INFO_S SnapId;
    DATA_INFO_S CarBrand;
    DATA_INFO_S CarType;
    DATA_INFO_S Owner;
    DATA_INFO_S IdCode;
    DATA_INFO_S Occupation;
    DATA_INFO_S Phone;
    DATA_INFO_S Domicile;
    DATA_INFO_S Remark;
    DATA_INFO_S EnableChnAlarm;
    DATA_INFO_S AudioFiles;
    DATA_INFO_S AudioChns;
    DATA_INFO_S AudioSchedule;
    DATA_INFO_S PlateImg;
    DATA_INFO_S BgImg;
    RS_U64 StartTime;
    RS_U64 EndTime;
    RS_U32 GrpId;
    RS_U8 PlateColor;
    RS_U8 Sex;
    RS_U8 SnapChn;
    RS_U8 unuse[1];
};

struct SNAPED_FACE_INFO_S {
    RS_S64 MatchedId;
    RS_U64 StartTime;
    RS_U64 EndTime;
    DATA_INFO_S FaceImg;
    DATA_INFO_S BodyImg;
    DATA_INFO_S BgImg;
    DATA_INFO_S Feature;
    float Similarity;
    RS_S32 Id;
    RS_U32 UUId;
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
    RS_U8 unuse[3];
};

struct SNAPED_OBJ_INFO_S {
    RS_U64 StartTime;
    RS_U64 EndTime;
    DATA_INFO_S ObjImg;
    DATA_INFO_S BgImg;
	AIDiskId_t UUId;
    RS_S32 Id;
    RS_U32 SnapId;
    RS_U8 Chn;
    RS_U8 Type;
    RS_U8 unused[2];
};

struct SNAPED_ITEM_LIST_S {
    RS_S32 Count;
    RS_S32 UsedCount;
    RS_S32 SearchedCnt;
    RS_S32 ResultCnt;
    RS_U8 Result;
    RS_U8 unused[3];
    char Data[1];
};

struct AI_INFO_LIST_S {
    RS_U32 TotoalSize;
    RS_S32 InfoCount;
    char Data[1];
};

struct FACE_INFO_LIST_S {
    RS_U32 TotoalSize;
    RS_S32 InfoCount;
    char Data[1];
};

enum AI_OPT_RESULT_TYPE {
    AORT_SUCCESS = 0,                 
    AORT_NO_DB = -1,                  
    AORT_DB_EXEC_FAILED = -2,         
    AORT_CALC_FEATURE_FAILED = -3,    
    AORT_CANCELED = -4,               
    AORT_NO_DISK = -5,                
    AORT_DISK_ERROR = -6,             
    AORT_EXIST = -7,                  
    AORT_GROUP_INVALID = -8,          
    AORT_NOT_EXIST = -9,              
    AORT_MORE_FILE_EXIST = -10,      
    AORT_SEARCH_ERROR = -11,	      
    AORT_OVER_MAX_COUNT = -12,		  
    AORT_UPDATING_FEATURE = -13,      
    AORT_NO_USABLE_IPC = -14,         
    AORT_INVALID_PARAM = -15,         
    AORT_INVALID_FORMAT = -16,        
    AORT_INVALID_RES = -17,           
    AORT_INVALID_MEM = -18,           
    AORT_CREAT_FAILED = -19,		  
    AORT_MD5_NOT_MATCH = -20,		  
    AORT_POS_ERROR = -21,		 	  
    AORT_SIZE_ERROR = -22,		 	  
    AORT_NOT_READY = -23,		 	  
    AORT_INVALID_DB = -24,		 	  
    AORT_GRP_INVALID_OR_INTERNAL = -25,  
    AORT_GRP_FACE_OVER_MAX = -26,     
    AORT_NO_PERMISSION = -27,      
    AORT_GRP_PLATE_OVER_MAX = -28     
};

 
struct AIFaceSearchAttr {
    int8_t MinAge[8];
    int8_t MaxAge[8];
    int8_t MinBeauty[5];
    int8_t MaxBeauty[5];
    int8_t AgeGrpCnt;
    int8_t BeautyGrpCnt;
    int8_t GenderFlags;
    int8_t ExpressionFlags;
    int8_t RaceFlags;
    int8_t GlassFlags;
    int8_t MouthMaskFlags;
    int8_t bValid;
    int8_t unuse[4];
};

struct AIFaceReportInfo {
    RS_U32 AgeCnt[8];
    RS_U32 GenderCnt[8];
    RS_U32 ExpressionCnt[8];
    RS_U32 HairCnt[8];
    RS_U32 HatCnt[8];
    RS_U32 GlassCnt[8];
    RS_U32 MouthMaskCnt[8];
    RS_U32 MustacheCnt[8];
};

struct AIFilterInfo {
    AIDiskId_t Id;
    RS_U8 bValid;
};

enum HumanSexType {
    HST_Man,
    HST_Woman,
    HST_All
};

enum HumanFaceType {
    HFT_WhiteList,
    HFT_BlackList,
    HFT_Stranger,
    HFT_ForCompare
};

enum DLDetectPolicy {
    DLDP_Allow,
    DLDP_Deny,
    DLDP_Unknown,
    DLDP_Internal,
    DLDP_Advance
};

enum DLDetectType {
    DLDT_Face,
    DLDT_Object,
    DLDT_Plate,
    DLDT_ACSUser,
    DLDT_Max
};

enum DLImageType {
    DLIT_Face,
    DLIT_Humanbody,
    DLIT_Background,
    DLIT_Count
};
