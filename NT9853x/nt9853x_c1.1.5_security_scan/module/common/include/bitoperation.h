/*************************************************
  File name: bitoperation.h
  Author:
  Date:
  Description:
*************************************************/

#ifndef __BITOPERATION_H__
#define __BITOPERATION_H__

 
#define ARRAY_INDEX(index, BitNum) ((index) / (BitNum))
 
#define BIT_INDEX(index, BitNum) ((index) % (BitNum))


#define CLR_BIT_NUM(addr, index, BitNum, type) \
		*(addr + ARRAY_INDEX(index, BitNum)) &= \
			(~(((type)0x01) << BIT_INDEX(index, BitNum)))

#define SET_BIT_NUM(addr, index, BitNum, type) \
		*(addr + ARRAY_INDEX(index, BitNum)) |= \
			(((type)0x01) << BIT_INDEX(index, BitNum))

#define CHK_BIT_NUM(addr, index, BitNum, type) \
		(*(addr + ARRAY_INDEX(index, BitNum)) >> BIT_INDEX(index, BitNum)) & ((type)0x01)


#define CLR_BIT_BYTE(addr, index) (CLR_BIT_NUM(addr, index, 8, unsigned char))
#define SET_BIT_BYTE(addr, index) (SET_BIT_NUM(addr, index, 8, unsigned char))
#define CHK_BIT_BYTE(addr, index) (CHK_BIT_NUM(addr, index, 8, unsigned char))

#define CLR_BIT_SHORT(addr, index) (CLR_BIT_NUM(addr, index, 16, unsigned short))
#define SET_BIT_SHORT(addr, index) (SET_BIT_NUM(addr, index, 16, unsigned short))
#define CHK_BIT_SHORT(addr, index) (CHK_BIT_NUM(addr, index, 16, unsigned short))

#define CLR_BIT_LL(addr, index) (CLR_BIT_NUM(addr, index, 64, unsigned long long))
#define SET_BIT_LL(addr, index) (SET_BIT_NUM(addr, index, 64, unsigned long long))
#define CHK_BIT_LL(addr, index) (CHK_BIT_NUM(addr, index, 64, unsigned long long))


#define CLR_BIT_LONG(addr, index) (CLR_BIT_NUM(addr, index, 32, unsigned long))
#define SET_BIT_LONG(addr, index) (SET_BIT_NUM(addr, index, 32, unsigned long))
#define CHK_BIT_LONG(addr, index) (CHK_BIT_NUM(addr, index, 32, unsigned long))

#define CLR_BIT_UNINT(addr, index) (CLR_BIT_NUM(addr, index, 32, unsigned int))
#define SET_BIT_UNINT(addr, index) (SET_BIT_NUM(addr, index, 32, unsigned int))
#define CHK_BIT_UNINT(addr, index) (CHK_BIT_NUM(addr, index, 32, unsigned int))


#define CLR_BIT(addr, index) (CLR_BIT_BYTE(addr, index))
#define SET_BIT(addr, index) (SET_BIT_BYTE(addr, index))
#define CHK_BIT(addr, index) (CHK_BIT_BYTE(addr, index))

 
#define BITS_TO_BYTES(bits) ((bits) + 7) / 8

 
#define ALIGN_TWO(num) ((num)&(~0x1))


#define STRIP_TO_4BYTE(StrIp, Ip, IpAddr) \
	do{\
		IpAddr = inet_addr(StrIp);\
		Ip[0] = IpAddr & 0xFF;\
		Ip[1] = (IpAddr >> 8 ) & 0xFF;\
		Ip[2] = (IpAddr >> 16) & 0xFF;\
		Ip[3] = (IpAddr >> 24) & 0xFF;\
	}while(0)

#define ip_addr_netcmp(addr1, addr2, mask) ((addr1 & mask) == (addr2 & mask))

#endif/*__BITOPERATION_H__*/

