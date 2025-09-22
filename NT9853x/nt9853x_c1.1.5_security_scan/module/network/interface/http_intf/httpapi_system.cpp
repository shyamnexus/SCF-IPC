#include "flashmanage.h"
#include "sensor_list.h"
#include "dst.h"
#include "log.h"
#include "base64.h"
#include "usermanage.h"
#include "systimemanage.h"
#include "httpapi_optlog.h"
#include "httpapi_common.h"
#include "httpapi_system.h"
#include "httpapi_session.h"
// #include "rsacipher.h"
#include <hl/crypto/pwd.h>
#ifdef __RS_DOME__
#include "fan.h"
#include "dome_ptzctrl.h"
#include "dome_impl.h"
#endif
#if defined(_SUPPORT_INT_V3_)
#include "intelligent.h"
#endif
#ifdef SUPPORT_FACTORYCONFIG_TOKEN
#include "burn_verify.h"
#endif
#if defined(_SUPPORT_CLOUDSTORAGE_)
#include "dropbox.h"
#endif
#include "unixsocket.h"
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
#include "privacyzone.h"
#endif
#ifdef _SUPPORT_THERMAL_
#include "thermalmanage.h"
#endif
#include "rsapplyparams.h"
#if defined(_SDK_SC335X_16M_)
#include "timerpool.h"
#endif
#include "json_param_manage.h"
// #include <dev_cloud/dev_auth_service.h>
#include "NewEventAlarm.h"
#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
#include "voicebroadcast.h"
#endif
#ifdef _SUPPORT_AUTO_MAINTENANCE_
#include "automaintenance.h"
#endif
#include "product_category_manage.h"
#include "disarmmanage.h"
#include "sdkcp_api.h"
#include "pub_customer.h"
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
#include "opteemanage.h"
#endif
namespace mini_http
{
    int factoryConfigValue; 

    /************************For factory settings************************/
    
    void action_factoryConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &head, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);
        if (ACTION_SET == type && !UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        if(!rep.IsRevValueValid(type))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        ApiRangeNode<string> ndOrderDeviceID("OrderDeviceID", 0, 64); 
        ApiRangeNode<string> ndTranscationID("TranscationID", 0, 64);
        ApiRangeNode<string> ndDeviceType("device_type", 0, 64);            
        ApiRangeNode<string> ndFunctionCode("function_code", 0, 64);        
        ApiRangeNode<string> ndCustomType("custom_type", 0, 64);            
        ApiRangeNode<string> ndTelnetEnable("telnet_enable", 0, 64);        // Telnet
        ApiRangeNode<string> ndEsataEnable("esata_enable", 0, 64);          
        ApiRangeNode<string> ndBoardId("board_id", 0, 64);                  // Board ID
        ApiRangeNode<string> ndProductType("ipc_product_type", 0, 64);      
        ApiRangeNode<string> ndKeyId("key_id", 0, 64);                      // Key ID
        ApiRangeNode<string> ndDeviceName("device_name", 0, 64);            
        ApiRangeNode<string> ndMainBoardName("mainboard_name", 0, 64);      
        ApiRangeNode<string> ndLanguageSupport("language_support", 0, 64);  
        ApiRangeNode<string> ndLanguage("language", 0, 64);                 
        ApiRangeNode<string> ndDiskAllocation("disk_allocation", 0, 64);    
        ApiRangeNode<string> ndDeviceID("DeviceID", 0, 32);                 
        ApiRangeNode<string> ndProductCode("product_code", 0, 64);          
        ApiRangeNode<string> ndAlarmOutputNum("alarm_output_count", 0, 64); 
        ApiRangeNode<string> ndVideoFormat("video_format", 0, 64);          
        ApiRangeNode<string> ndAlarmInputNum("alarm_input_count", 0, 64);   
        ApiRangeNode<string> ndPoePower("poe_power", 0, 64);                
        ApiRangeNode<string> ndAudioNum("audio_count", 0, 64);              
        ApiRangeNode<string> ndHddGroupEnable("hddgroup_enable", 0, 64);    
        ApiRangeNode<string> ndSerialEnable("serial_enable", 0, 64);        
        ApiRangeNode<string> ndPoePowerFlag("poe_power_flag", 0, 64);       
        ApiRangeNode<string> ndPushType("push_type", 0, 64);                
        ApiRangeNode<string> ndRSCloudId("rs_cloud_info", 0, 64);           
        ApiRangeNode<string> ndP2pId("p2p_id", 0, 4096); // P2P ID
        ApiRangeNode<string> ndMac("mac", 0, 4096);                     
        ApiRangeNode<string> ndUUID("uuid", 0, 1024);                   
        ApiRangeNode<string> ndSN("SN", 0, 32);                         
        ApiRangeNode<string> ndCoreNumber("CoreNumber", 0, 64);         
        ApiRangeNode<string> ndElectronicTag("ElectronicTag", 0, 2048); 
        ApiRangeNode<string> ndCloudcert("cloud_certinfo", 0, 64);      
        ApiRangeNode<string> ndHwpucert("hwpu_certinfo", 0, 64);        
        
        ApiRangeNode<string> ndAttached("attached_values");                           
        ApiRangeNode<string> ndHardwareFunc("hardware_func", 0, 4096);                
        ApiRangeNode<string> ndRotationAngle("rotation_angle", 0, 32);                
        ApiRangeNode<string> ndRSRouteDomainSuffix("iot_route_domain_suffix", 0, 64); 
        ApiRangeNode<string> ndRSIotId("iot_id", 0, 32);                              // IOT ID
        
        
        ApiRangeNode<string> ndCloudProductCode("ipc_product_code", 0, 32);           
        ApiRangeNode<string> ndCloudCustomerCode("customer_code", 0, 32);           

        std::list<std::string> SensorStrList;
        std::list<int> SensorSubscirptList;
        RS_S8 SensorStr[64] = {0};
        for (RS_S32 i = 0; i < GetSensorIndex("SSMAX"); i++)
        {
            rs_memset_s(SensorStr, sizeof(SensorStr), 0, sizeof(SensorStr));
            GetSensorStr(SensorStr, i);
            if (i == SENSOR_SC2235_2M)
            {
                rs_memset_s(SensorStr, sizeof(SensorStr), 0, sizeof(SensorStr));
                rs_memcpy_s(SensorStr, sizeof(SensorStr), "SC2235", sizeof("SC2235"));
            }
            else if (i == SENSOR_SC2315_2M)
            {
                rs_memset_s(SensorStr, sizeof(SensorStr), 0, sizeof(SensorStr));
                rs_memcpy_s(SensorStr, sizeof(SensorStr), "SC2315", sizeof("SC2315"));
            }
            else if (i == SENSOR_SC5235)
            {
                rs_memset_s(SensorStr, sizeof(SensorStr), 0, sizeof(SensorStr));
                rs_memcpy_s(SensorStr, sizeof(SensorStr), "SC5235", sizeof("SC5235"));
            }

            SensorStrList.push_back(SensorStr);
            SensorSubscirptList.push_back(i);
        }
        ApiFixedNode<string, 2> ndUseFuncFlag("UseFuncFlag", list_of("False")("True"), list_of(0)(1));
        ApiFixedNode<string, 2> ndSDCardFunc("SDCardFunc", list_of("Not_Support")("Support"), list_of(0)(1));
        ApiFixedNode<string, 2> ndReSetButtonFunc("ReSetButtonFunc", list_of("Not_Support")("Support"), list_of(0)(1));
        ApiFixedNode<string, 4> ndAudioInFunc("AudioInFunc", list_of("Not_Support")("Line_In")("Mic_In")("Mic_Line"), list_of(0)(1)(2)(3));
        ApiFixedNode<string, 4> ndAudioOutFunc("AudioOutFunc", list_of("Not_Support")("Line_Out")("Horn")("Horn_Line"), list_of(0)(1)(2)(3));
        ApiFixedNode<string, 2> ndAFFunc("AFFunc", list_of("Not_Support")("Support"), list_of(0)(1));

        ApiFixedNode<string, 2> ndRockerFunc("RockerFunc", list_of("Not_Support")("Support"), list_of(0)(1)); //

        ApiFixedNode<string, 2> ndIRISFunc("IRISFunc", list_of("Not_Support")("Support"), list_of(0)(1));
        ApiFixedNode<string, 2> ndBox485Func("Box485Func", list_of("Not_Support")("Support"), list_of(0)(1));
        ApiFixedNode<string, 2> ndIRCutFunc("IRCutFunc", list_of("Not_Support")("Support"), list_of(0)(1));
        ApiFixedNode<string, 2> ndPirFunc("PirFunc", list_of("Not_Support")("Support"), list_of(0)(1));
        ApiFixedNode<string, 3> ndPhotosensoFunc("PhotosensoFunc", list_of("Not_Support")("Support_GPIO")("Support_adc"), list_of(0)(1)(2)); //
        ApiFixedNode<string, 3> ndDFFunc("DFFunc", list_of("Not_Support")("Support_Slow_Zoom")("Support_Fast_Zoom"), list_of(0)(1)(2));      //

        ApiFixedNode<string, 2> ndWifiFunc("WifiFunc", list_of("Not_Support")("Support"), list_of(0)(1));
        ApiFixedNode<string, 3> ndIOAlarmOutFunc("IOAlarmOutFunc", list_of("Not_Support")("Support_One_Group")("Support_Two_Groups"), list_of(0)(1)(2));
        ApiFixedNode<string, 3> ndIOAlarmInFunc("IOAlarmInFunc", list_of("Not_Support")("Support_One_Group")("Support_Two_Groups"), list_of(0)(1)(2));
        ApiFixedNode<string, 3> ndLensModeFunc("LensModeFunc", list_of("Prime_Lens")("Automatic_Zoom_Lens")("Manual_Zoom_Lens"), list_of(0)(1)(2));
        ApiFixedNode<string, 128> ndSenSorFunc("SensorTypeFunc", SensorStrList, SensorSubscirptList);

        ApiFixedNode<string, 2> ndWhiteLightFunc("WhiteLightFunc", list_of("Not_Support")("Support"), list_of(0)(1));          
        ApiFixedNode<string, 3> ndWhiteLightTypeFunc("WhiteLightTypeFunc", list_of("GPIO")("PWM0")("PWM1"), list_of(0)(1)(2)); 

        ApiFixedNode<string, 2> ndWarmLightFunc("WarmLightFunc", list_of("Not_Support")("Support"), list_of(0)(1));                                  
        ApiFixedNode<string, 5> ndWarmLightTypeFunc("WarmLightTypeFunc", list_of("GPIO")("PWM0")("PWM1")("PWM2")("PWM3"), list_of(0)(1)(2)(3)(4));   
        ApiFixedNode<string, 5> ndWarmLightType2Func("WarmLight2TypeFunc", list_of("GPIO")("PWM0")("PWM1")("PWM2")("PWM3"), list_of(0)(1)(2)(3)(4)); 

        ApiFixedNode<string, 3> ndLEDFunc("LEDFunc", list_of("Not_Support")("Support_One_Group")("Support_Two_Groups"), list_of(0)(1)(2)); 
        ApiFixedNode<string, 3> ndLED1TypeFunc("LED1TypeFunc", list_of("GPIO")("PWM0")("PWM1"), list_of(0)(1)(2));                         
        ApiFixedNode<string, 3> ndLED2TypeFunc("LED2TypeFunc", list_of("GPIO")("PWM0")("PWM1"), list_of(0)(1)(2));                         

        ApiFixedNode<string, 2> ndEnforLightFunc("EnforcerLightFunc", list_of("Not_Support")("Support"), list_of(0)(1));    
        ApiFixedNode<string, 2> ndEnforLightTypeMode("EnforcerLightTypeFunc", list_of("Red&Blue")("White"), list_of(0)(1)); 

        ApiNode<bool> ndNeedBurnVerifyKey("need_burn_verify_key"); 
        ApiRangeNode<string> ndRsakey("rsa_public_key", 0, 1024);
        ApiRangeNode<string> ndDatekey("database_key", 0, 1024);
        ApiRangeNode<string> ndSshkey("openssh_private_key", 0, 1024);

        ApiFixedNode<string, LEN_FACTORY_MAX> ndLenFactoryFunc("LenFactoryFunc");
        ndLenFactoryFunc.AddValue("FUGUANG", LEN_FACTORY_FUGUANG);
        ndLenFactoryFunc.AddValue("YUTONG", LEN_FACTORY_YUTONG);
        ndLenFactoryFunc.AddValue("FUKETE", LEN_FACTORY_FUTEKE);
        ndLenFactoryFunc.AddValue("KAILI", LEN_FACTORY_KAILI);
        ndLenFactoryFunc.AddValue("LIDING", LEN_FACTORY_LIDING);

        
        ApiFixedNode<string, LEN_MAX> ndLenTypeFunc("LenTypeFunc");
        ndLenTypeFunc.AddValue("FOCtek:D14-0622-IR-5MP-EE", LEN_D14_0622);
        ndLenTypeFunc.AddValue("HD027135FB.IR-MFZ2.1(2MP)", LEN_HD027135FB);
        ndLenTypeFunc.AddValue("YT3005-B3+H50+IR0109", LEN_YT3005_B3_H50);
        ndLenTypeFunc.AddValue("IR03312FB.IR-MFZ2.0(4K)", LEN_IR03312FB);
        ndLenTypeFunc.AddValue("YTM0622FB.IR-JZ", LEN_YTM0622FB);
        ndLenTypeFunc.AddValue("YT-3017FB.IR-JZ-2MP", LEN_YT_3017FB);
        ndLenTypeFunc.AddValue("YT3013FB.IR-JZ-2MP", LEN_YT3013FB);
        ndLenTypeFunc.AddValue("HD003135FB.IR-MFZ2.1-1", LEN_HD03135FB);
        ndLenTypeFunc.AddValue("YT30021FB.IR-JZ-3MP", LEN_YT30021FB);
        ndLenTypeFunc.AddValue("LK77-D-6100-J04", LEN_LK77_D2812);
        ndLenTypeFunc.AddValue("3MP/5MP FG20030", LEN_FG20030_2808A);
        ndLenTypeFunc.AddValue("YT30031FB.IR-JZ-DK-2MP+H146", LEN_YT30031FB);
        ndLenTypeFunc.AddValue("YT30028FB.IR-JZ-DK+H146+IR0109", LEN_YT30028FB);
        ndLenTypeFunc.AddValue("YT30035FB.IR-JZ-4MP+H157+IR0510", LEN_YT30035FB);
        ndLenTypeFunc.AddValue("YT30033FB.IR-JZ-4MP+H157+IR0510", LEN_YT30033FB);
        ndLenTypeFunc.AddValue("E5522A-R1+IR+2MP", LEN_LDE5522A);
        ndLenTypeFunc.AddValue("YT50020", LEN_YT50020);
        ndLenTypeFunc.AddValue("FG20180AD", LEN_FG20180AD);

        vector<ApiRangeNode<string>> nodeVec;
        nodeVec.reserve(128);
        nodeVec.push_back(ndOrderDeviceID);
        nodeVec.push_back(ndTranscationID);
        nodeVec.push_back(ndDeviceType);
        nodeVec.push_back(ndFunctionCode);
        nodeVec.push_back(ndCustomType);
        nodeVec.push_back(ndTelnetEnable);
        nodeVec.push_back(ndEsataEnable);
        nodeVec.push_back(ndBoardId);
        nodeVec.push_back(ndProductType);
        nodeVec.push_back(ndKeyId);
        nodeVec.push_back(ndDeviceName);
        nodeVec.push_back(ndMainBoardName);
        nodeVec.push_back(ndLanguageSupport);
        nodeVec.push_back(ndLanguage);
        nodeVec.push_back(ndDiskAllocation);
        nodeVec.push_back(ndDeviceID);
        nodeVec.push_back(ndProductCode);
        nodeVec.push_back(ndAlarmOutputNum);
        nodeVec.push_back(ndVideoFormat);
        nodeVec.push_back(ndAlarmInputNum);
        nodeVec.push_back(ndPoePower);
        nodeVec.push_back(ndPoePowerFlag);
        nodeVec.push_back(ndAudioNum);
        nodeVec.push_back(ndHddGroupEnable);
        nodeVec.push_back(ndP2pId);
        nodeVec.push_back(ndMac);
        nodeVec.push_back(ndUUID);
        nodeVec.push_back(ndSN);
        nodeVec.push_back(ndAttached);
        nodeVec.push_back(ndSerialEnable);
        nodeVec.push_back(ndPushType);
        nodeVec.push_back(ndCoreNumber);
        nodeVec.push_back(ndElectronicTag);
        nodeVec.push_back(ndCloudcert);
        nodeVec.push_back(ndHwpucert);
        nodeVec.push_back(ndHardwareFunc);
        nodeVec.push_back(ndRotationAngle);
        nodeVec.push_back(ndRSRouteDomainSuffix);
        nodeVec.push_back(ndRSIotId);
        nodeVec.push_back(ndRSCloudId);
		nodeVec.push_back(ndCloudProductCode);
		nodeVec.push_back(ndCloudCustomerCode);
        nodeVec.push_back(ndRsakey);
        nodeVec.push_back(ndDatekey);
        nodeVec.push_back(ndSshkey);
        // nodeVec.push_back(ndRSIotPrivateKey);
        // nodeVec.push_back(ndRSIotCert);

        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        string Transfer;
        string tutkID_Apart;
        string tutkID_Bpart;

        RS_U8 SupportParamNode[16] = {0};

        ReadOnlyparam_t stReadOnlyparam;
        if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) != RS_TRUE)
        {
            rep.SetHttpCodeRespond(500);
            return rep.SetRespond(0, "read param error ...");
        }

        SET_BIT(SupportParamNode, ORDERDEVICEID);
        SET_BIT(SupportParamNode, TRANSCATIONID);
        SET_BIT(SupportParamNode, UUID);

        SET_BIT(SupportParamNode, DEVICETYPE);
        SET_BIT(SupportParamNode, DEVICENAME);
        SET_BIT(SupportParamNode, MAINBOARDNAME);
        SET_BIT(SupportParamNode, LANGUAGE);
        SET_BIT(SupportParamNode, PUSHTYPE);
        SET_BIT(SupportParamNode, FUNCTIONCODE);
        SET_BIT(SupportParamNode, P2PID);
        SET_BIT(SupportParamNode, MAC);
#ifdef _UI_5_0_
        SET_BIT(SupportParamNode, HARDWAREFUNC);
#endif
        SET_BIT(SupportParamNode, PRODUCTTYPE);
        SET_BIT(SupportParamNode, SN);
        SET_BIT(SupportParamNode, DEVICEID);
        SET_BIT(SupportParamNode, CUSTOMTYPE);
        SET_BIT(SupportParamNode, ROTATIONANGLE);

        SET_BIT(SupportParamNode, ATTACHEDVALUES);
        SET_BIT(SupportParamNode, RSROUTEDOMAINSUFFIX);
        SET_BIT(SupportParamNode, RSIOTID);
        SET_BIT(SupportParamNode, RSCLOUDID);

		SET_BIT(SupportParamNode, CLOUDPRODUCTCODE);
		SET_BIT(SupportParamNode, CLOUDCUSTOMERCODE);
		SET_BIT(SupportParamNode, VIDEOFORMAT);
        SET_BIT(SupportParamNode, RSPUBLICKEY);
        SET_BIT(SupportParamNode, DATABASEKEY);
        SET_BIT(SupportParamNode, OPENSSHPRIVATEKEY);

        ApiObjectNode attachedValuesObj("attached_values");
        ApiArrayNode p2pIdAttachedArray(ndP2pId.ObjName(), 0, 4096);
        vector<string> strList = {
        	"simplified Chinese", "traditional Chinese", "Czech", "Danish", "English", "Finnish", "French",
            "German", "Greek", "Hebrew", "Hungarian", "Italian", "Japanese", "Polish", "Portuguese", "Russian",
            "Spanish", "Thai", "Slovenian", "Romanian", "Bulgarian", "Arabic", "Indian", "Vietnamese", "Dutch",
            "Turkish", "Persian", "Swedish", "Korean", "Indonesian", "Portuguese (Brazil)", "Flemish", "Ukraine",
            "Slovensky"};

        list<string> language_list;
        for (int i = 0; i < LANGUAGE_MAX; i++)
            language_list.push_back(strList[i]);

        ApiFixedNode<string, LANGUAGE_MAX> ndLanguageSupportItem("", language_list, false, 0);
        ApiArrayNode languageSupport_items(ndLanguageSupport.ObjName(), 0, 4096);

        if (type == ACTION_GET)
        {
            IpcSysJsonPara::P2PParam_t stP2pParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, stP2pParam);
            CLR_BIT(SupportParamNode, RSPUBLICKEY);
            CLR_BIT(SupportParamNode, DATABASEKEY);
            CLR_BIT(SupportParamNode, OPENSSHPRIVATEKEY);
            if (memcmp(stReadOnlyparam.KeyUsedMagic, KEY_USED_MAGIC, sizeof(KEY_USED_MAGIC)))
            {
                stReadOnlyparam.KeyUsedMagic[15] = '\0';
                for (int i = 0; i < FACTORYMAX; i++)
                {
                    if (CHK_BIT(SupportParamNode, i))
                    {
                        SET_BIT(stReadOnlyparam.factoryBurnedMask, i);
                    }
                }
            }

            for (int curNd = 0; curNd < FACTORYMAX; curNd++)
            {
                if (!CHK_BIT(SupportParamNode, curNd))
                {
                    DEBUG("param<%s> don't support ...", nodeVec[curNd].ObjName().c_str());
                    continue;
                }

                if (CHK_BIT(stReadOnlyparam.factoryBurnedMask, curNd) && curNd != LANGUAGESUPPORT && curNd != ATTACHEDVALUES && curNd != BOARDID && curNd != KEYID && curNd != MAC && curNd != HARDWAREFUNC && curNd != ROTATIONANGLE && curNd != PUSHTYPE && curNd != CLOUDPRODUCTCODE && curNd != ATTACHEDVALUES && curNd != VIDEOFORMAT)
                {
                    Transfer.clear();
                    Transfer = "";
                    rep.AddMember(nodeVec[curNd], Transfer);
                    DEBUG("param<%s> is not setting yet ...", nodeVec[curNd].ObjName().c_str());
                    continue;
                }

                switch (curNd)
                {
                case ORDERDEVICEID:
                {
                    Transfer.clear();
                    Transfer = (char *)stReadOnlyparam.OrderDeviceId;  
                }
                break;
                case TRANSCATIONID:
                {
                    Transfer.clear();
                    Transfer = (char *)stReadOnlyparam.TranscationID;
                }
                break;
                case DEVICETYPE:
                {
                    Transfer.clear();
                    Transfer = (char *)stReadOnlyparam.DeviceType;
                }
                break;
                case FUNCTIONCODE:
                {
                    U64 functioncode = 0;
                    char codebuf[64] = {0};
                    StrtoU64(stReadOnlyparam.FunctionCode, functioncode);
                    rs_sprintf_s(codebuf, sizeof(codebuf), "%llu", functioncode);
                    string codestr(codebuf);
                    Transfer.clear();
                    Transfer = codestr;
                }
                break;
                case CUSTOMTYPE:
                {
                    Transfer.clear();
                    Transfer = (char *)stReadOnlyparam.CustomType;
                }
                break;
                // case TELNETENABLE:
                // {
                //     factoryConfigValue = stReadOnlyparam.TelnetSwitch;
                //     Transfer.clear();
                //     Transfer = (1 == factoryConfigValue) ? "true" : "false";
                // }
                // break;
                case ESATAENABLE:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case BOARDID:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case PRODUCTTYPE:
                {
                    Transfer.clear();
                    Transfer = (char *)stReadOnlyparam.ProductType;
                }
                break;
                case KEYID:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case DEVICENAME:
                {
                    Transfer.clear();
                    Transfer = (char *)stReadOnlyparam.DeviceName;
                }
                break;
                case MAINBOARDNAME:
                {
                    Transfer.clear();
                    Transfer = (char *)stReadOnlyparam.MainBoardType;
                }
                break;
                case LANGUAGE:
                {
                    if ((cpstFuncSwitch->CurLanguage >= 0) &&
                        (cpstFuncSwitch->CurLanguage < LANGUAGE_MAX))
                    {
                        Transfer.clear();
                        Transfer = strList[cpstFuncSwitch->CurLanguage];
                    }
                    else
                    {
                        Transfer.clear();
                        Transfer = "";
                    }
                }
                break;
                case DISKALLOCATION:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case DEVICEID:
                {
                    if (stReadOnlyparam.serialNum[0] == 0xff)
                    {
                        Transfer.clear();
                        Transfer = "";
                    }
                    else
                    {
                        Transfer.clear();
                        Transfer = stReadOnlyparam.serialNum;
                    }
                }
                break;
                case PRODUCTCODE:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case ALARMOUTPUTNUM:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case VIDEOFORMAT:
                {
                    Transfer.clear();
					Transfer = (0 == cpstFuncSwitch->NTSCFormat) ? "PAL" : "NTSC";
                }
                break;
                case ALARMINPUTNUM:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case POEPOWER:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case POEPOWERFLAG:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case AUDIONUM:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case HDDGROUPENABLE:
                {
                    Transfer.clear();
                    Transfer = "";
                }
                break;
                case P2PID:
                {
                    if (stP2pParam.Uid[0] == 0xff)
                    {
                        Transfer.clear();
                        Transfer = "";
                    }
                    else
                    {
                        Transfer.clear();
                        Transfer = stP2pParam.Uid;
                    }
                }
                break;
                case MAC:
                {
                    char stringTmp[64] = {0};
                    Transfer.clear();
                    if (stReadOnlyparam.MacAddr[0] == 0x00 && stReadOnlyparam.MacAddr[1] == 0x11 && stReadOnlyparam.MacAddr[2] == 0x22 &&
                        stReadOnlyparam.MacAddr[3] == 0x33 && stReadOnlyparam.MacAddr[4] == 0x44 && stReadOnlyparam.MacAddr[5] == 0x55)
                    {
                        Transfer = "";
                    }
                    else
                    {
                        rs_sprintf_s(stringTmp, sizeof(stringTmp), "%02X:%02X:%02X:%02X:%02X:%02X",
                                     (stReadOnlyparam.MacAddr[0] & 0xFF), (stReadOnlyparam.MacAddr[1] & 0xFF),
                                     (stReadOnlyparam.MacAddr[2] & 0xFF), (stReadOnlyparam.MacAddr[3] & 0xFF),
                                     (stReadOnlyparam.MacAddr[4] & 0xFF), (stReadOnlyparam.MacAddr[5] & 0xFF));
                        Transfer = stringTmp;
                    }
                }
                break;
                case UUID:
                {
                    if ((stReadOnlyparam.UUID[0] == 0xff) || (stReadOnlyparam.PrivateKey[0] == 0xff))
                    {
                        Transfer.clear();
                        Transfer = "";
                    }
                    else
                    {
                        Transfer.clear();
                        Transfer = (char *)stReadOnlyparam.UUID;
                    }
                    printf("\033[47;31m   [%s, %d]  TTT==>UUID:%s---------  \033[0m \n",__func__, __LINE__, stReadOnlyparam.UUID);
                }
                break;
                case SN:
                {
                    const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
                    GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
                    if (pstKeyParam->ServiceIDEx[0] == 0xff)
                    {
                        Transfer.clear();
                        Transfer = "";
                    }
                    else
                    {
						char tmpSn[33]={0};
						rs_memcpy_s(tmpSn, sizeof(tmpSn)-1, pstKeyParam->ServiceIDEx, sizeof(pstKeyParam->ServiceIDEx));
						Transfer.clear();Transfer = tmpSn;
                    }
                }
                break;
                case SERIALENABLE:
                {
                    factoryConfigValue = stReadOnlyparam.SerialSwitch;
                    Transfer.clear();
                    Transfer = (1 == factoryConfigValue) ? "true" : "false";
                }
                break;
                case PUSHTYPE:
                {
#ifdef _SUPPORT_NETWORK_P2PPUSH_
                    if (pCMainThread()->GetP2pType(&stP2pParam) == P2P_INVALID)
                    {
                        Transfer = "no_config";
                    }
                    else if (pCMainThread()->GetP2pType(&stP2pParam) == P2P_RST_TUTK)
                    {
                        Transfer = "tutk_push";
                    }

#ifdef _SUPPORT_RSPUSH_
                    else if (pCMainThread()->CheckUUIDKey())
                    {
                        Transfer = "RS_push";
                    }
#endif
                    else
                    {
                        Transfer = "baidu_push";
                    }

#ifdef _SUPPORT_RSP2P_
                    if (strlen((char *)stReadOnlyparam.rsIotId) > 10 && verifyArray(stReadOnlyparam.rsIotId[0])) 
                    {
                        Transfer = "RS_push";
                    }
#endif
#endif
                }
                break;
                case ROTATIONANGLE:
                {
                    Transfer.clear();
                    if (cpstFuncSwitch->IsNeedFlip == RS_TRUE)
                    {
                        stReadOnlyparam.AngleRotation = (stReadOnlyparam.AngleRotation + 2) % 4; 
                    }
                    if (stReadOnlyparam.AngleRotation == 0)
                    {
                        Transfer = "0";
                    }
                    else if (stReadOnlyparam.AngleRotation == 2)
                    {
                        Transfer = "180";
                    }
                    else
                    {
                        Transfer = "";
                    }
                }
                break;
#ifdef _SUPPORT_RSP2P_
                case RSROUTEDOMAINSUFFIX:
                {
                    Transfer.clear();
                    Transfer = (RS_S8 *)stReadOnlyparam.rsRouteDomainSuffix;
                }
                break;
                case RSIOTID:
                {
                    Transfer.clear();
                    char iotidstr[32] = {0};
                    rs_strncpy_s(iotidstr, sizeof(iotidstr), (char *)stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId) - 1);
                    Transfer = IsInvalidchar(iotidstr, sizeof(iotidstr)) ? "" : iotidstr;
                }
                break;
#endif
#ifdef _SUPPORT_RS_CLOUD_
                case RSCLOUDID:
                {
                    Transfer.clear();
                    char rsCloudIdStr[128] = {0};
                    rs_strncpy_s(rsCloudIdStr, sizeof(rsCloudIdStr), (char *)stReadOnlyparam.CloudId, sizeof(stReadOnlyparam.CloudId) - 1);
                    Transfer = IsInvalidchar(rsCloudIdStr, sizeof(rsCloudIdStr)) ? "" : rsCloudIdStr;
                }
                break;
#endif
                case CLOUDPRODUCTCODE:
                {
                    Transfer.clear();
                    char CloudProductCodeStr[32] = {0};
					
				    if(strlen(stReadOnlyparam.ProductCode))
					{
						rs_strncpy_s(CloudProductCodeStr, sizeof(CloudProductCodeStr), (char *)stReadOnlyparam.ProductCode, sizeof(stReadOnlyparam.ProductCode) - 1);
						Transfer = IsInvalidchar(CloudProductCodeStr, sizeof(CloudProductCodeStr)) ? "" : CloudProductCodeStr;
					}
					else
					{
						Transfer = "";
					}
                }
				break;
				case CLOUDCUSTOMERCODE:
				{
					Transfer.clear();
                    char CloudCustomerCodeStr[128] = {0};
					
					if(strlen(stReadOnlyparam.CustomerCode))
					{
						rs_strncpy_s(CloudCustomerCodeStr, sizeof(CloudCustomerCodeStr), (char *)stReadOnlyparam.CustomerCode, sizeof(CloudCustomerCodeStr) - 1);
						Transfer = IsInvalidchar(CloudCustomerCodeStr, sizeof(CloudCustomerCodeStr)) ? "" : CloudCustomerCodeStr;
					}
					else
					{
						Transfer = "";
					}
				}
				break;
                default:
                    break;
                }

                if (curNd == LANGUAGESUPPORT)
                {
                    hl::json::Value languageSupport_Array(hl::json::kArrayType);
                    if (!CHK_BIT(stReadOnlyparam.factoryBurnedMask, LANGUAGESUPPORT))
                    {
                        for (int i = 0; i < LANGUAGE_MAX; i++)
                        {
                            if (i < LANGUAGE_UKRAINIAN)
                            {
                                if (CHK_BIT_UNINT(&cpstFuncSwitch->LanguageMask, i))
                                {
                                    rep.AddMember(ndLanguageSupportItem, i, &languageSupport_Array);
                                }
                            }
                            else
                            {
                                if (CHK_BIT_UNINT(&cpstFuncSwitch->LanguageMaskExtend, i - LANGUAGE_UKRAINIAN))
                                {
                                    rep.AddMember(ndLanguageSupportItem, i, &languageSupport_Array);
                                }
                            }
                        }
                    }
                    rep.AddMember(languageSupport_items, ndLanguageSupportItem, languageSupport_Array);
                }
                else if (curNd == ATTACHEDVALUES)
                {
                    /*Transfer = "";
                    ApiRangeNode<string> emptyItemObj("");
                    hl::json::Value AttachedValue_obj(hl::json::kObjectType);
                    if (CHK_BIT(SupportParamNode, P2PID))
                    {
                        hl::json::Value P2pId_Array(hl::json::kArrayType);
                        if (!CHK_BIT(stReadOnlyparam.factoryBurnedMask, P2PID))
                        {
                            rep.AddMember(emptyItemObj, Transfer, &P2pId_Array);
                        }
                        rep.AddMember(p2pIdAttachedArray, P2pId_Array, &AttachedValue_obj);
                    }
                    rep.AddMember(ndAttached, AttachedValue_obj);*/
#ifdef _SUPPORT_RSP2P_
                    Transfer = "";
                    ApiRangeNode<string> emptyItemObj("", 0, 1);
                    hl::json::Value iot_Array(hl::json::kArrayType);
                    ApiObjectNode AttachedArray(ndRSIotId.ObjName());
                    hl::json::Value AttachedValue_obj(hl::json::kObjectType);

                    IpcSysJsonPara::Rsp2pFlashParam_t stRsp2pFlashParam = {0};
                    IpcSysJsonPara::Rsp2pIotParam_t stRsp2pIotParam = {0};

                    int enclen = 0, declen = 0;
                    FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &stRsp2pFlashParam, sizeof(IpcSysJsonPara::Rsp2pFlashParam_t));
                    enclen = hl::crypto::aes_256_gcm::encrypt_out_len(sizeof(stRsp2pFlashParam.Rsp2pIotParamSet.param));
                    declen = sizeof(stRsp2pFlashParam.Rsp2pIotParamSet.param);
                    if (declen == hl::crypto::aes_256_gcm::decrypt(stRsp2pFlashParam.Rsp2pIotParamSet.key, GCM_KEY_LEN,
                                                                   stRsp2pFlashParam.Rsp2pIotParamSet.databuf, enclen,
                                                                   &stRsp2pIotParam.param, declen))
                    {
                        if (stRsp2pIotParam.param.RSIotPrivateKeySize > 0)
                            Transfer = "*";
                        else
                            Transfer = "";
                        rep.AddMember(emptyItemObj, Transfer, &iot_Array);
                        Transfer.clear();

                        if (stRsp2pIotParam.param.RSIotCertSize > 0)
                            Transfer = "*";
                        else
                            Transfer = "";
                        rep.AddMember(emptyItemObj, Transfer, &iot_Array);
                        Transfer.clear();

                        rep.AddMember(AttachedArray, iot_Array, &AttachedValue_obj);
                    }
                    else
                    {
                        Transfer = "";
                        rep.AddMember(emptyItemObj, Transfer, &iot_Array);
                        rep.AddMember(emptyItemObj, Transfer, &iot_Array);
                        rep.AddMember(AttachedArray, iot_Array, &AttachedValue_obj);
                    }

#ifdef _SUPPORT_RS_CLOUD_
                    hl::json::Value rs_cloud_Array(hl::json::kArrayType);
                    ApiObjectNode rsCloudIdArray(ndRSCloudId.ObjName());
                    if (strlen(stReadOnlyparam.CloudIdSecret) > 0)
                        Transfer = "*";
                    else
                        Transfer = "";
                    rep.AddMember(emptyItemObj, Transfer, &rs_cloud_Array);
                    rep.AddMember(rsCloudIdArray, rs_cloud_Array, &AttachedValue_obj);
#endif

                    rep.AddMember(attachedValuesObj, AttachedValue_obj);

#endif
                }
                else if (curNd == HARDWAREFUNC)
                {
#ifdef _UI_5_0_
                    if (stReadOnlyparam.FunctionParam.SDCardFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.SDCardFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.ReSetButtonFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.ReSetButtonFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.AudioInFunc > 3)
                    {
                        stReadOnlyparam.FunctionParam.AudioInFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.AudioOutFunc > 3)
                    {
                        stReadOnlyparam.FunctionParam.AudioOutFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.AFFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.AFFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.IRISFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.IRISFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.Box485Func > 1)
                    {
                        stReadOnlyparam.FunctionParam.Box485Func = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.IRCutFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.IRCutFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.PirFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.PirFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.PhotosensoFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.PhotosensoFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.DFFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.DFFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.WifiFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.WifiFunc = 0;
                    }

                    if (stReadOnlyparam.FunctionParam.IOAlarmOutFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.IOAlarmOutFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.IOAlarmInFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.IOAlarmInFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.SensorTypeFunc > SENSOR_MAX)
                    {
                        stReadOnlyparam.FunctionParam.SensorTypeFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.RockerFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.RockerFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.LensModeFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.LensModeFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.WhiteLightFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.WhiteLightFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.WhiteLightTypeFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.WhiteLightTypeFunc = 0;
                    }

                    
                    if (stReadOnlyparam.FunctionParam.WarmLightFunc > 0 && stReadOnlyparam.FunctionParam.WarmLightFunc <= 2) 
                    {
                        stReadOnlyparam.FunctionParam.WarmLightFunc = 1;
                    }
                    else
                    {
                        stReadOnlyparam.FunctionParam.WarmLightFunc = 0;
                    }

                    if (stReadOnlyparam.FunctionParam.WarmLightTypeFunc > 4)
                    {
                        stReadOnlyparam.FunctionParam.WarmLightTypeFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.WarmLight2TypeFunc > 4)
                    {
                        stReadOnlyparam.FunctionParam.WarmLight2TypeFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.EnforcerLightFunc > 1)
                    {
                        stReadOnlyparam.FunctionParam.EnforcerLightFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.EnforcerLightMode > 1)
                    {
                        stReadOnlyparam.FunctionParam.EnforcerLightMode = 0;
                    }

                    if (stReadOnlyparam.FunctionParam.LEDFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.LEDFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.LED1TypeFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.LED1TypeFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.LED2TypeFunc > 2)
                    {
                        stReadOnlyparam.FunctionParam.LED2TypeFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.LenFactoryFunc > LEN_FACTORY_MAX)
                    {
                        stReadOnlyparam.FunctionParam.LenFactoryFunc = 0;
                    }
                    if (stReadOnlyparam.FunctionParam.LenTypeFunc > LEN_MAX)
                    {
                        stReadOnlyparam.FunctionParam.LenTypeFunc = 0;
                    }

                    rep.AddMember(ndUseFuncFlag, stReadOnlyparam.FunctionParam.UseFuncFlag == FUNCTION_USE_MAGIC ? true : false);
                    rep.AddMember(ndSDCardFunc, stReadOnlyparam.FunctionParam.SDCardFunc);
                    rep.AddMember(ndReSetButtonFunc, stReadOnlyparam.FunctionParam.ReSetButtonFunc);
                    rep.AddMember(ndAudioInFunc, stReadOnlyparam.FunctionParam.AudioInFunc);
                    rep.AddMember(ndAudioOutFunc, stReadOnlyparam.FunctionParam.AudioOutFunc);
                    rep.AddMember(ndAFFunc, stReadOnlyparam.FunctionParam.AFFunc);
                    rep.AddMember(ndIRISFunc, stReadOnlyparam.FunctionParam.IRISFunc);
                    rep.AddMember(ndBox485Func, stReadOnlyparam.FunctionParam.Box485Func);
                    rep.AddMember(ndIRCutFunc, stReadOnlyparam.FunctionParam.IRCutFunc);
                    rep.AddMember(ndPirFunc, stReadOnlyparam.FunctionParam.PirFunc);
                    rep.AddMember(ndPhotosensoFunc, stReadOnlyparam.FunctionParam.PhotosensoFunc);

                    rep.AddMember(ndDFFunc, stReadOnlyparam.FunctionParam.DFFunc);
                    rep.AddMember(ndWifiFunc, stReadOnlyparam.FunctionParam.WifiFunc);
                    rep.AddMember(ndIOAlarmOutFunc, stReadOnlyparam.FunctionParam.IOAlarmOutFunc);
                    rep.AddMember(ndIOAlarmInFunc, stReadOnlyparam.FunctionParam.IOAlarmInFunc);
                    rep.AddMember(ndSenSorFunc, stReadOnlyparam.FunctionParam.SensorTypeFunc);

                    rep.AddMember(ndRockerFunc, stReadOnlyparam.FunctionParam.RockerFunc);
                    rep.AddMember(ndLensModeFunc, stReadOnlyparam.FunctionParam.LensModeFunc);
                    rep.AddMember(ndWhiteLightFunc, stReadOnlyparam.FunctionParam.WhiteLightFunc);
                    rep.AddMember(ndWhiteLightTypeFunc, stReadOnlyparam.FunctionParam.WhiteLightTypeFunc);

                    rep.AddMember(ndWarmLightFunc, stReadOnlyparam.FunctionParam.WarmLightFunc);
                    rep.AddMember(ndWarmLightTypeFunc, stReadOnlyparam.FunctionParam.WarmLightTypeFunc);
                    rep.AddMember(ndWarmLightType2Func, stReadOnlyparam.FunctionParam.WarmLight2TypeFunc);

                    rep.AddMember(ndEnforLightFunc, stReadOnlyparam.FunctionParam.EnforcerLightFunc);
                    rep.AddMember(ndEnforLightTypeMode, stReadOnlyparam.FunctionParam.EnforcerLightMode);

                    rep.AddMember(ndLEDFunc, stReadOnlyparam.FunctionParam.LEDFunc);
                    rep.AddMember(ndLED1TypeFunc, stReadOnlyparam.FunctionParam.LED1TypeFunc);
                    rep.AddMember(ndLED2TypeFunc, stReadOnlyparam.FunctionParam.LED2TypeFunc);
                    rep.AddMember(ndLenFactoryFunc, stReadOnlyparam.FunctionParam.LenFactoryFunc);
                    rep.AddMember(ndLenTypeFunc, stReadOnlyparam.FunctionParam.LenTypeFunc);
#endif
                }
                else
                {
                    rep.AddMember(nodeVec[curNd], Transfer);
                }
            }

            bool hasRequireItem = false;
            ApiArrayNode require_items("require_items", 1, 4096); 
            list<string> require_list;
            for (int i = 0; i < FACTORYMAX; i++)
                require_list.push_back(nodeVec[i].ObjName());
            ApiFixedNode<string, FACTORYMAX> ndRequireItem("", require_list, false, 0);
            hl::json::Value require_Array(hl::json::kArrayType);
            if (CHK_BIT(stReadOnlyparam.factoryBurnedMask, P2PID) && CHK_BIT(SupportParamNode, P2PID))
            {
                rep.AddMember(ndRequireItem, P2PID, &require_Array);
                hasRequireItem = true;
            }
            if (CHK_BIT(stReadOnlyparam.factoryBurnedMask, MAC) && CHK_BIT(SupportParamNode, MAC))
            {
                rep.AddMember(ndRequireItem, MAC, &require_Array);
                hasRequireItem = true;
            }
            if (CHK_BIT(stReadOnlyparam.factoryBurnedMask, UUID) && CHK_BIT(SupportParamNode, UUID))
            {
                rep.AddMember(ndRequireItem, UUID, &require_Array);
                hasRequireItem = true;
            }

            const char *pRawData;
            unsigned int burnkeysize;
            pRawData = OpteeManage::Instance()->GetRawDataPtr(OpteeManage::BURN_VERIFY_KEY_E, &burnkeysize);
            if(strlen(pRawData) == 0)
            {
                rep.AddMember(ndNeedBurnVerifyKey,true);
            }
            else
            {
                rep.AddMember(ndNeedBurnVerifyKey, false);
            }

            if (hasRequireItem)
            {
                rep.AddMember(require_items, ndRequireItem, require_Array);
            }
        }
        else if (type == ACTION_SET)
        {
#ifdef SUPPORT_FACTORYCONFIG_TOKEN
            if (!burn_verify(v, head))
            {
                return rep.SetRespond(0, "Save parameter failed!", "Verification_token_error", 403);
            }
#endif

            IpcSysJsonPara::KeyParam_t stKeyParam, stKeyParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
            rs_memcpy_s(&stKeyParamBp, sizeof(stKeyParam), &stKeyParam, sizeof(stKeyParam));

            IpcSysJsonPara::Rsp2pFlashParam_t stRsp2pFlashParam = {0};
            FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &stRsp2pFlashParam, sizeof(IpcSysJsonPara::Rsp2pFlashParam_t));

            IpcSysJsonPara::SysGeneralParam_t stSysGeneralParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam);

			IpcSysJsonPara::OnvifParam_t stOnvifParam;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam);

            IpcSysJsonPara::CameraParam_t camera[MAX_CHN_NUM], cameraBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera);
            rs_memcpy_s(cameraBp, sizeof(camera), camera, sizeof(camera));

            bool hasInvalidItem = false;
            ApiArrayNode invalid_items("invalid_items", 1, 1024);
            hl::json::Value invalid_Array(hl::json::kArrayType);

            list<string> invalid_list;
            for (int i = 0; i < FACTORYMAX; i++)
                invalid_list.push_back(nodeVec[i].ObjName());

            ApiFixedNode<string, FACTORYMAX> ndInvalidItem("", invalid_list, false, 0);

            int telnetVal = 3;
            int serialVal = 3;
            bool hasTelnet = false;
            bool hasSerial = false;
            bool hasP2pNode = false;
            bool defaultLanguageMatched = false;
            bool isRemoteReset = false;   
            bool isRemoteReboot = false;  
            bool isSetHardWareFunc = false;
            bool p2pNeedAddRST = false;
            bool modifyrotation = false;
            unsigned int u32ChnParamBit = 0;
#ifdef _SUPPORT_RSP2P_
            bool switchNormalP2p = false, switchRsP2p = false;
#endif
            for (int curNd = 0; curNd < FACTORYMAX; curNd++)
            {
                if (curNd != LANGUAGESUPPORT && curNd != ATTACHEDVALUES && (rep.FindMember(nodeVec[curNd], Transfer) || curNd == HARDWAREFUNC))
                {
                    if (!CHK_BIT(SupportParamNode, curNd))
                    {
                        DEBUG("param<%s> recv, but don't support setting. Checking !!!", nodeVec[curNd].ObjName().c_str());
                    }

                    CLR_BIT(stReadOnlyparam.factoryBurnedMask, curNd);

                    switch (curNd)
                    {
                    case ORDERDEVICEID:
                        rs_strncpy_s((char *)stReadOnlyparam.OrderDeviceId, sizeof(stReadOnlyparam.OrderDeviceId), Transfer.c_str(), sizeof(stReadOnlyparam.OrderDeviceId) - 1);
                        break;
                    case TRANSCATIONID:
                        rs_strncpy_s((char *)stReadOnlyparam.TranscationID, sizeof(stReadOnlyparam.TranscationID), Transfer.c_str(), sizeof(stReadOnlyparam.TranscationID) - 1);
                        break;
                    case DEVICETYPE:
                    {
                        if (strlen(Transfer.c_str()) >= 32)
                        {
                            DEBUG("DeviceType is too long ...");
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                        else
                        {
                            rs_strncpy_s((char *)stReadOnlyparam.DeviceType, sizeof(stReadOnlyparam.DeviceType), Transfer.c_str(), sizeof(stReadOnlyparam.DeviceType) - 1);
                            rs_strncpy_s((char *)stKeyParam.DeviceType, sizeof(stKeyParam.DeviceType), Transfer.c_str(), sizeof(stKeyParam.DeviceType) - 1);
                            isRemoteReboot = true;
                        }
                    }
                    break;
                    case FUNCTIONCODE:
                    {
                        U64 functioncode = 0;
                        rs_memset_s(stReadOnlyparam.FuncCodeUsedFlag, sizeof(stReadOnlyparam.FuncCodeUsedFlag), 0, sizeof(stReadOnlyparam.FuncCodeUsedFlag));
                        rs_memset_s(stReadOnlyparam.FunctionCode, sizeof(stReadOnlyparam.FunctionCode), 0, sizeof(stReadOnlyparam.FunctionCode));
                        rs_memcpy_s(stReadOnlyparam.FuncCodeUsedFlag, sizeof(stReadOnlyparam.FuncCodeUsedFlag), FUNCCODE_USED_MAGIC, strlen(FUNCCODE_USED_MAGIC));

                        functioncode = atoi(Transfer.c_str());
                        U64toStr(functioncode, stReadOnlyparam.FunctionCode);
                        isRemoteReboot = true;
                    }
                    break;
                    case CUSTOMTYPE:
                    {
                        if (strlen(Transfer.c_str()) >= 32)
                        {
                            DEBUG("CustomType is too long ...");
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                        else
                        {
                            RS_U32 Custom = 0;
                            RS_U32 CurLang = 0;
                            RS_U32 Language = 0;
                            RS_U32 LanguageExtend = 0;
							if (Transfer.empty())
							{
								DEBUG("CUSTOMTYPE Transfer is empty ...");
								rs_memset_s(stReadOnlyparam.CustomType, sizeof(stReadOnlyparam.CustomType), 0, sizeof(stReadOnlyparam.CustomType));
								rs_memset_s(stReadOnlyparam.CustomTypeUsedFlag, sizeof(stReadOnlyparam.CustomTypeUsedFlag), 0, sizeof(stReadOnlyparam.CustomTypeUsedFlag));
								isRemoteReset = true;
								continue;
							}

                            if (GetCustomAndLang((RS_S8 *)Transfer.c_str(), &Custom, &CurLang, &Language, &LanguageExtend) == RS_FALSE)
                            {
                                rep.SetHttpCodeRespond(500);
                                return rep.SetRespond(0, "Save parameter failed!");
                            }
                            stKeyParam.CurLanguage = CurLang;
                            rs_memset_s(stReadOnlyparam.CustomType, sizeof(stReadOnlyparam.CustomType), 0, sizeof(stReadOnlyparam.CustomType));
                            rs_memset_s(stReadOnlyparam.CustomTypeUsedFlag, sizeof(stReadOnlyparam.CustomTypeUsedFlag), 0, sizeof(stReadOnlyparam.CustomTypeUsedFlag));
                            rs_memcpy_s(stReadOnlyparam.CustomType, sizeof(stReadOnlyparam.CustomType), Transfer.c_str(), sizeof(stReadOnlyparam.CustomType));
                            rs_memcpy_s(stReadOnlyparam.CustomTypeUsedFlag, sizeof(stReadOnlyparam.CustomTypeUsedFlag), CUSTOM_USED_MAGIC, strlen(CUSTOM_USED_MAGIC));
                            isRemoteReset = true;
                        }
                        break;
                    }
                    // case TELNETENABLE:
                    // {
                    //     if (Transfer == "true")
                    //     {
                    //         telnetVal = 1;
                    //     }
                    //     else if (Transfer == "false")
                    //     {
                    //         telnetVal = 0;
                    //     }
                    //     else
                    //     {
                    //         rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                    //         hasInvalidItem = true;
                    //     }
                    //     hasTelnet = RS_TRUE;
                    // }
                    // break;
                    case ESATAENABLE:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case BOARDID:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case PRODUCTTYPE:
                    {
                        if (strlen((char *)Transfer.c_str()) >= 64)
                        {
                            DEBUG("ProductType is too long ...");
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                        else
                        {
                            rs_memset_s(stReadOnlyparam.ProductType, sizeof(stReadOnlyparam.ProductType), 0, sizeof(stReadOnlyparam.ProductType));
                            rs_strncpy_s((char *)stReadOnlyparam.ProductType, sizeof(stReadOnlyparam.ProductType), Transfer.c_str(), sizeof(stReadOnlyparam.ProductType) - 1);
                            rs_strncpy_s((char *)stKeyParam.ProductType, sizeof(stKeyParam.ProductType), Transfer.c_str(), sizeof(stKeyParam.ProductType) - 1);
                            for (RS_U8 i = 0; i < sizeof(stKeyParam.ProductType); i++)
                            {
                                if (stKeyParam.ProductType[i] != stKeyParamBp.ProductType[i])
                                {
                                    isRemoteReset = true;
                                    break;
                                }
                            }
                            if (ProductType::Instance()->ParseProductType((const RS_S8 *)stReadOnlyparam.ProductType) == RS_FALSE)
                            {
                                rep.SetHttpCodeRespond(500);
                                return rep.SetRespond(0, "Save parameter failed!");
                            }
                            if (0 != strcmp(ProductType::Instance()->GetProductTypeInfo()->SensorType[0], stReadOnlyparam.SensorType))
                            {
                                stReadOnlyparam.FunctionParam.SensorTypeFunc = 0;
                            }
                            if (ProductType::Instance()->GetSensorAndChipInfo((RS_S8 *)stReadOnlyparam.SensorType, (RS_S8 *)stReadOnlyparam.ChipType) == RS_FALSE)
                            {
                                rep.SetHttpCodeRespond(500);
                                return rep.SetRespond(0, "Save parameter failed!");
                            }
                            if (ProductType::Instance()->ParseProductType((const RS_S8 *)Transfer.c_str()) == RS_FALSE ||
                                ProductType::Instance()->GetSensorAndChipInfo((RS_S8 *)stReadOnlyparam.SensorType, (RS_S8 *)stReadOnlyparam.ChipType) == RS_FALSE)
                            {
                                rep.SetHttpCodeRespond(500);
                                return rep.SetRespond(0, "Save parameter failed!");
                            }
                            unsigned int u32SensorList[4] = {0};
                            ipccommon::sensor::filelist::instance().checkSensorSupport("/mnt/sensor_configs", u32SensorList);
                            if (!CHK_BIT_UNINT(&u32SensorList[0], ProductType::Instance()->GetProductTypeInfo()->sensorType[0]))
                            {
                                DEBUG("now type<%d>,not support sensor type <%d>, please check ...", u32SensorList[0], ProductType::Instance()->GetProductTypeInfo()->sensorType[0]);
                                rep.SetHttpCodeRespond(500);
                                return rep.SetRespond(0, "Save parameter failed!");
                            }
                            isRemoteReboot = true;
                        }
                        break;
                    }
                    case KEYID:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case DEVICENAME:
                    {
                        if (strlen(Transfer.c_str()) >= 32)
                        {
                            DEBUG("DeviceName is too long ...");
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                        else
                        {
                            rs_strncpy_s((char *)stReadOnlyparam.DeviceName, sizeof(stReadOnlyparam.DeviceName), Transfer.c_str(), sizeof(stReadOnlyparam.DeviceName) - 1);
                            rs_strncpy_s((char *)stKeyParam.DeviceName, sizeof(stKeyParam.DeviceName), Transfer.c_str(), sizeof(stKeyParam.DeviceName) - 1);
                            isRemoteReboot = true;
                        }
                    }
                    break;
                    case MAINBOARDNAME:
                    {
                        if (strlen(Transfer.c_str()) >= 16)
                        {
                            DEBUG("MainBoardName is too long ...");
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                        else
                        {
                            rs_memset_s(stReadOnlyparam.MainBoardType, sizeof(stReadOnlyparam.MainBoardType), 0, sizeof(stReadOnlyparam.MainBoardType));
                            rs_strncpy_s((char *)stReadOnlyparam.MainBoardType, sizeof(stReadOnlyparam.MainBoardType), Transfer.c_str(), sizeof(stReadOnlyparam.MainBoardType) - 1);
                            rs_strncpy_s((char *)stKeyParam.MainBoard, sizeof(stKeyParam.MainBoard), Transfer.c_str(), sizeof(stKeyParam.MainBoard) - 1);
                            isRemoteReboot = true;
                        }
                    }
                    break;
                    case LANGUAGE:
                    {
                        defaultLanguageMatched = false;
                        for (int i = 0; i < LANGUAGE_MAX; i++)
                        {
                            if (Transfer == strList[i])
                            {
                                defaultLanguageMatched = true;
                                stKeyParam.CurLanguage = i;
                            }
                        }
                        if (!defaultLanguageMatched)
                        {
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                    }
                    break;
                    case DISKALLOCATION:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case DEVICEID:
                    {
                        if (Transfer.empty())
                        {
                            rs_memset_s(stReadOnlyparam.serialNum, 32, 0xff, 32);
                        }
                        else
                        {
                            rs_strncpy_s(stReadOnlyparam.serialNum, 32, Transfer.c_str(), 32 - 1);
                            rs_strncpy_s(stKeyParam.ServiceID, 32, Transfer.c_str(), 32 - 1);
                        }
                    }
                    break;
                    case PRODUCTCODE:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case ALARMOUTPUTNUM:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case VIDEOFORMAT:
                    {
                        if (Transfer == "PAL")
                        {
                            stReadOnlyparam.videoformat = 0;
                        }
                        else if (Transfer == "NTSC")
                        {
                            stReadOnlyparam.videoformat = 1;
                        }
                        else
                        {
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                        if (stReadOnlyparam.videoformat != stSysGeneralParam.VideoFormat)
                        {
                            stSysGeneralParam.VideoFormat = stReadOnlyparam.videoformat;
                            stKeyParam.TvSystem = stReadOnlyparam.videoformat;
                        }
                        isRemoteReboot = true;
                    }
                    break;
                    case ALARMINPUTNUM:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case POEPOWER:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case POEPOWERFLAG:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case AUDIONUM:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case HDDGROUPENABLE:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    case P2PID:
                    {
                       
                        if (!Transfer.empty())
                        {
                            rs_strncpy_s(stRsp2pFlashParam.P2PParamSet.Uid, sizeof(stRsp2pFlashParam.P2PParamSet.Uid), Transfer.c_str(), Transfer.length());
#ifdef _SUPPORT_RSP2P_
                            switchNormalP2p = true;
#endif
                        }
                        else
                        {
                            rs_memset_s(stRsp2pFlashParam.P2PParamSet.Uid, sizeof(stRsp2pFlashParam.P2PParamSet.Uid), 0xff, sizeof(stRsp2pFlashParam.P2PParamSet.Uid));
                            rs_memset_s(stReadOnlyparam.TUTK_UDID, sizeof(stReadOnlyparam.TUTK_UDID), 0xff, sizeof(stReadOnlyparam.TUTK_UDID));
                        }
                        hasP2pNode = true;
                    }
                    break;
                    case MAC:
                    {
                        if (Transfer.empty())
                        {
                            stReadOnlyparam.MacAddr[0] = 0x00;
                            stReadOnlyparam.MacAddr[1] = 0x11;
                            stReadOnlyparam.MacAddr[2] = 0x22;
                            stReadOnlyparam.MacAddr[3] = 0x33;
                            stReadOnlyparam.MacAddr[4] = 0x44;
                            stReadOnlyparam.MacAddr[5] = 0x55;
                        }
                        else
                        {
                        	char stringTmp[64] = {0};
                            stKeyParam.MacAddr[0] = ConvertHexStringToVal(Transfer.substr(0, 2).c_str());
                            stKeyParam.MacAddr[1] = ConvertHexStringToVal(Transfer.substr(3, 2).c_str());
                            stKeyParam.MacAddr[2] = ConvertHexStringToVal(Transfer.substr(6, 2).c_str());
                            stKeyParam.MacAddr[3] = ConvertHexStringToVal(Transfer.substr(9, 2).c_str());
                            stKeyParam.MacAddr[4] = ConvertHexStringToVal(Transfer.substr(12, 2).c_str());
                            stKeyParam.MacAddr[5] = ConvertHexStringToVal(Transfer.substr(15, 2).c_str());
                            rs_memcpy_s(stReadOnlyparam.MacAddr, sizeof(stReadOnlyparam.MacAddr), stKeyParam.MacAddr, 6);

							rs_sprintf_s(stringTmp, sizeof(stringTmp), "%02X:%02X:%02X:%02X:%02X:%02X", \
								(stReadOnlyparam.MacAddr[0] & 0xFF), (stReadOnlyparam.MacAddr[1] & 0xFF), \
								(stReadOnlyparam.MacAddr[2] & 0xFF), (stReadOnlyparam.MacAddr[3] & 0xFF), \
								(stReadOnlyparam.MacAddr[4] & 0xFF), (stReadOnlyparam.MacAddr[5] & 0xFF));
							rs_sprintf_s(stOnvifParam.DeviceScope.onvifScopes[12],  sizeof(stOnvifParam.DeviceScope.onvifScopes[12]), "onvif://www.onvif.org/Profile/MAC/%s",stringTmp);
                            DEBUG("ndMac:%s",stringTmp);
                        }
                    }
                    break;
                    case UUID:
                    {
#ifdef _SUPPORT_RSPUSH_
                        if (!Transfer.empty())
                        {
                            if (strncmp((char *)stReadOnlyparam.UUID, Transfer.c_str(), 64))
                            {
                                rs_strncpy_s((char *)stReadOnlyparam.UUID, 64, Transfer.c_str(), 64 - 1);
                                std::string privkey;
                                privkey = dev_auth_service::generate_key();
                                rs_memcpy_s(stReadOnlyparam.PrivateKey, sizeof(stReadOnlyparam.PrivateKey), privkey.c_str(), sizeof(stReadOnlyparam.PrivateKey));
                            }
                        }
                        else
#endif
                        {
                            rs_memset_s(stReadOnlyparam.UUID, sizeof(stReadOnlyparam.UUID), 0xff, sizeof(stReadOnlyparam.UUID));
                            rs_memset_s(stReadOnlyparam.PrivateKey, sizeof(stReadOnlyparam.PrivateKey), 0xff, sizeof(stReadOnlyparam.PrivateKey));
                        }
                        // isRemoteReboot = true;
                    }
                    break;
                    case SN:
                    {
                        if (Transfer.empty())
                        {
                            rs_memset_s(stKeyParam.ServiceIDEx, 32, 0xff, 32);
                            rs_memset_s(stReadOnlyparam.SnNum, 32, 0xff, 32);
                        }
                        else
                        {
                            rs_strncpy_s(stKeyParam.ServiceIDEx, 32, Transfer.c_str(), Transfer.size());
                            rs_memcpy_s(stReadOnlyparam.SnNum, sizeof(stReadOnlyparam.SnNum), stKeyParam.ServiceIDEx, sizeof(stReadOnlyparam.SnNum));
                        }
                    }
                    break;
                    case SERIALENABLE:
                    {
                        if (Transfer == "true")
                        {
                            serialVal = 1;
                        }
                        else if (Transfer == "false")
                        {
                            serialVal = 0;
                        }
                        else
                        {
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                        hasSerial = RS_TRUE;
                    }
                    break;
                    case PUSHTYPE:
                    {
                        if (Transfer == "tutk_push")
                        {
                            p2pNeedAddRST = true;
                        }
                        else if (Transfer != "RS_push" && Transfer != "baidu_push")
                        {
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                    }
                    break;
                    case ROTATIONANGLE:
                    {
                        if (Transfer == "0")
                        {
                            stReadOnlyparam.AngleRotation = 0;
                            modifyrotation = true;
                        }
                        else if (Transfer == "180")
                        {
                            stReadOnlyparam.AngleRotation = 2;
                            modifyrotation = true;
                        }
                        if (cpstFuncSwitch->IsNeedFlip == RS_TRUE)
                        {
                            stReadOnlyparam.AngleRotation = (stReadOnlyparam.AngleRotation + 2) % 4; 
                        }

                        if (modifyrotation == true)
                        {
                            SET_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1);
                            for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                            {
                                camera[ch].Rotate = stReadOnlyparam.AngleRotation;
                                SET_BIT_UNINT(&u32ChnParamBit, ch);
                            }
                        }
                        else
                        {
                            rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            hasInvalidItem = true;
                        }
                    }
                    break;
                    case HARDWAREFUNC:
                    {
#ifdef _UI_5_0_
                        int nValue = 0;
                        if (rep.FindMember(ndSDCardFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.SDCardFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndReSetButtonFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.ReSetButtonFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndAudioInFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.AudioInFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndAudioOutFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.AudioOutFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndAFFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.AFFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndIRISFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.IRISFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndBox485Func, nValue))
                        {
                            stReadOnlyparam.FunctionParam.Box485Func = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndIRCutFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.IRCutFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndPirFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.PirFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndPhotosensoFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.PhotosensoFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndWifiFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.WifiFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndIOAlarmOutFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.IOAlarmOutFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndIOAlarmInFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.IOAlarmInFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndSenSorFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.SensorTypeFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndDFFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.DFFunc = nValue;
                            isSetHardWareFunc = true;
                        }

                        if (rep.FindMember(ndRockerFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.RockerFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndLensModeFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.LensModeFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndWhiteLightFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.WhiteLightFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndWhiteLightTypeFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.WhiteLightTypeFunc = nValue;
                            isSetHardWareFunc = true;
                        }

                        if (rep.FindMember(ndWarmLightFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.WarmLightFunc = nValue;
                            isSetHardWareFunc = true;

                            if (rep.FindMember(ndWarmLightTypeFunc, nValue))
                            {
                                stReadOnlyparam.FunctionParam.WarmLightTypeFunc = nValue;
                                isSetHardWareFunc = true;
                            }

                            if (rep.FindMember(ndWarmLightType2Func, nValue))
                            {
                                stReadOnlyparam.FunctionParam.WarmLight2TypeFunc = nValue;
                                isSetHardWareFunc = true;
                            }
                            else
                            {
                                stReadOnlyparam.FunctionParam.WarmLight2TypeFunc = 0xf;
                            }
                        }

                        if (rep.FindMember(ndEnforLightFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.EnforcerLightFunc = nValue;
                            isSetHardWareFunc = true;
                        }

                        if (rep.FindMember(ndEnforLightTypeMode, nValue))
                        {
                            stReadOnlyparam.FunctionParam.EnforcerLightMode = nValue;
                            isSetHardWareFunc = true;
                        }

                        if (rep.FindMember(ndLEDFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.LEDFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndLED1TypeFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.LED1TypeFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndLED2TypeFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.LED2TypeFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndLenFactoryFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.LenFactoryFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if (rep.FindMember(ndLenTypeFunc, nValue))
                        {
                            stReadOnlyparam.FunctionParam.LenTypeFunc = nValue;
                            isSetHardWareFunc = true;
                        }
                        if ((stReadOnlyparam.FunctionParam.LED1TypeFunc > 0) ||
                            (stReadOnlyparam.FunctionParam.LED2TypeFunc > 0) ||
                            (stReadOnlyparam.FunctionParam.WarmLightTypeFunc > 0) ||
                            (stReadOnlyparam.FunctionParam.WarmLight2TypeFunc > 0) ||
                            (stReadOnlyparam.FunctionParam.EnforcerLightFunc > 0) ||
                            (stReadOnlyparam.FunctionParam.WhiteLightTypeFunc > 0))
                        {
                            stReadOnlyparam.FunctionParam.OrderPwmNumFunc = 1;
                        }
                        else
                        {
                            if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable || (stReadOnlyparam.FunctionParam.WarmLight2TypeFunc > 0))
                            {
                                stReadOnlyparam.FunctionParam.OrderPwmNumFunc = 1;
                            }
                            else
                            {
                                stReadOnlyparam.FunctionParam.OrderPwmNumFunc = 0;
                            }
                        }

#endif
                    }
                    break;
#ifdef _SUPPORT_RSP2P_
                    case RSROUTEDOMAINSUFFIX:
                    {
                        if (Transfer.empty())
                        {
                            rs_memset_s(stReadOnlyparam.rsRouteDomainSuffix, sizeof(stReadOnlyparam.rsRouteDomainSuffix), 0, sizeof(stReadOnlyparam.rsRouteDomainSuffix));
                        }
                        else
                        {
                            rs_strncpy_s((RS_S8 *)stReadOnlyparam.rsRouteDomainSuffix, sizeof(stReadOnlyparam.rsRouteDomainSuffix), Transfer.c_str(), Transfer.size());
                        }
                    }
                    break;
                    case RSIOTID:
                    {
                        if (Transfer.empty())
                        {
                            rs_memset_s(stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId), 0, sizeof(stReadOnlyparam.rsIotId));
                        }
                        else if (!IsRsP2pVaild(Transfer.c_str()))
                        {
                            rep.SetHttpCodeRespond(500);
                            return rep.SetRespond(0, "Save parameter failed!");
                        }
                        else
                        {
                            rs_strncpy_s((RS_S8 *)stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId), Transfer.c_str(), Transfer.size());
#ifdef _SUPPORT_RSP2P_
                            switchRsP2p = true;
#endif
                        }
                        hasP2pNode = true;
                    }
                    break;
#endif
#ifdef _SUPPORT_RS_CLOUD_
                    case RSCLOUDID:
                    {
                        if (Transfer.empty())
                        {
                            rs_memset_s(stReadOnlyparam.CloudId, sizeof(stReadOnlyparam.CloudId), 0, sizeof(stReadOnlyparam.CloudId));
                        }
                        else
                        {
                            rs_strncpy_s((RS_S8 *)stReadOnlyparam.CloudId, sizeof(stReadOnlyparam.CloudId), Transfer.c_str(), Transfer.size());
                        }
                    }
                    break;
#endif
					case CLOUDPRODUCTCODE:
					{
                        if (Transfer.empty())
                        {
                            rs_memset_s(stReadOnlyparam.ProductCode, sizeof(stReadOnlyparam.ProductCode), 0, sizeof(stReadOnlyparam.ProductCode));
                        }
                        else
                        {
                            rs_strncpy_s((RS_S8 *)stReadOnlyparam.ProductCode, sizeof(stReadOnlyparam.ProductCode), Transfer.c_str(), Transfer.size());
                        }
					}
					break;
					case CLOUDCUSTOMERCODE:
					{
                        if (Transfer.empty())
                        {
                            rs_memset_s(stReadOnlyparam.CustomerCode, sizeof(stReadOnlyparam.CustomerCode), 0, sizeof(stReadOnlyparam.CustomerCode));
                        }
                        else
                        {
                        	if(Transfer.substr(0, 2) != ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_CATEGORY))
                        	{	
								rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                            	hasInvalidItem = true;
                        	}
							else
							{
                            	rs_strncpy_s((RS_S8 *)stReadOnlyparam.CustomerCode, sizeof(stReadOnlyparam.CustomerCode), Transfer.c_str(), Transfer.size());
							}
                        }
					}
					break;
                    case RSPUBLICKEY:
                    {
                        if (Transfer.empty())
                        {
                            return rep.SetRespond(0, "The request data error! rsa_public_key can not empty!");
                        }
                        OpteeManage::Instance()->WriteData(OpteeManage::RSA_PUBLIC_KEY_E, Transfer.c_str(), strlen(Transfer.c_str()));
                    }
                    break;
                    case DATABASEKEY:
                    {
                        if (Transfer.empty())
                        {
                            return rep.SetRespond(0, "The request data error! database_key can not empty!");
                        }
                        OpteeManage::Instance()->WriteData(OpteeManage::DATABASE_KEY_E, Transfer.c_str(), strlen(Transfer.c_str()));
                    }
                    break;
                    case OPENSSHPRIVATEKEY:
                    {
                        if (Transfer.empty())
                        {
                            return rep.SetRespond(0, "The request data error! openssh_private_key can not empty!");
                        }
                        OpteeManage::Instance()->WriteData(OpteeManage::OPENSSH_PRIVATE_KEY_E, Transfer.c_str(), strlen(Transfer.c_str()));
                    }
                    break;
                    default:
                    {
                        rep.AddMember(ndInvalidItem, curNd, &invalid_Array);
                        hasInvalidItem = true;
                    }
                    break;
                    }
                }
#ifdef _SUPPORT_RSP2P_
                if (curNd == ATTACHEDVALUES)
                {
                    bool bFind = RS_FALSE;
                    const hl::json::Value &objAttached = rep.FindMember(attachedValuesObj, bFind);
                    if (bFind && objAttached.IsObject())
                    {
                        const hl::json::Value &objIotid = rep.FindMember(ndRSIotId, bFind, &objAttached);
                        if (bFind && objIotid.IsArray() && objIotid.Size() == 2 && objIotid[0].IsString() && objIotid[1].IsString())
                        {
                            std::string IotPrivateKey = objIotid[0].GetString();
                            std::string IotCert = objIotid[1].GetString();

                            if (IotPrivateKey.size() > 0 || IotCert.size() > 0)
                            {
                                IpcSysJsonPara::Rsp2pIotParam_t stRsp2pIotParam = {0};
                                SharedCArray decode_buf;
                                unsigned char encrypt_buf[2048] = {0};

                                AiTools::base64Decode(decode_buf, IotPrivateKey.c_str(), IotPrivateKey.size());
                                rs_memset_s(stRsp2pIotParam.param.rsIotPrivateKey, sizeof(stRsp2pIotParam.param.rsIotPrivateKey), 0,
                                            sizeof(stRsp2pIotParam.param.rsIotPrivateKey));
                                rs_memcpy_s(stRsp2pIotParam.param.rsIotPrivateKey, sizeof(stRsp2pIotParam.param.rsIotPrivateKey),
                                            decode_buf.data(), decode_buf.size());
                                stRsp2pIotParam.param.RSIotPrivateKeySize = decode_buf.size();

                                decode_buf.clear();
                                AiTools::base64Decode(decode_buf, IotCert.c_str(), IotCert.size());
                                rs_memset_s(stRsp2pIotParam.param.rsIotCert, sizeof(stRsp2pIotParam.param.rsIotCert), 0,
                                            sizeof(stRsp2pIotParam.param.rsIotCert));
                                rs_memcpy_s(stRsp2pIotParam.param.rsIotCert, sizeof(stRsp2pIotParam.param.rsIotCert),
                                            decode_buf.data(), decode_buf.size());
                                stRsp2pIotParam.param.RSIotCertSize = decode_buf.size();

                                if (1 != RAND_bytes(stRsp2pIotParam.key, GCM_KEY_LEN))
                                    continue;

                                int encrypt_out_size = hl::crypto::aes_256_gcm::encrypt_out_len(sizeof(stRsp2pIotParam.param));
                                if (encrypt_out_size == hl::crypto::aes_256_gcm::encrypt(stRsp2pIotParam.key, GCM_KEY_LEN,
                                                                                         &stRsp2pIotParam.param, sizeof(stRsp2pIotParam.param),
                                                                                         encrypt_buf, encrypt_out_size))
                                {
                                    rs_memcpy_s(stRsp2pFlashParam.Rsp2pIotParamSet.key, GCM_KEY_LEN,
                                                stRsp2pIotParam.key, GCM_KEY_LEN);
                                    rs_memcpy_s(stRsp2pFlashParam.Rsp2pIotParamSet.databuf, sizeof(stRsp2pFlashParam.Rsp2pIotParamSet.databuf),
                                                encrypt_buf, sizeof(encrypt_buf));
                                }
                                else
                                {
                                    DEBUG("encrypt Iot param error!");
                                }
                            }
                            else
                            {
                                rs_memset_s(&stRsp2pFlashParam.Rsp2pIotParamSet, sizeof(stRsp2pFlashParam.Rsp2pIotParamSet), 0, sizeof(stRsp2pFlashParam.Rsp2pIotParamSet));
                            }
                        }
#ifdef _SUPPORT_RS_CLOUD_
                        const hl::json::Value &objRsCloudid = rep.FindMember(ndRSCloudId, bFind, &objAttached);
                        if (bFind && objRsCloudid.IsArray() && objRsCloudid.Size() == 1 && objRsCloudid[0].IsString())
                        {
                            std::string rsCloudIdStr = objRsCloudid[0].GetString();
                            if (rsCloudIdStr.size() > 0)
                            {
                                rs_strncpy_s((char *)stReadOnlyparam.CloudIdSecret, 128, rsCloudIdStr.c_str(), 128 - 1);
                            }
                        }
#endif
                    }
                }
#endif
            }
            
            bool bCheckOk = OpteeManage::Instance()->CheckWriteDataOk();
            if (!bCheckOk)
            {
                return rep.SetRespond(0, "Optee param check failed!");
            }

            if (hasInvalidItem)
            {
                rep.SetHttpCodeRespond(400);
                rep.AddMember(invalid_items, ndInvalidItem, invalid_Array);
                return rep.SetRespond(0, "not support");
            }
            if (hasP2pNode)
            {
                if (p2pNeedAddRST)
                {
                    Transfer = stRsp2pFlashParam.P2PParamSet.Uid;
                    Transfer = "RST" + Transfer;
                    rs_memset_s(stRsp2pFlashParam.P2PParamSet.Uid, sizeof(stRsp2pFlashParam.P2PParamSet.Uid), 0, sizeof(stRsp2pFlashParam.P2PParamSet.Uid));
                    rs_strncpy_s(stRsp2pFlashParam.P2PParamSet.Uid, sizeof(stRsp2pFlashParam.P2PParamSet.Uid), Transfer.c_str(), sizeof(stRsp2pFlashParam.P2PParamSet.Uid) - 1);
                }

#ifdef _SUPPORT_RSP2P_
                if (switchNormalP2p)
                {
                    if (strlen((RS_S8 *)stReadOnlyparam.rsIotId) > 0)
                    {
                        rs_memset_s(&stRsp2pFlashParam.Rsp2pIotParamSet, sizeof(stRsp2pFlashParam.Rsp2pIotParamSet), 0, sizeof(stRsp2pFlashParam.Rsp2pIotParamSet));
                        rs_memset_s(stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId), 0, sizeof(stReadOnlyparam.rsIotId));
                        rs_memset_s(stReadOnlyparam.rsRouteDomainSuffix, sizeof(stReadOnlyparam.rsRouteDomainSuffix), 0, sizeof(stReadOnlyparam.rsRouteDomainSuffix));
                    }
                }

                if (switchRsP2p)
                {
                    if (strlen(stRsp2pFlashParam.P2PParamSet.Uid) > 0)
                    {
                        rs_memset_s(stRsp2pFlashParam.P2PParamSet.Uid, sizeof(stRsp2pFlashParam.P2PParamSet.Uid), 0, sizeof(stRsp2pFlashParam.P2PParamSet.Uid));
                    }
                }
#endif
            }
            if (hasTelnet)
            {
                if (telnetVal == 0)
                {
                    OperateTelnet(false);
                }
                else if (telnetVal == 1)
                {
                    OperateTelnet(true);
                }
            }

            if (hasSerial)
            {
                if (serialVal == 0)
                {
                    OperateSerial(false);
                }
                else if (serialVal == 1)
                {
                    OperateSerial(true);
                }
            }

            CDEBUG(DBG_COLOR_BLUE, "%s is copying!!!!!!", KEY_USED_MAGIC);
            rs_memset_s(stReadOnlyparam.KeyUsedMagic, sizeof(stReadOnlyparam.KeyUsedMagic), 0, sizeof(stReadOnlyparam.KeyUsedMagic));
            rs_memcpy_s(stReadOnlyparam.KeyUsedMagic, sizeof(stReadOnlyparam.KeyUsedMagic), KEY_USED_MAGIC, strlen(KEY_USED_MAGIC));
            if (isSetHardWareFunc == true)
            {
                std::vector<RS_U8> vu8Type;
                RS_BOOL bTypeConflict = RS_FALSE;

                if (stReadOnlyparam.FunctionParam.WarmLightFunc)
                {
                    vu8Type.push_back(stReadOnlyparam.FunctionParam.WarmLightTypeFunc);
                    if (stReadOnlyparam.FunctionParam.WarmLight2TypeFunc > 0 && stReadOnlyparam.FunctionParam.WarmLight2TypeFunc <= 4)
                    {
                        vu8Type.push_back(stReadOnlyparam.FunctionParam.WarmLight2TypeFunc);
                    }
                }
                if (stReadOnlyparam.FunctionParam.LEDFunc)
                {
                    vu8Type.push_back(stReadOnlyparam.FunctionParam.LED1TypeFunc);
                    if (stReadOnlyparam.FunctionParam.LEDFunc == 2)
                    {
                        vu8Type.push_back(stReadOnlyparam.FunctionParam.LED2TypeFunc);
                    }
                }
                if (stReadOnlyparam.FunctionParam.WhiteLightFunc)
                {
                    vu8Type.push_back(stReadOnlyparam.FunctionParam.WhiteLightTypeFunc);
                }

                if (vu8Type.size() > 1)
                {
                    std::sort(vu8Type.begin(), vu8Type.end());
                    std::vector<RS_U8>::iterator iter = vu8Type.begin();
                    do
                    {
                        if ((iter + 1 != vu8Type.end()) && (*iter == *(iter + 1)))
                        {
                        	#if !defined(__PLATFORM_NT9856X__)  
                            bTypeConflict = RS_TRUE;
							#endif
                            break;
                        }
                        iter++;
                    } while (iter != vu8Type.end());
                }
                if (!ProductType::Instance()->ParseHardwareFunctionParam((const RS_VOID *)&stReadOnlyparam.FunctionParam) || bTypeConflict == RS_TRUE)
                {
                    DEBUG("ParseHardwareFunctionParam failed...");
                    rep.SetHttpCodeRespond(500);
                    return rep.SetRespond(0, "Save parameter failed!");
                }
                stReadOnlyparam.FunctionParam.UseFuncFlag = FUNCTION_USE_MAGIC;
            }

            if (pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyparam) == RS_FALSE)
            {
                DEBUG("WriteBackupParam failed...");
                rep.SetHttpCodeRespond(500);
                return rep.SetRespond(0, "Save parameter failed!");
            }

            if (!FlashManage::Instance()->WriteFlash(FlashManage::P2PParam_E, &stRsp2pFlashParam, sizeof(IpcSysJsonPara::Rsp2pFlashParam_t)))
            {
                DEBUG("write_flash failed ...");
                rep.SetHttpCodeRespond(500);
                return rep.SetRespond(0, "Save parameter failed!");
            }
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, stRsp2pFlashParam.P2PParamSet, false);

            if (hasP2pNode)
            {
#ifdef _SUPPORT_NETWORK_P2PPUSH_
                IpcSysJsonPara::P2PParam_t stP2pParam = {0};
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, stP2pParam);
                MainThread::Instance()->SaveP2pParam(&stP2pParam);

#endif
            }

            if (modifyrotation)
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, u32ChnParamBit, false);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp, camera, u32ChnParamBit);
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam, false);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam, false);
            stKeyParam.KeyParamVer = KeyParamVerNo;
            rs_memcpy_s(stKeyParam.KeyParamFlag, 2, "KV", 2);

            pCMainThread()->m_bBlockedRestart = RS_TRUE;
            SET_JSON_PARAME_CB(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, true, MainThread::blocked_restart_callback);
            while (pCMainThread()->m_bBlockedRestart)
                usleep(500 * 1000);
            
            if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable == RS_FALSE && pIpcJParmManage().getFuncSwitch()->AudioShowFlag == RS_FALSE)
            {
                RS_U32 FcLen = sizeof(stReadOnlyparam.FunctionCode);
                if (CheckFunctionBit(stReadOnlyparam.FunctionCode, FcLen, FUNC_DUAL_BITINDEX))
                {
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_VOLUME);
                }
            }

            if (isRemoteReset)
            {
                TimerPool::singleShot(3000, std::bind(&MainThread::RestoreFactory, pCMainThread()), TDT_NewDriver);
            }
            else if (isRemoteReboot || isSetHardWareFunc)
            {
                TimerPool::singleShot(4000, std::bind(&MainThread::SetRebootSystemFlag, pCMainThread()), TimerDriverType("17SetRebootSystemFlag"));
            }
        }

        return rep.SetRespond(1);
    }

    void action_getFactoryConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string head = info->req.get_header_value("x-burn-token");
        action_factoryConfig(*v, handle, user_name, remoteip, head, ACTION_GET);
    }

    void action_setFactoryConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string head = info->req.get_header_value("x-burn-token");
        action_factoryConfig(*v, handle, user_name, remoteip, head, ACTION_SET);
    }

    //---------------------------------System------------------------
    void action_sysGeneralConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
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

        ApiRangeNode<string> ndDeviceName("device_name", 1, 32);
        string Transfer;

        if (type == ACTION_SET)
        {
            ReadOnlyparam_t stReadOnlyParam;
            rs_memset_s(&stReadOnlyParam, sizeof(ReadOnlyparam_t), 0, sizeof(ReadOnlyparam_t));
            if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam) != RS_TRUE)
            {
                DEBUG("ReadBackupParam fail!");
                return rep.SetRespond(0, "ReadBackupParam failed!");
            }

            IpcSysJsonPara::KeyParam_t stKeyParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);

            if (rep.FindMember(ndDeviceName, Transfer))
            {
                RS_S32 cutlens = get_utf8_cutlens(Transfer, sizeof(stReadOnlyParam.DeviceName)); 
                rs_strncpy_s((char *)stReadOnlyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName), Transfer.c_str(), cutlens);
                rs_strncpy_s((char *)stKeyParam.DeviceName, sizeof(stKeyParam.DeviceName), Transfer.c_str(), cutlens);
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam) == RS_FALSE)
            {
                DEBUG("WriteBackupParam failed...");
                rep.SetHttpCodeRespond(500);
                return rep.SetRespond(0, "Save parameter failed!");
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, true);
        }
    }

    void action_rangeSysGeneralConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_SysGeneralConfig);
    }

    void action_getSysGeneralConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_SysGeneralConfig);
    }

    void action_setSysGeneralConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_SysGeneralConfig);
    }

    void action_sysDateTimeConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndSynchronize_computer_time("synchronize_computer_time"); 
        ApiRangeNode<string> ndDate("date", 10, 10);
        ApiRangeNode<string> ndTime("time", 8, 8);
        ApiFixedNode<int, 2> ndTimeFormat("time_format", list_of(24)(12), false, 0);
        ApiFixedNode<string, 3> ndDateFormat("date_format", list_of("MM/DD/YYYY")("YYYY-MM-DD")("DD/MM/YYYY"), false, 0);
        ApiFixedNode<string, 34> ndTimeZone("time_zone", list_of("GMT-12:00")("GMT-11:00")("GMT-10:00")("GMT-9:00")("GMT-8:00")("GMT-7:00")("GMT-6:00")("GMT-5:00")("GMT-4:30")("GMT-4:00")("GMT-3:30")("GMT-3:00")("GMT-2:00")("GMT-1:00")("GMT")("GMT+1:00")("GMT+2:00")("GMT+3:00")("GMT+3:30")("GMT+4:00")("GMT+4:30")("GMT+5:00")("GMT+5:30")("GMT+5:45")("GMT+6:00")("GMT+6:30")("GMT+7:00")("GMT+8:00")("GMT+9:00")("GMT+9:30")("GMT+10:00")("GMT+11:00")("GMT+12:00")("GMT+13:00"), false, 0);

        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndSynchronize_computer_time);
            rep.AddMemberRange(ndDate);
            rep.AddMemberRange(ndTime, NULL, "The time format is hh:mm:ss");
            rep.AddMemberRange(ndDateFormat);
            rep.AddMemberRange(ndTimeFormat, NULL, "", "hour");
            rep.AddMemberRange(ndTimeZone);
        }
        else if (type == ACTION_GET)
        {
            DateTime_t DateTime = SysTimeManage::GetSysTime();
            const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
            GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
            const IpcSysJsonPara::NtpParam_t *pstNtpParam = NULL;
            GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);

            if (dateToString(Transfer, DateTime.year - 2000, DateTime.month, DateTime.day, pstSysGenParam->DateMode))
            {
                rep.AddMember(ndDate, Transfer);
            }

            if (timeToString(Transfer, DateTime.hour, DateTime.minute, DateTime.second))
            {
                rep.AddMember(ndTime, Transfer);
            }

            rep.AddMember(ndDateFormat, pstSysGenParam->DateMode);
            rep.AddMember(ndTimeFormat, pstSysGenParam->TimeMode);
            rep.AddMember(ndTimeZone, pstNtpParam->TimeZone);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::SysGeneralParam_t stSysGenParam, stSysGenParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam);
            rs_memcpy_s(&stSysGenParamBp, sizeof(stSysGenParam), &stSysGenParam, sizeof(stSysGenParam));

            IpcSysJsonPara::NtpParam_t stNtpParam, stNtpParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam);
            rs_memcpy_s(&stNtpParamBp, sizeof(stNtpParam), &stNtpParam, sizeof(stNtpParam));

            DateTime_t stDateTime;
            rs_memset_s(&stDateTime, sizeof(stDateTime), 0, sizeof(stDateTime));

            if (rep.FindMember(ndDateFormat, nValue))
            {
                stSysGenParam.DateMode = nValue;
            }

            if (rep.FindMember(ndTimeFormat, nValue))
            {
                stSysGenParam.TimeMode = nValue;
                stDateTime = SysTimeManage::GetSysTime();
            }

            if (rep.FindMember(ndTimeZone, nValue))
            {
                stNtpParam.TimeZone = nValue;
                GetCSTTimeZoneStr(stNtpParam.TimeZone, (RS_S8 *)stNtpParam.UTCZoneName, sizeof(stNtpParam.UTCZoneName));
            }

            bool isDataChanged = false;
            if (rep.FindMember(ndDate, Transfer))
            {
                if (stringToDate(Transfer, stDateTime.year, stDateTime.month, stDateTime.day, stSysGenParam.DateMode) &&
                    IsLegalDate(stDateTime.year, stDateTime.month, stDateTime.day))
                {
                    stDateTime.year += 2000;
                    isDataChanged = true;
                }
                else
                {
                    return rep.SetRespond(0, "The Date Format error!");
                }
            }

            if (rep.FindMember(ndTime, Transfer))
            {
                if (stringToTime(Transfer, stDateTime.hour, stDateTime.minute, stDateTime.second) &&
                    IsLegalTime(stDateTime.hour, stDateTime.minute, stDateTime.second))
                {
                    if (!isDataChanged)
                    {
                        DateTime_t stDate = SysTimeManage::GetSysTime();
                        stDateTime.year = stDate.year;
                        stDateTime.month = stDate.month;
                        stDateTime.day = stDate.day;
                    }
                }
                else
                {
                    return rep.SetRespond(0, "The Time Format error!");
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

			if (memcmp(&stNtpParam, &stNtpParamBp, sizeof(IpcSysJsonPara::NtpParam_t)) != 0)
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &stNtpParamBp, &stNtpParam);
            }

            if (false == SysTimeManage::SetSysTime(&stDateTime))
            {
                return rep.SetRespond(0, "Set data time error!");
            }

            IpcSysJsonPara::LogCollectParam_t logcollectparam;
		    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOG_COLLECT, logcollectparam);

            if(logcollectparam.logcollectenable == 1) 
            {
                const hl::json::shared_value v1 = v;
                UnixSocket_SER::Instance()->Add_sockTask(v1, handle, UnixSocket_SER::Instance()->SET_UpdateTimeZone);
            }
            
            if (memcmp(&stSysGenParam, &stSysGenParamBp, sizeof(IpcSysJsonPara::SysGeneralParam_t)) != 0)
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_GENERAL, &stSysGenParamBp, &stSysGenParam);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeSysDateTimeConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DateAndTime);
    }

    void action_getSysDateTimeConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DateAndTime);
    }

    void action_setSysDateTimeConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DateAndTime);
    }

    void action_sysNtpConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndNtpEnable("ntp_enable");
        ApiFixedNode<string, 4> ndServer("server", list_of("time.windows.com")("time.nist.gov")("pool.ntp.org")("UserDefined"), list_of(0)(1)(2)(255));
        ApiRangeNode<string> ndCustomServer("custom_server", 0, 63);

        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndNtpEnable);
            rep.AddMemberRange(ndServer);
            rep.AddMemberRange(ndCustomServer, NULL, "Use this variable when [server] value is [User-Defined]");
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::NtpParam_t *pstNtpParam = NULL;
            GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
            rep.AddMember(ndNtpEnable, pstNtpParam->NtpSwitch);
            rep.AddMember(ndServer, pstNtpParam->NtpServer);

            if (255 == pstNtpParam->NtpServer)
            {
                Transfer = (RS_S8 *)pstNtpParam->NtpServAddr;
                rep.AddMember(ndCustomServer, Transfer);
            }
        }
        else if (type == ACTION_SET)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_NTPSET, atoi(user_name.c_str()), remoteip);

            IpcSysJsonPara::NtpParam_t stNtpParam, stNtpParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam);
            rs_memcpy_s(&stNtpParamBp, sizeof(stNtpParam), &stNtpParam, sizeof(stNtpParam));

            if (rep.FindMember(ndNtpEnable, nValue))
            {
                stNtpParam.NtpSwitch = nValue;
            }

            if (rep.FindMember(ndServer, nValue))
            {
                stNtpParam.NtpServer = nValue;
            }

            if (rep.FindMember(ndCustomServer, Transfer))
            {
                rs_strncpy_s((RS_S8 *)stNtpParam.NtpServAddr, sizeof(stNtpParam.NtpServAddr), Transfer.c_str(), sizeof(stNtpParam.NtpServAddr) - 1);
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(&stNtpParam, &stNtpParamBp, sizeof(IpcSysJsonPara::NtpParam_t)) != 0)
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &stNtpParamBp, &stNtpParam);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeSysNtpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_NTPSettings);
    }

    void action_getSysNtpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_NTPSettings);
    }

    void action_setSysNtpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_NTPSettings);
    }

    void action_sysDstConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndDstEnable("dst_enable");
        ApiNode<bool> ndCrossyearEnable("support_crossyear");
        ApiFixedNode<int, 2> ndTimeOffset("time_offset", list_of(1)(2), list_of(0)(1));
        ApiFixedNode<string, 2> ndDstMode("dst_mode", list_of("Week")("Date"), false, 0);
        ApiRangeNode<string> ndStartDate("start_date", 10, 10);
        ApiRangeNode<string> ndEndDate("end_date", 10, 10);
        ApiFixedNode<string, 12> ndStartMonth("start_month", list_of("Jan")("Feb")("Mar")("Apr")("May")("Jun")("Jul")("Aug")("Sep")("Oct")("Nov")("Dec"), false, 0);
        ApiFixedNode<string, 12> ndEndMonth("end_month", list_of("Jan")("Feb")("Mar")("Apr")("May")("Jun")("Jul")("Aug")("Sep")("Oct")("Nov")("Dec"), false, 0);
        ApiFixedNode<string, 5> ndStartWeek("start_week", list_of("1st")("2nd")("3rd")("4th")("Last"), false, 0);
        ApiFixedNode<string, 5> ndEndWeek("end_week", list_of("1st")("2nd")("3rd")("4th")("Last"), false, 0);
        ApiFixedNode<string, 7> ndStartWeekDay("start_weekday", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiFixedNode<string, 7> ndEndWeekDay("end_weekday", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiRangeNode<string> ndStartHour("start_hour", 8, 8);
        ApiRangeNode<string> ndEndHour("end_hour", 8, 8);

        string Transfer;
        int nValue = 0;
        bool bCrossyearEnable = true;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndDstEnable);
            rep.AddMemberRange(ndCrossyearEnable);
            rep.AddMemberRange(ndTimeOffset, NULL, "", "hour");
            rep.AddMemberRange(ndDstMode, NULL, "Week mode:month week weekday hour; Date mode:date hour.");

            rep.AddMemberRange(ndStartDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMemberRange(ndEndDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMemberRange(ndStartHour, NULL, "The time format is hh:mm:ss");
            rep.AddMemberRange(ndEndHour, NULL, "The time format is hh:mm:ss");

            rep.AddMemberRange(ndStartMonth);
            rep.AddMemberRange(ndEndMonth);
            rep.AddMemberRange(ndStartWeek);
            rep.AddMemberRange(ndEndWeek);
            rep.AddMemberRange(ndStartWeekDay);
            rep.AddMemberRange(ndEndWeekDay);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::DstParam_t *pstDstParam = NULL;
            GetStructPtrM(pstDstParam, IpcSysJsonPara::DstParam_t, IpcSysJsonPara::TYPE_SYSTEM_DST);
            rep.AddMember(ndCrossyearEnable, bCrossyearEnable);
            rep.AddMember(ndDstEnable, pstDstParam->DstSwitch);
            rep.AddMember(ndTimeOffset, pstDstParam->OffSet);
            rep.AddMember(ndDstMode, pstDstParam->DstMode);
            rep.AddMember(ndStartMonth, pstDstParam->StartMonth);
            rep.AddMember(ndEndMonth, pstDstParam->EndMonth);
            rep.AddMember(ndStartWeek, pstDstParam->StartWeek);
            rep.AddMember(ndEndWeek, pstDstParam->EndWeek);
            rep.AddMember(ndStartWeekDay, pstDstParam->StartWeekDay);
            rep.AddMember(ndEndWeekDay, pstDstParam->EndWeekDay);

            if (dateToString(Transfer, pstDstParam->StartDate[0], pstDstParam->StartDate[1], pstDstParam->StartDate[2], 0))
            {
                rep.AddMember(ndStartDate, Transfer);
            }

            if (dateToString(Transfer, pstDstParam->EndDate[0], pstDstParam->EndDate[1], pstDstParam->EndDate[2], 0))
            {
                rep.AddMember(ndEndDate, Transfer);
            }

            if (timeToString(Transfer, pstDstParam->StartHour[0], pstDstParam->StartHour[1], pstDstParam->StartHour[2]))
            {
                rep.AddMember(ndStartHour, Transfer);
            }

            if (timeToString(Transfer, pstDstParam->EndHour[0], pstDstParam->EndHour[1], pstDstParam->EndHour[2]))
            {
                rep.AddMember(ndEndHour, Transfer);
            }
        }
        else if (type == ACTION_SET)
        {
            bool berr = false;
            IpcSysJsonPara::DstParam_t stDstParam, stDstParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam);
            rs_memcpy_s(&stDstParamBp, sizeof(stDstParam), &stDstParam, sizeof(stDstParam));

            if (rep.FindMember(ndDstEnable, nValue))
            {
                stDstParam.DstSwitch = nValue;
            }

            // if(stDstParam.DstSwitch)
            {
                int dateCmpRes = -1, timeCmpRes = -1;

                if (rep.FindMember(ndTimeOffset, nValue))
                {
                    stDstParam.OffSet = nValue;
                }

                if (rep.FindMember(ndDstMode, nValue))
                {
                    stDstParam.DstMode = nValue;
                }

                std::string strTimeStart;
                std::string strTimeEnd;
                if ((rep.FindMember(ndStartHour, strTimeStart)) && (rep.FindMember(ndEndHour, strTimeEnd)))
                {
                    stringToTime(strTimeStart, stDstParam.StartHour[0], stDstParam.StartHour[1], stDstParam.StartHour[2]);
                    stringToTime(strTimeEnd, stDstParam.EndHour[0], stDstParam.EndHour[1], stDstParam.EndHour[2]);

                    if (stDstParam.EndHour[0] > stDstParam.StartHour[0])
                    {
                        if ((stDstParam.EndHour[0] - stDstParam.StartHour[0] > (stDstParam.OffSet + 1)) ||
                            ((stDstParam.EndHour[0] - stDstParam.StartHour[0] == (stDstParam.OffSet + 1)) && (stDstParam.EndHour[1] > stDstParam.StartHour[1])) ||
                            ((stDstParam.EndHour[0] - stDstParam.StartHour[0] == (stDstParam.OffSet + 1)) && (stDstParam.EndHour[1] == stDstParam.StartHour[1]) && (stDstParam.EndHour[2] > stDstParam.StartHour[2])))
                        {
                            timeCmpRes = 0;
                        }
                    }
                }
                else
                {
                    return rep.SetRespond(0);
                }

                if (0 == stDstParam.DstMode)
                {
                    if (rep.FindMember(ndStartMonth, nValue))
                    {
                        stDstParam.StartMonth = nValue;
                    }

                    if (rep.FindMember(ndEndMonth, nValue))
                    {
                        stDstParam.EndMonth = nValue;
                    }

                    if (rep.FindMember(ndStartWeek, nValue))
                    {
                        stDstParam.StartWeek = nValue;
                    }

                    if (rep.FindMember(ndEndWeek, nValue))
                    {
                        stDstParam.EndWeek = nValue;
                    }

                    if (rep.FindMember(ndStartWeekDay, nValue))
                    {
                        stDstParam.StartWeekDay = nValue;
                    }

                    if (rep.FindMember(ndEndWeekDay, nValue))
                    {
                        stDstParam.EndWeekDay = nValue;
                    }

                    unsigned char u8StartWeek[4] = {0}, u8EndWeek[4] = {0};
                    u8StartWeek[1] = stDstParam.StartMonth;
                    u8StartWeek[2] = stDstParam.StartWeek;
                    u8StartWeek[3] = stDstParam.StartWeekDay;
                    u8EndWeek[1] = stDstParam.EndMonth;
                    u8EndWeek[2] = stDstParam.EndWeek;
                    u8EndWeek[3] = stDstParam.EndWeekDay;
                    if (bCrossyearEnable)
                    {
                        if (u8StartWeek[1] == u8EndWeek[1] &&
                            u8StartWeek[2] == u8EndWeek[2] &&
                            u8StartWeek[3] == u8EndWeek[3])
                        {
                            if (0 != timeCmpRes)
                            {
                                berr = true;
                            }
                        }
                    }
                    else
                    {
                        dateCmpRes = checkStartWeekAndEndWeek(u8StartWeek, u8EndWeek);
                        if (!(dateCmpRes == 1) && !(dateCmpRes == 0 && timeCmpRes == 0))
                        {
                            berr = true;
                        }
                    }
                }
                else if (1 == stDstParam.DstMode)
                {
                    if (rep.FindMember(ndStartDate, Transfer))
                    {
                        stringToDate(Transfer, stDstParam.StartDate[0], stDstParam.StartDate[1], stDstParam.StartDate[2], 0);
                    }

                    if (rep.FindMember(ndEndDate, Transfer))
                    {
                        stringToDate(Transfer, stDstParam.EndDate[0], stDstParam.EndDate[1], stDstParam.EndDate[2], 0);
                    }

                    if (bCrossyearEnable)
                    {
                        bool isIncluLeap = false;
                        time_t EndDateSec = 0, StartDateSec = 0;
                        struct tm stEndDateSec = {};
                        struct tm stStartDateSec = {};
                        stEndDateSec.tm_sec = stDstParam.EndHour[2];
                        stEndDateSec.tm_min = stDstParam.EndHour[1];
                        stEndDateSec.tm_hour = stDstParam.EndHour[0];
                        stEndDateSec.tm_mday = stDstParam.EndDate[2];
                        stEndDateSec.tm_mon = stDstParam.EndDate[1];
                        stEndDateSec.tm_year = stDstParam.EndDate[0];
                        stStartDateSec.tm_sec = stDstParam.StartHour[2];
                        stStartDateSec.tm_min = stDstParam.StartHour[1];
                        stStartDateSec.tm_hour = stDstParam.StartHour[0] + stDstParam.OffSet + 1;
                        stStartDateSec.tm_mday = stDstParam.StartDate[2];
                        stStartDateSec.tm_mon = stDstParam.StartDate[1];
                        stStartDateSec.tm_year = stDstParam.StartDate[0];

                        EndDateSec = mktime(&stEndDateSec);
                        StartDateSec = mktime(&stStartDateSec);
                        double dst_sec = difftime(EndDateSec, StartDateSec);
                        if(stDstParam.StartDate[1] > 2)
                        {
                            if(IsLeapYear(stDstParam.EndDate[0]))
                                isIncluLeap = true;
                        }
                        else{
                            if(IsLeapYear(stDstParam.StartDate[0]))
                                isIncluLeap = true;
                        }

                        if(isIncluLeap)
                        {
                            if (366 * 24 * 60 * 60 < dst_sec)
                            {
                                return rep.SetRespond(0, "The start end end time spans cannot exceed one year!");
                            }
                        }
                        else
                        {
                            if (365 * 24 * 60 * 60 < dst_sec)
                            {
                                return rep.SetRespond(0, "The start end end time spans cannot exceed one year!");
                            }
                        }
                    }
                    else if (stDstParam.EndDate[0] - stDstParam.StartDate[0] > 1)
                    {
                        return rep.SetRespond(0, "The start end end time spans cannot exceed one year!");
                    }

                    unsigned char u8StartDate[3] = {0}, u8EndDate[3] = {0};
                    rs_memcpy_s(u8StartDate, 3 * sizeof(unsigned char), stDstParam.StartDate, 3 * sizeof(unsigned char));
                    rs_memcpy_s(u8EndDate, 3 * sizeof(unsigned char), stDstParam.EndDate, 3 * sizeof(unsigned char));

                    dateCmpRes = checkStartDateAndEndDate(u8StartDate, u8EndDate);
                    if (!(dateCmpRes == 1) && !(dateCmpRes == 0 && timeCmpRes == 0))
                    {
                        berr = true;
                    }
                }
                else
                {
                    return rep.SetRespond(0);
                }

                if (berr)
                {
                    return rep.SetRespond(0, "End date must be greater than start date!");
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

             
            if (0 != memcmp(&stDstParamBp, &stDstParam, sizeof(stDstParamBp)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam, true);
                mSleep(1000); 
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeSysDstConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DSTSettings);
    }

    void action_getSysDstConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DSTSettings);
    }

    void action_setSysDstConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DSTSettings);
    }

    void getSubType(AutoReply &rep, LogSearchPara_t &logSearchParam)
    {
        int nValue = 0;
        switch (logSearchParam.Input.MainType)
        {
        case LOG_SYSTEM:
        {
            ApiFixedNode<string, 9> ndSystemSubType("sub_type", list_of("SystemStartup")("Reboot")("SystemMaintain")("Update")("ChangeTime")("Ntp")("CorrectPartCrc")("All"),
                                                    list_of(SYS_STARTUP)(SYS_REBOOT)(SYS_MAINTAIN)(SYS_UPGRADE)(SYS_TIME_MODIFY)(SYS_NTP)(SYS_CORRECT_PART_CRC)(SYS_ALL));
            if (rep.FindMember(ndSystemSubType, nValue))
            {
                logSearchParam.Input.SubType = (RS_U16)nValue;
            }
            break;
        }
        case LOG_CONFIG:
        {
            ApiFixedNode<string, CFG_MAX> ndConfigurationSubType("sub_type");
            httpoptlog::FillUserOpt2ApiNode(ndConfigurationSubType);
            if (rep.FindMember(ndConfigurationSubType, nValue))
            {
                logSearchParam.Input.SubType = (RS_U16)nValue;
            }
            break;
        }
        case LOG_ALARM:
        {
            ApiFixedNode<string, 40> ndAlarmSubType("sub_type");
            InitAlarmSubType(ndAlarmSubType);

            if (rep.FindMember(ndAlarmSubType, nValue))
            {
                logSearchParam.Input.SubType = (RS_U16)nValue;
            }
            break;
        }
        case LOG_USER_LOCAL:
        {
            ApiFixedNode<string, 8> ndAccountSubType("sub_type", list_of("Login")("Logout")("Lock")("ModifyUser")("All"),
                                                     list_of(USER_LOGIN)(USER_LOGOUT)(USER_LOCK)(USER_MODIFY)(USER_ALL));
            if (rep.FindMember(ndAccountSubType, nValue))
            {
                logSearchParam.Input.SubType = (RS_U16)nValue;
            }
            break;
        }
        case LOG_RECORD:
        {
            ApiFixedNode<string, 10> ndRecordSubType("sub_type", list_of("RecordSearch")("Playback")("RecordBackup")("All"),
                                                     list_of(REC_SEARCH)(REC_PLAYBACK)(REC_BACKUP)(RECORD_ALL));
            if (rep.FindMember(ndRecordSubType, nValue))
            {
                logSearchParam.Input.SubType = (RS_U16)nValue;
            }
            break;
        }
        case LOG_STORAGE:
        {
            ApiFixedNode<string, 7> ndStorageSubType("sub_type", list_of("FormatHDD")("NoSpaceOnDisk")("DiskError")("All"),
                                                     list_of(STOR_FORMAT)(STOR_NOSPACE)(STOR_ERR)(STOR_ALL));
            if (rep.FindMember(ndStorageSubType, nValue))
            {
                logSearchParam.Input.SubType = (RS_U16)nValue;
            }
            break;
        }
        case LOG_NETWORK:
        {
            ApiFixedNode<string, 5> ndNetworkSubType("sub_type", list_of("NetworkDown")("NetworkConnect")("NetworkError")("NetworkChangeMode")("All"),
                                                     list_of(NET_DOWN)(NET_UP)(NET_ERROR)(NET_CHANGEMODE)(NET_ALL));
            if (rep.FindMember(ndNetworkSubType, nValue))
            {
                logSearchParam.Input.SubType = (RS_U16)nValue;
            }
            break;
        }
        case LOG_ALL:
        {
            ApiFixedNode<string, 1> ndAllSubType("sub_type", list_of("All"), false, 0);
            if (rep.FindMember(ndAllSubType, nValue))
            {
                logSearchParam.Input.SubType = (RS_U16)nValue;
            }
            break;
        }
        default:
        {
            logSearchParam.Input.SubType = 0xffff;
            break;
        }
        }
    }

    void action_log(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_GET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        string Transfer;
        bool isSearchInternalLog = false;
        ApiRangeNode<string> ndInternalLogType("main_type", 0, 64);
        if (rep.FindMember(ndInternalLogType, Transfer) && Transfer == "Internal")
        {
            isSearchInternalLog = true;
        }

        ApiArrayNode ndLog("log", 0, MAX_LOG_NUM);
        ApiObjectNode ndLogItem("");

        ApiRangeNode<int> ndMaxChannel("channel_max", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);

        ApiRangeNode<string> ndStartDate("start_date", 0, 10);
        ApiRangeNode<string> ndEndDate("end_date", 0, 10);
        ApiRangeNode<string> ndStartHour("start_time", 0, 8);
        ApiRangeNode<string> ndEndHour("end_time", 0, 8);

        ApiRangeNode<string> ndUser("user", 0, 16);
        ApiRangeNode<string> ndIp("ip", 0, 16);
        ApiRangeNode<string> nddstSTime("time_src", 0, 20);
        ApiRangeNode<string> nddstETime("time_dst", 0, 20);
        ApiRangeNode<string> ndipcIp("ipc_ip", 0, 40);
        ApiRangeNode<string> nddstUser("dst_user", 0, 16);
        ApiRangeNode<string> ndmodel("model", 0, 40);
        ApiRangeNode<string> ndserialno("serial_no", 0, 20);
        ApiRangeNode<string> nduserId("user_id", -65535, 65535);
        ApiRangeNode<string> nddstUserId("dest_userid", -65535, 65535);
        ApiRangeNode<string> ndhddId("hddid", -65535, 65535);
        ApiRangeNode<string> ndLogInfoType("log_info_type", 0, 16);

        ApiFixedNode<string, 9> ndMainType("main_type");
        if (isSearchInternalLog)
        {
            ndMainType.AddValue("Internal", LOG_INTERNAL);
        }
        else
        {
            ndMainType.AddValue("System", LOG_SYSTEM);
            ndMainType.AddValue("Operate", LOG_CONFIG);
            ndMainType.AddValue("Alarm", LOG_ALARM);
            ndMainType.AddValue("Account", LOG_USER_LOCAL);
            ndMainType.AddValue("Record", LOG_RECORD);
            ndMainType.AddValue("Storage", LOG_STORAGE);
            ndMainType.AddValue("Network", LOG_NETWORK);
            ndMainType.AddValue("All", LOG_ALL);
        }

        ApiFixedNode<string, RE_OP_MAX> ndResultCode("result_code");
        httpoptlog::FillOpResult2ApiNode(ndResultCode);

        ApiFixedNode<string, 32> ndSubType("sub_type");
        ApiObjectNode ndSubTypeItem("");

        ApiFixedNode<string, 9> ndSystemSubType("sub_type", list_of("SystemStartup")("Reboot")("SystemMaintain")("Update")("ChangeTime")("Ntp")("CorrectPartCrc")("All"),
                                                list_of(SYS_STARTUP)(SYS_REBOOT)(SYS_MAINTAIN)(SYS_UPGRADE)(SYS_TIME_MODIFY)(SYS_NTP)(SYS_CORRECT_PART_CRC)(SYS_ALL));
        ApiFixedNode<string, CFG_MAX> ndConfigurationSubType("sub_type");
        httpoptlog::FillUserOpt2ApiNode(ndConfigurationSubType);

        /*
         *	all alarm sub type is:
         *	("MotionStart")("MotionEnd")("IoAlarmStart")("IoAlarmEnd")("VideoLoss")
         *	("OdStart")("OdEnd")("PidStart")("PidEnd")("LcdStart")
         *	("LcdEnd")("SodStart")("SodEnd")("PdStart")("PdEnd")
         *	("FdStart")("FdEnd")("CcStart")("CcEnd")("PirStart")
         *	("PirEnd")("ShellBroken")("SdStart")("SdEnd")("All")
         *	("TfdtStart")("TfdtEnd")("TmsStart")("TmsEnd")("TmsrStart")("TmsrEnd")
         */
        ApiFixedNode<string, 49> ndAlarmSubType("sub_type");
        InitAlarmSubType(ndAlarmSubType);

        ApiFixedNode<string, 8> ndAccountSubType("sub_type", list_of("Login")("Logout")("Lock")("ModifyUser")("All"),
                                                 list_of(USER_LOGIN)(USER_LOGOUT)(USER_LOCK)(USER_MODIFY)(USER_ALL));
        ApiFixedNode<string, 10> ndRecordSubType("sub_type", list_of("RecordSearch")("Playback")("RecordBackup")("All"),
                                                 list_of(REC_SEARCH)(REC_PLAYBACK)(REC_BACKUP)(RECORD_ALL));
        ApiFixedNode<string, 7> ndStorageSubType("sub_type", list_of("FormatHDD")("NoSpaceOnDisk")("DiskError")("All"),
                                                 list_of(STOR_FORMAT)(STOR_NOSPACE)(STOR_ERR)(STOR_ALL));
        ApiFixedNode<string, 5> ndNetworkSubType("sub_type", list_of("NetworkDown")("NetworkConnect")("NetworkError")("NetworkChangeMode")("All"),
                                                 list_of(NET_DOWN)(NET_UP)(NET_ERROR)(NET_CHANGEMODE)(NET_ALL));
        ApiFixedNode<string, 3> ndInternalSubType("sub_type", list_of("FlashWriteAbnormal")("FlashWriteOverCnt")("All"),
                                                  list_of(ILT_FLASH_WRITE_ABNORMAL)(ILT_FLASH_WRITE_OVER_CNT)(ILT_ALL));
        ApiFixedNode<string, 1> ndAllSubType("sub_type", list_of("All"), false, 0);

        ApiRangeNode<int> ndMinYear("minYear", 1752, 7999);
        ApiRangeNode<int> ndMaxYear("maxYear", 1752, 7999);

        ApiRangeNode<string> ndDateFormat("format", 0, 10);
        ApiRangeNode<string> ndTimeFormat("format", 0, 10);
        ApiNode<bool> ndRecord("record");
        ApiNode<bool> ndUnfinished("unfinished");
        ApiNode<bool> ndOvermax("over_max");
        ApiRangeNode<int> ndMaxnum("max_num", 0, 16000);

        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, 1); 
            string dateformat("MM/DD/YYYY");
            string timeformat("hh:mm:ss");

            hl::json::Value &startDateItem = rep.AddMemberRange(ndStartDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMember(ndMinYear, 2000, &startDateItem);
            rep.AddMember(ndMaxYear, 2036, &startDateItem);
            rep.AddMember(ndDateFormat, dateformat, &startDateItem);

            hl::json::Value &startTimeItem = rep.AddMemberRange(ndStartHour, NULL, "The time format is hh:mm:ss");
            rep.AddMember(ndTimeFormat, timeformat, &startTimeItem);

            hl::json::Value &endDateItem = rep.AddMemberRange(ndEndDate, NULL, "The date format is MM/DD/YYYY");
            rep.AddMember(ndMinYear, 2000, &endDateItem);
            rep.AddMember(ndMaxYear, 2036, &endDateItem);
            rep.AddMember(ndDateFormat, dateformat, &endDateItem);

            hl::json::Value &endTimeItem = rep.AddMemberRange(ndEndHour, NULL, "The time format is hh:mm:ss");
            rep.AddMember(ndTimeFormat, timeformat, &endTimeItem);

            rep.AddMemberRange(ndMainType);
            hl::json::Value &subTypeItem = rep.AddMemberRange(ndSubType, NULL, "Each range corresponds to one main_type.", "", AutoReply::MODE_R, false);

            hl::json::document::AllocatorType &allocator = rep.GetDoc().GetAllocator();

#define ADD_RANGE_DATA(apiNode)                                           \
    do                                                                    \
    {                                                                     \
        hl::json::Value objectArray(rapidjson::kArrayType);               \
        for (int i = 0; i < apiNode.GetUseCount(); ++i)                   \
        {                                                                 \
            string dstValue;                                              \
            if (apiNode.GetDstValueByIndex(i, dstValue))                  \
            {                                                             \
                hl::json::Value strValue(rapidjson::kStringType);         \
                string str = boost::lexical_cast<string>(dstValue);       \
                strValue.SetString(str.c_str(), str.length(), allocator); \
                objectArray.PushBack(strValue, allocator);                \
            }                                                             \
        }                                                                 \
        rep.AddMemberValueRange(ndSubType, objectArray, &subTypeItem);    \
    } while (0);

            if (isSearchInternalLog)
            {
                ADD_RANGE_DATA(ndInternalSubType);
            }
            else
            {
                ADD_RANGE_DATA(ndSystemSubType);
                ADD_RANGE_DATA(ndConfigurationSubType);
                ADD_RANGE_DATA(ndAlarmSubType);
                ADD_RANGE_DATA(ndAccountSubType);
                ADD_RANGE_DATA(ndRecordSubType);
                ADD_RANGE_DATA(ndStorageSubType);
                ADD_RANGE_DATA(ndNetworkSubType);
                ADD_RANGE_DATA(ndAllSubType);
            }
            rep.AddMemberRange(ndChannel);
            rep.AddMemberRange(ndRecord);
            rep.AddMemberRange(ndUnfinished, NULL, "", "", AutoReply::MODE_R);
        }
        else if (type == ACTION_GET)
        {
            LogSearchPara_t logSearchParam;
            rs_memset_s(&logSearchParam, sizeof(LogSearchPara_t), 0, sizeof(LogSearchPara_t));
            RS_U8 t_date[3] = {0}; // year(default:0 2000),month,day
            RS_U8 t_time[3] = {0}; // hour,min,sec
            int total_num = 0;
            char strError[128] = {0}, temp_str[256] = {0};
            int SubTypetmp = false; 

            if (rep.FindMember(ndMainType, nValue))
            {
                logSearchParam.Input.MainType = (LogMainType_E)nValue;
                getSubType(rep, logSearchParam);
            }
            else
            {
                return rep.SetRespond(0, "Requested log Main Type error!");
            }

#define HandleDateTime(NodeDate, NodeTime, SetParam, strType)                                                   \
    do                                                                                                          \
    {                                                                                                           \
        if (!rep.FindMember(NodeDate, Transfer))                                                                \
        {                                                                                                       \
            rs_snprintf_s(strError, sizeof(strError), sizeof(strError) - 1, "param %s Date error", #strType);   \
            break;                                                                                              \
        }                                                                                                       \
        stringToDate(Transfer, t_date[0], t_date[1], t_date[2], 0);                                             \
        if (!rep.FindMember(NodeTime, Transfer))                                                                \
        {                                                                                                       \
            rs_snprintf_s(strError, sizeof(strError), sizeof(strError) - 1, "param %s Time error", #strType);   \
            break;                                                                                              \
        }                                                                                                       \
        stringToTime(Transfer, t_time[0], t_time[1], t_time[2]);                                                \
        if (!IsLegal(t_date[0] + 2000, t_date[1], t_date[2],                                                    \
                     t_time[0], t_time[1], t_time[2]))                                                          \
        {                                                                                                       \
            DEBUG("\033[1;33;40m [%s]<%d> %sTime error :%4d-%2d-%2d %2d:%2d:%2d \033[0m\n",                     \
                  __FUNCTION__, __LINE__, #strType, t_date[0] + 2000, t_date[1], t_date[2],                     \
                  t_time[0], t_time[1], t_time[2]);                                                             \
            rs_snprintf_s(strError, sizeof(strError), sizeof(strError) - 1, "%s date or time error", #strType); \
            break;                                                                                              \
        }                                                                                                       \
        SetParam.year = t_date[0] + 2000;                                                                       \
        SetParam.month = t_date[1];                                                                             \
        SetParam.day = t_date[2];                                                                               \
        SetParam.hour = t_time[0];                                                                              \
        SetParam.minute = t_time[1];                                                                            \
        SetParam.second = t_time[2];                                                                            \
    } while (0);

            HandleDateTime(ndStartDate, ndStartHour, logSearchParam.Input.Start.time, Start);
            if (strlen(strError) > 0)
            {
                rs_snprintf_s(temp_str, sizeof(temp_str), sizeof(temp_str) - 1, "Requested param error: %s!", strError);
                return rep.SetRespond(0, temp_str);
            }

            rs_memset_s(strError, sizeof(strError), 0, sizeof(strError));
            HandleDateTime(ndEndDate, ndEndHour, logSearchParam.Input.End.time, End);
            if (strlen(strError) > 0)
            {
                rs_snprintf_s(temp_str, sizeof(temp_str), sizeof(temp_str) - 1, "Requested param error: %s!", strError);
                return rep.SetRespond(0, temp_str);
            }

            if (0 == Log::Instance()->SearchLog(&logSearchParam))
            {
                total_num = logSearchParam.Output.TotalNum;
                if (total_num >= MAX_LOG_NUM)
                {
                    rep.AddMember(ndOvermax, true);
                }

                rep.AddMember(ndMaxnum, MAX_LOG_NUM);

                Log::Instance()->LogStructToJson(rep, logSearchParam, 0, MAX_LOG_NUM, RS_FALSE, RS_FALSE);
                Log::Instance()->ReleaseLog((RS_S8 *)&(logSearchParam.Output));
            }
            else
            {
                Log::Instance()->ReleaseLog((RS_S8 *)&(logSearchParam.Output));
                return rep.SetRespond(0, "SearchLog error!", "search log failed", 500);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeLog(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;

        return action_log(*v, handle, user_name, remoteip, ACTION_RANGE);
    }

    void action_getLog(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;

        return action_log(*v, handle, user_name, remoteip, ACTION_GET);
    }

    void action_writeLog(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    }
     
    void action_factoryReset(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<string, 3> ndFactoryType("factory_type",list_of("restore_to_inactive")("restore_defaults")("factory_defaults"),list_of(0)(1)(2));
		ApiObjectNode ndencPwd("base_secondary_authentication");
		ApiRangeNode<string> ndcipher("cipher", 0, 1024);
		ApiRangeNode<int> ndseq("seq", 0, 1000000);
		std::string sTransfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndFactoryType);
        }
        else if(type == ACTION_GET)
        {
            rep.AddMember(ndFactoryType,2);
        }
        else if (type == ACTION_SET)
        {
			bool bFind = false;
			const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
			if (bFind && objInfo.IsObject())
			{
				if (rep.FindMember(ndcipher, sTransfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo))
				{
					if (!authentication(rep, nValue, sTransfer.c_str(), atoi(user_name.c_str()), remoteip))
						return rep.SetRespond(0, "authentication failure!", "current_pwd_error");
				}
				else
				{
					return rep.SetRespond(0, "The request data auth error!");
				}
			}
			else
			{
				return rep.SetRespond(0, "The request data auth error!");
			}

            httpoptlog::WebEventOptLog optlog(NET_CLT_DEFALUTEALL, atoi(user_name.c_str()), remoteip);

            bool bDefaultChannel = false, bDefaultStorage = false, bDefaultAlarm = false, bDefaultThermal = false,
                 bDefaultEvent = false, bDefaultNetwork = false, bDefaultSystem = false,bDefaultUser = false,
                 bDefaultExceptNetwork = false, bDefaultPtz = false, bRestart = false;

            bool bInactive = false,bRestore = false,bFactory = false;

            if (rep.FindMember(ndFactoryType, nValue))
            {
                if(nValue == 0)
                {
                    bInactive = true;
                }
                else if(nValue == 1)
                {
                    bRestore = true;
                }
                else if(nValue == 2)
                {
                    bFactory = true;
                }
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            
            ReadOnlyparam_t stReadOnlyParam = {0};
			pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
            if (stReadOnlyParam.product_magic == 0x41545046)
            {
                stReadOnlyParam.product_magic = 0x544D5046;
				pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam);
            }

            int start = 0, end = 0, i = 0;
            std::vector<unsigned int> vDefaultSchType;

            if (bInactive)
            {
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECOVERPWD);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_USERLOGININFO);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_USER);
                bRestart = true;
            }

            if (bRestore)
            {
                bDefaultChannel = true;
                bDefaultStorage = true;
                bDefaultAlarm = true;
                bDefaultNetwork = true;
                bDefaultExceptNetwork = true;
                bDefaultSystem = true;
#ifdef _SUPPORT_INT_V3_
            if (CIntelligent::Instance()->HasChnSupportIntType())
            {
                bDefaultEvent = true;
            }
#endif
#ifdef _SUPPORT_THERMAL_
                bDefaultThermal = true;
#endif
#ifdef __RS_DOME__
                bDefaultPtz = true;
#endif
            }

            if (bFactory)
            {
                bDefaultChannel = true;
                bDefaultStorage = true;
                bDefaultAlarm = true;
                bDefaultNetwork = true;
                bDefaultExceptNetwork = false;
                bDefaultSystem = true;
                bDefaultUser = true;
#ifdef _SUPPORT_INT_V3_
            if (CIntelligent::Instance()->HasChnSupportIntType())
            {
                bDefaultEvent = true;
            }
#endif
#ifdef _SUPPORT_THERMAL_
                bDefaultThermal = true;
#endif
#ifdef __RS_DOME__
                bDefaultPtz = true;
#endif

#if defined(_SUPPORT_SYSTEM_VOICEBROADCAST_)
             	VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_RESET);
#endif
            }
            
            if (bDefaultNetwork || bDefaultSystem)
            {
                bRestart = true;
            }

            if (bDefaultChannel)
            {
                IpcSysJsonPara::ColorParam_t ColorParam[MAX_CHN_NUM], ColorParamBp[MAX_CHN_NUM];
                IpcSysJsonPara::ColorParam_t BlackWhiteColorParam[MAX_CHN_NUM], BlackWhiteColorParamBp[MAX_CHN_NUM];
                IpcSysJsonPara::CameraParam_t camera[MAX_CHN_NUM], cameraBp[MAX_CHN_NUM];
                IpcSysJsonPara::CameraParam_t camera_night[MAX_CHN_NUM], camera_nightBp[MAX_CHN_NUM];
                IpcSysJsonPara::MainStreamParam_t alarmStreamParam[MAX_CHN_NUM], alarmStreamParamBp[MAX_CHN_NUM];
                IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
                IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
                IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
#ifndef __RS_DOME__
                IpcSysJsonPara::PreviewCtrl_t OldPreviewCtrl[MAX_CHN_NUM], NewPreviewCtrl[MAX_CHN_NUM];
#endif
#ifdef _SUPPORT_STREAM_FOURTH_
                IpcSysJsonPara::MobileStreamParam_t fourthStreamParam[MAX_CHN_NUM], fourthStreamParamBp[MAX_CHN_NUM];
#endif
#ifdef _SUPPORT_THERMAL_
                IpcSysJsonPara::ThermalCameraParam_t TempCamera, TempCameraBp;
#endif

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParamBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_nightBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, alarmStreamParamBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp);
#ifndef __RS_DOME__
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, OldPreviewCtrl);
#endif
#ifdef _SUPPORT_STREAM_FOURTH_
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp);
#endif
#ifdef _SUPPORT_THERMAL_
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, TempCameraBp);
#endif

                start = IpcSysJsonPara::TYPE_LIVE_GENERAL;
#ifndef __RS_DOME__
                end = IpcSysJsonPara::TYPE_PREVIEW_CTRL;
#else
                end = IpcSysJsonPara::TYPE_LIVE_INT_MANAGE;
#endif
                for (i = start; i <= end; i++)
                {
                    pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                }

#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
                if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
                {
                    for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
                    {
                        PrivacyZone::Instance()->SavePrivacyZoneParam(u8Chn);
                    }
                }
#endif
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_COLOR);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR);
#ifdef _SUPPORT_THERMAL_
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA);
#endif

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_night);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, alarmStreamParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);

#ifdef __RS_DOME__
                IpcSysJsonPara::DomeParam_t stDomeParam;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
                for (RS_U8 i = 0; i < MAX_COVER_NUM; i++)
                {
                    stDomeParam.stDomePrivateParam.stPrivate_point[i].PresetBusy = 0;
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
#endif

#ifdef _SUPPORT_STREAM_FOURTH_
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam);
#endif
#ifdef _SUPPORT_THERMAL_
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, TempCamera);
#endif

#ifndef __RS_DOME__
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, NewPreviewCtrl);
#endif

				if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
				{
	                IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
	                GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
	                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	                {
	                    if (!pstCover[s32Chn][0].CoverEnable)
	                    {
	                        if (subStreamParam[s32Chn].Resolution == RES_QVGA)
	                        {
	                            subStreamParam[s32Chn].Resolution = RES_VGA;
	                        }
	                        if (mobileStreamParam[s32Chn].Resolution == RES_QVGA)
	                        {
	                            mobileStreamParam[s32Chn].Resolution = RES_VGA;
	                        }
	                    }
	                }
				}

                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);

                start = IpcSysJsonPara::TYPE_RECORD_GENERAL;
                end = IpcSysJsonPara::TYPE_RECORD_COLOR;

                for (i = start; i <= end; i++)
                {
                    pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                }

                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_CAPTURE);

                start = IpcSysJsonPara::TYPE_STREAM_MAIN;
                end = IpcSysJsonPara::TYPE_STREAM_AREA;

                for (i = start; i <= end; i++)
                {
                    pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                }

#ifdef SUPPORT_FOURTH_STREAM
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_STREAM_FOURTH);
#endif

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
#ifdef SUPPORT_FOURTH_STREAM
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam);
#endif

#if defined(_SDK_NT98529_) && defined(_SDK_MEM_768M_) 
                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    unsigned int u32ChnBit = 0;

                    if (CIntelligent::Instance()->CheckAiSwitchValue(s32Chn) && !bDefaultEvent)
                    {
                        mainStreamParam[s32Chn].Fps = 25;
                        subStreamParam[s32Chn].Fps = 25;
                        mobileStreamParam[s32Chn].Fps = 25;

                        mainStreamParam[s32Chn].IFrameInterval = mainStreamParam[s32Chn].Fps * 2;
                        subStreamParam[s32Chn].IFrameInterval = subStreamParam[s32Chn].Fps * 2;
                        mobileStreamParam[s32Chn].IFrameInterval = mobileStreamParam[s32Chn].Fps * 2;

                        SET_BIT_UNINT(&u32ChnBit, s32Chn);
                    }

                    if (u32ChnBit)
                    {
                        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, u32ChnBit, false);
                        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, u32ChnBit, false);
                        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, u32ChnBit, false);
                    }
                }
#endif

                
                if (bDefaultChannel)
                {
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_LIVE_GENERAL);
                }

                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_VOLUME);

                if (bRestart != RS_TRUE)
                {
                    if (pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable == RS_TRUE)
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParamBp, BlackWhiteColorParam);
                    }
                    else
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp, ColorParam);
                    }

                    if (memcmp(camera, cameraBp, sizeof(camera)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp, camera);
                    }

                    if (memcmp(alarmStreamParam, alarmStreamParamBp, sizeof(alarmStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_ALARM, alarmStreamParamBp, alarmStreamParam);
                    }

                    if (memcmp(mainStreamParam, mainStreamParamBp, sizeof(mainStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
                    }

                    if (memcmp(subStreamParam, subStreamParamBp, sizeof(subStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
                    }

                    if (memcmp(mobileStreamParam, mobileStreamParamBp, sizeof(mobileStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);

                        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                        {
                            if (mobileStreamParam->VideoSwtich != mobileStreamParamBp->VideoSwtich) 
                            {
                                unsigned int u32ChnBit = 0;
                                SET_BIT_UNINT(&u32ChnBit, s32Chn);

                                ALARM_INFO_S stAlarmInfo{};
                                stAlarmInfo.AlarmType = STREAM_STATUS_CHANGE;
                                stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
                                stAlarmInfo.RebootResCode = REBOOT_CODE_UNDEF;
								newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
                            }
                        }
                    }

#ifdef SUPPORT_FOURTH_STREAM
                    if (memcmp(fourthStreamParam, fourthStreamParamBp, sizeof(fourthStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp, fourthStreamParam);
                    }
#endif

                    if (memcmp(ColorParam, ColorParamBp, sizeof(ColorParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp, ColorParam);
                    }

                    if (memcmp(camera_night, camera_nightBp, sizeof(camera_night)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_nightBp, camera_night);
                    }

#ifndef __RS_DOME__
                    if (memcmp(NewPreviewCtrl, OldPreviewCtrl, sizeof(NewPreviewCtrl)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, OldPreviewCtrl, NewPreviewCtrl);
                    }
#endif

#ifdef _SUPPORT_THERMAL_
                    if (memcmp(&TempCamera, &TempCameraBp, sizeof(TempCamera)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA, &TempCameraBp, &TempCamera);
                    }
#endif

                    
#ifdef _SUPPORT_INT_V3_
                    if (bDefaultEvent == false)
                    {
                        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                        {
                            CIntelligent::Instance()->HandleAlarmOsdSwitch(s32Chn);
                        }
                    }
#endif

#if defined(__PLATFORM_MTK_SSC327DE__)
                    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                    {
                        if (MainThread::Instance()->JudgeSteamParamNeedReboot(s32Chn, (void *)mainStreamParam, (void *)mainStreamParamBp, MENC_TYPE_BIGSTREAM))
                        {
                            bRestart = RS_TRUE;
                            break;
                        }
                        if (MainThread::Instance()->JudgeSteamParamNeedReboot(s32Chn, (void *)subStreamParam, (void *)subStreamParamBp, MENC_TYPE_SMALLSTREAM))
                        {
                            bRestart = RS_TRUE;
                            break;
                        }
                        if (MainThread::Instance()->JudgeSteamParamNeedReboot(s32Chn, (void *)mobileStreamParam, (void *)mobileStreamParamBp, MENC_TYPE_MOBILESTREAM))
                        {
                            bRestart = RS_TRUE;
                            break;
                        }
#ifdef SUPPORT_FOURTH_STREAM
                        if (MainThread::Instance()->JudgeSteamParamNeedReboot(s32Chn, (void *)fourthStreamParam, (void *)fourthStreamParamBp, MENC_TYPE_FOURTHSTREAM))
                        {
                            bRestart = RS_TRUE;
                            break;
                        }
#endif
                    }
#endif
                }

                
                pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_IMAGE, vDefaultSchType);
            }

            if (bDefaultPtz)
            {
                if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
                {
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PTZ);
                    CIntfDomeManage::Instance()->CtrCancelTrackMode(); 
                    DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
                    CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_CMD_DEFAULT, &PtzCtrlInfo);
                }
            }

            if (bDefaultNetwork)
            {
#if defined(_UI_5_0_)
                IpcSysJsonPara::NewIPFilterParam_t stNewIpfilter, stNewIpfilterBp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stNewIpfilterBp);
#endif
                IpcSysJsonPara::NEW_IEEE8021XParam_t ieee8021Param, ieee8021Parambp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_IEEE8021X, ieee8021Parambp);

				IpcSysJsonPara::HttpsParam_t httpsParam, httpsParamBp;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, httpsParamBp);

				IpcSysJsonPara::RtspParam_t rtspParam, rtspParamBp;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, rtspParamBp);
				
                if (bDefaultNetwork && bDefaultExceptNetwork == false) 
                {
                    bRestart = RS_TRUE;
                    start = IpcSysJsonPara::TYPE_NETWORK_GRNERAL;
                }
                else
                {
                    start = IpcSysJsonPara::TYPE_NETWORK_3G;
                }

                end = IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE; 

                for (i = start; i < end; i++)
                {
                    pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                }

                start = IpcSysJsonPara::TYPE_NETWORK_PUSH;
                end = IpcSysJsonPara::TYPE_NETWORK_VVPUSH;

                for (i = start; i < end; i++)
                {
                    if(bRestore && i == IpcSysJsonPara::TYPE_NETWORK_SNMP)
                    {
                        continue;
                    }
                    pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                }

#ifdef _SUPPORT_NETWORK_WIFI_
                if (ExceptNetwork == false)
                {
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
                }
#endif

#ifdef _SUPPORT_NETWORK_WIFI_56X_
				if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x && bDefaultExceptNetwork == false)
				{
					pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
				}
#endif
                if(!bRestore)
                {
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_SNMP);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
                #ifdef _SUPPORT_NETWORK_IEEE8021X_
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_IEEE8021X);
                #endif
                }
                    
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_STREAM_ALARM);

#ifdef _SUPPORT_RTMP_
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_RTMP);
#endif
#ifdef _SUPPORT_EVENTPUSH_
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_EVENT);
#endif
#if defined(_UI_5_0_)
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW);

                if (bRestart != RS_TRUE)
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stNewIpfilter);
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, &stNewIpfilterBp, &stNewIpfilter);
                }

				if(bRestore)
				{
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, httpsParam);
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, rtspParam);
					httpsParam.HttpsPort = httpsParamBp.HttpsPort;
					rtspParam.RtspPort = rtspParamBp.RtspPort;			
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, httpsParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, rtspParam, false);
				}			
#else
                IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
                IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
                IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
#ifdef SUPPORT_FOURTH_STREAM
                IpcSysJsonPara::MobileStreamParam_t fourthStreamParam[MAX_CHN_NUM], fourthStreamParamBp[MAX_CHN_NUM];
#endif

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp);
#ifdef SUPPORT_FOURTH_STREAM
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp);
#endif

                start = TYPE_STREAM_MAIN;
                end = TYPE_STREAM_AREA;

                for (i = start; i <= end; i++)
                {
                    pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                }

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
#ifdef SUPPORT_FOURTH_STREAM
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam);
#endif
                
                if (pDefaultset.DisplaySet_flag)
                {
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_LIVE_GENERAL);
                }

                if (bRestart == false)
                {
                    if (memcmp(mainStreamParam, mainStreamParamBp, sizeof(mainStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
                    }

                    if (memcmp(subStreamParam, subStreamParamBp, sizeof(subStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
                    }

                    if (memcmp(mobileStreamParam, mobileStreamParamBp, sizeof(mobileStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
                    }

#ifdef SUPPORT_FOURTH_STREAM
                    if (memcmp(fourthStreamParam, fourthStreamParamBp, sizeof(fourthStreamParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp, fourthStreamParam);
                    }
#endif
                }
#endif
                
                pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_NETWORK, vDefaultSchType);
            }

            if (bDefaultAlarm)
            {
                 

                IpcSysJsonPara::FloodLightParam_t NewFloodParam[MAX_CHN_NUM], OldFloodParam[MAX_CHN_NUM];
#ifdef _SUPPORT_COMBINED_ALARM_
                IpcSysJsonPara::CombinationAlarm_Param_t stCombinationAlarm[MAX_COMBINEDALARM_NUM], stCombinationAlarmBp[MAX_COMBINEDALARM_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, OldFloodParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_COMBINED, stCombinationAlarmBp);
#endif
#ifdef _SUPPORT_EVENTPUSH_
                IpcSysJsonPara::EventMotionParam_t NewEventMotionParam[MAX_CHN_NUM], OldEventMotionParam[MAX_CHN_NUM];
#endif

#ifdef _SUPPORT_EVENTPUSH_
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, OldEventMotionParam);
#endif
                start = IpcSysJsonPara::TYPE_ALARM_IO;
                end = IpcSysJsonPara::TYPE_ALARM_OD;

                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_IO);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_VoiceAlarm_PARAM); 
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_COMBINED);   
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_DISARMING);

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, NewFloodParam);
				
				DisarmManage::Instance()->SwitchToIpcDisarm();

#ifndef __RS_DOME__
                IpcSysJsonPara::PreviewCtrl_t NewPreviewParam[MAX_CHN_NUM], OldPreviewParam[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, OldPreviewParam);
                rs_memcpy_s(NewPreviewParam, sizeof(NewPreviewParam), OldPreviewParam, sizeof(NewPreviewParam));
                for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                {
                    NewPreviewParam[ch].FlashLight = NewFloodParam[ch].FloodLightMode;
                    NewPreviewParam[ch].FlashFrequency = NewFloodParam[ch].StrobeFrequency;
                    NewPreviewParam[ch].FloodLightValue = 50;
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, NewPreviewParam, false);
#endif

                if (bRestart == false)
                {
#ifndef __RS_DOME__
                    if (memcmp(NewPreviewParam, OldPreviewParam, sizeof(NewPreviewParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, OldPreviewParam, NewPreviewParam);
                    }
#endif

                    if (memcmp(NewFloodParam, OldFloodParam, sizeof(NewFloodParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, OldFloodParam, NewFloodParam);
                    }
#ifdef _SUPPORT_COMBINED_ALARM_
                    if (memcmp(stCombinationAlarm, stCombinationAlarmBp, sizeof(stCombinationAlarm)))
                    {
                        CombinedAlarm::instance().updateParm(stCombinationAlarm);
                    }
#endif
                }

                IpcSysJsonPara::VolumeParam_t volumeParam, volumeParamBp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
                rs_memcpy_s(&volumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), &volumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));

                
                if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable) 
                {
                    volumeParam.SirenVolume = 9;
                }
                else
                {
                    volumeParam.SirenVolume = 7;
                }
                

                if (0 != memcmp(&volumeParam, &volumeParamBp, sizeof(volumeParam)))
                {
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);

                    if (bRestart == false)
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &volumeParamBp, &volumeParam);
                    }
                }

                IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
                for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                {
                    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag || pIpcJParmManage().getFuncSwitch()->SMDFloodLightFlag)
                    {
                        SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_MD);
                        SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_PIR);
                        SET_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_VT);

                        CLR_BIT_UNINT(&stDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_IO);
                    }

                    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable)
                    {
                        SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_MD);
                        SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_PIR);
                        SET_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_VT);

                        CLR_BIT_UNINT(&stDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_IO);
                    }

                    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
                    {
                        SET_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_MD);
                        SET_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_PIR);

                        CLR_BIT_UNINT(&stDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_IO);
                    }
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, false);

                
                pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_EVENT, vDefaultSchType);
            }

            if (bDefaultStorage)
            {
                start = IpcSysJsonPara::TYPE_STORAGE_DEVICE;
                end = IpcSysJsonPara::TYPE_PRESET_INFO_PARAM;

                for (i = start; i <= end; i++)
                {
#ifdef __RS_DOME__
                    pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
#else
                    if (i != IpcSysJsonPara::TYPE_PTZ_SETING)
                    {
                        pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                    }
#endif
                }

                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);

#ifdef __RS_DOME__
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
#endif

#ifdef _SUPPORT_NETHDD_
                IpcSysJsonPara::NASDeviceInfo_t stNASDeviceNew, stNASDeviceOld;
                rs_memset_s(&stNASDeviceNew, sizeof(IpcSysJsonPara::NASDeviceInfo_t), 0, sizeof(IpcSysJsonPara::NASDeviceInfo_t));
                rs_memset_s(&stNASDeviceOld, sizeof(IpcSysJsonPara::NASDeviceInfo_t), 0, sizeof(IpcSysJsonPara::NASDeviceInfo_t));

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stNASDeviceOld);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NAS_DEVICE);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stNASDeviceNew);
#endif
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

                if (bRestart == false)
                {
#if defined(_SUPPORT_CLOUDSTORAGE_)
                    CDropbox::Instance()->setAppKeySecretAndRefreshToken("", "", "");
                    CDropbox::Instance()->timeToRefreshAccToken(1);
                    CDropbox::Instance()->setAccessToken("");
#endif

#ifdef _SUPPORT_NETHDD_
                    if (memcmp(&stNASDeviceOld, &stNASDeviceNew, sizeof(IpcSysJsonPara::NASDeviceInfo_t)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NAS_DEVICE, &stNASDeviceOld, &stNASDeviceNew);
                    }
#endif
                }

                
                pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_NORMALRECORD, vDefaultSchType);
                pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_CAPTURE, vDefaultSchType);
            }

#ifdef _SUPPORT_THERMAL_
            if (bDefaultThermal)
            {
                IpcSysJsonPara::FireDetectionParam_t OldFireParam, NewFireParam;
                IpcSysJsonPara::MeasureParam_t OldMeasureParam, NewMeasureParam;

                 
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, OldFireParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, OldMeasureParam);

                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_FIRE);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_MEASURE);

                 
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, NewFireParam);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, NewMeasureParam);

                if (bRestart == false)
                {
                    if (memcmp(&NewFireParam, &OldFireParam, sizeof(NewFireParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FIRE, &OldFireParam, &NewFireParam);
                    }

                    if (memcmp(&NewMeasureParam, &OldMeasureParam, sizeof(NewMeasureParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &OldMeasureParam, &NewMeasureParam);
                    }
                }

                IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag || pIpcJParmManage().getFuncSwitch()->SMDFloodLightFlag)
                    {
                        SET_BIT_UNINT(&stDeterrenceParam[s32Chn].FloodLightLinkSwitch, DETERRENCE_FIRE);
                        SET_BIT_UNINT(&stDeterrenceParam[s32Chn].FloodLightLinkSwitch, DETERRENCE_MEASURE);
                    }

                    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable)
                    {
                        SET_BIT_UNINT(&stDeterrenceParam[s32Chn].WarningLightLinkSwitch, DETERRENCE_FIRE);
                        SET_BIT_UNINT(&stDeterrenceParam[s32Chn].WarningLightLinkSwitch, DETERRENCE_MEASURE);
                    }

                    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
                    {
                        CLR_BIT_UNINT(&stDeterrenceParam[s32Chn].SirenLinkSwitch, DETERRENCE_FIRE);
                        CLR_BIT_UNINT(&stDeterrenceParam[s32Chn].SirenLinkSwitch, DETERRENCE_MEASURE);
                    }
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, false);

                
                pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_DEVICE, vDefaultSchType);
            }
#endif

            if (bDefaultEvent)
            {
                 
                IpcSysJsonPara::MotionParam_t OldMDParam[MAX_CHN_NUM], NewMDParam[MAX_CHN_NUM];
                IpcSysJsonPara::ODParam_t OldODParam[MAX_CHN_NUM], NewODParam[MAX_CHN_NUM];
                IpcSysJsonPara::SoundDetectionParam_t OldSoundDetectionParam[MAX_CHN_NUM], NewSoundDetectionParam[MAX_CHN_NUM];

                IpcSysJsonPara::PerimeterParam_t OldPerimeterParam[MAX_CHN_NUM], NewPerimeterParam[MAX_CHN_NUM];
                IpcSysJsonPara::PerimeterLineParam_t OldPerimeterLineParam[MAX_CHN_NUM], NewPerimeterLineParam[MAX_CHN_NUM];
                IpcSysJsonPara::OscParam_t OldOscParam[MAX_CHN_NUM], NewOscParam[MAX_CHN_NUM];
                IpcSysJsonPara::PDFDCCParam_t OldPdParam[MAX_CHN_NUM], NewPdParam[MAX_CHN_NUM];
                IpcSysJsonPara::MultiTypeRecParam_t OldMtrParam[MAX_CHN_NUM], NewMtrParam[MAX_CHN_NUM];
                IpcSysJsonPara::PDFDCCParam_t OldFdParam[MAX_CHN_NUM], NewFdParam[MAX_CHN_NUM];
                IpcSysJsonPara::PDFDCCParam_t OldCcParam[MAX_CHN_NUM], NewCcParam[MAX_CHN_NUM];
                IpcSysJsonPara::HeatMapParam_t OldHmParam[MAX_CHN_NUM], NewHmParam[MAX_CHN_NUM];
                IpcSysJsonPara::CDQDParam_t OldCdParam[MAX_CHN_NUM], NewCdParam[MAX_CHN_NUM];
                IpcSysJsonPara::CDQDParam_t OldQdParam[MAX_CHN_NUM], NewQdParam[MAX_CHN_NUM];
                IpcSysJsonPara::LPDParam_t OldLpdParam[MAX_CHN_NUM], NewLpdParam[MAX_CHN_NUM];
                IpcSysJsonPara::RSDParam_t OldRsdParam[MAX_CHN_NUM], NewRsdParam[MAX_CHN_NUM];
                IpcSysJsonPara::Aifaceatd_Param_t OldFatdParam[MAX_CHN_NUM], NewFatdParam[MAX_CHN_NUM];
                IpcSysJsonPara::FaceAttribute_Param_t OldFatbParam[MAX_CHN_NUM], NewFatbParam[MAX_CHN_NUM];
                IpcSysJsonPara::IntrusionParam_t OldIntrusionParam[MAX_CHN_NUM], NewIntrusionParam[MAX_CHN_NUM];
                IpcSysJsonPara::RegionEnterExitParam_t OldEntranceParam[MAX_CHN_NUM], NewEntranceParam[MAX_CHN_NUM];
                IpcSysJsonPara::RegionEnterExitParam_t OldExitingParam[MAX_CHN_NUM], NewExitingParam[MAX_CHN_NUM];
                 if (pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
                {
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE);
                }

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, OldMDParam);
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_MOTION);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, NewMDParam);
                if ((bRestart == false) && (memcmp(NewMDParam, OldMDParam, sizeof(NewMDParam))))
                {
                    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, OldMDParam, NewMDParam);
                }

                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, OldODParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_OD);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, NewODParam);
                    if ((bRestart == false) && (memcmp(NewODParam, OldODParam, sizeof(NewODParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OD, OldODParam, NewODParam);
                    }
                }   
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, OldOscParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_OSC);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, NewOscParam);
                    if ((bRestart == false) && (memcmp(NewOscParam, OldOscParam, sizeof(NewOscParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC, OldOscParam, NewOscParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, OldPdParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_PD);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, NewPdParam);
                    if ((bRestart == false) && (memcmp(NewPdParam, OldPdParam, sizeof(NewPdParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, OldPdParam, NewPdParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MULTITYPE))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, OldMtrParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_MULTITYPE);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, NewMtrParam);
                    if ((bRestart == false) && (memcmp(NewMtrParam, OldMtrParam, sizeof(NewMtrParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, OldMtrParam, NewMtrParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, OldFdParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_FD);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, NewFdParam);
                    if ((bRestart == false) && (memcmp(NewFdParam, OldFdParam, sizeof(NewFdParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, OldFdParam, NewFdParam);
                    }

                    #if !defined(__PLATFORM_NT9856X__)
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATT, OldFatbParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_AIFACEATT);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATT, NewFatbParam);
                    if ((bRestart == false) && (memcmp(NewFatbParam, OldFatbParam, sizeof(NewFatbParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_AIFACEATT, OldFatbParam, NewFatbParam);
                    }
                    #endif
                }
            #ifndef __PLATFORM_NT9856X__        
                if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATD, OldFatdParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_AIFACEATD);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATD, NewFatdParam);
                    if ((bRestart == false) && (memcmp(NewFatdParam, OldFatdParam, sizeof(NewFatdParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_AIFACEATD, OldFatdParam, NewFatdParam);
                    }
                }
            #endif
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, OldCcParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_CC);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, NewCcParam);
                    if ((bRestart == false) && (memcmp(NewCcParam, OldCcParam, sizeof(NewCcParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, OldCcParam, NewCcParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, OldHmParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_HEATMAP);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, NewHmParam);
                    if ((bRestart == false) && (memcmp(NewHmParam, OldHmParam, sizeof(NewHmParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_HEATMAP, OldHmParam, NewHmParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, OldLpdParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_LPD);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, NewLpdParam);
                    if ((bRestart == false) && (memcmp(NewLpdParam, OldLpdParam, sizeof(NewLpdParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, OldLpdParam, NewLpdParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, OldIntrusionParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_INTRUSION);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, NewIntrusionParam);
                    if ((bRestart == false) && (memcmp(NewIntrusionParam, OldIntrusionParam, sizeof(NewIntrusionParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_INTRUSION, OldIntrusionParam, NewIntrusionParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, OldEntranceParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, NewEntranceParam);
                    if ((bRestart == false) && (memcmp(NewEntranceParam, OldEntranceParam, sizeof(NewEntranceParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, OldEntranceParam, NewEntranceParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, OldExitingParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, NewExitingParam);
                    if ((bRestart == false) && (memcmp(NewExitingParam, OldExitingParam, sizeof(NewExitingParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, OldExitingParam, NewExitingParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, OldPerimeterLineParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, NewPerimeterLineParam);
                    if ((bRestart == false) && (memcmp(NewPerimeterLineParam, OldPerimeterLineParam, sizeof(NewPerimeterLineParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, OldPerimeterLineParam, NewPerimeterLineParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, OldPerimeterParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, NewPerimeterParam);
                    if ((bRestart == false) && (memcmp(NewPerimeterParam, OldPerimeterParam, sizeof(NewPerimeterParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, OldPerimeterParam, NewPerimeterParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, OldCdParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, NewCdParam);
                    if ((bRestart == false) && (memcmp(NewCdParam, OldCdParam, sizeof(NewCdParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, OldCdParam, NewCdParam);
                    }
                }
                if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, OldQdParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, NewQdParam);
                    if ((bRestart == false) && (memcmp(NewQdParam, OldQdParam, sizeof(NewQdParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, OldQdParam, NewQdParam);
                    }
                }       
                if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, OldSoundDetectionParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SOUND_DETECTION);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, NewSoundDetectionParam);
                    if ((bRestart == false) && (memcmp(NewSoundDetectionParam, OldSoundDetectionParam, sizeof(NewSoundDetectionParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SOUND_DETECTION, OldSoundDetectionParam, NewSoundDetectionParam);
                    }
                }           
                if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
                {
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, OldRsdParam);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_RSD);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, NewRsdParam);
                    if ((bRestart == false) && (memcmp(NewRsdParam, OldRsdParam, sizeof(NewRsdParam))))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_RSD, OldRsdParam, NewRsdParam);
                    }
                }
            
                if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
                {
                    IpcSysJsonPara::DomeParam_t stDomeParam;
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
                    stDomeParam.stDomeTrackParam.u8PDTrackSwitch = 0;
                    stDomeParam.stDomeTrackParam.u8AutoTrackSwitch = 0;
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
                    CIntfDomeManage::Instance()->CtrCancelTrackMode(); 
                }

                IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag || pIpcJParmManage().getFuncSwitch()->SMDFloodLightFlag)
                    {
                        for (int i = DETERRENCE_LCD; i <= DETERRENCE_AD; i++)
                        {
                            SET_BIT_UNINT(&stDeterrenceParam[s32Chn].FloodLightLinkSwitch, i);
                        }
                        for (int i = DETERRENCE_INTRUSION; i <= DETERRENCE_REGIONEXITING; i++)
                        {
                            SET_BIT_UNINT(&stDeterrenceParam[s32Chn].FloodLightLinkSwitch, i);
                        }
                    }

                    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable)
                    {
                        for (int i = DETERRENCE_LCD; i <= DETERRENCE_AD; i++)
                        {
                            SET_BIT_UNINT(&stDeterrenceParam[s32Chn].WarningLightLinkSwitch, i);
                        }
                        for (int i = DETERRENCE_INTRUSION; i <= DETERRENCE_REGIONEXITING; i++)
                        {
                            SET_BIT_UNINT(&stDeterrenceParam[s32Chn].WarningLightLinkSwitch, i);
                        }
                    }

                    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
                    {
                        for (int i = DETERRENCE_LCD; i <= DETERRENCE_VT; i++)
                        {
                            CLR_BIT_UNINT(&stDeterrenceParam[s32Chn].SirenLinkSwitch, i);
                        }
                        for (int i = DETERRENCE_INTRUSION; i <= DETERRENCE_REGIONEXITING; i++)
                        {
                            CLR_BIT_UNINT(&stDeterrenceParam[s32Chn].SirenLinkSwitch, i);
                        }
                        CLR_BIT_UNINT(&stDeterrenceParam[s32Chn].SirenLinkSwitch, DETERRENCE_MD);
                    }
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, false);

                
                pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_INT, vDefaultSchType);
            }

            if (bDefaultSystem)
            {
                MainThread::Instance()->m_bSystemReboot = RS_TRUE;
                if(bDefaultUser)
                {
                    start = IpcSysJsonPara::TYPE_SYSTEM_USER;
                    end = IpcSysJsonPara::TYPE_SYSTEM_DST;

                    IpcSysJsonPara::NtpParam_t NtpParam, NtpParambp;
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, NtpParambp);
                    IpcSysJsonPara::DstParam_t DstParam, DstParambp;
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, DstParambp);

                    for (i = start; i <= end; i++)
                    {
                        pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                    }
                    
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
    #ifdef _SUPPORT_URMETHTTP_
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    #endif
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECOVERPWD);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_USERLOGININFO);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PUSHMSGPARAM);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_LOG_COLLECT);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_P2PSERVER);
    #ifdef _SUPPORT_RS_CLOUD_
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_MOBILE_PUSH);
    #endif
    #ifdef _SUPPORT_RSPUSH_
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_MOBILEINFO);
    #endif
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SCHEDULE_TEMPLATE);

                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, NtpParam);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, DstParam);
                    if (memcmp(&NtpParam, &NtpParambp, sizeof(NtpParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &NtpParambp, &NtpParam);
                    }
                }
                else
                {
                    start = IpcSysJsonPara::TYPE_SYSTEM_NTP;
                    end = IpcSysJsonPara::TYPE_SYSTEM_DST;

                    IpcSysJsonPara::NtpParam_t NtpParam, NtpParambp;
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, NtpParambp);
                    IpcSysJsonPara::DstParam_t DstParam, DstParambp;
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, DstParambp);
                    IpcSysJsonPara::SysGeneralParam_t SysGenparambp = {0};
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenparambp); 
                    for (i = start; i <= end; i++)
                    {
                        pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
                    }
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
                    if(bRestore)
                    {
                        IpcSysJsonPara::SysGeneralParam_t SysGenparam = {0};
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenparam); 
                        SysGenparam.P2PSwitch = SysGenparambp.P2PSwitch;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenparam, false);                        
                    }
    #ifdef _SUPPORT_URMETHTTP_
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
    #endif
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PUSHMSGPARAM);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_LOG_COLLECT);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_P2PSERVER);
    #ifdef _SUPPORT_RS_CLOUD_
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_MOBILE_PUSH);
    #endif
    #ifdef _SUPPORT_RSPUSH_
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_MOBILEINFO);
    #endif
                    pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SCHEDULE_TEMPLATE);

                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, NtpParam);
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, DstParam);
                    if (memcmp(&NtpParam, &NtpParambp, sizeof(NtpParam)))
                    {
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &NtpParambp, &NtpParam);
                    }

                    {
                    	 
						IpcSysJsonPara::UserParam_t userParam[MAX_USER_NUM], userParamBp[MAX_USER_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam);
						rs_memcpy_s(userParamBp, sizeof(userParam), userParam, sizeof(userParam));

						for (int i = 1; i < MAX_USER_NUM; i++)
						{
							rs_sprintf_s(userParam[i].UserName, sizeof(userParam[i].UserName), "user%d", i);
							rs_memset_s(userParam[i].Password, sizeof(userParam[i].Password), 0, sizeof(userParam[i].Password));
							rs_memset_s(userParam[i].PwdConfirm, sizeof(userParam[i].PwdConfirm), 0, sizeof(userParam[i].PwdConfirm));
#ifdef _UI_5_0_
							userParam[i].PwdSwitch = SWITCH_ON;
#else
							userParam[i].PwdSwitch = SWITCH_OFF;
#endif
							userParam[i].UserSwitch = SWITCH_OFF;
							userParam[i].IsLive = 0;
							userParam[i].UserSetRight = 0;
							userParam[i].UserSetRight |= RIGHT_LOGIN;
							userParam[i].UserPlayBack = 0;
							userParam[i].PlayBackChannel = 0;
							userParam[i].UserBackup = 0;
							userParam[i].BackupChannel = 0;
							userParam[i].UserPreview = 0;
							userParam[i].PreviewChannel = 0;
							userParam[i].RtspRight = 0;
						}

						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam, true);
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &userParamBp, &userParam);
                    }
                }
                
            }

            if (bDefaultNetwork)
            {
                pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_IPEYE);
            }

            
            if (!vDefaultSchType.empty())
            {
                for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    pIpcJParmManage().DefaultScheduleParameter(vDefaultSchType, s32Chn);
                }
            }

            if (bRestart)
            {
                REBOOT_RES_CODE tres = REBOOT_CODE_RESUME_DEF;
                pIpcJParmManage().Setvalue2Writeagain(true);
                MainThread::Instance()->StopMainThread();
                pSessionManage()->setDevReboot(1);
#if defined(_SDK_SC30KD_64M_)
                MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
                SAVE_JSON_PARAME(pIpcJParmManage(), SAVE_PARAM_ALL, MainThread::blocked_restart_callback);

                while (MainThread::Instance()->m_bBlockedRestart)
                {
                    usleep(100);
                }
#endif
                if (CreateNormalThread(RestartMachineEntry, (void *)tres) != -1)
                {
                    return rep.SetRespond(1);
                }
            }
            else
            {
                SAVE_JSON_PARAME(pIpcJParmManage(), SAVE_PARAM_ALL, NULL);
#if defined(_SDK_NT98529_) && defined(_SDK_MEM_768M_)
				
				IpcSysJsonPara::SysGeneralParam_t SysGenParam, SysGenParamBp;
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_GENERAL, &SysGenParamBp, &SysGenParam);
#endif

            }
        }
        return rep.SetRespond(1);
    }
    
    void action_rangeFactoryReset(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_SysFactoryReset);
    }

    void action_getFactoryReset(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_SysFactoryReset);
    }

    void action_setFactoryReset(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_SysFactoryReset);
    }

    void action_autoRebootConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndAutoMaintian("auto_reboot");
        // ApiRangeNode<string> ndTime("time", 0, 6);
        ApiFixedNode<string, 3> ndMaintenanceInterval("maintenance_interval", list_of("1 Day")("7 Day")("30 Day"), list_of(1)(7)(30));
        ApiFixedNode<string, 12> ndMaintenanceTime("maintenance_time", list_of("00:00-02:00")("02:00-04:00")("04:00-06:00")("06:00-08:00")("08:00-10:00")("10:00-12:00")("12:00-14:00")("14:00-16:00")("16:00-18:00")("18:00-20:00")("20:00-22:00")("22:00-24:00"), list_of(0)(1)(2)(3)(4)(5)(6)(7)(8)(9)(10)(11));

        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndAutoMaintian);
            rep.AddMemberRange(ndMaintenanceInterval);
            rep.AddMemberRange(ndMaintenanceTime);
           // rep.AddMemberRange(ndTime);            
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
            GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);

            rep.AddMember(ndAutoMaintian, pstSysGenParam->AutoMaintainSwitch);
            rep.AddMember(ndMaintenanceInterval, pstSysGenParam->MaintainPeriod1);
            rep.AddMember(ndMaintenanceTime, pstSysGenParam->MaintainPeriod2);

            /*
            RS_S8 s8Buf[32] = {0};
            rs_sprintf_s(s8Buf, sizeof(s8Buf), "%02d:%02d", pstSysGenParam->Time[0], pstSysGenParam->Time[1]);
            Transfer = s8Buf;
            rep.AddMember(ndTime, Transfer);
            */
        }
        else if (type == ACTION_SET)
        {
        	httpoptlog::WebEventOptLog optlog(NET_CLT_MAINTAIN, atoi(user_name.c_str()), remoteip, "Auto Reboot Save");
            IpcSysJsonPara::SysGeneralParam_t stSysGenParam, stSysGenParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam);
            rs_memcpy_s(&stSysGenParamBp, sizeof(stSysGenParam), &stSysGenParam, sizeof(stSysGenParam));

            if (rep.FindMember(ndAutoMaintian, nValue))
            {
                stSysGenParam.AutoMaintainSwitch = nValue;
            }

            if (rep.FindMember(ndMaintenanceInterval, nValue))
            {
                stSysGenParam.MaintainPeriod1 = nValue;
            }

            if (rep.FindMember(ndMaintenanceTime, nValue))
            {
                stSysGenParam.MaintainPeriod2 = nValue;
            }

            if (0 != memcmp(&stSysGenParamBp, &stSysGenParam, sizeof(stSysGenParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam, true);
                if((stSysGenParam.AutoMaintainSwitch != stSysGenParamBp.AutoMaintainSwitch) && \
                        (stSysGenParam.AutoMaintainSwitch == SWITCH_ON))
                {
                    AutoMaintenance::Instance()->UpdataStartSecond();
                }
                
                if((stSysGenParam.MaintainPeriod1 != stSysGenParamBp.MaintainPeriod1) || \
                        (stSysGenParam.MaintainPeriod2 != stSysGenParamBp.MaintainPeriod2))
                {
                    AutoMaintenance::Instance()->CalculateTimeInterval();
                }
            }

            /*
            if (rep.FindMember(ndTime, Transfer))
            {
                stSysGenParam.Time[0] = (unsigned char)atoi(Transfer.substr(0, 2).c_str());
                stSysGenParam.Time[1] = (unsigned char)atoi(Transfer.substr(3, 2).c_str());
            }*/
     
        }

        return rep.SetRespond(1);
    }

    void action_rangeAutoReboot(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_AutoReboot);
    }

    void action_getAutoReboot(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_AutoReboot);
    }

    void action_setAutoReboot(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_AutoReboot);
    }

    void action_ImportExportParamManagement(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (!UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        string Transfer;
        int nValue = 0;
        ApiRangeNode<string> ndParam("param", 0, 65535);
        ApiRangeNode<string> ndPasswd("secondary_authentication", 0, 16);
        ApiFixedNode<string, 2> ndState("state", list_of("Success")("Failed"), false, 0);
    #ifdef _SUPPOR_CERTIFICATIONS_
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        char pwd[32] = {0};
    #else
        ApiObjectNode ndencPwd("base_secondary_authentication");
    #endif
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
    #ifndef _SUPPOR_CERTIFICATIONS_
        if (type == ACTION_GET || type == ACTION_SET)
        {
            bool bFind = false;
            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo))
                {
                    if (!authentication(rep, nValue, Transfer.c_str(), atoi(user_name.c_str()), remoteip))
                        return;
                }
                else
                {
                    return rep.SetRespond(0, "The request data auth error!");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data auth error!");
            }
        }
    #else
        if (type == ACTION_GET || type == ACTION_SET)
        {
            bool bFind = false;
            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                string peer_key;
                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) && \
                rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    string out;
                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out))
                    {
                        if (out.empty())
                        {
                            Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                            rep.AddInValidMember(Transfer);
                        }
                        else
                        {
                            rs_strcpy_s(pwd, sizeof(pwd), out.c_str());
                        }
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }
                }
                else
                {
                    return rep.SetRespond(0, "The request data auth error!");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data auth error!");
            }
        }
    #endif
        if (ACTION_SET == type)
        {
            httpoptlog::WebEventOptLog optlog((int)WEB_EXT_IMPORT_PARAM, atoi(user_name.c_str()), remoteip);

            boost::shared_ptr<char> importEncodeBuff((char *)malloc(pIpcJParmManage().GetParamBlockSize()), &free);
            rs_memset_s(importEncodeBuff.get(), pIpcJParmManage().GetParamBlockSize(), 0, pIpcJParmManage().GetParamBlockSize());
            if (!rep.FindMember(ndParam, importEncodeBuff.get(), pIpcJParmManage().GetParamBlockSize()))
            {
                optlog.SetOpResult(RE_PARA_CHECK_ERROR);
                return rep.SetRespond(0, "The request handle error: Get Param Data Failure!");
            }

#ifdef __RS_DOME__
            RS_U32 u32PointTimesNumOld = 0;
            RS_U32 panBeltTimesOld = 0;
            RS_U32 tiltBeltTimesOld = 0;
            
            const IpcSysJsonPara::DomeParam_t *pstDomeParam = NULL;
            GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);

            const IpcSysJsonPara::PTZ_INFO_S *pPtzParam = NULL;
            GetStructPtrM(pPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);

            u32PointTimesNumOld = pstDomeParam->stDomePointParam.u32PointTimesNum;
            panBeltTimesOld = pPtzParam->panBeltTimes;
            tiltBeltTimesOld = pPtzParam->tiltBeltTimes;
#endif

            boost::shared_ptr<char> importDecodeBuff((char *)malloc(pIpcJParmManage().GetParamBlockSize()), &free);
            rs_memset_s(importDecodeBuff.get(), pIpcJParmManage().GetParamBlockSize(), 0, pIpcJParmManage().GetParamBlockSize());
            base64_64_to_bits(importDecodeBuff.get(), importEncodeBuff.get());

            RS_S32 s32RetValue = 0;
#ifdef _SUPPOR_CERTIFICATIONS_
    #if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_PARAM_COMPRESS_)
            s32RetValue = pIpcJParmManage().ImportParameter(importDecodeBuff.get(), true, pwd, strlen(pwd));
    #else
            s32RetValue = pIpcJParmManage().ImportParameter(importDecodeBuff.get(), false, pwd, strlen(pwd));
    #endif
#else
    #if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_PARAM_COMPRESS_)
            s32RetValue = pIpcJParmManage().ImportParameter(importDecodeBuff.get(), true);
    #else
            s32RetValue = pIpcJParmManage().ImportParameter(importDecodeBuff.get(), false);
    #endif    
#endif

            if (1 != s32RetValue)
            {
                optlog.SetOpResult(RE_OPERATE_FAILED);
                #ifdef _SUPPOR_CERTIFICATIONS_
                if(2 == s32RetValue)
                {
                    return rep.SetRespond(0, "Current password error!", "current_pwd_error");
                }
                #endif
                {
                    return rep.SetRespond(0, "The request handle error: Import Param  Failure!");
                }
            }

#ifdef __RS_DOME__
            IpcSysJsonPara::DomeParam_t stDomeParam = {0};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);

            stDomeParam.stDomePointParam.u32PointTimesNum = u32PointTimesNumOld;
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);

            IpcSysJsonPara::PTZ_INFO_S stPtzParam = {0};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, stPtzParam);
            stPtzParam.panBeltTimes = panBeltTimesOld;
            stPtzParam.tiltBeltTimes = tiltBeltTimesOld;
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, stPtzParam, true);
#endif

            rep.AddMember(ndState, (s32RetValue == 1) ? 0 : 1);

            REBOOT_RES_CODE tres = REBOOT_CODE_IMPORT_PARAM;

            pSessionManage()->setDevReboot(1);
            if (CreateNormalThread(RestartMachineEntry, (void *)tres) != -1)
            {
                return rep.SetRespond(1);
            }
        }
        else if (ACTION_GET == type)
        {
            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                DomeRsHttpApiInfo_T ptzCrl = {0};
                CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PARAMETER_EXPORT, &ptzCrl);
            }
            hl::json::Value strVal(rapidjson::kStringType);
            httpoptlog::WebEventOptLog optlog((int)WEB_EXT_EXPORT_PARAM, atoi(user_name.c_str()), remoteip);

            boost::shared_ptr<char> exportBuff((char *)malloc(pIpcJParmManage().GetParamBlockSize()), &free);
            rs_memset_s(exportBuff.get(), pIpcJParmManage().GetParamBlockSize(), 0, pIpcJParmManage().GetParamBlockSize());

            RS_S32 s32ExportSize = 0;
#ifdef _SUPPOR_CERTIFICATIONS_
    #if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_PARAM_COMPRESS_)
            s32ExportSize = pIpcJParmManage().ExportParameter(exportBuff.get(), true, pwd,strlen(pwd));
    #else
            s32ExportSize = pIpcJParmManage().ExportParameter(exportBuff.get(), false, pwd,strlen(pwd));
    #endif
#else
    #if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_PARAM_COMPRESS_)
            s32ExportSize = pIpcJParmManage().ExportParameter(exportBuff.get(), true);
    #else
            s32ExportSize = pIpcJParmManage().ExportParameter(exportBuff.get(), false);
    #endif
#endif
            if (s32ExportSize <= 0)
            {
                optlog.SetOpResult(RE_PARA_CHECK_ERROR);
                return rep.SetRespond(0, "Get IPC Config data failure!", "server error", 501);
            }

            boost::shared_ptr<char> exportEncodeData((char *)malloc(pIpcJParmManage().GetParamBlockSize()), &free);
            base64_bits_to_64((unsigned char *)exportEncodeData.get(), (unsigned char *)exportBuff.get(), s32ExportSize);

            strVal.SetString(exportEncodeData.get(), strlen(exportEncodeData.get()), rep.GetDoc().GetAllocator());
            rep.AddMember(ndParam, strVal);
        }

        return rep.SetRespond(1);
    }

    void action_getParamManagement(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_ImportExportParam);
    }

    void action_setParamManagement(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_ImportExportParam);
    }

    void action_DeviceReboot(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        REBOOT_RES_CODE tres = REBOOT_CODE_WEB_REBOOT;
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);
        
        if (!UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        pSessionManage()->setDevReboot(1);
        if (CreateNormalThread(RestartMachineEntry, (void *)tres) != -1)
        {
            return rep.SetRespond(1);
        }
    }

    void action_setDeviceReboot(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DeviceReboot);
    }

    void action_DevelopMode(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
		HTTP_API_CALL_DBG
        if (type == ACTION_RANGE)
        {
            AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);
            ApiNode<bool> ndSshEnable("ssh_switch");
            ApiNode<bool> ndloguploadEnable("log_collect_enable");
            ApiRangeNode<string> ndUsername("username", 0, 63);
            ApiRangeNode<string> ndPassword("password", 0, 63);
            ApiNode<bool> ndPasswordEmpty("password_empty");
            ApiRangeNode<string> ndServeraddress("server_address", 0, 127); 
            ApiObjectNode ndencPwd("base_enc_password");
            ApiRangeNode<string> ndcipher("cipher", 0, 1024);
            ApiRangeNode<int> ndseq("seq", 0, 1000000);
            ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
            ApiObjectNode ndremoteserver("remote_server");
            ApiFixedNode<string, 1> ndDownloadType("download_type", list_of("IPC_Local"), false, 0);
            ApiObjectNode ndChannelItem("CH1");
            ApiObjectNode ndchannelinfo("channel_info");
            ApiNode<bool> ndlogexport("support_ipc_log_export");
            ApiNode<bool> ndlogdelete("support_ipc_log_delete");
            ApiNode<bool> ndlogpack("support_ipc_log_pack");
            ApiFixedNode<string, 3> ndlogcollectTips("log_collect_tips", list_of("Server Address example:")("protocol://hostname[:port]/path")("ftp://192.168.1.100:23/device/log"), false, 0);
            ApiNode<bool> ndSEARCHLOGEnable("search_log_enable");              
            ApiRangeNode<int> ndDefaultTimeout("default_timeout", 1, 300000); 

			ApiNode<bool> ndP2pDeviceSwitch("device_status_report_switch");

            SGVector<string> vIRCutName;
            vIRCutName.clear();
            vIRCutName.push_back("NVR");
            vIRCutName.push_back("SD_Card");
#if !defined(_SDK_SC335X_16M_) && !defined(_SDK_SC335X_128M_)
            if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_PG)
            {
                vIRCutName.push_back("FTP");
            }
#endif

            ApiFixedNode<string, 3> ndlogmode("log_collect_mode");

            ndlogmode.AddValue(vIRCutName[0], 0);
            ndlogmode.AddValue(vIRCutName[1], 1);
#if !defined(_SDK_SC335X_16M_) && !defined(_SDK_SC335X_128M_)
            if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_PG)
            {
                ndlogmode.AddValue(vIRCutName[2], 2);
            }
#endif
            int nValue = 0;
            string Transfer;
            rep.AddMemberRange(ndSEARCHLOGEnable);
            rep.AddMemberRange(ndlogexport);
            rep.AddMemberRange(ndSshEnable);
            rep.AddMemberRange(ndlogpack);
            rep.AddMember(ndDefaultTimeout, 300000);
            hl::json::Value &Channelinfoobj = rep.AddMemberRange(ndchannelinfo);

            hl::json::Value &channelItem = rep.AddItemsMemberRange(ndChannelItem, &Channelinfoobj);
            rep.AddItemsMemberRange(ndloguploadEnable, &channelItem);
            rep.AddItemsMemberRange(ndlogmode, &channelItem);

            hl::json::Value &remote_serverObj = rep.AddItemsMemberRange(ndremoteserver, &channelItem);

            hl::json::Value &retUsername = rep.AddItemsMemberRange(ndUsername, &remote_serverObj, "Each range {min_len,max_len} corresponds to one enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndUsername, 0, 63, &retUsername);
            rep.AddMemberValueRange(ndUsername, 1, 63, &retUsername);

            hl::json::Value &retPassword = rep.AddItemsMemberRange(ndPassword, &remote_serverObj, "Each range {min_len,max_len} corresponds to one enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndPassword, 0, 63, &retPassword);
            rep.AddMemberValueRange(ndPassword, 1, 63, &retPassword);

            rep.AddItemsMemberRange(ndPasswordEmpty, &remote_serverObj);

            hl::json::Value &retServeraddress = rep.AddItemsMemberRange(ndServeraddress, &remote_serverObj, "Each range {min_len,max_len} corresponds to one enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndServeraddress, 0, 127, &retServeraddress);
            rep.AddMemberValueRange(ndServeraddress, 1, 127, &retServeraddress);

            rep.AddMemberRange(ndlogcollectTips);
            rep.AddMemberRange(ndDownloadType);
			rep.AddMemberRange(ndP2pDeviceSwitch);
            return rep.SetRespond(1);
        }
        else if (type == ACTION_GET)
        {
            const hl::json::shared_value v1 = v;
            UnixSocket_SER::Instance()->Add_sockTask(v1, handle, UnixSocket_SER::Instance()->GET_HTTPAPI_LOG, user_name, remoteip, sid);
        }
        else if (type == ACTION_SET)
        {
            const hl::json::shared_value v1 = v;
            UnixSocket_SER::Instance()->Add_sockTask(v1, handle, UnixSocket_SER::Instance()->SET_HTTPAPI_LOG);
            httpoptlog::WebEventOptLog optlog(NET_CLT_MAINTAIN, atoi(user_name.c_str()), remoteip, "Developer Mode Save");
        }
        return;
    }

    void action_rangeDevelopMode(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DeveloperMode);
    }

    void action_getDevelopMode(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DeveloperMode);
    }

    void action_setDevelopMode(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DeveloperMode);
    }
#ifdef __RS_DOME__
    // ljr add
    void action_defoggingFanConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        ApiNode<bool> ndDefoggingFan("defogging_fan");

        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndDefoggingFan);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
            GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
            rep.AddMember(ndDefoggingFan, pstSysGenParam->FanSwitch);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::SysGeneralParam_t stSysGenParam, stSysGenParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam);
            rs_memcpy_s(&stSysGenParamBp, sizeof(IpcSysJsonPara::SysGeneralParam_t), &stSysGenParam, sizeof(IpcSysJsonPara::SysGeneralParam_t));

            if (rep.FindMember(ndDefoggingFan, nValue))
            {
                stSysGenParam.FanSwitch = nValue;
            }

            if (memcmp(&stSysGenParam, &stSysGenParamBp, sizeof(IpcSysJsonPara::SysGeneralParam_t)) != 0)
            {
                if (stSysGenParam.FanSwitch == SWITCH_ON)
                {
                    DEBUG("open fan ");
                    defogfan::Instance()->Open();
                }
                else
                {
                    DEBUG("clos fan ");
                    defogfan::Instance()->Close();
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam, true);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeDefoggingFan(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DefoggingFan);
    }

    void action_getDefoggingFan(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DefoggingFan);
    }

    void action_setDefoggingFan(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DefoggingFan);
    }
#endif
    void action_NowPackUploadConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        const hl::json::shared_value v1 = v;
        if (type == ACTION_GET)
        {
            UnixSocket_SER::Instance()->Add_sockTask(v1, handle, UnixSocket_SER::Instance()->GET_LOGUPLOAD);
        }
    }

    void action_getNowPackUpload(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_LogCollection);
    }

    void action_LoguploadfileConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        const hl::json::shared_value v1 = v;
        if (type == ACTION_GET)
        {
            UnixSocket_SER::Instance()->Add_sockTask(v1, handle, UnixSocket_SER::Instance()->GET_LOGFILE);
        }
    }

    void action_getLoguploadfile(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_LOGCollectionfile);
    }

    void action_SensorDebug(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);
        if (!rep.IsValid(user_name))
            return;

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, GetMaxChnNum());
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, GetMaxChnNum());
        ApiObjectNode ndChannelInfo("channel_info");
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);

        ApiNode<bool> ndOsdShowEnable("osd_show_enable");       
        ApiNode<bool> ndDebugParamEnable("debug_param_enable"); 

        
        ApiObjectNode ndirLight("irlight");
        ApiRangeNode<unsigned int> ndIrLightFarLumYThdUp("far_lum_y_thd_up", 0, 0xFFFFFFFF);        
        ApiRangeNode<unsigned int> ndIrLightFarLumYThdDown("far_lum_y_thd_down", 0, 0xFFFFFFFF);    
        ApiRangeNode<unsigned int> ndIrLightFarTotalGainThd("far_total_gain_thd", 0, 0xFFFFFFFF);   
        ApiRangeNode<unsigned int> ndIrLightNearLumYThdUp("near_lum_y_thd_up", 0, 0xFFFFFFFF);      
        ApiRangeNode<unsigned int> ndIrLightNearLumYThdDown("near_lum_y_thd_down", 0, 0xFFFFFFFF);  
        ApiRangeNode<unsigned int> ndIrLightNearTotalGainThd("near_total_gain_thd", 0, 0xFFFFFFFF); 

        
        ApiObjectNode ndsupplylight("supplylight");
        ApiRangeNode<unsigned int> ndSupplyLightFarLvThd("far_lv_thd", 0, 0xFFFFFFFF);               
        ApiRangeNode<unsigned int> ndSupplyLightNearLvThd("near_lv_thd", 0, 0xFFFFFFFF);             
        ApiRangeNode<unsigned int> ndSupplyLightFarGainThd("far_gain_thd", 0, 0xFFFFFFFF);           
        ApiRangeNode<unsigned int> ndSupplyLightNearGainThd("near_gain_thd", 0, 0xFFFFFFFF);         
        ApiRangeNode<unsigned int> ndSupplyLightFarLumYThd("far_lum_y_thd", 0, 0xFFFFFFFF);          
        ApiRangeNode<unsigned int> ndSupplyLightNearLumYThd("near_lum_y_thd", 0, 0xFFFFFFFF);        
        ApiRangeNode<unsigned int> ndSupplyLightBlackPointThd("black_point_thd", 0, 0xFFFFFFFF);     
        ApiRangeNode<unsigned int> ndSupplyLightFarProtectThd("far_protect_thd", 0, 0xFFFFFFFF);     
        ApiRangeNode<unsigned int> ndSupplyLightNearProtectThd("near_protect_thd", 0, 0xFFFFFFFF);   
        ApiRangeNode<unsigned int> ndSupplyLightFarIncreaseThd("far_increase_thd", 0, 0xFFFFFFFF);   
        ApiRangeNode<unsigned int> ndSupplyLightNearIncreaseThd("near_increase_thd", 0, 0xFFFFFFFF); 
        ApiRangeNode<unsigned int> ndSupplyLightFarDecreaseThd("far_decrease_thd", 0, 0xFFFFFFFF);   
        ApiRangeNode<unsigned int> ndSupplyLightNearDecreaseThd("near_decrease_thd", 0, 0xFFFFFFFF); 

        
        ApiObjectNode ndsoftps("softps");
        ApiRangeNode<unsigned int> ndSoftPsLpdDay2NightGainThd("lpd_day2night_gain_thd", 0, 0xFFFFFFFF); 
        ApiRangeNode<unsigned int> ndSoftPsLpdNight2DayGainThd("lpd_night2day_gain_thd", 0, 0xFFFFFFFF); 

        int nValue = 0;
        double dValue = 0.0;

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
                rep.AddItemsMemberRange(ndOsdShowEnable, &channelItem);
                rep.AddItemsMemberRange(ndDebugParamEnable, &channelItem);

                
                {
                    hl::json::Value &irLightObj = rep.AddItemsMemberRange(ndirLight, &channelItem);
                    rep.AddItemsMemberRange(ndIrLightFarLumYThdUp, &irLightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndIrLightFarLumYThdDown, &irLightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndIrLightFarTotalGainThd, &irLightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndIrLightNearLumYThdUp, &irLightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndIrLightNearLumYThdDown, &irLightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndIrLightNearTotalGainThd, &irLightObj, "", "", AutoReply::MODE_R, true, true);
                }

                
                {
                    hl::json::Value &supplylightObj = rep.AddItemsMemberRange(ndsupplylight, &channelItem);
                    rep.AddItemsMemberRange(ndSupplyLightFarLvThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightNearLvThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightFarGainThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightNearGainThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightFarLumYThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightNearLumYThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightBlackPointThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightFarProtectThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightNearProtectThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightFarIncreaseThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightNearIncreaseThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSupplyLightFarDecreaseThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);

                    for (int i = 0; i < 4; i++) 
                    {
                        std::string Transfer = std::string("far_light_on_thd_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndFarLightOnThd(Transfer, 0, 0xFFFFFFFF);
                        rep.AddItemsMemberRange(ndFarLightOnThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    }

                    for (int i = 0; i < 4; i++) 
                    {
                        std::string Transfer = std::string("near_light_on_thd_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndNearLightOnThd(Transfer, 0, 0xFFFFFFFF);
                        rep.AddItemsMemberRange(ndNearLightOnThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                    }

                    rep.AddItemsMemberRange(ndSupplyLightNearDecreaseThd, &supplylightObj, "", "", AutoReply::MODE_R, true, true);
                }

                
                {
                    hl::json::Value &softpsObj = rep.AddItemsMemberRange(ndsoftps, &channelItem);

                    for (int i = 0; i < 4; i++) 
                    {
                        std::string Transfer = std::string("day2night_thd_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndSoftPsDay2NightThd(Transfer, 0, 0xFFFFFFFF);
                        rep.AddItemsMemberRange(ndSoftPsDay2NightThd, &softpsObj, "", "", AutoReply::MODE_R, true, true);
                    }

                    for (int i = 0; i < 4; i++) 
                    {
                        std::string Transfer = std::string("night2day_d_thd_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndSoftPsNight2DayDThd(Transfer, 0, 0xFFFFFFFF);
                        rep.AddItemsMemberRange(ndSoftPsNight2DayDThd, &softpsObj, "", "", AutoReply::MODE_R, true, true);
                    }

                    for (int i = 0; i < 4; i++) 
                    {
                        std::string Transfer = std::string("night2day_ex_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndSoftPsNight2DayEx(Transfer, 0, 0xFFFFFFFF);
                        rep.AddItemsMemberRange(ndSoftPsNight2DayEx, &softpsObj, "", "", AutoReply::MODE_R, true, true);
                    }

                    for (int i = 0; i < 4; i++) 
                    {
                        std::string Transfer = std::string("night2day_R_G_ratio_") + std::to_string(i);
                        ApiRangeNode<double> ndSoftPsNight2DayRGRatio(Transfer, 0.00, 0xFFFFFFFF);
                        rep.AddItemsMemberRange(ndSoftPsNight2DayRGRatio, &softpsObj, "", "", AutoReply::MODE_R, true, true);
                    }

                    for (int i = 0; i < 4; i++) 
                    {
                        std::string Transfer = std::string("night2day_R_B_ratio_") + std::to_string(i);
                        ApiRangeNode<double> ndSoftPsNight2DayRBRatio(Transfer, 0.00, 0xFFFFFFFF);
                        rep.AddItemsMemberRange(ndSoftPsNight2DayRBRatio, &softpsObj, "", "", AutoReply::MODE_R, true, true);
                    }

                    rep.AddItemsMemberRange(ndSoftPsLpdDay2NightGainThd, &softpsObj, "", "", AutoReply::MODE_R, true, true);
                    rep.AddItemsMemberRange(ndSoftPsLpdNight2DayGainThd, &softpsObj, "", "", AutoReply::MODE_R, true, true);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                SdkCp::SnrLibDebugParam_S stSnrlibDebugPm{};
                SdkCp::GetParam(u8Chn, SdkCp::SNRLIB_DEBUG_PARAM_E, &stSnrlibDebugPm);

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
                rep.AddMember(ndOsdShowEnable, stSnrlibDebugPm.bOsdShowEnable, &objChannel);
                rep.AddMember(ndDebugParamEnable, stSnrlibDebugPm.bDebugParamEnable, &objChannel);

                
                {
                    hl::json::Value irLightObj(hl::json::kObjectType);
                    rep.AddMember(ndIrLightFarLumYThdUp, stSnrlibDebugPm.stIrLight.s32FarLumYThdUp, &irLightObj);
                    rep.AddMember(ndIrLightFarLumYThdDown, stSnrlibDebugPm.stIrLight.s32FarLumYThdDown, &irLightObj);
                    rep.AddMember(ndIrLightFarTotalGainThd, stSnrlibDebugPm.stIrLight.s32FarTotalGainThd, &irLightObj);
                    rep.AddMember(ndIrLightNearLumYThdUp, stSnrlibDebugPm.stIrLight.s32NearLumYThdUp, &irLightObj);
                    rep.AddMember(ndIrLightNearLumYThdDown, stSnrlibDebugPm.stIrLight.s32NearLumYThdDown, &irLightObj);
                    rep.AddMember(ndIrLightNearTotalGainThd, stSnrlibDebugPm.stIrLight.s32NearTotalGainThd, &irLightObj);
                    rep.AddMember(ndirLight, irLightObj, &objChannel);
                }

                
                {
                    hl::json::Value supplylightObj(hl::json::kObjectType);
                    rep.AddMember(ndSupplyLightFarLvThd, stSnrlibDebugPm.stSupplyLight.s32FarLvThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightNearLvThd, stSnrlibDebugPm.stSupplyLight.s32NearLvThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightFarGainThd, stSnrlibDebugPm.stSupplyLight.s32FarGainThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightNearGainThd, stSnrlibDebugPm.stSupplyLight.s32NearGainThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightFarLumYThd, stSnrlibDebugPm.stSupplyLight.s32FarLumYThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightNearLumYThd, stSnrlibDebugPm.stSupplyLight.s32NearLumYThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightBlackPointThd, stSnrlibDebugPm.stSupplyLight.s32BlackPointThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightFarProtectThd, stSnrlibDebugPm.stSupplyLight.s32FarProtectThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightNearProtectThd, stSnrlibDebugPm.stSupplyLight.s32NearProtectThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightFarIncreaseThd, stSnrlibDebugPm.stSupplyLight.s32FarIncreaseThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightNearIncreaseThd, stSnrlibDebugPm.stSupplyLight.s32NearIncreaseThd, &supplylightObj);
                    rep.AddMember(ndSupplyLightFarDecreaseThd, stSnrlibDebugPm.stSupplyLight.s32FarDecreaseThd, &supplylightObj);

                    
                    for (int i = 0; i < stSnrlibDebugPm.stSupplyLight.vFarLightOnThd.size(); i++)
                    {
                        std::string Transfer = std::string("far_light_on_thd_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndFarLightOnThd(Transfer, 0, 0xFFFFFFFF);
                        rep.AddMember(ndFarLightOnThd, stSnrlibDebugPm.stSupplyLight.vFarLightOnThd[i], &supplylightObj);
                    }

                    
                    for (int i = 0; i < stSnrlibDebugPm.stSupplyLight.vNearLightOnThd.size(); i++)
                    {
                        std::string Transfer = std::string("near_light_on_thd_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndNearLightOnThd(Transfer, 0, 0xFFFFFFFF);
                        rep.AddMember(ndNearLightOnThd, stSnrlibDebugPm.stSupplyLight.vNearLightOnThd[i], &supplylightObj);
                    }

                    rep.AddMember(ndSupplyLightNearDecreaseThd, stSnrlibDebugPm.stSupplyLight.s32NearDecreaseThd, &supplylightObj);
                    rep.AddMember(ndsupplylight, supplylightObj, &objChannel);
                }

                
                {
                    hl::json::Value softpsObj(hl::json::kObjectType);

                    
                    for (int i = 0; i < stSnrlibDebugPm.stSoftPs.vDay2NightThd.size(); i++)
                    {
                        std::string Transfer = std::string("day2night_thd_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndSoftPsDay2NightThd(Transfer, 0, 0xFFFFFFFF);
                        rep.AddMember(ndSoftPsDay2NightThd, stSnrlibDebugPm.stSoftPs.vDay2NightThd[i], &softpsObj);
                    }

                    
                    for (int i = 0; i < stSnrlibDebugPm.stSoftPs.vNight2DayDThd.size(); i++)
                    {
                        std::string Transfer = std::string("night2day_d_thd_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndSoftPsNight2DayDThd(Transfer, 0, 0xFFFFFFFF);
                        rep.AddMember(ndSoftPsNight2DayDThd, stSnrlibDebugPm.stSoftPs.vNight2DayDThd[i], &softpsObj);
                    }

                    
                    for (int i = 0; i < stSnrlibDebugPm.stSoftPs.vNight2DayEx.size(); i++)
                    {
                        std::string Transfer = std::string("night2day_ex_") + std::to_string(i);
                        ApiRangeNode<unsigned int> ndSoftPsNight2DayEx(Transfer, 0, 0xFFFFFFFF);
                        rep.AddMember(ndSoftPsNight2DayEx, stSnrlibDebugPm.stSoftPs.vNight2DayEx[i], &softpsObj);
                    }

                    
                    for (int i = 0; i < stSnrlibDebugPm.stSoftPs.vNight2DayEx.size(); i++)
                    {
                        std::string Transfer = std::string("night2day_R_G_ratio_") + std::to_string(i);
                        ApiRangeNode<double> ndSoftPsNight2DayRGRatio(Transfer, 0.00, 0xFFFFFFFF);
                        rep.AddMember(ndSoftPsNight2DayRGRatio, (double)stSnrlibDebugPm.stSoftPs.vNight2DayEx[i], &softpsObj);
                    }

                    
                    for (int i = 0; i < stSnrlibDebugPm.stSoftPs.vNight2DayRBRatio.size(); i++)
                    {
                        std::string Transfer = std::string("night2day_R_B_ratio_") + std::to_string(i);
                        ApiRangeNode<double> ndSoftPsNight2DayRBRatio(Transfer, 0.00, 0xFFFFFFFF);
                        rep.AddMember(ndSoftPsNight2DayRBRatio, (double)stSnrlibDebugPm.stSoftPs.vNight2DayRBRatio[i], &softpsObj);
                    }

                    rep.AddMember(ndSoftPsLpdDay2NightGainThd, stSnrlibDebugPm.stSoftPs.s32LpdDay2NightGainThd, &softpsObj); 
                    rep.AddMember(ndSoftPsLpdNight2DayGainThd, stSnrlibDebugPm.stSoftPs.s32LpdNight2DayGainThd, &softpsObj); 
                    rep.AddMember(ndsoftps, softpsObj, &objChannel);
                }

                rep.AddMember(vcNdChannel[u8Chn], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_COVERSET, atoi(user_name.c_str()), remoteip);

            for (int u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
            {
                bool bFind = false;
                SdkCp::SnrLibDebugParam_S stSnrLibDebugParam{};

                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[u8Chn], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        if (rep.FindMember(ndOsdShowEnable, nValue, &objChannel))
                        {
                            stSnrLibDebugParam.bOsdShowEnable = nValue;
                        }

                        if (rep.FindMember(ndDebugParamEnable, nValue, &objChannel))
                        {
                            stSnrLibDebugParam.bDebugParamEnable = nValue;
                        }

                        
                        {
                            const hl::json::Value &irLightObj = rep.FindMember(ndirLight, bFind, &objChannel);
                            if (bFind && irLightObj.IsObject())
                            {
                                if (rep.FindMember(ndIrLightFarLumYThdUp, nValue, &irLightObj))
                                {
                                    stSnrLibDebugParam.stIrLight.s32FarLumYThdUp = nValue;
                                }
                                if (rep.FindMember(ndIrLightFarLumYThdDown, nValue, &irLightObj))
                                {
                                    stSnrLibDebugParam.stIrLight.s32FarLumYThdDown = nValue;
                                }
                                if (rep.FindMember(ndIrLightFarTotalGainThd, nValue, &irLightObj))
                                {
                                    stSnrLibDebugParam.stIrLight.s32FarTotalGainThd = nValue;
                                }
                                if (rep.FindMember(ndIrLightNearLumYThdUp, nValue, &irLightObj))
                                {
                                    stSnrLibDebugParam.stIrLight.s32NearLumYThdUp = nValue;
                                }
                                if (rep.FindMember(ndIrLightNearLumYThdDown, nValue, &irLightObj))
                                {
                                    stSnrLibDebugParam.stIrLight.s32NearLumYThdDown = nValue;
                                }
                                if (rep.FindMember(ndIrLightNearTotalGainThd, nValue, &irLightObj))
                                {
                                    stSnrLibDebugParam.stIrLight.s32NearTotalGainThd = nValue;
                                }
                            }
                        }

                        
                        {
                            const hl::json::Value &supplylightObj = rep.FindMember(ndsupplylight, bFind, &objChannel);
                            if (bFind && supplylightObj.IsObject())
                            {
                                if (rep.FindMember(ndSupplyLightFarLvThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32FarLvThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightNearLvThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32NearLvThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightFarGainThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32FarGainThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightNearGainThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32NearGainThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightFarLumYThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32FarLumYThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightNearLumYThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32NearLumYThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightBlackPointThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32BlackPointThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightFarProtectThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32FarProtectThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightNearProtectThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32NearProtectThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightFarIncreaseThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32FarIncreaseThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightNearIncreaseThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32NearIncreaseThd = nValue;
                                }
                                if (rep.FindMember(ndSupplyLightFarDecreaseThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32FarDecreaseThd = nValue;
                                }

                                for (int i = 0; i < 4; i++)
                                {
                                    std::string Transfer = std::string("far_light_on_thd_") + std::to_string(i);
                                    ApiRangeNode<unsigned int> ndFarLightOnThd(Transfer, 0, 0xFFFFFFFF);
                                    if (rep.FindMember(ndFarLightOnThd, nValue, &supplylightObj))
                                    {
                                        stSnrLibDebugParam.stSupplyLight.vFarLightOnThd.push_back(nValue);
                                    }
                                }

                                for (int i = 0; i < 4; i++)
                                {
                                    std::string Transfer = std::string("near_light_on_thd_") + std::to_string(i);
                                    ApiRangeNode<unsigned int> ndNearLightOnThd(Transfer, 0, 0xFFFFFFFF);
                                    if (rep.FindMember(ndNearLightOnThd, nValue, &supplylightObj))
                                    {
                                        stSnrLibDebugParam.stSupplyLight.vNearLightOnThd.push_back(nValue);
                                    }
                                }

                                if (rep.FindMember(ndSupplyLightNearDecreaseThd, nValue, &supplylightObj))
                                {
                                    stSnrLibDebugParam.stSupplyLight.s32NearDecreaseThd = nValue;
                                }
                            }
                        }

                        
                        {
                            const hl::json::Value &softpsObj = rep.FindMember(ndsoftps, bFind, &objChannel);
                            if (bFind && softpsObj.IsObject())
                            {
                                for (int i = 0; i < 4; i++)
                                {
                                    std::string Transfer = std::string("day2night_thd_") + std::to_string(i);
                                    ApiRangeNode<unsigned int> ndSoftPsDay2NightThd(Transfer, 0, 0xFFFFFFFF);
                                    if (rep.FindMember(ndSoftPsDay2NightThd, nValue, &softpsObj))
                                    {
                                        stSnrLibDebugParam.stSoftPs.vDay2NightThd.push_back(nValue);
                                    }
                                }

                                for (int i = 0; i < 4; i++)
                                {
                                    std::string Transfer = std::string("night2day_d_thd_") + std::to_string(i);
                                    ApiRangeNode<unsigned int> ndSoftPsNight2DayDThd(Transfer, 0, 0xFFFFFFFF);
                                    if (rep.FindMember(ndSoftPsNight2DayDThd, nValue, &softpsObj))
                                    {
                                        stSnrLibDebugParam.stSoftPs.vNight2DayDThd.push_back(nValue);
                                    }
                                }

                                for (int i = 0; i < 4; i++)
                                {
                                    std::string Transfer = std::string("night2day_ex_") + std::to_string(i);
                                    ApiRangeNode<unsigned int> ndSoftPsNight2DayEx(Transfer, 0, 0xFFFFFFFF);
                                    if (rep.FindMember(ndSoftPsNight2DayEx, nValue, &softpsObj))
                                    {
                                        stSnrLibDebugParam.stSoftPs.vNight2DayEx.push_back(nValue);
                                    }
                                }

                                for (int i = 0; i < 4; i++)
                                {
                                    std::string Transfer = std::string("night2day_R_G_ratio_") + std::to_string(i);
                                    ApiRangeNode<double> ndSoftPsNight2DayRGRatio(Transfer, 0.00, 0xFFFFFFFF);
                                    if (rep.FindMember(ndSoftPsNight2DayRGRatio, dValue, &softpsObj))
                                    {
                                        stSnrLibDebugParam.stSoftPs.vNight2DayRGRatio.push_back(dValue);
                                    }
                                }

                                for (int i = 0; i < 4; i++)
                                {
                                    std::string Transfer = std::string("night2day_R_B_ratio_") + std::to_string(i);
                                    ApiRangeNode<double> ndSoftPsNight2DayRBRatio(Transfer, 0.00, 0xFFFFFFFF);
                                    if (rep.FindMember(ndSoftPsNight2DayRBRatio, dValue, &softpsObj))
                                    {
                                        stSnrLibDebugParam.stSoftPs.vNight2DayRBRatio.push_back(dValue);
                                    }
                                }

                                if (rep.FindMember(ndSoftPsLpdDay2NightGainThd, nValue, &softpsObj))
                                {
                                    stSnrLibDebugParam.stSoftPs.s32LpdDay2NightGainThd = nValue;
                                }
                                if (rep.FindMember(ndSoftPsLpdNight2DayGainThd, nValue, &softpsObj))
                                {
                                    stSnrLibDebugParam.stSoftPs.s32LpdNight2DayGainThd = nValue;
                                }
                            }
                        }
                    }

                    if (rep.HasInValidMember())
                    {
                        optlog.SetOpResult(RE_PARAMETER_ERROR);
                        return rep.SetRespond(0, "The request data error!");
                    }

                    SdkCp::SetParam(u8Chn, SdkCp::SNRLIB_DEBUG_PARAM_E, &stSnrLibDebugParam);
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeSensorDebug(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_SensorDebug);
    }

    void action_getSensorDebug(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_SensorDebug);
    }

    void action_setSensorDebug(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_SensorDebug);
    }
}
