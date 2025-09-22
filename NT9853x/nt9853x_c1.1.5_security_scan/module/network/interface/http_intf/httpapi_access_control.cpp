#include "httpapi_access_control.h"
#include "sdkcp_api.h"
#include "sdkcp_manage.h"
#include "usermanage.h"
#include "httpapi_optlog.h"
#include "httpapi_common.h"
#include "rsapplyparams.h"
#include "acsdbengine.h"
namespace mini_http
{
    /***************************************Access Control********************************/
    void action_AuthenticationSettings(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || ACTION_TEST == type || ACTION_Activate == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }
	
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        
        ApiRangeNode<unsigned int> ndRecognitionInterval("recognition_interval", 1, 10);
        ApiRangeNode<unsigned int> ndAuthenticationInterval("authentication_interval", 0, 600);
        ApiNode<bool> ndAlarmOfMaxFailedAttempts("alarm_of_max_failed_attempts");
        ApiRangeNode<unsigned int> ndMaxAuthenticationFailedAttempts("max_authentication_failed_attempts", 1, 10);
        ApiNode<bool> ndTamperingDetection("tampering_detection");
   
        int nValue = 0;
        unsigned int u32ChnParamBit = 0;
        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[u8Chn], pChannelInfo);
                ndRecognitionInterval.SetDefaultValue(1);
                rep.AddItemsMemberRange(ndRecognitionInterval, &channelItem, "", "", AutoReply::MODE_R, true, true);
                ndAuthenticationInterval.SetDefaultValue(0); 
                rep.AddItemsMemberRange(ndAuthenticationInterval, &channelItem, "", "", AutoReply::MODE_R, true, true); 
                rep.AddItemsMemberRange(ndAlarmOfMaxFailedAttempts, &channelItem);
                ndMaxAuthenticationFailedAttempts.SetDefaultValue(5);
                rep.AddItemsMemberRange(ndMaxAuthenticationFailedAttempts, &channelItem, "", "", AutoReply::MODE_R, true, true);   
                rep.AddItemsMemberRange(ndTamperingDetection, &channelItem);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::DoorLockParam_t *pDoorLock = NULL;
            GetStructPtrM(pDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);

            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value objChannelInfo(hl::json::kObjectType);
                    hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                
                rep.AddMember(ndRecognitionInterval, pDoorLock->RecognitionInterval, &objChannel);
                rep.AddMember(ndAuthenticationInterval, pDoorLock->AuthenticationInterval, &objChannel);
                rep.AddMember(ndAlarmOfMaxFailedAttempts, pDoorLock->FailedAlarmSwitch, &objChannel);
                rep.AddMember(ndMaxAuthenticationFailedAttempts, pDoorLock->FailedCounts, &objChannel);
                rep.AddMember(ndTamperingDetection, pDoorLock->TamperDetectSwitch, &objChannel);
            
                rep.AddMember(vcNdChannel[u8Chn], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_ACCESSCONTROL, atoi(user_name.c_str()), remoteip, "Authentication Settings");
               
            IpcSysJsonPara::DoorLockParam_t stDoorLockParam, stDoorLockParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DOORLOCK, stDoorLockParam);
            rs_memcpy_s(&stDoorLockParamBp, sizeof(IpcSysJsonPara::DoorLockParam_t), &stDoorLockParam, sizeof(IpcSysJsonPara::DoorLockParam_t));            

            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            { 
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[u8Chn], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, u8Chn);
  
                        if (rep.FindMember(ndRecognitionInterval, nValue, &objChannel))
                        {
                            stDoorLockParam.RecognitionInterval = nValue;
                        }

                        if (rep.FindMember(ndAuthenticationInterval, nValue, &objChannel))
                        {
                            stDoorLockParam.AuthenticationInterval = nValue;
                        }

                        if (rep.FindMember(ndAlarmOfMaxFailedAttempts, nValue, &objChannel))
                        {
                            stDoorLockParam.FailedAlarmSwitch = nValue;
                        }

                        if (rep.FindMember(ndMaxAuthenticationFailedAttempts, nValue, &objChannel))
                        {
                            stDoorLockParam.FailedCounts = nValue;
                        }

                        if (rep.FindMember(ndTamperingDetection, nValue, &objChannel))
                        {
                            stDoorLockParam.TamperDetectSwitch = nValue;
                        }

                    }
                
                    if (rep.HasInValidMember())
                    {
                        optlog.SetOpResult(RE_PARAMETER_ERROR);
                        return rep.SetRespond(0, "The request data error!");
                    }

                    if(memcmp(&stDoorLockParam, &stDoorLockParamBp, sizeof(stDoorLockParam)))
                    {
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DOORLOCK, stDoorLockParam, true);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_DOORLOCK, &stDoorLockParamBp, &stDoorLockParam);
                    }
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeAuthenticationSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_AuthenticationSettings);
    }

    void action_getAuthenticationSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_AuthenticationSettings);
    }

    void action_setAuthenticationSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AuthenticationSettings);
    }

    void action_DoorParameters(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || ACTION_TEST == type || ACTION_Activate == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }
	
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiRangeNode<string> ndDoorName("door_name", 0, 128 - 1);
        ApiRangeNode<unsigned int> ndOpenDuration("open_duration", 1, 255);
        ApiRangeNode<unsigned int> ndDisabilityCardOpenDuration("disability_card_open_duration", 5, 255);
        ApiRangeNode<unsigned int> ndDoorOpenTimeoutAlarm("door_open_timeout_alarm", 1, 255);     
        ApiFixedNode<string, 2> ndDoorMagneticSensorType("door_magnetic_sensor_type", list_of("Normal Close")("Normal Open"), false, 0);
        ApiFixedNode<string, 2> ndExitButtonType("exit_button_type", list_of("Normal Close")("Normal Open"), false, 0);
        ApiFixedNode<string, 2> ndDoorLockStatus("door_lock_status", list_of("Normal Close")("Normal Open"), false, 0);

        int nValue = 0;
        unsigned int u32ChnParamBit = 0;
        string Transfer;
        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[u8Chn], pChannelInfo);
                rep.AddItemsMemberRange(ndDoorName, &channelItem);
                ndOpenDuration.SetDefaultValue(5);
                rep.AddItemsMemberRange(ndOpenDuration, &channelItem, "", "", AutoReply::MODE_R, true, true); 
                ndDisabilityCardOpenDuration.SetDefaultValue(20);
                rep.AddItemsMemberRange(ndDisabilityCardOpenDuration, &channelItem, "", "", AutoReply::MODE_R, true, true); 
                ndDoorOpenTimeoutAlarm.SetDefaultValue(30);
                rep.AddItemsMemberRange(ndDoorOpenTimeoutAlarm, &channelItem, "", "", AutoReply::MODE_R, true, true); 
            
                rep.AddItemsMemberRange(ndDoorMagneticSensorType, &channelItem);
                rep.AddItemsMemberRange(ndExitButtonType, &channelItem);
                rep.AddItemsMemberRange(ndDoorLockStatus, &channelItem);   
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::DoorLockParam_t *pDoorLock = NULL;
            GetStructPtrM(pDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);

            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value objChannelInfo(hl::json::kObjectType);
                    hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                Transfer = pDoorLock->DoorName;
                rep.AddMember(ndDoorName, Transfer, &objChannel);
                rep.AddMember(ndOpenDuration, pDoorLock->DurationTime, &objChannel);
                rep.AddMember(ndDisabilityCardOpenDuration, pDoorLock->DisabilityDurationTime, &objChannel);
                rep.AddMember(ndDoorOpenTimeoutAlarm, pDoorLock->TimeoutAlarm, &objChannel);
                rep.AddMember(ndDoorMagneticSensorType, pDoorLock->MagneticSensorType, &objChannel);
                rep.AddMember(ndExitButtonType, pDoorLock->ExitButtonType, &objChannel);
                rep.AddMember(ndDoorLockStatus, pDoorLock->LockStatus, &objChannel);

                rep.AddMember(vcNdChannel[u8Chn], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_ACCESSCONTROL, atoi(user_name.c_str()), remoteip, "Door Parameters");

            IpcSysJsonPara::DoorLockParam_t stDoorLockParam, stDoorLockParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DOORLOCK, stDoorLockParam);
            rs_memcpy_s(&stDoorLockParamBp, sizeof(IpcSysJsonPara::DoorLockParam_t), &stDoorLockParam, sizeof(IpcSysJsonPara::DoorLockParam_t));

            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            { 
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[u8Chn], bFind, &objChannelInfo);

                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, u8Chn);

                        if (rep.FindMember(ndDoorName, Transfer, &objChannel))
                        {
                            rs_strncpy_s(stDoorLockParam.DoorName, sizeof(stDoorLockParam.DoorName), Transfer.c_str(), sizeof(stDoorLockParam.DoorName) - 1);
                        }
                        if (rep.FindMember(ndOpenDuration, nValue, &objChannel))
                        {
                            stDoorLockParam.DurationTime = nValue;
                        }
                        if (rep.FindMember(ndDisabilityCardOpenDuration, nValue, &objChannel))
                        {
                            stDoorLockParam.DisabilityDurationTime = nValue; 
                        }
                        if (rep.FindMember(ndDoorOpenTimeoutAlarm, nValue, &objChannel))
                        {
                            stDoorLockParam.TimeoutAlarm = nValue;
                        }
                        if (rep.FindMember(ndDoorMagneticSensorType, nValue, &objChannel))
                        {
                            stDoorLockParam.MagneticSensorType = nValue;  
                        }
                        if (rep.FindMember(ndExitButtonType, nValue, &objChannel))
                        {
                            stDoorLockParam.ExitButtonType = nValue;
                        }
                        if (rep.FindMember(ndDoorLockStatus, nValue, &objChannel))
                        {
                            stDoorLockParam.LockStatus = nValue;
                        }
                    }
                
                    if (rep.HasInValidMember())
                    {
                        optlog.SetOpResult(RE_PARAMETER_ERROR);
                        return rep.SetRespond(0, "The request data error!");
                    }

                    if(memcmp(&stDoorLockParam, &stDoorLockParamBp, sizeof(stDoorLockParam)))
                    {
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DOORLOCK, stDoorLockParam, true);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_DOORLOCK, &stDoorLockParamBp, &stDoorLockParam);
                    }
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeDoorParameters(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DoorParameters);
    }

    void action_getDoorParameters(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DoorParameters);
    }

    void action_setDoorParameters(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DoorParameters);
    }

    void action_RS485(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || ACTION_TEST == type || ACTION_Activate == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }
	
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiNode<bool> ndEnable("enable");
        ApiFixedNode<string, 2> ndProtocol("protocol",list_of("Protocol-D")("Protocol-P"),list_of(0)(1));
        ApiFixedNode<string, 1> ndBaudrate("baudrate",list_of("9600"),list_of(9600));
        ApiFixedNode<string, 1> ndDataBit("data_bit",list_of("8"),list_of(8));
        ApiFixedNode<string, 1> ndStopBit("stop_bit",list_of("1"),list_of(1));
        ApiFixedNode<string, 1> ndParity("parity",list_of("None"),list_of(0));
        ApiFixedNode<string, 1> ndAddress("address",list_of("1"),list_of(1));

        int nValue = 0;
        unsigned int u32ChnParamBit = 0;
        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[u8Chn], pChannelInfo);
                rep.AddItemsMemberRange(ndEnable, &channelItem);
                rep.AddItemsMemberRange(ndProtocol, &channelItem);
                rep.AddItemsMemberRange(ndBaudrate, &channelItem);
                rep.AddItemsMemberRange(ndDataBit, &channelItem);
                rep.AddItemsMemberRange(ndStopBit, &channelItem);
                rep.AddItemsMemberRange(ndParity, &channelItem);
                rep.AddItemsMemberRange(ndAddress, &channelItem);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::RS485Param_t *pRS485 = NULL;
            GetStructPtrM(pRS485, IpcSysJsonPara::RS485Param_t, IpcSysJsonPara::TYPE_NETWORK_RS485);
       
            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value objChannelInfo(hl::json::kObjectType);
                    hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                rep.AddMember(ndEnable, pRS485->Enable, &objChannel);
                rep.AddMember(ndProtocol, pRS485->Protocol, &objChannel);
                rep.AddMember(ndBaudrate, pRS485->Baudrate, &objChannel);
                rep.AddMember(ndDataBit, pRS485->DataBit, &objChannel);
                rep.AddMember(ndStopBit, pRS485->StopBit, &objChannel);
                rep.AddMember(ndParity, pRS485->Parity, &objChannel);
                rep.AddMember(ndAddress, pRS485->Address, &objChannel);

                rep.AddMember(vcNdChannel[u8Chn], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_ACCESSCONTROL, atoi(user_name.c_str()), remoteip, "RS-485");

            IpcSysJsonPara::RS485Param_t stRS485Param, stRS485ParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RS485, stRS485Param);
            rs_memcpy_s(&stRS485ParamBp, sizeof(IpcSysJsonPara::RS485Param_t), &stRS485Param, sizeof(IpcSysJsonPara::RS485Param_t));   
            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            { 
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[u8Chn], bFind, &objChannelInfo);

                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, u8Chn);

                        if (rep.FindMember(ndEnable, nValue, &objChannel))
                        {
                            stRS485Param.Enable = nValue;
                        }

                        if (rep.FindMember(ndProtocol, nValue, &objChannel))
                        {
                            stRS485Param.Protocol = nValue; 
                        }

                        if (rep.FindMember(ndBaudrate, nValue, &objChannel))
                        {
                            stRS485Param.Baudrate = nValue;
                        }

                        if (rep.FindMember(ndDataBit, nValue, &objChannel))
                        {
                            stRS485Param.DataBit = nValue;    
                        }

                        if (rep.FindMember(ndStopBit, nValue, &objChannel))
                        {
                            stRS485Param.StopBit = nValue;                      
                        }

                        if (rep.FindMember(ndParity, nValue, &objChannel))
                        {
                            stRS485Param.Parity = nValue;
                        }

                        if (rep.FindMember(ndAddress, nValue, &objChannel))
                        {
                            stRS485Param.Address = nValue;
                        }
                    }
                
                    if (rep.HasInValidMember())
                    {
                        optlog.SetOpResult(RE_PARAMETER_ERROR);
                        return rep.SetRespond(0, "The request data error!");
                    }

                    if(memcmp(&stRS485Param, &stRS485ParamBp, sizeof(stRS485Param)))
                    {
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RS485, stRS485Param, true);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RS485, &stRS485ParamBp, &stRS485Param);
                    }
    
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeRS485(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_RS485);
    }

    void action_getRS485(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_RS485);
    }

    void action_setRS485(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_RS485);
    }

    void action_WiegandSettings(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || ACTION_TEST == type || ACTION_Activate == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }
	
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiNode<bool> ndEnableWiegand("enable_wiegand"); 
        ApiFixedNode<string, 2> ndWiegandDirection("wiegand_direction", list_of("Input"), false, 0);
        
        int nValue = 0;
        unsigned int u32ChnParamBit = 0;
        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, GetMaxChnNum());
            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[u8Chn], pChannelInfo);
                rep.AddItemsMemberRange(ndEnableWiegand, &channelItem);
                rep.AddItemsMemberRange(ndWiegandDirection, &channelItem);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::WiegandParam_t *pWiegand = NULL;
            GetStructPtrM(pWiegand, IpcSysJsonPara::WiegandParam_t, IpcSysJsonPara::TYPE_NETWORK_WIEGAND);
       
            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value objChannelInfo(hl::json::kObjectType);
                    hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                rep.AddMember(ndEnableWiegand, pWiegand->Enable, &objChannel);
                rep.AddMember(ndWiegandDirection, pWiegand->Direction, &objChannel);
            
                rep.AddMember(vcNdChannel[u8Chn], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_ACCESSCONTROL, atoi(user_name.c_str()), remoteip, "Wiegand Settings");

            IpcSysJsonPara::WiegandParam_t stWiegandParam, stWiegandParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIEGAND, stWiegandParam);
            rs_memcpy_s(&stWiegandParamBp, sizeof(IpcSysJsonPara::WiegandParam_t), &stWiegandParam, sizeof(IpcSysJsonPara::WiegandParam_t));

            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            { 
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[u8Chn], bFind, &objChannelInfo);

                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, u8Chn);

                        if (rep.FindMember(ndEnableWiegand, nValue, &objChannel))
                        {
                            stWiegandParam.Enable = nValue;     
                        }

                        if (rep.FindMember(ndWiegandDirection, nValue, &objChannel))
                        {
                            stWiegandParam.Direction = nValue;
                        }
                    }
                
                    if (rep.HasInValidMember())
                    {
                        optlog.SetOpResult(RE_PARAMETER_ERROR);
                        return rep.SetRespond(0, "The request data error!");
                    }

                    if(memcmp(&stWiegandParam, &stWiegandParamBp, sizeof(stWiegandParam)))
                    {
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIEGAND, stWiegandParam, true);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_WIEGAND, &stWiegandParamBp, &stWiegandParam);
                    }
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeWiegandSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_WiegandSettings);
    }

    void action_getWiegandSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_WiegandSettings);
    }

    void action_setWiegandSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_WiegandSettings);
    }

    void action_CardType(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndNFCCard("nfc_card");
        ApiNode<bool> ndMifareCard("mifare_card");
        ApiNode<bool> ndDesfireCard("desfire_card");
        ApiNode<bool> ndFM1208Card("mf1208_card");

        string Transfer;
        int nValue = 0;
        bool bFind = false;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndNFCCard);
            rep.AddMemberRange(ndMifareCard);
            rep.AddMemberRange(ndDesfireCard);
            rep.AddMemberRange(ndFM1208Card);
        }
        else if (type == ACTION_GET)
        {
            rep.AddMember(ndNFCCard, false);
            rep.AddMember(ndMifareCard, false);
            rep.AddMember(ndDesfireCard, false);
            rep.AddMember(ndFM1208Card, false);
        }
        else if (type == ACTION_SET)
        {
            if (rep.FindMember(ndNFCCard, nValue))
            {
                // = nValue;
            }

            if (rep.FindMember(ndMifareCard, nValue))
            {
                // = nValue;
            }

            if (rep.FindMember(ndDesfireCard, nValue))
            {
                // = nValue;
            }

            if (rep.FindMember(ndFM1208Card, nValue))
            {
                // = nValue;
            }

        }
        

        return rep.SetRespond(1);
    }

    void action_RangeCardType(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_CardType);
    }

    void action_GetCardType(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_CardType);
    }

    void action_SetCardType(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_CardType);
    }

    void action_CardSetting(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }
        ApiFixedNode<string, 3> ndCardAuthMode("card_auth_mode", list_of("full_cardNo")("wiegand26")("wiegand34"), list_of(0)(1)(2));

        string Transfer;
        int nValue = 0;
        bool bFind = false;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndCardAuthMode);
        }
        else if (type == ACTION_GET)
        {
            rep.AddMember(ndCardAuthMode, false);
        }
        else if (type == ACTION_SET)
        {
            if (rep.FindMember(ndCardAuthMode, nValue))
            {
                // = nValue;
            }
        }

        return rep.SetRespond(1);
    }

    void action_RangeCardSetting(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_CardSetting);
    }

    void action_GetCardSetting(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_CardSetting);
    }

    void action_SetCardSetting(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_CardSetting);
    }

    void action_UserInformation(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
	{
        HTTP_API_CALL_DBG
		AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

		ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

		ApiObjectNode ndChannelInfo("channel_info");
		vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());

        ApiRangeNode<int> PersonCount("Person", 0, 3000);
		
        ApiRangeNode<int> FaceAddCount("FaceAddCount", 0, 3000);
        ApiRangeNode<int> FaceNotAddCount("FaceNotAddCount", 0, 3000);

		ApiRangeNode<int> CardAddCount("CardAddCount", 0, 3000);
        ApiRangeNode<int> CardNotAddCount("CardNotAddCount", 0, 3000);

        ApiRangeNode<int> EventCount("Event", 0, 150000);

		bool bFind;
		
		if (!rep.IsValid(user_name))
        {
            return;
        }
		
		if(type == ACTION_RANGE)
		{
            rep.AddMember(ndMaxChannel, 1);
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                if (retValue != rep.GetDoc())
                    pChannelInfo = &retValue;
            }
			
			hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[0], pChannelInfo);

			PersonCount.SetDefaultValue(0);
			rep.AddItemsMemberRange(PersonCount, &channelItem, "", "", AutoReply::MODE_R, true, true);

			FaceAddCount.SetDefaultValue(0);
			rep.AddItemsMemberRange(FaceAddCount, &channelItem, "", "", AutoReply::MODE_R, true, true);

			FaceNotAddCount.SetDefaultValue(0);
			rep.AddItemsMemberRange(FaceNotAddCount, &channelItem, "", "", AutoReply::MODE_R, true, true);

			CardAddCount.SetDefaultValue(0);
			rep.AddItemsMemberRange(CardAddCount, &channelItem, "", "", AutoReply::MODE_R, true, true);

			CardNotAddCount.SetDefaultValue(0);
			rep.AddItemsMemberRange(CardNotAddCount, &channelItem, "", "", AutoReply::MODE_R, true, true);
			
			EventCount.SetDefaultValue(0);
			rep.AddItemsMemberRange(EventCount, &channelItem, "", "", AutoReply::MODE_R, true, true);
			
		}
		else if(type == ACTION_GET)
		{
			for (int ch = 0; ch < GetMaxChnNum(); ch++)
			{
				hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
				if (!bFind)
				{
					hl::json::Value objChannelInfo(hl::json::kObjectType);
					hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);

					if (retValue != rep.GetData())
					{
						pChannelInfo = &retValue;
					}
				}
				
	            hl::json::Value objChannel(hl::json::kObjectType);

				if(ACSDBEngine::self())
				{
					AcsDBSearchReq cont{};
					cont.PhotoState = -1;
					cont.CardState = -1;
					cont.Gender = -1;

					do{
						int personcount = ACSDBEngine::self()->getDBUserCount(cont,false);
						rep.AddMember(PersonCount, personcount, &objChannel);
					}while(0);

					do{
						cont.PhotoState = 1;
						int facecount = ACSDBEngine::self()->getDBUserCount(cont,false);
						rep.AddMember(FaceAddCount, facecount, &objChannel);
						cont.PhotoState = -1;
					}while(0);

					do{
						cont.CardState = 1;
						int cardcount = ACSDBEngine::self()->getDBUserCount(cont,false);
						rep.AddMember(CardAddCount, cardcount, &objChannel);
						cont.CardState = -1;
					}while(0);

					do{
						cont.PhotoState = 0;
						int notfacecount = ACSDBEngine::self()->getDBUserCount(cont,false);
						rep.AddMember(FaceNotAddCount, notfacecount, &objChannel);
						cont.PhotoState = -1;
					}while(0);

					do{
						cont.CardState = 0;
						int notcardcount = ACSDBEngine::self()->getDBUserCount(cont,false);
						rep.AddMember(CardNotAddCount, notcardcount, &objChannel);
						cont.CardState = -1;
					}while(0);

                    ACSSnapSearchReq snapuser{};
                    int eventcount = ACSDBEngine::self()->getSnapUserCount(snapuser);
                    rep.AddMember(EventCount, eventcount, &objChannel);
				}
				
				rep.AddMember(vcNdChannel[ch], objChannel, pChannelInfo);
			}
		}
		else if(type == ACTION_SET)
		{

		}
	}

	void action_rangeUserInformation(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
	{
		postWebEvent(info, handle, ACTION_RANGE, AST_AccessUserInfo);
	}

	void action_getUserInformation(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
	{
		postWebEvent(info, handle, ACTION_GET, AST_AccessUserInfo);
	}

	void action_setUserInformation(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
	{
		postWebEvent(info, handle, ACTION_SET, AST_AccessUserInfo);
	}

}

