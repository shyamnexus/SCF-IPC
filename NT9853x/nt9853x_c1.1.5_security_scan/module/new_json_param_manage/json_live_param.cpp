#include "json_live_param.h"
#include "json_param_manage.h"
#include "json_param_class.h"
#include "pub_media.h"

namespace IpcSysJsonPara
{
	/********************LiveGeneralParam_Data start ********************/  
    LiveGeneralParam_Data::LiveGeneralParam_Data():JsonparamBase(TYPE_LIVE_GENERAL)     
    {
        rs_memset_s(&_LiveGeneralPm, sizeof(_LiveGeneralPm), 0, sizeof(_LiveGeneralPm));
    } 
    bool LiveGeneralParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
           int itmpChn = -1;
           for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
           {
               hl::json::Value &tMainVal = sysIt->value[j];
               Getdata4json_int("ch", tMainVal, itmpChn);
               if(itmpChn == 0)
               {  
                   Getdata4json_int("ShowActionSwitch", tMainVal, _LiveGeneralPm.ShowActionSwitch);
                   Getdata4json_int("LiveStreamChoice", tMainVal, _LiveGeneralPm.LiveStreamChoice);
                   break;
               }
           }
           
           if(itmpChn == -1)
           {
               DEBUG("Has not member(%s)...", tTypeName.c_str());
               return false;
           }
           return true;
        }
        else
        {
           DEBUG("Has not member(%s)...", tTypeName.c_str());
           return false;
        }
        return true;

    }  
    bool LiveGeneralParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);

        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("ShowActionSwitch", _LiveGeneralPm.ShowActionSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("LiveStreamChoice", _LiveGeneralPm.LiveStreamChoice, jsonDoc.GetAllocator());
        
        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;

    }
    bool LiveGeneralParam_Data::SetDefaultParam()
    {
		rs_memset_s(&_LiveGeneralPm, sizeof(_LiveGeneralPm), 0, sizeof(_LiveGeneralPm));
		 
		IpcSysJsonPara::MainStreamParam_t stMainStreamParam[MAX_CHN_NUM];
		IpcSysJsonPara::SubStreamParam_t stSubStreamParam[MAX_CHN_NUM];
		IpcSysJsonPara::MobileStreamParam_t stMobileStream[MAX_CHN_NUM];
				
		IpcJParmManage::Instance().GetParameterWithoutLock(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
		IpcJParmManage::Instance().GetParameterWithoutLock(IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
		IpcJParmManage::Instance().GetParameterWithoutLock(IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStream); 
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			for (RS_U8 k = 0; k < sizeof(stMainStreamParam[i].RoiParam) / sizeof(stMainStreamParam[i].RoiParam[0]); k++)
			{
				stMainStreamParam[i].RoiParam[k].RoiIndex = 0;
				stMainStreamParam[i].RoiParam[k].RoiSwitch = 0;
				stMainStreamParam[i].RoiParam[k].IsAbsQp = 0;

				
				stMainStreamParam[i].RoiParam[k].ROILevel = 1;
				stMainStreamParam[i].RoiParam[k].ROIBgFrameRate = stMainStreamParam[i].Fps - 1;
				
				stMainStreamParam[i].RoiParam[k].Rect.X = 0;
				stMainStreamParam[i].RoiParam[k].Rect.Y = 0;
				stMainStreamParam[i].RoiParam[k].Rect.Width = 0;
				stMainStreamParam[i].RoiParam[k].Rect.Height = 0;
			}
			for (RS_U8 k = 0; k < sizeof(stMobileStream[i].RoiParam) / sizeof(stMobileStream[i].RoiParam[0]); k++)
			{
				stMobileStream[i].RoiParam[k].RoiIndex = 0;
				stMobileStream[i].RoiParam[k].RoiSwitch = 0;
				stMobileStream[i].RoiParam[k].IsAbsQp = 0;

				
				stMobileStream[i].RoiParam[k].ROILevel = 1;
				stMobileStream[i].RoiParam[k].ROIBgFrameRate = stMobileStream[i].Fps - 1;
				
				stMobileStream[i].RoiParam[k].Rect.X = 0;
				stMobileStream[i].RoiParam[k].Rect.Y = 0;
				stMobileStream[i].RoiParam[k].Rect.Width = 0;
				stMobileStream[i].RoiParam[k].Rect.Height = 0;
			}
			for (RS_U8 k = 0; k < sizeof(stSubStreamParam[i].RoiParam) / sizeof(stSubStreamParam[i].RoiParam[0]); k++)
			{
				stSubStreamParam[i].RoiParam[k].RoiIndex = 0;
				stSubStreamParam[i].RoiParam[k].RoiSwitch = 0;
				stSubStreamParam[i].RoiParam[k].IsAbsQp = 0;

				
				stSubStreamParam[i].RoiParam[k].ROILevel = 1;
				stSubStreamParam[i].RoiParam[k].ROIBgFrameRate = stSubStreamParam[i].Fps - 1;
				
				stSubStreamParam[i].RoiParam[k].Rect.X = 0;
				stSubStreamParam[i].RoiParam[k].Rect.Y = 0;
				stSubStreamParam[i].RoiParam[k].Rect.Width = 0;
				stSubStreamParam[i].RoiParam[k].Rect.Height = 0;
			}
		}
		_LiveGeneralPm.LiveStreamChoice = 0;
		_LiveGeneralPm.ShowActionSwitch = 1;
		IpcJParmManage::Instance().SetParameterWithoutLock(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
		IpcJParmManage::Instance().SetParameterWithoutLock(IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
		IpcJParmManage::Instance().SetParameterWithoutLock(IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStream);
        return true;
    }
    bool LiveGeneralParam_Data::ValidateParam()
    {
        return true;
    }    
    void LiveGeneralParam_Data::GetParamStructData(void *param)
    {
		rs_memcpy_s(param, sizeof(_LiveGeneralPm), &_LiveGeneralPm, sizeof(_LiveGeneralPm));
    }
    void LiveGeneralParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
		rs_memcpy_s(&_LiveGeneralPm, sizeof(_LiveGeneralPm), param, sizeof(_LiveGeneralPm));
    }
    void *LiveGeneralParam_Data::GetParamStructPtr()
    {
        return (void*)&_LiveGeneralPm;
    }
/******************LiveGeneralParam_Data end *****************/  
  
/********************OSDParam_Data Start ********************/
	LiveOSDParam_Data::LiveOSDParam_Data():JsonparamBase(TYPE_LIVE_OSD) 	  
	{
		rs_memset_s(_LiveOsdPm, sizeof(_LiveOsdPm), 0, sizeof(_LiveOsdPm));
	}
	bool LiveOSDParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);

				auto pvalIt = tMainVal.FindMember("LiveOsdPm");
				if(pvalIt != tMainVal.MemberEnd() && pvalIt->value.IsArray())
				{
					int posdnum =-1;
					for (unsigned int i = 0; i < pvalIt->value.Size(); ++i)
					{	
						hl::json::Value &tSubVal = pvalIt->value[i];
						
						Getdata4json_int("OsdNum", tSubVal, posdnum);
						if(posdnum >= 0 && posdnum < MAX_OSD_NUM)
						{
							Getdata4json_int("OSDSwitch", tSubVal, _LiveOsdPm[itmpChn][posdnum].OSDSwitch);
							Getdata4json_int("OSDType", tSubVal, _LiveOsdPm[itmpChn][posdnum].OSDType);
							Getdata4json_int("Alpha", tSubVal, _LiveOsdPm[itmpChn][posdnum].Alpha);
							Getdata4json_int("ShowCarNumFlag", tSubVal, _LiveOsdPm[itmpChn][posdnum].ShowCarNumFlag);
							Getdata4json_int("ShowSpeedFlag", tSubVal, _LiveOsdPm[itmpChn][posdnum].ShowSpeedFlag);
							Getdata4json_int("OSDInvertSwitch", tSubVal, _LiveOsdPm[itmpChn][posdnum].OSDInvertSwitch);
							Getdata4json_charstring("Content", tSubVal, _LiveOsdPm[itmpChn][posdnum].Content, sizeof(_LiveOsdPm[itmpChn][posdnum].Content));
							GetvalueData4json_Rect("Rect", tSubVal, jsonDoc,&_LiveOsdPm[itmpChn][posdnum].Rect);		
							Getdata4json_int("OSDEdge", tSubVal, _LiveOsdPm[itmpChn][posdnum].OSDEdge);
						}
					}
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		return true;
	}	 
	
	bool LiveOSDParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)   
	{
		jsonVal.SetArray();
		for(int i = 0;i < MAX_CHN_NUM; ++i)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", i, jsonDoc.GetAllocator());
			
			hl::json::Value tarrayVal(hl::json::kArrayType);   
			for(int j = 0; j < MAX_OSD_NUM; ++j)
			{
				hl::json::Value tarrayobjVal(hl::json::kObjectType);
				tarrayobjVal.AddMember("OsdNum", j, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("OSDSwitch", _LiveOsdPm[i][j].OSDSwitch, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("OSDType", _LiveOsdPm[i][j].OSDType, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("Alpha", _LiveOsdPm[i][j].Alpha, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("ShowCarNumFlag", _LiveOsdPm[i][j].ShowCarNumFlag, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("ShowSpeedFlag", _LiveOsdPm[i][j].ShowSpeedFlag, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("OSDInvertSwitch", _LiveOsdPm[i][j].OSDInvertSwitch, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("OSDEdge", _LiveOsdPm[i][j].OSDEdge, jsonDoc.GetAllocator());
				Add2stringMember("Content", tarrayobjVal, jsonDoc, (char *)_LiveOsdPm[i][j].Content);
				AddvalueData2json_Rect("Rect", tarrayobjVal, jsonDoc, &_LiveOsdPm[i][j].Rect);

				tarrayVal.PushBack(tarrayobjVal, jsonDoc.GetAllocator());
			}
			tobjVal.AddMember("LiveOsdPm", tarrayVal, jsonDoc.GetAllocator());
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		return true;
	}	
	
	bool LiveOSDParam_Data::SetDefaultParam()		 
	{
		rs_memset_s(_LiveOsdPm, sizeof(_LiveOsdPm), 0, sizeof(_LiveOsdPm));
		for (RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if(_LiveOsdPm[chn])
			{
				for (RS_U8 i = 0; i < MAX_OSD_NUM; i++)
				{
                #ifdef SUPPORT_MULITEDITABLE_OSD
                    if (i == OSD_CHN_NAME || i == OSD_CHN_NAME1 || i == OSD_CHN_NAME2 || i == OSD_CHN_PLATE)
                #else
                    if (i == OSD_CHN_NAME)
                #endif
                    {
                        if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE ||
                            IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE)
                        {
                            _LiveOsdPm[chn][i].OSDSwitch = SWITCH_ON;
                            _LiveOsdPm[chn][i].Rect.X = 220;
                            _LiveOsdPm[chn][i].Rect.Y = 50;
                        }
                        else
                        {
                            _LiveOsdPm[chn][i].OSDSwitch = SWITCH_ON;
                        #ifdef SUPPORT_MULITEDITABLE_OSD
                            _LiveOsdPm[chn][i].Rect.X = 50;
                            _LiveOsdPm[chn][i].Rect.Y = 50 * ((i == OSD_CHN_PLATE) ? (i - 1) : i) + 50;
                        #else
                            _LiveOsdPm[chn][i].Rect.X = 290;
                            _LiveOsdPm[chn][i].Rect.Y = 0;
                        #endif
                        }
                        _LiveOsdPm[chn][i].OSDType = i;
                        _LiveOsdPm[chn][i].Alpha = 64;
                        _LiveOsdPm[chn][i].Rect.Width = 0;
                        _LiveOsdPm[chn][i].Rect.Height = 0;
                        _LiveOsdPm[chn][i].ShowCarNumFlag = SWITCH_OFF;
                        _LiveOsdPm[chn][i].ShowGPSFlag = SWITCH_ON;
                        _LiveOsdPm[chn][i].ShowSpeedFlag = SWITCH_OFF;
                    #ifdef SUPPORT_MULITEDITABLE_OSD
                        rs_sprintf_s(_LiveOsdPm[chn][i].Content, sizeof(_LiveOsdPm[chn][i].Content), "Camera%d", ((i == OSD_CHN_PLATE) ? (i - 2) : (i - 1)));
                    #else
                        rs_memcpy_s(_LiveOsdPm[chn][i].Content, sizeof(_LiveOsdPm[chn][i].Content), "Camera", sizeof("Camera"));
                    #endif
                    }
                    else if (i == OSD_PREVIEW_TIME)
                    {
                        if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE ||
                            IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE)
                        {
                            _LiveOsdPm[chn][i].OSDSwitch = SWITCH_ON;
                            _LiveOsdPm[chn][i].Rect.X = 370;
                            _LiveOsdPm[chn][i].Rect.Y = 50;
                        }
                        else
                        {
                            _LiveOsdPm[chn][i].OSDSwitch = SWITCH_ON;
                            _LiveOsdPm[chn][i].Rect.X = 390;
                            _LiveOsdPm[chn][i].Rect.Y = 0;
                        }
                        _LiveOsdPm[chn][i].OSDType = i;
                        _LiveOsdPm[chn][i].Alpha = 64;
                        _LiveOsdPm[chn][i].Rect.Width = 0;
                        _LiveOsdPm[chn][i].Rect.Height = 0;
                        rs_memset_s(_LiveOsdPm[chn][i].Content, sizeof(_LiveOsdPm[chn][i].Content), 0, sizeof(_LiveOsdPm[chn][i].Content));
                    }
                    else if (i == OSD_CHN_PIC)
                    {
                        const IpcSysJsonPara::SysGeneralParam_t *pstGeneral = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
                        _LiveOsdPm[chn][i].OSDSwitch = pstGeneral->WatermarkSwitch;
                        _LiveOsdPm[chn][i].OSDType = i;
                        _LiveOsdPm[chn][i].Rect.X = 683;
                        _LiveOsdPm[chn][i].Rect.Y = 0;
                    }
                    else if (i == OSD_CHN_ALARM)
                    {
                        _LiveOsdPm[chn][i].OSDSwitch = SWITCH_OFF;
                        _LiveOsdPm[chn][i].OSDType = i;
                        _LiveOsdPm[chn][i].Rect.X = 0;
                        _LiveOsdPm[chn][i].Rect.Y = 50;
                    }
                    else if (i == OSD_CHN_GPS)
                    {
                        _LiveOsdPm[chn][i].OSDSwitch = SWITCH_ON;
                        _LiveOsdPm[chn][i].OSDType = i;
                        _LiveOsdPm[chn][i].Rect.X = 30;
                        _LiveOsdPm[chn][i].Rect.Y = 500;
                    }
                    else
                    {
                        _LiveOsdPm[chn][i].OSDSwitch = SWITCH_OFF;
                        _LiveOsdPm[chn][i].OSDType = i;
                        _LiveOsdPm[chn][i].Alpha = 128;
                        _LiveOsdPm[chn][i].Rect.X = 0;
                        _LiveOsdPm[chn][i].Rect.Y = 0;
                        _LiveOsdPm[chn][i].Rect.Width = 0;
                        _LiveOsdPm[chn][i].Rect.Height = 0;
                        rs_memset_s(_LiveOsdPm[chn][i].Content, sizeof(_LiveOsdPm[chn][i].Content), 0, sizeof(_LiveOsdPm[chn][i].Content));
                    }
					if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable == RS_FALSE)
					{
						_LiveOsdPm[chn][i].OSDInvertSwitch = SWITCH_ON;
					}
					else
					{
						_LiveOsdPm[chn][i].OSDInvertSwitch = SWITCH_OFF;
					}
				}
			}
			else
			{
				return false;
			}
		}
		return true;
	}
	
	bool LiveOSDParam_Data::SetDefaultParam(unsigned char chn)		 
	{
		for (RS_U8 ch = 0; ch < MAX_CHN_NUM; ch++)
		{
			if(ch != chn)
			{
				continue;
			}
			if(_LiveOsdPm[ch])
			{
				rs_memset_s(_LiveOsdPm[ch], sizeof(_LiveOsdPm[ch]), 0, sizeof(_LiveOsdPm[ch]));
				for (RS_U8 i = 0; i < MAX_OSD_NUM; i++)
				{
                #ifdef SUPPORT_MULITEDITABLE_OSD
                    if (i == OSD_CHN_NAME || i == OSD_CHN_NAME1 || i == OSD_CHN_NAME2 || i == OSD_CHN_PLATE)
                #else
                    if (i == OSD_CHN_NAME)
                #endif
                    {
                        if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE || IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE)
                        {
                            _LiveOsdPm[ch][i].OSDSwitch = SWITCH_ON;
                            _LiveOsdPm[ch][i].Rect.X = 220;
                            _LiveOsdPm[ch][i].Rect.Y = 50;
                        }
                        else
                        {
                            _LiveOsdPm[ch][i].OSDSwitch = SWITCH_ON;
                        #ifdef SUPPORT_MULITEDITABLE_OSD
                            _LiveOsdPm[ch][i].Rect.X = 50;
                            _LiveOsdPm[ch][i].Rect.Y = 50 * ((i == OSD_CHN_PLATE) ? (i - 1) : i) + 50;
                        #else
                            _LiveOsdPm[ch][i].Rect.X = 290;
                            _LiveOsdPm[ch][i].Rect.Y = 0;
                        #endif
                        }
                        _LiveOsdPm[ch][i].OSDType = i;
                        _LiveOsdPm[ch][i].Alpha = 64;
                        _LiveOsdPm[ch][i].Rect.Width = 0;
                        _LiveOsdPm[ch][i].Rect.Height = 0;
                        _LiveOsdPm[ch][i].ShowCarNumFlag = SWITCH_OFF;
                        _LiveOsdPm[ch][i].ShowGPSFlag = SWITCH_ON;
                        _LiveOsdPm[ch][i].ShowSpeedFlag = SWITCH_OFF;
                    #ifdef SUPPORT_MULITEDITABLE_OSD
                        rs_sprintf_s(_LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content), "Camera%d", ((i == OSD_CHN_PLATE) ? (i - 2) : (i - 1)));
                    #else
                        rs_memcpy_s(_LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content), "Camera", sizeof("Camera"));
                    #endif
                    }
                    else if (i == OSD_PREVIEW_TIME)
                    {
                        if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE || IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE)
                        {
                            _LiveOsdPm[ch][i].OSDSwitch = SWITCH_ON;
                            _LiveOsdPm[ch][i].Rect.X = 370;
                            _LiveOsdPm[ch][i].Rect.Y = 50;
                        }
                        else
                        {
                            _LiveOsdPm[ch][i].OSDSwitch = SWITCH_ON;
                            _LiveOsdPm[ch][i].Rect.X = 390;
                            _LiveOsdPm[ch][i].Rect.Y = 0;
                        }
                        _LiveOsdPm[ch][i].OSDType = i;
                        _LiveOsdPm[ch][i].Alpha = 64;
                        _LiveOsdPm[ch][i].Rect.Width = 0;
                        _LiveOsdPm[ch][i].Rect.Height = 0;
                        rs_memset_s(_LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content), 0, sizeof(_LiveOsdPm[ch][i].Content));
                    }
                    else if (i == OSD_CHN_PIC)
                    {
                        const IpcSysJsonPara::SysGeneralParam_t *pstGeneral = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
                        _LiveOsdPm[ch][i].OSDSwitch = pstGeneral->WatermarkSwitch;
                        _LiveOsdPm[ch][i].OSDType = i;
                        _LiveOsdPm[ch][i].Rect.X = 683;
                        _LiveOsdPm[ch][i].Rect.Y = 0;
                    }
                    else if (i == OSD_CHN_ALARM)
                    {
                        _LiveOsdPm[ch][i].OSDSwitch = SWITCH_OFF;
                        _LiveOsdPm[ch][i].OSDType = i;
                        _LiveOsdPm[ch][i].Rect.X = 0;
                        _LiveOsdPm[ch][i].Rect.Y = 50;
                    }
                    else if (i == OSD_CHN_GPS)
                    {
                        _LiveOsdPm[ch][i].OSDSwitch = SWITCH_ON;
                        _LiveOsdPm[ch][i].OSDType = i;
                        _LiveOsdPm[ch][i].Rect.X = 30;
                        _LiveOsdPm[ch][i].Rect.Y = 500;
                    }
                    else
                    {
                        _LiveOsdPm[ch][i].OSDSwitch = SWITCH_OFF;
                        _LiveOsdPm[ch][i].OSDType = i;
                        _LiveOsdPm[ch][i].Alpha = 128;
                        _LiveOsdPm[ch][i].Rect.X = 0;
                        _LiveOsdPm[ch][i].Rect.Y = 0;
                        _LiveOsdPm[ch][i].Rect.Width = 0;
                        _LiveOsdPm[ch][i].Rect.Height = 0;
                        rs_memset_s(_LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content), 0, sizeof(_LiveOsdPm[ch][i].Content));
                    }

					
					if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable == RS_FALSE)
					{
						_LiveOsdPm[ch][i].OSDInvertSwitch = SWITCH_ON;
					}
					else
					{
						_LiveOsdPm[ch][i].OSDInvertSwitch = SWITCH_OFF;
					}
				}
			}
			else
			{
				return false;
			}
		}
		return true;
	}
	
	bool LiveOSDParam_Data::ValidateParam() 	   
	{
		for (RS_U8 ch = 0; ch < MAX_CHN_NUM; ch++)
		{
			if(_LiveOsdPm[ch])
			{
				for (RS_U8 i = 0; i < MAX_OSD_NUM; i++)
				{
					if(_LiveOsdPm[ch][i].OSDSwitch >= SWITCH_INVALID)
					{
						_LiveOsdPm[ch][i].OSDSwitch = SWITCH_ON;
					}
					if(_LiveOsdPm[ch][i].OSDInvertSwitch >= SWITCH_INVALID)
					{
						_LiveOsdPm[ch][i].OSDInvertSwitch = SWITCH_ON;
					}
					if(strlen(_LiveOsdPm[ch][i].Content) > sizeof(_LiveOsdPm[ch][i].Content))
					{
						rs_memcpy_s(_LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content), _LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content));
					}
					if(_LiveOsdPm[ch][i].Rect.X > 704)
					{
						_LiveOsdPm[ch][i].Rect.X = 100;
					}
					if(_LiveOsdPm[ch][i].Rect.Y > 576)
					{
						_LiveOsdPm[ch][i].Rect.Y = (i+1)*20;
					}
				}
			}
			else
			{
				return false;
			}
		}
		return true;
	}
	void LiveOSDParam_Data::GetParamStructData(void *param) 	   
	{
		rs_memcpy_s(param, sizeof(_LiveOsdPm), _LiveOsdPm, sizeof(_LiveOsdPm));

	}
	void LiveOSDParam_Data::SetParamStructData(void *param, unsigned char bit) 
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_LiveOsdPm[i], sizeof(_LiveOsdPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_LiveOsdPm, sizeof(_LiveOsdPm), param, sizeof(_LiveOsdPm));
		}
	}
	void* LiveOSDParam_Data::GetParamStructPtr()  
	{
		return (void*)_LiveOsdPm;
	}

	bool LiveOSDParam_Data::GetParamDataIsArray()
	{
		return true;
	}
	void* LiveOSDParam_Data::NewParamStructPtr()
	{
		void *retval = NULL;

		OSDParam_t (*pa)[MAX_OSD_NUM] = new OSDParam_t[MAX_CHN_NUM][MAX_OSD_NUM];
		rs_memcpy_s(pa, sizeof(_LiveOsdPm), _LiveOsdPm, sizeof(_LiveOsdPm));
		
		retval = (void *)pa;
		return retval;
	}	

	
	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool LiveOSDParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		const FuncSwitch_t* pstFuncSwitch = IpcJParmManage::Instance().getFuncSwitch();
		const KeyParam_t* pstKey = IpcJParmManage::Instance().GetStructPtr<KeyParam_t>(TYPE_KEY);

		for(RS_U8 ch = 0; ch < MAX_CHN_NUM; ch++)
		{
			if(!CHK_BIT_BYTE(&chn, ch))
			{
				continue;
			}
			for(RS_U8 i = 0; i < MAX_OSD_NUM; i++)
			{
                if(i == OSD_CHN_NAME)
                {
                    if(CustomConfig::Instance()->chkCustomparamMap(OSDParam_t_OSDSwitch_E))	
                        _LiveOsdPm[ch][i].OSDSwitch = pstCustomDefparam->OSDParam_t_OSDSwitch;
                    _LiveOsdPm[ch][i].OSDType = i;
                    _LiveOsdPm[ch][i].Alpha = 64;
                    if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE || IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE)
                    {
                        _LiveOsdPm[ch][i].Rect.X = 220;
                        _LiveOsdPm[ch][i].Rect.Y = 50;
                    }
                    else
                    {
                    #ifdef SUPPORT_MULITEDITABLE_OSD
                        _LiveOsdPm[ch][i].Rect.X = 50;
                        _LiveOsdPm[ch][i].Rect.Y = 50 * ((i == OSD_CHN_PLATE) ? (i - 1) : i) + 50;
                    #else
                        _LiveOsdPm[ch][i].Rect.X = 290;
                        _LiveOsdPm[ch][i].Rect.Y = 0;
                    #endif
                    }

                    
                    _LiveOsdPm[ch][i].Rect.Width = 0;
                    _LiveOsdPm[ch][i].Rect.Height = 0;
                    if(CustomConfig::Instance()->chkCustomparamMap(OSDParam_t_Content_E))	
                        rs_memcpy_s(_LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content), pstCustomDefparam->OSDParam_t_Content, \
                            sizeof(pstCustomDefparam->OSDParam_t_Content));
                    
            
                }
                else if(i == OSD_PREVIEW_TIME)
                {
                    if(CustomConfig::Instance()->chkCustomparamMap(OSDParam_t_OSDSwitch_E))	
                        _LiveOsdPm[ch][i].OSDSwitch = pstCustomDefparam->OSDParam_t_OSDSwitch;
                    _LiveOsdPm[ch][i].OSDType = i;
                    _LiveOsdPm[ch][i].Alpha = 64;
                    if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE || IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE)
                    {
                        _LiveOsdPm[ch][i].Rect.X = 370;
                        _LiveOsdPm[ch][i].Rect.Y = 50;
                    }
                    else
                    {
                        _LiveOsdPm[ch][i].Rect.X = 390;
                        _LiveOsdPm[ch][i].Rect.Y = 0;
                    }
                    
                    _LiveOsdPm[ch][i].Rect.Width = 0;
                    _LiveOsdPm[ch][i].Rect.Height = 0;
                    rs_memset_s(_LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content), 0, sizeof(_LiveOsdPm[ch][i].Content));
                }
                else if(i == OSD_CHN_PIC)
                {
                    const IpcSysJsonPara::SysGeneralParam_t* pstSysGenParam =
                        IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
                    _LiveOsdPm[ch][i].OSDSwitch = pstSysGenParam->WatermarkSwitch;
                    _LiveOsdPm[ch][i].OSDType = i;
                    _LiveOsdPm[ch][i].Rect.X = 683;
                    _LiveOsdPm[ch][i].Rect.Y = 0;
                }
                else if (i == OSD_CHN_ALARM)
                {
                    _LiveOsdPm[ch][i].OSDSwitch = SWITCH_OFF;
                    _LiveOsdPm[ch][i].OSDType = i;
                    _LiveOsdPm[ch][i].Rect.X = 0;
                    _LiveOsdPm[ch][i].Rect.Y = 50;
                }
                else if (i == OSD_CHN_GPS)
                {
                    _LiveOsdPm[ch][i].OSDSwitch = SWITCH_ON;
                    _LiveOsdPm[ch][i].OSDType = i;
                    _LiveOsdPm[ch][i].Rect.X = 30;
                    _LiveOsdPm[ch][i].Rect.Y = 500;
                }
                else
                {
                    _LiveOsdPm[ch][i].OSDSwitch = SWITCH_OFF;
                    _LiveOsdPm[ch][i].OSDType = i;
                    _LiveOsdPm[ch][i].Alpha = 128;
                    _LiveOsdPm[ch][i].Rect.X = 0;
                    _LiveOsdPm[ch][i].Rect.Y = 0;
                    _LiveOsdPm[ch][i].Rect.Width = 0;
                    _LiveOsdPm[ch][i].Rect.Height = 0;
                    rs_memset_s(_LiveOsdPm[ch][i].Content, sizeof(_LiveOsdPm[ch][i].Content), 0, sizeof(_LiveOsdPm[ch][i].Content));
                }
			}
		}
		return true;
	}
	bool LiveOSDParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
			
		for(RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			OSDParam_t *pstDataPtr = (OSDParam_t *)_LiveOsdPm[chn];
			for(RS_S32 num = 0; num < MAX_OSD_NUM; num++)
			{
				if(strlen(pstDataPtr[num].Content) >= sizeof(pstDataPtr[num].Content))
				{
					if(CustomConfig::Instance()->chkCustomparamMap(OSDParam_t_Content_E))
						rs_strcpy_s(pstDataPtr[num].Content, sizeof(pstDataPtr[num].Content), pstCustomDefparam->OSDParam_t_Content);
					s8RetValue += -1;
				}
			}
		}

		return (s8RetValue < 0) ? false : true;
	}
	#endif
/**********************OSDParam_Data end*********************/ 

/*********************CoverParam_Data start********************/  
	CoverParam_Data::CoverParam_Data():JsonparamBase(TYPE_LIVE_COVER)	  
	{
		rs_memset_s(_LiveCoverPm, sizeof(_LiveCoverPm), 0, sizeof(_LiveCoverPm));
	}
	
	bool CoverParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{ 
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);

				auto pvalIt = tMainVal.FindMember("LiveCoverPm");
				if(pvalIt != tMainVal.MemberEnd() && pvalIt->value.IsArray())
				{
					int pcovernum =-1;
					for (unsigned int i = 0; i < pvalIt->value.Size(); ++i)
					{	
						hl::json::Value &tSubVal = pvalIt->value[i];
						Getdata4json_int("CoverNum", tSubVal, pcovernum);
 						if(pcovernum >= 0 && pcovernum < MAX_COVER_NUM)
						{
							Getdata4json_int("CoverEnable", tSubVal, _LiveCoverPm[itmpChn][pcovernum].CoverEnable);
							Getdata4json_int("CoverSwitch", tSubVal, _LiveCoverPm[itmpChn][pcovernum].CoverSwitch);
							Getdata4json_int("posh", tSubVal, _LiveCoverPm[itmpChn][pcovernum].posh);
							Getdata4json_int("posv", tSubVal, _LiveCoverPm[itmpChn][pcovernum].posv);
							Getdata4json_int("zoom", tSubVal, _LiveCoverPm[itmpChn][pcovernum].zoom);
							GetvalueData4json_Rect("Rect", tSubVal, jsonDoc, &_LiveCoverPm[itmpChn][pcovernum].Rect);
							Getdata4json_double("BallPosh", tSubVal, _LiveCoverPm[itmpChn][pcovernum].BallPosh);
							Getdata4json_double("BallPosv", tSubVal, _LiveCoverPm[itmpChn][pcovernum].BallPosv);
							Getdata4json_int("BallZoom", tSubVal, _LiveCoverPm[itmpChn][pcovernum].BallZoom);
							GetvalueData4json_Rect("CurrentRect", tSubVal, jsonDoc, &_LiveCoverPm[itmpChn][pcovernum].CurrentRect);
							Getdata4json_int("DisplayFactor", tSubVal, _LiveCoverPm[itmpChn][pcovernum].DisplayFactor);
						}
					}
				}	
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		return true;
	}
	
	bool CoverParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{ 
		jsonVal.SetArray();
		for(int i = 0;i < MAX_CHN_NUM; ++i)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", i, jsonDoc.GetAllocator());
			
			hl::json::Value tarrayVal(hl::json::kArrayType);		
			for(int j = 0; j < MAX_COVER_NUM; ++j)
			{
				hl::json::Value tarrayobjVal(hl::json::kObjectType);
				tarrayobjVal.AddMember("CoverNum", j, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("CoverEnable", _LiveCoverPm[i][j].CoverEnable, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("CoverSwitch", _LiveCoverPm[i][j].CoverSwitch, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("posh", _LiveCoverPm[i][j].posh, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("posv", _LiveCoverPm[i][j].posv, jsonDoc.GetAllocator());
				tarrayobjVal.AddMember("zoom", _LiveCoverPm[i][j].zoom, jsonDoc.GetAllocator());
				AddvalueData2json_Rect("Rect", tarrayobjVal, jsonDoc, &_LiveCoverPm[i][j].Rect); 
				AddDouble2Json("BallPosh", tarrayobjVal, jsonDoc, _LiveCoverPm[i][j].BallPosh);
				AddDouble2Json("BallPosv", tarrayobjVal, jsonDoc, _LiveCoverPm[i][j].BallPosv);
				tarrayobjVal.AddMember("BallZoom", _LiveCoverPm[i][j].BallZoom, jsonDoc.GetAllocator());
				AddvalueData2json_Rect("CurrentRect", tarrayobjVal, jsonDoc, &_LiveCoverPm[i][j].CurrentRect);
				tarrayobjVal.AddMember("DisplayFactor", _LiveCoverPm[i][j].DisplayFactor, jsonDoc.GetAllocator());

				tarrayVal.PushBack(tarrayobjVal, jsonDoc.GetAllocator());
			}
			tobjVal.AddMember("LiveCoverPm", tarrayVal, jsonDoc.GetAllocator());
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		return true;

	}
	bool CoverParam_Data::SetDefaultParam()
	{
		rs_memset_s(_LiveCoverPm, sizeof(_LiveCoverPm), 0, sizeof(_LiveCoverPm));
		for (RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if (_LiveCoverPm[chn])
			{
				for (RS_U8 i = 0; i < MAX_COVER_NUM; i++)
				{
					_LiveCoverPm[chn][i].CoverEnable = SWITCH_OFF;
					_LiveCoverPm[chn][i].CoverSwitch = SWITCH_OFF;
					_LiveCoverPm[chn][i].Rect.Width = 100;
					_LiveCoverPm[chn][i].Rect.Height = 100;
					if(i < 4)
					{
						_LiveCoverPm[chn][i].Rect.X = 160 * i + 60;
						_LiveCoverPm[chn][i].Rect.Y = 100;
					}
					else
					{
						_LiveCoverPm[chn][i].Rect.X = 160 * (i-4) + 60;
						_LiveCoverPm[chn][i].Rect.Y = 250;
					}
					#if __RS_DOME__
						_LiveCoverPm[chn][i].Rect.Width = 0;
						_LiveCoverPm[chn][i].Rect.Height = 0;	
						_LiveCoverPm[chn][i].DisplayFactor = 1;
					#endif
				}
			}
			else
				return false;
		}
		return true;
	}
	bool CoverParam_Data::SetDefaultParam(unsigned char chn)
	{
		
		for (RS_U8 ch = 0; ch < MAX_CHN_NUM; ch++)
		{
			if(ch != chn)
			{
				continue;
			}
			if (_LiveCoverPm[ch])
			{
				rs_memset_s(_LiveCoverPm[ch], sizeof(_LiveCoverPm[ch]), 0, sizeof(_LiveCoverPm[ch]));
				for (RS_U8 i = 0; i < MAX_COVER_NUM; i++)
				{
					_LiveCoverPm[ch][i].CoverEnable = SWITCH_OFF;
					_LiveCoverPm[ch][i].CoverSwitch = SWITCH_OFF;
					_LiveCoverPm[ch][i].Rect.Width = 100;
					_LiveCoverPm[ch][i].Rect.Height = 100;
					if(i < 4)
					{
						_LiveCoverPm[ch][i].Rect.X = 160 * i + 60;
						_LiveCoverPm[ch][i].Rect.Y = 100;
					}
					else
					{
						_LiveCoverPm[ch][i].Rect.X = 160 * (i-4) + 60;
						_LiveCoverPm[ch][i].Rect.Y = 250;
					}
					#if __RS_DOME__
						_LiveCoverPm[ch][i].Rect.Width = 0;
						_LiveCoverPm[ch][i].Rect.Height = 0;	
						_LiveCoverPm[ch][i].DisplayFactor = 1;
					#endif
				}
			}
			else
				return false;
		}
		return true;
	}	 
	bool CoverParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 chn = 0;

		for (RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if (_LiveCoverPm[chn])
			{
				for (RS_U8 i = 0; i < MAX_COVER_NUM; i++)
				{
					if((_LiveCoverPm[chn][i].Rect.Width == 0) || (_LiveCoverPm[chn][i].Rect.Height == 0))
					{
						if(_LiveCoverPm[chn][i].CoverSwitch == SWITCH_ON)
						{
							_LiveCoverPm[chn][i].CoverSwitch = SWITCH_OFF;
							_LiveCoverPm[chn][i].Rect.Width = 100;
							_LiveCoverPm[chn][i].Rect.Height = 100;
							s8RetValue += -1;
						}
					}
					if ((_LiveCoverPm[chn][i].Rect.X + _LiveCoverPm[chn][i].Rect.Width > 704) || \
					(_LiveCoverPm[chn][i].Rect.Y + _LiveCoverPm[chn][i].Rect.Height > 576))
					{
						_LiveCoverPm[chn][i].CoverSwitch = SWITCH_OFF;
						if(i < 4)
						{
							_LiveCoverPm[chn][i].Rect.X = 160 * i + 60;
							_LiveCoverPm[chn][i].Rect.Y = 100;
						}
						else
						{
							_LiveCoverPm[chn][i].Rect.X = 160 * (i-4) + 60;
							_LiveCoverPm[chn][i].Rect.Y = 250;
						}
						#ifndef __RS_DOME__
							_LiveCoverPm[chn][i].Rect.Width = 100;
							_LiveCoverPm[chn][i].Rect.Height = 100;
						#else
							_LiveCoverPm[chn][i].Rect.Width = 0;
							_LiveCoverPm[chn][i].Rect.Height = 0;
						#endif
						s8RetValue += -1;
					}
				}
			}
		}
		return s8RetValue < 0 ? false:true;
	}
	void CoverParam_Data::GetParamStructData(void *param)		 
	{
		rs_memcpy_s(param, sizeof(_LiveCoverPm), _LiveCoverPm, sizeof(_LiveCoverPm));
	}
	void CoverParam_Data::SetParamStructData(void *param, unsigned char bit) 
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_LiveCoverPm[i], sizeof(_LiveCoverPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_LiveCoverPm, sizeof(_LiveCoverPm), param, sizeof(_LiveCoverPm));
		}
	}
	void* CoverParam_Data::GetParamStructPtr()	
	{
		return (void*)_LiveCoverPm;
	}
	
	bool CoverParam_Data::GetParamDataIsArray()
	{
		return true;
	}
	void* CoverParam_Data::NewParamStructPtr()
	{
		void *retval = NULL;

		CoverParam_t (*pa)[MAX_OSD_NUM] = new CoverParam_t[MAX_CHN_NUM][MAX_OSD_NUM];
		rs_memcpy_s(pa, sizeof(_LiveCoverPm), _LiveCoverPm, sizeof(_LiveCoverPm));
		
		retval = (void *)pa;
		return retval;
	}	

/***********************CoverParam_Data end**********************/

/*********************IntManageParam_Data start********************/  
	IntManageParam_Data::IntManageParam_Data():JsonparamBase(TYPE_LIVE_INT_MANAGE)
	{
		rs_memset_s(_LiveIntManagePm, sizeof(_LiveIntManagePm), 0, sizeof(_LiveIntManagePm));
	}
	bool IntManageParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn < MAX_CHN_NUM)
				{	
					Getdata4json_int("FunSwitchDisplay", tMainVal, _LiveIntManagePm[itmpChn].FunSwitchDisplay);
					Getdata4json_int("RecordDisplay", tMainVal, _LiveIntManagePm[itmpChn].RecordDisplay);
					Getdata4json_int("EmailDisplay", tMainVal, _LiveIntManagePm[itmpChn].EmailDisplay);
					Getdata4json_int("AlarmOutDisplay", tMainVal, _LiveIntManagePm[itmpChn].AlarmOutDisplay);
					Getdata4json_int("AlramDisplay", tMainVal, _LiveIntManagePm[itmpChn].AlramDisplay);
					Getdata4json_int("InCountDisplay", tMainVal, _LiveIntManagePm[itmpChn].InCountDisplay);
					Getdata4json_int("OutCountDisplay", tMainVal, _LiveIntManagePm[itmpChn].OutCountDisplay);
					Getdata4json_int("SceneDisplay", tMainVal, _LiveIntManagePm[itmpChn].SceneDisplay);
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		return true;

	}
	bool IntManageParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("FunSwitchDisplay", _LiveIntManagePm[itmpChn].FunSwitchDisplay, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordDisplay", _LiveIntManagePm[itmpChn].RecordDisplay, jsonDoc.GetAllocator());
			tobjVal.AddMember("EmailDisplay", _LiveIntManagePm[itmpChn].EmailDisplay, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutDisplay", _LiveIntManagePm[itmpChn].AlarmOutDisplay, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlramDisplay", _LiveIntManagePm[itmpChn].AlramDisplay, jsonDoc.GetAllocator());
			tobjVal.AddMember("InCountDisplay", _LiveIntManagePm[itmpChn].InCountDisplay, jsonDoc.GetAllocator());
			tobjVal.AddMember("OutCountDisplay", _LiveIntManagePm[itmpChn].OutCountDisplay, jsonDoc.GetAllocator());
			tobjVal.AddMember("SceneDisplay", _LiveIntManagePm[itmpChn].SceneDisplay, jsonDoc.GetAllocator());

			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		
		return true;

	}
	bool IntManageParam_Data::SetDefaultParam()
	{
		rs_memset_s(_LiveIntManagePm, sizeof(_LiveIntManagePm), 0, sizeof(_LiveIntManagePm));
		return true;
	}
	bool IntManageParam_Data::SetDefaultParam(unsigned char chn)
	{
		for(int i = 0; i< MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			rs_memset_s(&_LiveIntManagePm[i], sizeof(_LiveIntManagePm[i]), 0, sizeof(_LiveIntManagePm[i]));
		}
		return true;
	}
	bool IntManageParam_Data::ValidateParam()
	{
		return true;
	}
	void IntManageParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_LiveIntManagePm), _LiveIntManagePm, sizeof(_LiveIntManagePm));
	}
	void IntManageParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_LiveIntManagePm[i], sizeof(_LiveIntManagePm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_LiveIntManagePm, sizeof(_LiveIntManagePm), param, sizeof(_LiveIntManagePm));
		}
	}
	
	void *IntManageParam_Data::GetParamStructPtr()
	{
		return (void*)_LiveIntManagePm;
	}
	
	bool IntManageParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *IntManageParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		IntManageParam_t *pm = new IntManageParam_t[MAX_CHN_NUM];
		tsz = sizeof(IntManageParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _LiveIntManagePm, tsz);

		return (void *)pm;
	}
/***********************IntManageParam_Data end************************/ 

/*************************PreviewCtrl_Data start*************************/	
	PreviewCtrl_Data::PreviewCtrl_Data():JsonparamBase(TYPE_PREVIEW_CTRL)
	{
		rs_memset_s(_LivePreviewCtrlPm, sizeof(_LivePreviewCtrlPm), 0, sizeof(_LivePreviewCtrlPm));
	}
	
	bool PreviewCtrl_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
		   int itmpChn = -1;
		   for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
		   {
			   hl::json::Value &tMainVal = sysIt->value[j];
			   Getdata4json_int("ch", tMainVal, itmpChn);
			   if(itmpChn < MAX_CHN_NUM)
			   {  
				   Getdata4json_int("IntCrossSwitch", tMainVal, _LivePreviewCtrlPm[itmpChn].IntCrossSwitch);
				   Getdata4json_int("FloodLightMode", tMainVal, _LivePreviewCtrlPm[itmpChn].FloodLightMode);  
				   Getdata4json_int("FloodLightValue", tMainVal, _LivePreviewCtrlPm[itmpChn].FloodLightValue);
				   Getdata4json_int("AudioAlarmSwitch", tMainVal, _LivePreviewCtrlPm[itmpChn].AudioAlarmSwitch);
				   Getdata4json_int("FlashLight", tMainVal, _LivePreviewCtrlPm[itmpChn].FlashLight);
				   Getdata4json_int("FlashFrequency", tMainVal, _LivePreviewCtrlPm[itmpChn].FlashFrequency);
				   Getdata4json_int("SupplementLightValue", tMainVal, _LivePreviewCtrlPm[itmpChn].SupplementLightValue);
				   Getdata4json_int("EnforcerLightSwitch", tMainVal, _LivePreviewCtrlPm[itmpChn].EnforcerLightSwitch);
				   Getdata4json_int("SupplementLightValue2", tMainVal, _LivePreviewCtrlPm[itmpChn].SupplementLightValue2);
			   }
		   }
		   
		   if(itmpChn == -1)
		   {
			   DEBUG("Has not member(%s)...", tTypeName.c_str());
			   return false;
		   }
		   return true;
		}
		else
		{
		   DEBUG("Has not member(%s)...", tTypeName.c_str());
		   return false;
		}
		return true;

	}
	bool PreviewCtrl_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		for(int chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", chn, jsonDoc.GetAllocator());
			tobjVal.AddMember("IntCrossSwitch", _LivePreviewCtrlPm[chn].IntCrossSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("FloodLightMode", _LivePreviewCtrlPm[chn].FloodLightMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("FloodLightValue", _LivePreviewCtrlPm[chn].FloodLightValue, jsonDoc.GetAllocator());
			tobjVal.AddMember("AudioAlarmSwitch", _LivePreviewCtrlPm[chn].AudioAlarmSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("FlashLight", _LivePreviewCtrlPm[chn].FlashLight, jsonDoc.GetAllocator());
			tobjVal.AddMember("FlashFrequency", _LivePreviewCtrlPm[chn].FlashFrequency, jsonDoc.GetAllocator());
			tobjVal.AddMember("SupplementLightValue", _LivePreviewCtrlPm[chn].SupplementLightValue, jsonDoc.GetAllocator());
			tobjVal.AddMember("EnforcerLightSwitch", _LivePreviewCtrlPm[chn].EnforcerLightSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("SupplementLightValue2", _LivePreviewCtrlPm[chn].SupplementLightValue2, jsonDoc.GetAllocator());

			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}		
		return true;

	}
	bool PreviewCtrl_Data::SetDefaultParam()
	{
		rs_memset_s(_LivePreviewCtrlPm, sizeof(_LivePreviewCtrlPm), 0, sizeof(_LivePreviewCtrlPm));
		for(int chn=0; chn<MAX_CHN_NUM; chn++)
		{
			if(IpcJParmManage::Instance().getFuncSwitch()->IntCrossEnable == RS_TRUE)
			{
				_LivePreviewCtrlPm[chn].IntCrossSwitch = 0;
			}
			else
			{
				_LivePreviewCtrlPm[chn].IntCrossSwitch = 1;
			}
			_LivePreviewCtrlPm[chn].AudioAlarmSwitch = SWITCH_OFF;
			_LivePreviewCtrlPm[chn].FloodLightMode = SWITCH_OFF;
			_LivePreviewCtrlPm[chn].FloodLightValue = IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode ? 100 : 50;
			_LivePreviewCtrlPm[chn].SupplementLightValue = IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode ? 50 : 0;
			_LivePreviewCtrlPm[chn].SupplementLightValue2 = IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode ? 50 : 0;
			_LivePreviewCtrlPm[chn].FlashLight = 1;
			_LivePreviewCtrlPm[chn].FlashFrequency = 1;
			_LivePreviewCtrlPm[chn].EnforcerLightSwitch = SWITCH_OFF;
		}
		return true;
	}
	bool PreviewCtrl_Data::SetDefaultParam(unsigned char chn)
	{
		for(int ch = 0; ch < MAX_CHN_NUM; ch ++)
		{
			if(ch != chn)
			{
				continue;
			}
			rs_memset_s(&_LivePreviewCtrlPm[ch], sizeof(_LivePreviewCtrlPm[ch]), 0, sizeof(_LivePreviewCtrlPm[ch]));
			if(IpcJParmManage::Instance().getFuncSwitch()->IntCrossEnable == RS_TRUE)
			{
				_LivePreviewCtrlPm[ch].IntCrossSwitch = 0;
			}
			else
			{
				_LivePreviewCtrlPm[ch].IntCrossSwitch = 1;
			}
			_LivePreviewCtrlPm[ch].AudioAlarmSwitch = SWITCH_OFF;
			_LivePreviewCtrlPm[ch].FloodLightMode = SWITCH_OFF;
			_LivePreviewCtrlPm[ch].FloodLightValue = IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode ? 100 : 50;
			_LivePreviewCtrlPm[ch].SupplementLightValue = IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode ? 50 : 0;
			_LivePreviewCtrlPm[ch].SupplementLightValue2 = IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode ? 50 : 0;
			_LivePreviewCtrlPm[ch].FlashLight = 1;
			_LivePreviewCtrlPm[ch].FlashFrequency = 1;
			_LivePreviewCtrlPm[ch].EnforcerLightSwitch = SWITCH_OFF;
		}
		return true;
	}
	bool PreviewCtrl_Data::ValidateParam()
	{
		return true;
	}
	void PreviewCtrl_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_LivePreviewCtrlPm), _LivePreviewCtrlPm, sizeof(_LivePreviewCtrlPm));
	}
	void PreviewCtrl_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_LivePreviewCtrlPm[i], sizeof(_LivePreviewCtrlPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_LivePreviewCtrlPm, sizeof(_LivePreviewCtrlPm), param, sizeof(_LivePreviewCtrlPm));
		}
	}
	void *PreviewCtrl_Data::GetParamStructPtr()
	{
		return (void*)_LivePreviewCtrlPm;
	}   

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool PreviewCtrl_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		for(int i=0; i< MAX_CHN_NUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(PreviewCtrl_t_IntCrossSwitch_E))
				_LivePreviewCtrlPm[i].IntCrossSwitch = pstCustomDefparam->PreviewCtrl_t_IntCrossSwitch;
		}
		
		return true;
	}
	bool PreviewCtrl_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		for(int i=0; i< MAX_CHN_NUM; i++)
		{
			if(_LivePreviewCtrlPm[i].IntCrossSwitch > 1)
			{
				_LivePreviewCtrlPm[i].IntCrossSwitch = 1;
				s8RetValue += -1;
			}
		}
		
		return s8RetValue < 0? false:true;
	}

	bool PreviewCtrl_Data::GetParamDataIsArray()	{	return true;}	
	
	void *PreviewCtrl_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		PreviewCtrl_t *pm = new PreviewCtrl_t[MAX_CHN_NUM];
		tsz = sizeof(PreviewCtrl_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _LivePreviewCtrlPm, tsz);

		return (void *)pm;
	}
	#endif
/*************************PreviewCtrl_Data end*************************/  

}

