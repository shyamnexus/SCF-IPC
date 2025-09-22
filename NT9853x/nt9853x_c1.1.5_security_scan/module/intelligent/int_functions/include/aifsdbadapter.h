#ifndef AIFSDBADAPTER_H
#define AIFSDBADAPTER_H

#include "dbintf.h"
#include "sqlite3.h"
#include "aitools.h"
#include "commondebug.h"

struct AISnapDataHeader_t {
    uint32_t Version;
    uint8_t DataType;
    uint8_t unuse[3];
};

struct AISnapFaceDataV1_t {
    AISnapDataHeader_t Header;
    uint64_t GrpId;
    uint64_t STime;
    uint64_t ETime;
    uint64_t MatchedId;
    uint32_t SnapId;
    uint32_t FtSize;
    uint16_t Chn;
    uint8_t Score;
    int8_t Gender;
    char MatchedMd5[36];
    int8_t Age;
    int8_t Expression;
    int8_t Beauty;
    int8_t Race;
    int8_t Glass;
    int8_t MouthMask;
};

struct AISnapAcsDataV1_t {
    AISnapDataHeader_t Header;
    uint64_t STime;
    uint64_t ETime;
    uint64_t UserId;
    uint32_t SnapId;
    uint32_t FtSize;
    uint32_t AuthFlags;    
    uint32_t EventType;
    float Similarity;
};

struct AISnapObjDataV1_t {
    AISnapDataHeader_t Header;
    uint64_t STime;
    uint64_t ETime;
    uint32_t SnapId;
    uint16_t Chn;
    uint16_t Type;
};

struct AISnapObjDataV2_t {
    union {
        AISnapDataHeader_t Header;
        AISnapObjDataV1_t DataV1;
    };
    char Plate[16];
};

struct AISnapObjDataV3_t {
    union {
        AISnapDataHeader_t Header;
        AISnapObjDataV1_t DataV1;
        AISnapObjDataV2_t DataV2;
    };
    char MatchedPlate[16];
    uint32_t GrpId;
};

struct AISnapObjDataV4_t {
    AISnapDataHeader_t Header;
    uint64_t STime;
    uint64_t ETime;
    uint32_t SnapId;
    uint32_t GrpId;
    uint16_t Chn;
    uint16_t Type;
    char Plate[24];
    char MatchedPlate[24];
};

typedef AISnapFaceDataV1_t  AISnapFaceData_t;
typedef AISnapAcsDataV1_t   AISnapAcsData_t;
typedef AISnapObjDataV4_t   AISnapObjData_t;


enum AISnapSearchType_e {
    ASST_GetSnapFaceCount,
    ASST_GetSnapObjectCount,
    ASST_GetSnapFaces,
    ASST_GetSnapObjects,
    ASST_GetSnapAcsUsers,
    ASST_GetSnapAcsUserCount,
    ASST_TypeMax
};

struct AIFsSearchReq_t : rfs::SearchType {
    uint32_t SType;
    const void *pReq;
};

class AIFsDBAdapter : public rfs::DataBaseIndex
{
public:
    static rfs::DataBaseIndex *create();

    AIFsDBAdapter();
    ~AIFsDBAdapter() {}

private:
    int write(const std::list<std::shared_ptr<rfs::DataBaseInfoS>> &infos);
    int open(const std::string &name);
    int expandDatabase(const std::string &name);
    void close();

    int selectTabal(const rfs::SearchType &info, rfs::AddIdxinfos *pResult,
                    const std::string &name);
    int selectInfo(const std::vector<uint32_t> &ids, rfs::rfsVsv &infos,
                   rfs::SelectCriteria &condition);
    int count(const rfs::SearchType &info, const std::string &name);
    int check(const std::vector<uint32_t> &ids, rfs::rfsVsi &result,
                     const std::string &name, const uint32_t type);

    int createTable();
    SGString faceSearchCond(const AISnapSearchReq &cond, bool bCounting);
    SGString objectSearchCond(const AIObjSearchReq &cond, bool bCounting);
    SGString acsLogSearchCond(const ACSSnapSearchReq &cond, bool bCounting);
    int _getValue(const char *sql, int length, sqlite3 *pDb);

    sqlite3 *m_pDB;
};

#endif

