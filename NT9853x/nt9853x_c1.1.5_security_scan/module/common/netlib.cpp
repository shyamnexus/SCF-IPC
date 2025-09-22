#include "netlib.h"
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <assert.h>
#include <sys/types.h>   
#include <sys/stat.h>    

#include <sys/socket.h>  
#if !defined(JZ)
#include <linux/rtnetlink.h> /* for NETLINK_ROUTE  */
#endif
#include <arpa/inet.h>       /* for inet_ntoa */
#include <net/if.h>          /* for "struct ifconf","struct ifreq" */
#include <boost/asio.hpp>
#include <sys/un.h>
#include <random>

#include <sys/wait.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <signal.h>
#include "commondebug.h"
#include "json_param.h"
#include "rs_securec.h"
#include "json_param_manage.h"
#include "commonfunc.h"
#include <boost/logic/tribool.hpp>
#include "commontype.h"

RS_S8 s8Buffer[2048] = {0};
#define LISTENQ     500


RS_S32 GetNetworkState(RS_U8* macaddr, RS_S32 *s32Mode, RS_U8 *pu8Ip, RS_U8 *pu8NetMask, RS_U8* pgateWay, const RS_S8 *peth)
{
    if(!peth)
    {
    	DEBUG("error interface ...");
    	return -1;
    }

	RS_S32 s32RetValue = 0;
	//const IpcSysJsonPara::NetGeneralParam_t* pstNetParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pstNetParam = NULL;
	GetStructPtrM(pstNetParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);	

#if 1
    if(macaddr)
    {
        s32RetValue += GetMacAddress(peth, macaddr);
        if(s32RetValue)
        {
        	DEBUG("GetMacAddress: %d", s32RetValue);
        }
    }
#endif

    if(pgateWay && GetGateWayFromFile(pgateWay, peth))
    {
        DEBUG("check %s 's getwayip<%d.%d.%d.%d> invalid, default get eth0 's getwayip ...", \
                                peth, pgateWay[0], pgateWay[1], pgateWay[2], pgateWay[3]);
        if(GetGateWayFromFile(pgateWay, "eth0"))
        {
            DEBUG("check eth0 getwayip<%d.%d.%d.%d> error, give param from storage ...", \
                                pgateWay[0], pgateWay[1], pgateWay[2], pgateWay[3]);
            rs_memcpy_s(pgateWay, 4, pstNetParam->Gateway, 4);
        }
    }

    if(pu8Ip || pu8NetMask)
    {
        RS_U8 u8NoUsedIp[4] = {0};

        if(!pu8Ip)
        {
            pu8Ip = u8NoUsedIp;
        }

        s32RetValue += GetIpAndNetMask(pu8Ip, pu8NetMask, peth);
        if(s32RetValue)
        {
        	DEBUG("GetIpAndNetMask: %d", s32RetValue);
        }

        if(pu8NetMask && (RS_FALSE == CheckMaskAdress(pu8NetMask)))
        {
            DEBUG("check %s 's netmask<%d.%d.%d.%d> invalid, default get eth0 's netmask ...", \
                                    peth, pu8NetMask[0], pu8NetMask[1], pu8NetMask[2], pu8NetMask[3]);
            if(GetIpAndNetMask(u8NoUsedIp, pu8NetMask) < 0)
            {
                DEBUG("check eth0 mask<%d.%d.%d.%d> netmask error, give param from storage ...", \
                                    pu8NetMask[0], pu8NetMask[1], pu8NetMask[2], pu8NetMask[3]);
                rs_memcpy_s(pu8NetMask, 4, pstNetParam->Netmask, 4);
            }
        }
    }

    if(s32Mode)
    {
#if defined(_UI_5_0_)
        if(CHK_BIT(&pstNetParam->NetworkMode, PPPOE))
        {
            *s32Mode = PPPOE;
        }
        else if(CHK_BIT(&pstNetParam->NetworkMode, WIFI))
        {
            *s32Mode = WIFI;
        }
        else if(CHK_BIT(&pstNetParam->NetworkMode, DHCP))
        {
            *s32Mode = DHCP;
        }
#else
        if(pstNetParam->NetworkMode == PPPOE)
        {
            *s32Mode = PPPOE;
        }
        else if(pstNetParam->NetworkMode == WIFI)
        {
            *s32Mode = WIFI;
        }
        else if(pstNetParam->NetworkMode == DHCP)
        {
            *s32Mode = DHCP;
        }
#endif
        else
        {
            *s32Mode = STATIC;
        }
    }

	return s32RetValue;
}

static RS_S32 s32Seed = 0;
static pthread_mutex_t gs_mut = PTHREAD_MUTEX_INITIALIZER;
extern const char *g_rsversion_release;

static bool g_bInitialized = false;
////////////////////////////////////////////////////////////////////
 char IsIPV6Support()
{
    int probesock = 0;
    probesock = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
    if(probesock <= 0)
    {
		DEBUG( "device not supoort-IPV6\n");
        return 0;
    }
    else
    {
		DEBUG( "device supoort-IPV6\n");
        close(probesock);
    }
    return 1;
}


inline void ysf_encode(unsigned char* data, unsigned readlen)
{         
    if (NULL == data || readlen<=0)
        return;
        
    int totalbyte = readlen*2;
    unsigned char* buff = (unsigned char*)malloc(totalbyte);
    memset(buff, 0, totalbyte);
    unsigned char* data_p = data;
    unsigned char* src_p = data;
    unsigned char* buff_p = buff;
    unsigned char tmpdata = 0, tmpbuff = 0;
    
    
    tmpbuff |= ((*src_p) & 0xf0);
    tmpdata |= (((*src_p) & 0x8) << 4);
    tmpbuff |= (((*src_p) & 0x6) << 1);
    tmpdata |= (((*src_p) & 0x1) << 6);    
    
    
    unsigned loopend = (readlen-1)/3;   
    for (unsigned i=0; i<loopend; i++)
    {
        tmpbuff |= (((*++src_p) & 0xc0) >> 6);
        *buff_p++ = tmpbuff;
        tmpbuff = 0;
        tmpdata |= ((*src_p) & 0x20);
        tmpbuff |= (((*src_p) & 0x18) << 3);
        tmpdata |= (((*src_p) & 0x4) << 2);
        tmpbuff |= (((*src_p++) & 0x3) << 4);
        tmpdata |= (((*src_p) & 0x80) >> 4);
        tmpbuff |= (((*src_p) & 0x60) >> 3);
        tmpdata |= (((*src_p) & 0x10) >> 2);
        tmpbuff |= (((*src_p) & 0xc) >> 2);
        tmpdata |= ((*src_p) & 0x2);
        *buff_p++ = tmpbuff;
        tmpbuff = 0;
        tmpbuff |= (((*src_p++) & 0x1) << 7);
        tmpbuff |= (((*src_p) & 0x80) >> 1);
        tmpdata |= (((*src_p) & 0x40) >> 6);
        tmpbuff |= ((*src_p) & 0x30);
        *data_p++ = tmpdata;
        tmpdata = 0;
        tmpdata |= (((*src_p) & 0x8) << 4);
        tmpbuff |= (((*src_p) & 0x6) << 1);
        tmpdata |= (((*src_p) & 0x1) << 6);
    }    
    
    
    switch((readlen-1)%3)
    {
    case 0:  
        src_p = buff;   
        break;
    case 2:  
        tmpbuff |= (((*++src_p) & 0xc0) >> 6);
        *buff_p++ = tmpbuff;
        tmpbuff = 0;
        tmpdata |= ((*src_p) & 0x20);
        tmpbuff |= (((*src_p) & 0x18) << 3);
        tmpdata |= (((*src_p) & 0x4) << 2);
        tmpbuff |= (((*src_p++) & 0x3) << 4);
        tmpdata |= (((*src_p) & 0x80) >> 4);
        tmpbuff |= (((*src_p) & 0x60) >> 3);
        tmpdata |= (((*src_p) & 0x10) >> 2);
        tmpbuff |= (((*src_p) & 0xc) >> 2);
        tmpdata |= ((*src_p) & 0x2);
        *buff_p++ = tmpbuff;
        tmpbuff = 0;
        tmpbuff |= (((*src_p) & 0x1) << 7);   
        src_p = buff;       
        break;
    case 1: 
        tmpbuff |= (((*++src_p) & 0xc0) >> 6);
        *buff_p++ = tmpbuff;
        tmpbuff = 0;
        tmpdata |= ((*src_p) & 0x20);
        tmpbuff |= (((*src_p) & 0x18) << 3);
        tmpdata |= (((*src_p) & 0x4) << 2);
        tmpbuff |= (((*src_p) & 0x3) << 4);          
        src_p = buff;        
        break;
    default:
		DEBUG( "!!!encode:omg other start value!!!\n");
        break;
    }
    
    
    loopend = ((readlen+totalbyte-1)/3)-loopend;
    
    
    switch((readlen-1)%3)
    {
    case 0: 
        if (loopend == 0)
            break;
        do{
            tmpbuff |= (((*src_p) & 0xc0) >> 6);
            *buff_p++ = tmpbuff;
            tmpbuff = 0;
            tmpdata |= ((*src_p) & 0x20);
            tmpbuff |= (((*src_p) & 0x18) << 3);
            tmpdata |= (((*src_p) & 0x4) << 2);
            tmpbuff |= (((*src_p++) & 0x3) << 4);
    case 1:
            tmpdata |= (((*src_p) & 0x80) >> 4);
            tmpbuff |= (((*src_p) & 0x60) >> 3);
            tmpdata |= (((*src_p) & 0x10) >> 2);
            tmpbuff |= (((*src_p) & 0xc) >> 2);
            tmpdata |= ((*src_p) & 0x2);
            *buff_p++ = tmpbuff;
            tmpbuff = 0;
            tmpbuff |= (((*src_p++) & 0x1) << 7);
    case 2:
            tmpbuff |= (((*src_p) & 0x80) >> 1);
            tmpdata |= (((*src_p) & 0x40) >> 6);
            tmpbuff |= ((*src_p) & 0x30);
            *data_p++ = tmpdata;
            tmpdata = 0;
            tmpdata |= (((*src_p) & 0x8) << 4);
            tmpbuff |= (((*src_p) & 0x6) << 1);
            tmpdata |= (((*src_p++) & 0x1) << 6);
        } while (--loopend > 0 );
        break;
    default:
		
	DEBUG( "!!!encode:omg other start value!!!\n");
        break;
    }
    
    
    *buff_p = tmpbuff;
    *buff_p++ |= (((*src_p) & 0xc0) >> 6);
    tmpdata |= ((*src_p) & 0x20);
    *buff_p |= (((*src_p) & 0x18) << 3);
    tmpdata |= (((*src_p) & 0x4) << 2);
    *buff_p |= (((*src_p++) & 0x3) << 4);
    tmpdata |= (((*src_p) & 0x80) >> 4);
    *buff_p |= (((*src_p) & 0x60) >> 3);
    tmpdata |= (((*src_p) & 0x1c) >> 2);
    *data_p = tmpdata;  

    free(buff);
}

inline void ysf_decode(unsigned char *data, unsigned readlen)
{ 
    if (NULL == data || readlen <= 0)
        return;     
    
    int totalbyte = readlen*2; 
    unsigned char* buff = (unsigned char*)malloc(totalbyte);
    memset(buff, 0, totalbyte);
    unsigned char* index_p = buff+totalbyte-1;
    unsigned char* buff_p = buff+totalbyte-1;
    unsigned char* data_p = data+readlen-1;
    unsigned char datatmp; 
    
    
    *index_p = 0;
    *index_p |= (((*data_p) & 0x7) << 2);
    *index_p |= (((*buff_p) & 0xc) << 3);
    *index_p |= (((*data_p) & 0x8) << 4);
    
    
    unsigned loopend = (totalbyte-1)/3;
    for (unsigned i=0; i<loopend; i++)
    {
        *--index_p |= (((*buff_p) & 0x30) >> 4);
        *index_p |= (((*data_p) & 0x10) >> 2);
        *index_p |= (((*buff_p--) & 0xc0) >> 3);
        *index_p |= ((*data_p) & 0x20);
        *index_p-- |= (((*buff_p) & 0x3) << 6);
        *index_p |= (((*data_p) & 0x40) >> 6);
        *index_p |= (((*buff_p) & 0xc) >> 1);
        *index_p |= (((*data_p--) & 0x80) >> 4);
        *index_p |= ((*buff_p) & 0x30);
        *index_p |= (((*data_p) & 0x1) << 6);
        *index_p-- |= (((*buff_p) & 0x40) << 1);
        *index_p |= (((*buff_p--) & 0x80) >> 7);
        *index_p |= ((*data_p) & 0x2);
        *index_p |= (((*buff_p) & 0x3) << 2);
        *index_p |= (((*data_p) & 0x4) << 2);
        *index_p |= (((*buff_p) & 0xc) << 3);
        *index_p |= (((*data_p) & 0x8) << 4);
    }
    
    
    switch((totalbyte-1)%3)
    {
    case 0:  
        index_p = data+readlen-1;                   
        break;
    case 2:  
        *--index_p |= (((*buff_p) & 0x30) >> 4);
        *index_p |= (((*data_p) & 0x10) >> 2);
        *index_p |= (((*buff_p--) & 0xc0) >> 3);
        *index_p |= ((*data_p) & 0x20);
        *index_p-- |= (((*buff_p) & 0x3) << 6);
        *index_p |= (((*data_p) & 0x40) >> 6);
        *index_p |= (((*buff_p) & 0xc) >> 1);
        *index_p |= (((*data_p--) & 0x80) >> 4);
        *index_p |= ((*buff_p) & 0x30);
        *index_p |= (((*data_p) & 0x1) << 6);
        *index_p |= (((*buff_p) & 0x40) << 1);            
        index_p = data+readlen-1;          

        break;
    case 1: 
        if (readlen > 1) 
        {
            *--index_p |= (((*buff_p) & 0x30) >> 4);
            *index_p |= (((*data_p) & 0x10) >> 2);
            *index_p |= (((*buff_p--) & 0xc0) >> 3);
            *index_p |= ((*data_p) & 0x20);
            *index_p |= (((*buff_p) & 0x3) << 6);
            index_p = data+readlen-1;
        }       
        break;
    default:
		DEBUG( "!!!encode:omg other start value!!!\n");
        break;
    }
    
    
    loopend = ((readlen+totalbyte-1)/3)-loopend;
    
    
    if (readlen > 1)
    {
        switch((totalbyte-1)%3)
        {
        case 0:   
            if (loopend == 0)
                break;
            do 
            {
                datatmp = 0;
                datatmp |= (((*buff_p) & 0x30) >> 4);
                datatmp |= (((*data_p) & 0x10) >> 2);
                datatmp |= (((*buff_p) & 0xc0) >> 3);
                if (buff_p == buff)
                    buff_p = data+readlen-1;
                else
                    buff_p--;
                datatmp |= ((*data_p) & 0x20);
                datatmp |= (((*buff_p) & 0x3) << 6);
                *index_p-- = datatmp;
        case 1:
                datatmp = 0;
                datatmp |= (((*data_p) & 0x40) >> 6);
                datatmp |= (((*buff_p) & 0xc) >> 1);
                datatmp |= (((*data_p--) & 0x80) >> 4);
                datatmp |= ((*buff_p) & 0x30);
                datatmp |= (((*data_p) & 0x1) << 6);
                datatmp |= (((*buff_p) & 0x40) << 1);
                *index_p-- = datatmp;
        case 2:
                datatmp = 0;
                datatmp |= (((*buff_p) & 0x80) >> 7);
                if (buff_p == buff)
                    buff_p = data+readlen-1;
                else
                    buff_p--;
                datatmp |= ((*data_p) & 0x2);
                datatmp |= (((*buff_p) & 0x3) << 2);
                datatmp |= (((*data_p) & 0x4) << 2);
                datatmp |= (((*buff_p) & 0xc) << 3);
                datatmp |= (((*data_p) & 0x8) << 4);
                *index_p-- = datatmp;
                datatmp = 0;
            }while (--loopend > 0);   
            break;
        default:
			DEBUG( "!!!encode:omg other start value!!!\n");
            break;
        }
    }
     if (readlen == 1){ 
        *--index_p |= (((*buff_p) & 0x30) >> 4);
        *index_p |= (((*data_p) & 0x10) >> 2);
        *index_p |= (((*buff_p--) & 0xc0) >> 3);
        *index_p |= ((*data_p) & 0x20);
        *index_p |= (((*buff_p) & 0x3) << 6);
        index_p = data+readlen-1;
    } else {
        datatmp = 0;
        datatmp |= (((*buff_p) & 0x30) >> 4);
        datatmp |= (((*data_p) & 0x10) >> 2);
        datatmp |= (((*buff_p--) & 0xc0) >> 3);
        datatmp |= ((*data_p) & 0x20);
        datatmp |= (((*buff_p) & 0x3) << 6);
        *index_p-- = datatmp;
        datatmp = 0;
    }    
    datatmp = 0;
    datatmp |= (((*data_p) & 0x40) >> 6);
    datatmp |= (((*buff_p) & 0xc) >> 1);
    datatmp |= (((*data_p) & 0x80) >> 4);
    datatmp |= ((*buff_p) & 0x30);
    buff_p = buff;
    datatmp |= ((*buff_p) & 0xc0); 
    *index_p = datatmp;
    
    free(buff);
}


RS_U32 YSFPos = 2;
RS_U32 YSFGas = 2;

struct node
{ 
	RS_U32      d;
	struct node *next;
};

	
/////////////////////////////////////////////////////////////////////////



/**
  */

RS_S32 TcpConnect(const RS_S8 *host, const RS_S8 *serv, RS_S32 nsec)
{
	RS_S32				sockfd = -1;
	RS_S32	            n;
	struct addrinfo	hints, *res, *ressave = NULL;
	RS_S32				flags = 0, error;
	socklen_t		len;
	fd_set			rset, wset;
	struct timeval	tval;

	bzero(&hints, sizeof(struct addrinfo));
//	hints.ai_family = AF_UNSPEC;
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	if ((n = getaddrinfo(host, serv, &hints, &res)) != 0)
	{
		DEBUG("getaddrinfo error %s, %s: %s\n", host, serv, gai_strerror(n));
		return -1;
	}

	ressave = res;
	do 
	{
		sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
		if (sockfd < 0)
			continue;

		flags = fcntl(sockfd, F_GETFL, 0);
		fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

		if ( (n = connect(sockfd, res->ai_addr, res->ai_addrlen)) < 0) {
			if (errno != EINPROGRESS)
			{
				DEBUG( "Connect error: %s, %s, %s\n", host, serv, strerror(errno));
				close(sockfd);
				sockfd = -1;
				goto done;
			}
		}

		if (n == 0)
			goto done;	/* connect completed immediately */

		FD_ZERO(&rset);
		FD_SET(sockfd, &rset);
		wset = rset;
		tval.tv_sec = nsec;
		tval.tv_usec = 0;

		if ( (n = select(sockfd + 1, &rset, &wset, NULL, nsec ? &tval : NULL)) == 0) 
		{
			 
			close(sockfd);
			continue;
		}
		else if (n > 0)
		{
			if (FD_ISSET(sockfd, &rset) || FD_ISSET(sockfd, &wset)) {
				len = sizeof(error);
				if (getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &error, &len) < 0) {
					close(sockfd);
					sockfd = -1;
					goto done;
				}
				if (error) {
					DEBUG( "Select error: %s, %s, %s\n", host, serv, strerror(error));
					close(sockfd);
					sockfd = -1;
					goto done;
				}
			}

			break;
		}
		else 
		{	
			close(sockfd);
			sockfd = -1;
			goto done;
		}
		close(sockfd);	/* ignore this one */
	} while ( (res = res->ai_next) != NULL);

done:
	if (res == NULL)
	{
		DEBUG( "Connect error: %s, %s, %s\n", host, serv, strerror(errno));
		sockfd = -1;
	}

	fcntl(sockfd, F_SETFL, flags);
	freeaddrinfo(ressave);

	return sockfd;
}


RS_S32 Select( RS_S32 sockfd, RS_S32 sec, RS_S16 stat )
{
	RS_S32       n = 0; 
	RS_S32       error = errno;
	socklen_t len;
	fd_set    fs;
	struct timeval timeout;

//	ASSERT( sockfd >= 0 );
	if ( sockfd < 0 )
		return -1;

	timeout.tv_sec  = sec;
	timeout.tv_usec = 0;
	FD_ZERO(&fs);
	FD_SET(sockfd, &fs);

	switch(stat)
	{
		case READ_STATUS:
			n = select( sockfd+1, &fs, 0, 0, &timeout );
			break;
		case WRITE_STATUS:
			n = select( sockfd+1, 0, &fs, 0, &timeout );
			break;
		case EXCPT_STATUS:
			n = select( sockfd+1, 0, 0, &fs, &timeout );
			break;
	}

	if (0 == n)
	{
		if ( READ_STATUS == stat )
		{
			DEBUG( "IO read time out!\n");
		}
		else if ( WRITE_STATUS == stat )
		{
			DEBUG( "IO write time out!\n");
		}
		return -1;
	}
	else if ( n > 0 )
	{
		if (FD_ISSET(sockfd, &fs))
		{
			len = sizeof(error);
			if (getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &error, &len) < 0)
			{
				DEBUG( "%s\n", strerror(error));
				return -1;
			}

			if (error)
			{
				DEBUG( "%s\n", strerror(error));
				return -1;
			}
		}
	}
	else 
	{
		DEBUG( "%s\n", strerror(error));
		return -1;
	}

	return n;
}


RS_S32 RecvTimeOut( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size, RS_S32 s32Sec)
{           
	RS_S32 s32Ret;
	RS_S16 s16Stat = READ_STATUS;

	if ( Select( s32SockFd, s32Sec, s16Stat) < 0 )
	{
		DEBUG( "select err!\n");
		return -1;
	}
	if (!pu8Buffer || s32Size <= 0) 
	{
		DEBUG("Invalid buffer or size in RecvTimeOut: %p, %d\n", pu8Buffer, s32Size);
		return -1;
	}
	s32Ret = recv(s32SockFd, pu8Buffer, s32Size, 0);
	if ( s32Ret <= 0 )
	{
		if ( 0 == s32Ret )
		{
			DEBUG( "Connect rest by peer!\n");
		}
		else
		{
			DEBUG( "%s\n", strerror(errno));
		}
		return -1;
	}
	return s32Ret;
}

RS_S32 SendTimeOut( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size, RS_S32 s32Sec)
{           
	RS_S32 s32Ret;
    RS_S16 s16Stat = WRITE_STATUS;

    if ( Select( s32SockFd, s32Sec, s16Stat) < 0 )
    {
        return -1;
    }

	s32Ret = send( s32SockFd, pu8Buffer, s32Size, 0);
	if ( s32Ret < 0 )
	{
		if( errno == EINTR )
		{
			return 0;
		}
		DEBUG( "%s\n", strerror(errno));
		return -1;
	}

	return s32Ret;
}

/**
 
 * @param1 
 
 */
RS_S32 ReadData( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size)
{
	RS_S32 s32LeftSize = s32Size;
	RS_S32 s32ReadSize = 0;
	RS_S32 s32Ret      = 0;

	ASSERT( pu8Buffer );

	while(s32LeftSize > 0)
	{
		s32Ret = recv( s32SockFd, pu8Buffer + s32ReadSize, s32LeftSize, 0);
		if ( s32Ret <= 0)
		{
			DEBUG( "%s,ret=%d\n", strerror(errno),s32Ret);
			break;
		}

		s32LeftSize -= s32Ret;
		s32ReadSize += s32Ret;
	}

	if ( s32ReadSize != s32Size )
		return -1;

	return 0;
}

/**
 
 * @param1 
 
 
 */
RS_S32 ReadData( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size, RS_S32 s32Sec )
{
	RS_S32 s32LeftSize = s32Size;
	RS_S32 s32ReadSize = 0;
	RS_S32 s32Ret      = 0;

	while(s32LeftSize > 0)
	{
		int size = s32ReadSize;
		if(s32ReadSize > s32LeftSize)
		{
			s32ReadSize = s32LeftSize;
			break;
		}
		
		s32Ret = RecvTimeOut( s32SockFd, pu8Buffer + s32ReadSize, s32LeftSize, s32Sec );
		if ( s32Ret < 0)
		{
			break;
		}

		s32LeftSize -= s32Ret;
		s32ReadSize += s32Ret;
	}

	if ( s32ReadSize != s32Size )
	{
		DEBUG("<%s>:(%d), ss32Size=%d,s32ReadSize = %d\n",__FUNCTION__,__LINE__,s32Size,s32ReadSize);
        return -1;
	}

	return 0;
}


/**
 
 * @param1 
 
 */
RS_S32 WriteData( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size)
{
	RS_S32 s32LeftSize = s32Size;
	RS_S32 s32ReadSize = 0;
	RS_S32 s32Ret      = 0;

	while( s32LeftSize > 0)
	{
		s32Ret = send( s32SockFd, pu8Buffer + s32ReadSize, s32LeftSize, 0);
		if ( s32Ret < 0)
		{
			DEBUG( "%s\n", strerror(errno));
			break;
		}

		s32LeftSize -= s32Ret;
		s32ReadSize += s32Ret;
	}

	if ( s32ReadSize != s32Size )
		return -1;

	return 0;
}

/**
 
 * @param1 
 
 
 */
RS_S32 WriteData( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size, RS_S32 s32Sec )
{
	RS_S32 s32LeftSize = s32Size;
	RS_S32 s32WriteSize = 0;
	RS_S32 s32Ret      = 0;

	while(s32LeftSize > 0)
	{
		s32Ret = SendTimeOut( s32SockFd, pu8Buffer + s32WriteSize, s32LeftSize, s32Sec );
		if ( s32Ret < 0)
		{
			return -1;
		}

		s32LeftSize -= s32Ret;
		s32WriteSize += s32Ret;
	}

	if ( s32WriteSize != s32Size )
	{
		DEBUG( "s32WriteSize != s32Size !\n");
		return -1;
	}

	return 0;
}


RS_S32 GetIpAndNetMask( RS_U8 *pu8IpAddr, RS_U8 *pu8NetMask, const RS_S8 *ps8IfName )
{
	RS_S32 s32SockFd = -1;
	RS_S32 s32Num    = 0;
	RS_S32 i = 0;
	RS_S8  s8Buff[BUFSIZ];
	struct ifconf conf;
	struct ifreq *ifr;
	struct sockaddr_in *sin;

	ASSERT( pu8IpAddr && ps8IfName);
	//printf("<%s>:(%d), intfname:%s\n",__FUNCTION__,__LINE__,ps8IfName);

	if ( ( s32SockFd = socket(PF_INET, SOCK_DGRAM, 0) ) < 0)
	{
		DEBUG("socket: %s\n", strerror(errno) );
		return -1;
	}
	memset(&conf, 0, sizeof(conf));
	conf.ifc_len = BUFSIZ;
	conf.ifc_buf = s8Buff;
	if( ioctl( s32SockFd, SIOCGIFCONF, &conf) == -1 )
	{
		DEBUG("ioctl: %s\n", strerror(errno) );
		close( s32SockFd );
        s32SockFd = -1;
		return -1;
	}

	s32Num = conf.ifc_len / sizeof(struct ifreq);
	ifr = conf.ifc_req;
	 
	for (i = 0; i < s32Num; i++ )
	{
		sin = (struct sockaddr_in *)(&ifr->ifr_addr );
		if ( ioctl( s32SockFd, SIOCGIFFLAGS, ifr) == -1 )
		{
			DEBUG("ioctl get ip address: %s\n", strerror(errno) );
			close( s32SockFd );
            s32SockFd = -1;
			return -1;
		}

		if ( ((ifr->ifr_flags & IFF_LOOPBACK) == 0) && 
				(ifr->ifr_flags & IFF_UP) && 
				(strcmp(ifr->ifr_name, ps8IfName) == 0) )
		{
			pu8IpAddr[0] = (sin->sin_addr.s_addr)       & 0xFF;
			pu8IpAddr[1] = (sin->sin_addr.s_addr) >> 8  & 0xFF;
			pu8IpAddr[2] = (sin->sin_addr.s_addr) >> 16 & 0xFF;
			pu8IpAddr[3] = (sin->sin_addr.s_addr) >> 24 & 0xFF;
		}
		ifr++;
	}

	//DEBUG( "IpAddress = %03d.%03d.%03d.%03d\n", pu8IpAddr[0], pu8IpAddr[1], pu8IpAddr[2], pu8IpAddr[3]);

	 
	if ( pu8NetMask )
	{
		sin = (struct sockaddr_in *)(&ifr->ifr_addr);
		rs_strcpy_s(ifr->ifr_name, sizeof(ifr->ifr_name), ps8IfName);
		if ( ioctl( s32SockFd, SIOCGIFNETMASK, ifr ) == -1 )
		{
			DEBUG("ioctl get netmask: %s\n", strerror(errno) );
			close( s32SockFd );
            s32SockFd = -1;
			return -1;
		}

		pu8NetMask[0] = (sin->sin_addr.s_addr)       & 0xFF;
		pu8NetMask[1] = (sin->sin_addr.s_addr) >> 8  & 0xFF;
		pu8NetMask[2] = (sin->sin_addr.s_addr) >> 16 & 0xFF;
		pu8NetMask[3] = (sin->sin_addr.s_addr) >> 24 & 0xFF;

//		DEBUG( "pu8NetMask = %03d.%03d.%03d.%03d\n", pu8NetMask[0], pu8NetMask[1], pu8NetMask[2], pu8NetMask[3]);
	}
	close( s32SockFd );
    s32SockFd = -1;
	return 0;
}


#define MYNLMSG_OK(nlh,len) ((len) >= (int)sizeof(struct nlmsghdr) && \
		(int)(nlh)->nlmsg_len >= (int)sizeof(struct nlmsghdr) && \
		(int)(nlh)->nlmsg_len <= (len))

struct route_info {
	struct in_addr dstAddr;
	struct in_addr srcAddr;
	struct in_addr gateWay;
	char   ifName[IF_NAMESIZE];
};

RS_S32 ReadNlSock( RS_S32 sockFd, RS_S8 *bufPtr, RS_S32 seqNum, RS_S32 pId)
{
	struct nlmsghdr *nlHdr;
	RS_S32 readLen = 0, msgLen = 0;
	do
	{
		if( ( readLen = recv(sockFd, bufPtr, BUFSIZE - msgLen, 0) ) < 0 )
		{
			DEBUG( "socket read: %s\n", strerror(errno));
			return -1;
		}

		nlHdr = (struct nlmsghdr *)bufPtr;
		if ( (MYNLMSG_OK(nlHdr, readLen) == 0) || (nlHdr->nlmsg_type == NLMSG_ERROR))
		{
			DEBUG( "Error in recieved packet: %s\n", strerror(errno));
			return -1;
		}

		if ( nlHdr->nlmsg_type == NLMSG_DONE )
		{
			break;
		}
		else
		{
			bufPtr += readLen;
			msgLen += readLen;
		}
		if ( (nlHdr->nlmsg_flags & NLM_F_MULTI) == 0)
		{
			break;
		}
	} while((nlHdr->nlmsg_seq != (RS_U32)seqNum) || (nlHdr->nlmsg_pid != (RS_U32)pId));

	return msgLen;
}

RS_S32 ParseRoutes(struct nlmsghdr *nlHdr, struct route_info *rtInfo, RS_U8 *pu8GateWay, const RS_S8 *ps8IfName)
{
	struct rtmsg *rtMsg;
	struct rtattr *rtAttr;
	RS_S32 rtLen;
	bool bHasGateWay = false;

	rtMsg = (struct rtmsg *)NLMSG_DATA(nlHdr);
	if((rtMsg->rtm_family != AF_INET) || (rtMsg->rtm_table != RT_TABLE_MAIN))
	{
		return -1;
	}

	rtAttr = (struct rtattr *)RTM_RTA(rtMsg);
	rtLen = RTM_PAYLOAD(nlHdr);

	memset(rtInfo, 0, sizeof(struct route_info));

	//we care about only output interface & gateway
	for(;RTA_OK(rtAttr,rtLen);rtAttr = RTA_NEXT(rtAttr,rtLen)){
		switch(rtAttr->rta_type) {
			case RTA_OIF:
				if_indextoname(*(RS_S32 *)RTA_DATA(rtAttr), rtInfo->ifName);
				break;
			case RTA_GATEWAY:
				rtInfo->gateWay = *(struct in_addr *)RTA_DATA(rtAttr);
				bHasGateWay = true;
				break;
#if 0 
			case RTA_PREFSRC:
				rtInfo->srcAddr = *(struct in_addr *)RTA_DATA(rtAttr);
				break;
			case RTA_DST:
				rtInfo->dstAddr = *(struct in_addr *)RTA_DATA(rtAttr);
				break;
#endif
		}
	}
	
	if( bHasGateWay )
	{
		pu8GateWay[0] = rtInfo->gateWay.s_addr       & 0xFF;
		pu8GateWay[1] = rtInfo->gateWay.s_addr >> 8  & 0xFF,
			pu8GateWay[2] = rtInfo->gateWay.s_addr >> 16 & 0xFF,
			pu8GateWay[3] = rtInfo->gateWay.s_addr >> 24 & 0xFF;

		if(0 == strcmp(rtInfo->ifName, ps8IfName)) return 0;
	}	

	return -1;
}

RS_S32 GetGateWay( RS_U8 *pu8GateWay, const RS_S8 *ps8IfName )
{
	ASSERT( pu8GateWay );

	struct nlmsghdr *nlMsg;
	struct rtmsg *__attribute__((unused))rtMsg;
	struct route_info *rtInfo;
	RS_S8     s8MsgBuf[BUFSIZE] = {0};
	RS_S32    s32SockFd = -1;
	RS_S32    s32MsgSeq = 0;
	RS_S32    s32Len    = 0;

	if ( ( s32SockFd = socket( PF_NETLINK, SOCK_DGRAM, NETLINK_ROUTE )) < 0 )
	{
		DEBUG( "socket: %s\n", strerror(errno));
		return -1;
	}

	nlMsg = (struct nlmsghdr *)s8MsgBuf;
	rtMsg = (struct rtmsg *)NLMSG_DATA(nlMsg);

	nlMsg->nlmsg_len = NLMSG_LENGTH(sizeof(struct rtmsg));
	nlMsg->nlmsg_type = RTM_GETROUTE;

	nlMsg->nlmsg_flags = NLM_F_DUMP | NLM_F_REQUEST;
	nlMsg->nlmsg_seq = s32MsgSeq++;
	nlMsg->nlmsg_pid = getpid();

	if ( send( s32SockFd, nlMsg, nlMsg->nlmsg_len, 0) < 0 )
	{
		DEBUG( "Send: %s\n", strerror(errno));
		close( s32SockFd );
		return -1;
	}

	if (( s32Len = ReadNlSock( s32SockFd, s8MsgBuf, s32MsgSeq, getpid()) ) < 0) 
	{
		DEBUG( "Read From Socket Failed\n");
		close( s32SockFd );
		return -1;
	}

	rtInfo = (struct route_info *)malloc(sizeof(struct route_info));
	for ( ; MYNLMSG_OK(nlMsg, s32Len); nlMsg = NLMSG_NEXT( nlMsg, s32Len ))
	{
		memset(rtInfo, 0, sizeof(struct route_info));
		if( 0 == ParseRoutes( nlMsg, rtInfo, pu8GateWay, ps8IfName ) ) break;
	}

	close( s32SockFd );
    s32SockFd = -1;
	free(rtInfo);

//	DEBUG( "pu8GateWay = %03d.%03d.%03d.%03d\n", pu8GateWay[0], pu8GateWay[1], pu8GateWay[2], pu8GateWay[3]);

	return 0;
}

#include <linux/sockios.h>
#include <linux/mii.h>
RS_BOOL GetNetLinkState( const RS_S8 *pu8IfName )
{
	ASSERT(pu8IfName);
	RS_S32 s32SockFd = -1;
	struct ifreq ifr;
	mii_ioctl_data *mii = NULL;

	if ((s32SockFd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
	{
		DEBUG( "socket:%s\n", strerror(errno));
		return RS_FALSE;
	}

	memset(&ifr, 0, sizeof(ifr));
	rs_strncpy_s(ifr.ifr_name, sizeof(ifr.ifr_name), pu8IfName, IFNAMSIZ-1);
	ifr.ifr_name[IFNAMSIZ-1] = '\0';
	if (ioctl(s32SockFd, SIOCGMIIPHY, &ifr) < 0)
	{
		DEBUG( "ioctl:%s\n", strerror(errno));
		goto failed;
	}

	mii = (mii_ioctl_data *)&ifr.ifr_data;
	mii->reg_num = MII_BMSR;
	if (ioctl(s32SockFd, SIOCGMIIREG, &ifr) < 0)
	{
		DEBUG( "ioctl:%s\n", strerror(errno));
		goto failed;
	}
	close(s32SockFd);

	return (mii->val_out & BMSR_LSTATUS)?RS_TRUE:RS_FALSE;

failed:
	close(s32SockFd);
	s32SockFd = -1;
	return RS_FALSE;
}

RS_S32 GetDnsAddr( RS_U8 *pu8Dns )
{
	RS_S32 s32Fd,n;
    RS_S8 s8TmpBuff[101] = {0};
    RS_S8 s8Dns[25]      = {0};
	
    RS_U32 u32Dns = 0;
    RS_S8 *ps8Dns = s8Dns;
	
    //DEBUG( "GetDnsAddr...\n");

    if ( (s32Fd = open("/etc/resolv.conf", O_RDONLY)) < 0)
    {
		DEBUG( "open failed:%s\n", strerror(errno) );
        return -1;
    }

    if ((n = read(s32Fd ,s8TmpBuff,100)) < 0)
    {
		DEBUG( "read file error: %s\n", strerror(errno) );
        close(s32Fd);
        return -1;
    }
	close(s32Fd);

	RS_S8 *pStr1 = NULL;
	RS_S8 *pStr2 = NULL;

	if(n < 100)
	{
		s8TmpBuff[n+1] = '\0';
	}
	else
	{
		s8TmpBuff[100] = '\0';
	}

	if ( !( pStr1 = strstr(s8TmpBuff ,"nameserver ")))
	{
		DEBUG( "do not find nameserver \n" );
        close( s32Fd );
        return -1;
	}
    //DEBUG( "%s\n", pStr1 );

    pStr2 = strstr( pStr1, " " );
    pStr2++;
    while( (*pStr2 != '\n' ) && (*pStr2 != ' ' ) && (*pStr2 != '\0') )
	{
        *(ps8Dns++) = *(pStr2 ++);
	}
    DEBUG("%s\n", s8Dns );

    u32Dns = inet_addr( s8Dns );

    pu8Dns[0] = u32Dns & 0xFF;
    pu8Dns[1] = (u32Dns >> 8 ) & 0xFF;
    pu8Dns[2] = (u32Dns >> 16) & 0xFF;
    pu8Dns[3] = (u32Dns >> 24) & 0xFF;

	DEBUG( "DnsAddress = %03d.%03d.%03d.%03d\n", pu8Dns[0], pu8Dns[1], pu8Dns[2], pu8Dns[3]);

	return 0;
}

#if 0
static RS_S8  s8TelBuff[TELNET_BUF_SIZE] = {0};
static pthread_mutex_t Tel_Mutex = PTHREAD_MUTEX_INITIALIZER; 
static pthread_cond_t Tel_Cond   = PTHREAD_COND_INITIALIZER; 
static RS_BOOL bLogined  = false;
static RS_BOOL bTelStart = false;
static pthread_t sPid = 0;
static RS_VOID *TelnetLoop( RS_VOID *pArg )
{
	RS_S32 s32SockFd = (RS_S32)pArg;
	RS_S32 s32Bytes   = 0;
	RS_S32 s32ReadLen = 0;
	RS_S32 s32Ret     = -1;


	bTelStart = true;
	while (bTelStart)
	{
		fd_set rSet;
		FD_ZERO( &rSet );
		FD_SET( s32SockFd, &rSet);
		struct timeval tval = {2, 0};
		s32Ret = select( s32SockFd + 1, &rSet, NULL, NULL, &tval);
		if ( s32Ret < 0 )
		{
			DEBUG( "select error!\n" );
			return NULL;
		}

		 
        if ( FD_ISSET( s32SockFd, &rSet) ) 
		{
			if ( !bLogined )
			{
				s32Bytes = recv( s32SockFd, s8TelBuff, 1, 0 );
//				printf("%c", s8TelBuff[0]);
				if ( s8TelBuff[0] == '#' )
				{
					recv( s32SockFd, s8TelBuff, 1, 0 );        
					bLogined = true;
				}
			}
			else
			{
				while(1)
				{
					s32Bytes = recv( s32SockFd, s8TelBuff + s32ReadLen, 1, 0 );
//					printf("%c", s8TelBuff[s32ReadLen]);
					if ( s8TelBuff[s32ReadLen] == '#' )
					{
						recv( s32SockFd, s8TelBuff + s32ReadLen + 1, 1, 0 );
						pthread_cond_signal(&Tel_Cond);
						s32ReadLen = 0;
						break;
					}
					s32ReadLen += s32Bytes;
				}
			}
        }
	}

	return NULL;
}
#endif


#include "mxml-private.h"
#include "mxml.h"

#define DDNS_HOST      "www.goview8.co"
#define DDNS_SERV        "80"

#define GET_IP_HOST      "checkip.dyndns.org"
#define GET_IP_HOST_URL  "/"
#define GET_IP_SERV      "80"

#define GET_IP_HTTP_FORMAT   "GET http://%s%s HTTP/1.0\r\n\r\n"

#define GET_IP_HTTP_FORMAT_F \
        "GET %s " \
        "HTTP/1.1\r\n" \
        "Host: %s\r\n" \
        "User-Agent: curl/8.12.1\r\n" \
        "Accept: */*\r\n\r\n"

#define DDNS_REG_HTTP_FORMAT \
        "GET /devregister.php?" \
        "RemoteIP=%s&" \
        "LocalIP=%s&" \
        "MediaPort=%d&" \
        "HttpPort=%d&" \
        "ChannelNum=%d&" \
        "DevType=%s&" \
        "DevName=%s&" \
        "Mac=%s&" \
        "Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.goview8.co""\r\n\r\n"

#define DDNS_UPDATE_HTTP_FORMAT \
        "GET /devupdate.php?" \
		"DevID=%s&" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.goview8.co""\r\n\r\n"



#define URMET_DDNS_HOST        "www.urmetddns.com"
#define URMET_DDNS_SERV        "80"

#define URMET_DDNS_REG_HTTP_FORMAT \
        "GET /devregister.php?" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.urmetddns.com""\r\n\r\n"

#define URMET_DDNS_UPDATE_HTTP_FORMAT \
        "GET /devupdate.php?" \
		"DevID=%s&" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.urmetddns.com""\r\n\r\n"

//Alphatech DDNS server 
#define ALPHATECH_DDNS_HOST        "www.pdvr.co"
#define ALPHATECH_DDNS_SERV        "80"

#define ALPHATECH_DDNS_REG_HTTP_FORMAT \
        "GET /devregister.php?" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.pdvr.co""\r\n\r\n"

#define ALPHATECH_DDNS_UPDATE_HTTP_FORMAT \
        "GET /devupdate.php?" \
		"DevID=%s&" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.pdvr.co""\r\n\r\n"


#define GTC_DDNS_HOST       "www.eye-gtc.co"
#define GTC_DDNS_SERV        "80"

#define GTC_DDNS_REG_HTTP_FORMAT \
        "GET /devregister.php?" \
        "RemoteIP=%s&" \
        "LocalIP=%s&" \
        "MediaPort=%d&" \
        "HttpPort=%d&" \
        "ChannelNum=%d&" \
        "DevType=%s&" \
        "DevName=%s&" \
        "Mac=%s&" \
        "Key=%s" \
        "HTTP/1.0\r\n" \
        "Host:" "www.eye-gtc.co""\r\n\r\n"

#define GTC_DDNS_UPDATE_HTTP_FORMAT \
        "GET /devupdate.php?" \
        "DevID=%s&" \
        "RemoteIP=%s&" \
        "LocalIP=%s&" \
        "MediaPort=%d&" \
        "HttpPort=%d&" \
        "ChannelNum=%d&" \
        "DevType=%s&" \
        "DevName=%s&" \
        "Mac=%s&" \
        "Key=%s" \
        "HTTP/1.0\r\n" \
        "Host:" "www.eye-gtc.co""\r\n\r\n"

#define	DYNDNS_IP_SERVER_CHECK_E     0
#define	DYNDNS_IP_SERVER_DYNM_E      1 
#define	DYNDNS_IP_SERVER_3322_E      2 
#define	DYNDNS_IP_SERVER_TOOLS_E     3 
#define	DYNDNS_IP_SERVER_LOREX_E     4
#define	DYNDNS_IP_SERVER_FLIR_E      5
#define	DYNDNS_IP_SERVER_URMET_E     6
#define	DYNDNS_IP_SERVER_MAX_E       7 

typedef struct {
	int   dyndns_ip_server_id;
	const char *dyndns_ip_server_name;
	const char *dyndns_ip_server_url;
}Dyndns_IP_Server_S;

Dyndns_IP_Server_S dns_ip_server_choice[] = {

	{
		DYNDNS_IP_SERVER_CHECK_E,
		"checkip.dyndns.org",
		"/",
	},

	{
		DYNDNS_IP_SERVER_DYNM_E,
		"dynamic.zoneedit.com",
		"/checkip.html",
	},
	{
		DYNDNS_IP_SERVER_3322_E,
		"members.3322.org",
		"/dyndns/getip",
	},
	{
		DYNDNS_IP_SERVER_TOOLS_E,
		"www.networksecuritytoolkit.org",
		"/nst/tools/ip.php",
	},
	{
		DYNDNS_IP_SERVER_LOREX_E,
		"dns1.lorexddns.net",
		"/nic/ipreferrer.php",
	},
	{
		DYNDNS_IP_SERVER_FLIR_E,
		"sdn.myddns-flir.com",
		"/nic/ipreferrer.php",
	},
	{
		DYNDNS_IP_SERVER_URMET_E,
		"ddns.urmet.com",
		"/myip.php",
	},

	{
		DYNDNS_IP_SERVER_MAX_E,
		NULL,
		NULL,
	},
};


RS_S8 *StrToLower( RS_S8 *ps8Str )
{
	ASSERT( ps8Str );

	RS_S8 *ps8Tmp = ps8Str;

	while( *ps8Tmp != '\0')
	{
		*ps8Tmp = tolower( *ps8Tmp );
		ps8Tmp++;
	}

	return ps8Str;
}

RS_S8 *StrToUpper( RS_S8 *ps8Str )
{
	ASSERT( ps8Str );

	RS_S8 *ps8Tmp = ps8Str;

	while( *ps8Tmp != '\0')
	{
		*ps8Tmp = toupper( *ps8Tmp );
		ps8Tmp++;
	}

	return ps8Str;
}
/*
 *@remark ??url?D?é?ü3???μ?????×a???a"%20"
 *@param ps8SrcStr ?-ê?×?·?′?(?é?ü′?????μ?×?·?′?)
 *@param ps8DesStr ±￡′??á1?μ?×?·?′??o3???(2?′?????μ?×?·?′?￡?????óé"%20"ì???)
 *@return ps8DesStr ?á1??o′???μ?ê×μ??·
 *@note ps8DesStrμ?′óD??′×??D??￡?ê1ó?ê±Dèòa×?1?′ó·à?1?ú′?????(×a??oóμ?×?·?′?′óóúμèóú?-ê?
 *	   ×?·?′?μ?3¤?è)
 */
static RS_S8 *ReplaceUrlSpace(const RS_S8 *ps8SrcStr,RS_S8 *ps8DesStr)
{
	ASSERT(ps8SrcStr);
	ASSERT(ps8DesStr);
	
	const RS_S8 *ps8SrcPos = ps8SrcStr;
	RS_S8 *ps8DesPos = ps8DesStr;
	
	while(*ps8SrcPos!= '\0')
	{
		if(*ps8SrcPos == ' ')
		{
			*ps8DesPos++ = '%';
			*ps8DesPos++ = '2';
			*ps8DesPos++ = '0';
			ps8SrcPos++;
			continue;
		}
		*ps8DesPos++ = *ps8SrcPos++;
	}
	*ps8DesPos = '\0';
	return ps8DesStr;
}

RS_S32 ReadHttpHeader( RS_S32 s32SockFd, RS_S8 *ps8Head, RS_S32 *s32Code, RS_S32 *s32CtentLen, RS_S32 ps8Head_size)
{
	ASSERT( ps8Head );

	RS_S32 s32Ret = 0;
	RS_U32 u32RecvLen = 0;
	RS_S8 s8RecvBuf[2]   = {'\0'};
	RS_S8 s8TmpHead[1024] = {'\0'}; 
	RS_S8 s8Flag = 0;
	*s32Code = 0;

	while (1)
	{
		s32Ret = ReadData( s32SockFd, s8RecvBuf, 1, 5 );
		if(s32Ret < 0)
		{
			DEBUG( "ReadData error!\n" );
			return -1;
		}

		DEBUG("%c", s8RecvBuf[0]);
		switch(s8RecvBuf[0]) {
			case '\r':
				s8Flag++;
				break;
			case '\n':
				s8Flag++;
				break;
			default:
				s8Flag = 0;
				break;
		}

		strcat_s( ps8Head, ps8Head_size, s8RecvBuf );
		u32RecvLen += 1;
		if ( s8Flag >= 4 ) 
		{
			break;
		}
		if(u32RecvLen >= 1023)
			break;
	}
	ps8Head[u32RecvLen] = '\0';
	rs_strcpy_s( s8TmpHead, sizeof(s8TmpHead), ps8Head );

	StrToLower( s8TmpHead );

	RS_S8 *ps8Tmp  = s8TmpHead;
	RS_S8 *ps8Code = NULL;

	ps8Tmp = strstr( s8TmpHead, "http/1.0 " );
	if ( !ps8Tmp ) {
		ps8Tmp = strstr( s8TmpHead, "http/1.1 " );
	}
	if ( !ps8Tmp ) {
		printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
		return -1;
	}

	ps8Tmp = ps8Tmp + strlen("http/1.0 ");
	ps8Code = strsep( &ps8Tmp, " " );
	*s32Code = atoi( ps8Code );

	RS_S8 *ps8CtenLen = NULL;
	ps8Tmp = strcasestr( ps8Tmp, "content-length" );
	if ( !ps8Tmp )
	{
		DEBUG( "no content length!\n" );
		return -2;
	}

	ps8CtenLen = strsep( &ps8Tmp, ":" );
	ps8CtenLen = ps8Tmp;
	*s32CtentLen = atoi( ps8CtenLen );

	return u32RecvLen;
}

static int do_parse_my_ip_address(char *rsp_data, char *ip)
{
	int ip1 = 0, ip2 = 0, ip3 = 0, ip4 = 0;
	int count;
	char *p_ip;
	char *p_current_str = rsp_data;
	int found;
	char new_ip_str[16];

	if ( rsp_data == NULL)
	{
		return  -1;
	}

	found = -1;
	do
	{
		p_ip = strpbrk(p_current_str, "0123456789");
		if (p_ip != NULL)
		{
			count = sscanf(p_ip, "%d.%d.%d.%d", &ip1, &ip2, &ip3, &ip4);
			if (count != 4 ||
					ip1 <= 0 || ip1 > 255 ||
					ip2 < 0 || ip2 > 255 ||
					ip3 < 0 || ip3 > 255 ||
					ip4 < 0 || ip4 > 255 )
			{
				p_current_str = p_ip + 1;
			}
			else
			{
				found = 1;
				break;
			}
		}
	}
	while(p_ip != NULL);

	if (found)
	{
		rs_snprintf_s(new_ip_str, 16, 16-1, "%d.%d.%d.%d", ip1, ip2, ip3, ip4);
		if (strcmp(new_ip_str, "0.0.0.0") == 0)
			return -1;

		if (strcmp(new_ip_str, ip) != 0)
			rs_memcpy_s(ip, 16, new_ip_str, 16);

		return 0;
	}

	return -1;
}

RS_S32 GetMyIpAddr(RS_S8 *ps8MyIp, DEV_INFO_S *pDinfo)
{
	RS_S8  s8ReqStr[128]  = {0};
    RS_S8 s8HeaderStr[1024] = {0};
    RS_S8  *s8RspStr = NULL;
    RS_S8  *ptmp= NULL;
	RS_S32 code    = 200  ; 
	RS_S32 rsp_len = 0;

	RS_S32 s32SockFd = -1;
	RS_S32 i =0;
	const char *ip_server;
	const char *ip_server_url;

	for(i = 0; i < DYNDNS_IP_SERVER_MAX_E; i++)
	{
		ip_server     = dns_ip_server_choice[i].dyndns_ip_server_name;
		ip_server_url = dns_ip_server_choice[i].dyndns_ip_server_url; 
		DEBUG("i=%d, server:%s\n",i,ip_server);
		if(pDinfo->s8UrMetDdnsFlag == 1)
		{
			if(i == DYNDNS_IP_SERVER_URMET_E)
			{
				if ( (s32SockFd = TcpConnect( ip_server, GET_IP_SERV, 10 )) < 0 ) 
				{
					continue;
				}
				rs_snprintf_s(s8ReqStr, sizeof(s8ReqStr), sizeof(s8ReqStr)-1, GET_IP_HTTP_FORMAT, 
						ip_server, ip_server_url);
			}
			else
			{
				continue;
			}
		}
		else
		{
			if(i > 3 && i != DYNDNS_IP_SERVER_URMET_E)
			{
				if ( (s32SockFd = TcpConnect( ip_server, "8245", 10 )) < 0 ) 
				{
					continue;
				}

				rs_snprintf_s(s8ReqStr, sizeof(s8ReqStr), sizeof(s8ReqStr)-1, GET_IP_HTTP_FORMAT_F, 
						ip_server_url, ip_server);
			}
			else
			{
				if ( (s32SockFd = TcpConnect( ip_server, GET_IP_SERV, 10 )) < 0 ) 
				{
					continue;
				}
				rs_snprintf_s(s8ReqStr, sizeof(s8ReqStr), sizeof(s8ReqStr)-1, GET_IP_HTTP_FORMAT, 
						ip_server, ip_server_url);
			}
		}
		DEBUG("reqmsg :%s\n",s8ReqStr);

		if ( WriteData( s32SockFd, s8ReqStr, strlen(s8ReqStr), 20 ) < 0 ) {
			close(s32SockFd);
			DEBUG("writeerror\n");
			continue;
		}
		memset(s8HeaderStr,0,sizeof(s8HeaderStr));
		if ( (ReadHttpHeader(s32SockFd, s8HeaderStr, &code, &rsp_len, sizeof(s8HeaderStr)) < 0)&& (code != 200) ) {
			close(s32SockFd);
			continue;
		}
		if(rsp_len <= 0)
		{
			rsp_len = 128;
			s8RspStr = new char[rsp_len];
			memset(s8RspStr, 0, rsp_len);
			if ( (rsp_len = RecvTimeOut( s32SockFd, s8RspStr, rsp_len, 10 )) < 0 ) {
				close(s32SockFd);
				DEBUG("readerror\n");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
		}
		else if(rsp_len < 64)
		{
			int tempSize = rsp_len;
			if(tempSize < 0)
			{
				tempSize = abs(tempSize);
			}
			else if(tempSize >= rsp_len)
			{
				tempSize = rsp_len;
			}

			s8RspStr = new char[tempSize];
			memset(s8RspStr, 0, rsp_len);
			if ( ReadData( s32SockFd, s8RspStr, rsp_len, 20 ) < 0 ) {
				close(s32SockFd);
				DEBUG("readerror\n");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
		}
		else
		{
			if(rsp_len > 1024)
				rsp_len = 1024;
			
			int tempSize = rsp_len;
			if(tempSize < 0)
			{
				tempSize = abs(tempSize);
			}
			else if(tempSize >= rsp_len)
			{
				tempSize = rsp_len;
			}

			s8RspStr = new char[tempSize];
			
			memset(s8RspStr, 0, rsp_len);
			if ( ReadData( s32SockFd, s8RspStr, rsp_len, 20 ) < 0 ) {
				close(s32SockFd);
				DEBUG("readerror\n");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
			DEBUG("recv=%s\n len=%d\n",s8RspStr, rsp_len);
			s8RspStr[rsp_len] = '\0';
			if(strlen(s8RspStr) > 32)
			{
				ptmp = strcasestr(s8RspStr, "Current IP Address");
				if(ptmp != NULL)
				{
					rs_strcpy_s(s8RspStr, rsp_len, ptmp);
				}
				else
				{
					delete s8RspStr;
					s8RspStr = NULL;
					close(s32SockFd);
					continue;
				}
			}
		}

		close(s32SockFd);

		s8RspStr[rsp_len] = '\0';
		if(i > 3)
		{
			if ( (rsp_len < 4) || strlen(s8RspStr) > 100 ||
					(do_parse_my_ip_address(s8RspStr, ps8MyIp) < 0))
			{
				DEBUG("Request Ip address failed! Ip Server response error!");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
		}
		else
		{
			if ( (rsp_len < 4) ||strlen(s8RspStr) > 100 ||  (do_parse_my_ip_address(s8RspStr, ps8MyIp) < 0))
			{
				DEBUG("Request Ip address failed! Ip Server response error!");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
		}

		if(NULL != s8RspStr) {
			delete s8RspStr;
			s8RspStr = NULL;
			DEBUG("my wan ip:%s\n",ps8MyIp);
			return 0;
		}
	}
	return -1;
}

RS_S32 Ddns_Register(DEV_INFO_S *pstDevInfo, RS_S32 *s32Result, RS_S8 *ps8DevID, int size)
{
	ASSERT(pstDevInfo);
	ASSERT(s32Result);
	ASSERT(ps8DevID);

	RS_S32 s32SockFd = -1;
	const RS_S8 *ps8Result = NULL;
	RS_S8 s8MyIp[16] = {0};
	RS_S8 s8DesStr[128] = {0};

	if (GetMyIpAddr(s8MyIp, pstDevInfo) < 0)
	{
		return 27;
	}

	DEBUG( "my ip is: %s\n", s8MyIp);
  
  
	if ( pstDevInfo->s8UrMetDdnsFlag == 1)
	{
		if ( (s32SockFd = TcpConnect( URMET_DDNS_HOST, URMET_DDNS_SERV, 10 )) < 0 ) {
			return 1;

		}
		rs_snprintf_s(s8Buffer, sizeof(s8Buffer), sizeof(s8Buffer)-1, URMET_DDNS_REG_HTTP_FORMAT,
				s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );

	}
	else if(pstDevInfo->s8AlphatechDdnsFlag == 1)
	{
		if ( (s32SockFd = TcpConnect( ALPHATECH_DDNS_HOST, ALPHATECH_DDNS_SERV, 10 )) < 0 ) {
			return 1;
		}
		rs_snprintf_s(s8Buffer, sizeof(s8Buffer), sizeof(s8Buffer)-1, ALPHATECH_DDNS_REG_HTTP_FORMAT,
				s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );

	}
    else if(1 == pstDevInfo->s8GtcDdnsFlag) //GTC DDNS
    {
        if ((s32SockFd = TcpConnect(GTC_DDNS_HOST, GTC_DDNS_SERV, 10)) < 0 ) {
            return 1;
        }
        rs_snprintf_s(s8Buffer, sizeof(s8Buffer), sizeof(s8Buffer)-1, GTC_DDNS_REG_HTTP_FORMAT,
                s8MyIp,
                pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort,
                pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
                pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
                pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );
    }
	else 
	{
		if ( (s32SockFd = TcpConnect( DDNS_HOST, DDNS_SERV, 10 )) < 0 ) {
			return 1;
		}
		rs_snprintf_s(s8Buffer, sizeof(s8Buffer), sizeof(s8Buffer)-1, DDNS_REG_HTTP_FORMAT,
				s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );
	}
    DEBUG("request string: %s\n", s8Buffer);
    printf("send buffer = %s\n", s8Buffer);
	s8Buffer[2047] = '\0';
	if ( WriteData( s32SockFd, s8Buffer, strlen(s8Buffer), 20 ) < 0 ) {
		close(s32SockFd);
		return 11;
	}

	RS_S32 code = 0, rsp_len = 0;
	memset(s8Buffer, 0, sizeof(s8Buffer));
	int revlen = ReadHttpHeader(s32SockFd, s8Buffer, &code, &rsp_len, sizeof(s8Buffer));
	if(revlen < 0)
	{
		close(s32SockFd);
		return 13;
	}

	if(revlen > 2048)
	{
		revlen = 2048;
	}
	s8Buffer[revlen - 1] = '\0';
	if(strcasestr(s8Buffer,"200 OK") == NULL )
	{
		close(s32SockFd);
		DEBUG( "response string: %s\n", s8Buffer);
		return 13;
	}
	if ( ReadData( s32SockFd, s8Buffer, rsp_len, 20 ) < 0 ) {
		close(s32SockFd);
		return 13;
	}
	
	DEBUG( "response string: %s\n", s8Buffer);
    //printf("receive buffer = %s\n", s8Buffer);

	mxml_node_t *tree, *root, *node;
	tree = mxmlLoadString(NULL, NULL, s8Buffer);
	root = mxmlFindElement(tree, tree, "response", "command", NULL, MXML_DESCEND_ALL);
	if (!root) {
		DEBUG( "root is NULL!\n");
		close(s32SockFd);
		return 14;
	}
	node = mxmlFindElement(root, root, "result", NULL, NULL, MXML_DESCEND_ALL);
	if (!node) {
		DEBUG( "node is NULL!\n");
		close(s32SockFd);
		return 14;
	}

	ps8Result = mxmlElementGetAttr(node, "code");
	if (!ps8Result) {
		close(s32SockFd);
		return 14;
	}
	*s32Result = atoi(ps8Result);
	DEBUG( "s32Result = %d\n", *s32Result);

	node = mxmlFindElement(root, root, "DevID", NULL, NULL, MXML_DESCEND_ALL);
	if (!node) {
		DEBUG( "node is NULL!\n");
		close(s32SockFd);
		return 14;
	}
	rs_strncpy_s(ps8DevID, size, node->child->value.text.string, 20);
	DEBUG("DevID = %s\n", ps8DevID);

	mxmlDelete(tree);
	close(s32SockFd);

	return 0;
}

RS_S32 Ddns_Update(DEV_INFO_S *pstDevInfo, RS_S32 *s32Result, RS_S8 *ps8DevID, int size)
{
	ASSERT(pstDevInfo);
	ASSERT(s32Result);
	ASSERT(ps8DevID);
	RS_S32 s32SockFd = -1;
	const RS_S8 *ps8Result = NULL;
	RS_S8 s8MyIp[16] = {0};
	RS_S8 s8DesStr[128] = {0};

	if (GetMyIpAddr(s8MyIp, pstDevInfo) < 0)
	{
		return 27;
	}

	DEBUG( "my ip is: %s\n", s8MyIp);

	
	if ( pstDevInfo->s8UrMetDdnsFlag == 1)
	{
		if ( (s32SockFd = TcpConnect( URMET_DDNS_HOST, URMET_DDNS_SERV, 10 )) < 0 ) {
			return 1;

		}
		rs_snprintf_s(s8Buffer, sizeof(s8Buffer), sizeof(s8Buffer)-1, URMET_DDNS_UPDATE_HTTP_FORMAT,
				pstDevInfo->ps8DevID, s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );
	}
	else if ( pstDevInfo->s8AlphatechDdnsFlag == 1)
	{
		if ( (s32SockFd = TcpConnect( ALPHATECH_DDNS_HOST, ALPHATECH_DDNS_SERV, 10 )) < 0 ) {
			return 1;

		}
		rs_snprintf_s(s8Buffer, sizeof(s8Buffer), sizeof(s8Buffer)-1, ALPHATECH_DDNS_UPDATE_HTTP_FORMAT,
				pstDevInfo->ps8DevID, s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );
	}
    else if(1 == pstDevInfo->s8GtcDdnsFlag) //GTC DDNS
    {
        if ((s32SockFd = TcpConnect( GTC_DDNS_HOST, GTC_DDNS_SERV, 10 )) < 0 ) {
            printf("Tcp connnect failed ..........\n");
            return 1;
        }
        rs_snprintf_s(s8Buffer, sizeof(s8Buffer), sizeof(s8Buffer)-1, GTC_DDNS_UPDATE_HTTP_FORMAT,
                pstDevInfo->ps8DevID, s8MyIp,
                pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort,
                pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
                pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
                pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );        
    }
    else
	{
		if ( (s32SockFd = TcpConnect( DDNS_HOST, DDNS_SERV, 10 )) < 0 ) {            
			return 1;
		}
		rs_snprintf_s(s8Buffer, sizeof(s8Buffer), sizeof(s8Buffer)-1, DDNS_UPDATE_HTTP_FORMAT,
				pstDevInfo->ps8DevID, s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );
	}
	DEBUG("request string: %s\n", s8Buffer);
	s8Buffer[2047] = '\0';
    //printf("Send s8Buffer = %s\n", s8Buffer);
	if ( WriteData( s32SockFd, s8Buffer, strlen(s8Buffer), 20 ) < 0 ) {
		close(s32SockFd);
		return 11;
	}

	RS_S32 code = 0, rsp_len = 0;
	memset(s8Buffer, 0, sizeof(s8Buffer));
	int revlen = ReadHttpHeader(s32SockFd, s8Buffer, &code, &rsp_len, sizeof(s8Buffer));
	if(revlen < 0)
	{
		close(s32SockFd);
		return 13;
	}
	if(revlen > 2048)
	{
		revlen = 2048;
	}
	
	s8Buffer[revlen -1] = '\0';
	if(strcasestr(s8Buffer,"200 OK") == NULL )
	{
		close(s32SockFd);
		DEBUG( "response string: %s\n", s8Buffer);
		return 13;
	}
	if ( ReadData( s32SockFd, s8Buffer, rsp_len, 20 ) < 0 ) {
		close(s32SockFd);
		return 13;
	}
	s8Buffer[rsp_len] = '\0';
	DEBUG("response string: %s\n", s8Buffer);
    //printf("......... Reve s8Buffer = %s\n", s8Buffer);

	mxml_node_t *tree, *root, *node;
	tree = mxmlLoadString(NULL, NULL, s8Buffer);
	root = mxmlFindElement(tree, tree, "response", "command", NULL, MXML_DESCEND_ALL);
	if (!root) {
		DEBUG("root is NULL!\n");
		close(s32SockFd);
		return 14;
	}
	node = mxmlFindElement(root, root, "result", NULL, NULL, MXML_DESCEND_ALL);
	if (!node) {
		DEBUG("node is NULL!\n");
		close(s32SockFd);
		return 14;
	}

	ps8Result = mxmlElementGetAttr(node, "code");
	if (!ps8Result) {
		close(s32SockFd);
		return 14;
	}
	*s32Result = atoi(ps8Result);
	DEBUG("s32Result = %d\n", *s32Result);

	node = mxmlFindElement(node, root, "DevID", NULL, NULL, MXML_DESCEND_ALL);
	if (!node || !node->child) {
		DEBUG("node is NULL!\n");
		close(s32SockFd);
		return 14;
	}
	DEBUG("--------DevID = %s\n", ps8DevID);
	rs_strncpy_s(ps8DevID, sizeof(ps8DevID), node->child->value.text.string, 20);
	DEBUG("DevID = %s\n", ps8DevID);

	mxmlDelete(tree);
	close(s32SockFd);

	return 0;
}


RS_S32 base64(const void *in, unsigned int inlen, char *out)
{
	static char _base64[] = 
		"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+ /";
	char *p;
	unsigned int  c, i;
	unsigned char *q;
	p = out;
	q = (unsigned char *)in;
	
	if(!in || !out) return -1;

	for(i = 0; i < inlen;) {
		c = q[i ++];
		c *= 256;
		if(i < inlen) c += q[i];
		i ++;
		c *= 256;
		if(i < inlen) c += q[i];
		i ++;
		p[0] = _base64[(c & 0x00fc0000) >> 18];
		p[1] = _base64[(c & 0x0003f000) >> 12];
		p[2] = _base64[(c & 0x00000fc0) >> 6];
		p[3] = _base64[(c & 0x0000003f) >> 0];
		if(i > inlen) p[3] = '=';
		if(i > inlen + 1) p[2] = '=';
		p += 4;
	}
	*p = 0;
	return strlen(out);
}

RS_S32 GetMacAddress(const RS_S8 *ps8EthName, RS_U8 *pu8Mac)
{
	RS_S32 SocketFd = 0; 
	struct ifreq mac; 
	memset(&mac, 0, sizeof(mac));
	SocketFd = socket(AF_INET, SOCK_DGRAM, 0);
	if(SocketFd > 0) 
	{    
		rs_strcpy_s(mac.ifr_name, sizeof(mac.ifr_name), ps8EthName);  // "eth0"

		if(ioctl(SocketFd, SIOCGIFHWADDR, &mac) == 0)
		{    
			close(SocketFd);
			for(RS_S32 i = 0; i < 6; i++) 
			{    
				pu8Mac[i] = mac.ifr_hwaddr.sa_data[i];
				//              fprintf(stderr, "%02X ", pMac[i]);
			}    
			//          fprintf(stderr, "\n");
			return 0;
		}    
		close(SocketFd);
	}    

	return -1;
}


