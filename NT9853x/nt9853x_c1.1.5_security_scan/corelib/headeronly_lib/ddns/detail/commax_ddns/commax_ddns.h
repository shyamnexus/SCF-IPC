#ifndef __COMMAX_DDNS_H__
#define __COMMAX_DDNS_H__

#ifdef __cplusplus
#if _cplusplus
extern "C"{
#endif
#endif

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;
typedef unsigned long long u64;

typedef enum{
	CMX_SUCCESS = 0,
	CMX_NOT_EXIST_NECESSARY_PARAMS = 1,	//not exist necessary params
	CMX_AUTH_ERR = 2,				    //id or password error
	CMX_NOT_EXIST_DATA = 3,				//not exist data
	CMX_DATA_UPDATE_FAIL = 4,			//data update fail
	CMX_DATA_INSERT_FAIL = 5,			//data insert fail
	CMX_DATA_SELECT_FAIL = 6,			//data select fail
	CMX_HOST_NOT_EXIT = 7,				//host not exit(Able to use)
	CMX_HOST_EXIT = 8,					//host name exit (Unable to use)
	CMX_ID_OR_PASSWORD_EMPTY = 9,		//id or password is empty
	CMX_NETWORK_ERR = 10,				//network error
	CMX_RCODE_MAX						//unknown error
}CMX_RCODE_E;

typedef enum{
	CMX_DEV_TYPE_IPC = 0,	//IP camera
	CMX_DEV_TYPE_DVR = 1, 	//dvr
	CMX_DEV_TYPE_NAS = 2  	//NAS
}CMX_DEV_TYPE_E;

typedef struct{
	const char *account;	//DDNS server user account   (Encryption needed)
	const char *password;	//DDNS server user password (Encryption needed)
	char usn[64];			//Unique device number	
}CommaxAuthor_t;

typedef struct{
	CMX_DEV_TYPE_E deviceType; 	   //kind of device  ;required
	char fwVersion[64];   		   // Firmware version
	char brand[64];	               //brand name	    ;required
	char productsn[128];           //Product model number ;required
	char unicasturl1[128];         //Unicast First URL ;required(Cameara only) In case of Device=0
	char unicasturl2[128];         //(only camera)
	char hostname[128];    
}CommaxSystem_t;

typedef struct{
	char mac[64];		//mac address
	char ip[15];		//Camera Private IP address
	char extip[15];		//
	u16  httpport;		//
	u16  rtspport;
	u16  audioport;		//External Audio access
	u16  controlport;	//External control port
	u16  inthttpport;	//Internal web access port
	u16  intrtspport;	//Internal video access port
	u16  intaudioport;  //Internal audio access port
	u16  intcontrolport;//Internal control port
	
}CommaxNetwork_t;

typedef struct{
	char temper[6];  //Internal temperature (Only camear)
	/*Check whether DDNS service is active or not ;
	  0 - ddns service is inactive
	  1 - ddns service is active
	 */
	char ddnsstat;	 
}CommaxStatus_t;

typedef struct{
	CommaxAuthor_t  author;
	CommaxSystem_t  system;
	CommaxNetwork_t network;
	CommaxStatus_t  status;
}CommaxDnsInfo_t;

/*regist the hostname*/

CMX_RCODE_E COMMAX_DDNS_Register(CommaxDnsInfo_t *ddnsInfo);

/*check the hostname if was used*/
CMX_RCODE_E COMMAX_DDNS_DupChk(CommaxDnsInfo_t *ddnsInfo);

#ifdef __cplusplus
#if _cplusplus
}
#endif
#endif

#endif
