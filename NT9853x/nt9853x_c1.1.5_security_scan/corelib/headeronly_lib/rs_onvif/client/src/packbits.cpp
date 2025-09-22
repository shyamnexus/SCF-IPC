#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "securec/securec.h"
#include "packbits.h"


static signed char *Pack_init(unsigned char Pack[], unsigned char Byte);
static signed char *Pack_byte(signed char *Count, unsigned char Byte);
static unsigned char *End_byte(signed char *Count);


static const char base64digits[] =
"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";


signed char *Pack_init(unsigned char Pack[], unsigned char Byte)
{
    signed char *Cnt = (signed char *)Pack;
    *Cnt = 0;
    Pack[1] = Byte;
    return Cnt;
}
unsigned char *End_byte(signed char *Count)
{
    unsigned char *Pack = (unsigned char *)(Count + 1);
    signed char c = *Count;
    if (c > 0)
    {
        Pack = &(Pack[c + 1]);
    }   
    else
    {
        Pack = &(Pack[1]);
    }    
    return Pack;
}

signed char *Pack_byte(signed char *Count, unsigned char Byte)
{
    signed char c = *Count;
    unsigned char *End = End_byte(Count);
    if (127 == c || c == -127)
    {
        return Pack_init(End, Byte);
    }   
    else
    {
        unsigned char *Pack = End - 1;
        if (*(Pack) == Byte)
        {
            if (c > 0)
            {
                (*Count) = c - 1;
                Count = Pack_byte(Pack_init(Pack, Byte), Byte);
            }
            else
            {
                (*Count)--;
            }    
        }
        else
        {
            if (c >= 0)
            {
                *End = Byte;
                (*Count)++;
            }
            else
            {
                Count = Pack_init(End, Byte);
            }   
        }
    }
    return Count;
}


#define BAD     -1
static const signed char base64val[] = {
	BAD,BAD,BAD,BAD, BAD,BAD,BAD,BAD, BAD,BAD,BAD,BAD, BAD,BAD,BAD,BAD,
	BAD,BAD,BAD,BAD, BAD,BAD,BAD,BAD, BAD,BAD,BAD,BAD, BAD,BAD,BAD,BAD,
	BAD,BAD,BAD,BAD, BAD,BAD,BAD,BAD, BAD,BAD,BAD, 62, BAD,BAD,BAD, 63,
	52, 53, 54, 55,  56, 57, 58, 59,  60, 61,BAD,BAD, BAD,BAD,BAD,BAD,
	BAD,  0,  1,  2,   3,  4,  5,  6,   7,  8,  9, 10,  11, 12, 13, 14,
	15, 16, 17, 18,  19, 20, 21, 22,  23, 24, 25,BAD, BAD,BAD,BAD,BAD,
	BAD, 26, 27, 28,  29, 30, 31, 32,  33, 34, 35, 36,  37, 38, 39, 40,
	41, 42, 43, 44,  45, 46, 47, 48,  49, 50, 51,BAD, BAD,BAD,BAD,BAD
};
#define DECODE64(c)  (isascii(c) ? base64val[c] : BAD)

namespace onvif
{
    namespace client
    {
        int tiff6_PackBits(const unsigned char array[], int count, unsigned char Pack[])
        {
            int i = 0;
            signed char *Count = Pack_init(Pack, array[i]);
            i++;
            for (; i < count; i++)
            {
                Count = Pack_byte(Count, array[i]);
            }
            unsigned char *End = End_byte(Count);
            *End = '\0';
            return (End - Pack);
        }

        int tiff6_unPackBits(char Pack[], int count, unsigned char array[] /*= NULL*/, int arraySize)
        {
            if (!array)
            {
                return unPack_count(Pack, count);
            }
            int nRes = 0;
            signed char *Count = (signed char *)Pack;
            while ((char *)Count < (Pack + count))
            {
                int c = *Count;
                if (c < 0)
                {
                    int n = (1 - c);
                    memset_s(&(array[nRes]), arraySize - nRes, Count[1], n);
                    nRes += n;
                }
                else
                {
                    int n = (1 + c);
                    memcpy_s(&(array[nRes]), arraySize - nRes, &Count[1], n);
                    nRes += n;
                }
                Count = (signed char *)End_byte(Count);
            }
            return nRes;
        }

        int unPack_count(char Pack[], int count)
        {
            int nRes = 0;
            signed char *Count = (signed char *)Pack;
            while ((char *)Count < (Pack + count))
            {
                int c = *Count;
                if (c < 0)
                {
                    nRes += (1 - c);
                }
                else
                {
                    nRes += (1 + c);
                }
                Count = (signed char *)End_byte(Count);
            }
            return nRes;
        }

        void base64_bits_to_64(char *out, const unsigned char *in, int inlen)
        {
            for (; inlen >= 3; inlen -= 3)
            {
                *out++ = base64digits[in[0] >> 2];
                *out++ = base64digits[((in[0] << 4) & 0x30) | (in[1] >> 4)];
                *out++ = base64digits[((in[1] << 2) & 0x3c) | (in[2] >> 6)];
                *out++ = base64digits[in[2] & 0x3f];
                in += 3;
            }

            if (inlen > 0)
            {
                unsigned char fragment;

                *out++ = base64digits[in[0] >> 2];
                fragment = (in[0] << 4) & 0x30;

                if (inlen > 1)
                    fragment |= in[1] >> 4;

                *out++ = base64digits[fragment];
                *out++ = (inlen < 2) ? '=' : base64digits[(in[1] << 2) & 0x3c];
                *out++ = '=';
            }

            *out = '\0';
        }

        int base64_64_to_bits(char *out, const char *in)
        {
            int len = 0;
            register unsigned char digit1, digit2, digit3, digit4;

            if (in[0] == '+' && in[1] == ' ')
                in += 2;
            if (*in == '\r')
                return(0);

            do {
                digit1 = in[0];
                if (DECODE64(digit1) == BAD)
                    return(-1);
                digit2 = in[1];
                if (DECODE64(digit2) == BAD)
                    return(-1);
                digit3 = in[2];
                if (digit3 != '=' && DECODE64(digit3) == BAD)
                    return(-1);
                digit4 = in[3];
                if (digit4 != '=' && DECODE64(digit4) == BAD)
                    return(-1);
                in += 4;
                *out++ = (DECODE64(digit1) << 2) | (DECODE64(digit2) >> 4);
                ++len;
                if (digit3 != '=')
                {
                    *out++ = ((DECODE64(digit2) << 4) & 0xf0) | (DECODE64(digit3) >> 2);
                    ++len;
                    if (digit4 != '=')
                    {
                        *out++ = ((DECODE64(digit3) << 6) & 0xc0) | DECODE64(digit4);
                        ++len;
                    }
                }
            } while (*in && *in != '\r' && digit4 != '=');

            return (len);
        }
    }
}




