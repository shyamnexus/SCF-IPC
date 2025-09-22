#ifdef _SUPPORT_SYSTEM_LULLABY_

#ifndef __LULLABY_H__
#define __LULLABY_H__

#include "rslock.h"
#include <map>
#include <string>
#include<vector>


/****************************************************************************************************
 ****************************************************************************************************/

#define MAX_LULLABY_NUM 2

struct LullabyInfo_S
{
    unsigned char u8FileType;           
    unsigned long int u32FileSize[2];   
    char s8LullabyName[128];   
    char s8FilePath[128];      
};

class LullabyManage
{
public:
    static LullabyManage *Instance() { static LullabyManage obj; return &obj; }

    bool InitLullabyManage();
    int PlayLullaby(unsigned char u8Index);
    bool StopPlayLullaby(unsigned char u8Index);
    int AddLullabyInfo(LullabyInfo_S stLullabyInfo);
    bool AddLullabyData(unsigned char u8Index, const std::string &strData, bool bLastPacket);
    bool DeleteLullaby(unsigned char u8Index);
    bool EditLullabyInfo(unsigned char u8Index, LullabyInfo_S &stLullabyInfo);
    const std::map<unsigned char, LullabyInfo_S> GetLullabyInfo() { return m_mapLullabyInfo; }
    bool IsSupportCustomLullaby() { return m_bSupportCustomLullaby; }
    unsigned char GetPlayingIndex() { return m_u8PlayingIndex; }
    
private:
    LullabyManage();
    ~LullabyManage();
    
    bool GetLullabyDataSize(std::string strFileName, unsigned long int u32FileSize[2]);
    void PlayLullabyEndCb(void *pPara);
    void HandleAddError();
    bool UpdateCustomInfo();

    std::string m_strPresetPath;        
    std::string m_strCustomPath;        
    std::string m_strCustomInfoPath;    

    RsMuteLock m_OperateLullabyLock;    
    std::map<unsigned char, LullabyInfo_S> m_mapLullabyInfo;  
    bool m_bSupportEditPresetLullaby;   
    bool m_bSupportCustomLullaby;       
    unsigned char m_u8PlayingIndex;     
    unsigned int m_u32AddTimerId;       
    unsigned char m_u8AddingIndex;      
};

#endif
#endif

