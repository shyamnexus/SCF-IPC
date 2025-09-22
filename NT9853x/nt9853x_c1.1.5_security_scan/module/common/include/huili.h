#ifndef _HUILI_H_
#define _HUILI_H_

#define HUILI_BASE_TIME     1380
typedef struct _SHAMSIDATE
{
	int iYear;
    int iMonth;
    int iDay; 
}SHAMSIDATE;

typedef struct _MILADIDATE
{
	int iYear;
    int iMonth;
    int iDay;
}MILADIDATE;

bool MiladiIsLeap(int miladiYear);
int MiladiToShamsi(unsigned char *Month,unsigned char *Day,unsigned char *Year);
int ShamsiToMiladi(unsigned char *Month,unsigned char *Day,unsigned char *Year);
bool GetMaxDayForMonthForHuili(unsigned char year,unsigned char month, unsigned char *day);
#endif

