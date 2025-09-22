#ifndef __RS_SECUREC__H__
#define __RS_SECUREC__H__

#include <securec/securec.h>
#include <sys/time.h>
#include <assert.h>
#include "commondebug.h"

#define rs_sprintf_s(dest, destMax, fmt, ...) \
	do{ \
        errno_t err; \
		if(EOK>(err=sprintf_s((dest), (destMax), fmt, ##__VA_ARGS__))) \
        { \
                CDEBUG(DBG_COLOR_RED, "SECUREC FUN sprintf_s error: %d, destMax:%lu", err, destMax); \
        } \
        assert(err>=EOK); \
        }while(0);

#define rs_snprintf_s(dest, destMax, count, fmt, ...) \
	do{ \
        errno_t err; \
		if(EOK>(err=snprintf_s((dest), (destMax), (count), fmt, ##__VA_ARGS__))) \
        { \
                CDEBUG(DBG_COLOR_RED, "SECUREC FUN snprintf_s error: %d, destMax:%lu", err, destMax); \
        } \
        assert(err>=EOK); \
        }while(0);

#define rs_memset_s(dest, destMax, val, count) \
		do{ \
			errno_t err; \
			if(EOK != (err=memset_s((dest),(destMax),(val),(count)))) \
			{ \
				CDEBUG(DBG_COLOR_RED, "SECUREC FUN memset_s error: %d, destmax:%lu, srcsize:%lu", err, destMax, count); \
			} \
			assert(err==EOK); \
		}while(0);

#define rs_memcpy_s(dest, destMax, src, count) \
        do{ \
            errno_t err; \
            if(EOK != (err=memcpy_s((dest),(destMax),(src),(count)))) \
            { \
                    CDEBUG(DBG_COLOR_RED, "SECUREC FUN memcpy_s error: %d, destmax:%lu, srcsize:%lu", err, destMax, count); \
            } \
            assert(err==EOK); \
        }while(0);

#define rs_memmove_s(dest, destMax, src, count) \
        do{ \
            errno_t err; \
            if(EOK != (err=memmove_s((dest),(destMax),(src),(count)))) \
            { \
                    CDEBUG(DBG_COLOR_RED, "SECUREC FUN memmove_s error: %d, destmax:%lu, srcsize:%lu", err, destMax, count); \
            } \
            assert(err==EOK); \
        }while(0);

#define rs_strcpy_s(dest, destMax, src) \
		do{ \
			errno_t err; \
			if(EOK != (err=strcpy_s((dest),(destMax),(src)))) \
			{ \
					CDEBUG(DBG_COLOR_RED, "SECUREC FUN strcpy_s error: %d, destmax:%lu", err, destMax); \
			} \
			assert(err==EOK); \
		}while(0);

#define rs_strncpy_s(dest, destMax, src, count) \
        do{ \
            errno_t err; \
            if(EOK != (err=strncpy_s((dest),(destMax),(src),(count)))) \
            { \
                    CDEBUG(DBG_COLOR_RED, "SECUREC FUN strncpy_s error: %d, destmax:%lu, srcsize:%lu", err, destMax, count); \
            } \
            assert(err==EOK); \
        }while(0);
#endif

