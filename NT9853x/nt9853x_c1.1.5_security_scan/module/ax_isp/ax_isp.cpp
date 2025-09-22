#include "ax_isp.h"
#include "commonfunc.h"
#include <sys/prctl.h>
#include "ax_buffer_tool.h"
#include "ax_nt_ctrl_api.h"
#include "ax_nt_stream_api.h"
#include "rs_securec.h"
#include "producttype.h"

AXIsp::AXIsp()
{
	memset(&m_Os04a10MipiAttr, 0, sizeof(AX_MIPI_RX_ATTR_S));
    memset(&m_Os04a10SnsAttr, 0, sizeof(AX_SNS_ATTR_T));
    memset(&m_Os04a10SnsClkAttr, 0, sizeof(AX_SNS_CLK_ATTR_T));
    memset(&m_Os04a10DevAttr, 0, sizeof(AX_DEV_ATTR_T));
    memset(&m_Os04a10PipeAttr, 0, sizeof(AX_PIPE_ATTR_T));
    memset(&m_Os04a10ChnAttr, 0, sizeof(AX_VIN_CHN_ATTR_T));
	memset(&m_NpuAttr, 0, sizeof(AX_NPU_SDK_EX_ATTR_T));
	memset(&m_CommonArgs, 0, sizeof(COMMON_SYS_ARGS_T));
	ptSnsHdl = NULL;
	nPipeId = 0;
	m_threadstate = true;
}

AXIsp::~AXIsp()
{
	DEBUG("\033[1m\033[31;43m<%s>(%d)  ~AXIsp \033[0m\n", __func__, __LINE__);
}

AX_S32 AXIsp::InitAXIspAttr(bool isHdr,bool isNTSC)
{
	m_Os04a10MipiAttr.eLaneNum = AX_MIPI_LANE_4;
    m_Os04a10MipiAttr.eDataRate = AX_MIPI_DATA_RATE_80M;
    m_Os04a10MipiAttr.ePhySel = AX_MIPI_RX_PHY0_SEL_LANE_0_1_2_3;
    m_Os04a10MipiAttr.nLaneMap[0] = 0x00;
    m_Os04a10MipiAttr.nLaneMap[1] = 0x01;
    m_Os04a10MipiAttr.nLaneMap[2] = 0x03;
    m_Os04a10MipiAttr.nLaneMap[3] = 0x04;
    m_Os04a10MipiAttr.nLaneMap[4] = 0x02; /* clock lane */

    m_Os04a10SnsAttr.nWidth = 2688;
    m_Os04a10SnsAttr.nHeight = 1520;
    m_Os04a10SnsAttr.nFrameRate = isNTSC?30:25;
    m_Os04a10SnsAttr.eSnsMode = isHdr?AX_SNS_HDR_2X_MODE:AX_SNS_LINEAR_MODE;
    m_Os04a10SnsAttr.eRawType = AX_RT_RAW10;
    m_Os04a10SnsAttr.eSnsHcgLcg = AX_HCG_MODE;
    m_Os04a10SnsAttr.eBayerPattern = AX_BP_RGGB;
    m_Os04a10SnsAttr.bTestPatternEnable = AX_FALSE;
    m_Os04a10SnsAttr.eMasterSlaveSel = AX_SNS_MASTER;

    m_Os04a10SnsClkAttr.nSnsClkIdx = 0;
    m_Os04a10SnsClkAttr.eSnsClkRate = AX_SNS_CLK_24M;

    m_Os04a10DevAttr.eDevWorkMode = AX_DEV_WORK_MODE_NORMAL;
    m_Os04a10DevAttr.bImgDataEnable = AX_TRUE;
    m_Os04a10DevAttr.eSnsType = AX_SNS_TYPE_MIPI,
    m_Os04a10DevAttr.tDevImgRgn = {0, 0, 2688, 1520};
    m_Os04a10DevAttr.ePixelFmt = AX_FORMAT_BAYER_RAW_10BPP;
    m_Os04a10DevAttr.bDolSplit = AX_FALSE;
    m_Os04a10DevAttr.bHMirror = AX_FALSE;
    m_Os04a10DevAttr.eBayerPattern = AX_BP_RGGB;
    m_Os04a10DevAttr.eSkipFrame = AX_SNS_SKIP_FRAME_NO_SKIP;
    m_Os04a10DevAttr.eSnsGainMode = AX_SNS_GAIN_MODE_LCG;//AX_SNS_GAIN_MODE_HCG;
    m_Os04a10DevAttr.eSnsMode = isHdr?AX_SNS_HDR_2X_MODE:AX_SNS_LINEAR_MODE;
    m_Os04a10DevAttr.eSnsOutputMode = AX_SNS_NORMAL;
    m_Os04a10DevAttr.bNonImgEnable = AX_FALSE;
    m_Os04a10DevAttr.nNonImgWidth = 2688;
    m_Os04a10DevAttr.nNonImgHeight = 1520;
    m_Os04a10DevAttr.eNonPixelFmt = AX_FORMAT_BAYER_RAW_10BPP;
    m_Os04a10DevAttr.nNonImgDT = 0x2a;/* 0x3F, */
    m_Os04a10DevAttr.nNonImgVC = 0;
    m_Os04a10DevAttr.bIspBypass = AX_FALSE;

    m_Os04a10PipeAttr.nWidth = 2688;
    m_Os04a10PipeAttr.nHeight = 1520;
    m_Os04a10PipeAttr.eBayerPattern = AX_BP_RGGB;
    m_Os04a10PipeAttr.ePixelFmt = AX_FORMAT_BAYER_RAW_10BPP;
    m_Os04a10PipeAttr.eSnsMode = isHdr ?AX_SNS_HDR_2X_MODE:AX_SNS_LINEAR_MODE;
    m_Os04a10PipeAttr.ePipeDataSrc = AX_PIPE_SOURCE_DEV_ONLINE;//AX_PIPE_SOURCE_DEV_OFFLINE;
    m_Os04a10PipeAttr.eDataFlowType = AX_DATAFLOW_TYPE_NORMAL;
    m_Os04a10PipeAttr.eDevSource = AX_DEV_SOURCE_SNS_0;
    m_Os04a10PipeAttr.ePreOutput = AX_PRE_OUTPUT_FULL_MAIN;

    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_MAIN].nWidth = 2688;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_MAIN].nHeight = 1520;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_MAIN].eImgFormat = AX_YUV420_SEMIPLANAR;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_MAIN].bEnable = AX_TRUE;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_MAIN].nWidthStride = 2688;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_MAIN].nDepth = 5;//3;
	if(ProductType::Instance()->GetProductTypeInfo()->sensorType == SENSOR_IMX678)
	{
		m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_MAIN].eCompressMode = AX_COMPRESS_MODE_TILE;
	}

    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB1].nWidth = 1920;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB1].nHeight = 1080;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB1].eImgFormat = AX_YUV420_SEMIPLANAR;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB1].bEnable = AX_TRUE;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB1].nWidthStride = 1920;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB1].nDepth = 5;//3;

    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB2].nWidth = 1280;//704;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB2].nHeight = 720;//576;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB2].eImgFormat = AX_YUV420_SEMIPLANAR;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB2].bEnable = AX_TRUE;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB2].nWidthStride = 1280;//704;
    m_Os04a10ChnAttr.tChnAttr[AX_YUV_SOURCE_ID_SUB2].nDepth = 5;//3;

	m_NpuAttr.eHardMode = AX_NPU_VIRTUAL_1_1;

#if 0//online
	static COMMON_SYS_POOL_CFG_T m_SysCommPoolSingleOs04a10Sdr[] = {
    {2688, 1520, 2688, AX_FORMAT_BAYER_RAW_10BPP, 8},     /*vin raw10 use */
    {2688, 1520, 2688, AX_FORMAT_BAYER_RAW_16BPP, 8},     /*vin raw16 use */ //
    {2688, 1520, 2688, AX_YUV420_SEMIPLANAR, 5},     /*vin nv21/nv21 use */
    {1920, 1080, 1920, AX_YUV420_SEMIPLANAR, 5},
    {1280, 720, 1280, AX_YUV420_SEMIPLANAR, 8},
	};
#else
#if 1
	static COMMON_SYS_POOL_CFG_T m_SysCommPoolSingleOs04a10Sdr[] = {
    {2688, 1520, 2688, AX_FORMAT_BAYER_RAW_10BPP, 10},     /*vin raw10 use */ //40
    {2688, 1520, 2688, AX_FORMAT_BAYER_RAW_16BPP, 8},     /*vin raw16 use */ //
    {2688, 1520, 2688, AX_YUV420_SEMIPLANAR, 15},     /*vin nv21/nv21 use */
    {1920, 1080, 1920, AX_YUV420_SEMIPLANAR, 15},
    {1280, 720, 1280, AX_YUV420_SEMIPLANAR, 13},
	};
#else
	static COMMON_SYS_POOL_CFG_T m_SysCommPoolSingleOs04a10Sdr[] = {
    {2688, 1520, 2688, AX_FORMAT_BAYER_RAW_10BPP, 10},     /*vin raw10 use */
    {2688, 1520, 2688, AX_FORMAT_BAYER_RAW_16BPP, 8},     /*vin raw16 use */ //5
    {2688, 1520, 2688, AX_YUV420_SEMIPLANAR, 8},     /*vin nv21/nv21 use */
    {1920, 1080, 1920, AX_YUV420_SEMIPLANAR, 10},
    {1280, 720, 1280, AX_YUV420_SEMIPLANAR, 10},
	};
#endif

#endif
	m_CommonArgs.nCamCnt = 1;
	m_CommonArgs.nPoolCfgCnt = sizeof(m_SysCommPoolSingleOs04a10Sdr) / sizeof(m_SysCommPoolSingleOs04a10Sdr[0]);
	m_CommonArgs.pPoolCfg  = m_SysCommPoolSingleOs04a10Sdr;
	
}

AX_S32 AXIsp::AX_Tuning_Tool_Start()
{
	m_threadstate = false;
	sleep(1);
	AX_S32 axRet = 0;
	axRet =  AX_NT_StreamInit(6000);
	if (0 != axRet) {
		DEBUG("AX_NT_StreamInit failed, ret=0x%x.\n", axRet);
		return -1;
	}
	axRet =  AX_NT_CtrlInit(8082);
	if (0 != axRet) {
		DEBUG("AX_NT_CtrlInit failed, ret=0x%x.\n", axRet);
		return -1;
	}

	for (int i = 0; i < m_CommonArgs.nCamCnt; i++) {
		AX_NT_SetStreamSource(0);
	}
	DEBUG("tuning runing.\n");
	m_threadstate = true;
	return 0;
}

AX_S32 AXIsp::AX_Tuning_Tool_Stop()
{
	AX_S32 axRet = 0;
	axRet = AX_NT_CtrlDeInit();
	if (0 != axRet) {
		DEBUG("AX_NT_CtrlDeInit failed, ret=0x%x.\n", axRet);
		return -1;
	}
	axRet = AX_NT_StreamDeInit();
	if (0 != axRet) {
		DEBUG("AX_NT_StreamDeInit failed, ret=0x%x.\n", axRet);
		return -1;
	}
	return 0;
}

AX_S32 AXIsp::AXISP_Start(bool isHdr,bool isNTSC)
{
	DEBUG("\033[1m\033[36;40m<%s>(%d)   AXISP_Start  \033[0m\n", __func__, __LINE__);
	AX_S32 axRet = 0;
	InitAXIspAttr(isHdr,isNTSC);
	axRet = AX_NPU_SDK_EX_Init_with_attr(&m_NpuAttr);
	if (0 != axRet) {
		DEBUG("AX_NPU_SDK_EX_Init_with_attr failed, ret=0x%x.\n", axRet);
		return -1;
	}

	axRet = AX_COMMON_SYS_Init(&m_CommonArgs);
	if (axRet) {
		DEBUG("isp sys init fail\n");
		return -1;
	}

	/* AX ISP Init */
	axRet = AX_VIN_Init();
	if (0 != axRet) {
		DEBUG("AX_VIN_Init failed, ret=0x%x.\n", axRet);
		return -1;
	}

	/* mipi init */
	axRet = AX_MIPI_RX_Init();
	if (0 != axRet) {
		DEBUG("AX_MIPI_RX_Init failed, ret=0x%x.\n", axRet);
		return -1;
	}

	axRet = AX_COMMON_CAM_Open();
	if (0 != axRet) {
		DEBUG("AX_COMMON_CAM_Open failed, ret=0x%x.\n", axRet);
		return -1;
	}

	/*if(0 != AX_Tuning_Tool_Start())
	{
		DEBUG("AX_Tuning_Tool_Start failed.\n");
		return -1;
	}*/

	if (CreateDetachedThread(AXISPThread, this) < 0)
	{
		DEBUG("create AXISPThread thread failed");
		return -1;
	}
	else
	{
		DEBUG("create AXISPThread thread success");
	}
	DEBUG("\033[1m\033[36;40m<%s>(%d)   AXISP_Start end \033[0m\n", __func__, __LINE__);
	return 0;
}

AX_S32 AXIsp::AXISP_Stop()
{
	AX_S32 axRet = 0;
	m_threadstate = false;
	sleep(1);
	/*if(0 != AX_Tuning_Tool_Stop())
	{
		DEBUG("AX_Tuning_Tool_Stop failed.\n");
		return -1;
	}*/

	if(0 != AX_COMMON_CAM_Close())
	{
		DEBUG("AX_COMMON_CAM_Close failed.\n");
		return axRet;
	}
	
	axRet = AX_MIPI_RX_DeInit();
	if (0 != axRet) {
		DEBUG("AX_MIPI_RX_DeInit failed, ret=0x%x.\n", axRet);
		return axRet;
	}
	
	AX_NPU_SDK_EX_Deinit();
	axRet = AX_VIN_Deinit();
	if (0 != axRet) {
		DEBUG("AX_VIN_Deinit failed, ret=0x%x.\n", axRet);
		return axRet;
	}

	axRet = AX_POOL_Exit();
	if (0 != axRet) {
		DEBUG("AX_POOL_Exit fail!!Error Code:0x%x. \n", axRet);
		return axRet;
	}
	return axRet;
}


AX_S32 AXIsp::AX_COMMON_SYS_Init(COMMON_SYS_ARGS_T *pCommonArgs)
{
	AX_S32 axRet = 0;
	AX_POOL_FLOORPLAN_T tPoolFloorPlan = {0};

	axRet = AX_SYS_Init();
	if (0 != axRet) {
		DEBUG("AX_SYS_Init failed, ret=0x%x.\n", axRet);
		return -1;
	}

	/* Release last Pool */
	axRet = AX_POOL_Exit();
	if (0 != axRet) {
		DEBUG("AX_POOL_Exit fail!!Error Code:0x%X\n", axRet);
	}

	/* Calc Pool BlkSize/BlkCnt */
	axRet = AX_COMMON_ISP_CalcPool(pCommonArgs->pPoolCfg, pCommonArgs->nPoolCfgCnt, &tPoolFloorPlan);
	if (0 != axRet) {
		DEBUG("COMMON_ISP_CalcPool failed, ret=0x%x.\n", axRet);
		return -1;
	}

	axRet = AX_POOL_SetConfig(&tPoolFloorPlan);
	if (0 != axRet) {
		DEBUG("AX_POOL_SetConfig fail!Error Code:0x%X\n", axRet);
		return -1;
	} else {
		DEBUG("AX_POOL_SetConfig success!\n");
	}

	axRet = AX_POOL_Init();
	if (0 != axRet) {
		DEBUG("AX_POOL_Init fail!!Error Code:0x%X\n", axRet);
		return -1;
	} else {
		DEBUG("AX_POOL_Init success!\n");
	}

	return 0;
}

AX_S32 AXIsp::AX_COMMON_ISP_CalcPool(COMMON_SYS_POOL_CFG_T *pPoolCfg, AX_U32 nCommPoolCnt, AX_POOL_FLOORPLAN_T *pPoolFloorPlan)
{
	AX_S32 i, nCfgCnt = 0;
	AX_POOL_CONFIG_T tPoolConfig{};
	tPoolConfig.MetaSize  = 10 * 1024;//4 * 1024;
	tPoolConfig.CacheMode = POOL_CACHE_MODE_NONCACHE;
	rs_memcpy_s(tPoolConfig.PartitionName, sizeof(tPoolConfig.PartitionName), "anonymous",strlen("anonymous"));

	for (i = 0; i < nCommPoolCnt; i++) {
		tPoolConfig.BlkSize = AX_VIN_GetImgBufferSize(pPoolCfg->nHeight, pPoolCfg->nWidthStride, pPoolCfg->nFmt, AX_TRUE);
		tPoolConfig.BlkCnt	= pPoolCfg->nBlkCnt;
		nCfgCnt = AX_COMMON_ISP_AddToPlan(pPoolFloorPlan, nCfgCnt, &tPoolConfig);
		DEBUG("\033[1m\033[36;40m<%s>(%d) i:%d   nCfgCnt:%d   BlkSize:%llu   BlkCnt:%u   \033[0m\n", __func__, __LINE__,i,nCfgCnt,tPoolConfig.BlkSize,tPoolConfig.BlkCnt);
		pPoolCfg += 1;
	}

	return 0;
}

AX_U32 AXIsp::AX_COMMON_ISP_AddToPlan(AX_POOL_FLOORPLAN_T *pPoolFloorPlan, AX_U32 nCfgCnt, AX_POOL_CONFIG_T *pPoolConfig)
{
    AX_U32 i, done = 0;
    AX_POOL_CONFIG_T *pPC;

    for (i = 0; i < nCfgCnt; i++) {
        pPC = &pPoolFloorPlan->CommPool[i];
        if (pPC->BlkSize == pPoolConfig->BlkSize) {
            pPC->BlkCnt += pPoolConfig->BlkCnt;
            done = 1;
        }
    }

    if (!done) {
        pPoolFloorPlan->CommPool[i] = *pPoolConfig;
        nCfgCnt += 1;
    }

    return nCfgCnt;
}

AX_S8 AXIsp::AX_GetI2cDevNode(AX_U8 nPipe)
{
    AX_S8 nBusNum = 0;
    AX_U8 board_id = 0;
    FILE *pFile = NULL;
    AX_CHAR id[10] = {0};

    pFile = fopen("/sys/devices/platform/hwinfo/board_id", "r");
    if (pFile) {
        fread(&id[0], 10, 1, pFile);
        fclose(pFile);
    } else {
        DEBUG("Failed to open /sys/devices/platform/hwinfo/board_id!");
    }

    board_id = atoi(id);
    if (0 == strncasecmp("F", id, 1)) {
       board_id = 15;
    }

    DEBUG("Board id: %d", board_id);

    if (0 == board_id || 1 == board_id) {
        if (0 == nPipe || 1 == nPipe) {
            nBusNum = 0;
        } else {
            nBusNum = 1;
        }
    } else if (2 == board_id || 3 == board_id || 15 == board_id) {
        if (0 == nPipe) {
            nBusNum = 0;
        } else if (1 == nPipe) {
            nBusNum = 1;
        } else {
            nBusNum = 6;
        }
    } else {
        DEBUG("Board id: %d error!", board_id);
        return -1;
    }

    return nBusNum;
}

AX_S32 AXIsp::AX_COMMON_ISP_RegisterSns(AX_U8 pipe, AX_U8 nDevId)
{
    //AX_SNS_CONNECT_TYPE_E eBusType;
	AX_S32 nRet = 0;
	
    /* AX ISP get sensor config */
	AX_VOID* m_pSnsLib = dlopen("libsns_os04a10.so", RTLD_LAZY);
    if (NULL == m_pSnsLib) {
        DEBUG("Load sensor lib failed!");
        return -1;
    }

	ptSnsHdl = (AX_SENSOR_REGISTER_FUNC_T *)dlsym(m_pSnsLib, "gSnsos04a10Obj");
    if (NULL == ptSnsHdl) {
        DEBUG("AX_VIN Get Sensor Object Failed!");
        return -1;
    }

	nRet = AX_VIN_RegisterSensor(pipe, ptSnsHdl); /* pipe 0 */
    if (nRet) {
        DEBUG("AX_ISP Register Sensor Failed, ret=0x%x.", nRet);
        return nRet;
    }

	AX_SNS_COMMBUS_T tSnsBusInfo = {0};
    memset(&tSnsBusInfo, 0, sizeof(AX_SNS_COMMBUS_T));
    tSnsBusInfo.I2cDev = AX_GetI2cDevNode(pipe);
	if (NULL != ptSnsHdl->pfn_sensor_set_bus_info) {
        nRet = ptSnsHdl->pfn_sensor_set_bus_info(pipe, tSnsBusInfo); /* pipe 0 */
        if (0 != nRet) {
            DEBUG("Sensor set bus info Failed, ret=0x%x.", nRet);
            return nRet;
        }
        DEBUG("set sensor bus idx %d", tSnsBusInfo.I2cDev);
    } else {
        DEBUG("not support set sensor bus info!");
        return -1;
    }
    /* confige i2c/spi dev id */
   // eBusType = 0;

    return 0;
}

AX_S32 AXIsp::AX_COMMON_ISP_SetMipiAttr(AX_MIPI_RX_DEV_E devId, AX_BOOL bMaster)
{
    AX_MIPI_RX_ATTR_S tMipiAttr{};
    AX_S32 nRet = 0;
    rs_memcpy_s(&tMipiAttr,sizeof(tMipiAttr), &m_Os04a10MipiAttr, sizeof(AX_MIPI_RX_ATTR_S));

    nRet = AX_MIPI_RX_Reset(devId);
    if (0 != nRet) {
        DEBUG("failed, ret=0x%x.\n", nRet);
        return -1;
    }

    if (devId == 0) {
        tMipiAttr.ePhySel = AX_MIPI_RX_PHY0_SEL_LANE_0_1_2_3;
    } else if (devId == 1) {
        tMipiAttr.ePhySel = AX_MIPI_RX_PHY1_SEL_LANE_0_1_2_3;
    } else if (devId == 2) {
        if (bMaster == AX_TRUE) {
            tMipiAttr.ePhySel = AX_MIPI_RX_PHY1_SEL_LANE_0_1_2_3;
        } else {
            tMipiAttr.ePhySel = AX_MIPI_RX_PHY2_SEL_LANE_0_1_2_3;
        }
    } else {
        DEBUG("devId = %d ePhySel is not supported.\n", devId);
        return -1;
    }

    nRet = AX_MIPI_RX_SetAttr(devId, &tMipiAttr);
    if (0 != nRet) {
        DEBUG("AX_MIPI_RX_SetAttr failed, ret=0x%x.\n", nRet);
        return -1;
    }

    return 0;
}

AX_S32 AXIsp::AX_COMMON_ISP_RegisterAeAlgLib(AX_U8 pipe)
{
	AX_S32 axRet = 0;
	/* ae alg register*/
    AX_ISP_AE_REGFUNCS_T tAeFuncs = {0};
    tAeFuncs.pfnAe_Init = AX_ISP_ALG_AeInit;
    tAeFuncs.pfnAe_Exit = AX_ISP_ALG_AeDeInit;
    tAeFuncs.pfnAe_Run  = AX_ISP_ALG_AeRun;
    /* Register the sensor driven interface TO the AE library */
    axRet = AX_ISP_ALG_AeRegisterSensor(pipe, ptSnsHdl);
    if (axRet) {
        DEBUG("AX_ISP Register Sensor Failed, ret=0x%x.\n", axRet);
        return axRet;
    }
    /* Register ae alg */
    axRet = AX_ISP_RegisterAeLibCallback(pipe, &tAeFuncs);
    if (axRet) {
        DEBUG("AX_ISP Register ae callback Failed, ret=0x%x.\n", axRet);
        return axRet;
    }
	return axRet;
}

AX_S32 AXIsp::AX_COMMON_ISP_UnRegisterAeAlgLib(AX_U8 pipe)
{
	AX_S32 axRet = 0;
    axRet = AX_ISP_ALG_AeUnRegisterSensor(pipe);
    if (axRet) {
        DEBUG("AX_ISP ae un register sensor Failed, ret=0x%x.\n", axRet);
        return axRet;
    }

    axRet = AX_ISP_UnRegisterAeLibCallback(pipe);
    if (axRet) {
        DEBUG("AX_ISP Unregister Sensor Failed, ret=0x%x.\n", axRet);
        return axRet;
    }
    return axRet;
}

AX_S32 AXIsp::AX_COMMON_ISP_RegisterAwbAlgLib(AX_U8 pipe)
{
	AX_S32 axRet = 0;
	/* awb alg register*/
	AX_ISP_AWB_REGFUNCS_T tAwbFuncs = {0};
	tAwbFuncs.pfnAwb_Init = AX_ISP_ALG_AwbInit;
	tAwbFuncs.pfnAwb_Exit = AX_ISP_ALG_AwbDeInit;
	tAwbFuncs.pfnAwb_Run  = AX_ISP_ALG_AwbRun;
	/* Register awb alg */
	axRet = AX_ISP_RegisterAwbLibCallback(pipe, &tAwbFuncs);
	if (axRet) {
		DEBUG("AX_ISP Register awb callback Failed, ret=0x%x.\n", axRet);
		return axRet;
	}
	return axRet;
}

AX_S32 AXIsp::AX_COMMON_ISP_UnRegisterAwbAlgLib(AX_U8 pipe)
{
	AX_S32 axRet = 0;
    axRet = AX_ISP_UnRegisterAwbLibCallback(pipe);
    if (axRet) {
        DEBUG("AX_ISP Unregister Sensor Failed, ret=0x%x.\n", axRet);
        return axRet;
    }
    return axRet;
}

AX_S32 AXIsp::AX_COMMON_CAM_Open()
{
    AX_S32 axRet;
    AX_U8 nDevId = 0;
    AX_MIPI_RX_DEV_E nRxDev = AX_MIPI_RX_DEV_0;
    //SAMPLE_SNS_TYPE_E eSnsType = 0;//OMNIVISION_OS04A10
    AX_VIN_SNS_DUMP_ATTR_T  tDumpAttr{};
    AX_PIPE_ATTR_T   tPipeAttr{};
    
    #if 0
	char pFile[50] = {0};
	if(m_Os04a10PipeAttr.eSnsMode == AX_SNS_HDR_2X_MODE)
	{
		rs_memcpy_s(pFile, sizeof(pFile), "/mnt/configs/os04a10_WDR_day.bin", strlen("/mnt/configs/os04a10_WDR_day.bin"));
	}
	else
	{
		rs_memcpy_s(pFile, sizeof(pFile), "/mnt/configs/os04a10_day.bin", strlen("/mnt/configs/os04a10_day.bin"));
	}
	#else
	char pFile[20] = "/mnt/sample.bin";
	#endif
    AX_VIN_DEV_BIND_PIPE_T tDevBindPipe{};

    tDevBindPipe.nNum = 1;
    tDevBindPipe.nPipeId[0] = nPipeId;

    /* AX vin init */
    axRet = AX_VIN_Create(nPipeId);
    if (0 != axRet) {
        DEBUG("AX_VIN_Create failed, ret=0x%x.\n", axRet);
        return -1;
    }

    axRet = AX_COMMON_ISP_RegisterSns(nPipeId, nDevId);
    if (0 != axRet) {
        DEBUG("COMMON_ISP_RegisterSns failed, ret=0x%x.\n", axRet);
        return -1;
    }

    axRet = AX_VIN_SetRunMode(nPipeId, AX_ISP_PIPELINE_NORMAL);
    if (0 != axRet) {
        DEBUG("AX_VIN_SetRunMode failed, ret=0x%x.\n", axRet);
        return -1;
    }

    /* confige sensor attr */
    axRet = AX_VIN_SetSnsAttr(nPipeId, &m_Os04a10SnsAttr);
    if (0 != axRet) {
        DEBUG("AX_VIN_SetSnsAttr failed, nRet=0x%x.\n", axRet);
        return -1;
    }
	
    /* confige sensor clk */
    axRet = AX_VIN_OpenSnsClk(nPipeId, m_Os04a10SnsClkAttr.nSnsClkIdx, m_Os04a10SnsClkAttr.eSnsClkRate);
    if (0 != axRet) {
        DEBUG("AX_VIN_OpenSnsClk failed, nRet=0x%x.\n", axRet);
        return -1;
    }

    axRet = AX_VIN_SetDevAttr(nDevId, &m_Os04a10DevAttr);
    if (0 != axRet) {
        DEBUG("AX_VIN_SetDevAttr failed, nRet=0x%x.\n", axRet);
        return -1;
    }

    axRet = AX_COMMON_ISP_SetMipiAttr(nRxDev, AX_FALSE);
    if (0 != axRet) {
        DEBUG("AX_MIPI_RX_SetAttr failed, ret=0x%x.\n", axRet);
        return -1;
    }

    axRet = AX_VIN_SetChnAttr(nPipeId, &m_Os04a10ChnAttr);
    if (0 != axRet) {
        DEBUG("AX_VIN_SetChnAttr failed, nRet = 0x%x.\n", axRet);
        return -1;
    }

    /*change hde mode*/
    axRet = AX_VIN_SetPipeAttr(nPipeId, &m_Os04a10PipeAttr);
    if (0 != axRet) {
        DEBUG("AX_VI_SetPipeAttr failed, nRet = 0x%x.\n", axRet);
        return -1;
    }

    /* config bind */
    axRet = AX_VIN_SetDevBindPipe(nDevId, &tDevBindPipe);
    if (0 != axRet) {
        DEBUG("AX_VIN_SetDevBindPipe failed, ret=0x%x\n", axRet);
        return -1;
    }

    axRet = AX_ISP_Open(nPipeId);
    if (0 != axRet) {
        DEBUG("AX_ISP_Open failed, ret=0x%x\n", axRet);
        return -1;
    }

	/* ae alg register*/
    axRet = AX_COMMON_ISP_RegisterAeAlgLib(nPipeId);
	if (0 != axRet) {
        DEBUG("AX_COMMON_ISP_RegisterAeAlgLib failed, ret=0x%x\n", axRet);
        return -1;
    }
	
    /* awb alg register*/
	axRet = AX_COMMON_ISP_RegisterAwbAlgLib(nPipeId);
	if (0 != axRet) {
        DEBUG("AX_COMMON_ISP_RegisterAwbAlgLib failed, ret=0x%x\n", axRet);
        return -1;
    }

    /* lsc alg register*/
    /*axRet = COMMON_ISP_RegisterLscAlgLib(nPipeId, eSnsType, AX_FALSE, NULL);
    if (0 != axRet) {
        DEBUG("RegisterLscAlgLib failed, ret=0x%x.\n", axRet);
        return -1;
    }*/

    DEBUG("pFile %s \n", pFile);
	#if 0
    axRet = AX_ISP_LoadBinParams(nPipeId, pFile);
    if (0 != axRet) {
        DEBUG("AX_ISP_LoadBinParams %s will user sensor.h\n", pFile);
        //return -1;
    }
	#endif
	
    axRet = AX_VIN_Start(nPipeId);
    if (0 != axRet) {
        DEBUG("AX_VIN_Start failed, ret=0x%x\n", axRet);
        return -1;
    }

    /*if (pCam->eSrcType != AX_PIPE_FRAME_SOURCE_TYPE_DEV) {
        axRet = AX_VIN_SetPipeFrameSource(nPipeId, pCam->eSrcId, pCam->eSrcType);
        if (0 != axRet) {
            DEBUG("AX_VIN_SetPipeFrameSource failed, ret=0x%x.\n", axRet);
            return -1;
        }
    }*/

    axRet = AX_VIN_EnableDev(nDevId);
    if (0 != axRet) {
        DEBUG("AX_VIN_EnableDev failed, ret=0x%x.\n", axRet);
        return -1;
    }

    AX_VIN_GetPipeAttr(nPipeId, &tPipeAttr);

    if (AX_PIPE_SOURCE_DEV_OFFLINE == tPipeAttr.ePipeDataSrc) {
        tDumpAttr.bEnable = AX_TRUE;
        tDumpAttr.nDepth = 2;
        axRet = AX_VIN_SetSnsDumpAttr(nDevId, &tDumpAttr);
        if (0 != axRet) {
            DEBUG(" AX_VIN_SetSnsDumpAttr failed, ret=0x%x.\n", axRet);
            return -1;
        }
    }
	
    axRet = AX_VIN_StreamOn(nPipeId);
    if (0 != axRet) {
        DEBUG("AX_VIN_StreamOn failed, ret=0x%x.\n", axRet);
        return -1;
    }
	
    return 0;
}

AX_S32 AXIsp::AX_COMMON_CAM_Close()
{
    AX_S32 axRet = 0;
    AX_U8 nDevId = 0;
    AX_VIN_SNS_DUMP_ATTR_T tDumpAttr{};
    AX_PIPE_ATTR_T tPipeAttr{};

	/*if(0 != AX_Tuning_Tool_Stop())
	{
		DEBUG("AX_Tuning_Tool_Stop failed.\n");
		return -1;
	}*/
	
    axRet = AX_VIN_StreamOff(nPipeId);
	if (0 != axRet) {
        DEBUG("AX_VIN_StreamOff failed, ret=0x%x.\n", axRet);
        return -1;
    }
	
    AX_VIN_GetPipeAttr(nPipeId, &tPipeAttr);
    if (AX_PIPE_SOURCE_DEV_OFFLINE == tPipeAttr.ePipeDataSrc) {
        tDumpAttr.bEnable = AX_FALSE;
        axRet = AX_VIN_SetSnsDumpAttr(nDevId, &tDumpAttr);
        if (0 != axRet) {
            DEBUG(" AX_VIN_SetSnsDumpAttr failed, ret=0x%x.\n", axRet);
            return -1;
        }
    }

    axRet = AX_VIN_CloseSnsClk(m_Os04a10SnsClkAttr.nSnsClkIdx);
    if (0 != axRet) {
        DEBUG("AX_VIN_CloseSnsClk failed, ret=0x%x.\n", axRet);
        return -1;
    }
	
    axRet = AX_VIN_DisableDev(nDevId);
    if (0 != axRet) {
        DEBUG("AX_VIN_DisableDev failed, ret=0x%x.\n", axRet);
        return -1;
    }
	
    axRet = AX_VIN_Stop(nPipeId);
    if (0 != axRet) {
        DEBUG("AX_VIN_Stop failed, ret=0x%x.\n", axRet);
        return -1;
    }
	
   	axRet = AX_COMMON_ISP_UnRegisterAeAlgLib(nPipeId);
	if (0 != axRet) {
        DEBUG("AX_COMMON_ISP_UnRegisterAeAlgLib failed, ret=0x%x.\n", axRet);
        return -1;
    }
	
   	axRet = AX_COMMON_ISP_UnRegisterAwbAlgLib(nPipeId);
	if (0 != axRet) {
        DEBUG("AX_COMMON_ISP_UnRegisterAwbAlgLib failed, ret=0x%x.\n", axRet);
        return -1;
    }
	
    axRet = AX_ISP_Close(nPipeId);
    if (0 != axRet) {
        DEBUG("AX_ISP_Close failed, ret=0x%x.\n", axRet);
        return -1;
    }

    /* ISP Unregister Sensor*/
    axRet = AX_VIN_UnRegisterSensor(nPipeId);
    if (0 != axRet) {
        DEBUG("AX_ISP Unregister Sensor Failed, ret=0x%x.\n", axRet);
        return  -1;
    }

    axRet = AX_VIN_Destory(nPipeId);
	if (0 != axRet) {
        DEBUG("AX_VIN_Destory Failed, ret=0x%x.\n", axRet);
        return  -1;
    }

    DEBUG("%s: pipe %d: exit.\n", __func__, nPipeId);
    return 0;
}

AX_S32 AXIsp::AX_COMMON_CHANGE_SNSMODE(bool isHdr)
{
	m_Os04a10SnsAttr.eSnsMode = isHdr ? AX_SNS_HDR_2X_MODE : AX_SNS_LINEAR_MODE;
	m_Os04a10DevAttr.eSnsMode = isHdr ? AX_SNS_HDR_2X_MODE : AX_SNS_LINEAR_MODE;
	m_Os04a10PipeAttr.eSnsMode = isHdr ? AX_SNS_HDR_2X_MODE : AX_SNS_LINEAR_MODE;
	m_threadstate = false;
	DEBUG("\033[1m\033[36;40m<%s>(%d)  gwqq m_threadstate = false;   \033[0m\n", __func__, __LINE__);
	//sleep(1);
	AX_COMMON_CAM_Close();
	AX_COMMON_CAM_Open();
	//sleep(1);
	DEBUG("\033[1m\033[36;40m<%s>(%d)  gwqq m_threadstate = true;   \033[0m\n", __func__, __LINE__);
	m_threadstate = true;
}

AX_VOID AXIsp::ResetFPS(unsigned int nFPS)
{
#if 0
	m_threadstate = false;
    AX_S32 nRet = 0;
    nRet = AX_VIN_StreamOff(nPipeId);
    if (0 != nRet) {
        DEBUG("AX_VIN_StreamOff failed, ret=0x%x.", nRet);
    }

    nRet = AX_MIPI_RX_Reset((AX_MIPI_RX_DEV_E)nPipeId);
    if (0 != nRet) {
        DEBUG("AX_MIPI_RX_Reset failed, ret=0x%x.", nRet);
    }

	if (ptSnsHdl && ptSnsHdl->pfn_sensor_exit) 
	{
        ptSnsHdl->pfn_sensor_exit(nPipeId);
    }
	
    m_Os04a10SnsAttr.nFrameRate = nFPS;
    AX_VIN_SetSnsAttr(nPipeId, &m_Os04a10SnsAttr);
    DEBUG("Update sensor framerate: %d", nFPS);
    nRet = AX_MIPI_RX_Start((AX_MIPI_RX_DEV_E)nPipeId);
    if (0 != nRet) {
        DEBUG("AX_MIPI_RX_Start failed, ret=0x%x.", nRet);
    }
	
    if (ptSnsHdl && ptSnsHdl->pfn_sensor_init)
	{
        ptSnsHdl->pfn_sensor_init(nPipeId);
    }
	
    nRet = AX_VIN_StreamOn(nPipeId);
    if (0 != nRet) {
        DEBUG("AX_VIN_StreamOn failed, ret=0x%x.", nRet);
    }
	m_threadstate = true;
#else
	m_Os04a10SnsAttr.nFrameRate = nFPS;
	m_threadstate = false;
	DEBUG("\033[1m\033[36;40m<%s>(%d)  gwqq m_threadstate = false;   \033[0m\n", __func__, __LINE__);
	//sleep(1);
	AX_COMMON_CAM_Close();
	AX_COMMON_CAM_Open();
	//sleep(1);
	DEBUG("\033[1m\033[36;40m<%s>(%d)  gwqq m_threadstate = true;   \033[0m\n", __func__, __LINE__);
	m_threadstate = true;
#endif
}

void nsSleep(unsigned int nanoseconds)
{
    struct timespec ts = {
        (time_t)(nanoseconds / 1000000000),
        (long)(nanoseconds % 1000000000)
    };
    while ((-1 == nanosleep(&ts, &ts)) && (EINTR == errno));
}

void *AXIsp::AXISPThread(void *para)
{
	AXIsp *sensor_stat = (AXIsp *)para;
	prctl(PR_SET_NAME, (unsigned long)"AXISPThread", 0,0,0);
	int ret = 0;
	while(1)
	{
		if(!(sensor_stat->m_threadstate))
		{
			mSleep(10);
			continue;
		}
		
		ret = AX_ISP_Run(0);
		if(ret != 0 )
		{
			DEBUG("\033[1m\033[36;40m<%s>(%d)   AX_ISP_Run failed! ret:0x%x  \033[0m\n", __func__, __LINE__,ret);
		}
		nsSleep(1);
	}

	return NULL;
}

