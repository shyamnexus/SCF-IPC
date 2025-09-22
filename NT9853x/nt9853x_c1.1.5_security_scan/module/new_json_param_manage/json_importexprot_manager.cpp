#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_UPGRADE_ENCRYPTION_)
	#include "ciphermanage.h"
#endif
#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
#include "json_config_store.h"
#ifdef __cplusplus
extern "C" {
#endif
    extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
    extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
#ifdef __cplusplus
}
#endif
#endif
#include "json_param_manage.h"
#include "flashmanage.h"
#include "rs_securec.h"
#include "commonfunc.h"
#include "systimemanage.h"
#include "internal_log_manage.h"
#if defined(_NEED_CONVERT_STRUCT_PARAM_)
#include "paramconvert.h"
#include <rsparammanage.h>
#endif
#include "mainthread.h"
#include <hl/crypto/pwd.h>
using namespace ipccommon;

namespace IpcSysJsonPara
{
    void IpcJParmManage::_getParameterfromBakeup(unsigned int jtype, void *param, int opertype)
    {
        if(jtype == TYPE_KEY)
        {
            rs_memcpy_s(param, sizeof(KeyParam_t), &IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam, sizeof(KeyParam_t));
            return;
        }
            
        unsigned int areaId;
        bool getAreaEnum = _getJAreaParamEnum(jtype, areaId);
        if(!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                        IpcJParmManage::Instance().GetParmStructName(jtype).c_str());
            return;
        }

        auto it_area = _import_pmAreaMap.find(areaId);
        if(it_area!=_import_pmAreaMap.end())
        {
            JsonParamArea *pjsonArea = it_area->second;
            if(pjsonArea != NULL)
            {
                pjsonArea->GetBaseParamStructData(jtype, param, opertype);
            }
        }
    }

    void IpcJParmManage::_setParametertoBakeup(unsigned int jtype, void *param, unsigned char indexbit)
    {
        if(jtype == TYPE_KEY)
        {
            if(NULL != param)
            {
                rs_memcpy_s(&IpcJParmManage::Instance().m_pIpcDeviceParam->KeyParam, sizeof(KeyParam_t), param, sizeof(KeyParam_t));
            } 
            return;
        }

        unsigned int areaId;
        bool getAreaEnum = _getJAreaParamEnum(jtype, areaId);
        if(!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s) called failure!!!",
                        IpcJParmManage::Instance().GetParmStructName(jtype).c_str());
            return;
        }
        
        auto it_area = _import_pmAreaMap.find(areaId);
        if(it_area != _import_pmAreaMap.end())
        {
            JsonParamArea *pjsonArea = it_area->second;
            if(pjsonArea != NULL)
            {
                pjsonArea->SetBaseParamStructData(jtype, param, indexbit);
                
                std::string areaName,jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonArea->StrucData2StrJson(areaName, jsonParm);
                pjsonArea->SetStringJsonParam(jsonParm);
            }
        }
    }

    void IpcJParmManage::GetParameterfromBakeup(unsigned int jtype, void *param, int opertype)
    {
        pthread_rwlock_rdlock(&m_backuparaLock);
        _getParameterfromBakeup(jtype, param, opertype);
        pthread_rwlock_unlock(&m_backuparaLock);
    }

    void IpcJParmManage::SetParametertoBakeup(unsigned int jtype, void *param)
    {
        pthread_rwlock_wrlock(&m_backuparaLock);
        _setParametertoBakeup(jtype, param);
        pthread_rwlock_unlock(&m_backuparaLock);
    }

    void IpcJParmManage::DefaultParameteratBakeup(unsigned int jtype)
    {
        pthread_rwlock_wrlock(&m_backuparaLock);
        /*
        
        if(jtype == TYPE_VoiceAlarm_PARAM)
        {
            jsonDefaultVoiceAlarm();
            pthread_rwlock_unlock(&m_backuparaLock);
            return;
        }
        */
        
        unsigned int areaId;
        bool getAreaEnum = _getJAreaParamEnum(jtype, areaId);
        if(!getAreaEnum)
        {
            DEBUG("Parsedata2struct (%s)%u called failure!!!",
                        IpcJParmManage::Instance().GetParmStructName(jtype).c_str(),jtype);
            pthread_rwlock_unlock(&m_backuparaLock);
            return;
        }

        auto it_area = _import_pmAreaMap.find(areaId);
        if(it_area!=_import_pmAreaMap.end())
        {
            JsonParamArea *pjsonArea = it_area->second;
            if(pjsonArea != NULL)
            {
                pjsonArea->DefaultBaseParamStructData(jtype);
                
                std::string areaName,jsonParm;
                _getParmAreaKeyName(areaId, areaName);
                pjsonArea->StrucData2StrJson(areaName, jsonParm);
                pjsonArea->SetStringJsonParam(jsonParm);
            }
        }
        pthread_rwlock_unlock(&m_backuparaLock);
    }

    bool IpcJParmManage::GenerateHeadandComprAreaParamsbyBackup(SGVector<char> &allParam, Compress_info_t* info)
    {
        unsigned int i = 0, uAllOffset = 0,uDescoffset = 0;
        unsigned int allsize = 0;
        unsigned long uLHeadOffsetLen = 0;
        RS_ULONG uLBlockSize = GetParamBlockSize(FLASH_PARAM_ALL);
         
        JsonBlockHead_t BlockHead{};
        BlockHead.jsonMagic = JSON_MAGIC;
        BlockHead.preBlkDescSize = sizeof(JsonBlockDescInfo_t);	
        BlockHead.jsonBlocks = _import_pmAreaMap.size() + _import_schedPmareaMap.size();

        uLHeadOffsetLen = sizeof(JsonBlockHead_t) + BlockHead.jsonBlocks * BlockHead.preBlkDescSize;
        uDescoffset += uLHeadOffsetLen;
        allsize = uLHeadOffsetLen;

         
        JsonBlockDescInfo_t *BlockDescInfos = new JsonBlockDescInfo_t[BlockHead.jsonBlocks];
        memset(BlockDescInfos, 0, sizeof(JsonBlockDescInfo_t) * BlockHead.jsonBlocks);
        IpcJParmAreaMap::iterator desc_iter = _import_pmAreaMap.begin();
        for(;desc_iter != _import_pmAreaMap.end() ;desc_iter++)
        {
            JsonParamArea *pjsonArea = desc_iter->second;
            if(pjsonArea != NULL && pjsonArea->GetSaveJParmStrBuf() != NULL)
            {
                BlockDescInfos[i].jBlkMagic = JSON_BLK_MAGIC;
                BlockDescInfos[i].comprSize = pjsonArea->GetSaveJParmStrBuf()->GetCompLen();
                BlockDescInfos[i].uncomprSize = pjsonArea->GetSaveJParmStrBuf()->GetOrgLen();
                BlockDescInfos[i].jParmAreaID = pjsonArea->GetCurrentAreaId();
                uDescoffset += BlockDescInfos[i].comprSize;
                allsize += BlockDescInfos[i].uncomprSize;
                i++;
            }
        }
        
        /******Schedule*******/
        IpcJScheduleParmAreaMap::iterator schdesc_iter = _import_schedPmareaMap.begin();
        for(;schdesc_iter != _import_schedPmareaMap.end() ;schdesc_iter++)
        {
            JsonScheduleParamArea *pjsonSchArea = schdesc_iter->second;
            if(pjsonSchArea != NULL && pjsonSchArea->GetSaveJParmStrBuf() != NULL)
            {
                BlockDescInfos[i].jBlkMagic = JSON_BLK_MAGIC;
                BlockDescInfos[i].comprSize = pjsonSchArea->GetSaveJParmStrBuf()->GetCompLen();
                BlockDescInfos[i].uncomprSize = pjsonSchArea->GetSaveJParmStrBuf()->GetOrgLen();
                BlockDescInfos[i].jParmAreaID = pjsonSchArea->GetCurrentAreaId();
                uDescoffset += BlockDescInfos[i].comprSize;
                allsize += BlockDescInfos[i].uncomprSize;
                i++;
            }
        }

        allParam.resize(uDescoffset);
        rs_memcpy_s(allParam.data(), sizeof(JsonBlockHead_t), &BlockHead, sizeof(JsonBlockHead_t));
        
        uAllOffset += sizeof(JsonBlockHead_t);
        for(int j = 0; j < BlockHead.jsonBlocks; j++)
        {
            rs_memcpy_s(allParam.data() + uAllOffset, sizeof(JsonBlockDescInfo_t), &BlockDescInfos[j], sizeof(JsonBlockDescInfo_t));
            uAllOffset += sizeof(JsonBlockDescInfo_t);
        }

         
        IpcJParmAreaMap::iterator iter = _import_pmAreaMap.begin();
        for(;iter != _import_pmAreaMap.end() ;iter++)
        {
            JsonParamArea *pjsonArea = iter->second;
            if(pjsonArea != NULL && pjsonArea->GetSaveJParmStrBuf() != NULL)
            {
                rs_memcpy_s(allParam.data() + uAllOffset, pjsonArea->GetSaveJParmStrBuf()->GetCompLen(), pjsonArea->GetSaveJParmStrBuf()->GetBufPtr(), pjsonArea->GetSaveJParmStrBuf()->GetCompLen());
                uAllOffset += pjsonArea->GetSaveJParmStrBuf()->GetCompLen();
            }
        }
        
        /******Schedule*******/
        IpcJScheduleParmAreaMap::iterator schIter = _import_schedPmareaMap.begin();
        for(;schIter != _import_schedPmareaMap.end() ;schIter++)
        {
            JsonScheduleParamArea *pjsonSchArea = schIter->second;
            if(pjsonSchArea != NULL && pjsonSchArea->GetSaveJParmStrBuf() != NULL)
            {
                rs_memcpy_s(allParam.data() + uAllOffset, pjsonSchArea->GetSaveJParmStrBuf()->GetCompLen(), pjsonSchArea->GetSaveJParmStrBuf()->GetBufPtr(), pjsonSchArea->GetSaveJParmStrBuf()->GetCompLen());
                uAllOffset += pjsonSchArea->GetSaveJParmStrBuf()->GetCompLen();
            }
        }

        if(info != NULL)
        {
            info->comprSize = uDescoffset;
            info->uncomprSize = allsize;
        }
        
        delete[] BlockDescInfos;
        return true;
    }

    /*************************** Json Param**************************************/
    /*	------------------------------------------------------------------	*/
    /*			JsonBlockHead_t | n*JsonBlockDescInfo_t | JsonAreaParam	*n	*/
    /*	------------------------------------------------------------------	*/
    /************************************************************************/
    bool IpcJParmManage::DecompressParamadLoad(const SGVector<char> &JsParam)
    {
        DEBUG("OK JsParam.data(%p), JsParam.size(%lu)", JsParam.data(), JsParam.size());
        
        RS_ULONG uL_JsonPmoffset = 0, uL_readpos = 0;
        unsigned int areaNum = 0;
        const char* pjsonpm = JsParam.data();

         
        JsonBlockHead_t BlockHead{};
        rs_memset_s(&BlockHead, sizeof(JsonBlockHead_t), 0, sizeof(JsonBlockHead_t));
        rs_memcpy_s(&BlockHead, sizeof(JsonBlockHead_t), JsParam.data(), sizeof(JsonBlockHead_t));

        if(BlockHead.jsonMagic != JSON_MAGIC)
        {
            DEBUG("prase error<%d>!!!!!!!!!!", BlockHead.jsonMagic );
            return false;
        }

        //BlockHead.preBlkDescSize = sizeof(JsonBlockDescInfo_t);	
        areaNum = BlockHead.jsonBlocks;
        if(BlockHead.preBlkDescSize != sizeof(JsonBlockDescInfo_t))
        {
            DEBUG("areaNum error[<%d>:<%d>]!!!!!!!!!!", BlockHead.preBlkDescSize, sizeof(JsonBlockDescInfo_t) );
            return false;
        }

         
        JsonBlockDescInfo_t *BlockDescInfos = new JsonBlockDescInfo_t[BlockHead.jsonBlocks];
        rs_memset_s(BlockDescInfos, sizeof(JsonBlockDescInfo_t) * BlockHead.jsonBlocks, 0, sizeof(JsonBlockDescInfo_t) * BlockHead.jsonBlocks);
        rs_memcpy_s(BlockDescInfos, sizeof(JsonBlockDescInfo_t) * BlockHead.jsonBlocks, pjsonpm + sizeof(JsonBlockHead_t), sizeof(JsonBlockDescInfo_t) * BlockHead.jsonBlocks);

        uL_JsonPmoffset = sizeof(JsonBlockHead_t) + sizeof(JsonBlockDescInfo_t) * BlockHead.jsonBlocks;
        uL_readpos = uL_JsonPmoffset; 
        SGVector<char> josn_param{};
        
        for(auto i = 0; i < areaNum ; i++)
        {
            if(BlockDescInfos[i].comprSize < 1 || BlockDescInfos[i].jBlkMagic != JSON_BLK_MAGIC)
            {
                DEBUG("\033[1m\033[44;33m  BlockDescInfos[i].comprSize less than 1 \033[0m\n");
                break;
            }
            
            josn_param.resize(BlockDescInfos[i].comprSize);
            
            rs_memcpy_s(josn_param.data(), BlockDescInfos[i].comprSize, pjsonpm + uL_readpos, BlockDescInfos[i].comprSize);
            uL_readpos += BlockDescInfos[i].comprSize;	
            char* c_ucString = new char[BlockDescInfos[i].uncomprSize+1];
            rs_memset_s(c_ucString, BlockDescInfos[i].uncomprSize + 1, 0, BlockDescInfos[i].uncomprSize + 1);
            if(uncompress((unsigned char*)c_ucString, (unsigned long*)&BlockDescInfos[i].uncomprSize, (unsigned char*)josn_param.data(), josn_param.size()))
            {
                DEBUG("unconpress error:<%d>, size[%lu]", BlockDescInfos[i].jParmAreaID, BlockDescInfos[i].comprSize);
                delete[] BlockDescInfos;
                return false;
            }

            auto it_pmarea = _import_pmAreaMap.find(BlockDescInfos[i].jParmAreaID);
            if(it_pmarea != _import_pmAreaMap.end())
            {
                JsonParamArea* pjsonArea = it_pmarea->second;
                pjsonArea->SetStringJsonParam((unsigned char *)c_ucString, BlockDescInfos[i].uncomprSize);
                pjsonArea->LoadJsonParm2Struct(c_ucString);
            }
            else	
            {
                auto it_scharea = _import_schedPmareaMap.find(BlockDescInfos[i].jParmAreaID);
                if(it_scharea != _import_schedPmareaMap.end())
                {
                    JsonScheduleParamArea *pjsonSchArea = it_scharea->second;
                    pjsonSchArea->SetStringJsonParam((unsigned char *)c_ucString, BlockDescInfos[i].uncomprSize);
                    pjsonSchArea->LoadJsonParm2Struct(c_ucString);
                }
                else
                {
                    DEBUG("\033[1m\033[43;33m error!!!!!!! \033[0m\n");
                }
            }

            free(c_ucString);
            josn_param.clear();
        }

        delete[] BlockDescInfos;
        return true;
    }

    bool IpcJParmManage::writeBackeparamToFlash(HandleFlashType_E writeType, void (*cb)(bool))
    {
        CDEBUG(DBG_COLOR_YELLOW, "writeBackeparamToFlash !!!!");

        DateTime_t stDateTime = SysTimeManage::GetSysTime();

        
        if (VALID_YEAR(stDateTime.year - 2000) && VALID_MONTH(stDateTime.month) && VALID_DAY(stDateTime.day) &&
            VALID_HOUR(stDateTime.hour) && VALID_MINUTE(stDateTime.minute) && VALID_SECOND(stDateTime.second))
        {
            IpcSysJsonPara::SysGeneralParam_t stSysParamBK = {0};
            pIpcJParmManage().GetParameterfromBakeup(IpcSysJsonPara::TYPE_SYSTEM_GENERAL, &stSysParamBK);
            stSysParamBK.SystemDateTime[0] = stDateTime.year - 2000;
            stSysParamBK.SystemDateTime[1] = stDateTime.month;
            stSysParamBK.SystemDateTime[2] = stDateTime.day;
            stSysParamBK.SystemDateTime[3] = stDateTime.hour;
            stSysParamBK.SystemDateTime[4] = stDateTime.minute;
            stSysParamBK.SystemDateTime[5] = stDateTime.second;
            pIpcJParmManage().SetParametertoBakeup(TYPE_SYSTEM_GENERAL, &stSysParamBK);

            CDEBUG(DBG_COLOR_BLUE, "Save date time [20%02d-%02d-%02d %02d:%02d:%02d]",
                    stSysParamBK.SystemDateTime[0], stSysParamBK.SystemDateTime[1], stSysParamBK.SystemDateTime[2],
                    stSysParamBK.SystemDateTime[3], stSysParamBK.SystemDateTime[4], stSysParamBK.SystemDateTime[5]);
        }

        std::string ori_json_param{};
        if (FLASH_PARAM_NORMAL == writeType || FLASH_PARAM_BACKUP == writeType || FLASH_PARAM_ALL == writeType)
        {
            InternalLogManage::instance().AddFlashWriteCnt();
            SGVector<char> write_param{};
            SyncKeyParam(IpcJParmManage::Instance().m_pIpcDeviceParam);
            pthread_rwlock_rdlock(&m_backuparaLock);
            GenerateHeadandComprAreaParamsbyBackup(write_param);
            pthread_rwlock_unlock(&m_backuparaLock);
            json_config_store::async_write(write_param.data(), write_param.size(), cb); 
            json_config_store::async_write(write_param.data(), write_param.size(), cb); 
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "write flash Type failed !!");
        }

        return true;
    }

    void IpcJParmManage::coverNetworkGeneral()
    {
        IpcSysJsonPara::NetGeneralParam_t stNetGenBK = {0};
        pIpcJParmManage().GetParameterfromBakeup(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &stNetGenBK);
        IpcSysJsonPara::RtspParam_t stRtspParamBK = {0};
        pIpcJParmManage().GetParameterfromBakeup(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspParamBK);
        IpcSysJsonPara::HttpsParam_t stHttpsParamBK = {0};
        pIpcJParmManage().GetParameterfromBakeup(IpcSysJsonPara::TYPE_NETWORK_HTTPS, &stHttpsParamBK);
        IpcSysJsonPara::MulticastParam_t pMulticastParamBK = {0};
        pIpcJParmManage().GetParameterfromBakeup(IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &pMulticastParamBK);

        IpcSysJsonPara::NetGeneralParam_t pNetGen = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL,pNetGen);
        IpcSysJsonPara::Ipv6setting_t stIPv6Info{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, stIPv6Info);
        IpcSysJsonPara::RtspParam_t stRtspParam = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam);
        IpcSysJsonPara::HttpsParam_t stHttpsParam = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam);
        IpcSysJsonPara::MulticastParam_t pMulticastParam = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, pMulticastParam);

         rs_memcpy_s(stNetGenBK.IPAddr, sizeof(stNetGenBK.IPAddr), pNetGen.IPAddr, sizeof(pNetGen.IPAddr));
        rs_memcpy_s(stNetGenBK.Netmask, sizeof(stNetGenBK.Netmask), pNetGen.Netmask, sizeof(pNetGen.Netmask));
        rs_memcpy_s(stNetGenBK.Gateway, sizeof(stNetGenBK.Gateway), pNetGen.Gateway, sizeof(pNetGen.Gateway));
        rs_memcpy_s(stNetGenBK.Dns1, sizeof(stNetGenBK.Dns1), pNetGen.Dns1, sizeof(pNetGen.Dns1));
        rs_memcpy_s(stNetGenBK.Dns2, sizeof(stNetGenBK.Dns2), pNetGen.Dns2, sizeof(pNetGen.Dns2));
        CLR_BIT_BYTE(&stNetGenBK.NetworkMode, STATIC);
        CLR_BIT_BYTE(&stNetGenBK.NetworkMode, DHCP);
        CLR_BIT_BYTE(&stNetGenBK.NetworkMode, DHCPV6);
        CLR_BIT_BYTE(&stNetGenBK.NetworkMode, WIFI);
        if(CHK_BIT_BYTE(&pNetGen.NetworkMode, STATIC))
        {
            SET_BIT_BYTE(&stNetGenBK.NetworkMode, STATIC);
        }
        if(CHK_BIT_BYTE(&pNetGen.NetworkMode, DHCP))
        {
            SET_BIT_BYTE(&stNetGenBK.NetworkMode, DHCP);
        }
        if(CHK_BIT_BYTE(&pNetGen.NetworkMode, DHCPV6))
        {
            SET_BIT_BYTE(&stNetGenBK.NetworkMode, DHCPV6);
        }
        if(CHK_BIT_BYTE(&pNetGen.NetworkMode, WIFI))
        {
            SET_BIT_BYTE(&stNetGenBK.NetworkMode, WIFI);
        }
	    stNetGenBK.ClientPort = pNetGen.ClientPort;        
	    stNetGenBK.WebPort = pNetGen.WebPort;           
        stRtspParamBK.RtspPort = stRtspParam.RtspPort;
        stHttpsParamBK.HttpsPort = stHttpsParam.HttpsPort;
        stNetGenBK.u16WebPortEx = pNetGen.u16WebPortEx;
        stNetGenBK.u16httpsPortEx = pNetGen.u16httpsPortEx;
        stNetGenBK.u16RtspPortEx = pNetGen.u16RtspPortEx;
        stNetGenBK.u16ClientPortEx = pNetGen.u16ClientPortEx;
        stNetGenBK.u8UPnPAuto = pNetGen.u8UPnPAuto;
        rs_memcpy_s(stNetGenBK.NewUseUPNP, sizeof(stNetGenBK.NewUseUPNP), pNetGen.NewUseUPNP, sizeof(pNetGen.NewUseUPNP));
        rs_memcpy_s(stNetGenBK.NewUPnPAuto, sizeof(stNetGenBK.NewUPnPAuto), pNetGen.NewUPnPAuto, sizeof(pNetGen.NewUPnPAuto));
        pMulticastParamBK.MainMulticastPort = pMulticastParam.MainMulticastPort;

        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &stNetGenBK);
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspParamBK);
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_NETWORK_HTTPS, &stHttpsParamBK);
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &pMulticastParamBK);
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_NETWORK_IPV6, &stIPv6Info);
    }

    void IpcJParmManage::coverP2Pinfo()
    {
        IpcSysJsonPara::P2PParam_t pP2PPara = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, pP2PPara);
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_NETWORK_P2P, &pP2PPara);
    }

    void IpcJParmManage::coverNasInfo()
    {
        IpcSysJsonPara::NASDeviceInfo_t pNASDevInfo = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, pNASDevInfo);
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_NAS_DEVICE, &pNASDevInfo);
    }

    void IpcJParmManage::coverConsumerInfo()
    {
        IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, &stConsumerInfo);
        
        ReadOnlyparam_t stReadOnlyparam;
        if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) != RS_TRUE)
        {
            CDEBUG(DBG_COLOR_RED, "readonly_param()->ReadBackupParam error");
        }
        if (strlen(stReadOnlyparam.CloudId) == 0)                 
        {
            IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfoBp{};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfoBp);

            
            pIpcJParmManage().DefaultParameteratBakeup(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

            IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfoBK{};
            pIpcJParmManage().GetParameterfromBakeup(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, &stConsumerInfoBK);
            stConsumerInfoBK.cloud_switch = 0;
            stConsumerInfoBK.privacy_clause_switch = 0;
            rs_memset_s(stConsumerInfoBK.country_code, sizeof(stConsumerInfoBK.country_code), 0, sizeof(stConsumerInfoBK.country_code));
            
            pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, &stConsumerInfoBK);
        }
    }
    void IpcJParmManage::coverSirenInfo()
    {
        IpcSysJsonPara::FloodLightParam_t stSirenBK[MAX_CHN_NUM] = {0};
        pIpcJParmManage().GetParameterfromBakeup(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &stSirenBK);
        IpcSysJsonPara::VolumeParam_t stVloumeBK = {0};
        pIpcJParmManage().GetParameterfromBakeup(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVloumeBK);

        IpcSysJsonPara::FloodLightParam_t pSiren[MAX_CHN_NUM] = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM,pSiren);
        IpcSysJsonPara::VolumeParam_t pVloume = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME,pVloume);

        stVloumeBK.SirenVolume = pVloume.SirenVolume;
        for( RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        { 
            stSirenBK[i].SirenSwitch = pSiren[i].SirenSwitch;
            stSirenBK[i].SirenTime = pSiren[i].SirenTime;
            stSirenBK[i].SirenType = pSiren[i].SirenType;           
		}
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &stSirenBK);
        pIpcJParmManage().SetParametertoBakeup(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVloumeBK);
    }

    void IpcJParmManage::_storeParamsInBackup()
    {    
        coverNetworkGeneral();
        coverP2Pinfo();
        coverNasInfo();
        coverConsumerInfo();
        coverSirenInfo();
    }

     
    /************************************************************************/
    /*	------------------------------------------------------------------	*/
    /*				Export_Head|KeyParam|NormalJsParam						*/
    /*	------------------------------------------------------------------	*/
    /************************************************************************/
    RS_S32 IpcJParmManage::ExportParameter(RS_S8* pExportParam, bool cipflag, char* pwd, RS_S32 pwdlen)
    {
        if(!pExportParam)
        {
            DEBUG("pImportParam error");
            return RS_FALSE;
        }
        SGVector<char> export_param{};
        SGVector<char> export_head_param{};
        #ifdef _SUPPOR_CERTIFICATIONS_
        char *outputBuf = NULL;
        #endif
        if(cipflag)
        {
            export_head_param.resize(sizeof(ImpExpParaHead_t));
            ImpExpParaHead_t *pstParam = (ImpExpParaHead_t *)export_head_param.data(); 
            rs_memset_s(pstParam->ParaGcmTag, sizeof(pstParam->ParaGcmTag), 0, sizeof(pstParam->ParaGcmTag));
            rs_memset_s(pstParam->ParaGcmSalt, sizeof(pstParam->ParaGcmSalt), 0, sizeof(pstParam->ParaGcmSalt));
            pstParam->ParamVersion = KeyParamVerNo;
            rs_memcpy_s(pstParam->BoardType, sizeof(pstParam->BoardType), pIpcJParmManage().getFuncSwitch()->UpgradePrefix, sizeof(pIpcJParmManage().getFuncSwitch()->UpgradePrefix));

            pthread_rwlock_rdlock(&m_paraLock);
            RS_ULONG uLKeyPmComptSize = ALIGN_UP(sizeof(KeyParam_t), 64);
            SGVector<char> struct_param(uLKeyPmComptSize, 0x0);
            rs_memcpy_s(struct_param.data(), struct_param.size(), &pIpcJParmManage().m_pIpcDeviceParam->KeyParam, sizeof(KeyParam_t));

            SGVector<char> json_param{};
            Compress_info_t info;
            GenerateHeadandComprAreaParams(json_param, &info);	
            pthread_rwlock_unlock(&m_paraLock);
            RS_ULONG uL_JsPmComptSize = ALIGN_UP(json_param.size(), 64);		

            RS_ULONG uL_PmComptSize = uL_JsPmComptSize + uLKeyPmComptSize;
            RS_ULONG uLMcuPmComptSize = 0;

    #ifdef __RS_DOME__
            if(m_pstFuncSwitch->SupportMcuDome)
            {
                int s32TimeOut = 200; 
                int s32lastMcudata = m_uLMcudataSize;
                int s32break = 0;  //2s
                while(!m_bMcuPmState && s32TimeOut--)
                {
                    
                    
                    if(m_uLMcudataSize ==  s32lastMcudata)
                    {
                        s32break++;
                    }
                    else
                    {
                        s32lastMcudata = m_uLMcudataSize;
                        s32break = 0;
                    }
                    
                    if(s32break >= 20)
                    {
                        break;
                    }

                    mSleep(100);
                }
                if(m_bMcuPmState)
                {
                    
                    uLMcuPmComptSize = ALIGN_UP(m_uLMcudataSize, 64);
                    uL_PmComptSize += uLMcuPmComptSize;
                    DEBUG("\033[1;31;40m<%s>(%d)uLMcuPmComptSize=%d, m_uLMcudataSize=%d\033[0m\n", __func__, __LINE__, uLMcuPmComptSize, m_uLMcudataSize);
                }
                else
                {
                        DEBUG("\033[1;31;40m<%s>(%d)mcu Timeout exit\033[0m\n", __func__, __LINE__);
                }
                
            }
    #endif

            export_param.resize(uL_PmComptSize);

            if(compress((unsigned char *)export_param.data(), &uLKeyPmComptSize, (unsigned char *)struct_param.data(), sizeof(KeyParam_t)))
            {
                DEBUG("Compress error ...");
                return -1;
            }
            rs_memcpy_s(export_param.data()+uLKeyPmComptSize, export_param.size() - uLKeyPmComptSize, json_param.data(), json_param.size())
            RS_ULONG shareSize;
            shareSize = uLKeyPmComptSize + uL_JsPmComptSize;
    #ifdef __RS_DOME__
            if(m_pstFuncSwitch->SupportMcuDome && m_bMcuPmState && uLMcuPmComptSize > 0)
            {
                        
                
                if(compress((unsigned char *)export_param.data() + uLKeyPmComptSize + uL_JsPmComptSize, &uLMcuPmComptSize, (unsigned char *)m_vcMcuparam.data(), m_uLMcudataSize))
                {
                    DEBUG("Compress error ...");
                    return -1;
                }
                shareSize += uLMcuPmComptSize;
            }
    #endif
            
    #if defined(_SUPPORT_PARAM_ENCRYPTION_)
        #ifdef _SUPPOR_CERTIFICATIONS_
            RS_ULONG outputSize = hl::crypto::pwd::encrypt_out_len(shareSize);
            outputBuf = (char *)malloc(outputSize + 1);
        #else
            pstParam->cipherFlag = 0x11aa; 
            RS_CIPHER_TYPE_E enEncType = RsAES_GCM_CT;	
        #endif
            rs_memcpy_s(pstParam->ExportParaMagic, sizeof(pstParam->ExportParaMagic), EXPARA_INDEX_MAGIC, sizeof(EXPARA_INDEX_MAGIC));
        #ifndef _SUPPOR_CERTIFICATIONS_ 
            if (1 != CCipherManange::Instance()->RsCipherEncrypt(enEncType, (unsigned char *)export_param.data(), (unsigned char *)export_param.data(), \
                    uL_JsPmComptSize + uLKeyPmComptSize + uLMcuPmComptSize, pstParam->ParaGcmTag, NULL, NULL, pstParam->ParaGcmSalt, NULL, 0))
            {
                return -1;
            }
        #endif
    #endif
            DEBUG("param_size<%lu>, ParaGcmTag<%s>, ParaGcmSalt<%s>", 
                            uL_JsPmComptSize + uLKeyPmComptSize + uLMcuPmComptSize, pstParam->ParaGcmTag, pstParam->ParaGcmSalt);
            pstParam->ParaStoreSize = uLKeyPmComptSize;
            pstParam->JsonParaStoreSize = uL_JsPmComptSize;
            pstParam->ParaSize = sizeof(KeyParam_t);
            pstParam->JsonParaSize = info.uncomprSize;
    #ifdef __RS_DOME__
            if(m_pstFuncSwitch->SupportMcuDome && m_bMcuPmState && uLMcuPmComptSize > 0)
            {
                pstParam->McuParaStoreSize = uLMcuPmComptSize;
                pstParam->McuParaSize = m_uLMcudataSize;

                
                m_bMcuPmState = false;
                m_uLMcudataSize = 0;
            }
    #endif
    #ifdef _SUPPOR_CERTIFICATIONS_
            pstParam->ParaTotalSize = outputSize;
            RS_ULONG realsize = hl::crypto::pwd::encrypt(pwd, pwdlen, (unsigned char *)export_param.data(), shareSize, outputBuf, outputSize);
            if (realsize != outputSize)
            {
                CDEBUG(DBG_COLOR_RED, "Parameters error realsize[%ld], outputSize[%ld]! \n", realsize, outputSize);
                free(outputBuf);
                return -1;
            }
    #endif
            pstParam->CGJDevFlag = (RS_U8)pIpcJParmManage().getFuncSwitch()->CGJFlag;
    #ifdef _SUPPOR_CERTIFICATIONS_
            if(!export_head_param.empty())
            {
                rs_memcpy_s(pExportParam, export_head_param.size(), export_head_param.data(), export_head_param.size());
            }
            rs_memcpy_s(pExportParam + export_head_param.size(), outputSize, outputBuf, outputSize);
            free(outputBuf);
            return outputSize + export_head_param.size();
    #else
            if(!export_head_param.empty())
            {
                rs_memcpy_s(pExportParam, export_head_param.size(), export_head_param.data(), export_head_param.size());
            }
            rs_memcpy_s(pExportParam + export_head_param.size(), uL_JsPmComptSize + uLKeyPmComptSize + uLMcuPmComptSize, export_param.data(), uL_JsPmComptSize + uLKeyPmComptSize + uLMcuPmComptSize);
            return export_head_param.size() + uLKeyPmComptSize + uL_JsPmComptSize + uLMcuPmComptSize;
    #endif
        }
        else
        {
            DEBUG("not ciphfer error");
            return -1;
        }
        return -1;
    }

    RS_S32 IpcJParmManage::ImportParameter(RS_S8* pImportParam, bool cipflag, char* key, RS_S32 keylen)
    {
        SGVector<char> key_param{};
        SGVector<char> json_param{};
        SGVector<char> mcu_param{};
        int s32McuParalen = 0;
        bool is_unenc_30KQ = false;
        if(cipflag)
        {
            ImpExpParaHead_t stParaHead;
            rs_memset_s(&stParaHead, sizeof(ImpExpParaHead_t), 0, sizeof(ImpExpParaHead_t));
            rs_memcpy_s(&stParaHead, sizeof(ImpExpParaHead_t), pImportParam, sizeof(ImpExpParaHead_t));
        #if defined(_SUPPORT_PARAM_ENCRYPTION_)
        #ifndef _SUPPOR_CERTIFICATIONS_
            if (((stParaHead.cipherFlag != 0x11aa && stParaHead.cipherFlag != 0xaa11) || \
                memcmp(stParaHead.ExportParaMagic, EXPARA_INDEX_MAGIC, sizeof(EXPARA_INDEX_MAGIC)) != 0) && \
                (strstr((char *)stParaHead.BoardType, "SC30KQ_128M") != NULL))
            {
                CDEBUG(DBG_COLOR_GREEN, "unencryption SC30KQ_128M:true");
                is_unenc_30KQ = true;
            }
            if(!is_unenc_30KQ)
            {
                if((stParaHead.cipherFlag != 0x11aa && stParaHead.cipherFlag != 0xaa11) || \
                memcmp(stParaHead.ExportParaMagic, EXPARA_INDEX_MAGIC, sizeof(EXPARA_INDEX_MAGIC)) != 0 || \
                memcmp(stParaHead.BoardType, pIpcJParmManage().getFuncSwitch()->UpgradePrefix, sizeof(pIpcJParmManage().getFuncSwitch()->UpgradePrefix)) != 0)
                {
                    return -2;
                }
            }
        #endif
        #else
            if(memcmp(stParaHead.BoardType, pIpcJParmManage().getFuncSwitch()->UpgradePrefix, sizeof(pIpcJParmManage().getFuncSwitch()->UpgradePrefix)) != 0)
            {
                CDEBUG(DBG_COLOR_RED, "error stParaHead.BoardType[%s], pIpcJParmManage().getFuncSwitch()->UpgradePrefix[%s]", \
                stParaHead.BoardType, pIpcJParmManage().getFuncSwitch()->UpgradePrefix);
                return -2;
            }
        #endif
            if(stParaHead.ParamVersion != KeyParamVerNo)
            {
            #if defined(_NEED_CONVERT_STRUCT_PARAM_)
                CDEBUG(DBG_COLOR_RED, "new_paramVersion[%d], old_paramVersion[%d],converting!!~~~~", stParaHead.ParamVersion, KeyParamVerNo);
                if(rsParamManage::Instance()->StorageImportParam(pImportParam, cipflag) != 1)
                {
                    CDEBUG(DBG_COLOR_RED, "eroor");
                    return -1 ;
                }
                
                ParamOldConvertNew(false);
                return 1;
            #else
                CDEBUG(DBG_COLOR_RED, "not support convert struct param!!!");
                return -1 ;
            #endif
            }
            
            if((stParaHead.ParaSize == 0) || (stParaHead.JsonParaSize == 0))
            {
                return -2;
            }

            RS_ULONG uLStructSize = ALIGN_UP(stParaHead.ParaSize, 64);
            RS_ULONG totalsize = ALIGN_UP(stParaHead.ParaTotalSize, 64);
            key_param.resize(uLStructSize);
            
            RS_ULONG uLJsonComprSize = ALIGN_UP(stParaHead.JsonParaSize, 64);
            json_param.resize(uLJsonComprSize);

            RS_ULONG uLMcuComprSize = 0;
            RS_ULONG uMcusize = 0;

    #ifndef _SUPPOR_CERTIFICATIONS_
            RS_ULONG uLImportSize = uLStructSize + uLJsonComprSize;
    #endif
    #ifdef __RS_DOME__
            if(m_pstFuncSwitch->SupportMcuDome && stParaHead.McuParaSize > 0)
            {
                uLMcuComprSize = ALIGN_UP(stParaHead.McuParaSize, 64);
                uMcusize = ALIGN_UP(stParaHead.McuParaSize, 64);
                s32McuParalen = stParaHead.McuParaSize;
                mcu_param.resize(uLMcuComprSize);
                uLImportSize += uLMcuComprSize;
            }
    #endif
    #ifdef _SUPPOR_CERTIFICATIONS_
            RS_ULONG uLImportSize = stParaHead.ParaTotalSize;
    #endif
            SGVector<char> import_param(uLImportSize, 0x0);
            RS_ULONG uLImportStoreSize = stParaHead.ParaStoreSize + stParaHead.JsonParaStoreSize;
    #ifdef __RS_DOME__
            if(m_pstFuncSwitch->SupportMcuDome && stParaHead.McuParaSize > 0)
            {
                uLImportStoreSize += stParaHead.McuParaStoreSize;		 
            }
    #endif
    #ifdef _SUPPOR_CERTIFICATIONS_
            char *allParam = (char *)malloc(stParaHead.ParaTotalSize + 1);
            if (EOK != memset_s(allParam, stParaHead.ParaTotalSize + 1, 0, stParaHead.ParaTotalSize + 1))
            {
                CDEBUG(DBG_COLOR_RED, "memset_s error!\n");
            }
            rs_memcpy_s(allParam, stParaHead.ParaTotalSize, pImportParam + sizeof(ImpExpParaHead_t), stParaHead.ParaTotalSize);
    #else
            rs_memcpy_s(import_param.data(), import_param.size(), pImportParam + sizeof(ImpExpParaHead_t), uLImportStoreSize);
    #endif
        
#ifndef _SUPPOR_CERTIFICATIONS_
        #if defined(_SUPPORT_PARAM_ENCRYPTION_)
            if(!is_unenc_30KQ)
            {
                RS_CIPHER_TYPE_E enEncType = RsAES_GCM_CT;
                if (1 != CCipherManange::Instance()->RsCipherDecrypt(enEncType, (unsigned char *)import_param.data(), (unsigned char *)import_param.data(), \
                        uLImportStoreSize, stParaHead.ParaGcmTag, NULL, NULL,stParaHead.ParaGcmSalt, NULL, 0))
                {
                    DEBUG("Decrypt error ...");
                    return -1;
                }
            }
        #endif	
            if(uncompress((unsigned char *)key_param.data(), &uLStructSize, (unsigned char *)import_param.data(), stParaHead.ParaStoreSize))
            {
                DEBUG("Uncompress error ...");
                return -1;
            }

            rs_memcpy_s(json_param.data(), stParaHead.JsonParaStoreSize, import_param.data() + stParaHead.ParaStoreSize, stParaHead.JsonParaStoreSize);

    #ifdef __RS_DOME__
            if(m_pstFuncSwitch->SupportMcuDome && stParaHead.McuParaSize > 0)
            {
                if(uncompress((unsigned char *)mcu_param.data(), &uLMcuComprSize, (unsigned char *)import_param.data()+stParaHead.ParaStoreSize+stParaHead.JsonParaStoreSize, stParaHead.McuParaStoreSize))
                {
                    DEBUG("Uncompress error ...");
                    return -1;
                }
            }
    #endif
#else
            RS_U32 outputlen = hl::crypto::pwd::decrypt_out_len(stParaHead.ParaTotalSize);
            RS_U32 outputreallen = hl::crypto::pwd::decrypt(key, keylen, (unsigned char *)allParam, stParaHead.ParaTotalSize, (unsigned char *)allParam, outputlen);
            if ( outputreallen != outputlen)
            {
                free(allParam);
                DEBUG("setup param magic error\n");
                
                return 2;
            }
            if(uncompress((unsigned char *)key_param.data(), &uLStructSize, (unsigned char *)allParam, stParaHead.ParaStoreSize))
            {
                free(allParam);
                DEBUG("Uncompress error ...");
                return -1;
            }
            rs_memcpy_s(json_param.data(), stParaHead.JsonParaStoreSize, (unsigned char *)allParam + stParaHead.ParaStoreSize, stParaHead.JsonParaStoreSize);
        #ifdef __RS_DOME__
            if(m_pstFuncSwitch->SupportMcuDome && stParaHead.McuParaSize > 0)
            {
                if(uncompress((unsigned char *)mcu_param.data(), &uLMcuComprSize, (unsigned char *)allParam+stParaHead.ParaStoreSize+stParaHead.JsonParaStoreSize, stParaHead.McuParaStoreSize))
                {
                    free(allParam);
                    DEBUG("Uncompress error ...");
                    return -1;
                }
            }
        #endif
            free(allParam); 
#endif
            if(stParaHead.CGJDevFlag != (RS_U8)pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                DEBUG("CGJDevFlag error ...");
                return -2;
            }
        }
        else
        {
            
            key_param.resize(sizeof(IpcSysJsonPara::KeyParam_t));
            rs_memcpy_s(key_param.data(), sizeof(IpcSysJsonPara::KeyParam_t), pImportParam, sizeof(IpcSysJsonPara::KeyParam_t));
        }
        
        IpcSysJsonPara::KeyParam_t *pstParam = (IpcSysJsonPara::KeyParam_t *)key_param.data();
        if(pIpcJParmManage().m_pIpcDeviceParam->KeyParam.SensorType != pstParam->SensorType || pIpcJParmManage().m_pIpcDeviceParam->KeyParam.IECustom != pstParam->IECustom)
        {
            
            DEBUG("Sensor or Customer different ...");
            return -2;	
        }
        _fg_is_param_occupancy = true;
        rs_memcpy_s(&pIpcJParmManage().m_pIpcDeviceParam->KeyParam, sizeof(IpcSysJsonPara::KeyParam_t), pstParam, sizeof(IpcSysJsonPara::KeyParam_t));

    #ifdef __RS_DOME__
        if(m_pstFuncSwitch->SupportMcuDome && !mcu_param.empty() && s32McuParalen > 0)
        {
            
            CIntfDomeManage::Instance()->TakeMcuParaImportData((char *)mcu_param.data(), s32McuParalen);	
        }
        else
        {
            DEBUG("s32McuParalen=%d", s32McuParalen);
        }
    #endif		
        if(!json_param.empty())
        {
            pthread_rwlock_wrlock(&m_paraLock);
            DecompressParamadLoad(json_param);	
            pthread_rwlock_unlock(&m_paraLock);
        }

        
        _storeParamsInBackup();

        
        writeBackeparamToFlash(FLASH_PARAM_ALL, MainThread::blocked_restart_callback);
        return 1;
    }
}