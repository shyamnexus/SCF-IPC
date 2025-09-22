#include <stdio.h>
#include <stdlib.h>
#include "huili.h"
#include "commondef.h"
// the function check a miladiyear is leap or not.  
bool MiladiIsLeap(int miladiYear)
{
	if(((miladiYear % 100)!= 0 && (miladiYear % 4) == 0) || ((miladiYear % 100)== 0 && (miladiYear % 400) == 0))
	{
		return true;
	}
	else
	{
		return false;
	}
}

/**********************************************************
 ***********************************************************/ 
int MiladiToShamsi(unsigned char *Month,unsigned char *Day,unsigned char *Year)
{
	int iMiladiMonth = *Month;
	int iMiladiDay   = *Day;
	int iMiladiYear  = *Year + 2000;

	int shamsiDay, shamsiMonth, shamsiYear; 
	int dayCount,farvardinDayDiff,deyDayDiff ; 
	int sumDayMiladiMonth[] = {0,31,59,90,120,151,181,212,243,273,304,334};
	int sumDayMiladiMonthLeap[]= {0,31,60,91,121,152,182,213,244,274,305,335};
	//SHAMSIDATE shamsidate;
	farvardinDayDiff=79;
	if (MiladiIsLeap(iMiladiYear))	
	{
		dayCount = sumDayMiladiMonthLeap[iMiladiMonth-1] + iMiladiDay;
	}
	else
	{ 
		dayCount = sumDayMiladiMonth[iMiladiMonth-1] + iMiladiDay;
	}
 
	if((MiladiIsLeap(iMiladiYear - 1)))
	{
		deyDayDiff = 11;
	}
	else
	{
		deyDayDiff = 10;
	}
	if (dayCount > farvardinDayDiff) 
	{ 
		dayCount = dayCount - farvardinDayDiff; 
		if (dayCount <= 186)
		{ 
			switch (dayCount%31) 
			{ 
				case 0: 
					shamsiMonth = dayCount / 31;
					shamsiDay = 31;
					break;
				default:
					shamsiMonth = (dayCount / 31) + 1; 
					shamsiDay = (dayCount%31);
					break;
			}
			shamsiYear = iMiladiYear - 621;
		}
		else
		{
		    dayCount = dayCount - 186;
		    switch (dayCount%30)
		    {
			    case 0:    
					shamsiMonth = (dayCount / 30) + 6;
					shamsiDay = 30;
					break;
			    default:            
					shamsiMonth = (dayCount / 30) + 7;
					shamsiDay = (dayCount%30);
	        	    break;
	    	}
	   		shamsiYear = iMiladiYear - 621;
	    }    
	}
    else 
    {             
    	dayCount = dayCount + deyDayDiff;
    	switch (dayCount%30)
    	{
		   case 0 :
			   shamsiMonth = (dayCount / 30) + 9; 
			   shamsiDay = 30;
   		  	   break;
    	   default:
			   shamsiMonth = (dayCount / 30) + 10;
			   shamsiDay = (dayCount%30);
   			   break;
    	}
    	shamsiYear = iMiladiYear - 622;
    }

	*Year = shamsiYear - HUILI_BASE_TIME;
    *Month = shamsiMonth;
    *Day = shamsiDay;

    return 1 ;
}         

/**********************************************************
 ***********************************************************/
int ShamsiToMiladi(unsigned char *Month,unsigned char *Day,unsigned char *Year)
{
	int ShamsiMonth = *Month;
	int ShamsiDay   = *Day;
	int ShamsiYear  = *Year + HUILI_BASE_TIME;
	MILADIDATE    miladiDate;
	int           marchDayDiff, remainDay;
	int           dayCount, miladiYear, i; 	
	int miladiMonth[12] = {30,31,30,31,31,30,31,30,31,31,28,31}; 
	miladiYear = ShamsiYear + 621;
	
	if(MiladiIsLeap(miladiYear)) 
	{ 
		marchDayDiff = 12;
	}
	else 
	{ 
		marchDayDiff = 11;
	}
	if(MiladiIsLeap(miladiYear+1))
	{
		miladiMonth[10] = miladiMonth[10] + 1; 
	}
	
	if((ShamsiMonth >= 1) && (ShamsiMonth <= 6))
	{
		dayCount = ((ShamsiMonth-1) * 31) + ShamsiDay;
	}
	else
	{
		dayCount =(6 * 31) + ((ShamsiMonth - 7) * 30) + ShamsiDay; 
	}	
	if (dayCount <= marchDayDiff)
	{
		miladiDate.iDay = dayCount + (31 - marchDayDiff);
		miladiDate.iMonth = 3;
		miladiDate.iYear = miladiYear;
	}
	else 
	{
		remainDay = dayCount - marchDayDiff; 

		i = 0;
		while ((remainDay > miladiMonth[i]))
		{ 
			remainDay = remainDay - miladiMonth[i];
			i++;
		} 
		miladiDate.iDay = remainDay;
		if (i > 8) 
		{ 
			miladiDate.iMonth = i - 8; 
			miladiDate.iYear = miladiYear + 1;
		}
		else
		{
			miladiDate.iMonth = i + 4;
			miladiDate.iYear = miladiYear;
		}
	}
	*Year  = miladiDate.iYear - 2000;
	*Month = miladiDate.iMonth;
	*Day   = miladiDate.iDay;
	return 1;
}
bool GetMaxDayForMonthForHuili(unsigned char year,
                        unsigned char month, unsigned char *day)
 {
     if(VALID_MONTH(month))
     {
     	unsigned char maxdaytable[]={31,31,31,31,31,31,30,30,30,30,30,29};
		unsigned char tmp;
		
		year = year + HUILI_BASE_TIME;
		tmp = maxdaytable[month - 1];
        if((month == 12) && (year % 400 ? ( year % 100 ? ( year % 4 ? 0 : 1 ) : 0 ) : 1))
        {
        	tmp = 30;
        }

        TRY_EVALUATE_POINTER(day, tmp);

        return true;
    }

    return false;
 }

