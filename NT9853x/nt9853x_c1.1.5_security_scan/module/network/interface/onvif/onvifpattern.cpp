#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifpattern.h"
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <iostream>

//#include "onvifparamadapter.h"
#include "commonfunc.h"
#include "json_param_manage.h"
#include "json_param.h"
#include "dome_public.h"

static bool GetChildNode(boost::property_tree::ptree &pt, boost::property_tree::ptree &child, std::string key)
{
	if (key.empty())
	{
		return false;
	}

	try
	{
		child = pt.get_child(key);
		return true;
	}
	catch (boost::property_tree::ptree_error err)
	{
		return false;
	}
}

static std::string GetNodeStringValue(boost::property_tree::ptree &pt, std::string key)
{
	try
	{
		std::string value = pt.get<std::string>(key, std::string());
		return value;
	}
	catch (boost::property_tree::ptree_error err)
	{
		return std::string();
	}
}

int OnvifPattern::ParsePatternXml(const std::string &xmlObject,std::string type)
{
	try
	{
		//printf("\e[1;35m [%s]<%d>[xmlObject: %s]\033[0m\n",__func__,__LINE__,xmlObject.c_str());
		boost::property_tree::ptree pt;
		std::istringstream xmlStream;
		xmlStream.str(xmlObject);
		boost::property_tree::read_xml(xmlStream, pt);

		boost::property_tree::ptree Pattern;
		std::string rootKey;
		rootKey.clear();
		if(type == "StartRecordPattern")
		{
			rootKey = "SOAP-ENV:Envelope.SOAP-ENV:Body.ns1:StartRecordPattern";
		}
		else if(type == "StopRecordPattern")
		{
			rootKey = "SOAP-ENV:Envelope.SOAP-ENV:Body.ns1:StopRecordPattern";
		}
		else if(type == "RunPattern")
		{
			rootKey = "SOAP-ENV:Envelope.SOAP-ENV:Body.ns1:RunPattern";
		}
		
		if (!GetChildNode(pt, Pattern, rootKey))
		{
			std::cerr << "[parse_xml][" << __FUNCTION__ << "][" << __LINE__ << "][warning] " << "no find "<< type << "node, xml : " << xmlObject << std::endl;
			return false;
		}

		//printf("\e[1;35m [%s]<%d>[rootKey: %s]\033[0m\n",__func__,__LINE__,rootKey.c_str());

		for (boost::property_tree::ptree::iterator itr = Pattern.begin(); itr != Pattern.end(); itr++)
		{
			 std::cout << itr->first << ": " << itr->second.data() << std::endl;
			//ONVIF_Pattern pattern;
			//pattern.token = GetNodeStringValue(itr->second, "<xmlattr>.token");
			//pattern.token = itr->second.get<std::string>("<xmlattr>.token", std::string());
			std::string PatternToken;
			//PatternToken = itr->second.get<std::string>("ns1:PatternToken", std::string());
			PatternToken = itr->second.data();
			printf("\e[1;35m [%s]<%d>[PatternToken: %s]\033[0m\n",__func__,__LINE__,PatternToken.c_str());

			if(PatternToken == "PatternNo_1")
			{
				return 1;
			}
			else if(PatternToken == "PatternNo_2")
			{
				return 2;
			}
			else if(PatternToken == "PatternNo_3")
			{
				return 3;
			}
			else if(PatternToken == "PatternNo_4")
			{
				return 4;
			}
			else
			{
				return 0;
			}
		}
	}
	catch (boost::property_tree::ptree_error err)
	{
		std::cerr << "[parse_xml][" << __FUNCTION__ << "][" << __LINE__ << "][warning] " << err.what() << std::endl;
		return false;
	}

	return true;
}
std::string OnvifPattern::GenerateGetPatternsXml(std::string type,std::string body)
{
	boost::property_tree::ptree pt;
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:SOAP-ENV", "http://www.w3.org/2003/05/soap-envelope");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:SOAP-ENC", "http://www.w3.org/2003/05/soap-encoding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:xsi", "http://www.w3.org/2001/XMLSchema-instance");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:xsd", "http://www.w3.org/2001/XMLSchema");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:chan", "http://schemas.microsoft.com/ws/2005/02/duplex");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:c14n", "http://www.w3.org/2001/10/xml-exc-c14n#");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:ds", "http://www.w3.org/2000/09/xmldsig#");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:saml1", "urn:oasis:names:tc:SAML:1.0:assertion");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:saml2", "urn:oasis:names:tc:SAML:2.0:assertion");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsu", "http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:xenc", "http://www.w3.org/2001/04/xmlenc#");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsc", "http://docs.oasis-open.org/ws-sx/ws-secureconversation/200512");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsse", "http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-secext-1.0.xsd");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsa5", "http://www.w3.org/2005/08/addressing");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsa", "http://schemas.xmlsoap.org/ws/2004/08/addressing");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsdd", "http://schemas.xmlsoap.org/ws/2005/04/discovery");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:xmime", "http://tempuri.org/xmime.xsd");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:xop", "http://www.w3.org/2004/08/xop/include");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tt", "http://www.onvif.org/ver10/schema");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsrfbf", "http://docs.oasis-open.org/wsrf/bf-2");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wstop", "http://docs.oasis-open.org/wsn/t-1");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsrfr", "http://docs.oasis-open.org/wsrf/r-2");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:d3", "http://www.onvif.org/ver10/network/wsdl/RemoteDiscoveryBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:d4", "http://www.onvif.org/ver10/network/wsdl/DiscoveryLookupBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:dn", "http://www.onvif.org/ver10/network/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tan2", "http://www.onvif.org/ver20/analytics/wsdl/AnalyticsEngineBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tan3", "http://www.onvif.org/ver20/analytics/wsdl/RuleEngineBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tan", "http://www.onvif.org/ver20/analytics/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tds", "http://www.onvif.org/ver10/device/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev2", "http://www.onvif.org/ver10/events/wsdl/NotificationProducerBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev3", "http://www.onvif.org/ver10/events/wsdl/EventBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev4", "http://www.onvif.org/ver10/events/wsdl/SubscriptionManagerBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev", "http://www.onvif.org/ver10/events/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev5", "http://www.onvif.org/ver10/events/wsdl/PullPointSubscriptionBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev6", "http://www.onvif.org/ver10/events/wsdl/NotificationConsumerBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev7", "http://www.onvif.org/ver10/events/wsdl/CreatePullPointBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev8", "http://www.onvif.org/ver10/events/wsdl/PausableSubscriptionManagerBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:wsnt", "http://docs.oasis-open.org/wsn/b-2");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tev9", "http://www.onvif.org/ver10/events/wsdl/PullPointBinding");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:timg", "http://www.onvif.org/ver20/imaging/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tmd", "http://www.onvif.org/ver10/deviceIO/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tptz", "http://www.onvif.org/ver20/ptz/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tr2", "http://www.onvif.org/ver20/media/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:trt", "http://www.onvif.org/ver10/media/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tns1", "http://www.onvif.org/ver10/topics");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:ter" , "http://www.onvif.org/ver10/error");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:trc", "http://www.onvif.org/ver10/recording/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:trp", "http://www.onvif.org/ver10/replay/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:tse", "http://www.onvif.org/ver10/search/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:ns1" , "http://www.placeholder.org/ver10/tmp/schema");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:ns2" , "http://www.placeholder.org/ver10/tmp/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:hikwsd", "http://www.onvifext.com/onvif/ext/ver10/wsdl");
	pt.put("SOAP-ENV:Envelope.<xmlattr>.xmlns:extxsd", "http://www.onvifext.com/onvif/ext/ver10/schema");

	pt.put("SOAP-ENV:Envelope.SOAP-ENV:Header", std::string());


	if(type == "GetPatterns")
	{
		if(body.empty())
		{
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:GetPatternsResponse.hikwsd:Pattern token=\"PatternNo_1\"", "");
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:GetPatternsResponse.hikwsd:Pattern token=\"PatternNo_2\"", "");
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:GetPatternsResponse.hikwsd:Pattern token=\"PatternNo_3\"", "");
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:GetPatternsResponse.hikwsd:Pattern token=\"PatternNo_4\"", "");
		}
		else
		{
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:GetPatternsResponse", body.c_str());
		}
	}
	else if(type == "StartRecordPattern")
	{
		if(body.empty())
		{
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:StartRecordPatternResponse", std::string());
		}
		else
		{
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:StartRecordPatternResponse", body.c_str());
		}
	}
	else if(type == "StopRecordPattern")
	{
		if(body.empty())
		{
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:StopRecordPatternResponse", std::string());
		}
		else
		{
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:StopRecordPatternResponse", body.c_str());
		}
	}
	else if(type == "RunPattern")
	{
		if(body.empty())
		{
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:RunPatternResponse", std::string());
		}
		else
		{
			pt.put("SOAP-ENV:Envelope.SOAP-ENV:Body.hikwsd:RunPatternResponse", body.c_str());
		}
	}
	
	std::ostringstream stream;
	boost::property_tree::write_xml(stream, pt);
	return stream.str();
}


int OnvifPattern::HandlePattern(std::string type,int PatternNum)
{
	int ret = -1;
	if(!pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
	{
		return -2;
	}
	printf("\033[1;31;40m<%s>(%d) *** type[%s]***   \033[0m\n", __func__, __LINE__,type.c_str());

	if(type == "GetPatterns")
	{
		return 0;
	}

	printf("\033[1;31;40m<%s>(%d) *** type[%s] PatternNum[%d] IsPatternStaue[%d] ***   \033[0m\n", __func__, __LINE__,type.c_str(),PatternNum,OnvifPattern::Instance()->IsPatternStaue[PatternNum - 1]);

	IpcSysJsonPara::DomeParam_t stDomeParam, stDomeParamBp;
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_PTZ, &stDomeParam);
	rs_memcpy_s(&stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t),&stDomeParam, sizeof(IpcSysJsonPara::DomeParam_t));
	DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
	
	PtzCtrlInfo.chNo  = 0;
	PtzCtrlInfo.SpeedOrIndex	 = 15;
	if (PatternNum	> 0)
	{
		PtzCtrlInfo.SpeedOrIndex = PatternNum;
	}
	
	IpcSysJsonPara::PTZ_INFO_S pPtzParam{}, pPtzParamBp{};
	IpcSysJsonPara::PtzScheduleSet_t pPtzScheduleParam{}, pPtzScheduleParmBp{};
	rs_memset_s(&pPtzParam, sizeof(IpcSysJsonPara::PTZ_INFO_S), 0, sizeof(IpcSysJsonPara::PTZ_INFO_S));
	rs_memset_s(&pPtzScheduleParam, sizeof(IpcSysJsonPara::PtzScheduleSet_t), 0, sizeof(IpcSysJsonPara::PtzScheduleSet_t));
		// IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
	// pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, &pPtzScheduleParam);
	// pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_HK_PTZ_INFO, &pPtzParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
	rs_memcpy_s(&pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t), &pPtzScheduleParam, sizeof(IpcSysJsonPara::PtzScheduleSet_t));
	rs_memcpy_s(&pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S), &pPtzParam, sizeof(IpcSysJsonPara::PTZ_INFO_S));
	
	//printf("\e[1;34m [%s]<%d>[---chNo:%d,SpeedOrIndex: %d----]\033[0m\n",__func__,__LINE__, PtzCtrlInfo.chNo, PtzCtrlInfo.SpeedOrIndex);
	if(type == "StartRecordPattern")
	{
		IsPatternStaue[PatternNum - 1] = 1;
		stDomeParam.stDomePatternScanParam.u8PatternTrack[PatternNum-1] = 0;//true
		//printf("\e[1;34m [%s]<%d>[---u8PatternTrack[%d]: %d----]\033[0m\n",__func__,__LINE__, PatternNum - 1,stDomeParam.stDomePatternScanParam.u8PatternTrack[PatternNum - 1]);
		if(pPtzParam.currentCruiseMode != PTZ_MODE_WATCH_CRUISE)
		{
			pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
			pPtzScheduleParam.RecoverPtzFlag = 0;
		}

		
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	
		if(pCamera->MaxZoomRatio > 0 )
		{
			IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM];
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
	
			stCamera[0].MaxZoomRatio = 0;
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, true);
			CIntfDomeManage::Instance()->SetDigitalZoomRate(stCamera[0].MaxZoomRatio);
		}
	
		ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_RECORD_START, &PtzCtrlInfo);//DOME_HTTPAPI_CTRL_PATTERN_RECORD_START
	
	}
	else if(type == "StopRecordPattern")
	{
		//printf("\e[1;34m [%s]<%d>[---IsPatternStaue[%d]: %d----]\033[0m\n",__func__,__LINE__,PatternNum - 1,OnvifPattern::Instance()->IsPatternStaue[PatternNum - 1]);
		if(OnvifPattern::Instance()->IsPatternStaue[PatternNum - 1] != 1)
		{
			return 0;
		}
		
		IsPatternStaue[PatternNum - 1] = 2;
		stDomeParam.stDomePatternScanParam.u8PatternTrack[PatternNum - 1] = 1;//true
		//printf("\e[1;34m [%s]<%d>[---u8PatternTrack[%d]: %d----]\033[0m\n",__func__,__LINE__, PatternNum - 1,stDomeParam.stDomePatternScanParam.u8PatternTrack[PatternNum - 1]);
		ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP, &PtzCtrlInfo);//DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP
	
	}
	else if(type ==  "RunPattern")
	{
		IsPatternStaue[PatternNum - 1] = 3;
		stDomeParam.stDomePatternScanParam.u8PatternState = PatternNum - 1;
		
		//printf("\e[1;34m [%s]<%d>[---u8PatternState: %d----]\033[0m\n",__func__,__LINE__, stDomeParam.stDomePatternScanParam.u8PatternState);
		if (CIntfDomeManage::Instance()->IsBeltTimesCanUse() != true)
		{
			pPtzParam.currentCruiseMode = PTZ_MODE_PATTERN_SCAN;
			pPtzScheduleParam.RecoverPtzFlag = 6;
		}
		ret = CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_START, &PtzCtrlInfo);//DOME_HTTPAPI_CTRL_PATTERN_START
	}
	
	 if (memcmp(&pPtzScheduleParam, &pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t)) != 0)
	 {
		 SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam, true);
	 }
	 
	 if (memcmp(&pPtzParam, &pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S)) != 0)
	 {
		 SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
	 }
	 
	 if (ret == 0)
	 {
		 if(0 != memcmp(&stDomeParam, &stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t)))
		 {
			 SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
		}
	}
	return ret;

}
#endif

