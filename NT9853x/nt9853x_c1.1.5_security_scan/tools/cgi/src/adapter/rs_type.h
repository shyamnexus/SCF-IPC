/***********************************************************************************
*                           ALL RIGHTS RESERVED
* FileName: rs_type.h
*
* History:
* Version   Date             Author                 DefectNum        Description
* 1.1       2011-11-29   xiekungen                NULL         Create this file.
***********************************************************************************/

#ifndef __RS_TYPE_H__
#define __RS_TYPE_H__


#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

/*----------------------------------------------*
 * The common data type, will be used in the whole project.*
 *----------------------------------------------*/
#if defined(CHIP_PLATFORM_NT9833X) || defined(_SDK_NT_98336_) || defined(_SDK_NT_98336_2C_) || defined(D33XX) || defined(D33XX2C)

#include <stdint.h>
typedef uintptr_t               UINTPTR;
#else
typedef unsigned long           UINTPTR;
#endif

typedef unsigned char           RS_U8;
typedef unsigned short          RS_U16;
typedef unsigned int            RS_U32;

typedef char       			    RS_S8;
typedef short                   RS_S16;
typedef int                     RS_S32;

#ifndef _M_IX86
typedef unsigned long long      RS_U64;
typedef long long               RS_S64;
#else
typedef __int64					RS_U64;
typedef __int64					RS_S64;
#endif

typedef float                   RS_FLOAT;
typedef double                  RS_DOUBLE;

typedef int                     channelid_t;
#define RS_VOID                 void

typedef unsigned long 			RS_UL;
typedef signed long 			RS_SL;
typedef unsigned long int       RS_ULI;


/*----------------------------------------------*
 * const defination                             *
 *----------------------------------------------*/
typedef enum 
{
    RS_FALSE    = 0,
    RS_TRUE     = 1,
} RS_BOOL;

#ifndef NULL
#define NULL				0L
#endif

#define RS_NULL				0L


#define RS_ALREADY			1
#define RS_SUCCESS			0
#define RS_FAILURE			(-1)


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif

