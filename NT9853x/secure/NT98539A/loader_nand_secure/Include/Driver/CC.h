/**
    Header file for CC (Core Communicator) module.

    This file is the header file that define the API and data type
    for CC module.

    @file       CC.h
    @ingroup    mIDrvSys_CC
    @note       Nothing.

    Copyright   Novatek Microelectronics Corp. 2015.  All rights reserved.
*/

#ifndef _CC_H
#define _CC_H

#ifndef ENUM_DUMMY4WORD
#define ENUM_DUMMY4WORD(name)   E_##name = 0x10000000
#endif

typedef enum
{
    CC_CORE_CA53_CORE1,                 ///< CA53 core0
    CC_CORE_CA53_CORE2,                 ///< CA53 core1
    CC_CORE_CA53_CORE3,                 ///< CA53 core2
    CC_CORE_CA53_CORE4,                 ///< CA53 core3


    CC_CORE_ID_COUNT,                       //< DMA controller count

    ENUM_DUMMY4WORD(CC_CORE_ID)
} CC_CORE_ID;

#define CC_CA53_CORE1		(1<<CC_CORE_CA53_CORE1)
#define CC_CA53_CORE2		(1<<CC_CORE_CA53_CORE2)
#define CC_CA53_CORE3		(1<<CC_CORE_CA53_CORE3)
#define CC_CA53_CORE4		(1<<CC_CORE_CA53_CORE4)

typedef enum
{
    DMA_ID_1,                           ///< DMA Controller
    DMA_ID_2,                           ///< DMA Controller 2

    DMA_ID_COUNT,                       //< DMA controller count

    ENUM_DUMMY4WORD(DMA_ID)
} DMA_ID;

extern void     	cc_setCore2Base(UINT32 uiBaseAddr);
extern ER       	cc_startCore(UINT32 uiCoreID) __attribute__ ((section (".part0")));
extern void     	cc_stopCore(UINT32 uiCoreID);
extern void 		cc_warm_reset(void);
extern int          cc_getCoreCount(void) __attribute__ ((section (".part0"))); // total cnt = cc_getCoreCount() + 1
extern int          cc_getCoreId(void) __attribute__ ((section (".part0")));

extern UINT32 	dma_get_dram_capacity(DMA_ID id);



#endif
