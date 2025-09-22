/********************************************************
  File name: commontype.h
  Author:wz gx
  Date: 2015/01/07
  Description:       
********************************************************/

#ifndef __COMMON_TYPE_H__
#define __COMMON_TYPE_H__
#include "commonenum.h"
#include <string>
#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif

#endif /* __cplusplus */

typedef unsigned char           RS_U8;
typedef unsigned short          RS_U16;
typedef unsigned int            RS_U32;
typedef unsigned long           RS_ULONG;
typedef unsigned long long      RS_U64;
typedef char                    RS_S8;
typedef short                   RS_S16;
typedef int                     RS_S32;
typedef long                    RS_SLONG;
typedef long long               RS_S64;
typedef float                   RS_FLOAT;
typedef double                  RS_DOUBLE;
typedef void                    RS_VOID;
typedef unsigned long           SIZE_T;
typedef unsigned char           BYTE;
typedef unsigned short          WORD;
typedef unsigned int            UINT;
typedef unsigned long           DWORD;
typedef unsigned long long      ULONGLONG;
typedef int                     channelid_t;
typedef RS_U64                  RECORD_TYPE_E;


#ifndef __PLATFORM_NT9852X__
#define RS_VOID                 void
#endif

//compile verify 8 byte alignment
#ifndef COMPILEVERIFY
#define COMPILEVERIFY(exp)  extern RS_S32 __compile_verify(RS_S32[(exp%8)?-1:1])
#endif

#define ASSERT_ON
#ifdef ASSERT_ON
#define ASSERT(exp) ((void)((exp) ? 1 : (printf("\033[47;31m[%s] <%s>(%d) ASSERT failed \033[0m\n", __FILE__, __func__, __LINE__), abort(), 0)))
#else
#define ASSERT(exp)
#endif

typedef struct _size_t_
{
    RS_S32 w;
    RS_S32 h;
}Size_t;

typedef struct _point_t_
{
    RS_S32 x;
    RS_S32 y;
}Point_t;

typedef struct _line_t
{
    RS_S16     StartX;
    RS_S16     StartY;
    RS_S16     EndX;
    RS_S16     EndY;
}Line_t;

typedef struct _rect_t_
{
	RS_S32     X;		 
	RS_S32     Y;
	RS_S32     Width;	 
	RS_S32     Height;
}Rect_t;

typedef struct _date_time_t_
{
	RS_U16    year;
	RS_U8     month;
	RS_U8     day;
	RS_U8     hour;
	RS_U8     minute;
	RS_U8     second;
	RS_U8 	  week;
}DateTime_t;

typedef struct{
	BYTE Hour;
	BYTE Minute;
	BYTE Second;
	BYTE rev;
}TimeSet_t;

typedef struct _qp_t_
{
	RS_U32 Qp1;
	RS_U32 Qp2;
}Qp_t;
/*          VBR QP    0 ~5         
  ，6         */
#if defined(__PLATFORM_MTK_SSC379G__)
const Qp_t TABLE_VBR_QP[7] =
{
	{41, 48},/*MinQp,MazQp*/
	{37, 47},
	{33, 44},
	{29, 44},
	{25, 44},
	{15, 44},
	{29, 44},
};
#else
const Qp_t TABLE_VBR_QP[7] =
{
	{41, 51},/*MinQp,MazQp*/
	{37, 47},
	{33, 44},
	{29, 44},
	{25, 44},
	{15, 44},
	{29, 44},
};
#endif
const Qp_t TABLE_MJPEG_VBR_QP[7] =
{
	{15, 30},/*MinQp,MazQp*/
	{25, 40},
	{35, 50},
	{45, 60},
	{55, 70},
	{65, 80},
	{75, 90},
};
/*          FIX QP    0 ~5         
  ，6         */
const Qp_t TABLE_FIX_QP[7] =
{
	{40, 40},/*PQp,IQp*/
	{36, 36},
	{32, 32},
	{28, 28},
	{24, 24},
	{20, 20},
	{28, 28},
};

 
typedef struct _Preset_Inf_t
{
	unsigned int zoom[255];
	unsigned int focus[255];
}PresetInf_t;

 
typedef struct _Watch_Point_t
{
	BYTE Enabled;
	BYTE Preset;
}WatchPoint_t;

typedef struct _ipc_to_sensor_infor_t_
{
	RS_BOOL		WhiteBlackPointEnable;
	RS_BOOL		AGCSliderEnable;
	RS_U8       reserve[126];
}IpcToSensorInfor_t;

typedef struct _arp_msg_t_ {
    /* Ethernet header */
    RS_U8  h_dest[6];     /* 00 destination ether addr */
    RS_U8  h_source[6];   /* 06 source ether addr */
    RS_U16 h_proto;       /* 0c packet type ID field */

    /* ARP packet */
    RS_U16 htype;         /* 0e hardware type (must be ARPHRD_ETHER) */
    RS_U16 ptype;         /* 10 protocol type (must be ETH_P_IP) */
    RS_U8  hlen;          /* 12 hardware address length (must be 6) */
    RS_U8  plen;          /* 13 protocol address length (must be 4) */
    RS_U16 operation;     /* 14 ARP opcode */
    RS_U8  sHaddr[6];     /* 16 sender's hardware address */
    RS_U8  sInaddr[4];    /* 1c sender's IP address */
    RS_U8  tHaddr[6];     /* 20 target's hardware address */
    RS_U8  tInaddr[4];    /* 26 target's IP address */
    RS_U8  pad[18];       /* 2a pad for min. ethernet payload (60 bytes) */
} arpMsg_t;

typedef struct _ethtool_value_t_ {
	RS_U32 cmd;
	RS_U32 data;
}ethtoolValue_t;

typedef struct _cgi_file_param_t_
{
	RS_U32 media_port;//4/
	RS_U64 dev_type;//8
	RS_U8  sdflag;//1//
    RS_U32 zip;//4//
	RS_U8  cur_lang;//1//
	RS_U32 IEcutsom;//4//
	RS_U32 LanguageMask;//4//
	RS_U32 ExtendIELangMask;//4//
	RS_U8  InterfaceName[36];
	RS_S8  uiversion;//1//
	RS_S8  pureDVRFlag;//1//
	RS_S8  devtime[64];//64//
	RS_U8  FirstLoginFlag; 
	RS_U8  	reserve[19];
}CgiFileParam_t;

typedef struct _importexportparahead_
{
    RS_U32  cipherFlag;
	RS_S32	ParaStoreSize;
	RS_U32  ParamVersion;
	RS_S32	JsonParaStoreSize;
	RS_S8   ExportParaMagic[32];
	RS_U8   ParaGcmSalt[16];
    RS_U8   ParaGcmTag[16];
    RS_U8   BoardType[24];
	RS_S32	ParaSize;
	RS_S32	JsonParaSize;    
	RS_S32	McuParaStoreSize;
	RS_S32	McuParaSize;   
	RS_U8	CGJDevFlag;
	RS_S32 ParaTotalSize;
    RS_U8	reservel2[287];
}ImpExpParaHead_t;//importExportParaHead_t;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif
typedef struct _ANR_Info_{
	bool enable;
	unsigned int start_time;
	unsigned int end_time;
	std::string id;
	std::string dev_flag;
}ANRInfo_t;

typedef struct _NVR_Support_Ability_t_
{
	bool support_camera_day_night_param;
}NVRSupportAbility_t;

#endif
