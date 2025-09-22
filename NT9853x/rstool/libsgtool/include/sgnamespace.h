#ifndef SGNAMESPACE_H
#define SGNAMESPACE_H

#include <sgglobal.h>

namespace SG {
	
    enum AspectRatioMode {
        IgnoreAspectRatio,                  
        KeepAspectRatio,                    
        KeepAspectRatioByExpanding          
    };


   
    enum TextFlag {
        TextWordWrap = 0x0100               
    };

   
    enum Alignment {
        AlignLeft = 0x0001,                 
        AlignRight = 0x0002,                
        AlignHCenter = 0x0004,              

        AlignHorizontal_Mask = AlignLeft | AlignRight | AlignHCenter, 

        AlignTop = 0x0010,                  
        AlignBottom = 0x0020,               
        AlignVCenter = 0x0040,              
        AlignVertical_Mask = AlignTop | AlignBottom | AlignVCenter, 
        AlignCenter = AlignHCenter | AlignVCenter 
    };
	
	  
    enum CaseSensitivity {
        CaseInsensitive,                    
        CaseSensitive                       
    };
	
	  
    enum TimeSpec {
        LocalTime,                          
        UTC,                                
        OffsetFromUTC                       
    };

    
    enum DayOfWeek {
        Monday = 1,                         
        Tuesday = 2,                        
        Wednesday = 3,                      
        Thursday = 4,                       
        Friday = 5,                         
        Saturday = 6,                       
        Sunday = 7                          
    };

    
    enum DateMode {
        DM_Miladi,                         
        DM_Shamsi,                         
        DM_AutoMode                        
    };
}

#endif // SGNAMESPACE_H
