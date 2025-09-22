/********************************************************
  File name: commonfunc.cpp
  Author:wz gx
  Date: 2014/11/28
  Description:       
********************************************************/

#include "commonfunc.h"
#include "pub_customer.h"
#include "cmder.h"
#include "mainthread.h"
#include "json_param_manage.h"
#include "sdkcp_api.h"
#include "sensormanage.h"
#include <fstream>
#include <sys/wait.h>
#include <sys/vfs.h>
#include <random>
#include "cauditlog.h"
#include "cwritelog.h"
#include "product_category_manage.h"

static const RS_S8 *key = "THIS SOFTWARE IS PROVIDED BY THE OpenSSL PROJECT ``AS IS'' AND ANY"
                          "EXPRESSED OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE"
                          "PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE OpenSSL PROJECT OR"
                          "ITS CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,"
                          "SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT"
                          "NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;"
                          "LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)"
                          "HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,"
                          "STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)"
                          "ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED"
                          "OF THE POSSIBILITY OF SUCH DAMAGE.";
static RS_S8 base64Result[1024] = {0};

const unsigned char dcodeBase64Map[256] =
    {
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 62, 255, 255, 255, 63,
        52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 255, 255,
        255, 254, 255, 255, 255, 0, 1, 2, 3, 4, 5, 6,
        7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
        19, 20, 21, 22, 23, 24, 25, 255, 255, 255, 255, 255,
        255, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36,
        37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
        49, 50, 51, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255

};

static RS_U32 Crc32Table[256] = {
    0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL, 0x076dc419L,
    0x706af48fL, 0xe963a535L, 0x9e6495a3L, 0x0edb8832L, 0x79dcb8a4L,
    0xe0d5e91eL, 0x97d2d988L, 0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L,
    0x90bf1d91L, 0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
    0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L, 0x136c9856L,
    0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL, 0x14015c4fL, 0x63066cd9L,
    0xfa0f3d63L, 0x8d080df5L, 0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L,
    0xa2677172L, 0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
    0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L, 0x32d86ce3L,
    0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L, 0x26d930acL, 0x51de003aL,
    0xc8d75180L, 0xbfd06116L, 0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L,
    0xb8bda50fL, 0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
    0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL, 0x76dc4190L,
    0x01db7106L, 0x98d220bcL, 0xefd5102aL, 0x71b18589L, 0x06b6b51fL,
    0x9fbfe4a5L, 0xe8b8d433L, 0x7807c9a2L, 0x0f00f934L, 0x9609a88eL,
    0xe10e9818L, 0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
    0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL, 0x6c0695edL,
    0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L, 0x65b0d9c6L, 0x12b7e950L,
    0x8bbeb8eaL, 0xfcb9887cL, 0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L,
    0xfbd44c65L, 0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
    0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL, 0x4369e96aL,
    0x346ed9fcL, 0xad678846L, 0xda60b8d0L, 0x44042d73L, 0x33031de5L,
    0xaa0a4c5fL, 0xdd0d7cc9L, 0x5005713cL, 0x270241aaL, 0xbe0b1010L,
    0xc90c2086L, 0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
    0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L, 0x59b33d17L,
    0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL, 0xedb88320L, 0x9abfb3b6L,
    0x03b6e20cL, 0x74b1d29aL, 0xead54739L, 0x9dd277afL, 0x04db2615L,
    0x73dc1683L, 0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
    0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L, 0xf00f9344L,
    0x8708a3d2L, 0x1e01f268L, 0x6906c2feL, 0xf762575dL, 0x806567cbL,
    0x196c3671L, 0x6e6b06e7L, 0xfed41b76L, 0x89d32be0L, 0x10da7a5aL,
    0x67dd4accL, 0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
    0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L, 0xd1bb67f1L,
    0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL, 0xd80d2bdaL, 0xaf0a1b4cL,
    0x36034af6L, 0x41047a60L, 0xdf60efc3L, 0xa867df55L, 0x316e8eefL,
    0x4669be79L, 0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
    0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL, 0xc5ba3bbeL,
    0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L, 0xc2d7ffa7L, 0xb5d0cf31L,
    0x2cd99e8bL, 0x5bdeae1dL, 0x9b64c2b0L, 0xec63f226L, 0x756aa39cL,
    0x026d930aL, 0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
    0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L, 0x92d28e9bL,
    0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L, 0x86d3d2d4L, 0xf1d4e242L,
    0x68ddb3f8L, 0x1fda836eL, 0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L,
    0x18b74777L, 0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
    0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L, 0xa00ae278L,
    0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L, 0xa7672661L, 0xd06016f7L,
    0x4969474dL, 0x3e6e77dbL, 0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L,
    0x37d83bf0L, 0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
    0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L, 0xbad03605L,
    0xcdd70693L, 0x54de5729L, 0x23d967bfL, 0xb3667a2eL, 0xc4614ab8L,
    0x5d681b02L, 0x2a6f2b94L, 0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL,
    0x2d02ef8dL};

RS_U32 GenerateCrc(RS_U32 crc, const RS_S8 *pBuffer, RS_U32 len)
{
    if (pBuffer == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "pBuffer is null");
        return crc;
    }

    RS_S8 *s = (RS_S8 *)pBuffer;
    while (len)
    {
        crc = Crc32Table[(crc ^ *s++) & 0xff] ^ (crc >> 8);
        len--;
    }
    return crc;
}

RS_S32 Base64(const RS_VOID *pIn, RS_S32 inlen, RS_S8 *pOut)
{
    static RS_S8 _base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    RS_S8 *p;
    RS_S32 c, i;
    RS_U8 *q;
    p = pOut;
    q = (RS_U8 *)pIn;

    if (!pIn || !pOut)
    {
        return -1;
    }

    for (i = 0; i < inlen;)
    {
        c = q[i++];
        c *= 256;
        if (i < inlen)
            c += q[i];
        i++;
        c *= 256;
        if (i < inlen)
            c += q[i];
        i++;
        p[0] = _base64[(c & 0x00fc0000) >> 18];
        p[1] = _base64[(c & 0x0003f000) >> 12];
        p[2] = _base64[(c & 0x00000fc0) >> 6];
        p[3] = _base64[(c & 0x0000003f) >> 0];
        if (i > inlen)
            p[3] = '=';
        if (i > inlen + 1)
            p[2] = '=';
        p += 4;
    }
    *p = 0;
    return strlen(pOut);
}

RS_S32 DecodeBase64(const RS_U8 *pSrc, RS_U8 *pDst, RS_S32 nSrcLen, RS_U32 nDstSize)
{
    if (nullptr == pSrc || 0 == nSrcLen)
        return -1;

    RS_U32 nDstLen = 0;
    RS_U8 pc; // now char ptr
    RS_ULONG ncode = 0;
    RS_U32 dc = 0; //'=' count
    RS_U32 nc = 0; // get char count
    for (RS_S32 i = 0; i < nSrcLen; i++)
    {
        pc = dcodeBase64Map[*pSrc++];

        if (pc == 0xff)
            continue;
        if (pc == 0xfe)
        {
            pc = 0;
            dc++;
        }

        ncode = (ncode << 6) | pc;

        if (++nc == 4)
        {
            if (nDstLen <= nDstSize)
            {
                *pDst++ = (RS_U8)(ncode >> 16 & 0xff);
                nDstLen++;
                if (dc < 2)
                {
                    *pDst++ = (RS_U8)((ncode >> 8) & 0xff);
                    nDstLen++;
                }
                if (dc < 1)
                {
                    *pDst++ = (RS_U8)(ncode & 0xff);
                    nDstLen++;
                }
            }
            nc = 0;
            ncode = 0;
        }
    }
    return nDstLen;
}

RS_VOID GeneratePassword(RS_S8 *pClientName, RS_S8 *pDate, RS_S8 *pMacAddr, RS_S8 *pPassword)
{
    assert(pPassword != NULL && pDate != NULL && strlen(key) > 512);
    RS_U64 password = 1;
    std::ostringstream os;
    RS_S8 hashValue[11] = {0};
    RS_S8 source[128] = {0};
    RS_U32 tmpValue = 0;

    RS_S32 ret = Base64(key, 512, base64Result);
    assert(ret <= 1024);

    struct tm datetime = {0};
    sscanf(pDate, "%d-%d-%d", &(datetime.tm_year), &(datetime.tm_mon), &(datetime.tm_mday));

    datetime.tm_year -= 2000;
    RS_S32 i = datetime.tm_year + datetime.tm_mon * datetime.tm_mday;
    password += (datetime.tm_year) * 1024 * 1024;

    rs_strncpy_s(hashValue, sizeof(hashValue), base64Result + i, sizeof(hashValue) - 1);
    if (pClientName != NULL)
    {
        os << pClientName;
    }
    os << pDate;

    if (pMacAddr != NULL)
    {
        os << pMacAddr;
    }
    os << hashValue;
    rs_sprintf_s(source, sizeof(source), "%s", os.str().c_str());

    RS_S32 sourceSize = strlen(source);
    RS_S32 j = sourceSize / 4;
    for (RS_S32 k = 0; k < j; k++)
    {
        tmpValue = (RS_U32)(*(RS_U32 *)(source + 4 * k));
        password += tmpValue;
    }

    RS_S8 lastpwd[20] = {0};
    rs_sprintf_s(lastpwd, sizeof(lastpwd), "%llu", password);
    RS_S32 len = (RS_S32)strlen(lastpwd);

    for (RS_U32 size = len - 1; size > (strlen(lastpwd) - 7); size--)
    {
        *pPassword = lastpwd[size];
        pPassword++;
    }
}

RS_VOID mSleep(RS_U32 msec)
{
    timeval timeout;
    timeout.tv_sec = msec / 1000;
    timeout.tv_usec = msec * 1000 % 1000000;
    select(0, NULL, NULL, NULL, &timeout);
}

RS_S32 U64ToDateTime(RS_U64 u64Time, DateTime_t *pstRsTime)
{
    struct tm trueTime = {0};
    long tmpTvSecc = 0;

    if (pstRsTime == NULL)
    {
        return -1;
    }
    tmpTvSecc = u64Time / 1000000;
    gmtime_r(&tmpTvSecc, &trueTime);
    pstRsTime->year = trueTime.tm_year - 100; /*means  +1900-2000*/
    pstRsTime->month = trueTime.tm_mon + 1;
    pstRsTime->day = trueTime.tm_mday;
    pstRsTime->hour = trueTime.tm_hour;
    pstRsTime->minute = trueTime.tm_min;
    pstRsTime->second = trueTime.tm_sec;
    return 0;
}

std::string U64ToStrTime(RS_U64 u64Time)
{
    DateTime_t dateTime;
    U64ToDateTime(u64Time, &dateTime);
    RS_S8 str[128];
    rs_sprintf_s(str, sizeof(str), "%d/%d/%d_%d:%d:%d",
                 dateTime.year, dateTime.month, dateTime.day,
                 dateTime.hour, dateTime.minute, dateTime.second);
    return std::string(str);
}

RS_U64 DateTimeToU64(const DateTime_t &stRsTime)
{
    RS_U64 s32Time = 0;
    struct tm tmTime = {0};
    struct timeval tvTime = {0, 0};
    time_t secTime = 0;
    struct tm ptmpTime = {0};

    tmTime.tm_year = stRsTime.year + 100;
    tmTime.tm_mon = stRsTime.month - 1;
    tmTime.tm_mday = stRsTime.day;
    tmTime.tm_hour = stRsTime.hour;
    tmTime.tm_min = stRsTime.minute;
    tmTime.tm_sec = stRsTime.second;

    tvTime.tv_sec = mktime(&tmTime);

     
    gmtime_r(&tvTime.tv_sec, &ptmpTime);
    secTime = mktime(&ptmpTime);
    // s32Time  = ((RS_U64)(tvTime.tv_sec - (secTime - tvTime.tv_sec)) * 1000000) + (RS_U64)tvTime.tv_usec;
    s32Time = tvTime.tv_sec;
    s32Time = s32Time + tvTime.tv_sec - secTime;
    s32Time = s32Time * 1000000 + tvTime.tv_usec;

    return s32Time;
}

RS_S32 CalZoneTime(const RS_U8 zone)
{
	RS_S32 s32ZoneTime = 0;
	#if 0
	switch(zone)
	{
		case 0:
			s32ZoneTime=12*60;
			break;
		case 1:
			s32ZoneTime=11*60;
			break;
		case 2:
			s32ZoneTime=10*60;
			break;
		case 3:
			s32ZoneTime=9*60;
			break;
		case 4:
			s32ZoneTime=8*60;
			break;
		case 5:
			s32ZoneTime=7*60;
			break;
		case 6:
			s32ZoneTime=6*60;
			break;
		case 7:
			s32ZoneTime=5*60;
			break;
		case 8:
			s32ZoneTime=4.5*60;
			break;
		case 9:
			s32ZoneTime=4*60;
			break;
		case 10:
			s32ZoneTime=3.5*60;
			break;
		case 11:
			s32ZoneTime=3*60;
			break;
		case 12:
			s32ZoneTime=2*60;
			break;
		case 13:
			s32ZoneTime=1*60;
			break;
		case 14:
			s32ZoneTime=0*60;
			break;
		case 15:
			s32ZoneTime=(-1)*1*60;
			break;
		case 16:
			s32ZoneTime=(-1)*2*60;
			break;
		case 17:
			s32ZoneTime=(-1)*3*60;
			break;
		case 18:
			s32ZoneTime=(-1)*3.5*60;
			break;
		case 19:
			s32ZoneTime=(-1)*4*60;
			break;
		case 20:
			s32ZoneTime=(-1)*4.5*60;
			break;
		case 21:
			s32ZoneTime=(-1)*5*60;
			break;
		case 22:
			s32ZoneTime=(-1)*5.5*60;
			break;
		case 23:
			s32ZoneTime=(-1)*(5*60+45);
			break;
		case 24:
			s32ZoneTime=(-1)*6*60;
			break;
		case 25:
			s32ZoneTime=(-1)*6.5*60;
			break;
		case 26:
			s32ZoneTime=(-1)*7*60;
			break;
		case 27:
			s32ZoneTime=(-1)*8*60;
			break;
		case 28:
			s32ZoneTime=(-1)*9*60;
			break;
		case 29:
			s32ZoneTime=(-1)*9.5*60;
			break;
		case 30:
			s32ZoneTime=(-1)*10*60;
			break;
		case 31:
			s32ZoneTime=(-1)*11*60;
			break;
		case 32:
			s32ZoneTime=(-1)*12*60;
			break;
		case 33:
			s32ZoneTime=(-1)*13*60;
			break;
		default:
			s32ZoneTime = 0;
			break;
	}		
	#else
	switch(zone)
	{
		case 0:
			s32ZoneTime=(-1)*12*60;
			break;
		case 1:
			s32ZoneTime=(-1)*11*60;
			break;
		case 2:
			s32ZoneTime=(-1)*10*60;
			break;
		case 3:
			s32ZoneTime=(-1)*9*60;
			break;
		case 4:
			s32ZoneTime=(-1)*8*60;
			break;
		case 5:
			s32ZoneTime=(-1)*7*60;
			break;
		case 6:
			s32ZoneTime=(-1)*6*60;
			break;
		case 7:
			s32ZoneTime=(-1)*5*60;
			break;
		case 8:
			s32ZoneTime=(-1)*4.5*60;
			break;
		case 9:
			s32ZoneTime=(-1)*4*60;
			break;
		case 10:
			s32ZoneTime=(-1)*3.5*60;
			break;
		case 11:
			s32ZoneTime=(-1)*3*60;
			break;
		case 12:
			s32ZoneTime=(-1)*2*60;
			break;
		case 13:
			s32ZoneTime=(-1)*1*60;
			break;
		case 14:
			s32ZoneTime=0*60;
			break;
		case 15:
			s32ZoneTime=1*60;
			break;
		case 16:
			s32ZoneTime=2*60;
			break;
		case 17:
			s32ZoneTime=3*60;
			break;
		case 18:
			s32ZoneTime=3.5*60;
			break;
		case 19:
			s32ZoneTime=4*60;
			break;
		case 20:
			s32ZoneTime=4.5*60;
			break;
		case 21:
			s32ZoneTime=5*60;
			break;
		case 22:
			s32ZoneTime=5.5*60;
			break;
		case 23:
			s32ZoneTime=(5*60+45);
			break;
		case 24:
			s32ZoneTime=6*60;
			break;
		case 25:
			s32ZoneTime=6.5*60;
			break;
		case 26:
			s32ZoneTime=7*60;
			break;
		case 27:
			s32ZoneTime=8*60;
			break;
		case 28:
			s32ZoneTime=9*60;
			break;
		case 29:
			s32ZoneTime=9.5*60;
			break;
		case 30:
			s32ZoneTime=10*60;
			break;
		case 31:
			s32ZoneTime=11*60;
			break;
		case 32:
			s32ZoneTime=12*60;
			break;
		case 33:
			s32ZoneTime=13*60;
			break;
		case 34:
			s32ZoneTime=14*60;
			break;
		default:
			s32ZoneTime = 0;
			break;
	}
	#endif

	return s32ZoneTime;
}

RS_S32 CalDateTime(DateTime_t *dateTime, RS_U8 TimeZone)
{
	DEBUG("%d:%d:%d:%d:%d - TZ:%d - ", dateTime->year, dateTime->month, dateTime->day, \
	                                            dateTime->hour, dateTime->minute, TimeZone);

	RS_S32 s32CalTime = CalZoneTime(TimeZone);
	RS_U64 u64TmpTime = DateTimeToU64(*dateTime);
	u64TmpTime += (RS_U64)s32CalTime*60*1000000;

	return U64ToDateTime(u64TmpTime, dateTime);
}

RS_SLONG CreateDetachedThread(ThreadEntryPtrType entry, RS_VOID *para, RS_S32 statckSize)
{
    pthread_t tid;
    pthread_attr_t attr;

    pthread_attr_init(&attr);
    if (0 == statckSize)
    {
        statckSize = NORMAL_THREAD_STACK_SIZE;
    }

    pthread_attr_setstacksize(&attr, statckSize);
    pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM); 

    if (0 == pthread_create(&tid, NULL, entry, para))
    {
        pthread_detach(tid);
        return 0;
    }
    return -1;
}

RS_SLONG CreateNormalThread(ThreadEntryPtrType entry, RS_VOID *para, RS_S32 statckSize)
{
    pthread_t tid;
    pthread_attr_t attr;

    pthread_attr_init(&attr);
    if (0 == statckSize)
    {
        statckSize = NORMAL_THREAD_STACK_SIZE;
    }
    pthread_attr_setstacksize(&attr, statckSize);
    pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM); 
    

    if (0 == pthread_create(&tid, NULL, entry, para))
    {
        pthread_attr_destroy(&attr);
        return tid;
    }

    pthread_attr_destroy(&attr);
    return -1;
}

RS_S32 CancelThread(pthread_t pid)
{
    if (pthread_cancel(pid) == 0)
    {
        return 0;
    }
    return -1;
}

RS_S32 WaitExitThread(pthread_t pid)
{
    if (pthread_join(pid, NULL) == 0)
    {
        return 0;
    }
    return -1;
}

/*********************************************************************
    Function:
    Description:       WaitExitThread    ，        
 
    Calls:
      Called By:
    parameter:
      Return:
      author: xkg 2012.3.22
********************************************************************/
RS_S32 CreateThread(ThreadEntryPtrType entry, RS_VOID *para, pthread_t *pid, RS_S32 priority /*= 0*/, RS_S32 statckSize)
{
    pthread_attr_t attr;
    pthread_attr_t *pAttr;
    struct sched_param schedParam;
    pthread_attr_init(&attr);

    if (0 == statckSize)
    {
        statckSize = NORMAL_THREAD_STACK_SIZE;
    }
    pthread_attr_setstacksize(&attr, statckSize);

    if (priority > 0)
    {
        schedParam.sched_priority = priority;
        pthread_attr_setschedpolicy(&attr, SCHED_RR);
        pthread_attr_setschedparam(&attr, &schedParam);
        pAttr = &attr;
    }
    else
    {
        pAttr = NULL;
    }

    if (pthread_create(pid, pAttr, entry, para) == 0) 
    {
        pthread_attr_destroy(&attr);
        return 0;
    }

    pthread_attr_destroy(&attr);
    return -1;
}

RS_BOOL GetMaxDayOfMonth(RS_U8 year, RS_U8 month, RS_U8 *pDay)
{
    if (month >= 1 && month <= 12 && year <= 100)
    {
        RS_U8 maxdaytable[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        RS_U8 tmp = maxdaytable[month - 1];
        RS_U8 Year = year + 2000;
        if ((month == 2) && (Year % 400 ? (Year % 100 ? (Year % 4 ? 0 : 1) : 0) : 1))
        {
            tmp = 29;
        }
        *pDay = tmp;
        return RS_TRUE;
    }
    return RS_FALSE;
}

RS_BOOL CalculateWeek(RS_U8 year, RS_U8 month, RS_U8 day, RS_U8 *pWeek)
{
    RS_U8 MaxDay;
    if ((day >= 1) && (day <= 31) && GetMaxDayOfMonth(year, month, &MaxDay) && (day <= MaxDay))
    {
        struct tm stTime
        {
        };
        stTime.tm_year = year + 100;
        stTime.tm_mon = month - 1;
        stTime.tm_mday = day;
        time_t CurSecNoDst = mktime(&stTime);

        struct tm pstTime;
		localtime_r(&CurSecNoDst,&pstTime);
        *pWeek = pstTime.tm_wday;
        return RS_TRUE;
    }

    return RS_FALSE;
}

RS_S32 IsHexCharacter(RS_S8 hex)
{
    if ((hex >= '0') && (hex <= '9'))
    {
        return (hex - '0');
    }
    else if ((hex >= 'a') && (hex <= 'f'))
    {
        return (hex - 'a' + 10);
    }
    else if ((hex >= 'A') && (hex <= 'F'))
    {
        return (hex - 'A' + 10);
    }
    return -1;
}

SIZE_T ConvertHexStringToVal(const RS_S8 *s)
{
    RS_S32 i;
    RS_U64 n = 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
    {
        i = 2;
    }
    else
    {
        i = 0;
    }
    for (; (s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z'); ++i)
    {
        if (tolower(s[i]) > '9')
        {
            n = 16 * n + (10 + tolower(s[i]) - 'a');
        }
        else
        {
            n = 16 * n + (tolower(s[i]) - '0');
        }
    }
    return n;
}

RS_S32 ConvertHexStringToValue(const RS_S8 *HexStr, RS_S32 *value)
{
    if (HexStr && value)
    {
        if ((strlen(HexStr) >= 3) && (HexStr[0] == '0') && (HexStr[1] == 'x'))
        {
            RS_U32 index = 2;
            RS_S32 temp;

            *value = 0;
            while ((temp = IsHexCharacter(HexStr[index])) >= 0) 
            {
                *value = ((*value << 4) | temp);
                index++;
            }
            if (strlen(HexStr) == index) 
            {
                return 0;
            }
        }
    }
    return -1;
}

RS_S8 ParseFunction(RS_S8 *pBuf, const RS_S8 *pStr, RS_S8 *pDst)
{
    if (!pBuf || !pStr || !pDst)
    {
        return -1;
    }
    RS_S8 *pTmp = strstr(pBuf, pStr);
    if (!pTmp)
    {
        CDEBUG(DBG_COLOR_RED, "find failed, pStr:%s", pStr);
        return -1;
    }
    pTmp += strlen(pStr);
    RS_S8 *pEnd = strstr(pTmp, ";");
    if (!pEnd)
    {
        CDEBUG(DBG_COLOR_RED, "find failed, pTmp:%s", pTmp);
        return -1;
    }
    rs_memset_s(pDst, 128, 0, 128);
    rs_memcpy_s(pDst, 128, pTmp, pEnd - pTmp);

    if (*pTmp == '0' && toupper(*(pTmp + 1)) == 'X')
    {
        RS_S32 value = 0;
        ConvertHexStringToValue(pDst, &value);
        rs_memset_s(pDst, 128, 0, 128);
        rs_sprintf_s(pDst, 128, "%d", value);
    }
    return 0;
}

 
RS_S8 IpSeparateFuction(RS_U8 *pIp, const RS_S8 *pStr)
{
    RS_S32 i = 0, j = 0;
    RS_S8 str[64];
    rs_strcpy_s(str, sizeof(str), pStr);
    RS_S8 *pPtr = str;

    for (i = 0; pPtr[i] != '\0'; i++)
    {
        if (pPtr[i] == '.' || pPtr[i] == ':')
        {
            pPtr[i] = '\0';
            pIp[j++] = atoi(pPtr);

            pPtr = pPtr + i + 1;
            i = 0;
        }
    }
    pIp[j] = atoi(pPtr);

    return 0;
}

RS_BOOL IsTimeSetInvalid(const TimeSet_t &stStart, const TimeSet_t &stEnd)
{
    if ((stStart.Hour * 60 * 60 + stStart.Minute * 60 + stStart.Second) >=
        (stEnd.Hour * 60 * 60 + stEnd.Minute * 60 + stEnd.Second))
    {
        return RS_TRUE;
    }
    else
    {
        return RS_FALSE;
    }
}

RS_S32 GetCSTTimeZoneStr(RS_S32 tz, RS_S8 *pTzStr, int ptz_sz)
{
    if (tz < 0 || tz > 34)
    {
        return -1;
    }
    if (tz >= 0 && tz <= 7)
    {
        if (tz >= 0 && tz <= 2)
        {
            rs_sprintf_s(pTzStr, ptz_sz, "CST+%d:00", 12 - tz);
        }
        else
        {
            rs_sprintf_s(pTzStr, ptz_sz, "CST+0%d:00", 12 - tz);
        }
    }
    else if (tz >= 8 && tz <= 14)
    {
        switch (tz)
        {
        case 8:
            rs_sprintf_s(pTzStr, ptz_sz, "CST+04:30");
            break;
        case 9:
            rs_sprintf_s(pTzStr, ptz_sz, "CST+04:00");
            break;
        case 10:
            rs_sprintf_s(pTzStr, ptz_sz, "CST+03:30");
            break;
        default:
            rs_sprintf_s(pTzStr, ptz_sz, "CST+0%d:00", 14 - tz);
            if (14 - tz == 0)
            {
                rs_sprintf_s(pTzStr, ptz_sz, "CST+00:00");
            }
            break;
        }
    }
    else
    {
        if (tz >= 15 && tz <= 17)
        {
            rs_sprintf_s(pTzStr, ptz_sz, "CST-0%d:00", tz - 14);
        }
        else
        {
            switch (tz)
            {
            case 18:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-03:30");
                break;
            case 19:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-04:00");
                break;
            case 20:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-04:30");
                break;
            case 21:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-05:00");
                break;
            case 22:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-05:30");
                break;
            case 23:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-05:45");
                break;
            case 24:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-06:00");
                break;
            case 25:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-06:30");
                break;
            case 26:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-07:00");
                break;
            case 27:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-08:00");
                break;
            case 28:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-09:00");
                break;
            case 29:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-09:30");
                break;
            default:
                rs_sprintf_s(pTzStr, ptz_sz, "CST-%d:00", tz - 20);
                break;
            }
        }
    }
    return 0;
}

RS_S32 GetTimeZoneStr(RS_S32 tz, RS_S8 *pTzStr, int ptz_sz)
{
    if (tz < -14 || tz > 20)
    {
        DEBUG("timezone para err\n");
        return -1;
    }
    if (tz < 0) /* GMT-12---GMT-1 */
    {
        if (tz <= -7)
        {
            tz = -2 - tz;
            rs_sprintf_s(pTzStr, ptz_sz, "GMT+%d", tz);
        }
        else
        {
            switch (tz)
            {
            case -6:
                rs_sprintf_s(pTzStr, ptz_sz, "GMT+4:30");
                break;
            case -5:
                rs_sprintf_s(pTzStr, ptz_sz, "GMT+4:00");
                break;
            case -4:
                rs_sprintf_s(pTzStr, ptz_sz, "GMT+3:30");
                break;
            default:
                rs_sprintf_s(pTzStr, ptz_sz, "GMT+%d", -tz);
                break;
            }
        }
    }
    else /* GMT + 0 ---GMT+13*/
    {
        switch (tz)
        {
        case 0:
        case 1:
        case 2:
        case 3:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-%d", tz);
            break;
        case 4:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-3:30");
            break;
        case 5:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-4:00");
            break;
        case 6:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-4:30");
            break;
        case 7:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-5:00");
            break;
        case 8:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-5:30");
            break;
        case 9:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-5:45");
            break;
        case 10:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-6:00");
            break;
        case 11:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-6:30");
            break;
        case 12:
        case 13:
        case 14:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-%d", tz - 5);
            break;
        case 15:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-9:30");
            break;
        default:
            rs_sprintf_s(pTzStr, ptz_sz, "GMT-%d", tz - 6);
            break;
        }
    }
    return 0;
}


RS_S32 GetCSTTimeZone(const RS_S8 *pTzStr)
{
    if (!strcmp("+12", pTzStr))
    {
        return 18;
    }
    else if (!strcmp("+11", pTzStr))
    {
        return 17;
    }
    else if (!strcmp("+10", pTzStr))
    {
        return 16;
    }
    else if (!strcmp("+9", pTzStr))
    {
        return 14;
    }
    else if (!strcmp("+8", pTzStr))
    {
        return 13;
    }
    else if (!strcmp("+7", pTzStr))
    {
        return 12;
    }
    else if (!strcmp("+6", pTzStr))
    {
        return 10;
    }
    else if (!strcmp("+5", pTzStr))
    {
        return 7;
    }
    else if (!strcmp("+4:30", pTzStr))
    {
        return 6;
    }
    else if (!strcmp("+4", pTzStr))
    {
        return 5;
    }
    else if (!strcmp("+3:30", pTzStr))
    {
        return 4;
    }
    else if (!strcmp("+3", pTzStr))
    {
        return 3;
    }
    else if (!strcmp("+2", pTzStr))
    {
        return 2;
    }
    else if (!strcmp("+1", pTzStr))
    {
        return 1;
    }
    else if (!strcmp("+0", pTzStr))
    {
        return 0;
    }
    else if (!strcmp("-1", pTzStr))
    {
        return -1;
    }
    else if (!strcmp("-2", pTzStr))
    {
        return -2;
    }
    else if (!strcmp("-3", pTzStr))
    {
        return -3;
    }
    else if (!strcmp("-3:30", pTzStr))
    {
        return -4;
    }
    else if (!strcmp("-4", pTzStr))
    {
        return -5;
    }
    else if (!strcmp("-4:30", pTzStr))
    {
        return -6;
    }
    else if (!strcmp("-5", pTzStr))
    {
        return -7;
    }
    else if (!strcmp("-6", pTzStr))
    {
        return -8;
    }
    else if (!strcmp("-7", pTzStr))
    {
        return -9;
    }
    else if (!strcmp("-8", pTzStr))
    {
        return -10;
    }
    else if (!strcmp("-9", pTzStr))
    {
        return -11;
    }
    else if (!strcmp("-10", pTzStr))
    {
        return -12;
    }
    else if (!strcmp("-11", pTzStr))
    {
        return -13;
    }
    else if (!strcmp("-12", pTzStr))
    {
        return -14;
    }
    else
    {
        return -10;
    }
}

RS_S32 GetTimeZone(const RS_S8 *pTzStr)
{
    if (!strcmp("+14", pTzStr) || !strcmp("+14:00", pTzStr))
    {
        return 34;
    }
    else if (!strcmp("+13", pTzStr) || !strcmp("+13:00", pTzStr))
    {
        return 33;
    }
    else if (!strcmp("+12", pTzStr) || !strcmp("+12:00", pTzStr))
    {
        return 32;
    }
    else if (!strcmp("+11", pTzStr) || !strcmp("+11:00", pTzStr))
    {
        return 31;
    }
    else if (!strcmp("+10", pTzStr) || !strcmp("+10:00", pTzStr))
    {
        return 30;
    }
    else if (!strcmp("+9:30", pTzStr) || !strcmp("+09:30", pTzStr))
    {
        return 29;
    }
    else if (!strcmp("+9", pTzStr) || !strcmp("+9:00", pTzStr) || !strcmp("+09:00", pTzStr))
    {
        return 28;
    }
    else if (!strcmp("+8", pTzStr) || !strcmp("+8:00", pTzStr) || !strcmp("+08:00", pTzStr))
    {
        return 27;
    }
    else if (!strcmp("+7", pTzStr) || !strcmp("+7:00", pTzStr) || !strcmp("+07:00", pTzStr))
    {
        return 26;
    }
    else if (!strcmp("+6:30", pTzStr) || !strcmp("+06:30", pTzStr))
    {
        return 25;
    }
    else if (!strcmp("+6", pTzStr) || !strcmp("+6:00", pTzStr) || !strcmp("+06:00", pTzStr))
    {
        return 24;
    }
    else if (!strcmp("+5:45", pTzStr) || !strcmp("+05:45", pTzStr))
    {
        return 23;
    }
    else if (!strcmp("+5:30", pTzStr) || !strcmp("+05:30", pTzStr))
    {
        return 22;
    }
    else if (!strcmp("+5", pTzStr) || !strcmp("+5:00", pTzStr) || !strcmp("+05:00", pTzStr))
    {
        return 21;
    }
    else if (!strcmp("+4:30", pTzStr) || !strcmp("+04:30", pTzStr))
    {
        return 20;
    }
    else if (!strcmp("+4", pTzStr) || !strcmp("+4:00", pTzStr) || !strcmp("+04:00", pTzStr))
    {
        return 19;
    }
    else if (!strcmp("+3:30", pTzStr) || !strcmp("+03:30", pTzStr))
    {
        return 18;
    }
    else if (!strcmp("+3", pTzStr) || !strcmp("+3:00", pTzStr) || !strcmp("+03:00", pTzStr))
    {
        return 17;
    }
    else if (!strcmp("+2", pTzStr) || !strcmp("+2:00", pTzStr) || !strcmp("+02:00", pTzStr))
    {
        return 16;
    }
    else if (!strcmp("+1", pTzStr) || !strcmp("+1:00", pTzStr) || !strcmp("+01:00", pTzStr))
    {
        return 15;
    }
    else if (!strcmp("+0:00", pTzStr) || !strcmp("+00:00", pTzStr) || !strcmp("+0", pTzStr) || !strcmp("-0", pTzStr) || !strcmp("-0:00", pTzStr) || !strcmp("-00:00", pTzStr))
    {
        return 14;
    }
    else if (!strcmp("-1", pTzStr) || !strcmp("-1:00", pTzStr) || !strcmp("-01:00", pTzStr))
    {
        return 13;
    }
    else if (!strcmp("-2", pTzStr) || !strcmp("-2:00", pTzStr) || !strcmp("-02:00", pTzStr))
    {
        return 12;
    }
    else if (!strcmp("-3", pTzStr) || !strcmp("-3:00", pTzStr) || !strcmp("-03:00", pTzStr))
    {
        return 11;
    }
    else if (!strcmp("-3:30", pTzStr) || !strcmp("-03:30", pTzStr))
    {
        return 10;
    }
    else if (!strcmp("-4", pTzStr) || !strcmp("-4:00", pTzStr) || !strcmp("-04:00", pTzStr))
    {
        return 9;
    }
    else if (!strcmp("-4:30", pTzStr) || !strcmp("-04:30", pTzStr))
    {
        return 8;
    }
    else if (!strcmp("-5", pTzStr) || !strcmp("-5:00", pTzStr) || !strcmp("-05:00", pTzStr))
    {
        return 7;
    }
    else if (!strcmp("-6", pTzStr) || !strcmp("-6:00", pTzStr) || !strcmp("-06:00", pTzStr))
    {
        return 6;
    }
    else if (!strcmp("-7", pTzStr) || !strcmp("-7:00", pTzStr) || !strcmp("-07:00", pTzStr))
    {
        return 5;
    }
    else if (!strcmp("-8", pTzStr) || !strcmp("-8:00", pTzStr) || !strcmp("-08:00", pTzStr))
    {
        return 4;
    }
    else if (!strcmp("-9", pTzStr) || !strcmp("-9:00", pTzStr) || !strcmp("-09:00", pTzStr))
    {
        return 3;
    }
    else if (!strcmp("-10", pTzStr) || !strcmp("-10:00", pTzStr))
    {
        return 2;
    }
    else if (!strcmp("-11", pTzStr) || !strcmp("-11:00", pTzStr))
    {
        return 1;
    }
    else if (!strcmp("-12", pTzStr) || !strcmp("-12:00", pTzStr))
    {
        return 0;
    }
    else
    {
        return -10;
    }
}

RS_BOOL MakeDirectory(const RS_S8 *directory)
{
    RS_S8 tmp[256], *StartPtr, *EndPtr;
    RS_U32 len;
    RS_BOOL MakeFlag = RS_TRUE;
    RS_S8 DirTemp[256];

    if ((directory == NULL) || (*(directory + 0) != '/') || (strlen(directory) >= 256))
    {
        return RS_FALSE; // pointer is null or the directory is not an absolute directory
    }
    if (*(directory + 1) == '\0')
    {
        return RS_TRUE; // mkdir "/",so return directly
    }
    StartPtr = (RS_S8 *)directory + 1; // skip the root directory '/'
    while ((EndPtr = strstr(StartPtr, "/")) != NULL)
    {
        if ((EndPtr - StartPtr) == 0)
        {
            return RS_FALSE; // two '/',i.e:"/test//test"
        }
        StartPtr = EndPtr + 1;
        if (*StartPtr == '\0')
        {
            break;
        }
    }

    rs_strcpy_s(DirTemp, sizeof(DirTemp), directory);
    if (*(DirTemp + strlen(DirTemp) - 1) == '/')
    {
        *(DirTemp + strlen(DirTemp) - 1) = '\0'; // the directory is end with '/',replace it with '\0'
    }

    StartPtr = DirTemp + 1; // skip the root directory '/'
    tmp[0] = '/';
    tmp[1] = '\0';
    while ((EndPtr = strstr(StartPtr, "/")) != NULL)
    {
        len = EndPtr - StartPtr;
        if (len > 0)
        {
            strncat_s(tmp, sizeof(tmp), StartPtr, len);
            if ((mkdir(tmp, 0777) < 0) && (errno != EEXIST)) // directory is exist,so make failed
            {
                MakeFlag = RS_FALSE; // make failed
                break;
            }
            StartPtr = EndPtr + 1;
            if (*StartPtr == '\0')
            {
                break;
            }
            strcat_s(tmp, sizeof(tmp), "/");
        }
        else
        {
            MakeFlag = RS_FALSE;
            break;
        }
    }

    if (EndPtr == NULL)
    {
        if ((mkdir(DirTemp, 0777) < 0) && (errno != EEXIST))
        {
            MakeFlag = RS_FALSE;
        }
    }

    return MakeFlag;
}

 
const RS_S8 *MainBoardTypeStr[] =
    {
        "RS-CM-119A",
        "RS-CM-127B", // 1
        "RS-CM-131B",
        "RS-CM-137A",
        "RS-CM-119B",
        "RS-CM-137B",
        "RS-CM-138C",
        "RS-CM-154A",
        "RS-CM-155A",
        "RS_CM_182A",
        "MBMAX",
};

static const RS_S8 *lang_strs[] = {
    "CHS", // 0
    "CHT",
    "CSY",
    "DAN",
    "ENU",
    "FIN",
    "FRA",
    "DEU",
    "ELL",
    "HEB",
    "HUN", // 10
    "ITA",
    "JPN",
    "PLK",
    "PTG",
    "RUS",
    "ESN",
    "THA",
    "SLV",
    "ROM",
    "BRG", // 20
    "ARA",
    "HIN",
    "VIE",
    "HOL",
    "TUR",
    "POS",
    "SVE",
    "KOR",
    "IND",
    "PTB",
    "FLM", // 31
    "UKA",
    "SLK",
};

int IpcChnToSdkDevId(int s32Chn)
{
#ifdef __PLATFORM_MTK_SSC369G__
    if ((s32Chn == 2) || (s32Chn == 3))
    {
        return 1;
    }
#endif

    return 0;
}

int IpcChnToSdkChnId(int s32Chn)
{
#if defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
    if (s32Chn == 0)
    {
        return 0;
    }
    else if (s32Chn == 1)
    {
        return 1;
    }
    else if (s32Chn == 2)
    {
        return 4;
    }
    else if (s32Chn == 3)
    {
        return 5;
    }
#endif

    return 0;
}

RS_S32 GetMainBoardIndex(const RS_S8 *pStr)
{
    RS_S32 i = 0;
    for (i = 0; i < BOARD_MAX; i++)
    {
        if (0 == strcmp(pStr, MainBoardTypeStr[i]))
        {
            return i;
        }
    }

    return -1;
}

RS_S32 GetCustomerNameStr(RS_S8 *pStr, RS_S32 num, int str_sz)
{
    if (num >= CUSTOMER_MAX)
    {
        return -1;
    }
    rs_strcpy_s(pStr, str_sz, CustomerName[num]);
    return 0;
}

/*                  ，
pFunctionCode:      ,Length:     ,BitIndex:     bit */
RS_BOOL CheckFunctionBit(RS_S8 *pFunctionCode, RS_U32 Length, RS_U32 BitIndex)
{
    if (BitIndex >= Length * 8)
    {
        return RS_FALSE;
    }

    RS_S32 ByteIndex = BitIndex / 8;
    RS_S32 NewBitIndex = BitIndex % 8;
    if ((pFunctionCode[ByteIndex] & (1 << NewBitIndex)) > 0)
    {
        return RS_TRUE;
    }
    else
    {
        return RS_FALSE;
    }
}
 
RS_VOID U64toStr(RS_U64 &Code, RS_S8 *CodeStr)
{
    for (RS_S32 i = 0; i < 8; i++)
    {
        CodeStr[i] = (Code >> 8 * i) & 0xff;
    }
}

RS_VOID StrtoU64(RS_S8 *CodeStr, RS_U64 &Code)
{
    RS_U64 TmpCode = 0;

    for (RS_S32 i = 0; i < 8; i++)
    {
        TmpCode = ((RS_U64)CodeStr[i] << 8 * i);
        Code = TmpCode | Code;
    }
}
/*           ,          
pStr     :4byte for Custom,4byte for CurLang,16byte for Language*/
RS_BOOL GetCustomAndLang(RS_S8 *pStr, RS_U32 *pCustom, RS_U32 *pCurLang, RS_U32 *pLanguage, RS_U32 *pLanguageExtend)
{
    RS_S8 StrCustom[8] = {0};
    RS_S8 StrCurLang[8] = {0};
    RS_S8 StrLanguage[24] = {0};
    RS_S8 StrLanguageExtend[24] = {0};
    RS_U64 Temp = 1;
    if (pStr == NULL)
    {
        return RS_FALSE;
    }
	
	if (strlen(pStr) == 0)
    {
    	DEBUG("custometype is empty, use default value");
    	*pCustom = _IE_CUSTOMER_;
	    *pCurLang = LANGUAGE_ENGLISH;
	    *pLanguage = LANGUAGE_MASK;
	    *pLanguageExtend = LANGUAGE_MASK_EX;
		return RS_TRUE;
	}
    char *new_ptr = pStr;
    if ((memcmp("0x", pStr, 2) == 0) || (memcmp("0X", pStr, 2) == 0))
    {
        DEBUG("custometype has an 0x or oX");
        new_ptr = pStr + 2; 
    }
    rs_memcpy_s(StrCustom, sizeof(StrCustom), new_ptr, 4);
    rs_memcpy_s(StrCurLang, sizeof(StrCurLang), new_ptr + 4, 4);
    rs_memcpy_s(StrLanguage, sizeof(StrLanguage), new_ptr + 8, 8);
    rs_memcpy_s(StrLanguageExtend, sizeof(StrLanguageExtend), new_ptr + 16, 8);

    DEBUG("Custom=%s,CurLang=%s,Language=%s,LanguageExtend=%s\n", StrCustom, StrCurLang, StrLanguage, StrLanguageExtend);
    sscanf(StrCustom, "%x", pCustom);
    sscanf(StrCurLang, "%x", pCurLang);
    sscanf(StrLanguage, "%x", pLanguage);
    sscanf(StrLanguageExtend, "%x", pLanguageExtend);

    if ((*pCustom >= CUSTOMER_MAX) || (*pCurLang >= LANGUAGE_MAX) || ((*pLanguageExtend) >= (Temp << LANGUAGE_MAX)))

    {
        return RS_FALSE;
    }
    return RS_TRUE;
}

RS_BOOL RotateRect(const Rect_t *pSrcRect, RS_U8 Mirror, RS_U8 Flip, RS_U8 Rotate, Rect_t *pDstRect)
{
    const Size_t tsize = {704, 576};

    Rect_t sttmpRect = {0};

    sttmpRect.X = pSrcRect->X;
    sttmpRect.Y = pSrcRect->Y;
    sttmpRect.Width = pSrcRect->Width;
    sttmpRect.Height = pSrcRect->Height;

    switch (Rotate)
    {
    case 3:
    {
    }
    break;
    case 2:
    {
        if ((0 == Mirror) && (0 == Flip))
        {
            sttmpRect.X = tsize.w - pSrcRect->X - pSrcRect->Width;
            sttmpRect.Y = tsize.h - pSrcRect->Y - pSrcRect->Height;
        }
        else if ((1 == Mirror) && (0 == Flip))
        {
            sttmpRect.Y = tsize.h - pSrcRect->Y - pSrcRect->Height;
        }
        else if ((0 == Mirror) && (1 == Flip))
        {
            sttmpRect.X = tsize.w - pSrcRect->X - pSrcRect->Width;
        }
        else if ((1 == Mirror) && (1 == Flip))
        {
        }
    }
    break;
    case 1:
    {
    }
    break;
    default:
    case 0:
    {
        if ((0 == Mirror) && (0 == Flip))
        {
        }
        else if ((1 == Mirror) && (0 == Flip))
        {
            sttmpRect.X = tsize.w - pSrcRect->X - pSrcRect->Width;
        }
        else if ((0 == Mirror) && (1 == Flip))
        {
            sttmpRect.Y = tsize.h - pSrcRect->Y - pSrcRect->Height;
        }
        else if ((1 == Mirror) && (1 == Flip))
        {
            sttmpRect.X = tsize.w - pSrcRect->X - pSrcRect->Width;
            sttmpRect.Y = tsize.h - pSrcRect->Y - pSrcRect->Height;
        }
    }
    break;
    }

    pDstRect->X = sttmpRect.X;
    pDstRect->Y = sttmpRect.Y;
    pDstRect->Width = sttmpRect.Width;
    pDstRect->Height = sttmpRect.Height;
    return RS_TRUE;
}

RS_BOOL RotateRect(const Rect_t *pSrcRect, RS_U8 Rotate, Rect_t *pDstRect)
{
    Size_t tsize;
    Size_t stCurSize;
    Rect_t Rect = {0};
    RS_S32 tmpX;
    RS_S32 tmpY;
    RS_S32 tmpW;
    RS_S32 tmpH;
    tsize.w = 704;
    tsize.h = 576;
    stCurSize.w = 704;
    stCurSize.h = 576;

    Rect.X = pSrcRect->X;
    Rect.Y = pSrcRect->Y;
    Rect.Width = pSrcRect->Width;
    Rect.Height = pSrcRect->Height;

    if (Rotate == 1)
    {
        stCurSize.w = tsize.h;
        stCurSize.h = tsize.w;
        tmpX = pSrcRect->X;
        tmpY = pSrcRect->Y;
        tmpW = pSrcRect->Width;
        tmpH = pSrcRect->Height;
        Rect.X = (tsize.h - tmpH - tmpY); // tmpY;
        Rect.Y = tmpX;                    //(tsize.w - tmpX - tmpW);
        Rect.Width = tmpH;
        Rect.Height = tmpW;
    }
    else if (Rotate == 2)
    {
        Rect.X = tsize.w - pSrcRect->X - pSrcRect->Width;
        Rect.Y = tsize.h - pSrcRect->Y - pSrcRect->Height;
    }
    else if (Rotate == 3)
    {
        stCurSize.w = tsize.h;
        stCurSize.h = tsize.w;
        tmpX = pSrcRect->X;
        tmpY = pSrcRect->Y;
        tmpW = pSrcRect->Width;
        tmpH = pSrcRect->Height;
        Rect.X = tmpY; // tmpY;
        Rect.Y = (tsize.w - tmpX - tmpW);
        Rect.Width = tmpH;
        Rect.Height = tmpW;
    }

    pDstRect->X = Rect.X * tsize.w / stCurSize.w;
    pDstRect->Y = Rect.Y * tsize.h / stCurSize.h;
    pDstRect->Width = Rect.Width * tsize.w / stCurSize.w;
    pDstRect->Height = Rect.Height * tsize.h / stCurSize.h;
    return RS_TRUE;
}

RS_S32 GetGateWayFromFile(RS_U8 *pu8GateWay, const RS_S8 *ps8key)
{
    if (!pu8GateWay || !ps8key)
    {
        return -1;
    }

    const RS_S8 cs8SegCha[] = "\n";
    RS_S32 s32FileFd = 0;
    RS_S8 s8TmpBuff[1024] = {0};
    RS_S8 *ps8Str1 = NULL, *ps8Str2 = NULL;
    RS_S8 s8GateWay[11] = "0x";
    RS_SLONG slGateWay = 0L;
    int res = read(s32FileFd, s8TmpBuff, sizeof(s8TmpBuff));
    
    if (((s32FileFd = open("/proc/net/route", O_RDONLY)) >= 0) && (res > 0))
    {
        if(res < 1024)
        {
            s8TmpBuff[res] = '\0';
        }
        else
        {
            s8TmpBuff[1023] = '\0';
        }
        ps8Str1 = strtok(s8TmpBuff, cs8SegCha);
        while (NULL != ps8Str1)
        {
            ps8Str2 = strstr(ps8Str1, ps8key);
            if (ps8Str2 != NULL)
            {
                if (memcmp(ps8Str2 + strlen(ps8key) + 1, "00000000", strlen("00000000")) == 0)
                {
                    rs_strncpy_s(&s8GateWay[2], sizeof(s8GateWay) - 2, (ps8Str2 + strlen(ps8key) + 1 + strlen("00000000") + 1), sizeof(s8GateWay) - 3);
                    slGateWay = strtoul(s8GateWay, NULL, 16);
                    pu8GateWay[0] = (RS_U8)(slGateWay & 0xff);
                    pu8GateWay[1] = (RS_U8)(slGateWay >> 8 & 0xff);
                    pu8GateWay[2] = (RS_U8)(slGateWay >> 16 & 0xff);
                    pu8GateWay[3] = (RS_U8)(slGateWay >> 24 & 0xff);

                    close(s32FileFd);
                    return 0;
                }
            }
            ps8Str1 = strtok(NULL, cs8SegCha);
        }
    }

    close(s32FileFd);
    return -1;
}

RS_BOOL GetPppoePtpIP(RS_U8 *pu8IP)
{
    if (!pu8IP)
        return RS_FALSE;
	char proc_name[256] = {"ifconfig ppp0| awk -F 'P-t-P:' 'NR==2{print $2}' | awk -F 'Mask:' '{print $1}'"};
    FILE *fp = popen(proc_name, "r");
    if (fp == NULL)
        return RS_FALSE;

    RS_S8 getIP[16] = {0};
    RS_S32 readSize = fread(getIP, 1, sizeof(getIP) - 1, fp);
    getIP[15] = '\0';
    std::string strGetIP = getIP;
    RS_BOOL ret = (RS_BOOL)stringToIP(strGetIP, pu8IP);
    pclose(fp);

    return ret;
}

/********************************************************************************************
 *
 *	function name: MotionHalfTransformation
 *	@return value:	RS_TRUE: SUCCESS ;;; RS_FALSE: FAILED
 *	@param:		pU8small: 	IE or NVR motion BlockRegion.RegionSetting3531
 *				pU8big:	  	param.RegionSetting
 *				direction:	RS_TRUE:	pU8small ---> pU8big
 *							RS_FALSE:	pU8big   ---> pU8small
 *
 *	@commentate:
 
 *
 *	@author:	adrian @ 180625
 *
 ********************************************************************************************/

RS_BOOL MotionHalfTransformation(RS_U8 *pU8small, RS_U8 *pU8big, RS_BOOL direction)
{
    if (!pU8small || !pU8big)
    {
        DEBUG("nun ptr!!!\n");
        return RS_FALSE;
    }

    if (direction) // small --> big
    {
        RS_S32 smallRow = 0, smallCol = 0;
        RS_U8 bitValue = 0;
        for (RS_S32 row = 0; row < MOTION_VBLOCK; row += 2)
        {
            for (RS_S32 col = 0; col < MOTION_HBLOCK; col += 2)
            {
                bitValue = (pU8small[(smallCol + MOTION_HBLOCK / 2 * smallRow) / 8] >> ((smallCol + MOTION_HBLOCK / 2 * smallRow) % 8)) & 1;

                if (bitValue)
                {
                    pU8big[(col + MOTION_HBLOCK * row) / 8] |= bitValue << ((col + MOTION_HBLOCK * row) % 8);
                    pU8big[(col + MOTION_HBLOCK * row) / 8] |= bitValue << ((col + 1 + MOTION_HBLOCK * row) % 8);
                    pU8big[(col + MOTION_HBLOCK * (row + 1)) / 8] |= bitValue << ((col + MOTION_HBLOCK * (row + 1)) % 8);
                    pU8big[(col + MOTION_HBLOCK * (row + 1)) / 8] |= bitValue << ((col + 1 + MOTION_HBLOCK * (row + 1)) % 8);
                }
                else
                {
                    if (smallCol % 2 == 0)
                    {
                        pU8big[(col + MOTION_HBLOCK * row) / 8] &= bitValue << ((col + MOTION_HBLOCK * row) % 8);
                        pU8big[(col + MOTION_HBLOCK * row) / 8] &= bitValue << ((col + 1 + MOTION_HBLOCK * row) % 8);
                        pU8big[(col + MOTION_HBLOCK * (row + 1)) / 8] &= bitValue << ((col + MOTION_HBLOCK * (row + 1)) % 8);
                        pU8big[(col + MOTION_HBLOCK * (row + 1)) / 8] &= bitValue << ((col + 1 + MOTION_HBLOCK * (row + 1)) % 8);
                    }
                    else
                    {
                        pU8big[(col + MOTION_HBLOCK * row) / 8] ^= bitValue << ((col + MOTION_HBLOCK * row) % 8);
                        pU8big[(col + MOTION_HBLOCK * row) / 8] ^= bitValue << ((col + 1 + MOTION_HBLOCK * row) % 8);
                        pU8big[(col + MOTION_HBLOCK * (row + 1)) / 8] ^= bitValue << ((col + MOTION_HBLOCK * (row + 1)) % 8);
                        pU8big[(col + MOTION_HBLOCK * (row + 1)) / 8] ^= bitValue << ((col + 1 + MOTION_HBLOCK * (row + 1)) % 8);
                    }
                }

                smallCol++;
                if (smallCol >= MOTION_HBLOCK / 2)
                {
                    smallRow++;
                    smallCol = 0;
                }
            }
        }
    }
    else //  big  --> small
    {
        RS_S32 smallRow = 0, smallCol = 0;
        RS_U8 bitValue = 0;
        for (RS_S32 row = 0; row < MOTION_VBLOCK; row += 2)
        {
            for (RS_S32 col = 0; col < MOTION_HBLOCK; col += 2)
            {
                bitValue = (((pU8big[(col + MOTION_HBLOCK * row) / 8] >> ((col + MOTION_HBLOCK * row) % 8)) & 1) ||
                            ((pU8big[(col + MOTION_HBLOCK * row) / 8] >> ((col + 1 + MOTION_HBLOCK * row) % 8)) & 1) ||
                            ((pU8big[(col + MOTION_HBLOCK * (row + 1)) / 8] >> ((col + MOTION_HBLOCK * (row + 1)) % 8)) & 1) ||
                            ((pU8big[(col + MOTION_HBLOCK * (row + 1)) / 8] >> ((col + 1 + MOTION_HBLOCK * (row + 1)) % 8)) & 1))
                               ? 1
                               : 0;

                if (bitValue)
                {
                    pU8small[(smallCol + MOTION_HBLOCK / 2 * smallRow) / 8] |= bitValue << ((smallCol + MOTION_HBLOCK / 2 * smallRow) % 8);
                }
                else
                {
                    pU8small[(smallCol + MOTION_HBLOCK / 2 * smallRow) / 8] ^= bitValue << ((smallCol + MOTION_HBLOCK / 2 * smallRow) % 8);
                }

                smallCol++;
                if (smallCol >= MOTION_HBLOCK / 2)
                {
                    smallRow++;
                    smallCol = 0;
                }
            }
        }
    }

    return RS_TRUE;
}


RS_S32 Write_File(const char *path, char *data, unsigned int dataLen)
{
    if (NULL == path || NULL == data || dataLen < 0)
    {
        CDEBUG(DBG_COLOR_RED, "*---[path error]---*");
        return -1;
    }

    FILE *s32FileFd;
    if (((s32FileFd = fopen(path, "wb+")) != NULL))
    {
        int readNul = fwrite(data, dataLen, 1, s32FileFd);
        if (readNul >= 0)
        {
            fclose(s32FileFd);
            return readNul;
        }
        fclose(s32FileFd);
    }

    return -1;
}

RS_S32 ReadData(const RS_S32 fd, RS_VOID *pBuffer, const RS_S32 length, timeval timeOut)
{
    if (fd < 0 || !pBuffer || length == 0)
    {
        DEBUG("ReadData param error!");
        return -1;
    }
    timeval tmo = {0};
    fd_set set;
    RS_S32 ret = 0;
SEL_AGAIN:
    FD_ZERO(&set);
    FD_SET(fd, &set);
    tmo = timeOut;
    ret = select(fd + 1, &set, NULL, NULL, &tmo);
    if (ret < 0)
    {
        DEBUG("ReadData select error!\n");
        perror("\n");
        return 0;
    }
    if (ret == 0)
    {
        /*fprintf(stderr,"[%s]L:%d,fd = %d, pthread = %lu, ret = %d\n",
            __func__, __LINE__, fd, pthread_self(), ret);
        fflush(stderr);*/
        goto SEL_AGAIN;
    }

    RS_S32 len = 0;

    while (len != length)
    {
        RS_S32 readLen = recv(fd, (RS_S8 *)pBuffer + len, length - len, 0);
        if (readLen <= 0)
        {
            if (errno == EINTR || errno == EAGAIN)
            {
                continue;
            }

            if (0 == readLen)
            {
                // DEBUG("client socket was closed!");
                return 0;
            }
            else
            {
                DEBUG("ReadData error!");
                return -1;
            }
        }
        len += readLen;
    }
    return len;
}

RS_S32 WriteData(const RS_S32 fd, const RS_VOID *pBuffer, const RS_S32 length, timeval timeOut)
{
    if (fd < 0 || !pBuffer || length == 0)
    {
        DEBUG("WriteData param error!");
        return -1;
    }

    fd_set set;
    FD_ZERO(&set);
    FD_SET(fd, &set);
    if (select(fd + 1, NULL, &set, NULL, &timeOut) <= 0 || !FD_ISSET(fd, &set))
    {
        DEBUG("WriteData select time out!");
        return -1;
    }

    RS_S32 len = 0;
    while (len != length)
    {
        RS_S32 writeLen = send(fd, (RS_S8 *)pBuffer + len, length - len, 0);
        if (writeLen <= 0)
        {
            if (errno == EINTR || errno == EAGAIN)
            {
                continue;
            }
            else
            {
                DEBUG("WriteData error!");
                return -1;
            }
        }
        len += writeLen;
    }

    return len;
}
/*
  */
bool IsIpString(const std::string checkstr)
{
    using namespace std;
    if (checkstr.empty())
        return false;

    size_t pos = string::npos;
    vector<RS_S32> splitresult;

    
    if (string::npos != (pos = checkstr.find('.', 0)))
    {
        for (RS_U32 i = 0; i < checkstr.size();)
        {
            string tmpstr = checkstr.substr(i, pos - i);
            splitresult.push_back(atoi(tmpstr.c_str()));
            i = pos + 1;

            pos = checkstr.find('.', i);
            if (string::npos == pos) 
            {
                tmpstr = checkstr.substr(i, checkstr.size());
                splitresult.push_back(atoi(tmpstr.c_str()));
                break;
            }
        }
    }
    else
    {
        return false;
    }

    
    if (4 == splitresult.size())
    {
        for (RS_U32 i = 0; i < splitresult.size(); i++)
        {
            if (splitresult[i] < 0 || splitresult[i] > 255)
                return false;
        }
        return true;
    }
    else
    {
        return false;
    }
}

RS_VOID ipv4ToIpv6(RS_S8 *ipv4Address, RS_S8 *ipv6Address)
{
    RS_S8 ipv4Addr[16];
    RS_S8 ipv6Addr[32];
    inet_ntop(AF_INET, ipv4Address, ipv4Addr, INET_ADDRSTRLEN);
    rs_sprintf_s(ipv6Addr, sizeof(ipv6Addr), "::ffff:%s", ipv4Addr);
    inet_pton(AF_INET6, ipv6Addr, ipv6Address);
}

RS_S32 GetGMTTimeZoneStr(RS_S32 tz , RS_S8* pTzStr, RS_U32 strLen)
{
    if (tz < -14 || tz > 20)
    {
        DEBUG("timezone para err\n");
        return -1;
    }
    if (tz < 0) /* GMT-12---GMT-1 */
    {
        if (tz <= -7)
        {
            tz = -2 - tz;
            rs_sprintf_s(pTzStr, strLen, "GMT-%d:00", tz);
        }
        else
        {
            switch (tz)
            {
            case -6:
                rs_sprintf_s(pTzStr, strLen, "GMT-4:30");
                break;
            case -5:
                rs_sprintf_s(pTzStr, strLen, "GMT-4:00");
                break;
            case -4:
                rs_sprintf_s(pTzStr, strLen, "GMT-3:30");
                break;
            default:
                rs_sprintf_s(pTzStr, strLen, "GMT-%d:00", -tz);
                break;
            }
        }
    }
    else /* GMT + 0 ---GMT+13*/
    {
        switch (tz)
        {
        case 0:
        case 1:
        case 2:
        case 3:
            rs_sprintf_s(pTzStr, strLen, "GMT+%d:00", tz);
            break;
        case 4:
            rs_sprintf_s(pTzStr, strLen, "GMT+3:30");
            break;
        case 5:
            rs_sprintf_s(pTzStr, strLen, "GMT+4:00");
            break;
        case 6:
            rs_sprintf_s(pTzStr, strLen, "GMT+4:30");
            break;
        case 7:
            rs_sprintf_s(pTzStr, strLen, "GMT+5:00");
            break;
        case 8:
            rs_sprintf_s(pTzStr, strLen, "GMT+5:30");
            break;
        case 9:
            rs_sprintf_s(pTzStr, strLen, "GMT+5:45");
            break;
        case 10:
            rs_sprintf_s(pTzStr, strLen, "GMT+6:00");
            break;
        case 11:
            rs_sprintf_s(pTzStr, strLen, "GMT+6:30");
            break;
        case 12:
        case 13:
        case 14:
            rs_sprintf_s(pTzStr, strLen, "GMT+%d:00", tz - 5);
            break;
        case 15:
            rs_sprintf_s(pTzStr, strLen, "GMT+9:30");
            break;
        default:
            rs_sprintf_s(pTzStr, strLen, "GMT+%d:00", tz - 6);
            break;
        }
    }
    return 0;
}

RS_U32 BrightnessLlevelConversion(RS_S32 Bright, RS_BOOL flag)
{
    if (flag == RS_TRUE)
    {
        switch (Bright)
        {
        case 1:
            return 25;
        case 2:
            return 50;
        case 3:
            return 75;
        case 4:
            return 100;
        case 5:
            return 128;
        case 6:
            return 155;
        case 7:
            return 180;
        case 8:
            return 205;
        case 9:
            return 230;
        case 10:
            return 255;
        default:
            return 128;
        }
    }
    else
    {
        if (Bright >= 1 && Bright <= 25)
        {
            return 1;
        }
        else if (Bright > 25 && Bright <= 50)
        {
            return 2;
        }
        else if (Bright > 50 && Bright <= 75)
        {
            return 3;
        }
        else if (Bright > 75 && Bright <= 100)
        {
            return 4;
        }
        else if (Bright > 100 && Bright <= 128)
        {
            return 5;
        }
        else if (Bright > 128 && Bright <= 155)
        {
            return 6;
        }
        else if (Bright > 155 && Bright <= 180)
        {
            return 7;
        }
        else if (Bright > 180 && Bright <= 205)
        {
            return 8;
        }
        else if (Bright > 205 && Bright <= 230)
        {
            return 9;
        }
        else if (Bright > 230 && Bright <= 255)
        {
            return 10;
        }
        else
        {
            return 5;
        }
    }
}

RS_BOOL isContainAdder(RS_U8 *top, RS_U8 *bottom, RS_U8 *addr, RS_U32 len)
{
    if (!top || !bottom || !addr || !len)
        return RS_FALSE;

    RS_U8 *pMin = top;
    RS_U8 *pMax = bottom;

    for (RS_U32 i = 0; i < len; i++)
    {
        if (top[i] > bottom[i])
        {
            pMin = bottom;
            pMax = top;
            break;
        }
    }

    for (RS_U32 i = 0; i < len; i++)
    {
        if (addr[i] < pMin[i])
            return RS_FALSE;

        if (addr[i] > pMin[i])
            break;
    }

    for (RS_U32 i = 0; i < len; i++)
    {
        if (addr[i] > pMax[i])
            return RS_FALSE;

        if (addr[i] < pMax[i])
            break;
    }
    return RS_TRUE;
}

RS_S32 doJudgingIPtype(const RS_S8 *ipaddr)
{
    struct in6_addr addr6;
    struct in_addr addr;
    if (NULL == ipaddr)
        return InvalidIP;

    if (inet_pton(AF_INET, ipaddr, (RS_VOID *)&addr) == 1)
        return Ipv4Address;
    else if (inet_pton(AF_INET6, ipaddr, (RS_VOID *)&addr6) == 1)
        return Ipv6Address;

    return InvalidIP;
}

RS_BOOL CheckMaskAdress(const RS_U8 *mask)
{
    if (!mask)
    {
        return RS_FALSE;
    }

    RS_U32 u32mask[4] = {0};
    for (RS_S32 i = 0; i < 4; i++)
    {
        u32mask[i] = mask[i];
    }

    RS_U32 maskadress = u32mask[3] + (u32mask[2] << 8) + (u32mask[1] << 16) + (u32mask[0] << 24);

    if (maskadress < 0x80000000 || maskadress >= 0xffffffff)
    {
        return RS_FALSE;
    }

    for (RS_S32 i = 31; i > 0; i--)
    {
        if (!(maskadress & (1 << i)) && (maskadress & (1 << (i - 1))))
        {
            return RS_FALSE;
        }
    }

    return RS_TRUE;
}

RS_BOOL CheckIPadress(const RS_U8 *ip, const RS_U8 *mask, const RS_U8 *gateway)
{
    if (!ip || !mask || !gateway)
    {
        return RS_FALSE;
    }

    RS_U32 u32ip[4] = {0};
    RS_U32 u32mask[4] = {0};
    RS_U32 u32gateway[4] = {0};
    for (RS_S32 i = 0; i < 4; i++)
    {
        u32ip[i] = ip[i];
        u32mask[i] = mask[i];
        u32gateway[i] = gateway[i];
    }

    RS_U32 ipadress = u32ip[3] + (u32ip[2] << 8) + (u32ip[1] << 16) + (u32ip[0] << 24);
    RS_U32 maskadress = u32mask[3] + (u32mask[2] << 8) + (u32mask[1] << 16) + (u32mask[0] << 24);
    RS_U32 gatewayip = u32gateway[3] + (u32gateway[2] << 8) + (u32gateway[1] << 16) + (u32gateway[0] << 24);

    if (ipadress == (ipadress & maskadress))
    {
        return RS_FALSE;
    }

    if (ipadress == (ipadress | ~maskadress))
    {
        return RS_FALSE;
    }

    if ((ipadress & maskadress) != (gatewayip & maskadress))
    {
        return RS_FALSE;
    }

    return RS_TRUE;
}

bool IPToString(std::string &strIP, const RS_U8 IPAddr[4])
{
    char buf[16];
    rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
    rs_sprintf_s(buf, sizeof(buf), "%03d.%03d.%03d.%03d", IPAddr[0], IPAddr[1], IPAddr[2], IPAddr[3]);
    strIP = buf;
    return true;
}

bool stringToIP(const std::string &strIP, RS_U8 IPAddr[4])
{
    if (strIP.length() >= 7 && strIP.length() <= 15)
    {
        int ret = 0;
        int ip1, ip2, ip3, ip4;
        ret = sscanf(strIP.c_str(), "%03d.%03d.%03d.%03d", &ip1, &ip2, &ip3, &ip4);
        if (ret != 4)
        {
            return false;
        }
        IPAddr[0] = (RS_U8)ip1;
        IPAddr[1] = (RS_U8)ip2;
        IPAddr[2] = (RS_U8)ip3;
        IPAddr[3] = (RS_U8)ip4;
        return true;
    }
    return false;
}

bool parseIP(std::string input)
{
    if (input.size() < 7 || input.size() > 15)
    {
        return false;
    }

    boost::xpressive::sregex *rex = NULL;

    try
    {
        static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
            std::string() +
            "(22[0-3]|2[0-1][0-9]|1[0-1][0-9]|12[0-6]|12[8-9]|1[3-9][0-9]|[1-9][0-9]|[1-9]|0[0-9][1-9]|0[1-9][0-9])[.]" +
            "(25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9][0-9]|[0-9]|0[0-9][1-9]|0[1-9][0-9]|00[0-9])[.]" +
            "(25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9][0-9]|[0-9]|0[0-9][1-9]|0[1-9][0-9]|00[0-9])[.]" +
            "(25[0-4]|2[0-4][0-9]|1[0-9][0-9]|[1-9][0-9]|[1-9]|0[0-9][1-9]|0[1-9][0-9]|00[1-9])");
        rex = &s_rex;
    }
    catch (const boost::xpressive::regex_error &e)
    {
        DEBUG("parse fail: %s.\n", e.what());
        return false;
    }

    boost::xpressive::smatch what;
    if (boost::xpressive::regex_match(input, what, *rex))
    {
        return true;
    }

    return false;
}

RS_VOID stringToIpv6(const RS_S8 *src, RS_VOID *dst, RS_S32 ipType)
{
    if (Ipv4Address == ipType)
    {
        inet_pton(AF_INET, src, dst);
    }
    else if (Ipv6Address == ipType)
    {
        inet_pton(AF_INET6, src, dst);
    }
}

bool GetMountDevInfo(const char *path, RS_U64 &total, RS_U64 &usable,
                     RS_U64 &free, char unit)
{
    struct statfs s;
    if (statfs(path, &s) != 0)
        return false;

    if (unit == 'M')
    {
        RS_U64 bsize = s.f_bsize >> 10;
        total = (bsize * s.f_blocks) >> 10;
        usable = (bsize * s.f_bfree) >> 10;
        free = (bsize * s.f_bavail) >> 10;
    }
    else if (unit == 'K')
    {
        RS_U64 bsize = s.f_bsize >> 10;
        total = (bsize * s.f_blocks);
        usable = (bsize * s.f_bfree);
        free = (bsize * s.f_bavail);
    }
    else
    {
        RS_U64 bsize = s.f_bsize;
        total = (bsize * s.f_blocks);
        usable = (bsize * s.f_bfree);
        free = (bsize * s.f_bavail);
    }
    return true;
}

bool IsRsP2pVaild(const char *iot_id)
{
    unsigned char *pstIot_id = NULL;
    ReadOnlyparam_t stReadOnlyparam = {0};

    if (iot_id == NULL)
    {
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        pstIot_id = stReadOnlyparam.rsIotId;
    }
    else
    {
        pstIot_id = (unsigned char *)iot_id;
    }
    if (strlen((char *)pstIot_id) <= 15 || strlen((char *)pstIot_id) > 128)
    {
        return false;
    }
    else
    {
        int i = 0;
        if(PROGRAM_SIGN_C3 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))   
        {
            if(i == 0 && pstIot_id[0] == 'o' && pstIot_id[1] == 'p')
            {
                i = 2;  
            }
        }
        for (; i < strlen((char *)pstIot_id); ++i)
        {
            if ((pstIot_id[i] >= 'a' && pstIot_id[i] <= 'z' && pstIot_id[i] != 'o' && pstIot_id[i] != 'l') ||
                (pstIot_id[i] >= 'A' && pstIot_id[i] <= 'Z' && pstIot_id[i] != 'O' && pstIot_id[i] != 'L') ||
                (pstIot_id[i] >= '2' && pstIot_id[i] <= '9'))
            {
                continue;
            }
            else
            {
                return false;
            }
        }
    }
    return true;
}

RS_VOID ChangeSystemTimeAndZone(const RS_U8 u8Timezone, DateTime_t &pstDatetime)
{
    RS_S8 timezonestr[128] = {
        0,
    };
    struct timeval newtime;
    rs_memset_s(&newtime, sizeof(timeval), 0, sizeof(timeval));
    if (0 != GetTimeZoneStr(u8Timezone - 14, timezonestr, sizeof(timezonestr)))
    {
        DEBUG("tz parameter err\n");
        return;
    }

    if (setenv("TZ", timezonestr, 1))
    {
        DEBUG("set tz envirment err\n");
        return;
    }
    tzset();
    gettimeofday(&newtime, NULL);

    struct tm ptm;
    localtime_r(&newtime.tv_sec,&ptm);
    pstDatetime.year = (RS_U8)(ptm.tm_year - 2000 + 1900);
    pstDatetime.month = (RS_U8)ptm.tm_mon + 1;
    pstDatetime.day = (RS_U8)ptm.tm_mday;
    pstDatetime.hour = (RS_U8)ptm.tm_hour;
    pstDatetime.minute = (RS_U8)ptm.tm_min;
    pstDatetime.second = (RS_U8)ptm.tm_sec;

    CalculateWeek(pstDatetime.year, pstDatetime.month, pstDatetime.day, &pstDatetime.week);
}

RS_VOID ExchangeMotionZone(RS_S8 buff[36][44], RS_U32 x, RS_U32 y, RS_U32 w, RS_U32 h)
{
    unsigned int s32XY[4] = {x, y, w, h}; //
    unsigned int s32ChangeXY[4] = {0};    // int x1 = 0,y1 = 0,w1 = 0,h1 = 0;

     
    for (unsigned int i = 0; i < 4; ++i)
    {
        s32ChangeXY[i] = (s32XY[i] / 16) + (s32XY[0] % 16 == 0 ? 0 : 1);
    }

    for (unsigned int j = s32ChangeXY[1]; j < ((s32ChangeXY[1] + s32ChangeXY[3]) > 30 ? 30 : (s32ChangeXY[1] + s32ChangeXY[3])); j++)
    {
        for (unsigned int n = s32ChangeXY[0]; n < ((s32ChangeXY[0] + s32ChangeXY[2]) > 44 ? 44 : (s32ChangeXY[0] + s32ChangeXY[2])); n++)
        {
            buff[j][n] = 1;
        }
    }
    return;
}

unsigned int DateTimeToU32(DateTime_t *time)
{
    unsigned int val = (unsigned int)time->year << 26 |
                       (unsigned int)time->month << 22 |
                       (unsigned int)time->day << 17 |
                       (unsigned int)time->hour << 12 |
                       (unsigned int)time->minute << 6 |
                       (unsigned int)time->second;
    return val;
}

 
bool IsInvalidchar(char *pbuf, unsigned int bufsz)
{
    for (unsigned int i = 0; i < bufsz && pbuf[i] != '\0' ; i++)
    {
        if (pbuf[i] < 32 || pbuf[i] > 126)
        {
            return true;
        }
    }
    return false;
}

void StripInvalidchar(char *pbuf, unsigned int bufsz)
{
    unsigned int i = 0, k = 0;

    for (i = 0, k = 0; (i < bufsz) && '\0' != pbuf[i] ; i++)
    {
        char tval = pbuf[i];
        if (13 == tval || 10 == tval || (tval >= 32 && tval <= 126))
        {
            pbuf[k++] = tval;
        }
    }

    k = k >= bufsz ? bufsz - 1 : k;
    pbuf[k] = '\0';
}

 
RS_VOID DumpThradeMaps(char const *func, const unsigned int line)
{
    static int mapsnum = 0;
    char path[64] = {
        0,
    };
    char s8Cmd[256] = {
        0,
    };
    unsigned int threadid = getpid();
    rs_sprintf_s(path, sizeof(path), "/proc/%d/maps", threadid);
    if (access(path, F_OK) == 0)
    {
        if (access("/tmp/SDcard/", F_OK) == 0)
        {
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cp /proc/%d/smaps /tmp/SDcard/dumpsmaps%d", threadid, mapsnum);
            Cmder::system(s8Cmd);
            DEBUG("\033[1;33m [%s]<%d>[-success-dump-maps-id[%d]-func[%s]-line[%d]-!!!-]\033[0;39m\n", __func__, __LINE__, mapsnum, func, line);
            mapsnum++;
        }
    }
    else
    {
        DEBUG("\033[1;33m [%s]<%d>[-err--no-access-!!!-]\033[0;39m\n", __func__, __LINE__);
    }
}


RS_S32 RangeMap(RS_DOUBLE x, RS_DOUBLE in_min, RS_DOUBLE in_max, RS_DOUBLE out_min, RS_DOUBLE out_max)
{
    if (out_min == out_max || in_min == in_max)
    {
        return out_min;
    }
    else if (x >= in_max)
    {
        return out_max;
    }
    else if (x <= in_min)
    {
        return out_min;
    }
    return round((x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min);
}

std::string GetChannelStr(int channel)
{
    char s8ChnName[16]{};
    rs_sprintf_s(s8ChnName, sizeof(s8ChnName), "CH%d", channel + 1);
    return s8ChnName;
}

RS_BOOL judgeVirtualframeOpen(int s32Chn)
{
    const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
    GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
    const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
    GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
    const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
    GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
#ifdef _SUPPORT_STREAM_FOURTH_
    const IpcSysJsonPara::MobileStreamParam_t *pstFourthStream = NULL;
    GetStructPtrM(pstFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
#endif

    if (pstMainStream[s32Chn].UseVideoTypePlus || pstSubStream[s32Chn].UseVideoTypePlus || pstMobileStream[s32Chn].UseVideoTypePlus)
    {
        return RS_TRUE;
    }
    else
    {
#ifdef _SUPPORT_STREAM_FOURTH_
        if (pstFourthStream[s32Chn].UseVideoTypePlus)
            return RS_TRUE;
#endif
    }
    return RS_FALSE;
}

std::string intType2String(int inType)
{
    if(inType >= E_INT_CONTROL_MAX)
    {
        return "Unknow";
    }

    switch(inType)
    {
        case E_INT_CONTROL_INTRUSION:
        {
            return "Intrusion";
        }
        case E_INT_CONTROL_LCD:
        {
            return "LCD";
        }
        case E_INT_CONTROL_SOD:
        {
            return "SOD";
        }
        case E_INT_CONTROL_CC:
        {
            return "CC";
        }
        case E_INT_CONTROL_MD:
        {
            return "MD";
        }
        case E_INT_CONTROL_DLPD:
        {
            return "PD";
        }
        case E_INT_CONTROL_DLFD:
        {
            return "FD";
        }
        case E_INT_CONTROL_HEATMAP:
        {
            return "HM";
        }
        case E_INT_CONTROL_CD:
        {
            return "CD";
        }
        case E_INT_CONTROL_QD:
        {
            return "QD";
        }
        case E_INT_CONTROL_LPD:
        {
            return "LPD";
        }
        case E_INT_CONTROL_OD:
        {
            return "VT";
        }
        case E_INT_CONTROL_REGIONENTRANCE:
        {
            return "RegionEntrance";
        }
        case E_INT_CONTROL_REGIONEXITING:
        {
            return "RegionExiting";
        }
        case E_INT_CONTROL_MULTITYPE:
        {
            return "MULTITYPE";
        }
    }
    return "Unknow";
}

bool IsSupportCorridorMode(int s32Chn)
{
    
#ifdef _SUPPORT_THERMAL_
    return false;
#endif

    if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct ||
        ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OV12895_9M ||
        ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OV12895_12M ||
        ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SP8235)
    {
        return false;
    }
    else
    {
#if (defined(__PLATFORM_MTK_SSC339G__) && !defined(_SDK_SC338Q_64M_)) || defined(__PLATFORM_AX620__) || \
    defined(_SDK_NT98528_) || defined(_SDK_NT98529_) || defined(__PLATFORM_MTK_SSC369G__) ||            \
    defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9853X__)
        if ((RS_FALSE == pIpcJParmManage().getFuncSwitch()->CGJFlag) &&
            (RS_FALSE == pIpcJParmManage().getFuncSwitch()->FishEyeEnable) &&
            (RS_FALSE == pIpcJParmManage().getFuncSwitch()->DoorBellFlag))
        {
            return true;
        }
        else
#endif
        {
            return false;
        }
    }
}

bool chkIntMutexvalue(RS_U32 mutex, int index)
{
    if(!mutex)
    {
        return false;
    }
    bool ret = false;

    switch (index)
    {
    case 0 : //PID
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_PID);
        break;
    case 1 : //LCD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_LCD);
        break;
    case 2 : //SOD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_SOD);
        break;
    case 3 : //PD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_DLPD);
        break;
    case 4 : //FD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_DLFD);
        break;
    case 5 : //CC
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_CC);
        break;
    case 6 : //SMD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_SMD);
        break;
    case 7 : //HEATMAP
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_HEATMAP);
        break;
    case 8 : //CD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_CD);
        break;
    case 9 : //QD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_QD);
        break;
    case 10 : //LPD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_LPD);
        break;
    case 11 : //OD
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_OD);
        break;
    case 12 : //INTRUSION
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_INTRUSION);
        break;
    case 13 : //REGIONENTRANCE
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_REGIONENTRANCE);
        break;
    case 14 : //REGIONEXITING
        ret = CHK_BIT_UNINT(&mutex, E_INT_CONTROL_REGIONEXITING);
        break;		
    default:
        break;
    }
    return ret;
}

RS_BOOL verifyArray(RS_U8 member)
{
    if ((member >= 'a' && member <= 'z') || (member >= 'A' && member <= 'Z') || (member >= '0' && member <= '9'))
    {
        return RS_TRUE;
    }
    return RS_FALSE;
}

RS_BOOL GetDateFromFile(const char *path, RS_U32 *outdate, int outsize)
{
    std::ifstream iFile(std::string(path), std::ios::in | std::ios::binary);
    if (!iFile.is_open())
    {
        cout << "open file error" << endl;
        return RS_FALSE;
    }

    size_t size;
    iFile.seekg(0, iFile.end);
    size = iFile.tellg();
    iFile.seekg(0, iFile.beg);

    char *buf = new char[size];
    if (nullptr == buf)
    {
        CDEBUG(DBG_COLOR_RED, "new error,mem not enough");
        return RS_FALSE;
    }

    rs_memset_s(buf, size, 0, size);

    size_t res = 0;
    size_t total = 0;
    do
    {
        iFile.read(buf + total, size - total);
        total = iFile.tellg();
    } while (total != size);

    rs_memcpy_s((char *)outdate, outsize * 4, buf, outsize * 4 > size ? size : outsize * 4);
    sleep(1);

    delete[] buf;
    iFile.close();

    return RS_TRUE;
}

void Filter_IllegalText(const std::string &input, int input_len, char *output, int output_len)
{
    std::string tmp;
    for (size_t i = 0, len = 0; i != input.length(); i += len)
    {
        unsigned char byte = (unsigned)input[i];
        if (byte >= 0xFC) // lenght 6
            len = 6;
        else if (byte >= 0xF8)
            len = 5;
        else if (byte >= 0xF0)
            len = 4;
        else if (byte >= 0xE0)
            len = 3;
        else if (byte >= 0xC0)
            len = 2;
        else
            len = 1;

        if (i + len > input.size() || i + len > output_len)
        {
            tmp = input.substr(0, i);
            rs_strcpy_s(output, output_len,tmp.c_str());
            return;
        }
    }

    rs_strcpy_s(output, output_len, input.c_str());
    return;
}

void my_custom_printf(char *tbuf, int tbuf_size, const char *format, ...) {
    va_list vArgList;
    va_start(vArgList, format);
    
    
     rs_snprintf_s(tbuf, tbuf_size, tbuf_size-1, format, vArgList);
    va_end(vArgList);
}

void LogFmtPrint(const char *pcolor, const char *pmodname, const char *pfunc, int iline, const char *format, ...)
{
    time_t now;
    struct tm tm_now;
    struct timeval tval;
    char tbuf[4096] = {0};

    gettimeofday(&tval, NULL);
    now = tval.tv_sec;
    localtime_r(&now,&tm_now);

    if (strlen(pcolor) > 0)
        fprintf(stdout, "%s", pcolor);
    fprintf(stdout, "[%s] <%s>(%d) [%d-%02d-%02d %02d:%02d:%02d.%03ld] ", pmodname, pfunc, iline, tm_now.tm_year - 100, tm_now.tm_mon + 1,
            tm_now.tm_mday, tm_now.tm_hour, tm_now.tm_min, tm_now.tm_sec, (tval.tv_usec) / 1000);

    va_list vArgList;
    va_start(vArgList, format);
    vsnprintf_s(tbuf, sizeof(tbuf), sizeof(tbuf), format, vArgList);
    va_end(vArgList);

    if (strlen(pcolor) > 0)
        fprintf(stdout, "%s%s\r\n", tbuf, "\033[0m");
    else
        fprintf(stdout, "%s\r\n", tbuf);

    fflush(stdout);
}

CMutLock::CMutLock()
{
    pthread_mutex_init(&m_lock, NULL);
}

CMutLock::~CMutLock()
{
    pthread_mutex_destroy(&m_lock);
}

RS_VOID CMutLock::MutLock()
{
    pthread_mutex_lock(&m_lock);
}

RS_VOID CMutLock::UnMutLock()
{
    pthread_mutex_unlock(&m_lock);
}

CObjectLock::CObjectLock(CMutLock *pMutLock) : m_pMutLock(pMutLock)
{
    m_pMutLock->MutLock();
}

CObjectLock::~CObjectLock()
{
    m_pMutLock->UnMutLock();
}

/*
 
 
      pu8IpAddr --         ，    unsigned char    ，      >=4
*/
bool NetParamStringToArray(const std::string sIpAddr, unsigned char *pu8IpAddr)
{
    bool bResult = false;

    if (pu8IpAddr)
    {
        int ret = inet_pton(AF_INET, sIpAddr.c_str(), pu8IpAddr);
        bResult = (ret > 0) ? true : false;
    }

    return bResult;
}

/*
 
 
 
*/
std::string NetParamArrayToString(const unsigned char *pu8IpAddr)
{
    char s8Out[16]{};

    if (pu8IpAddr)
    {
        inet_ntop(AF_INET, pu8IpAddr, s8Out, INET_ADDRSTRLEN);
    }

    return s8Out;
}

 
bool IsNetworkInterfaceExists(const std::string& interfaceName)
{
    std::string devicePath = "/sys/class/net/" + interfaceName;
    if (access(devicePath.c_str(), F_OK) == 0)
    {
        return true; 
    }

    return false;
}

/*
 
 
          2、   、"%d.%d.%d.%d"       string   
*/
std::string GetDevIpAddr(unsigned char *pu8IpAddr, const char *ps8Peth)
{
    std::string sIpAddr;
    if(!IsNetworkInterfaceExists(ps8Peth)) 
    {
        CDEBUG(DBG_COLOR_RED, "$$$$$ ps8Peth:[%s] no exist, return null", ps8Peth);
        return sIpAddr;
    }

    struct ifreq ifr;
    rs_memset_s(&ifr, sizeof(struct ifreq), 0, sizeof(struct ifreq));
    char s8IpAddr[32] = {0};
    bool ret = false;

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd == -1)
    {
        CDEBUG(DBG_COLOR_RED, "socket failed, err:%s", strerror(errno));
        return sIpAddr;
    }
    
    rs_strcpy_s(ifr.ifr_name, sizeof(ifr.ifr_name), ps8Peth);
    if (ioctl(sockfd, SIOCGIFADDR, &ifr) == 0)
    {
        struct sockaddr_in *sin = (struct sockaddr_in *)&ifr.ifr_addr;

        rs_strncpy_s(s8IpAddr, sizeof(s8IpAddr), inet_ntoa(sin->sin_addr), sizeof(s8IpAddr));
        sIpAddr = s8IpAddr;
        if (pu8IpAddr)
        {
            ret = NetParamStringToArray(sIpAddr, pu8IpAddr);
            if(false == ret)
            {
                DEBUG("NetParamStringToArray called failure: %s", sIpAddr.c_str());
            }
        }
        
    }
    
    close(sockfd);
    return sIpAddr;
}

/*
 
 
          2、   、"%d.%d.%d.%d"       string   
*/
std::string GetDevNetMask(unsigned char *pu8NetMask, const char *ps8Peth)
{
    std::string sNetMask;
    struct ifreq ifr
    {
    };
    char s8NetMask[32] = {0};

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd == -1)
    {
        CDEBUG(DBG_COLOR_RED, "socket failed, err:%s", strerror(errno));
        return sNetMask;
    }

    rs_strcpy_s(ifr.ifr_name, sizeof(ifr.ifr_name), ps8Peth);

    if (ioctl(sockfd, SIOCGIFNETMASK, &ifr) == 0)
    {
        struct sockaddr_in *sin = (struct sockaddr_in *)&ifr.ifr_broadaddr;
        sNetMask = inet_ntoa(sin->sin_addr);

        if (pu8NetMask)
        {
            NetParamStringToArray(sNetMask, pu8NetMask);
        }
    }

    close(sockfd);
    return sNetMask;
}

/*
 
 
          2、   、"%d.%d.%d.%d"       string   
*/
std::string GetDevGateWay(unsigned char *pu8GateWay, const char *ps8Peth)
{
    std::string sGateWay;
    char s8ReadData[1024] = {0};

    int fd = open("/proc/net/route", O_RDONLY);
    if (fd < 0)
    {
        CDEBUG(DBG_COLOR_RED, "open failed, err:%s", strerror(errno));
        return sGateWay;
    }

    int s32ReadSize = read(fd, s8ReadData, sizeof(s8ReadData));
    if (s32ReadSize <= 0)
    {
        CDEBUG(DBG_COLOR_RED, "read failed, err:%s", strerror(errno));
        close(fd);
        return sGateWay;
    }

    close(fd);
    if(s32ReadSize < 1024)
    {
        s8ReadData[s32ReadSize] = '\0';
    }
    else
    {
        s8ReadData[1023] = '\0';
    }
    
    char *ps8Str1 = strtok(s8ReadData, "\n");

    while (NULL != ps8Str1)
    {
        char *ps8Str2 = strstr(ps8Str1, ps8Peth);

        if (ps8Str2 != NULL)
        {
            if (memcmp(ps8Str2 + strlen(ps8Peth) + 1, "00000000", strlen("00000000")) == 0)
            {
                unsigned char u8GateWay[4] = {0};
                char s8GateWay[32] = "0x";

                rs_strncpy_s(&s8GateWay[2], sizeof(s8GateWay) - 2, (ps8Str2 + strlen(ps8Peth) + 1 + strlen("00000000") + 1), sizeof(s8GateWay) - 3);

                long slGateWay = strtoul(s8GateWay, NULL, 16);
                u8GateWay[0] = (unsigned char)(slGateWay & 0xff);
                u8GateWay[1] = (unsigned char)(slGateWay >> 8 & 0xff);
                u8GateWay[2] = (unsigned char)(slGateWay >> 16 & 0xff);
                u8GateWay[3] = (unsigned char)(slGateWay >> 24 & 0xff);

                rs_memset_s(s8GateWay, sizeof(s8GateWay), 0, sizeof(s8GateWay));
                rs_sprintf_s(s8GateWay, sizeof(s8GateWay), "%d.%d.%d.%d", u8GateWay[0], u8GateWay[1], u8GateWay[2], u8GateWay[3]);

                sGateWay = s8GateWay;

                if (pu8GateWay)
                {
                    rs_memcpy_s(pu8GateWay, 4, u8GateWay, 4);
                }

                break;
            }
        }

        ps8Str1 = strtok(NULL, "\n");
    }

    return sGateWay;
}

/*
 
 
          2、   、"%02X-%02X-%02X-%02X-%02X-%02X"       string   
*/
std::string GetDevMacAddr(unsigned char *pu8MacAddr, const char *ps8Peth)
{
    std::string sMacAddr;
    struct ifreq ifr
    {
    };
    char s8MacAddr[32]{};

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd == -1)
    {
        CDEBUG(DBG_COLOR_RED, "socket failed, err:%s", strerror(errno));
        return sMacAddr;
    }

    rs_strcpy_s(ifr.ifr_name, sizeof(ifr.ifr_name), ps8Peth);

    if (ioctl(sockfd, SIOCGIFHWADDR, &ifr) == 0)
    {
        rs_sprintf_s(s8MacAddr, sizeof(s8MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X", ifr.ifr_hwaddr.sa_data[0], ifr.ifr_hwaddr.sa_data[1], ifr.ifr_hwaddr.sa_data[2],
                     ifr.ifr_hwaddr.sa_data[3], ifr.ifr_hwaddr.sa_data[4], ifr.ifr_hwaddr.sa_data[5]);
        sMacAddr = s8MacAddr;

        if (pu8MacAddr)
        {
            rs_memcpy_s(pu8MacAddr, 6, ifr.ifr_hwaddr.sa_data, 6);
        }
    }

    close(sockfd);
    return sMacAddr;
}

void OperateTelnet(bool bEnable)
{
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
    static bool ispflag = false;
#endif

    if (bEnable)
    {
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        if (!ispflag)
        {
            Cmder::system("/mnt/isp_demon_glibc &");
            ispflag = true;
        }
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
        Cmder::system("busybox telnetd &");
#else
        Cmder::system("telnetd &");
#endif

#ifndef __PLATFORM_MTK_SSC335X__
        if (MainThread::Instance()->m_simpleserver->StartServer("8023"))
            DEBUG("Start Simple Server success");
        else
            DEBUG("Start Simple Server failed");
#endif
    }
    else
    {
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        if (ispflag)
        {
            Cmder::system("killall -9 isp_demon_glibc");
            ispflag = false;
        }
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
        Cmder::system("ps -ef | grep telnetd | grep -v grep | awk '{print $1}' | xargs kill");
#else
        Cmder::system("killall -9 telnetd");
#endif

#ifndef __PLATFORM_MTK_SSC335X__
        if (MainThread::Instance()->m_simpleserver->StopServer())
            DEBUG("Stop Simple Server success");
        else
            DEBUG("Stop Simple Server failed");
#endif
    }

#if !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_NT9853X__)
    SdkCp::CtrlIspTool(bEnable);
#endif

#ifdef _SUPPORT_RSP2P_
    MainThread::Instance()->m_bRSP2PLogExport = bEnable ? RS_TRUE : RS_FALSE;
#endif

#if defined(_SUPPORT_COLLECTVOICE_)
    MainThread::Instance()->m_bRSTestVoice = bEnable ? RS_TRUE : RS_FALSE;
#endif

    SensorManage::Instance()->SetWebShowDebugPage(bEnable);
}

void OperateSerial(bool bEnable)
{
    if (bEnable)
    {
#ifdef __PLATFORM_NT9853X__
        Cmder::system("devmem 0x2f0110004 32 0x05");
#elif __PLATFORM_NT9852X__
        Cmder::system("devmem 0xf0290004 32 0x05");
#elif !defined(__PLATFORM_HISILICON__)
        Cmder::system("riu_w 0x0e 0x09 0x800");
#else
#ifdef _SDK_HI_3519V101_
        Cmder::system("himm 0x12100030 0xf01");
#elif defined(_SDK_HI_3516C_)
        Cmder::system("himm 0x12100030 0xf01");
#elif defined(_SDK_HI_3516D_)
        Cmder::system("himm 0x20080030  0xf01");
#elif defined(_SDK_HI_3516CV500_) || defined(_SDK_HI_3516DV300_)
        Cmder::system("himm 0x120a0030  0xf01");
#elif defined(_SDK_HI_3516EV300_) || defined(_SDK_HI_3516EV200_) || defined(_SDK_HI_3518EV300_)
        Cmder::system("himm 0x12040030 0xf01");
#else
        Cmder::system("himm 0x20080030  0xf01");
#endif
#endif
    }
    else
    {
#ifdef __PLATFORM_NT9853X__
        Cmder::system("devmem 0x2f0110004 32 0x00");
#elif __PLATFORM_NT9852X__
        Cmder::system("devmem 0xf0290004 32 0x00");
#elif !defined(__PLATFORM_HISILICON__)
        Cmder::system("riu_w 0x0e 0x09 0x00");
#else
#ifdef _SDK_HI_3519V101_
        Cmder::system("himm 0x12100030  0xd01");
#elif defined(_SDK_HI_3516C_)
        Cmder::system("himm 0x12100030 0xd01");
#elif defined(_SDK_HI_3516D_)
        Cmder::system("himm 0x20080030  0xd01");
#elif defined(_SDK_HI_3516CV500_) || defined(_SDK_HI_3516DV300_)
        Cmder::system("himm 0x120a0030 0xd01");
#elif defined(_SDK_HI_3516EV300_) || defined(_SDK_HI_3516EV200_) || defined(_SDK_HI_3518EV300_)
        Cmder::system("himm 0x12040030 0xd01");
#else
        Cmder::system("himm 0x20080030 0xd01");
#endif
#endif
    }
}


void OperateSsh(bool bEnable)
{
    if(MainThread::Instance()->GetSSHChangeState() == RS_TRUE)
    {
        MainThread::Instance()->WriteSSHHost();
        MainThread::Instance()->SetSSHChangeState(RS_FALSE);
    }
    
    if (bEnable)
    {
        Cmder::system("/mnt/sshd -f /mnt/sshd_config -h /etc/ssh/ssh_host_ed25519_key");
    }
    else
    {
        Cmder::system("killall -9 sshd*");
    }
}

 
void GetOnlineUpgradeUserNamePwd(std::string &userName, std::string &userPwd)
{
	const IpcSysJsonPara::FtpUpgradeParam_t* pFtpUpgrade = NULL;
	GetStructPtrM(pFtpUpgrade, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);

	if(0 != strlen(pFtpUpgrade->FtpPath))
	{
		userName = pFtpUpgrade->UserName;
		userPwd = pFtpUpgrade->UserPwd;
	}
}

std::string GetOnlineUpgradeURL(const std::string& filename, bool add_user_pwd)
{
	std::string userName, userPwd, url;
	const IpcSysJsonPara::FtpUpgradeParam_t* pFtpUpgrade = NULL;
	GetStructPtrM(pFtpUpgrade, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);

	GetOnlineUpgradeUserNamePwd(userName, userPwd);
	if(0 != strlen(pFtpUpgrade->FtpPath))
	{
		if(	!strncmp(pFtpUpgrade->FtpPath, "ftp://", strlen("ftp://")) || \
			!strncmp(pFtpUpgrade->FtpPath, "http://", strlen("http://")) || \
			!strncmp(pFtpUpgrade->FtpPath, "https://", strlen("https://")) || \
			!strncmp(pFtpUpgrade->FtpPath, "sftp://", strlen("sftp://")))
		{
			url = pFtpUpgrade->FtpPath;
		}
		else
		{
			url.append("ftp://");
			url.append(pFtpUpgrade->FtpAddr);
			url.append(":");
			url.append(std::to_string(pFtpUpgrade->FtpPort));
			if(pFtpUpgrade->FtpPath[0] != '/')
			{
				url.append("/");
			}
			url.append(pFtpUpgrade->FtpPath);
		}
	}
	else
	{
	#ifdef _SUPPORT_RS_CLOUD_
    if(ProductCategoryManage::Instance()->IsSupportCloud())
    {

        std::string customerCode = GetCustomerCode(1);
        const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
        GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
        url = boost::str(boost::format("https://info%1%.%2%/ipc/%3%/%4%/%5%/") \
                                    % pstConsumerInfo->area_code \
                                    % pIpcJParmManage().getFuncSwitch()->cloud_server_domain \
                                    % ((MainThread::Instance()->m_isTestPath == RS_TRUE) ? "OTA_TEST" : "OTA") \
                                    % customerCode \
                                    % pIpcJParmManage().getFuncSwitch()->cloud_ota_dirname);
    }
	#endif
	}
	
	if(url.empty())
	{
		return "";
	}

	if(url.back() != '/')
	{
		url.append("/");
	}

	
	if(MainThread::Instance()->m_isTestPath == RS_TRUE && url.find("OTA_TEST") == std::string::npos)
	{
		url.append("/test/");
	}
	
	url.append(filename);
	DEBUG("filePath:%s", url.c_str());
	
	if(add_user_pwd && !userName.empty() && !userPwd.empty())
	{
		std::size_t pos = url.find_first_of("://");
		if(pos != std::string::npos)
		{
			std::string name_pwd = userName + ":" + userPwd + "@";
			url.insert(pos + strlen("://"), name_pwd);
		}
	}
	
	return url;
}

uint64_t convert_utc_to_microsecond(const char* param) 
{
    int year, month, day, hour, minute, second;
    sscanf(param, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second);
    month--;
    day--;

    int days = 0;
    for (int begin_year = 1970; begin_year < year; begin_year++) {
        if ((begin_year % 4 == 0 && begin_year % 100 != 0) || begin_year % 400 == 0)
            days += 366;
        else
            days += 365;
    }

    static int global_rs_month[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    for (int begin_month = 0; begin_month < month; begin_month++) {
        if (begin_month == 1 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0))
            days += 29;
        else
            days += global_rs_month[begin_month];
    }
    days += day;

    uint64_t secons = (days * 24 * 60 * 60LL + hour * 60 * 60LL + minute * 60LL + second);
    secons *= 1000000;
    return secons;
}

unsigned char GetMaxChnNum()
{
    
#ifdef __PLATFORM_NT9853X__
    if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
    {
        const IpcSysJsonPara::FishEyeParam_t *pstFishEyeParam = NULL;
        GetStructPtrM(pstFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
        if (pstFishEyeParam && pstFishEyeParam->HwDecodeEnable)
        {
            if (pstFishEyeParam->DisplayMode == 2)
            {
                return 2;
            }
            else if ((pstFishEyeParam->DisplayMode == 5) || (pstFishEyeParam->DisplayMode == 6))
            {
                return 4;
            }
            else
            {
                return 1;
            }
        }
        else
        {
            return 1;
        }
    }
    else
    {
        return 1;
    }
#else
    return MAX_CHN_NUM;
#endif
}

std::vector<std::string> GetMainStreamBitrateList()
{
#ifdef _SUPPORT_URMET_BITRATE_
	std::vector<std::string> strBitrateList = {
			"256", "384", "512", "768", "1024", "1280",
	        "1536", "1664", "1792", "2048", "2304",
	        "2560", "3072", "3328", "3584", "3840",
	        "4096", "4480", "4680", "5120", "5376",
	        "6144", "7168", "8192", "10240", "12288"};
#else
	std::vector<std::string> strBitrateList = {
			"32", "48", "64", "80", "96", "128",
		    "160", "192", "224", "256", "320",
		    "384", "448", "512", "640", "768",
		    "896", "1024", "1280", "1536", "1792",
		    "2048", "4096", "5120", "6144", "8192",
		    "10240", "12288", "3072", "16384"};
#endif
	return strBitrateList;
}

std::vector<std::string> GetSubStreamBitrateList()
{
#ifdef _SUPPORT_URMET_BITRATE_
	std::vector<std::string> strBitrateList = {
				"64", "96", "128", "256", "384", "512",
                "640", "768", "896", "1024", "1280",
                "1536", "1792", "2048"};
#else
	std::vector<std::string> strBitrateList = {
				"8", "16", "24", "32", "48", "64",
                "80", "96", "128", "160", "192",
                "224", "256", "320", "384", "448",
                "512", "768", "1024", "1536", "2048",
                "3072", "4096", "5120"};
#endif
	 return strBitrateList;
}

RS_S32 get_utf8_cutlens(const std::string &utf8_str, RS_S32 cut_sz)
{
	RS_S32 t_length = 0;

	for (RS_S32 i = 0, len = 0; i != utf8_str.length(); i += len)
	{
		RS_U8 byte = utf8_str[i];

		if (byte >= 0xFC)
			len = 6;
		else if (byte >= 0xF8)
			len = 5;
		else if (byte >= 0xF0)
			len = 4;
		else if (byte >= 0xE0)
			len = 3;
		else if (byte >= 0xC0)
			len = 2;
		else
			len = 1;

		if(cut_sz>0 && t_length+len>=cut_sz)
		{
			break;
		}

		t_length += len;
	}

	return t_length;
}


bool dataHaveEndl(char *src,int srcLen)
{
	for(int i = 0;i<srcLen;i++)
	{
		if(src[i] == '\0')
		{
			return true;
		}
	}
	return false;
}

Size_t GetImageSize(Resolution_E eRes)
{
    return TABLE_NTSC_GET_SIZE_BY_RES[eRes];
}

/*          (ex:GPse0-normal,                ),  
	flag 	0:      (se0); 
			1:  GP  (se0-normal);
			2:       +    (GPse0)
			3:    (GP)*/
std::string GetCustomerCode(char flag)
{
	if(strlen(pIpcJParmManage().getFuncSwitch()->cloud_device_customer) == 0)
	{
		return "";
	}
	else
	{
		std::string str = pIpcJParmManage().getFuncSwitch()->cloud_device_customer;
		if(flag == 0)
		{
			str = str.substr(0, str.find_first_of("-"));
			if (str.length() > 2)
			{
				str = str.substr(2);
			}
			else
			{
				return "";
			}
		}
		else if(flag == 1)
		{
			if (str.length() > 2)
			{
				str = str.substr(2);
			}
			else
			{
				return "";
			}
		}
		else if(flag == 2)
		{
			str = str.substr(0, str.find_first_of("-"));
		}
		else if(flag == 3)
		{
			str = str.substr(0, 2);
		}

		return str;
	}
}

