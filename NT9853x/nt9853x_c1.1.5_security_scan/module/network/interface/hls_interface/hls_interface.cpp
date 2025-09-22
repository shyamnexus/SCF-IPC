#include "mainthread.h"
#include "commondebug.h"
#include "commondef.h"
#include "commontype.h"

namespace hl
{
	namespace http_server_custom
	{
		namespace hls
		{

			void notify(unsigned int channel, unsigned int stream_type, bool is_open)
			{
				DEBUG("channel:%d, stream_type:%d,is_open:%d\n", channel,
						stream_type,is_open);
				MainThread* pMainThread = MainThread::Instance();
				if (channel >= MAX_CHN_NUM)
				{
					return;
				}
				
				IpcSysJsonPara::MainStreamParam_t stMainStreamParam;
				IpcSysJsonPara::SubStreamParam_t stSubStreamParam;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
	
				const IpcSysJsonPara::MainStreamParam_t* pMainStreamParam = NULL;
				GetStructPtrM(pMainStreamParam, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);									
				const IpcSysJsonPara::SubStreamParam_t* pSubStreamParam = NULL;
				GetStructPtrM(pSubStreamParam, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);

				if(0 == stream_type)
				{		
					if(is_open)
					{
						if(CHK_BIT(pMainThread->m_HlsChnMainStatus, channel))
						{
							return;
						}
						pMainThread->HlsStopAllMediaPreview();
						pMainThread->m_bHlsStreamLink = RS_TRUE;
						
						SET_BIT(pMainThread->m_HlsChnMainStatus, channel);
						pMainThread->m_HlsMainEncTypeBackup[channel] = pMainStreamParam->VideoType;
					}
					else
					{
						if (!CHK_BIT(pMainThread->m_HlsChnMainStatus, channel))
						{
							return;
						}
						CLR_BIT(pMainThread->m_HlsChnMainStatus, channel);
						pMainThread->m_bHlsStreamLink = RS_FALSE;
					}
				}
				else if(1 == stream_type)
				{
					if(is_open)
					{
						if (CHK_BIT(pMainThread->m_HlsChnStatus, channel))
						{
							return;
						}
						SET_BIT(pMainThread->m_HlsChnStatus, channel);
						pMainThread->HlsStopAllMediaPreview();
						pMainThread->m_bHlsStreamLink = RS_TRUE;			
						pMainThread->m_HlsEncTypeBackup[channel] = pSubStreamParam->VideoType;
					}
					else
					{
						if (!CHK_BIT(pMainThread->m_HlsChnStatus, channel))
						{
							return;
						}
						CLR_BIT(pMainThread->m_HlsChnStatus, channel);
						pMainThread->m_bHlsStreamLink = RS_FALSE;
					}
				}

				for(RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++) 
				{	// just to keep the hls channel's media config
					if(CHK_BIT(pMainThread->m_HlsChnMainStatus, chn))
					{
						switch(pMainStreamParam->VideoType) 
						{
							case 1:
								stMainStreamParam.VideoType = 0;
								break;
							case 4:
								stMainStreamParam.VideoType = 3;
								break;
							default:
								break;
					   }
					}

					if(CHK_BIT(pMainThread->m_HlsChnStatus, chn))
					{
						switch(pSubStreamParam->VideoType) 
						{
							case 1:
								stSubStreamParam.VideoType	= 0;
								break;
							case 4:
								stSubStreamParam.VideoType	= 3;
								break;
							default:
								break;
					   }
					}

				}
					
				if (channel < MAX_CHN_NUM) 
				{
					DEBUG("channel:%d, encode:%d-%d.\n", channel,  pMainStreamParam->VideoType, pSubStreamParam->VideoType);
				}

				return;
			}
			
			unsigned int get_channel(const unsigned char* channel, bool& has_channel)
			{
				MainThread* pMainThread = MainThread::Instance();
				has_channel = true;				
				return 1;				
				
				if(strlen((const char*)channel) > 63)
				{
					return 0;
				}
				unsigned char	chn = 0;
				char channelconvert[64] = {0};
				char ChnNameconvert[64] = {0};
				int i, j;
				IpcSysJsonPara::OSDParam_t OsdPram[MAX_CHN_NUM][MAX_OSD_NUM];	
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram);
				for(i = 0, j = 0; j < 64; j++)
				{
					if(channel[j] == ' ')
						continue;
					channelconvert[i] = toupper(channel[j]);
					i++;
				}
				char nameString[8] = {0};
				for( chn = 0; chn < MAX_CHN_NUM; chn++)
				{
					rs_sprintf_s(nameString, sizeof(nameString), "CH%d", chn + 1);
					has_channel = true;
					
					if(!strcmp(nameString, channelconvert))
					{
						return chn + 1;
					}
				}
				
				for( chn = 0; chn < MAX_CHN_NUM; chn++)
				{
					rs_memset_s(ChnNameconvert, 64, 0, 64);

					if(strlen(OsdPram[chn][OSD_CHN_NAME].Content) == 0)
						continue;
			
					rs_memcpy_s(ChnNameconvert, sizeof(ChnNameconvert), OsdPram[chn][OSD_CHN_NAME].Content, sizeof(ChnNameconvert));
					has_channel = true;	
						
					if(!strcmp(ChnNameconvert, channelconvert))
					{						
						return chn + 1;
					}
				}
				
				return 0;
			}
			
			bool stream_has_audio(unsigned int channel, unsigned int stram_type)
			{
				const IpcSysJsonPara::MainStreamParam_t* pMainStreamParam = NULL;
				GetStructPtrM(pMainStreamParam, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);									
				const IpcSysJsonPara::SubStreamParam_t* pSubStreamParam = NULL;
				GetStructPtrM(pSubStreamParam, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
				RS_U8 taudioSwitch = 0;
				
				if ((RS_U8)channel >= MAX_CHN_NUM && (RS_S32)channel < 1)
				{
					return false;
				}				

				if(0 == stram_type)
				{
					taudioSwitch = pMainStreamParam->AudioSwitch;
				}
				else if(1 == stram_type) 
				{
					taudioSwitch = pSubStreamParam->AudioSwitch;
				}

				if(taudioSwitch)	return true;
				
				return false;
			}
			
			bool continue_hls_server()
			{
				return true;
			}
		}
	}
}
