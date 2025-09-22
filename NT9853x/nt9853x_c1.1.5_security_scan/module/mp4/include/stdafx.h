#pragma once

#include "stdlib.h"
#include <stdio.h>
#include "RSFrame.h"
#include "string.h"
#include "stddef.h"
#include <errno.h>
typedef unsigned long long uint64_t_RS;
typedef unsigned int uint32_t_RS;
typedef unsigned short uint16_t_RS;
typedef unsigned char uint8_t_RS;
#define RSBackupSpecialiInfoTag *(unsigned long long*)"BackInfo"
//#define _countof(a) (sizeof(a)/sizeof(a[0]))

#define FIELD_OFFSET(type, field)    ((long)&(((type *)0)->field))
//#define RTL_FIELD_SIZE(t, f) (sizeof(((t *)0)->f))
#define FALSE 0
#ifndef SAFE_DELETEA
#define SAFE_DELETEA(p) { if(p){delete[] (p);  (p)=NULL;} }
#endif
