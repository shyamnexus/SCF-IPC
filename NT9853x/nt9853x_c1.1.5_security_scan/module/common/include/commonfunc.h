/********************************************************
  File name: commonfunc.h
  Author:wz gx
  Date: 2014/11/28
  Description: 
********************************************************/

#ifndef __COMMON_FUNC_H__
#define __COMMON_FUNC_H__

#include <pthread.h>
#include <string>
#include "commondef.h"
#include "sgglobal.h"
#include <vector>
#include "sgstringlist.h"
#include "sgstring.h"
#include "pub_media.h"

 
typedef	RS_VOID *(*ThreadEntryPtrType)(RS_VOID *);
 
typedef	RS_VOID (*ThreadRetValuePtr)(RS_S32, RS_VOID *);

 
RS_VOID mSleep(RS_U32 msec);

unsigned char GetMaxChnNum();
std::string GetChannelStr(int channel);

 
RS_SLONG CreateDetachedThread(ThreadEntryPtrType entry, RS_VOID *para, RS_S32 statckSize = 0);
 
RS_SLONG CreateNormalThread(ThreadEntryPtrType entry, RS_VOID *para, RS_S32 statckSize = 0);

RS_S32 CreateThread(ThreadEntryPtrType entry, RS_VOID *para, pthread_t *pid, RS_S32 priority = 0, RS_S32 statckSize = 0);

RS_S32 CancelThread(pthread_t pid);

 
RS_S32 WaitExitThread(pthread_t pid);

 
RS_BOOL IsTimeSetInvalid(const TimeSet_t &stStart, const TimeSet_t &stEnd);

 
RS_S32 U64ToDateTime(RS_U64 u64Time, DateTime_t *pstRsTime);
RS_U64 DateTimeToU64(const DateTime_t &stRsTime);
std::string U64ToStrTime(RS_U64 u64Time);

RS_S32 CalZoneTime(const RS_U8 zone);
RS_S32 CalDateTime(DateTime_t *dateTime, RS_U8 TimeZone);

 
RS_BOOL GetMaxDayOfMonth(RS_U8 year, RS_U8 month, RS_U8* pDay);
 
RS_BOOL CalculateWeek(RS_U8 year, RS_U8 month, RS_U8 day, RS_U8 *pWeek);
 
RS_S8 ParseFunction(RS_S8* pBuf, const RS_S8* pStr, RS_S8* pDst);
 
RS_S8  IpSeparateFuction(RS_U8 *pIp, const RS_S8 *pStr);

 
RS_S32 IsHexCharacter(RS_S8 hex);
 
SIZE_T ConvertHexStringToVal(const RS_S8 *s);
RS_S32 ConvertHexStringToValue(const RS_S8 *HexStr, RS_S32* value);
 
RS_S32 Base64(const RS_VOID *pIn, RS_S32 inlen, RS_S8 *pOut);
RS_S32 DecodeBase64(const RS_U8* pSrc, RS_U8* pDst, RS_S32 nSrcLen, RS_U32 nDstSize);
 
RS_VOID GeneratePassword(RS_S8* pClientName, RS_S8* pDate, RS_S8* pMacAddr, RS_S8* pPassword);
 
RS_U32 GenerateCrc(RS_U32 crc, const RS_S8 *pBuffer, RS_U32 len);

RS_S32 GetTimeZoneStr(RS_S32 tz , RS_S8* pTzStr, int ptz_sz);
RS_S32 GetCSTTimeZoneStr(RS_S32 tz , RS_S8* pTzStr, int ptz_sz);
RS_S32 GetTimeZone(const RS_S8* pTzStr);

std::string intType2String(int inType);

RS_BOOL MakeDirectory(const RS_S8 *directory);
int IpcChnToSdkDevId(int s32Chn);
int IpcChnToSdkChnId(int s32Chn);
RS_S32 GetMainBoardIndex(const RS_S8 *pStr);
RS_S32 GetCustomerNameStr(RS_S8 *pStr, RS_S32 num, int str_sz);
RS_S32 GetGateWayFromFile(RS_U8 *pu8GateWay, const RS_S8 *ps8key);

 
RS_BOOL CheckFunctionBit(RS_S8 *pFunctionCode, RS_U32 Length, RS_U32 BitIndex);
RS_VOID U64toStr(RS_U64 &Code, RS_S8 *CodeStr);
RS_VOID StrtoU64(RS_S8 *CodeStr, RS_U64 &Code);
RS_BOOL GetCustomAndLang(RS_S8 *pStr, RS_U32 *pCustom, RS_U32 *pCurLang, RS_U32 *pLanguage, RS_U32 *pLanguageExtend);
RS_BOOL RotateRect(const Rect_t *SrcRect, RS_U8 Rotate, Rect_t *DstRect);
RS_BOOL RotateRect(const Rect_t *pSrcRect, RS_U8 Mirror, RS_U8 Flip, RS_U8 Rotate, Rect_t *pDstRect);
RS_BOOL MotionHalfTransformation(RS_U8* pU8small, RS_U8* pU8big, RS_BOOL direction);

RS_S32 Write_File(const char* path, char* data, unsigned int dataLen);

RS_S32 ReadData(const RS_S32 fd, RS_VOID* pBuffer, const RS_S32 length, timeval timeOut);
RS_S32 WriteData(const RS_S32 fd, const RS_VOID* pBuffer, const RS_S32 length, timeval timeOut);
RS_S32 GetGMTTimeZoneStr(RS_S32 tz , RS_S8* pTzStr, RS_U32 strLen);
RS_U32 BrightnessLlevelConversion(RS_S32 Bright, RS_BOOL flag);

bool IsIpString(const std::string checkstr);
RS_VOID ipv4ToIpv6(RS_S8 *ipv4Address, RS_S8 *ipv6Address);
RS_BOOL isContainAdder(RS_U8 *top, RS_U8 *bottom, RS_U8 *addr, RS_U32 len);
RS_S32 doJudgingIPtype(const RS_S8 *ipaddr);
RS_VOID stringToIpv6(const RS_S8 *src, RS_VOID *dst, RS_S32 ipType);

RS_BOOL CheckMaskAdress(const RS_U8* mask);
RS_BOOL CheckIPadress(const RS_U8 *ip, const RS_U8* mask, const RS_U8* gateway);
bool IPToString(std::string &strIP, const RS_U8 IPAddr[4]);
bool stringToIP(const std::string &strIP, RS_U8 IPAddr[4]);
bool parseIP(std::string input);

 
bool GetMountDevInfo(const char *path, RS_U64 &total, RS_U64 &usable, RS_U64 &free, char unit);
RS_VOID ChangeSystemTimeAndZone(const RS_U8 timezone,DateTime_t& pstDatetime);					 
RS_VOID ExchangeMotionZone(RS_S8 buff[36][44], RS_U32 x, RS_U32 y, RS_U32 w, RS_U32 h);

unsigned int DateTimeToU32(DateTime_t *time);

 
bool IsInvalidchar(char *pbuf, unsigned int bufsz);

void StripInvalidchar(char *pbuf, unsigned int bufsz);

RS_VOID DumpThradeMaps(char const* func,const unsigned int line);

RS_S32 RangeMap(RS_DOUBLE x, RS_DOUBLE in_min, RS_DOUBLE in_max, RS_DOUBLE out_min, RS_DOUBLE out_max);
 
RS_BOOL judgeVirtualframeOpen(int s32Chn);
 
RS_BOOL verifyArray(RS_U8 member);

 
bool IsRsP2pVaild(const char* iot_id = NULL);

 
RS_BOOL GetPppoePtpIP(RS_U8 *pu8IP);

 
RS_VOID Filter_IllegalText(const std::string &input,int input_len,char *output,int output_len);

 
RS_BOOL GetDateFromFile(const char *path,RS_U32 *outdate,int outsize);

bool IsSupportCorridorMode(int s32Chn);
bool chkIntMutexvalue(RS_U32 mutex, int index);
void my_custom_printf(char *tbuf, int tbuf_size, const char *format, ...);

 
void GetOnlineUpgradeUserNamePwd(std::string &userName, std::string &userPwd);
std::string GetOnlineUpgradeURL(const std::string& filename = "", bool add_user_pwd = false);

 
uint64_t convert_utc_to_microsecond(const char* param);


class CMutLock
{
 public:
	CMutLock();
	~CMutLock();
	RS_VOID MutLock();
	RS_VOID UnMutLock();
 private:
	pthread_mutex_t m_lock;
};

class CObjectLock
{
 public:
	CObjectLock(CMutLock *pMutLock);
	~CObjectLock();
 private:
 	CMutLock *m_pMutLock;
};

bool NetParamStringToArray(const std::string sIpAddr, unsigned char *pu8IpAddr);
std::string NetParamArrayToString(const unsigned char *pu8IpAddr);
bool IsNetworkInterfaceExists(const std::string& interfaceName);
std::string GetDevIpAddr(unsigned char *pu8IpAddr = 0L, const char *ps8Peth = "eth0");
std::string GetDevNetMask(unsigned char *pu8NetMask = 0L, const char *ps8Peth = "eth0");
std::string GetDevGateWay(unsigned char *pu8GateWay = 0L, const char *ps8Peth = "eth0");
std::string GetDevMacAddr(unsigned char *pu8MacAddr = 0L, const char *ps8Peth = "eth0");

void OperateTelnet(bool bEnable);
void OperateSerial(bool bEnable);
void OperateSsh(bool bEnable);
std::vector<std::string> GetMainStreamBitrateList();
std::vector<std::string> GetSubStreamBitrateList();
RS_S32 get_utf8_cutlens(const std::string &utf8_str, RS_S32 cut_sz=0);
bool dataHaveEndl(char *src,int srcLen);
Size_t GetImageSize(Resolution_E eRes);
std::string GetCustomerCode(char flag);
#endif

