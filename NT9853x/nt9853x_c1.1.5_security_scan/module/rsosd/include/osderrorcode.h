/********************************************************
  Copyright (C), 2007-2099,SZ-STREAMING Tech. Co., Ltd.
  File name:
	osderrorcode.h
  Author:
  Date:
  Description:
********************************************************/
#ifndef __OSDERRORCODE_H__
#define __OSDERRORCODE_H__
typedef enum _osderrorcode_{ 
	OEC_SUCCESS = 0,
	OEC_INVALIDPARA,
	OEC_INVALIDSTRUCT,
	OEC_HARDWAREERROR,
	OEC_NOTSUPPORTFONT,
	OEC_OUTOFMEMORY,
	OEC_UNINIT,
	OEC_FILEERROR,
	OEC_ERROR,
}osderrorcode_t;

#endif/*__OSDERRORCODE_H__*/



