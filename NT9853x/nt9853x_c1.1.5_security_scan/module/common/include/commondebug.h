/********************************************************
  File name: commondebug.h
  Author:wz gx
  Date: 2014/11/28
  Description:         
********************************************************/
#ifndef __COMMON_DEBUG_H__
#define __COMMON_DEBUG_H__

#include <cstdio>
#include <stdlib.h>
#include <cstring>
#ifdef NOT_LOG_DEBUG
#include <sys/time.h>
#endif

/**********************************************************/

/**********************************************************/

 
#define DBG_COLOR_NONE "\033[0m"
#define DBG_COLOR_BLACK "\033[1;30m"
#define DBG_COLOR_RED "\033[1;31m"
#define DBG_COLOR_GREEN "\033[1;32m"
#define DBG_COLOR_YELLOW "\033[1;33m"
#define DBG_COLOR_BLUE "\033[1;34m"
#define DBG_COLOR_PURPLE "\033[1;35m"
#define DBG_COLOR_CYAN "\033[1;36m"
#define DBG_COLOR_WHITE "\033[1;37m"

#define FILENAME(x) (strrchr(x, '/') ? strrchr(x, '/') + 1 : x)

#if defined(NO_DEBUG) || defined(_APP_GENRELEASE_X86)
#define DEBUG(str, ...)
#define CDEBUG(color, str, ...)
#elif defined(NOT_LOG_DEBUG)
#define DEBUG(str, ...)                                                                 \
    {                                                                                   \
        timeval tval{};                                                                 \
        gettimeofday(&tval, NULL);                                                      \
        tm *tm_now = localtime(&tval.tv_sec);                                           \
        fprintf(stdout, "[%s] <%s>(%d) [%d-%02d-%02d %02d:%02d:%02d.%03ld] " str "\n",  \
                FILENAME(__FILE__), __func__, __LINE__,                                 \
                tm_now->tm_year - 100, tm_now->tm_mon + 1, tm_now->tm_mday,             \
                tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, (tval.tv_usec) / 1000, \
                ##__VA_ARGS__);                                                         \
        fflush(stdout);                                                                 \
    }

#define CDEBUG(color, str, ...)                                                               \
    {                                                                                         \
        timeval tval{};                                                                       \
        gettimeofday(&tval, NULL);                                                            \
        tm *tm_now = localtime(&tval.tv_sec);                                                 \
        fprintf(stdout, "%s\n", color);                                                               \
        fprintf(stdout, "[%s] <%s>(%d) [%d-%02d-%02d %02d:%02d:%02d.%03ld] " str "\033[0m\n", \
                FILENAME(__FILE__), __func__, __LINE__,                                       \
                tm_now->tm_year - 100, tm_now->tm_mon + 1, tm_now->tm_mday,                   \
                tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, (tval.tv_usec) / 1000,       \
                ##__VA_ARGS__);                                                               \
        fflush(stdout);                                                                       \
    }
#else
void LogFmtPrint(const char *pcolor, const char *pmodname, const char *pfunc, int iline, const char *format, ...);
#define DEBUG(fmt, ...) LogFmtPrint("", FILENAME(__FILE__), __func__, __LINE__, fmt, ##__VA_ARGS__)
#define CDEBUG(color, fmt, ...) LogFmtPrint(color, FILENAME(__FILE__), __func__, __LINE__, fmt, ##__VA_ARGS__)
#endif

 
#define LEVEL_INFO (6)
#define PRINT(pszModeName, pszFmt, ...)                                                             \
    do                                                                                              \
    {                                                                                               \
        char tbuf[4096] = {0};																		\
		my_custom_printf(tbuf,4096,pszFmt,##__VA_ARGS__);											\
		fprintf(stderr, "[%s]F:%s, L:%d, %s", pszModeName, __func__, __LINE__, tbuf); \
        fflush(stderr);                                                                             \
    } while (0)

#define DBG_PRINT PRINT

#define DBG_LEVEL_EMERG 0   /* system is unusable */
#define DBG_LEVEL_ALERT 1   /* action must be taken immediately */
#define DBG_LEVEL_CRIT 2    /* critical conditions */
#define DBG_LEVEL_ERR 3     /* error conditions */
#define DBG_LEVEL_WARNING 4 /* warning conditions */
#define DBG_LEVEL_NOTICE 5  /* normal but significant condition */
#define DBG_LEVEL_INFO 6    /* informational */
#define DBG_LEVEL_DEBUG 7   /* debug-level messages */
#define DBG_LEVEL_TRACE 8   /*for trace only */

#define DBG_DYNDNS_T 6
#define DBG_DYNDNS_PRINT(u32Level, pszFmt, ...)         \
    do                                                  \
    {                                                   \
        if (DBG_DYNDNS_T >= u32Level)                   \
        {                                               \
            DBG_PRINT("DYNDNS", pszFmt, ##__VA_ARGS__); \
        }                                               \
    } while (0)

#endif
