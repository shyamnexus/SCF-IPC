#include "json_param_manage.h"
#include "pub_customer.h"
#include "commonfunc.h"

CustomConfig::CustomConfig()
{
    m_pstCustomDefparam = new CustomDefParam_t;
    rs_memset_s(m_pstCustomDefparam, sizeof(CustomDefParam_t), 0, sizeof(CustomDefParam_t));
    m_isParsed = false;
	_CustomPmMap.clear();
}

CustomConfig::~CustomConfig()
{
	delete m_pstCustomDefparam;
}

bool CustomConfig::chkCustomparamMap(const CustomDefParam_E in)
{
	auto iter = _CustomPmMap.find(in);
	if(iter != _CustomPmMap.end())
	{
		return true;
	}
	
	return false;
}

RS_VOID CustomConfig::parseCustomConfig()
{
	RS_S8 CfgFileName[128];
	RS_S8 PATH_CfgFileName[128];
	ReadOnlyparam_t stReadOnlyParam;
	GetCustomerNameStr(CfgFileName, m_u32Custom, sizeof(CfgFileName));
	pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);

	if(CUSTOMER_BALTER == m_u32Custom)
	{
		RS_S8 productType[64] = {0};
		rs_memcpy_s(productType, sizeof(productType), stReadOnlyParam.ProductType,sizeof(stReadOnlyParam.ProductType));

		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_MTK_config",CfgFileName);
	}
	else if(CUSTOMER_CLOUD_INTELLIGENC == m_u32Custom)
	{
		//4MP
		if(strncmp(stReadOnlyParam.SensorType, "OV4689_4M", strlen("OV4689_4M")) ==0) 	
		{
			rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%sX92_config",CfgFileName);
		}
		else
		{
			rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_config",CfgFileName);
		}
	}
	else if(CUSTOMER_NOVUS == m_u32Custom)
	{
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_config",CfgFileName);
	}
	else if(CUSTOMER_BRIGHT == m_u32Custom)
	{
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_config",CfgFileName);
	}
	else if(CUSTOMER_SWANN == m_u32Custom)
	{
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_MTK_config",CfgFileName);
	}
	else if(CUSTOMER_LEGRAND_BTICINO == m_u32Custom)
	{
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_config",CfgFileName);
	}
	else if(CUSTOMER_HIVIEWER== m_u32Custom)
	{
		RS_S8 productType[64] = {0};
		rs_memcpy_s(productType, sizeof(productType), stReadOnlyParam.ProductType,sizeof(stReadOnlyParam.ProductType));
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_MTK_config",CfgFileName);
	}
	else if(CUSTOMER_LOREX == m_u32Custom)
	{
		RS_S8 productType[64] = {0};
		rs_memcpy_s(productType, sizeof(productType), stReadOnlyParam.ProductType,sizeof(stReadOnlyParam.ProductType));
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_MTK_config",CfgFileName);
	}
	else if(CUSTOMER_OPTIMUS == m_u32Custom)
	{
		#if 1
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_config",CfgFileName);   
		#else
		rs_sprintf_s(PATH_CfgFileName,"./custom/%s_config_PROJECT",CfgFileName); 
		DEBUG("\033[0;31m ===========[%s]<%d> CfgFileName = %s===========\033[0;39m\n",__FUNCTION__, __LINE__,CfgFileName);
		#endif
	}
	else if(CUSTOMER_BOLIDE == m_u32Custom || CUSTOMER_IMPULSE == m_u32Custom || CUSTOMER_MERX == m_u32Custom || \
	CUSTOMER_OWL == m_u32Custom || CUSTOMER_QTECH == m_u32Custom || CUSTOMER_LILIN == m_u32Custom)
	{
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_MTK_config",CfgFileName);
	}
	else if(CUSTOMER_ZIP== m_u32Custom)
	{		
		if(strncmp(stReadOnlyParam.SensorType, "IMX326_5M", strlen("IMX326_5M")) ==0)
		{
			rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_16D_FE_config",CfgFileName);
		}
		else
		{
			rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_config",CfgFileName);
		}
	}
	else if(CUSTOMER_URMET == m_u32Custom)
	{
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_config",CfgFileName);
	}
	else
	{		
		rs_sprintf_s(PATH_CfgFileName, sizeof(PATH_CfgFileName), "./custom/%s_config",CfgFileName);
	}

	DEBUG("customer config file name: %s ...", PATH_CfgFileName);

	RS_S32 configFd = open(PATH_CfgFileName, O_RDONLY);
	if(configFd < 0)
	{
		perror("open config file"); 
		return;
	}

	RS_S32 FdLong = lseek(configFd , 0 , SEEK_END);
	FdLong  = ((FdLong + 7) / 8) * 8;
	lseek(configFd , 0 , SEEK_SET);

	RS_S8 *buffer = (RS_S8*)malloc(FdLong + 1);
	rs_memset_s(buffer, FdLong + 1, 0, FdLong + 1);
	if(!buffer)
	{
	    perror("malloc for read");
		close(configFd);
		return;
	}

	RS_S8 tmp[128] = {0};
	if(read(configFd, buffer, FdLong) < 0)
	{
	    perror("read config file");
		free(buffer);
		close(configFd);
		return;
	}

	const RS_S8* pSrc = NULL;
	int index = 0;
	buffer[FdLong] = '\0';
	pSrc = "ReadOnlyparam_t_CustomType=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	rs_memcpy_s(m_pstCustomDefparam->ReadOnlyparam_t_CustomType, sizeof(m_pstCustomDefparam->ReadOnlyparam_t_CustomType), tmp, 32);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(ReadOnlyparam_t_CustomType_E, index));
		index++;
    }
	else
	{
		char tmp_custype[32]={0};
		unsigned long lange = LANGUAGE_MASK;
		unsigned long lange_ex = LANGUAGE_MASK_EX;
		rs_sprintf_s(tmp_custype, sizeof(tmp_custype), "00170004%08x%08x", lange, lange_ex);
		#ifdef _UI_5_0_
		rs_memcpy_s(m_pstCustomDefparam->ReadOnlyparam_t_CustomType, sizeof(m_pstCustomDefparam->ReadOnlyparam_t_CustomType), tmp_custype, sizeof(tmp_custype));
		#else
		rs_memcpy_s(m_pstCustomDefparam->ReadOnlyparam_t_CustomType, sizeof(m_pstCustomDefparam->ReadOnlyparam_t_CustomType), "001700040201d8d0", sizeof("001700040201d8d0"));
		#endif
    }
	
	pSrc = "CameraParam_t_WdrMode=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->CameraParam_t_WdrMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(CameraParam_t_WdrMode_E, index));
		index++;
    }

	pSrc = "CameraParam_t_FlickerCtrl=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->CameraParam_t_FlickerCtrl = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(CameraParam_t_FlickerCtrl_E, index));
		index++;
    }

	pSrc = "CameraParam_t_GainControlMode=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->CameraParam_t_GainControlMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(CameraParam_t_GainControlMode_E, index));
		index++;
    }

	pSrc = "CameraParam_t_ShutterMode=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->CameraParam_t_ShutterMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(CameraParam_t_ShutterMode_E, index));
		index++;
    }
		

	pSrc = "CameraParam_t_ShutterSpeed=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->CameraParam_t_ShutterSpeed = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(CameraParam_t_ShutterSpeed_E, index));
		index++;
    }	

	pSrc = "CameraParam_t_DefogMode=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->CameraParam_t_DefogMode= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(CameraParam_t_DefogMode_E, index));
		index++;
    }

	pSrc = "AudioParam_t_LineOutVolume=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->AudioParam_t_LineOutVolume = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AudioParam_t_LineOutVolume_E, index));
		index++;
    }

	pSrc = "AudioParam_t_MicInVolume=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->AudioParam_t_MicInVolume = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AudioParam_t_MicInVolume_E, index));
		index++;
    }

	pSrc = "AudioParam_t_Audiotype=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->AudioParam_t_Audiotype = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AudioParam_t_Audiotype_E, index));
		index++;
    }

	pSrc = "CloudStorageParam_t_CloudSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
  		m_pstCustomDefparam->CloudStorageParam_t_CloudSwitch= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(CloudStorageParam_t_CloudSwitch_E, index));
		index++;
    }

	pSrc = "CloudStorageParam_t_CloudType=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
  		m_pstCustomDefparam->CloudStorageParam_t_CloudType= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(CloudStorageParam_t_CloudType_E, index));
		index++;
    }

	pSrc = "ColorParam_t_Hue=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->ColorParam_t_Hue = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(ColorParam_t_Hue_E, index));
		index++;
    }

	pSrc = "ColorParam_t_Bright=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->ColorParam_t_Bright = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(ColorParam_t_Bright_E, index));
		index++;
    }
	
	pSrc = "ColorParam_t_Contrast=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->ColorParam_t_Contrast = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(ColorParam_t_Contrast_E, index));
		index++;
    }

	pSrc = "ColorParam_t_Saturation=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->ColorParam_t_Saturation = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(ColorParam_t_Saturation_E, index));
		index++;
    }

	pSrc = "ColorParam_t_Sharpness=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->ColorParam_t_Sharpness = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(ColorParam_t_Sharpness_E, index));
		index++;
    }

	pSrc = "ColorParam_t_Palette=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		m_pstCustomDefparam->ColorParam_t_Palette = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(ColorParam_t_Palette_E, index));
		index++;
    }

	pSrc = "DstParam_t_StartSecond=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->DstParam_t_StartSecond = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_StartSecond_E, index));
		index++;
    }

	pSrc = "DstParam_t_EndSecond=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->DstParam_t_EndSecond = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_EndSecond_E, index));
		index++;
    }

	pSrc = "DstParam_t_StartHour=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	IpSeparateFuction(m_pstCustomDefparam->DstParam_t_StartHour,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_StartHour_E, index));
		index++;
    }

	pSrc = "DstParam_t_EndHour=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	IpSeparateFuction(m_pstCustomDefparam->DstParam_t_EndHour,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_EndHour_E, index));
		index++;
    }

	pSrc = "DstParam_t_StartDate=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	IpSeparateFuction(m_pstCustomDefparam->DstParam_t_StartDate,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_StartDate_E, index));
		index++;
    }

	pSrc = "DstParam_t_EndDate=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	IpSeparateFuction(m_pstCustomDefparam->DstParam_t_EndDate,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_EndDate_E, index));
		index++;
    }

	pSrc = "DstParam_t_StartMonth=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->DstParam_t_StartMonth = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_StartMonth_E, index));
		index++;
	}

	pSrc = "DstParam_t_EndMonth=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->DstParam_t_EndMonth	= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_EndMonth_E, index));
		index++;
	}

	pSrc = "DstParam_t_StartWeek=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->DstParam_t_StartWeek  = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_StartWeek_E, index));
		index++;
	}

	pSrc = "DstParam_t_EndWeek=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->DstParam_t_EndWeek  = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_EndWeek_E, index));
		index++;
	}

	pSrc = "DstParam_t_StartWeekDay=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->DstParam_t_StartWeekDay = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_StartWeekDay_E, index));
		index++;
	}

	pSrc = "DstParam_t_EndWeekDay=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->DstParam_t_EndWeekDay = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_EndWeekDay_E, index));
		index++;
    }

	pSrc = "DstParam_t_DstSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->DstParam_t_DstSwitch = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_DstSwitch_E, index));
		index++;
    }

	pSrc = "DstParam_t_DstMode=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->DstParam_t_DstMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_DstMode_E, index));
		index++;
    }

	pSrc = "DstParam_t_HaveDstTime=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->DstParam_t_HaveDstTime = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_HaveDstTime_E, index));
		index++;
	}

	pSrc = "DstParam_t_OffSet=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->DstParam_t_OffSet = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DstParam_t_OffSet_E, index));
		index++;
    }

	pSrc = "DdnsParam_t_ServerAddr=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
  		m_pstCustomDefparam->DdnsParam_t_ServerAddr= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(DdnsParam_t_ServerAddr_E, index));
		index++;
    }

	pSrc = "Func_Shield_H265=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->Func_Shield_H265= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(Func_Shield_H265_E, index));
		index++;
	}

	pSrc = "MotionParam_t_MotionSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MotionParam_t_MotionSwitch= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MotionParam_t_MotionSwitch_E, index));
		index++;
    }

	pSrc = "MotionParam_t_Sensitivity=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MotionParam_t_Sensitivity= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MotionParam_t_Sensitivity_E, index));
		index++;
    }

	pSrc = "MotionParam_t_SensitivityEXNight=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MotionParam_t_SensitivityEXNight= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MotionParam_t_SensitivityEXNight_E, index));
		index++;
    }

	pSrc = "MotionParam_t_RegionSetting=";
    if(ParseFunction(buffer, pSrc, tmp) == 0)
    {
    	m_pstCustomDefparam->MotionParam_t_RegionSetting = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MotionParam_t_RegionSetting_E, index));
		index++;
    }

	pSrc = "MotionParam_t_EmailLink=";
    if(ParseFunction(buffer, pSrc, tmp) == 0)
    {
    	m_pstCustomDefparam->MotionParam_t_EmailLink = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MotionParam_t_EmailLink_E, index));
		index++;
    }

	pSrc = "MainStreamParam_t_Fps=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_Fps = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_Fps_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_VideoType=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_VideoType= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_VideoType_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_BitrateType=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_BitrateType= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_BitrateType_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_Bitrate=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_Bitrate = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_Bitrate_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_CustomBitrate=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_CustomBitrate = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_CustomBitrate_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_ProfileLevel=";
	if(ParseFunction(buffer,pSrc,tmp) == 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_ProfileLevel = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_ProfileLevel_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_VideoQuality=";
	if(ParseFunction(buffer,pSrc,tmp) == 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_VideoQuality = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_VideoQuality_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_IFrameInterval=";
	if(ParseFunction(buffer,pSrc,tmp) == 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_IFrameInterval = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_IFrameInterval_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_Resolution=";
	if(ParseFunction(buffer,pSrc,tmp) == 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_Resolution = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_Resolution_E, index));
		index++;
	}

	pSrc = "MainStreamParam_t_AudioSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MainStreamParam_t_AudioSwitch= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_AudioSwitch_E, index));
		index++;
    }

	pSrc = "MainStreamParam_t_BitrateMode=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->MainStreamParam_t_BitrateMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MainStreamParam_t_BitrateMode_E, index));
		index++;
	}

	pSrc = "MobileStreamParam_t_BitrateMode=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->MobileStreamParam_t_BitrateMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_BitrateMode_E, index));
		index++;
	}

	pSrc = "AlarmStreamParam_t_VideoType=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->AlarmStreamParam_t_VideoType = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AlarmStreamParam_t_VideoType_E, index));
		index++;
	}

	pSrc = "AlarmStreamParam_t_Fps=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->AlarmStreamParam_t_Fps = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AlarmStreamParam_t_Fps_E, index));
		index++;
	}

	pSrc = "AlarmStreamParam_t_BitrateType=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->AlarmStreamParam_t_BitrateType = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AlarmStreamParam_t_BitrateType_E, index));
		index++;
	}

	pSrc = "AlarmStreamParam_t_ProfileLevel=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->AlarmStreamParam_t_ProfileLevel = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AlarmStreamParam_t_ProfileLevel_E, index));
		index++;
	}

	pSrc = "AlarmStreamParam_t_Bitrate=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->AlarmStreamParam_t_Bitrate = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AlarmStreamParam_t_Bitrate_E, index));
		index++;
	}
	
	pSrc = "AlarmStreamParam_t_CustomBitrate=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->AlarmStreamParam_t_CustomBitrate = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AlarmStreamParam_t_CustomBitrate_E, index));
		index++;
	}	

	pSrc = "AlarmStreamParam_t_VideoQuality=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->AlarmStreamParam_t_VideoQuality = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AlarmStreamParam_t_VideoQuality_E, index));
		index++;
	}

	pSrc = "AlarmStreamParam_t_AudioSwitch=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->AlarmStreamParam_t_AudioSwitch = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(AlarmStreamParam_t_AudioSwitch_E, index));
		index++;
	}

	pSrc = "MobileStreamParam_t_Resolution=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		m_pstCustomDefparam->MobileStreamParam_t_Resolution= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_Resolution_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_Fps=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		m_pstCustomDefparam->MobileStreamParam_t_Fps= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_Fps_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_VideoType=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_VideoType= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_VideoType_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_VideoSwtich=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_VideoSwtich= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_VideoSwtich_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_BitrateType=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_BitrateType= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_BitrateType_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_Bitrate=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_Bitrate = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_Bitrate_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_ProfileLevel=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_ProfileLevel = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_ProfileLevel_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_IFrameInterval=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_IFrameInterval = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_IFrameInterval_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_CustomBitrate=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_CustomBitrate= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_CustomBitrate_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_VideoQuality=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_VideoQuality = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_VideoQuality_E, index));
		index++;
    }

	pSrc = "MobileStreamParam_t_AudioSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->MobileStreamParam_t_AudioSwitch = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(MobileStreamParam_t_AudioSwitch_E, index));
		index++;
    }

	pSrc = "SubStreamParam_t_Resolution=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		m_pstCustomDefparam->SubStreamParam_t_Resolution= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_Resolution_E, index));
		index++;
    }

	pSrc = "SubStreamParam_t_Fps=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->SubStreamParam_t_Fps = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_Fps_E, index));
		index++;
    }

	pSrc = "SubStreamParam_t_VideoType=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->SubStreamParam_t_VideoType= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_VideoType_E, index));
		index++;
	}

	pSrc = "SubStreamParam_t_BitrateType=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->SubStreamParam_t_BitrateType= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_BitrateType_E, index));
		index++;
	}

	pSrc = "SubStreamParam_t_Bitrate=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->SubStreamParam_t_Bitrate = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_Bitrate_E, index));
		index++;
	}

	pSrc = "SubStreamParam_t_ProfileLevel=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->SubStreamParam_t_ProfileLevel = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_ProfileLevel_E, index));
		index++;
	}

	pSrc = "SubStreamParam_t_IFrameInterval=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->SubStreamParam_t_IFrameInterval = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_IFrameInterval_E, index));
		index++;
	}

	pSrc = "SubStreamParam_t_CustomBitrate=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->SubStreamParam_t_CustomBitrate = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_CustomBitrate_E, index));
		index++;
    }

	pSrc = "SubStreamParam_t_VideoQuality=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->SubStreamParam_t_VideoQuality = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_VideoQuality_E, index));
		index++;
    }

	pSrc = "SubStreamParam_t_AudioSwitch=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->SubStreamParam_t_AudioSwitch= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SubStreamParam_t_AudioSwitch_E, index));
		index++;
	}
	
	pSrc = "SysGeneralParam_t_VideoFormat=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->SysGeneralParam_t_VideoFormat= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SysGeneralParam_t_VideoFormat_E, index));
		index++;
    }

	pSrc = "SysGeneralParam_t_DateMode=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->SysGeneralParam_t_DateMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SysGeneralParam_t_DateMode_E, index));
		index++;
    }

	pSrc = "SysGeneralParam_t_TimeMode=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->SysGeneralParam_t_TimeMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SysGeneralParam_t_TimeMode_E, index));
		index++;
    }

	pSrc = "SysGeneralParam_t_P2PSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->SysGeneralParam_t_P2PSwitch = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SysGeneralParam_t_P2PSwitch_E, index));
		index++;
    }

	pSrc = "SysGeneralParam_t_AutoMaintainSwitch=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->SysGeneralParam_t_AutoMaintainSwitch = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(SysGeneralParam_t_AutoMaintainSwitch_E, index));
		index++;
	}

	pSrc = "OSDParam_t_OSDSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->OSDParam_t_OSDSwitch= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(OSDParam_t_OSDSwitch_E, index));
		index++;
    }

	pSrc = "OSDParam_t_OSDTimeSwitch=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->OSDParam_t_OSDTimeSwitch= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(OSDParam_t_OSDTimeSwitch_E, index));
		index++;
    }

	pSrc = "OSDParam_t_Content=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		rs_memcpy_s(m_pstCustomDefparam->OSDParam_t_Content, sizeof(m_pstCustomDefparam->OSDParam_t_Content), tmp, sizeof(m_pstCustomDefparam->OSDParam_t_Content));
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(OSDParam_t_Content_E, index));
		index++;
	}

	pSrc = "ODParam_t_ODSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->ODParam_t_ODSwitch = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(ODParam_t_ODSwitch_E, index));
		index++;
    }

	pSrc ="NetGeneralParam_t_NetworkMode=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
	    m_pstCustomDefparam->NetGeneralParam_t_NetworkMode = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NetGeneralParam_t_NetworkMode_E, index));
		index++;
	}

    pSrc ="NetGeneralParam_t_ClientPort=";
   	if(ParseFunction(buffer, pSrc, tmp)== 0)
   	{
		m_pstCustomDefparam->NetGeneralParam_t_ClientPort= atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NetGeneralParam_t_ClientPort_E, index));
		index++;
   	}

	pSrc = "NetGeneralParam_t_IPAddr=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	IpSeparateFuction(m_pstCustomDefparam->NetGeneralParam_t_IPAddr,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NetGeneralParam_t_IPAddr_E, index));
		index++;
    }

	pSrc = "NetGeneralParam_t_Netmask=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		IpSeparateFuction(m_pstCustomDefparam->NetGeneralParam_t_Netmask,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NetGeneralParam_t_Netmask_E, index));
		index++;
		
	}

	pSrc = "NetGeneralParam_t_Gateway=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		IpSeparateFuction(m_pstCustomDefparam->NetGeneralParam_t_Gateway,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NetGeneralParam_t_Gateway_E, index));
		index++;
	}

	pSrc = "NetGeneralParam_t_DNS1=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		IpSeparateFuction(m_pstCustomDefparam->NetGeneralParam_t_DNS1,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NetGeneralParam_t_DNS1_E, index));
		index++;
	}

	pSrc = "NetGeneralParam_t_DNS2=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		IpSeparateFuction(m_pstCustomDefparam->NetGeneralParam_t_DNS2,tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NetGeneralParam_t_DNS2_E, index));
		index++;
	}

	pSrc = "NetGeneralParam_t_UPNP=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->NetGeneralParam_t_UPNP = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NetGeneralParam_t_UPNP_E, index));
		index++;
    }

	pSrc = "NtpParam_t_Switch=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->NtpParam_t_Switch = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NtpParam_t_Switch_E, index));
		index++;
	}

	pSrc = "NtpParam_t_Server=";
	if(ParseFunction(buffer, pSrc, tmp)== 0)
	{
		m_pstCustomDefparam->NtpParam_t_Server = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NtpParam_t_Server_E, index));
		index++;
	}

	pSrc = "NtpParam_t_Port=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->NtpParam_t_Port = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NtpParam_t_Port_E, index));
		index++;
    }

	pSrc = "NtpParam_t_SyncPeriod=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->NtpParam_t_SyncPeriod = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NtpParam_t_SyncPeriod_E, index));
		index++;
    }

	pSrc = "NtpParam_t_TimeZone=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
    	m_pstCustomDefparam->NtpParam_t_TimeZone = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(NtpParam_t_TimeZone_E, index));
		index++;
    }

	pSrc = "UserParam_t_UserName=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		rs_memcpy_s(m_pstCustomDefparam->UserParam_t_UserName, sizeof(m_pstCustomDefparam->UserParam_t_UserName), tmp, sizeof(m_pstCustomDefparam->UserParam_t_UserName));
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(UserParam_t_UserName_E, index));
		index++;
    }

	int firstlogin = -1;
	pSrc = "UserParam_t_Password=";
	firstlogin = ParseFunction(buffer, pSrc, tmp);	
    if(firstlogin == 0)
    {
		rs_memcpy_s(m_pstCustomDefparam->UserParam_t_Password, sizeof(m_pstCustomDefparam->UserParam_t_Password), tmp, sizeof(m_pstCustomDefparam->UserParam_t_Password));
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(UserParam_t_Password_E, index));
		index++;
    }
	else
	{
		rs_memcpy_s(m_pstCustomDefparam->UserParam_t_Password, sizeof(m_pstCustomDefparam->UserParam_t_Password), USER_CONFIG, sizeof(USER_CONFIG));
	}

	pSrc = "UserParam_t_FirstLogin=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		m_pstCustomDefparam->UserParam_t_FirstLogin = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(UserParam_t_FirstLogin_E, index));
		index++;
    }
	else
	{
		if(firstlogin == 0)
		{
			m_pstCustomDefparam->UserParam_t_FirstLogin = 0;
		}
		else
		{
			m_pstCustomDefparam->UserParam_t_FirstLogin = 1;
		}
	}
	pSrc = "UserParam_t_SuperPwd=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		m_pstCustomDefparam->UserParam_t_SuperPwd = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(UserParam_t_SuperPwd_E, index));
		index++;
    }
	
	pSrc = "PreviewCtrl_t_IntCrossSwitch=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		m_pstCustomDefparam->PreviewCtrl_t_IntCrossSwitch = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(PreviewCtrl_t_IntCrossSwitch_E, index));
		index++;
    }

	pSrc = "IOParam_t_IoAlarmSet=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
		m_pstCustomDefparam->IOParam_t_IoAlarmSet = atoi(tmp);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(IOParam_t_IoAlarmSet_E, index));
		index++;
    }

    pSrc = "FactoryConfigMask=";
    if(ParseFunction(buffer, pSrc, tmp)== 0)
    {
        m_pstCustomDefparam->FactoryConfigMask = strtoull(tmp, NULL, 16);
		_CustomPmMap.insert(std::pair<CustomDefParam_E, unsigned int>(FactoryConfigMask_E, index));
		index++;
    }
    else
    {
        m_pstCustomDefparam->FactoryConfigMask = 0x7042C07;
    }
    m_isParsed = true;

	free(buffer);
	buffer = NULL;
   	close(configFd);
   	return;	
}

