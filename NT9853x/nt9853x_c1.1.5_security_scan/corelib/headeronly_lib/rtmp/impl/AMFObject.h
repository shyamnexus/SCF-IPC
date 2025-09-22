#ifndef __AMF_OBJECT__H__
#define __AMF_OBJECT__H__
/*
 *      Copyright (C) 2005-2008 Team XBMC
 *      http://www.xbmc.org
 *      Copyright (C) 2008-2009 Andrej Stepanchuk
 *
 *  This Program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2, or (at your option)
 *  any later version.
 *
 *  This Program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with RTMPDump; see the file COPYING.  If not, write to
 *  the Free Software Foundation, 675 Mass Ave, Cambridge, MA 02139, USA.
 *  http://www.gnu.org/copyleft/gpl.html
 *
 */

#include <string.h>
#include <iostream>
#include <stdio.h>

#ifdef _WIN32
#include <WinSock2.h>
#pragma comment(lib,"ws2_32.lib")
#elif __linux__
#include <arpa/inet.h>
#endif




#define __bswap_32(x) \
     ((((x) & 0xff000000) >> 24) | (((x) & 0x00ff0000) >>  8) |               \
     (((x) & 0x0000ff00) <<  8) | (((x) & 0x000000ff) << 24))

#define __bswap_64(x) \
     ((((x) & 0xff00000000000000ull) >> 56)                                   \
      | (((x) & 0x00ff000000000000ull) >> 40)                                 \
      | (((x) & 0x0000ff0000000000ull) >> 24)                                 \
      | (((x) & 0x000000ff00000000ull) >> 8)                                  \
      | (((x) & 0x00000000ff000000ull) << 8)                                  \
      | (((x) & 0x0000000000ff0000ull) << 24)                                 \
      | (((x) & 0x000000000000ff00ull) << 40)                                 \
      | (((x) & 0x00000000000000ffull) << 56))

namespace rtmp
{
    // write dVal as 64bit little endian double
    inline void WriteNumber(char* data, double dVal)
    {
        uint64_t res;

#if __FLOAT_WORD_ORDER == __BYTE_ORDER
#if __BYTE_ORDER == __BIG_ENDIAN
        res = dVal;
#elif __BYTE_ORDER == __LITTLE_ENDIAN
        uint64_t in = dVal;
        res = __bswap_64(in);
#endif
#else
#if __BYTE_ORDER == __LITTLE_ENDIAN // __FLOAT_WORD_ORER == __BIG_ENDIAN
        uint32_t in1 = *((uint32_t*)&dVal);
        uint32_t in2 = *((uint32_t*)((char*)&dVal + 4));

        in1 = __bswap_32(in1);
        in2 = __bswap_32(in2);

        res = ((uint64_t)in2 << 32) | (uint64_t)in1;
#else // __BYTE_ORDER == __BIG_ENDIAN && __FLOAT_WORD_ORER == __LITTLE_ENDIAN
        uint32_t in1 = *((uint32_t*)&dVal);
        uint32_t in2 = *((uint32_t*)((char*)&dVal + 4));

        res = ((uint64_t)in1 << 32) | (uint64_t)in2;
#endif
#endif
        memcpy(data, &res, 8);
    }

    // reads a little endian 64bit double from data
//     inline double ReadNumber(const char* data)
//     {
// #if __FLOAT_WORD_ORDER == __BYTE_ORDER
// #if __BYTE_ORDER == __BIG_ENDIAN
//         return *((double*)data);
// #elif __BYTE_ORDER == __LITTLE_ENDIAN
//         uint64_t in = *((uint64_t*)data);
//         uint64_t res = __bswap_64(in);
//         return *((double*)&res);
// #endif
// #else
// #if __BYTE_ORDER == __LITTLE_ENDIAN // __FLOAT_WORD_ORER == __BIG_ENDIAN
//         uint32_t in1 = *((uint32_t*)data);
//         uint32_t in2 = *((uint32_t*)(data + 4));

//         in1 = __bswap_32(in1);
//         in2 = __bswap_32(in2);

//         uint64_t res = ((uint64_t)in2 << 32) | (uint64_t)in1;
//         return *((double*)&res);
// #else // __BYTE_ORDER == __BIG_ENDIAN && __FLOAT_WORD_ORER == __LITTLE_ENDIAN
//         uint32_t in1 = *((uint32_t*)data);
//         uint32_t in2 = *((uint32_t*)(data + 4));

//         uint64_t res = ((uint64_t)in1 << 32) | (uint64_t)in2;
//         return *((double*)&res);
// #endif
// #endif
//     }

    // read little-endian 32bit integer
    inline int ReadInt32LE(const char* data)
    {
        int val;
        memcpy(&val, data, sizeof(int));

#if __BYTE_ORDER == __BIG_ENDIAN
        val = __bswap_32(val);
#endif

        return val;
    }

    // write little-endian 32bit integer
    inline int EncodeInt32LE(char* output, int nVal)
    {

#if __BYTE_ORDER == __BIG_ENDIAN
        nVal = __bswap_32(nVal);
#endif

        memcpy(output, &nVal, sizeof(int));
        return sizeof(int);
    }

    inline int EncodeString(char* output, const std::string& strValue)
    {
        char* buf = output;
        *buf = 0x02; // Datatype: String
        buf++;

        unsigned short length = htons((unsigned short)strValue.size());
        memcpy(buf, &length, 2);
        buf += 2;

        memcpy(buf, strValue.c_str(), strValue.size());
        buf += strValue.size();

        return buf - output;
    }

    inline int EncodeNumber(char* output, double dVal)
    {
        char* buf = output;
        *buf = 0x00; // type: Number
        buf++;

        WriteNumber(buf, dVal);
        buf += 8;

        return buf - output;
    }

    inline int EncodeBoolean(char* output, bool bVal)
    {
        char* buf = output;

        *buf = 0x01; // type: Boolean
        buf++;

        *buf = bVal ? 0x01 : 0x00;
        buf++;

        return buf - output;
    }

    inline short  ReadInt16(const char* data)
    {
        short val;
        memcpy(&val, data, sizeof(short));
        return ntohs(val);
    }

    inline int  ReadInt24(const char* data)
    {
        char tmp[4] = { 0 };
        memcpy(tmp + 1, data, 3);
        int val;
        memcpy(&val, tmp, sizeof(int));
        return ntohl(val);
    }

    // big-endian 32bit integer
    inline int  ReadInt32(const char* data)
    {
        int val;
        memcpy(&val, data, sizeof(int));
        return ntohl(val);
    }

    inline std::string ReadString(const char* data)
    {
        std::string strRes;
        short len = ReadInt16(data);
        if (len > 0)
        {
            char* pStr = new char[len + 1];
            memset(pStr, 0, len + 1);
            memcpy(pStr, data + sizeof(short), len);
            strRes = pStr;
            delete[] pStr;
        }
        return strRes;
    }

    inline bool ReadBool(const char* data)
    {
        return *data == 0x01;
    }

    inline int EncodeString(char* output, const std::string& strName, const std::string& strValue)
    {
        char* buf = output;
        short length = htons(strName.size());
        memcpy(buf, &length, 2);
        buf += 2;

        memcpy(buf, strName.c_str(), strName.size());
        buf += strName.size();

        buf += EncodeString(buf, strValue);
        return buf - output;
    }

    inline int EncodeInt16(char* output, short nVal)
    {
        nVal = htons(nVal);
        memcpy(output, &nVal, sizeof(short));
        return sizeof(short);
    }

    inline int EncodeInt24(char* output, int nVal)
    {
        nVal = htonl(nVal);
        char* ptr = (char*)&nVal;
        ptr++;
        memcpy(output, ptr, 3);
        return 3;
    }

    // big-endian 32bit integer
    inline int EncodeInt32(char* output, int nVal)
    {
        nVal = htonl(nVal);
        memcpy(output, &nVal, sizeof(int));
        return sizeof(int);
    }

    inline int EncodeNumber(char* output, const std::string& strName, double dVal)
    {
        char* buf = output;

        unsigned short length = htons(strName.size());
        memcpy(buf, &length, 2);
        buf += 2;

        memcpy(buf, strName.c_str(), strName.size());
        buf += strName.size();

        buf += EncodeNumber(buf, dVal);
        return buf - output;
    }

    inline int EncodeBoolean(char* output, const std::string& strName, bool bVal)
    {
        char* buf = output;
        unsigned short length = htons(strName.size());
        memcpy(buf, &length, 2);
        buf += 2;

        memcpy(buf, strName.c_str(), strName.size());
        buf += strName.size();

        buf += EncodeBoolean(buf, bVal);

        return buf - output;
    }
}

#endif
