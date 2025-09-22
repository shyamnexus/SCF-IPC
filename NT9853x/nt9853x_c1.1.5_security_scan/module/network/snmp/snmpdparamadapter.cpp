/********************************************************
  File name: snmpdparamadapter.cpp
  Author:adrian
  Date: 2018/7/4
  Description: snmpd     
********************************************************/
#include "snmpdparamadapter.h"
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>  
#include <sys/socket.h> 
#include "commondef.h"
#include "commondebug.h"
#include "commonfunc.h"
//#include "comm_funcs.h"
//#include "netlib.h"
#include "hddmanage.h"
#include "systimemanage.h"
#include "netinterface.h"
#include "cmder.h"
#include "mainthread.h"
#include "json_param_manage.h"
#include "pub_netsnmp.h"
#include "mediamanage.h"

SnmpdParamAdapter* SnmpdParamAdapter::m_pInstance = NULL;
SnmpdParamAdapter *SnmpdParamAdapter::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new SnmpdParamAdapter;
    }

    return m_pInstance;
}

void SnmpdParamAdapter::myfGet(const int A, struct pub_common::netSnmp::info & B)
{
	memset(&B,0,sizeof(B));
	switch(A)
	{
		case 0:	//channel
		{
			
			const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
            GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
            const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
            GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
            const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
            GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

			for (int ch = 0; ch < GetMaxChnNum(); ch++)
			{							
            	pub_common::netSnmp::info::channel::__detail C;
				{
					std::ostringstream oss;
					oss << "CH" << (ch + 1);
					C.channel = oss.str();
				}
				C.chnName = pstOsdParam[ch][OSD_CHN_NAME].Content;

				const RS_S8 *cps8DateFormat[] = {"MM/DD/YYYY", "YYYY-MM-DD", "DD/MM/YYYY"};
				RS_S8 s8DateFormat[32] {};
				rs_sprintf_s(s8DateFormat, sizeof(s8DateFormat), "%s", \
                    	cps8DateFormat[(pstSysGenParam->DateMode > 2) ? 0 : pstSysGenParam->DateMode]);
				C.dateFormat = s8DateFormat;

				const RS_S8 *cps8TimeFormat[] = {"24Hour", "12Hour"};
				RS_S8 s8TimeFormat[32] {};
				rs_sprintf_s(s8TimeFormat, sizeof(s8TimeFormat), "%s", \
                    	cps8TimeFormat[(pstSysGenParam->TimeMode > 1) ? 0 : pstSysGenParam->TimeMode]);
            	C.timeFormat = s8TimeFormat;

				const RS_S8 *cps8Flicker[] = {"50Hz", "60Hz", "Disable"};
				RS_S8 s8Flicker[32] {};
            	rs_sprintf_s(s8Flicker, sizeof(s8Flicker), "%s", \
                		cps8Flicker[(pstCamera->FlickerCtrl > 2) ? 2 : pstCamera->FlickerCtrl]);
            	C.refreshRate = s8Flicker;
			
				const RS_S8 *cps8Switch[] = {"OFF", "ON"};
				RS_S8 s8SNSwitch[32] {};
				rs_sprintf_s(s8SNSwitch, sizeof(s8SNSwitch), "%s", \
                        cps8Switch[(pstOsdParam[ch][OSD_CHN_NAME].OSDSwitch > 1) ? 0 : pstOsdParam[ch][OSD_CHN_NAME].OSDSwitch]);
            	C.showName = s8SNSwitch;

				RS_S8 s8SDSwitch[32] {};
				rs_sprintf_s(s8SDSwitch, sizeof(s8SDSwitch), "%s", \
                        cps8Switch[(pstOsdParam[ch][OSD_PREVIEW_TIME].OSDSwitch > 1) ? 0 : pstOsdParam[ch][OSD_PREVIEW_TIME].OSDSwitch]);
            	C.showTime = s8SDSwitch;

#ifdef _SUPPORT_PIC_PRIVACY_
                if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
				{
					RS_S8 s8HPSwitch[32] {};
					rs_sprintf_s(s8HPSwitch, sizeof(s8HPSwitch), "%s", \
                        	cps8Switch[(pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch > 1) ? 0 : pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch]);
            		C.hidePreview = s8HPSwitch;
				}
#endif

				RS_S8 s8TCSwitch[32] {};
				rs_sprintf_s(s8TCSwitch, sizeof(s8TCSwitch), "%s", \
                        cps8Switch[(pstOsdParam[ch][OSD_PREVIEW_TIME].OSDInvertSwitch > 1) ? 0 : pstOsdParam[ch][OSD_PREVIEW_TIME].OSDInvertSwitch]);
            	C.autoTextColor = s8TCSwitch;

            	B.chn.info.push_back(C);
			}

		}
			break;
		case 1: // record
        {

			for(int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
			{
				pub_common::netSnmp::info::record::__detail C;
            	pub_common::netSnmp::info::record::__detail::video mainstream;
            	pub_common::netSnmp::info::record::__detail::video substream;
            	pub_common::netSnmp::info::record::__detail::video mobstream;
				{
					std::ostringstream oss;
					oss << "CH" << (s32Chn + 1);
					C.channel = oss.str();
				}

				
				const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
            	GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
				const RS_S8 *cps8AudioType[] = {"G711A", "G711U", "ADPCM", "G726_16K", "G726_24K", "G726_32K", "G726_40K"};
				RS_S8 s8AudioType[32] {};
				C.audioInputVol = std::to_string(pstVolumeParam->MicInVolume);
				C.audioOutputVol = std::to_string(pstVolumeParam->LineOutVolume);
				rs_sprintf_s(s8AudioType, sizeof(s8AudioType), "%s", \
                    	cps8AudioType[(pstVolumeParam->Audiotype > 6) ? 0 : pstVolumeParam->Audiotype]);
				C.audioCodeType = s8AudioType;
				

				/*mainstream*/
				{					
					const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
					GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
					const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

					RS_S8 u8Res[32] {};
					Size_t size = GetImageSize((Resolution_E)pstMainStream->Resolution);
					rs_sprintf_s(u8Res, sizeof(u8Res), "%d x %d", size.w, size.h);
					mainstream.resolution = u8Res;

					RS_S8 s8fps[32] {};
					rs_sprintf_s(s8fps, sizeof(s8fps), "%d fps", pstMainStream->Fps);
					mainstream.fps = s8fps;

					const RS_S8 *cps8VideoType[] = {"H.264", "H.265", "MJPEG", "H.264+", "H.265+"};
					RS_S8 s8VideoType[32] {};
					if(cpstFuncSwitch->VirtualIFrameEnable && (pstMainStream->UseVideoTypePlus == 1) && \
                    (pstMainStream->VideoType == VT_H264 || pstMainStream->VideoType == VT_H265))
                	{
                    	rs_sprintf_s(s8VideoType, sizeof(s8VideoType), "%s", cps8VideoType[(pstMainStream->VideoType + 3)]);
                	}
                	else
                	{
                    	rs_sprintf_s(s8VideoType, sizeof(s8VideoType), "%s", cps8VideoType[(pstMainStream->VideoType)]);
                	}
					mainstream.videoCodeType = s8VideoType;

					const RS_S8 *cps8BitrateType[] = {"CBR", "VBR", "FIXQP"};
					RS_S8 s8BitrateType[32] {};
					rs_sprintf_s(s8BitrateType, sizeof(s8BitrateType), "%s", \
                             cps8BitrateType[(pstMainStream->BitrateType > 2) ? 0 : pstMainStream->BitrateType]);
					mainstream.bitrateControl = s8BitrateType;

					if(pstMainStream->BitrateType == 1)
					{
						const RS_S8 *cps8VideoQuality[] = {"lowest", "lower", "low","high","higher","highest"};
						RS_S8 s8VideoQuality[32] {};
						rs_sprintf_s(s8VideoQuality, sizeof(s8VideoQuality), "%s", \
                             cps8VideoQuality[(pstMainStream->VideoQuality > 5) ? 0 : pstMainStream->VideoQuality]);
						mainstream.videoQuality = s8VideoQuality;  
					}       

					const RS_S8 *cps8BitrateMode[] = {"Predefined", "User-defined"};
					RS_S8 s8BitrateMode[32] {};
					rs_sprintf_s(s8BitrateMode, sizeof(s8BitrateMode), "%s", \
                             cps8BitrateMode[(pstMainStream->BitrateMode > 1) ? 0 : pstMainStream->BitrateMode]);
					 mainstream.bitrateMode = s8BitrateMode;

					RS_S8 s8Bitrate[32] {};
					RS_U32 u32Bitrate = (pstMainStream->BitrateMode == 0) ? \
                                     MediaManage::Instance()->GetMainStreamBitrate((MAIN_BitrateMode_E)pstMainStream->Bitrate) : pstMainStream->CustomBitrate;
                	rs_sprintf_s(s8Bitrate, sizeof(s8Bitrate), "%d kbps", u32Bitrate);
					mainstream.bitrate = s8Bitrate;

					RS_S8 s8Ifi[32] {};
					rs_sprintf_s(s8Ifi, sizeof(s8Ifi), "%d Ipf", pstMainStream->IFrameInterval);
					mainstream.iFrameInterval = s8Ifi;

					const RS_S8 *cps8Switch[] = {"OFF", "ON"};
					RS_S8 s8Switch[32] {};
					rs_sprintf_s(s8Switch, sizeof(s8Switch), "%s", \
                             cps8Switch[(pstMainStream->AudioSwitch > 1) ? 0 : pstMainStream->AudioSwitch]);
					mainstream.audioSwitch = s8Switch;

					const RS_S8 *cps8ETRSwitch[] = {"OFF", "ON"};                    
					RS_S8 s8etrSwitch[32] {};
					rs_sprintf_s(s8etrSwitch, sizeof(s8etrSwitch), "%s", \
                             cps8ETRSwitch[(pstMainStream->ETRSwitch > 1) ? 0 : pstMainStream->ETRSwitch]);
					mainstream.etrSwitch = s8etrSwitch;

            		mainstream.videoSwitch = "";
				}

				//substream
				{
					const IpcSysJsonPara::SubStreamParam_t* pstSubStream = NULL;
					GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
					const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

					RS_S8 u8Res[32] {};
					Size_t size = GetImageSize((Resolution_E)pstSubStream->Resolution);
					rs_sprintf_s(u8Res, sizeof(u8Res), "%d x %d", size.w, size.h);
					substream.resolution = u8Res;

					RS_S8 s8fps[32] {};
					rs_sprintf_s(s8fps, sizeof(s8fps), "%d fps", pstSubStream->Fps);
					substream.fps = s8fps;

					const RS_S8 *cps8VideoType[] = {"H.264", "H.265", "MJPEG", "H.264+", "H.265+"};
					RS_S8 s8VideoType[32] {};
					if(cpstFuncSwitch->VirtualIFrameEnable && (pstSubStream->UseVideoTypePlus == 1) && \
                    (pstSubStream->VideoType == VT_H264 || pstSubStream->VideoType == VT_H265))
                	{
                    	rs_sprintf_s(s8VideoType, sizeof(s8VideoType), "%s", cps8VideoType[(pstSubStream->VideoType + 3)]);
                	}
                	else
                	{
                    	rs_sprintf_s(s8VideoType, sizeof(s8VideoType), "%s", cps8VideoType[(pstSubStream->VideoType)]);
                	}
					substream.videoCodeType = s8VideoType;

					const RS_S8 *cps8BitrateType[] = {"CBR", "VBR", "FIXQP"};
					RS_S8 s8BitrateType[32] {};
					rs_sprintf_s(s8BitrateType, sizeof(s8BitrateType), "%s", \
                             cps8BitrateType[(pstSubStream->BitrateType > 2) ? 0 : pstSubStream->BitrateType]);
					substream.bitrateControl = s8BitrateType;

					if(pstSubStream->BitrateType == 1)                   
					{
						const RS_S8 *cps8VideoQuality[] = {"lowest", "lower", "low","high","higher","highest"};
						RS_S8 s8VideoQuality[32] {};
						rs_sprintf_s(s8VideoQuality, sizeof(s8VideoQuality), "%s", \
                    	         cps8VideoQuality[(pstSubStream->VideoQuality > 5) ? 0 : pstSubStream->VideoQuality]);
						substream.videoQuality = s8VideoQuality;
					}

					const RS_S8 *cps8BitrateMode[] = {"Predefined", "User-defined"};
					RS_S8 s8BitrateMode[32 * GetMaxChnNum()] {};
					rs_sprintf_s(s8BitrateMode, sizeof(s8BitrateMode), "%s", \
                             cps8BitrateMode[(pstSubStream->BitrateMode > 1) ? 0 : pstSubStream->BitrateMode]);
					substream.bitrateMode = s8BitrateMode;

					RS_S8 s8Bitrate[32] {};
					RS_U32 u32Bitrate = (pstSubStream->BitrateMode == 0) ? \
                                     MediaManage::Instance()->GetSubStreamBitrate((SUB_BitrateMode_E)pstSubStream->Bitrate) : pstSubStream->CustomBitrate;
                	rs_sprintf_s(s8Bitrate, sizeof(s8Bitrate), "%d kbps", u32Bitrate);
					substream.bitrate = s8Bitrate;

					RS_S8 s8Ifi[32] {};
					rs_sprintf_s(s8Ifi, sizeof(s8Ifi), "%d Ipf", pstSubStream->IFrameInterval);
					substream.iFrameInterval = s8Ifi;

					const RS_S8 *cps8Switch[] = {"OFF", "ON"};
					RS_S8 s8Switch[32] {};
					rs_sprintf_s(s8Switch, sizeof(s8Switch), "%s", \
                             cps8Switch[(pstSubStream->AudioSwitch > 1) ? 0 : pstSubStream->AudioSwitch]);
					substream.audioSwitch = s8Switch;

					substream.etrSwitch = "";

					const RS_S8 *cps8VSwitch[] = {"OFF", "ON"};
					RS_S8 s8VSwitch[32] {};
					rs_sprintf_s(s8VSwitch, sizeof(s8VSwitch), "%s", \
                             cps8VSwitch[(pstSubStream->VideoSwitch > 1) ? 0 : pstSubStream->VideoSwitch]);
            		substream.videoSwitch = s8VSwitch;
				}

				//mobstream
				#ifndef NOT_SUPPORT_MOBILESTREAM
				{
					const IpcSysJsonPara::MobileStreamParam_t* pstMobileStream = NULL;
					GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
					const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

					RS_S8 u8Res[32] {};
					Size_t size = GetImageSize((Resolution_E)pstMobileStream->Resolution);
					rs_sprintf_s(u8Res, sizeof(u8Res), "%d x %d", size.w, size.h);
					mobstream.resolution = u8Res;

					RS_S8 s8fps[32] {};
					rs_sprintf_s(s8fps, sizeof(s8fps), "%d fps", pstMobileStream->Fps);
					mobstream.fps = s8fps;

					RS_S8 s8VideoType[32 * GetMaxChnNum()] {};
					const RS_S8 *cps8VideoType[] = {"H.264", "H.265", "MJPEG", "H.264+", "H.265+"};
					if(cpstFuncSwitch->VirtualIFrameEnable && (pstMobileStream->UseVideoTypePlus == 1) && \
                    (pstMobileStream->VideoType == VT_H264 || pstMobileStream->VideoType == VT_H265))
                	{
                    	rs_sprintf_s(s8VideoType, sizeof(s8VideoType), "%s", cps8VideoType[(pstMobileStream->VideoType + 3)]);
                	}
                	else
                	{
                    	rs_sprintf_s(s8VideoType, sizeof(s8VideoType), "%s", cps8VideoType[(pstMobileStream->VideoType)]);
                	}
					mobstream.videoCodeType = s8VideoType;

					RS_S8 s8BitrateType[32] {};
					const RS_S8 *cps8BitrateType[] = {"CBR", "VBR", "FIXQP"};
					rs_sprintf_s(s8BitrateType, sizeof(s8BitrateType), "%s", \
                             cps8BitrateType[(pstMobileStream->BitrateType > 2) ? 0 : pstMobileStream->BitrateType]);
					mobstream.bitrateControl = s8BitrateType;

					if(pstMobileStream->BitrateType == 1)
					{
						const RS_S8 *cps8VideoQuality[] = {"lowest", "lower", "low","high","higher","highest"};
						RS_S8 s8VideoQuality[32] {};
						rs_sprintf_s(s8VideoQuality, sizeof(s8VideoQuality), "%s", \
                    	         cps8VideoQuality[(pstMobileStream->VideoQuality > 5) ? 0 : pstMobileStream->VideoQuality]);
						mobstream.videoQuality = s8VideoQuality;
					}

					RS_S8 s8BitrateMode[32] {};
					const RS_S8 *cps8BitrateMode[] = {"Predefined", "User-defined"};
					rs_sprintf_s(s8BitrateMode, sizeof(s8BitrateMode), "%s", \
                             cps8BitrateMode[(pstMobileStream->BitrateMode > 1) ? 0 : pstMobileStream->BitrateMode]);
					mobstream.bitrateMode = s8BitrateMode;

					RS_S8 s8Bitrate[32] {};
					RS_U32 u32Bitrate = (pstMobileStream->BitrateMode == 0) ? \
                                     MediaManage::Instance()->GetSubStreamBitrate((SUB_BitrateMode_E)pstMobileStream->Bitrate) : pstMobileStream->CustomBitrate;
                	rs_sprintf_s(s8Bitrate, sizeof(s8Bitrate), "%d kbps", u32Bitrate);
					mobstream.bitrate = s8Bitrate;

					RS_S8 s8Ifi[32] {};
					rs_sprintf_s(s8Ifi, sizeof(s8Ifi), "%d Ipf", pstMobileStream->IFrameInterval);
					mobstream.iFrameInterval = s8Ifi;

					RS_S8 s8Switch[32] {};
					const RS_S8 *cps8Switch[] = {"OFF", "ON"};
					rs_sprintf_s(s8Switch, sizeof(s8Switch), "%s", \
                             cps8Switch[(pstMobileStream->AudioSwitch > 1) ? 0 : pstMobileStream->AudioSwitch]);
					mobstream.audioSwitch = s8Switch;

					mobstream.etrSwitch = "";

					const RS_S8 *cps8VSwitch[] = {"OFF", "ON"};
					RS_S8 s8VSwitch[32] {};
					rs_sprintf_s(s8VSwitch, sizeof(s8VSwitch), "%s", \
                             cps8VSwitch[(pstMobileStream->VideoSwtich > 1) ? 0 : pstMobileStream->VideoSwtich]);
            		mobstream.videoSwitch = s8VSwitch;
				}
				#endif

				C.videoEnc.push_back(mainstream);
            	C.videoEnc.push_back(substream);
            	C.videoEnc.push_back(mobstream);
            	B.rec.info.push_back(C);
			}

        }
            break;
		case 2: // alarm
        {

        }
            break;
        case 3: // ai
        {

        }
            break;
		case 4: // network
        {
			/*const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = NULL;
			//IpcSysJsonPara::Ipv6setting_t strIpv6Param;
			GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
			//GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, strIpv6Param);

			*/
			const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = NULL;
			GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
			IpcSysJsonPara::Ipv6setting_t strIpv6Param;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, strIpv6Param);

			pub_common::netSnmp::info::network::__detail C;
			
			if (CHK_BIT(&pstNetGenParam->NetworkMode, DHCP))
				C.netDHCP = "ON";
			else
				C.netDHCP = "OFF";
			
			std::string strIpAddr = GetDevIpAddr(NULL, "eth0");
            C.ipV4 = strIpAddr;
			std::string strNetMask = GetDevNetMask(NULL, "eth0");
            C.netMaskV4 = strNetMask;

			std::string strGateway;
			{
				RS_S8 u8Gateway[32] = {0};
				RS_S8 u8gateway[4] = {0};
			
				#if defined(_UI_5_0_)
                if(CHK_BIT(&pstNetGenParam->NetworkMode, WIFI))
                {
                    if((-1 != GetGateWayFromFile((RS_U8 *)u8gateway, "wlan0")) || (-1 != GetGateWayFromFile((RS_U8 *)u8gateway, "eth0")))
                    {
                        rs_sprintf_s(u8Gateway, sizeof(u8Gateway), "%d.%d.%d.%d", u8gateway[0], u8gateway[1], u8gateway[2], u8gateway[3]);
                    }
                }
                else if(CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE))
                {
                    if((-1 != GetGateWayFromFile((RS_U8 *)u8gateway, "ppp0")) || (-1 != GetGateWayFromFile((RS_U8 *)u8gateway, "eth0")))
                    {
                        rs_sprintf_s(u8Gateway, sizeof(u8Gateway), "%d.%d.%d.%d", u8gateway[0], u8gateway[1], u8gateway[2], u8gateway[3]);
                    }
                }
                else
                {
                    if(-1 != GetGateWayFromFile((RS_U8 *)u8gateway, "eth0"))
                    {
                        rs_sprintf_s(u8Gateway, sizeof(u8Gateway), "%d.%d.%d.%d", u8gateway[0], u8gateway[1], u8gateway[2], u8gateway[3]);
                    }
                }
				#else
				if((pstNetGenParam->NetworkMode == DHCP) && (-1 != GetGateWayFromFile((RS_U8 *)u8gateway, "eth0")))
				{
					rs_sprintf_s(u8Gateway, sizeof(u8Gateway), "%d.%d.%d.%d", u8gateway[0], u8gateway[1], u8gateway[2], u8gateway[3]);
				}
				else
				{
					rs_sprintf_s(u8Gateway, sizeof(u8Gateway), "%d.%d.%d.%d", pstNetGenParam->Gateway[0], pstNetGenParam->Gateway[1], \
													pstNetGenParam->Gateway[2], pstNetGenParam->Gateway[3]);
				}
				#endif
				strGateway = u8Gateway;
				C.gateWayV4 = u8Gateway;
			}

			std::string strDns1;
			{
				RS_S8 u8Dns1[32] = {0};
#if defined(_UI_5_0_)
				if(CHK_BIT(&pstNetGenParam->NetworkMode,DHCP) || CHK_BIT(&pstNetGenParam->NetworkMode,PPPOE) || CHK_BIT(&pstNetGenParam->NetworkMode,WIFI))
#else				
				if(pstNetGenParam->NetworkMode == DHCP || pstNetGenParam->NetworkMode == PPPOE || pstNetGenParam->NetworkMode == WIFI)
#endif		
				{
					GetDnsAddr((RS_U8*)u8Dns1);
					rs_sprintf_s(u8Dns1, sizeof(u8Dns1), "%d.%d.%d.%d", u8Dns1[0], u8Dns1[1], u8Dns1[2], u8Dns1[3]);
				}
				else
				{
					rs_sprintf_s(u8Dns1, sizeof(u8Dns1), "%d.%d.%d.%d", pstNetGenParam->Dns1[0], pstNetGenParam->Dns1[1], \
											pstNetGenParam->Dns1[2], pstNetGenParam->Dns1[3]);
				}
				strDns1 = u8Dns1;
				C.dnsV4_1 = u8Dns1;
			}

			RS_S8 u8Dns2[32] = {0};
			rs_sprintf_s(u8Dns2, sizeof(u8Dns2), "%d.%d.%d.%d", pstNetGenParam->Dns2[0], pstNetGenParam->Dns2[1], \
											pstNetGenParam->Dns2[2], pstNetGenParam->Dns2[3]);
            C.dnsV4_2 = u8Dns2;

			std::string Transfer = strIpv6Param.Local_ipv6_addr;
            C.ipV6 = Transfer;

			RS_S8 tmpGW[128] = {0};
            if (CHK_BIT(&pstNetGenParam->NetworkMode, DHCPV6))
            {
                rs_sprintf_s(tmpGW, sizeof(tmpGW), "%s/%d", strIpv6Param.Global_ipv6_addr, strIpv6Param.prefixlen);
                C.gateWayV6 = tmpGW;
            }
            else
            {
                rs_sprintf_s(tmpGW, sizeof(tmpGW), "%s/%d", strIpv6Param.Local_ipv6_addr, strIpv6Param.prefixlen);
                C.gateWayV6 = tmpGW;
            }

			RS_S8 u8Mac[32] = {0};
			const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
			GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
			rs_sprintf_s(u8Mac, sizeof(u8Mac), "%02X-%02X-%02X-%02X-%02X-%02X", \
											(pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF), \
											(pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF), \
											(pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));
			C.mac = u8Mac;
			B.net.interface.push_back(C);

			
			RS_S8 u8Username[32] = {0};
			if(CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE))
			{
				B.net.pppoe.enable = "ON";
				B.net.pppoe.ipV4 = strIpAddr;
            	B.net.pppoe.netMaskV4 = strNetMask;
            	B.net.pppoe.gateWayV4 = strGateway;
            	B.net.pppoe.dnsV4_1 = strDns1;
            	B.net.pppoe.dnsV4_2 = u8Dns2;
		
				rs_sprintf_s(u8Username, sizeof(u8Username), "%s", pstNetGenParam->PPPOEuser);
				B.net.pppoe.username = u8Username;
            	B.net.pppoe.password = "******"; 
			}
			else
			{
				B.net.pppoe.enable = "OFF";
			}


        }
            break;
		case 5: // storage
        {
			for(RS_U32 i = 0; i < CHddManage::Instance()->GetMaxHddNum(); i++)
			{
				pub_common::netSnmp::info::storage::__detail C;
				const IpcSysJsonPara::StorageDevParam_t* pstStorageDev = NULL;
				GetStructPtrM(pstStorageDev, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
				const IpcSysJsonPara::NASDeviceInfo_t *pstNASDev = NULL;
            	GetStructPtrM(pstNASDev, IpcSysJsonPara::NASDeviceInfo_t, IpcSysJsonPara::TYPE_NAS_DEVICE);

	
				C.no = std::to_string(i+1);

				{
					const RS_S8 *cps8Status[] = {"None", "Unformat", "OK", "Full", "Read Only", "Bad", "Connecting", "Offline", "MultiDev", "OverSize"};
					HDD_STATE_E enState = HDDS_NONE;
					RS_S8 s8Status[32] = {0};
					const IpcSysJsonPara::NetworkHddInfo_t &netHddParm = pstNASDev->NetHddInfo[i - MAX_HDD_NUM];
					if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
					{
						RS_U64 TotalSize, FreeSpace, FreeTime, TotalTime;
						RS_S32 active;
						CHddManage::Instance()->GetHddStateInfo(i, &enState, &TotalSize, &TotalTime, &FreeSpace, &FreeTime, &active);
					}
					if (i < MAX_HDD_NUM && enState == HDDS_NONE) 
                	{
                	    continue;
                	}

					if (i >= MAX_HDD_NUM && !netHddParm.Enable)
                    {
                        continue;
                    }
					if(enState > HDDS_OVERSIZE)
					{
    					rs_sprintf_s(s8Status, sizeof(s8Status), "%s", cps8Status[HDDS_BAD]);
					}
					else
					{	
    					rs_sprintf_s(s8Status, sizeof(s8Status), "%s", cps8Status[enState]);
					}
					C.status = s8Status;
				}

				const RS_S8 *cps8serial_no[] = {"NAS1", "NAS2", "NAS3", "NAS4", "NAS5", "NAS6", "NAS7", "NAS8"};
				RS_S8 s8serial_no[32] = {0};				
				if(i >= MAX_HDD_NUM)
				{
					rs_sprintf_s(s8serial_no, sizeof(s8serial_no), "%s", cps8serial_no[i-1]);
					C.serial = s8serial_no;
				}					
				else
					C.serial = "SD Card";

#ifdef _SUPPORT_NETHDD_				
            	C.type = "Read&Write";
#endif

				{
					RS_S8 s8FreeSize[64] = {0};
					RS_S8 s8TotalSize[64] = {0};
					RS_S32 s32FreeSize = 0;
					RS_S32 s32TotalSize = 0;
					if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
					{
						RS_U64 TotalSize, FreeSpace, FreeTime, TotalTime;
						RS_S32 active;
						HDD_STATE_E enState;
						CHddManage::Instance()->GetHddStateInfo(i, &enState, &TotalSize, &TotalTime, &FreeSpace, &FreeTime, &active);
					
						if (HDDS_OK == enState || HDDS_FULL == enState || HDDS_RDONLY == enState)
						{
							s32TotalSize = TotalSize >> 20;
						}
						else
						{
							s32TotalSize = 0;
						}
					}
					if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
					{
						RS_U64 TotalSize, FreeSpace, FreeTime, TotalTime;
						RS_S32 active;
						HDD_STATE_E enState;
						CHddManage::Instance()->GetHddStateInfo(i, &enState, &TotalSize, &TotalTime, &FreeSpace, &FreeTime, &active);
					
						if (HDDS_OK == enState || HDDS_FULL == enState || HDDS_RDONLY == enState)
						{
							s32FreeSize = FreeSpace >> 20;
						}
						else
						{
							s32FreeSize = 0;
						}
					}	
					rs_sprintf_s(s8FreeSize, sizeof(s8FreeSize), "%dM/%dG", s32FreeSize, s32TotalSize/1024);

					C.ftSize = s8FreeSize;
				}

				{
					RS_S8 s8FreeTime[32] = {0};
					RS_S8 TotalTime[32] = {0};
					RS_S32 s32FreeTime = 0;
					RS_S32 s32TotalTime = 0;
					if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
					{
						RS_U64 TotalSize, FreeSpace, FreeTime, TotalTime;
						RS_S32 active;
						HDD_STATE_E enState;
						CHddManage::Instance()->GetHddStateInfo(i, &enState, &TotalSize, &TotalTime, &FreeSpace, &FreeTime, &active);

						if (HDDS_OK == enState || HDDS_FULL == enState || HDDS_RDONLY == enState)
						{
							s32FreeTime = FreeTime;
							s32TotalTime = TotalTime/ 60 / 60;
						}
						else
						{
							s32FreeTime = 0;
							s32TotalTime = 0;
						}
					}
					rs_sprintf_s(s8FreeTime, sizeof(s8FreeTime), "%ds/%dh", s32FreeTime, s32TotalTime);
					C.ftTime = s8FreeTime;
				}

				{
					const RS_S8 *cps8WSwitch[] = {"OFF", "Auto"};
					RS_S8 s8WSwitch[32] {};
					rs_sprintf_s(s8WSwitch, sizeof(s8WSwitch), "%s", \
                             cps8WSwitch[(pstStorageDev->OverWriteSwitch > 1) ? 0 : pstStorageDev->OverWriteSwitch]);
            		C.overWrite = s8WSwitch;
				}

            	B.stg.disk.push_back(C);
			}
        }
            break;
		case 6: // system
        {

			DateTime_t DateTime = SysTimeManage::GetSysTime();
            const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
            GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
			RS_S8 s8WSysTime[64] {};
			rs_sprintf_s(s8WSysTime, sizeof(s8WSysTime), "%d/%d/%d   %02d:%02d:%02d", DateTime.year, DateTime.month, DateTime.day, DateTime.hour, DateTime.minute, DateTime.second);
            B.sys.sysTime = s8WSysTime;

			const RS_S8 *cps8AutoRSwitch[] = {"OFF", "ON"};
			RS_S8 s8AutoRSwitch[32] {};
			rs_sprintf_s(s8AutoRSwitch, sizeof(s8AutoRSwitch), "%s", \
                             cps8AutoRSwitch[(pstSysGenParam->AutoMaintainSwitch > 1) ? 0 : pstSysGenParam->AutoMaintainSwitch]);
            B.sys.main.autoReboot = s8AutoRSwitch;

			const RS_S8 *cps8MainTime[] = {"EveryDay", "EveryWeek", "EveryMonth"};
			const RS_S8 *cps8MainWeek[] = {"Sun", "Mon", "Tue ", "Wed", "Thu", "Fri", "Sat"};
			const RS_S8 *cps8MainHour[] = {"00:00", "02:00", "04:00", "06:00", "08:00", "10:00", "12:00", "14:00", "16:00", "18:00", "20:00", "22:00"};
			RS_S8 s8WMainTime[64] {};
			if(pstSysGenParam->MaintainPeriod1 ==  1)
			{
				rs_sprintf_s(s8WMainTime, sizeof(s8WMainTime), "%s/%s", cps8MainTime[0], \
									 cps8MainHour[(pstSysGenParam->MaintainPeriod2 > 11) ? 0 : pstSysGenParam->MaintainPeriod2]);
			}
			else if(pstSysGenParam->MaintainPeriod1 ==  7)
			{
				rs_sprintf_s(s8WMainTime, sizeof(s8WMainTime), "%s/%s", cps8MainTime[1], \
									cps8MainHour[(pstSysGenParam->MaintainPeriod2 > 11) ? 0 : pstSysGenParam->MaintainPeriod2]);
			}
			else if(pstSysGenParam->MaintainPeriod1 ==  30)
			{
				rs_sprintf_s(s8WMainTime, sizeof(s8WMainTime), "%s/%s", cps8MainTime[2], \
									cps8MainHour[(pstSysGenParam->MaintainPeriod2 > 11) ? 0 : pstSysGenParam->MaintainPeriod2]);
			}
			else
			{
				rs_sprintf_s(s8WMainTime, sizeof(s8WMainTime), "%s/%s", cps8MainTime[0], \
									cps8MainHour[(pstSysGenParam->MaintainPeriod2 > 11) ? 0 : pstSysGenParam->MaintainPeriod2]);
			}
            B.sys.main.time = s8WMainTime;

			RS_S8 u8ServiceID[32] = {0};
			const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
			GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
			if(pstKeyParam->ServiceID[0] == '\0')
			{
				rs_memcpy_s(u8ServiceID, sizeof(u8ServiceID), "000000", sizeof("000000"));
			}
			else
			{
				rs_memcpy_s(u8ServiceID, sizeof(u8ServiceID), pstKeyParam->ServiceID, sizeof(pstKeyParam->ServiceID));
			}
            B.sys.info.deviceId = u8ServiceID;

			RS_S8 u8DevName[32] = {0};
			rs_memcpy_s(u8DevName, sizeof(u8DevName), pstKeyParam->DeviceName, sizeof(pstKeyParam->DeviceName));
			B.sys.info.deviceName = strlen(u8DevName) != 0 ? u8DevName : "NULL";

			RS_S8 u8DevType[32] = {0};
			rs_memcpy_s(u8DevType, sizeof(u8DevType), pstKeyParam->DeviceType, sizeof(pstKeyParam->DeviceType));
			B.sys.info.deviceType = strlen(u8DevType) != 0 ? u8DevType : "NULL";

        	RS_S8 u8HWVer[32] = {0};
			if(strlen(pstKeyParam->MainBoard ) != 0 && strstr(pstKeyParam->MainBoard,"RS-") != NULL)
			{
				rs_strcpy_s(u8HWVer, sizeof(u8HWVer), pstKeyParam->MainBoard + 3);
			}
			else
			{
				rs_memcpy_s(u8HWVer, sizeof(u8HWVer), pstKeyParam->MainBoard, sizeof(pstKeyParam->MainBoard));
			}
			B.sys.info.hwVersion = strlen(u8HWVer) != 0 ? u8HWVer : "NULL";

			RS_S8 u8SWVer[32] = {0};
			rs_memcpy_s(u8SWVer, sizeof(u8SWVer), pIpcJParmManage().getFuncSwitch()->AppVersion, sizeof(pIpcJParmManage().getFuncSwitch()->AppVersion));
            B.sys.info.swVersion = u8SWVer;

			RS_S8 u8IEVer[32] = {0};
			rs_memcpy_s(u8IEVer, sizeof(u8IEVer), pIpcJParmManage().getFuncSwitch()->IEVersion, sizeof(pIpcJParmManage().getFuncSwitch()->IEVersion));
            B.sys.info.webVersion = u8IEVer;

			const RS_S8 *cps8Flicker[] = {"50Hz", "60Hz", "Disable"};
			RS_S8 s8Flicker[32] {};
			const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
			GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
            rs_sprintf_s(s8Flicker, sizeof(s8Flicker), "%s", \
                cps8Flicker[(pstCamera->FlickerCtrl > 2) ? 2 : pstCamera->FlickerCtrl]);
            B.sys.info.videoFormat = s8Flicker;

#ifdef _SUPPORT_NETWORK_P2PPUSH_
			if (pstSysGenParam->P2PSwitch == 1 || pstSysGenParam->P2PSwitch == 0)
			{
#ifdef _SUPPORT_RSP2P_
				ReadOnlyparam_t stReadOnlyparam;
        		pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
				char iotidstr[128] = {0};
        		rs_strncpy_s(iotidstr, sizeof(iotidstr), (char *)stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId));
        		std::string Transfer = (IsInvalidchar(iotidstr, sizeof(iotidstr)) || strlen(iotidstr) < 10) ? " " : iotidstr;
				if (strlen(iotidstr) > 10 && !IsInvalidchar(iotidstr, sizeof(iotidstr)))
        		{
            		if (pstSysGenParam->P2PSwitch == 1 || pstSysGenParam->P2PSwitch == 0)
            		{
                		B.sys.info.p2pId = Transfer;
            		}
        		}
				else
				{
					const IpcSysJsonPara::P2PParam_t *pst2pParam = NULL;
            		GetStructPtrM(pst2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
					if (P2P_RST_TUTK == MainThread::Instance()->GetP2pType())
            		{
            		    RS_S8 TempP2pUID[32] = {0};
            		    rs_memcpy_s(&TempP2pUID, sizeof(TempP2pUID), pst2pParam->Uid + 3, sizeof(pst2pParam->Uid) - 3);
            		    B.sys.info.p2pId = TempP2pUID;
            		}
            		else
            		{
						std::string transfer = pst2pParam->Uid;
						DEBUG("COME HERE p2p uid: %s", transfer.c_str());
            		    B.sys.info.p2pId = transfer;
            		}
				}	
#endif	
			}
#endif

			B.sys.info.bwTotalBitrate = " ";
            B.sys.info.bwUsedBitrate = " ";
        }
            break;
        default:
        {
            
        }
            break;
	}
}

void SnmpdParamAdapter::myfSet(const int A,const struct pub_common::netSnmp::info & B)
{
	CDEBUG(DBG_COLOR_RED, "Null point    My fSet : !!!");
}


bool SnmpdParamAdapter::InitSnmpd()
{
	DEBUG("OK");
	pub_common::netSnmp::init(myfGet,myfSet);

	sleep(2);
	
	const IpcSysJsonPara::SnmpParam_t* pstSnmpParam = NULL;
	GetStructPtrM(pstSnmpParam, IpcSysJsonPara::SnmpParam_t, IpcSysJsonPara::TYPE_NETWORK_SNMP);
	Snmpdconfig(pstSnmpParam);
	
	return true;
}

RS_VOID SnmpdParamAdapter::Snmpdconfig(const RS_VOID *psnmp)
{
	IpcSysJsonPara::SnmpParam_t *pstSnmpParam = (IpcSysJsonPara::SnmpParam_t *)psnmp;
	struct pub_common::netSnmp::para cfg;
	pub_common::netSnmp::stop();

#ifdef _UI_5_0_
    if(pstSnmpParam->SnmpEnable == 0)
#else
	if(pstSnmpParam->SnmpVersions == 0)
#endif
	{
		CDEBUG(DBG_COLOR_RED, "SNMP is closed!");
		return;
	}
	
	FILE*fpOut = fopen("/tmp/.snmpd.conf", "w");
	if(NULL == fpOut)
	{
		CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
		return;
	}

	fprintf(fpOut, "sysservices		79\n");
    fprintf(fpOut, "sysLocation None\n");
    fprintf(fpOut, "sysContact None\n");
    fprintf(fpOut, "sysName None\n");
    fprintf(fpOut, "sysDescr None\n");
	fprintf(fpOut, "authtrapenable 	1\n");
	fprintf(fpOut, "agentAddress  udp:%d\n", pstSnmpParam->SnmpPort);
   	fprintf(fpOut, "agentuser	root\n");
   	fprintf(fpOut, "agentgroup   root\n");
	fprintf(fpOut, "view	systemonly	included	.1.3.6.1.2.1.1\n");
	fprintf(fpOut, "view	systemonly	included	.1.3.6.1.2.1.25.1\n");
	fprintf(fpOut, "view	systemonly	included	.1.3.6.1.4.1.51159\n");


	if(pstSnmpParam->SnmpVersions == 1)
	{
		fprintf(fpOut, "rocommunity %s	default	-V systemonly\n", pstSnmpParam->readcommunity);
		fprintf(fpOut, "rwcommunity %s	default	-V systemonly\n", pstSnmpParam->writecommunity);
		fprintf(fpOut, "trapsink  %s:%d	public\n", pstSnmpParam->TrapIPAddr, pstSnmpParam->Trapport);
		cfg.version = 0;
        cfg.snmp_port = 161;
        cfg.trap_port = 162;
        cfg.trap_ip = "127.0.0.1";
        cfg.v1v2c.read = "public";
        cfg.v1v2c.write = "private";
	}
	else if(pstSnmpParam->SnmpVersions == 2 )
	{
		fprintf(fpOut, "rocommunity %s	default	-V systemonly\n", pstSnmpParam->readcommunity);
		fprintf(fpOut, "rwcommunity %s	default	-V systemonly\n", pstSnmpParam->writecommunity);
		fprintf(fpOut, "trap2sink  %s:%d public\n", pstSnmpParam->TrapIPAddr, pstSnmpParam->Trapport);
		cfg.version = 1;
        cfg.snmp_port = 161;
        cfg.trap_port = 162;
        cfg.trap_ip = "127.0.0.1";
        cfg.v1v2c.read = "public";
        cfg.v1v2c.write = "private";
	}
	else if(pstSnmpParam->SnmpVersions == 4)
	{
		RS_S8 AuthenticationType[8];
		cfg.version = 2;
        cfg.snmp_port = 161;
        cfg.trap_port = 162;
        cfg.trap_ip = "127.0.0.1";
        cfg.v1v2c.read = "public";
        cfg.v1v2c.write = "private";
		if(pstSnmpParam->SecurityLevel == 0)
		{
			cfg.usmV3.level = 0;
		}
		else if(pstSnmpParam->SecurityLevel == 1)
		{
			cfg.usmV3.level = 1;
		}
		else if(pstSnmpParam->SecurityLevel == 2)
		{
			cfg.usmV3.level = 2;
		}
		else if(pstSnmpParam->SecurityLevel > 2)
		{
			CDEBUG(DBG_COLOR_RED, "SNMP v3 no such SecurityLevel %d!", pstSnmpParam->SecurityLevel);
		}

		switch(pstSnmpParam->Authentication[0].Authentication)          
		{
			case 0:
				rs_strcpy_s(AuthenticationType, sizeof(AuthenticationType), "MD5");
				cfg.usmV3.read.auth.type = "MD5";
				break;
			case 1:
				rs_strcpy_s(AuthenticationType, sizeof(AuthenticationType), "SHA");
				cfg.usmV3.read.auth.type = "SHA";
				break;
			case 2:
				rs_strcpy_s(AuthenticationType, sizeof(AuthenticationType), "SHA-224");
				cfg.usmV3.read.auth.type = "SHA-224";
				break;
			case 3:
				rs_strcpy_s(AuthenticationType, sizeof(AuthenticationType), "SHA-256");
				cfg.usmV3.read.auth.type = "SHA-256";
				break;
			case 4:
				rs_strcpy_s(AuthenticationType, sizeof(AuthenticationType), "SHA-384");
				cfg.usmV3.read.auth.type = "SHA-384";
				break;
			case 5:
				rs_strcpy_s(AuthenticationType, sizeof(AuthenticationType), "SHA-512");
				cfg.usmV3.read.auth.type = "SHA-512";
				break;
			default:
				break;
		}

		RS_S8 AuthenticationType_1[8];
		switch(pstSnmpParam->Authentication[1].Authentication)
		{
			case 0:
				rs_strcpy_s(AuthenticationType_1, sizeof(AuthenticationType_1), "SHA");
				cfg.usmV3.write.auth.type = "MD5";
				break;
			case 1:
				rs_strcpy_s(AuthenticationType_1, sizeof(AuthenticationType_1), "MD5");
				cfg.usmV3.write.auth.type = "SHA";
				break;
			case 2:
				rs_strcpy_s(AuthenticationType_1, sizeof(AuthenticationType_1), "SHA-224");
				cfg.usmV3.write.auth.type = "SHA-224";
				break;
			case 3:
				rs_strcpy_s(AuthenticationType_1, sizeof(AuthenticationType_1), "SHA-256");
				cfg.usmV3.write.auth.type = "SHA-256";
				break;
			case 4:
				rs_strcpy_s(AuthenticationType_1, sizeof(AuthenticationType_1), "SHA-384");
				cfg.usmV3.write.auth.type = "SHA-384";
				break;
			case 5:
				rs_strcpy_s(AuthenticationType_1, sizeof(AuthenticationType_1), "SHA-512");
				cfg.usmV3.write.auth.type = "SHA-512";
				break;
			default:
				break;
		}

		
		fprintf(fpOut, "createUser %s  %s \"%s\" DES \"%s\"  \n", pstSnmpParam->Authentication[0].Username,\
															AuthenticationType,\
															pstSnmpParam->Authentication[0].AuthenticationPassword,\
															pstSnmpParam->Authentication[0].EncryptedPassword);
		/*if(pstSnmpParam->Authentication[0].EncryptedType == 0)
		{
			cfg.usmV3.read.enpt.type = "DES";
		}
		else if(pstSnmpParam->Authentication[0].EncryptedType == 1)
		{
			cfg.usmV3.read.enpt.type = "AES";
		}
		else if(pstSnmpParam->Authentication[0].EncryptedType == 2)
		{
			cfg.usmV3.read.enpt.type = "AES128";
		}*/
		cfg.usmV3.read.enpt.type = "DES";
		cfg.usmV3.read.username = pstSnmpParam->Authentication[0].Username;
		cfg.usmV3.read.auth.password = pstSnmpParam->Authentication[0].AuthenticationPassword;
		cfg.usmV3.read.enpt.password = pstSnmpParam->Authentication[0].EncryptedPassword;
		fprintf(fpOut, "createUser %s  %s \"%s\" DES \"%s\"  \n", pstSnmpParam->Authentication[1].Username,\
															AuthenticationType_1,\
															pstSnmpParam->Authentication[1].AuthenticationPassword,\
															pstSnmpParam->Authentication[1].EncryptedPassword);

		/*if(pstSnmpParam->Authentication[1].EncryptedType == 0)
		{
			cfg.usmV3.write.enpt.type = "DES";
		}
		else if(pstSnmpParam->Authentication[1].EncryptedType == 1)
		{
			cfg.usmV3.write.enpt.type = "AES";
		}
		else if(pstSnmpParam->Authentication[1].EncryptedType == 2)
		{
			cfg.usmV3.write.enpt.type = "AES128";
		}*/	
		cfg.usmV3.write.enpt.type = "DES";
		cfg.usmV3.write.username = pstSnmpParam->Authentication[1].Username;
		cfg.usmV3.write.auth.password = pstSnmpParam->Authentication[1].AuthenticationPassword;
		cfg.usmV3.write.enpt.password = pstSnmpParam->Authentication[1].EncryptedPassword;
		fprintf(fpOut, "rouser	%s	priv	-V systemonly\n", pstSnmpParam->Authentication[0].Username);
		fprintf(fpOut, "rwuser	%s	priv	-V systemonly\n", pstSnmpParam->Authentication[1].Username);
		fprintf(fpOut, "informsink  %s:%d public\n", pstSnmpParam->TrapIPAddr, pstSnmpParam->Trapport);	
		cfg.trap_ip = pstSnmpParam->TrapIPAddr;
		cfg.trap_port = pstSnmpParam->Trapport;	
	}
	else if(pstSnmpParam->SnmpVersions > 4 || pstSnmpParam->SnmpVersions == 3)
	{
		CDEBUG(DBG_COLOR_RED, "SNMP no such version %d!", pstSnmpParam->SnmpVersions);
		Cmder::system("killall -9 snmpd");
		fclose(fpOut);
		return;
	}
	
	fclose(fpOut);

	pub_common::netSnmp::start(cfg);
	DEBUG("SNMP open with version %d!", pstSnmpParam->SnmpVersions);
}
