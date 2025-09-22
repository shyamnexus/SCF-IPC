#include "rsapi_preview.h"
#include "rsapi_userrights.h"
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
#include "ptzmanage_consumer.h"
#endif
#include <sl/crypto/base64.h>
#ifdef _SUPPORT_SYSTEM_LULLABY_
#include "lullabymanage.h"
#endif
#include "commondef.h"
#include "rsapi_settings.h"
#include "json_param.h"
#include "json_param_manage.h"
#include "lightsiren_manager.h"
#include "mainthread.h"
#include "rsapplyparams.h"
#include "type.h"
#include "exception.h"
#include "rs_cloud.h"
#include "intf_ptzcontrol.h"
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
#include "privacyzone.h"
#endif
#include "httpapi_session.h"
#include "audioplay_user.h"

namespace rs_api
{
    /* Url:/API/Preview/Spotlight action_lightSirenControl*/
    void RsApi_Spotlight(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;

        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        RsApiBoolNode ndSpotlightEnable("spotlight_enable", &jdAllocator);

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
                    ndMaxChannelNum.AddMemberToParent(MAX_CHN_NUM, jdResponseDataObj);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }

                        hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
                        ndSpotlightEnable.AddRangeToParent(jvChannelItemsObj);
                        vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
                    }
                    ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
                }
            }

        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoObj(hl::json::kObjectType);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
                        const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
                        GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
                         printf("\033[1;31;47m %s func: %s --jdRequestBodyObj-- line: %d ---_debug_ *iter =%d -- \033[0m\n",basename(__FILE__),__func__,__LINE__, *iter);
                        ndSpotlightEnable.AddMemberToParent(pstPreviewCtrl[*iter].FloodLightMode, jvChannelObj);
                        vcNdChannel[*iter].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                    }
                    ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                }
            }
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {         
            unsigned int u32ChnParamBit = 0;
            IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp);

			for (int ch = 0; ch != MAX_CHN_NUM; ++ch)
			{
	            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
	            if (ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
	            {
	                hl::json::Value jvChannelObj(hl::json::kObjectType);
	                if (vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
	                {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, ch))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }

                        if (IrCutManage::Instance()->GetCurImgMode(ch) == 2 && pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
	                    {
	                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
	                                    jdResponseDataObj, RAR_OperationFailed, "Device in smart illumination mode");
	                        return;
	                    }
                        
	                    
	                    if (IrCutManage::Instance()->GetCurImgMode(ch) == 0 && pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
	                    {
	                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
	                                    jdResponseDataObj, RAR_OperationFailed, "Device in color mode");
	                        return;
	                    }

	                    if (ndSpotlightEnable.FindMemberFromParent(s32Value, jvChannelObj))
	                    {
	                        stPreviewCtrl[ch].FloodLightMode = s32Value;
	                    }
	                }
	            }
				if (stPreviewCtrl[ch].FloodLightMode != stPreviewCtrlBp[ch].FloodLightMode)
				{
					LightSiren_Manager::Instance()->remote_config_floodlight(ch, stPreviewCtrl[ch].FloodLightMode, false);
                    auto it = ApiSessionManage::instanc()->m_ManualFlag.find("floodlight");
					it->second = stPreviewCtrl[ch].FloodLightMode;
				} 

			}      
        

            SET_BIT_UNINT(&u32ChnParamBit, 0); 
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, u32ChnParamBit, true);
        }

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }

    /* Url:/API/Preview/RedBlueLight */
    void RsApi_RedBlueLight(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        RsApiBoolNode ndLightEnable("light_enable", &jdAllocator);

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
                    ndMaxChannelNum.AddMemberToParent(MAX_CHN_NUM, jdResponseDataObj);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl,
                                            jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }

                        hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
                        ndLightEnable.AddRangeToParent(jvChannelItemsObj);
                        vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
                    }
                    ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
                }
            }

        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoObj(hl::json::kObjectType);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl,
                                            jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
                        const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
                        GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
                        ndLightEnable.AddMemberToParent(pstPreviewCtrl[0].EnforcerLightSwitch, jvChannelObj);
                        vcNdChannel[*iter].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                    }
                    ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                }
            }
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            unsigned int u32ChnParamBit = 0;

            IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp);
			for (int ch = 0; ch != MAX_CHN_NUM; ++ch)
			{
	            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
	            if (ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
	            {
	                hl::json::Value jvChannelObj(hl::json::kObjectType);
	                if (vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
	                {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, ch))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl,
                                            jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }

	                    if (ndLightEnable.FindMemberFromParent(s32Value, jvChannelObj))
	                    {
	                        stPreviewCtrl[0].EnforcerLightSwitch = s32Value;
	                    }
	                }
	            }
			}

            if (stPreviewCtrl[0].EnforcerLightSwitch != stPreviewCtrlBp[0].EnforcerLightSwitch)
            {
                LightSiren_Manager::Instance()->remote_config_enforcerlight(stPreviewCtrl[0].EnforcerLightSwitch, false);
                auto it = ApiSessionManage::instanc()->m_ManualFlag.find("enforcerlight");
				it->second = stPreviewCtrl[0].EnforcerLightSwitch;
            }
            
            SET_BIT_UNINT(&u32ChnParamBit, 0); 
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, u32ChnParamBit, true);
        }
        

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }

    /* Url:/API/Preview/AlarmSiren */
    void RsApi_AlarmSiren(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;
        std::string sTransfer;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        RsApiBoolNode ndAlarmSirenEnable("alarm_siren_enable", &jdAllocator);
        RsApiIntNode ndDurationTime("duration_time", 5, 180, &jdAllocator);
        RsApiIntNode ndSirenValue("siren_value", 1, 10, &jdAllocator);

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
                    
                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl,
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
                        hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
                        ndAlarmSirenEnable.AddRangeToParent(jvChannelItemsObj);
                        ndDurationTime.AddRangeToParent(jvChannelItemsObj);
                        ndSirenValue.AddRangeToParent(jvChannelItemsObj);
                        vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
                    }
                    ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
                }
            }
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
            GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);

            const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
            GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);

			const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
            GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
            
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoObj(hl::json::kObjectType);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl,
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
                        ndAlarmSirenEnable.AddMemberToParent(pstPreviewCtrl[*iter].AudioAlarmSwitch, jvChannelObj);
                        ndDurationTime.AddMemberToParent(pstFloodLightParam->SirenTime, jvChannelObj);
                        ndSirenValue.AddMemberToParent(pstVolumeParam->SirenVolume, jvChannelObj);
                        vcNdChannel[*iter].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                    }
                    ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                }
            }
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            unsigned int u32ChnParamBit = 0;

            IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
			IpcSysJsonPara::VolumeParam_t stVolumeParam,stVolumeParamBP;

            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp);

            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParamBP);
  
			for (int ch = 0; ch != MAX_CHN_NUM; ++ch)
			{
	            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
	            if (ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
	            {
	                hl::json::Value jvChannelObj(hl::json::kObjectType);
	                if (vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
	                {
                        if (false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Live, ch))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl,
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }

	                    if (ndAlarmSirenEnable.FindMemberFromParent(s32Value, jvChannelObj))
	                    {
	                        stPreviewCtrl[0].AudioAlarmSwitch = s32Value;
	                        if (stPreviewCtrl[0].AudioAlarmSwitch &&
                                (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser())) 
	                        {
                                RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl,
                                    jdResponseDataObj, RAR_FunctionBusy, "Device dualtalking");
	                            return ;
	                        }
	                    }
						
						if (ndSirenValue.FindMemberFromParent(s32Value, jvChannelObj))
						{
							stVolumeParam.SirenVolume = s32Value;
						}

	                }
	            }
			}
            
            if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
            {
                if (stPreviewCtrl[0].AudioAlarmSwitch != stPreviewCtrlBp[0].AudioAlarmSwitch)
                {
                    LightSiren_Manager::Instance()->remote_config_siren(stPreviewCtrl[0].AudioAlarmSwitch, false);
                    auto it = ApiSessionManage::instanc()->m_ManualFlag.find("siren");
					it->second = stPreviewCtrl[0].AudioAlarmSwitch;
                }
            }

			if(memcmp(&stVolumeParam,&stVolumeParamBP,sizeof(stVolumeParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
            }

            //SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
            SET_BIT_UNINT(&u32ChnParamBit, 0); 
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, u32ChnParamBit, true);
        }

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }

    /* Url:/API/Preview/Mirror */
    void RsApi_Mirror(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(false == RsApiUserRights::Instance()->IsPrimaryUser(stRsApiHandleInfo.strUid))
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl,
                          jdResponseDataObj, RAR_NoPermission, "No permission");
            return;
        }
        
        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        RsApiArrayNode ndChannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiBoolNode ndHorizontalMirrorEnable("horizontal_mirror_enable", &jdAllocator);
        RsApiBoolNode ndVerticalMirrorEnable("vertical_mirror_enable", &jdAllocator);

        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndChannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                hl::json::Value jvchannelArr(hl::json::kArrayType);
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    ndMaxChannelNum.AddMemberToParent(MAX_CHN_NUM, jdResponseDataObj);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
                        ndHorizontalMirrorEnable.AddRangeToParent(jvChannelObj);
                        ndVerticalMirrorEnable.AddRangeToParent(jvChannelObj);

                        hl::json::Value jvChannelInfoItemsObj(hl::json::kObjectType);
                        ndChannel.AddRangeToParent(jvChannelObj, jvChannelInfoItemsObj);

                        ndChannelInfo.AddRangeToParent(jvChannelInfoItemsObj, jdResponseDataObj);
                    }
                }
            }
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
            GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
            const IpcSysJsonPara::CameraParam_t *pCameraNight = NULL;
            GetStructPtrM(pCameraNight, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);

            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndChannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
                        bool bVertical = false, bHorizontal = false;
                        if (pCamera[*iter].Flip)
                        {
                            bVertical = true;
                        }
                        if (pCamera[*iter].Mirror)
                        {
                            bHorizontal = true;
                        }
                        ndHorizontalMirrorEnable.AddMemberToParent(bHorizontal, jvChannelObj);
                        ndVerticalMirrorEnable.AddMemberToParent(bVertical, jvChannelObj);

                        vcNdChannel[*iter].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                    }
                    ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                }
            }
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            unsigned int u32ChnParamBit = 0;
            IpcSysJsonPara::CameraParam_t Camera[MAX_CHN_NUM], CameraBp[MAX_CHN_NUM];       
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Camera);
            rs_memcpy_s(CameraBp, sizeof(Camera), Camera, sizeof(Camera));
			for (int ch = 0; ch != MAX_CHN_NUM; ++ch)
			{
	            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
	            if (ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
	            {
	                hl::json::Value jvChannelObj(hl::json::kObjectType);
	                if (vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
	                {
	                    SET_BIT_UNINT(&u32ChnParamBit, ch);
	                    if(ndVerticalMirrorEnable.FindMemberFromParent(s32Value, jvChannelObj))
	                    {
	                        Camera[ch].Flip = s32Value;
	                    }

	                    if(ndHorizontalMirrorEnable.FindMemberFromParent(s32Value, jvChannelObj))
	                    {
	                        Camera[ch].Mirror = s32Value;
	                    }
	                }
	            } 
			}

            
            
#ifdef _SUPPORT_THERMAL_
            int s32ChangeChn = 0;
            for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
            {
                if ((Camera[s32Chn].Mirror != CameraBp[s32Chn].Mirror) ||
                    (Camera[s32Chn].Flip != CameraBp[s32Chn].Flip) ||
                    (Camera[s32Chn].Rotate != CameraBp[s32Chn].Rotate))
                {
                    s32ChangeChn = s32Chn;
                    break;
                }
            }

            for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
            {
                if (s32Chn != s32ChangeChn)
                {
                    Camera[s32Chn].Mirror = Camera[s32ChangeChn].Mirror;
                    Camera[s32Chn].Flip = Camera[s32ChangeChn].Flip;
                    Camera[s32Chn].Rotate = Camera[s32ChangeChn].Rotate;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }
            }
#endif

            if (memcmp(Camera, CameraBp, sizeof(Camera)))
            {
                MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraBp, Camera, u32ChnParamBit);
                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if (CHK_BIT_UNINT(&u32ChnParamBit, s32Chn))
                    {
                        std::vector<std::string> vesubsUrl;

                        
#ifdef _SUPPORT_THERMAL_
                        if ((Camera[s32Chn].Mirror != CameraBp[s32Chn].Mirror) ||
                            (Camera[s32Chn].Flip != CameraBp[s32Chn].Flip) ||
                            (Camera[s32Chn].Rotate != CameraBp[s32Chn].Rotate))
                        {
                            auto iter_supApi = ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(mini_http::AST_ImageCtrl);
                            if (iter_supApi != ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
                            {
                                std::string subsUrl = iter_supApi->second + "Get";
                                if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                                {
                                    vesubsUrl.push_back(subsUrl);
                                }
                            }
                        }
#endif

                        if ((CameraBp[s32Chn].Rotate % 2) != (Camera[s32Chn].Rotate % 2))
                        {
                            mini_http::API_SETTING_TYPE_E pgTypeArr[] = {mini_http::AST_MainStreamConfig,
                                                                         mini_http::AST_SubStreamConfig,
                                                                         mini_http::AST_MobileStreamConfig};
                            for (int i = 0; i < 3; i++)
                            {
                                auto iter_supApi = ApiSessionManage::instanc()->m_mSupportSubscribeApi.find(pgTypeArr[i]);
                                if (iter_supApi != ApiSessionManage::instanc()->m_mSupportSubscribeApi.end())
                                {
                                    std::string subsUrl = iter_supApi->second + "Get";
                                    if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                                    {
                                        vesubsUrl.push_back(subsUrl);
                                    }
                                }
                            }
                        }

                        if (Camera[s32Chn].ImageSetting != CameraBp[s32Chn].ImageSetting)
                        {
                            std::string subsUrl = "AlarmConfig/Deterrence/Get";
                            if (vesubsUrl.end() == std::find(vesubsUrl.begin(), vesubsUrl.end(), subsUrl))
                            {
                                vesubsUrl.push_back(subsUrl);
                            }
                        }

                        ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);
                    }
                }
            }
            
        }

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);

    }

    /* Url:/API/Preview/PtzControl */
#if defined(_SUPPORT_DEVICE_PTZ_CONSUMER_)
    void ConsumerPtzControl(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(0 == pIpcJParmManage().getFuncSwitch()->SupportPTZ)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }
        
        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        RsApiIntNode ndHorizontalPercent("horizontal_percent", 0, 100, &jdAllocator);
        RsApiIntNode ndVerticalPercent("vertical_percent", 0, 100, &jdAllocator);
        RsApiIntNode ndHorizontalStep("horizontal_step", -128, 128, &jdAllocator);
        RsApiIntNode ndVerticalStep("vertical_step", -128, 128, &jdAllocator);
        RsApiStringNode ndControlCommand("control_command", list_of("specified_step_turn")("continued_turn_stop")("continued_turn_up")
                                                                   ("continued_turn_down")("continued_turn_left")("continued_turn_right"), 0, &jdAllocator);
                                                                   
        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
			hl::json::Value jvchannelArr(hl::json::kArrayType);
			if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
			{
				std::list<int> lstchannel;
				if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
				{
					hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
					
					for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
					{
                        if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
						hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
						ndControlCommand.AddRangeToParent(jvChannelItemsObj);
						ndHorizontalPercent.SetUnitName("percent");
						ndHorizontalPercent.AddRangeToParent(jvChannelItemsObj);
						ndVerticalPercent.SetUnitName("percent");
						ndVerticalPercent.AddRangeToParent(jvChannelItemsObj);
						ndHorizontalStep.AddRangeToParent(jvChannelItemsObj);
						ndVerticalStep.AddRangeToParent(jvChannelItemsObj);
						vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
					}
					ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
				}
			}
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            unsigned int u32ChnParamBit = 0;
            int ch = 0;
            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
            if(ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
            {
                hl::json::Value jvChannelObj(hl::json::kObjectType);
                if(vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
                {
                    if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, ch))
                    {
                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                    jdResponseDataObj, RAR_NoPermission, "No permission");
                        return;
                    }
                    if(ndControlCommand.FindMemberFromParent(s32Value, jvChannelObj))
                    {
                        int s32Result = 0;
                        
                        if(s32Value == 0) //"specified_step_turn"
                        {
                            int s32Horizontal = 0, s32Vertical = 0;
                            
                            if(!(ndHorizontalStep.FindMemberFromParent(s32Horizontal, jvChannelObj)) || \
                                !(ndVerticalStep.FindMemberFromParent(s32Vertical, jvChannelObj)))
                            {
                                RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                              jdResponseDataObj, RAR_ParameterError, "Step data is empty");
                                return;
                            }

                            s32Result = PtzManage_Consumer::Instance()->ControlStepTurn(s32Horizontal, s32Vertical);
                        }
                        else if((s32Value >= 1 && s32Value <= 5))   //"continued_turn_xxx"
                        {
                            s32Result = PtzManage_Consumer::Instance()->ControlContinueTurn(s32Value - 1, 3000);
                        }

                        if(s32Result == -2)
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                          jdResponseDataObj, RAR_FunctionBusy);
                            return;
                        }
                        else if(s32Result < 0)
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                          jdResponseDataObj, RAR_OperationFailed);
                            return;
                        }

                        int s32PosPercent[2] {};
                        PtzManage_Consumer::Instance()->GetCurPosPercent(s32PosPercent);
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
                        ndHorizontalPercent.AddMemberToParent(s32PosPercent[0], jvChannelObj);
                        ndVerticalPercent.AddMemberToParent(s32PosPercent[1], jvChannelObj);
                        hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
                        vcNdChannel[ch].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                        ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                    }
                }
            }
        }

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }
#endif
	void getPtzCmd(RsApiStringNode &ndptzCmd)
	{
		#if 0
		ndptzCmd.AddDefinedValue("Ptz_Cmd_Up", PTZ_CMD_UP);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_Down", PTZ_CMD_DOWN);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_Left", PTZ_CMD_LEFT);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_Right", PTZ_CMD_RIGHT);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_UpLeft", PTZ_CMD_UPLEFT);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_UpRight", PTZ_CMD_UPRIGHT);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_DownLeft", PTZ_CMD_DOWNLEFT);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_DownRight", PTZ_CMD_DOWNRIGHT);
		#endif
        ndptzCmd.AddDefinedValue("cmd_zoom_add", PTZ_CMD_ZOOMIN);
        ndptzCmd.AddDefinedValue("cmd_zoom_minus", PTZ_CMD_ZOOMOUT);
        ndptzCmd.AddDefinedValue("cmd_focus_add", PTZ_CMD_FOCUSNEAR);
        ndptzCmd.AddDefinedValue("cmd_focus_minus", PTZ_CMD_FOCUSFAR);
		#if 0
        ndptzCmd.AddDefinedValue("Ptz_Cmd_IrisAdd", PTZ_CMD_IRISOPEN);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_IrisMinus", PTZ_CMD_IRISCLOSE);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_CircleCenter", PTZ_CMD_AUTOSCAN);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_Cruise", PTZ_CMD_CRUISE);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_AddPreset", PTZ_CMD_SETPRESET);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_ClearPreset", PTZ_CMD_CLEARPRESET);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_CallPreset", PTZ_CMD_CALLPRESET);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_AuxiliartOpen", PTZ_CMD_AUXILIART_OPEN);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_AuxiliartClose", PTZ_CMD_AUXILIART_CLOSE);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_LockFocus", PTZ_CMD_LOCKFOCUS);
        ndptzCmd.AddDefinedValue("Ptz_LineScan_StartPoint", PTZ_CMD_LINESCANSETA);
        ndptzCmd.AddDefinedValue("Ptz_LineScan_EndPoint", PTZ_CMD_LINESCANSETB);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_LineScanSetSpeed", PTZ_CMD_LINESCANSETSPEED);
        ndptzCmd.AddDefinedValue("Ptz_LineScan_CruiseStart", PTZ_CMD_LINESCANSMALLRAD);
        ndptzCmd.AddDefinedValue("Ptz_LineScan_CruiseStop", PTZ_CMD_LINESCANBIGRAD);
        ndptzCmd.AddDefinedValue("Ptz_Btn_Default", PTZ_CMD_DEFAULT);
        ndptzCmd.AddDefinedValue("Ptz_Zoom_Position", PTZ_ZOOM_POSITION);
        ndptzCmd.AddDefinedValue("Ptz_Focus_Position", PTZ_FOCUS_POSITION);
        ndptzCmd.AddDefinedValue("Ptz_Zoom_Move", PTZ_ZOOM_MOVE);
        ndptzCmd.AddDefinedValue("Ptz_Focus_Move", PTZ_FOCUS_MOVE);
        ndptzCmd.AddDefinedValue("Ptz_Btn_AutoFocus", PTZ_AUTO_FOCUS);
        ndptzCmd.AddDefinedValue("Ptz_AreaFocus", PTZ_AREA_FOCUS);
        ndptzCmd.AddDefinedValue("Ptz_Btn_Refresh", PTZ_REFRESH_INFOR);
        ndptzCmd.AddDefinedValue("Ptz_CalibRationSetting", PTZ_CALIBRATION_SETTING);
        ndptzCmd.AddDefinedValue("Ptz_Tour_Start", PTZ_TOUR_START);
        ndptzCmd.AddDefinedValue("Ptz_Tour_Stop", PTZ_TOUR_STOP);
        ndptzCmd.AddDefinedValue("Ptz_Pattern_CruiseStart", PTZ_PATTERN_START);
        ndptzCmd.AddDefinedValue("Ptz_Pattern_CruiseStop", PTZ_PATTERN_STOP);
        ndptzCmd.AddDefinedValue("Ptz_Pattern_RecordStart", PTZ_PATTERN_RECORD_START);
        ndptzCmd.AddDefinedValue("Ptz_Pattern_RecordStop", PTZ_PATTERN_RECORD_STOP);
        ndptzCmd.AddDefinedValue("Ptz_Net_Osd", PTZ_NET_OSD);
        ndptzCmd.AddDefinedValue("Ptz_3DPosition", PTZ_3D_POSITION);
        ndptzCmd.AddDefinedValue("Ptz_Light", PTZ_LIGHT);
        ndptzCmd.AddDefinedValue("Ptz_Rain", PTZ_RAIN);
        ndptzCmd.AddDefinedValue("Ptz_CalcpadNumSetting", PTZ_CALCPADNUM_SETTING);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_NewSceneCalib", PTZ_CMD_NEWSCENECALIB);
        ndptzCmd.AddDefinedValue("Ptz_Privacy_Mode", PTZ_PRIVACYMODE);
        ndptzCmd.AddDefinedValue("Ptz_Trace_Mode", PTZ_TRACE_MODE);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_DefCruise_Start", PTZ_CMD_DEFCRUISE_START);
        ndptzCmd.AddDefinedValue("Ptz_Cmd_DefCruise_Stop", PTZ_CMD_DEFCRUISE_STOP);
        ndptzCmd.AddDefinedValue("Ptz_WatchPoint_Add", PTZ_WATCHPOINT_ADD);
        ndptzCmd.AddDefinedValue("Ptz_PresetPoint_ChangeName", PTZ_PRESETPOINT_CHANGENAME);
        ndptzCmd.AddDefinedValue("Ptz_QuickUse_3DPosition", PTZ_QUICKUSE_3DPOSITION);
        ndptzCmd.AddDefinedValue("Ptz_QuickUse_AutoFocus", PTZ_QUICKUSE_AUTOFOCUS);
        ndptzCmd.AddDefinedValue("Ptz_QuickUse_PtzReset", PTZ_QUICKUSE_PTZRESET);
        ndptzCmd.AddDefinedValue("Ptz_QuickUse_WatchModeStart", PTZ_QUICKUSE_WATCHMODESTART);
        ndptzCmd.AddDefinedValue("Ptz_QuickUse_WatchModeStop", PTZ_QUICKUSE_WATCHMODESTOP);
        ndptzCmd.AddDefinedValue("Ptz_QuickUse_ManualHumanTrace", PTZ_QUICKUSE_MANUALHUMANTRACE);
        ndptzCmd.AddDefinedValue("Ptz_WatchMode_CruiseStart", PTZ_WATCHMODE_CRUISESTART);
        ndptzCmd.AddDefinedValue("Ptz_WatchMode_CruiseStop", PTZ_WATCHMODE_CRUISESTOP);
		#endif
	}

	void PtzControl(RsApi_HandleInfo_S &stRsApiHandleInfo)
	{
		int s32Value = 0;
		int s32Chn = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(0 == pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }
        
        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

		RsApiObjectNode ndptz_operation("ptz_operation", &jdAllocator);
		 
        RsApiStringNode ndShowZoom("zoom_minus_add", list_of("Ptz_Cmd_ZoomMinus")("Ptz_Cmd_ZoomAdd"), 0,&jdAllocator);
        RsApiStringNode ndShowFocus("focus_minus_add", list_of("Ptz_Cmd_FocusMinus")("Ptz_Cmd_FocusAdd"), 0,&jdAllocator);

        
        RsApiStringNode ndBTAutofocus("btn_autofocus", list_of("Ptz_Btn_AutoFocus"), 0,&jdAllocator);
        RsApiStringNode ndBTDefault("btn_default", list_of("Ptz_Btn_Default"), 0,&jdAllocator);
        RsApiStringNode ndBTRefresh("btn_refresh", list_of("Ptz_Btn_Refresh"), 0,&jdAllocator);

        
        RsApiBoolNode ndIsReqProgress("is_req_progress",&jdAllocator);
        RsApiBoolNode ndIsctl("isctl",&jdAllocator); 
        RsApiStringNode ndState("state", list_of("Start")("Stop"), 0,&jdAllocator);

        RS_U32 u32ZoomMaxPos = 0, u32FocusMaxPos = 0;
#if !defined(__PLATFORM_AX620__)
        MainThread::Instance()->GetAutoFocusMax(s32Chn, &u32ZoomMaxPos, &u32FocusMaxPos);
#endif
        RsApiIntNode ndZoomSliderNum("zoom_slider", 0, u32ZoomMaxPos,&jdAllocator);
        RsApiIntNode ndFocusSliderNum("focus_slider", 0, u32FocusMaxPos,&jdAllocator);
        RsApiIntNode ndZoomStep("zoom_step", list_of(1)(5)(20), 0,&jdAllocator);
        RsApiIntNode ndFocusStep("focus_step", list_of(1)(5)(20), 0,&jdAllocator);
		RsApiStringNode ndptzCmd("control_command",&jdAllocator);
		getPtzCmd(ndptzCmd);
                                                                   
        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
			hl::json::Value jvchannelArr(hl::json::kArrayType);
			if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
			{
				std::list<int> lstchannel;
				if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
				{
					hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
					
					for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
					{
                        if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
						hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
						hl::json::Value ptzObj(hl::json::kObjectType);
						ndShowZoom.AddRangeToParent(ptzObj);
						ndShowFocus.AddRangeToParent(ptzObj);
						ndState.AddRangeToParent(jvChannelItemsObj);
						#if 0
						ndBTAutofocus.AddRangeToParent(jvChannelItemsObj);
						ndBTDefault.AddRangeToParent(jvChannelItemsObj);
						ndBTRefresh.AddRangeToParent(jvChannelItemsObj);
						ndIsReqProgress.AddRangeToParent(jvChannelItemsObj);
						ndIsctl.AddRangeToParent(jvChannelItemsObj);

						ndState.AddRangeToParent(jvChannelItemsObj);
						ndZoomSliderNum.AddRangeToParent(jvChannelItemsObj);
						ndFocusSliderNum.AddRangeToParent(jvChannelItemsObj);
						ndZoomStep.AddRangeToParent(jvChannelItemsObj);
						ndFocusStep.AddRangeToParent(jvChannelItemsObj);
						//ndptzCmd.AddRangeToParent(jvChannelItemsObj);
						#endif
						ndptz_operation.AddRangeToParent(ptzObj,jvChannelItemsObj);
						vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
					}
					ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
				}
			}
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {

        	hl::json::Value jvchannelArr(hl::json::kArrayType);
			if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
			{
				std::list<int> lstchannel;
				if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
				{
					hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
					
					for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
					{
                        s32Chn = *iter;
                        if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
                        const IpcSysJsonPara::AUTO_FOCUS_INFO_T *pAutoFocusParam = NULL;
                        GetStructPtrM(pAutoFocusParam, IpcSysJsonPara::AUTO_FOCUS_INFO_T, IpcSysJsonPara::TYPE_AUTOFOCUS_INFO);
                        RS_U16 FocusPos = pAutoFocusParam[s32Chn].FocusPos;
                        if (AF_LENS_30031 == ProductType::Instance()->GetProductTypeInfo()->AFLensType)
                        {
                             
                            FocusPos -= 350;
                        }

						hl::json::Value jvChannelObj(hl::json::kObjectType);
						ndZoomSliderNum.AddMemberToParent(pAutoFocusParam[s32Chn].ZoomPos,jvChannelObj);
						ndFocusSliderNum.AddMemberToParent(FocusPos,jvChannelObj);
						vcNdChannel[s32Chn].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
					}
					ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
				}
			}
            
        }
		else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
		{	
			unsigned int u32ChnParamBit = 0;
            for (int ch = 0; ch != GetMaxChnNum(); ++ch)
            {
            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
            if(ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
            {
                hl::json::Value jvChannelObj(hl::json::kObjectType);
                if(vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
                {
                    if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, ch))
                    {
                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                    jdResponseDataObj, RAR_NoPermission, "No permission");
                        return;
                    }
                	int ctlSpeed = 5;
		            int ctlCmd = 0;
		            int ret = -1;
		            DomeRsHttpApiInfo_T PtzCtrlInfo = {};
					PtzCtrlInfo.SpeedOrIndex = 5;

					PtzCtrlInfo.chNo = ch;
		            if (ndptzCmd.FindMemberFromParent(s32Value, jvChannelObj))
		            {
		                ctlCmd = s32Value;
		            }

		            int ctlState = 0; 
		            if (ndState.FindMemberFromParent(s32Value, jvChannelObj))
		            {
		                ctlState = s32Value;
		            }

#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
                    PrivacyZone::Instance()->NotifyZoomChange(ch); 
#endif

					if ((ctlState == 1) &&
                        (ctlCmd != PTZLOCAL_AUTO_FOCUS &&
                        ctlCmd != PTZLOCAL_CMD_DEFAULT &&
                        ctlCmd != PTZ_ZOOM_POSITION &&
                        ctlCmd != PTZ_FOCUS_POSITION &&
                        ctlCmd != PTZLOCAL_REFRESH_INFOR))
		            {
		                if (ctlCmd == PTZLOCAL_CMD_ZOOMIN || ctlCmd == PTZLOCAL_CMD_ZOOMOUT)
		                {
		                    ctlCmd = PTZLOCAL_ZOOM_MOVE;
		                    PtzCtrlInfo.flag = 2;
		                    if (ndZoomStep.FindMemberFromParent(s32Value, jvChannelObj))
		                    {
		                        PtzCtrlInfo.SpeedOrIndex = s32Value;
		                    }
		                }
		                else if (ctlCmd == PTZLOCAL_CMD_FOCUSNEAR || ctlCmd == PTZLOCAL_CMD_FOCUSFAR)
		                {
		                    ctlCmd = PTZLOCAL_FOCUS_MOVE;
		                    PtzCtrlInfo.flag = 2;
		                    if (ndFocusStep.FindMemberFromParent(s32Value, jvChannelObj))
		                    {
		                        PtzCtrlInfo.SpeedOrIndex = s32Value;
		                    }
		                }
		            }
		            else
		            {
		                switch (ctlCmd)
		                {
		                case PTZLOCAL_CMD_ZOOMIN:
		                    ctlCmd = PTZLOCAL_ZOOM_MOVE; 
		                    PtzCtrlInfo.flag = 1;
		                    if (ndZoomStep.FindMemberFromParent(s32Value, jvChannelObj))
		                    {
		                        PtzCtrlInfo.SpeedOrIndex = s32Value;
		                    }
		                    break;
		                case PTZLOCAL_CMD_ZOOMOUT:
		                    ctlCmd = PTZLOCAL_ZOOM_MOVE; 
		                    PtzCtrlInfo.flag = 0;
		                    if (ndZoomStep.FindMemberFromParent(s32Value, jvChannelObj))
		                    {
		                        PtzCtrlInfo.SpeedOrIndex = s32Value;
		                    }
		                    break;
		                case PTZLOCAL_CMD_FOCUSNEAR:
		                    ctlCmd = PTZLOCAL_FOCUS_MOVE; 
		                    PtzCtrlInfo.flag = 1;
		                    if (ndFocusStep.FindMemberFromParent(s32Value, jvChannelObj))
		                    {
		                        PtzCtrlInfo.SpeedOrIndex = s32Value;
		                    }
		                    break;
		                case PTZLOCAL_CMD_FOCUSFAR:
		                    ctlCmd = PTZLOCAL_FOCUS_MOVE; 
		                    PtzCtrlInfo.flag = 0;
		                    if (ndFocusStep.FindMemberFromParent(s32Value, jvChannelObj))
		                    {
		                        PtzCtrlInfo.SpeedOrIndex = s32Value;
		                    }
		                    break;
		                case PTZLOCAL_AUTO_FOCUS:
		                    ctlCmd = PTZLOCAL_AUTO_FOCUS;
		                    break;
		                case PTZLOCAL_REFRESH_INFOR:
		                    ctlCmd = PTZLOCAL_REFRESH_INFOR; // refresh
		                    break;
		                case PTZ_ZOOM_POSITION:
		                    ctlCmd = PTZ_ZOOM_POSITION; 
		                    if (ndZoomSliderNum.FindMemberFromParent(s32Value, jvChannelObj))
		                    {
		                        PtzCtrlInfo.SpeedOrIndex = s32Value;
		                    }
		                    break;
		                case PTZ_FOCUS_POSITION:
		                    ctlCmd = PTZ_FOCUS_POSITION; 
		                    if (ndFocusSliderNum.FindMemberFromParent(s32Value, jvChannelObj))
		                    {
		                        PtzCtrlInfo.SpeedOrIndex = s32Value;
		                    }
		                    break;
		                case PTZLOCAL_CMD_DEFAULT:
		                {
		                    ctlCmd = PTZLOCAL_CMD_DEFAULT; // default
		                }
		                break;
		                case PTZ_CALIBRATION_SETTING:
		                {
		                    PtzCtrlInfo.SpeedOrIndex = 1;
		                    ctlCmd = PTZLOCAL_CALIBRATION_SETTING;
		                }
		                break;
		                default:
		                    break;
		                }
		            }

		            ret = MainThread::Instance()->DfCtrl(ch, ctlCmd, PtzCtrlInfo.SpeedOrIndex, PtzCtrlInfo.flag);
		            if (ret == 0)
		            {
		                //rep.SetRespond(1);
		            }
		            else
		            {
		                //rep.SetRespond(0);
		            }
                    }							
                }
            }
		}
		if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    
	}

	/* Url:/API/Preview/PtzControl */
	void RsApi_PtzControl(RsApi_HandleInfo_S &stRsApiHandleInfo)
	{
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
		ConsumerPtzControl(stRsApiHandleInfo);
#else
		PtzControl(stRsApiHandleInfo);
#endif
	}


#ifdef __PLATFORM_NT9856X__
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
	/* Url:/API/DeviceMounted */
    void RsApi_DeviceMounted(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
    	
        int s32Value = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(false == RsApiUserRights::Instance()->IsPrimaryUser(stRsApiHandleInfo.strUid))
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NoPermission, "No permission");
            return;
        }
        
        RsApiStringNode ndMountedMode("mounted_mode", list_of("Desk")("Wall")("Celling"), 0, &jdAllocator);
        
        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            ndMountedMode.AddRangeToParent(jdResponseDataObj);
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
        	IpcSysJsonPara::CameraParam_t Camera[MAX_CHN_NUM], CameraBp[MAX_CHN_NUM];
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Camera);
			rs_memcpy_s(CameraBp, sizeof(Camera), Camera, sizeof(Camera));
			
            if(ndMountedMode.FindMemberFromParent(s32Value, jdRequestBodyObj))
            {
                ReadOnlyparam_t stReadOnlyPram;
				pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyPram);

                if((0 == strcmp(stReadOnlyPram.ProductCode, "W1")) || (0 == strcmp(stReadOnlyPram.ProductCode, "W2")))
                {
                    
                    Camera[0].Mirror = 0;
                    Camera[0].Flip = 0;
                }
                else if(0 == strcmp(stReadOnlyPram.ProductCode, "P1"))
                {
                    
                    Camera[0].Mirror = 0;
                    Camera[0].Flip = 0;
                }
                else
                {
                    if(s32Value == 2)
                    {
                        Camera[0].Mirror = 1;
                        Camera[0].Flip = 1;
                    }
                    else
                    {
                        
                        Camera[0].Mirror = 0;
                        Camera[0].Flip = 0;
                    }
                }
            }
			unsigned int u32ChnParamBit = 1;

			if (memcmp(Camera, CameraBp, sizeof(Camera)))
			{
				MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraBp, Camera, u32ChnParamBit);
	        }
        }
        
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
		
    }
    /* Url:/API/Preview/Panorama */
    void RsApi_Panorama(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(0 == pIpcJParmManage().getFuncSwitch()->SupportPTZ)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }
        
        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        
        RsApiStringNode ndCommand("command", &jdAllocator);
        ndCommand.AddDefinedValue("start", PtzManage_Consumer::PANORAMA_CONTROL_START);
        ndCommand.AddDefinedValue("process", PtzManage_Consumer::PANORAMA_CONTROL_PROCESS);
        ndCommand.AddDefinedValue("end", PtzManage_Consumer::PANORAMA_CONTROL_END);
        ndCommand.AddDefinedValue("turn", PtzManage_Consumer::PANORAMA_RAPID_POSITIONING);
        
        RsApiIntNode ndRequestPostion("request_position", 0, 100, &jdAllocator);
        RsApiIntNode ndSnapNum("snap_num", 1, 100, &jdAllocator);
        RsApiIntNode ndTimeOut("time_out", 0, 100, &jdAllocator);
        RsApiStringNode ndImageData("image_data", &jdAllocator);

        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
			hl::json::Value jvchannelArr(hl::json::kArrayType);
			if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
			{
				std::list<int> lstchannel;
				if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
				{
					hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
					
					for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
					{
                        if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
						hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
						ndCommand.AddRangeToParent(jvChannelItemsObj);
						ndRequestPostion.AddRangeToParent(jvChannelItemsObj);
						ndSnapNum.AddRangeToParent(jvChannelItemsObj);
						ndTimeOut.AddRangeToParent(jvChannelItemsObj);
						ndImageData.AddRangeToParent(jvChannelItemsObj);
						vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
					}
					ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
				}
			}
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            unsigned int u32ChnParamBit = 0;
            int ch = 0;
            hl::json::Value jvChannelInfoRequestDataObj(hl::json::kObjectType);
            if(ndChannelInfo.FindMemberFromParent(jvChannelInfoRequestDataObj, jdRequestBodyObj))
            {
                hl::json::Value jvChannelRequestDataObj(hl::json::kObjectType);
                if(vcNdChannel[ch].FindMemberFromParent(jvChannelRequestDataObj, jvChannelInfoRequestDataObj))
                {
                    if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, ch))
                    {
                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                    jdResponseDataObj, RAR_NoPermission, "No permission");
                        return;
                    }
                    PtzManage_Consumer::PanoramaControlCmd_E eCommand;
                    unsigned int u32TimeOut = 0xffffffff, u32Position = 0xffffffff;
                    
                    if(ndCommand.FindMemberFromParent(s32Value, jvChannelRequestDataObj))
                    {
                        eCommand = (PtzManage_Consumer::PanoramaControlCmd_E)s32Value;
                    }

                    if(ndTimeOut.FindMemberFromParent(s32Value, jvChannelRequestDataObj))
                    {
                        u32TimeOut = s32Value;
                    }

                    if(ndRequestPostion.FindMemberFromParent(s32Value, jvChannelRequestDataObj))
                    {
                        u32Position = s32Value;
                    }

                    std::vector<char> vImageData;
                    int s32Result = PtzManage_Consumer::Instance()->PanoramaHandle(eCommand, u32TimeOut, u32Position, vImageData);
                    if(s32Result == -2)
                    {
                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                      jdResponseDataObj, RAR_FunctionBusy);
                        return;
                    }
                    else if(s32Result < 0)
                    {
                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                      jdResponseDataObj, RAR_OperationFailed);
                        return;
                    }
                    
                    do
                    {
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
                        
                        if(eCommand == PtzManage_Consumer::PANORAMA_CONTROL_START)
                        {
                            
                            
                            ndSnapNum.AddMemberToParent(8, jvChannelObj);
                        }
                        else if(eCommand == PtzManage_Consumer::PANORAMA_CONTROL_PROCESS)
                        {
                            std::vector<char> vEncodeData(sl::crypto::base64::encoded_size(vImageData.size()), 0x0);
                            if(false == sl::crypto::base64::encode(vImageData.data(), vImageData.size(), vEncodeData.data(), vEncodeData.size()))
                            {
                                CDEBUG(DBG_COLOR_RED, "encode failed");
                                RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                              jdResponseDataObj, RAR_OperationFailed, "Encode failed");
                                return;
                            }
                            
                            ndImageData.AddMemberToParent(std::string(vEncodeData.data(), vEncodeData.size()), jvChannelObj);
                        }
                        else
                        {
                            break;
                        }
                        
                        hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
                        vcNdChannel[ch].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                        
                        ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                    }while(0);
                }
            }
        }

        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }
    
    /* Url:/API/Preview/PtzKeepWatch */
    void RsApi_PtzKeepWatch(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(0 == pIpcJParmManage().getFuncSwitch()->SupportPTZ)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }
        
        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        RsApiIntNode ndIndex("index", 0, 0, &jdAllocator);
        RsApiStringNode ndCommand("command", list_of("set_position")("go_to_position"), 0, &jdAllocator);
 
        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
			hl::json::Value jvchannelArr(hl::json::kArrayType);
			if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
			{
				std::list<int> lstchannel;
				if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
				{
					hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
					
					for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
					{
                        if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }

						hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
						ndCommand.AddRangeToParent(jvChannelItemsObj);
						ndIndex.AddRangeToParent(jvChannelItemsObj);
						vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
					}
					ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
				}
			}
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            unsigned int u32ChnParamBit = 0;
            int ch = 0;
            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
            if(ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
            {
                hl::json::Value jvChannelObj(hl::json::kObjectType);
                if(vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
                {
                    if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_PTZ, ch))
                    {
                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                    jdResponseDataObj, RAR_NoPermission, "No permission");
                        return;
                    }

                    int s32Command = 0, s32Index = 0;
                    if((ndCommand.FindMemberFromParent(s32Command, jvChannelObj)) && \
                        (ndIndex.FindMemberFromParent(s32Index, jvChannelObj)))
                    {
						const IpcSysJsonPara::PTZConsumerParam_t *pstPtzParam = NULL;
						GetStructPtrM(pstPtzParam, IpcSysJsonPara::PTZConsumerParam_t, IpcSysJsonPara::TYPE_PTZ_CONSUMER);
                        if((s32Command == 1) && (pstPtzParam->KeepWatchInfo[s32Index].enable == 0))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                          jdResponseDataObj, RAR_ParameterError, "Please config position first");
                            return;
                        }

                        int s32Result = PtzManage_Consumer::Instance()->KeepWatchControl(s32Command, s32Index);
                        if(s32Result == -2)
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                          jdResponseDataObj, RAR_FunctionBusy);
                            return;
                        }
                        else if(s32Result < 0)
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                          jdResponseDataObj, RAR_OperationFailed);
                            return;
                        }
                    }
                }
            }
        }

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }
#endif
    
    /* Url:/API/Preview/Lullaby */
#ifdef _SUPPORT_SYSTEM_LULLABY_
    void RsApi_Lullaby(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {        
        int s32Value = 0;
        std::string sTransfer;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();
        
        if(0 == pIpcJParmManage().getFuncSwitch()->SupportLullaby)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }

        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);
        
        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);


        RsApiArrayNode ndLullabyList("lullaby_list", 0, MAX_LULLABY_NUM, &jdAllocator);
        RsApiObjectNode ndLullabyListItems("", &jdAllocator);
        RsApiIntNode ndIndex("index", 0, MAX_LULLABY_NUM - 1, &jdAllocator);
        RsApiIntNode ndType("type", list_of(0)(1), 0, &jdAllocator);
        RsApiStringNode ndName("name", 1, 128, &jdAllocator);
        RsApiBoolNode ndSupportCustomLullaby("support_custom_lullaby", &jdAllocator);

        RsApiStringNode ndOperationType("operation_type", list_of("add")("edit")("play_start")("play_stop")("delete"),
                                                          list_of(0)(1)(2)(3)(4), &jdAllocator);
        RsApiIntNode ndTotalPartNum("total_part_num", 1, 0x7fffffff, &jdAllocator);
        RsApiIntNode ndAudioPart("audio_part", 1, 0x7fffffff, &jdAllocator);
        RsApiStringNode ndAudioData("audio_data", &jdAllocator);

        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
			hl::json::Value jvchannelArr(hl::json::kArrayType);
			if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
			{
				std::list<int> lstchannel;
				if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
				{
					hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
					
					for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
					{
						hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
						ndSupportCustomLullaby.AddRangeToParent(jvChannelItemsObj);
						
						hl::json::Value jvLullabyListItemsObj(hl::json::kObjectType);
						ndIndex.AddRangeToParent(jvLullabyListItemsObj);
						ndType.AddRangeToParent(jvLullabyListItemsObj);
						ndName.AddRangeToParent(jvLullabyListItemsObj);
						
						hl::json::Value jvLullabyListItemsArr(hl::json::kArrayType);
						ndLullabyListItems.AddRangeToParent(jvLullabyListItemsObj, jvLullabyListItemsArr);
						ndLullabyList.AddRangeToParent(jvLullabyListItemsArr, jvChannelItemsObj);
						
						ndOperationType.AddRangeToParent(jvChannelItemsObj);
						ndTotalPartNum.AddRangeToParent(jvChannelItemsObj);
						ndAudioPart.AddRangeToParent(jvChannelItemsObj);
						ndAudioData.AddRangeToParent(jvChannelItemsObj);

						vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
					}
					ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
				}
			}
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoObj(hl::json::kObjectType);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
						ndSupportCustomLullaby.AddMemberToParent(LullabyManage::Instance()->IsSupportCustomLullaby(), jvChannelObj);
						
						hl::json::Value jvLullabyListItemsArr(hl::json::kArrayType);
						std::map<unsigned char, LullabyInfo_S> mapLullabyInfo = LullabyManage::Instance()->GetLullabyInfo();
						for(auto iter = mapLullabyInfo.begin(); iter != mapLullabyInfo.end(); iter++)
						{
							hl::json::Value jvLullabyListItemsObj(hl::json::kObjectType);
							ndIndex.AddMemberToParent(iter->first, jvLullabyListItemsObj);
							ndType.AddMemberToParent(iter->second.u8FileType, jvLullabyListItemsObj);
							ndName.AddMemberToParent(iter->second.s8LullabyName, jvLullabyListItemsObj);
							ndLullabyListItems.AddMemberToParent(jvLullabyListItemsObj, jvLullabyListItemsArr);
						}
						ndLullabyList.AddMemberToParent(jvLullabyListItemsArr, jvChannelObj);

                         printf("\033[1;31;47m %s func: %s --jdRequestBodyObj-- line: %d ---_debug_ *iter =%d -- \033[0m\n",basename(__FILE__),__func__,__LINE__, *iter);
                        vcNdChannel[*iter].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                    }
                    ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                }
            }
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
			unsigned int u32ChnParamBit = 0;
            int ch = 0;
            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
            if(ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
            {
                hl::json::Value jvChannelObj(hl::json::kObjectType);
                if(vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
                {
                    if(ndOperationType.FindMemberFromParent(s32Value, jvChannelObj))
                    {
                        unsigned char u8OperationType = s32Value;

                        if(u8OperationType == 0)
                        {
                            //add
                            if(false == RsApiUserRights::Instance()->IsPrimaryUser(stRsApiHandleInfo.strUid))
                            {
                                RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                              jdResponseDataObj, RAR_NoPermission, "No permission");
                                return;
                            }
                            
                            if(ndName.FindMemberFromParent(sTransfer, jvChannelObj))
                            {
                                
                                LullabyInfo_S stLullabyInfo {};
                                stLullabyInfo.u8FileType = 1;
                                rs_strcpy_s(stLullabyInfo.s8LullabyName, sizeof(stLullabyInfo.s8LullabyName), sTransfer.c_str());

                                int s32Ret = LullabyManage::Instance()->AddLullabyInfo(stLullabyInfo);
                                if(s32Ret < 0)
                                {
                                    RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                                  jdResponseDataObj, RAR_OperationFailed);
                                    return;
                                }
                                else
                                {
                                    hl::json::Value jvChannelObj(hl::json::kObjectType);
                                    ndIndex.AddMemberToParent(s32Ret, jvChannelObj);
                                    hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
                                    vcNdChannel[ch].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                                    ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                                }
                            }
                            else
                            {
                                
                                int s32Index = 0, s32TotalPartNum = 0, s32CurPartNum = 0;
                                if((ndIndex.FindMemberFromParent(s32Index, jvChannelObj)) && \
                                    (ndTotalPartNum.FindMemberFromParent(s32TotalPartNum, jvChannelObj)) && \
                                    (ndAudioPart.FindMemberFromParent(s32CurPartNum, jvChannelObj)) && \
                                    (ndAudioData.FindMemberFromParent(sTransfer, jvChannelObj)))
                                {
                                    if(false == LullabyManage::Instance()->AddLullabyData(s32Index, sTransfer, (s32TotalPartNum == s32CurPartNum) ? true : false))
                                    {
                                        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                                      jdResponseDataObj, RAR_OperationFailed);
                                        return;
                                    }
                                }
                            }
                        }
                        else if(u8OperationType == 1)
                        {
                            //edit
                            if(false == RsApiUserRights::Instance()->IsPrimaryUser(stRsApiHandleInfo.strUid))
                            {
                                RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                              jdResponseDataObj, RAR_NoPermission, "No permission");
                                return;
                            }
                            
                            if((ndIndex.FindMemberFromParent(s32Value, jvChannelObj)) && \
                                (ndName.FindMemberFromParent(sTransfer, jvChannelObj)))
                            {
                                LullabyInfo_S stLullabyInfo {};
                                rs_strcpy_s(stLullabyInfo.s8LullabyName, sizeof(stLullabyInfo.s8LullabyName), sTransfer.c_str());
                                
                                if(false == LullabyManage::Instance()->EditLullabyInfo(s32Value, stLullabyInfo))
                                {
                                    RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                                  jdResponseDataObj, RAR_OperationFailed);
                                    return;
                                }
                            }
                        }
                        else if(u8OperationType == 2)
                        {
                            //play_start
                            if(ndIndex.FindMemberFromParent(s32Value, jvChannelObj))
                            {
                                int s32Result = LullabyManage::Instance()->PlayLullaby(s32Value);
                                if(s32Result == -2)
                                {
                                    RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                                  jdResponseDataObj, RAR_FunctionBusy);
                                    return;
                                }
                                else if(s32Result == -3)
                                {
                                    RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                                  jdResponseDataObj, RAR_ParameterError, "Not found index");
                                    return;
                                }
                                else if(s32Result != 0)
                                {
                                    RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                                  jdResponseDataObj, RAR_OperationFailed);
                                    return;
                                }
                            }
                        }
                        else if(u8OperationType == 3)
                        {
                            //play_stop
                            if(ndIndex.FindMemberFromParent(s32Value, jvChannelObj))
                            {
                                if(false == LullabyManage::Instance()->StopPlayLullaby(s32Value))
                                {
                                    RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                                  jdResponseDataObj, RAR_OperationFailed);
                                    return;
                                }
                            }
                        }
                        else if(u8OperationType == 4)
                        {
                            //delete
                            if(false == RsApiUserRights::Instance()->IsPrimaryUser(stRsApiHandleInfo.strUid))
                            {
                                RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                              jdResponseDataObj, RAR_NoPermission, "No permission");
                                return;
                            }
                            
                            if(ndIndex.FindMemberFromParent(s32Value, jvChannelObj))
                            {
                                if(false == LullabyManage::Instance()->DeleteLullaby(s32Value))
                                {
                                    RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                                  jdResponseDataObj, RAR_OperationFailed);
                                    return;
                                }
                            }
                        }
                    }
                }
            }
        }

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }
#endif

#endif
    /* Url:/API/Preview/PrivacyMode */
    void RsApi_PrivacyMode(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(false == RsApiUserRights::Instance()->IsPrimaryUser(stRsApiHandleInfo.strUid))
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NoPermission, "No permission");
            return;
        }
        else if(0 == pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }
        
        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);

        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        RsApiBoolNode ndPrivacyModeEnable("privacy_mode_enable", &jdAllocator);

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoItems(hl::json::kObjectType);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        hl::json::Value jvChannelItemsObj(hl::json::kObjectType);

#ifdef _SUPPORT_PIC_PRIVACY_
#ifdef __PLATFORM_NT9853X__ 
                        if ((RS_FALSE == pIpcJParmManage().getFuncSwitch()->FishEyeEnable) || (*iter == 0))
#endif
                        {
                            ndPrivacyModeEnable.AddRangeToParent(jvChannelItemsObj);
                        }
#endif

                        vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
                    }

                    ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
                }
            }
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoObj(hl::json::kObjectType);

                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        hl::json::Value jvChannelObj(hl::json::kObjectType);
                        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
                        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);

#ifdef _SUPPORT_PIC_PRIVACY_
#ifdef __PLATFORM_NT9853X__ 
                        if ((RS_FALSE == pIpcJParmManage().getFuncSwitch()->FishEyeEnable) || (*iter == 0))
#endif
                        {
                            ndPrivacyModeEnable.AddMemberToParent(pstOsdParam[*iter][OSD_CHN_PRIVACY_PIC].OSDSwitch, jvChannelObj);
                        }
#endif

                        vcNdChannel[*iter].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
                    }
                    ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
                }
            }
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            unsigned int u32ChnParamBit = 0;
            IpcSysJsonPara::OSDParam_t OsdPram[MAX_CHN_NUM][MAX_OSD_NUM], OsdPramBp[MAX_CHN_NUM][MAX_OSD_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPramBp);
            
            auto it = ApiSessionManage::instanc()->m_ManualFlag.find("privatemode");
            for (int ch = 0; ch != MAX_CHN_NUM; ++ch)
            {
                hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
                if (ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
                {
                    hl::json::Value jvChannelObj(hl::json::kObjectType);
                    if (vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, ch);

#ifdef _SUPPORT_PIC_PRIVACY_
                        if (ndPrivacyModeEnable.FindMemberFromParent(s32Value, jvChannelObj))
                        {
                            OsdPram[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch = s32Value;

                            
#ifdef __PLATFORM_NT9853X__
                            if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
                            {
                                for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
                                {
                                    OsdPram[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch = s32Value;
                                    SET_BIT_UNINT(&u32ChnParamBit, u8Chn);
                                }
                            }
#endif
                            if(s32Value)
                            {
                                SET_BIT_BYTE(&it->second, ch);
                            }
                            else
                            {
                                CLR_BIT_BYTE(&it->second, ch);
                            }

                        }
#endif
                    }
                }
            }

            if (memcmp(OsdPram, OsdPramBp, sizeof(OsdPram)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, OsdPramBp, OsdPram, u32ChnParamBit);
            }
        }

        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }

#ifdef __PLATFORM_NT9856X__
	/* Url:/API/Preview/BabyMode */
    void RsApi_BabyMode(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
		int s32Value = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(false == RsApiUserRights::Instance()->IsPrimaryUser(stRsApiHandleInfo.strUid))
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NoPermission, "No permission");
            return;
        }
        else if(0 == pIpcJParmManage().getFuncSwitch()->SupportBabyMode)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }
		
        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);
        
        RsApiIntNode ndMaxChannelNum("max_channel_num", 1, MAX_CHN_NUM, &jdAllocator);
        RsApiObjectNode ndChannelInfo("channel_info", &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);

        RsApiBoolNode ndBabyModeEnable("baby_mode_enable", &jdAllocator);

        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
			hl::json::Value jvchannelArr(hl::json::kArrayType);
			if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
			{
				std::list<int> lstchannel;
				if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
				{
					hl::json::Value jvChannelInfoItems(hl::json::kObjectType);
					
					for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
					{
						hl::json::Value jvChannelItemsObj(hl::json::kObjectType);
						ndBabyModeEnable.AddRangeToParent(jvChannelItemsObj);
						vcNdChannel[*iter].AddRangeToParent(jvChannelItemsObj, jvChannelInfoItems);
					}
					ndChannelInfo.AddRangeToParent(jvChannelInfoItems, jdResponseDataObj);
				}
			}
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
			hl::json::Value jvchannelArr(hl::json::kArrayType);
			if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
			{
				std::list<int> lstchannel;
				if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
				{
					hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
			
					for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
					{
						hl::json::Value jvChannelObj(hl::json::kObjectType);
						const IpcSysJsonPara::BabyModeParam_t *pstBabyModeParam = NULL;
						GetStructPtrM(pstBabyModeParam, IpcSysJsonPara::BabyModeParam_t, IpcSysJsonPara::TYPE_BABYMODE);

						 printf("\033[1;31;47m %s func: %s --jdRequestBodyObj-- line: %d ---_debug_ *iter =%d -- \033[0m\n",basename(__FILE__),__func__,__LINE__, *iter);
						ndBabyModeEnable.AddMemberToParent(pstBabyModeParam->swtich, jvChannelObj);
						vcNdChannel[*iter].AddMemberToParent(jvChannelObj, jvChannelInfoObj);
					}
					ndChannelInfo.AddMemberToParent(jvChannelInfoObj, jdResponseDataObj);
				}
			}
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            unsigned int u32ChnParamBit = 0;
            int ch = 0;
            hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
            if(ndChannelInfo.FindMemberFromParent(jvChannelInfoObj, jdRequestBodyObj))
            {
                hl::json::Value jvChannelObj(hl::json::kObjectType);
                if(vcNdChannel[ch].FindMemberFromParent(jvChannelObj, jvChannelInfoObj))
                {
					IpcSysJsonPara::BabyModeParam_t stBabyModeParam, stBabyModeParamBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BABYMODE, stBabyModeParam);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BABYMODE, stBabyModeParamBp);
					
					IpcSysJsonPara::VolumeParam_t stVolumeParam,stVolumeParamBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParamBp);
					
					
					IpcSysJsonPara::LedStatusParam_t stLedParam, stLedParamBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LEDSTATUS, stLedParam);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LEDSTATUS, stLedParamBp);

					
					IpcSysJsonPara::CameraParam_t stCamParam, stCamParamBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamParam);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamParamBp);
					
					IpcSysJsonPara::MotionParam_t stMdParam, stMdParamBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMdParam);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMdParamBp);
					
					IpcSysJsonPara::SoundDetectionParam_t stSoundDetection, stSoundDetectionBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundDetection);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundDetectionBp);
					
					
					IpcSysJsonPara::FloodLightParam_t stLightParam, stLightParamBp;
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stLightParam);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stLightParamBp);

        			
                    if(ndBabyModeEnable.FindMemberFromParent(s32Value, jvChannelObj))
					{
						stBabyModeParam.swtich = s32Value;
						
						if(1 == s32Value)
						{
							
							if((pIpcJParmManage().getFuncSwitch()->LedStatuMode == 1) || \
								(pIpcJParmManage().getFuncSwitch()->LedStatuMode == 4))
							{
								stBabyModeParam.ledStatusSwitchBp = stLedParam.LedStatusSwitch;
								stLedParam.LedStatusSwitch = 0;
							}

							
							ReadOnlyparam_t stReadOnly;
							pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnly);
							if(0 == strcmp(stReadOnly.ProductCode, "RPW1B"))
							{
								stBabyModeParam.infraredLedBp = stCamParam.InfraredLed;
								stCamParam.InfraredLed = 1;
								stCamParam.LEDEnable = 1;
							}

							
							if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
							{
								stBabyModeParam.imageSettingBp = stCamParam.ImageSetting;
								stCamParam.ImageSetting = 1;
							}

							

							stBabyModeParam.mdEnableBp = stMdParam.MotionSwitch;
							stMdParam.MotionSwitch = 1;
							stBabyModeParam.smdEnableBp = stMdParam.SMDswitch;
							stMdParam.SMDswitch = 0;
							stBabyModeParam.mdRecBp = stMdParam.RecordSwitch;
							stMdParam.RecordSwitch = 1;

							
							#ifdef _SUPPORT_AUDIODETECTION_
							if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
							{
								stBabyModeParam.sounddetectionEnableBp = stSoundDetection.AudioAlarmSwitch;
								stSoundDetection.AudioAlarmSwitch = 1;
								stBabyModeParam.sounddetectionFuncBp = 1;//()stSoundDetection.function_switch;
								
								stBabyModeParam.sounddetectionRecBp = stSoundDetection.RecordSwitch;
								stSoundDetection.RecordSwitch = 1;
							
								
								stSoundDetection.RiseSwitch = 1;
								stSoundDetection.DeclineSwitch = 0;
							}
							#endif
							
							
							if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
							{
								stBabyModeParam.alarmLightSwitchBp = stLightParam.FloodLightSwitch;
								stLightParam.FloodLightSwitch = 0;
							}
							if(pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
							{
								stBabyModeParam.alarmEnforcerSwitchBp = stLightParam.EnforcerLightSwitch;
								stLightParam.EnforcerLightSwitch = 0;
							}
							if(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
							{
								stBabyModeParam.sirenSwitchBp = stLightParam.SirenSwitch;
								stLightParam.SirenSwitch = 0;
							}

							
							//if(cpstFuncSwitch->AudioShowFlag)
							//{
							//	stBabyModeParam.audioInputSwitchBp = stAudioParam.input_switch;
							//	stAudioParam.input_switch = 1;
							//}
						}
						else if(0 == s32Value)
						{
							
							if((pIpcJParmManage().getFuncSwitch()->LedStatuMode == 1) || \
								(pIpcJParmManage().getFuncSwitch()->LedStatuMode == 4))
							{
								 stLedParam.LedStatusSwitch = stBabyModeParam.ledStatusSwitchBp;
							}

							
							ReadOnlyparam_t stReadOnly;
							pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnly);
							if(0 == strcmp(stReadOnly.ProductCode, "RPW1B"))
							{
								stCamParam.InfraredLed = stBabyModeParam.infraredLedBp;
								if(stCamParam.InfraredLed == 0)
								{
									stCamParam.LEDEnable = 2;
								}
								else if(stCamParam.InfraredLed == 1)
								{
									stCamParam.LEDEnable = 1;
								}
							}

							
							if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
							{
								stCamParam.ImageSetting = stBabyModeParam.imageSettingBp;
							}

							

							stMdParam.MotionSwitch = stBabyModeParam.mdEnableBp;
							stMdParam.SMDswitch = stBabyModeParam.smdEnableBp;
							stMdParam.RecordSwitch = stBabyModeParam.mdRecBp;

							
							if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
							{
								stSoundDetection.AudioAlarmSwitch = stBabyModeParam.sounddetectionEnableBp;
								stSoundDetection.RecordSwitch = stBabyModeParam.sounddetectionRecBp;
							}

							
							if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
							{
								stLightParam.FloodLightSwitch = stBabyModeParam.alarmLightSwitchBp;
							}
							if(pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
							{
								stLightParam.EnforcerLightSwitch = stBabyModeParam.alarmEnforcerSwitchBp;
							}
							if(pIpcJParmManage().getFuncSwitch()->AudioShowFlag)
							{
								stLightParam.SirenSwitch = stBabyModeParam.sirenSwitchBp;
							}

							
							//if(cpstFuncSwitch->AudioShowFlag)
							//{
							//	stAudioParam.input_switch = stBabyModeParam.audioInputSwitchBp;
							//}
						}

						
						
						if(memcmp(&stBabyModeParam, &stBabyModeParamBp, sizeof(stBabyModeParam)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_BABYMODE, stBabyModeParam, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_BABYMODE, &stBabyModeParamBp, &stBabyModeParam);
						}

						
						if (memcmp(&stLightParam, &stLightParamBp, sizeof(stLightParam)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stLightParam, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &stLightParamBp, &stLightParam);
						}
						
						if (memcmp(&stVolumeParam, &stVolumeParamBp, sizeof(stVolumeParam)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
						}

						
						if (memcmp(&stCamParam, &stCamParamBp, sizeof(stCamParam)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamParam, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, &stCamParamBp, &stCamParam);
						}

						
						if (memcmp(&stLedParam, &stLedParamBp, sizeof(stLedParam)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LEDSTATUS, stLedParam, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LEDSTATUS, &stLedParamBp, &stLedParam);
						}

						
						if (memcmp(&stMdParam, &stMdParamBp, sizeof(stMdParam)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMdParam, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, &stMdParamBp, &stMdParam);
						}
						
						if (memcmp(&stSoundDetection, &stSoundDetectionBp, sizeof(stSoundDetection)))
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundDetection, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SOUND_DETECTION, &stSoundDetectionBp, &stSoundDetection);
						}

						
						//if(memcmp(stAudioParam.access(), stAudioParamOld.access(), stAudioParam.size()))
						//{
						//	RSParamManger::Instance()->SetParameter<RS_AUDIO_PARAM_S>(stAudioParam);
						//	RSParamApply::Instance()->AddTask(RSPT_AUDIO, stAudioParamOld.access(), stAudioParam.access(), stAudioParam.size());
						//}
					}
				}
			}
		}

        if (RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_RANGE-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_GET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        else if (RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
            printf("\033[1;31;47m %s func: %s --RAOT_SET-- line: %d ---_debug_\033[0m\n",basename(__FILE__),__func__,__LINE__);
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
		RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
	}



	#endif
    
}

