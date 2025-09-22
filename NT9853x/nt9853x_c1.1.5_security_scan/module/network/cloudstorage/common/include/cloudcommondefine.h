#ifndef __CLOUDCOMMONDEFINE_H__
#define __CLOUDCOMMONDEFINE_H__

#define CLOUD_MIN_FREE_SPACE (20 * 1024 * 1024) 	 
#define MAX_CLOUD_VIDEO_NUM 5  		 				 
#define MAX_CLOUD_VIDEO_RECORD_NUM 2 				 
#define MAX_FTP_VIDEO_RECORD_NUM 2 				 
#define MAX_FTP_PICTURE_NUM 16 				 
#define MAX_CLOUD_PICTURE_NUM 16 				 
#define MAX_CLOUDFILENAME_LEN 100
#define MIN_CLOUD_HDDFREESPACE (100 * 1000 * 1000)   


#if defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC327DE__) || \
    defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC335X__) || \
    defined(__PLATFORM_AX620__)
#define CLOUD_STORAGE_VIDEO_PATH  "/tmp/share/cloudapp/mp4"
#else
#define CLOUD_STORAGE_VIDEO_PATH  "/share/cloudapp/mp4"
#endif

#define CLOUD_STORAGE_PIC_PATH  "/tmp/tmpfs/cloudapp/mp4"
//#define CLOUD_STORAGE_PATH  "/tmp/tmpfs/cloudapp/mp4"

typedef enum _CLOUD_STATUS_E_{
	RS_CLOUD_ACTIVATED,
	RS_CLOUD_FULL,
	RS_CLOUD_UNACTIVATED,
	RS_CLOUD_NET_BLOCKED,
	RS_CLOUD_DISABLED
}RS_CLOUD_STATUS_E;

typedef enum _FILE_TYPE_E{
	FILE_PICTURE, /* default */
	FILE_VIDEO,
	FILE_BUTT
}FILE_TYPE_E;

typedef enum _UPLOAD_STATUS_E_{
	CLOUD_VIDEO_NONE,
	CLOUD_VIDEO_UPLOADING
}RS_UPLOAD_STATUS_E;

#endif // __CLOUDCOMMONDEFINE_H__
