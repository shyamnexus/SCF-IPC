#ifndef __AX_ISP__H__
#define __AX_ISP__H__

#include "ax_base_type.h"
#include "ax_global_type.h"
#include "ax_pool_type.h"
#include "ax_mipi_api.h"
#include "ax_vin_api.h"
#include "ax_isp_api.h"
#include "ax_sensor_struct.h"
#include <string.h>
//#include "ax_buffer_tool.h"
#include "ax_sys_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include "ax_isp_3a_api.h"
#include "ax_interpreter_external_api.h"

typedef struct _AX_SNS_CLK_ATTR_T_ {
    AX_U8                  nSnsClkIdx;
    AX_SNS_CLK_RATE_E   eSnsClkRate;
} AX_SNS_CLK_ATTR_T;

typedef struct {
    AX_U32          nWidth;
    AX_U32          nHeight;
    AX_U32          nWidthStride;
    AX_IMG_FORMAT_E nFmt;
    AX_U32          nBlkCnt;
} COMMON_SYS_POOL_CFG_T;

typedef struct {
    AX_U8 nCamCnt;
    AX_U32 nPoolCfgCnt;
    COMMON_SYS_POOL_CFG_T* pPoolCfg;
} COMMON_SYS_ARGS_T;

class AXIsp
{

public:
	static AXIsp* Instance() { static AXIsp s_obj; return &s_obj; }
	AX_S32 InitAXIspAttr(bool isHdr,bool isNTSC);
	AX_S32 AXISP_Start(bool isHdr,bool isNTSC);
	AX_S32 AXISP_Stop();
	AX_S32 AX_COMMON_CHANGE_SNSMODE(bool isHdr);
	AX_VOID ResetFPS(unsigned int nFPS);
	AX_S32 AX_Tuning_Tool_Start();
	AX_S32 AX_Tuning_Tool_Stop();
private:
	AXIsp();
	~AXIsp();
	AX_S32 AX_COMMON_SYS_Init(COMMON_SYS_ARGS_T *pCommonArgs);
	AX_S32 AX_COMMON_ISP_CalcPool(COMMON_SYS_POOL_CFG_T *pPoolCfg, AX_U32 nCommPoolCnt, AX_POOL_FLOORPLAN_T *pPoolFloorPlan);
	AX_U32 AX_COMMON_ISP_AddToPlan(AX_POOL_FLOORPLAN_T *pPoolFloorPlan, AX_U32 nCfgCnt, AX_POOL_CONFIG_T *pPoolConfig);
	AX_S32 AX_COMMON_ISP_RegisterSns(AX_U8 pipe, AX_U8 nDevId);
	AX_S8  AX_GetI2cDevNode(AX_U8 nPipe);
	AX_S32 AX_COMMON_ISP_SetMipiAttr(AX_MIPI_RX_DEV_E devId, AX_BOOL bMaster);
	AX_S32 AX_COMMON_ISP_RegisterAeAlgLib(AX_U8 pipe);
	AX_S32 AX_COMMON_ISP_UnRegisterAeAlgLib(AX_U8 pipe);
	AX_S32 AX_COMMON_ISP_RegisterAwbAlgLib(AX_U8 pipe);
	AX_S32 AX_COMMON_ISP_UnRegisterAwbAlgLib(AX_U8 pipe);
	AX_S32 AX_COMMON_CAM_Open();
	AX_S32 AX_COMMON_CAM_Close();
	static void *AXISPThread(void *para);
private:
	AX_MIPI_RX_ATTR_S 	 m_Os04a10MipiAttr;
	AX_SNS_ATTR_T 		 m_Os04a10SnsAttr;
	AX_SNS_CLK_ATTR_T    m_Os04a10SnsClkAttr;
	AX_DEV_ATTR_T 		 m_Os04a10DevAttr;
	AX_PIPE_ATTR_T 		 m_Os04a10PipeAttr;
	AX_VIN_CHN_ATTR_T 	 m_Os04a10ChnAttr;
	AX_NPU_SDK_EX_ATTR_T m_NpuAttr;
	COMMON_SYS_ARGS_T    m_CommonArgs;
	AX_SENSOR_REGISTER_FUNC_T *ptSnsHdl;
	AX_U8 				 nPipeId;
	bool m_threadstate;

};

#endif

