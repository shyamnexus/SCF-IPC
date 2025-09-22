#ifndef __COMMON_TYPE_H__
#define __COMMON_TYPE_H__

namespace hl
{
	namespace http_server_custom
	{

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

		typedef RS_U64                  PTS_TIME;

		typedef unsigned long           SIZE_T;

		typedef unsigned char           BYTE;
		typedef unsigned short          WORD;
		typedef unsigned int            UINT;
		typedef unsigned long           DWORD;
		typedef bool                    BOOL;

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

		typedef struct _rect_t_
		{
			RS_S32     X;
			RS_S32     Y;
			RS_S32     Width;
			RS_S32     Height;
		}Rect_t;

		typedef struct _point_t_
		{
			RS_S32 x;
			RS_S32 y;
		}Point_t;

		typedef struct _size_t_
		{
			RS_S32 w;
			RS_S32 h;
		}Size_t;

		typedef struct _line_t
		{
			RS_S16     StartX;
			RS_S16     StartY;
			RS_S16     EndX;
			RS_S16     EndY;
		}Line_t;

		typedef struct _frame_info_t_
		{
			RS_U64 pts;
			RS_S32 FrameLen;
			//FrameType_E enType;
		}FrameInfo_t;


		typedef struct _qp_t_
		{
			RS_U32 Qp1;
			RS_U32 Qp2;
		}Qp_t;

		const Qp_t TABLE_VBR_QP[7] =
		{
			{38, 51},
			{36, 48},
			{32, 44},
			{28, 40},
			{24, 36},
			{16, 32},
			{28, 40},
		};

		const Qp_t TABLE_FIX_QP[7] =
		{
			{40, 40},
			{36, 36},
			{32, 32},
			{28, 28},
			{24, 24},
			{20, 20},
			{28, 28},
		};
	}
}
#endif
