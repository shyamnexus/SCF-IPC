#ifndef __RSMedia_h__
#define __RSMedia_h__

/* Video */
#define RSVideoEncodeH264	0x01
#define RSVideoH264FFMPEG	0x02
#define RSVideoEncodeMPEG4	0x03
#define RSVideoEncodeMJPEG	0x04
#define RSVideoEncodeJPEG	0x05
#define RSVideoEncodeMP4	0x06
#define RSVideoEncodeH265	0x07
#define RSVideoH265FFMPEG	0x08
#define RSVideoCH256H264    0x09
#define RSVideoCH256H265    0x0a

/* Audio */
#define RSAudioEncodeG711A	0x01
#define RSAudioEncodeG711U  0x02
#define G711_A 				RSAudioEncodeG711A
#define G711_U	     		RSAudioEncodeG711U
#define ADPCM_DVI4			0x03
#define G726_16KBPS			0x04
#define G726_24KBPS			0x05
#define G726_32KBPS			0x06
#define G726_40KBPS			0x07
#define AMR                 0x08
#define AMRDTX              0x09
#define AAC                 0x0a
#define AT_10116            0x19  /* 8kbps 10116 rfc1890*/
#define AT_G721             0x1a  /* 8kbps G721  rfc1890 */
#define AT_GSM              0x1b  /* 8kbps Gsm   rfc1890 */
#define AT_LPC              0x1c  /* 8kbps lpc   rfc1890 */
#define AT_G722             0x1e  /* 8kbps G722  rfc1890 */
#define AT_G728             0x1f  /* 8kbps G728  rfc1890 */
#define ADPCM_IMA           0x23

#define RSAudioEncodeADPCM_DVI4        0x03
#define RSAudioEncodeG726_16KBPS       0x04
#define RSAudioEncodeG726_24KBPS       0x05
#define RSAudioEncodeG726_32KBPS       0x06
#define RSAudioEncodeG726_40KBPS       0x07
#define RSAudioEncodeAMR               0x08
#define RSAudioEncodeAMRDTX            0x09
#define RSAudioEncodeAAC               0x0a
#define RSAudioEncodeAT_10116          0x19  /* 8kbps 10116 rfc1890*/
#define RSAudioEncodeAT_G721           0x1a  /* 8kbps G721  rfc1890 */
#define RSAudioEncodeAT_GSM            0x1b  /* 8kbps Gsm   rfc1890 */
#define RSAudioEncodeAT_LPC            0x1c  /* 8kbps lpc   rfc1890 */
#define RSAudioEncodeAT_G722           0x1e  /* 8kbps G722  rfc1890 */
#define RSAudioEncodeAT_G728           0x1f  /* 8kbps G728  rfc1890 */
#define RSAudioEncodeADPCM_IMA         0x23
#define RSAudioEncodeG726_16KBPS_ASF   0x24  /* G726 16kbps for ASF ... */
#define RSAudioEncodeG726_24KBPS_ASF   0x25  /* G726 24kbps for ASF ... */
#define RSAudioEncodeG726_32KBPS_ASF   0x26  /* G726 32kbps for ASF ... */
#define RSAudioEncodeG726_40KBPS_ASF   0x27  /* G726 40kbps for ASF ... */
#define RSAudioEncodePCM   			   0x28



typedef struct _GUID {
	unsigned int Data1;
	unsigned short Data2;
	unsigned short Data3;
	unsigned char  Data4[ 8 ];
} GUID;

typedef unsigned long long ULONGLONG;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int UINT;
   //////////////////////////////////////////////////////////////////////////
//RSFrame

//RSVFrameHead.System
#define RSSystemPAL		'P'
#define RSSystemNTSC	'N'

typedef struct
{
	WORD Width;
	WORD Height;
	BYTE FrameRate;
	BYTE System;
    WORD WaterMark : 1;//2013-03-04 10:37:18  
    WORD bRefFrame : 1;
    WORD IFrameNoOffset : 11; 
	WORD bFishEye : 1;
    WORD Reserved : 2;
}RSVideoHead;

typedef struct
{
	UINT SampleRate;
	BYTE Channels;
	BYTE BitsPerSample;
	WORD PackLen;
}RSAudioHead;

typedef struct
{
    BYTE ReportType;
    BYTE Version;
    BYTE Reserved[2];
} RSReportHead;

typedef struct
{
	BYTE Version;
	BYTE FontSize;
	BYTE Reserved[2];
} RSPosInfoHead;


//RSFrameHead.FrameTag
#define RSFrameTag	*(UINT*)"RSFm"
#define RSFrameExTag *(UINT*)"RSFe"
#define RSFrameTailTag *(UINT*)"RSFt"
#define RSFileInfoTag *(unsigned long long*)"Crypto1"
#define RSFileInfoTag2 *(unsigned long long*)"Crypto2"
#define RSBackupSpecialiInfoTag *(unsigned long long*)"BackInfo"

//RSFrameHead.FrameType
#define RSIFrame	'I'
#define RSPFrame	'P'
#define RSVirIFrame	'V'
#define RSAFrame	'A'
#define RSEndFrame   'E'
#define RSReposFrame 'R'
#define RSThnFrame 'T'
#define RSMFrame 'M'

#define RSCBC128AFrame 'B'
#define RSCBC256AFrame 'C' 
#define RSCBC128IFrame 'J'
#define RSCBC256IFrame 'K'

#define RSOFrame 'O'   

typedef struct
{
	UINT FrameTag; // RSFrameTag or RSFrameExTag

	BYTE FrameType;
	BYTE EncodeType;
	BYTE Channel;
    BYTE bHide:1;
	BYTE bVirtualIEnable:1;   
    BYTE StreamType:1;	     
	BYTE PirAlarm:1;			  
	BYTE MotionAlarm:1; 	  
	BYTE HDAlarm:1;           
	BYTE FDAlarm:1;           
	BYTE Reserved:1;

	UINT FrameNo;
	UINT FrameSize;
	ULONGLONG Time; //(microseconds) Time/1000,000 = the number of seconds after January 1, 1970 UTC
	ULONGLONG Pts;

	union
	{
		RSVideoHead VideoHead;
		RSAudioHead AudioHead;
        RSReportHead ReportHead;
		RSPosInfoHead PosInfoHead;
    };
}RSFrameHead;

#pragma pack(1)
  
  
//enum  TailId{ crc_0 = 1, salt =2, pic = 3};
   enum  TailId{
     crc_0 = 1,
     reserve_0 = 2,     
     reserve_1 = 3,
};

typedef struct     
{
	unsigned short CrcFlag;
}CrcZero;

  
typedef struct     
{
	unsigned int reserv;
}ReserveZero;

typedef struct
{
	UINT Tag;
	UINT Size;   
//	BYTE data[];   //Id + struct + Id + struct...
}RSFrameTail;


typedef struct
{
    unsigned long long Tag;   
    unsigned long long Crc;   
}RSFileInfoTail;


typedef struct {
    unsigned long long tag;               //RSBackupSpecialiInfoTag
    unsigned int       struct_size;       //sizeof(backupspecialinfo_t)
    int                channel;           //0  1  2  3  4...
    char               mac_addr[32];      //"00-11-22-33-44-55"
    char               serial_number[32]; //""
    char               device_type[32];   //""
    unsigned long long begin_time;        //microsecond
    unsigned long long end_time;          //microsecond
    char               reserve[384];
}backupspecialinfo_t;

#pragma pack()


//////////////////////////////////////////////////////////////////////////
//RSInfo
#define RSPuInfoTag *(unsigned int*)"RSI"
#define RSPuInfoTypeGPS 'G'
#define RSPuInfoTypeRepos 'R'
#define RSPuInfoTypeEnd 'E'

typedef struct __PuInfoHead_t
{
	unsigned int Tag : 24;
	unsigned int Type : 8;
	unsigned int InfoSize;
	unsigned long long Time; //(microseconds) Time/1000,000 = the number of seconds after January 1, 1970 UTC
}PuInfoHead_t;

//pu_info_head_t.type = RSPuInfoTypeGPS, pu_info_head_t.info_size = sizeof(gps_info_t)
typedef struct __GpsInfo_t
{
	double Longitude;
	double Latitude;
	float Speed;
	float SensorSpeed;            
	float Azimuth;    			  
	int Signal3G;                 
	unsigned int TotalMileage;    
	int Temperature;
	char LatitudeDir;       	  
	char LongitudeDir;      	  
	char Rectified;               
	char Status;   				  
	unsigned char IgnitionFlag;   
	char Reserved[3];
	double LongitudeOffset;
	double LatitudeOffset;
}GpsInfo_t;


  
typedef struct
{
	PuInfoHead_t Head;
	GpsInfo_t Body;
}RSGpsInfoPacket_t;


//////////////////////////////////////////////////////////////////////////
//RSFile

//File content outline
/*
	RSFileHead
	RSFileHeadInfo(extensible)

	Frame ... Frame

	//TailInfo

	RSFileListHead
	(optional list head info)
	RSFileFrameIndex(extensible) ... RSFileFrameIndex(extensible)

	(extensible)
*/

#define RSFileDataAlign	8 //File data alignment

#ifndef C_ASSERT
#define C_ASSERT(e) typedef char __C_ASSERT__[(e)?1:-1]
#endif

#define CheckFileDataAlign(type) C_ASSERT(sizeof(type) % RSFileDataAlign == 0)

//RSFileHead.Tag
#define TEKVFileTag	*(ULONGLONG*)"TEKVFile" //Identify TEKVISION media file
#define RSFileTag	*(ULONGLONG*)"SEKJFile" //Identify SEKS media file
#define HANWFileTag *(ULONGLONG*)"HANWFile"


//RSFileHead.Status
#define RSFileFull			*(UINT*)"Full"
#define RSFileWritingData	*(UINT*)"Data"


typedef struct
{
	ULONGLONG Tag; //RSFileTag
	UINT HeadInfoSize; //sizeof(RSFileHeadInfo)
	UINT Status; //RSFileFull ...
	ULONGLONG TailInfoOffset; //Tail info offset from the beginning of the file
	GUID Guid; //Unique identifier for this file
}RSFileHead;
CheckFileDataAlign(RSFileHead);

typedef struct
{
	ULONGLONG BeginTime; //Equal to RSFrameHead.Time
	ULONGLONG EndTime; //Equal to RSFrameHead.Time
}RSFileHeadInfo;
CheckFileDataAlign(RSFileHeadInfo);

#define RSFileListTagPrefix			"List"
#define RSFileListTagPrefixValue	*(UINT*)RSFileListTagPrefix
#define RSFileIndexListTag		*(ULONGLONG*)RSFileListTagPrefix/*##*/"Idx"
#define RSFileIndexListTagEx	*(ULONGLONG*)"ListIdx"

typedef struct
{
	ULONGLONG Tag; //RSFileIndexListTag ...
	WORD ListHeadInfoSize; //Extra list head info size, 0 for RSFileIndexListTag
	WORD ItemSize; //One subsequent item size, sizeof(RSFileFrameIndex) for RSFileIndexListTag
	UINT ListSize; //Extra list head info size plus all subsequent item size
}RSFileListHead;
CheckFileDataAlign(RSFileListHead);

typedef struct
{
	ULONGLONG Time; //Equal to RSFrameHead.Time
	ULONGLONG Offset; //Frame offset from the beginning of the file
}RSFileFrameIndex;
CheckFileDataAlign(RSFileFrameIndex);

#endif
