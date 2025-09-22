#ifndef _DRIVETYPES_H_
#define _DRIVETYPES_H_
#include <list>
#include <map>
#include <string>

namespace GDrive {

extern const char* ID_ROOTDIR;

struct OAuthInfo
{
    std::string url;        
    std::string code;       
};

struct AccessToken
{
    std::string token;      
    int expireInSec;        
};

struct StorageInfo
{
    long long usedBytes;        
    long long totalBytes;       
};

struct FileMeta
{
	FileMeta(): createdTime(-1), size(-1) {}
    std::string id;                 
    std::string name;               
    std::string mimeType;           
    std::list<std::string> parents; 
    long long createdTime;          
    long long size;                 
    std::map<std::string, std::string> appProperties;   
};

struct ListFileOption
{
    ListFileOption(): limit(0) {}
    unsigned int limit;         
    /**
 
 
     *  EXPR: [not] {COMPARE}@n
 
 
 
     *  not Value1 in Field1 or (Value1 in Field1 and Field2 = Value2)
     *
 
     *
     *     Field     |   Type   |        OP         | Description
     *  ------------ | -------- | ----------------- |---------------------
      *
 
     *       appProperties has {key='id' and value='123456'}
     */
    std::string queryRule;
    /**
 
 
 
     *
 
     * createdTime, folder, modifiedTime, name, quotaBytesUsed
     *
 
     */
    std::string orderRule;
};

}  // namespace GDrive

#endif // _DRIVETYPES_H_
