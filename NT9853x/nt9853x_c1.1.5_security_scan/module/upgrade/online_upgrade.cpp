#include <string>
#include <iostream>
#include <ostream>
#include <sstream>

#include <curl/curl.h>
#include <rapidjson/document.h>    
#include <rapidjson/prettywriter.h>
#include <cstdio>

#include "online_upgrade.h"
#include "upgrade.h"
#include "mainthread.h"
#include "alarmlist.h"
#include "RSNetParameter.h"
#include "intf_upgrade.h"
#include "commonthread.h"
#include "product_category_manage.h"

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
#include <sys/mman.h>
#include "ciphermanage.h"
#endif

#include "json_param_manage.h"
#include <hl/certificate_manager.h>
#include <hl/http/server_detail/connection.h>
#include <hl/http/server.h>


using namespace dlupgrade;

void dlupgrade::ChkverRes2string(ChkVerResult res, std::string& resStr, std::string& webStr)
{
	ResState2Web tRes[] ={
		{"CHK_VER_RES_OK_UPGRADE",		"RES_OK_UPGRADE"},
		{"CHK_VER_RES_TIMEOUT",			"check_ver_timeout"},
		{"CHK_VER_RES_NETWORKERROR",	"network_error"},
		{"CHK_VER_RES_VERINFOERROR",	"check_ver_error"},
		{"CHK_VER_RES_CHECKERROR",		"check_ver_error"},
		{"CHK_VER_RES_NO_NEWVER",		"no_need_upgrade"}
		};

	resStr = tRes[res].inner;
	webStr = tRes[res].web;
}

void dlupgrade::DLState2string(DownloadState st, std::string& stStr)
{
	char tRes[][32] = {"undef",			//DL_ST_UNDEF
		"start",						//DL_ST_START
		"checkVersion",					//DL_ST_VERCHK
		"downloadPrepare",				//DL_ST_DL_PREPARE
		"downloadStart",				//DL_ST_DL_START
		"upgrade_download",				//DL_ST_DOWNLOADING
		"upgrade_upgrade_succeed",	    //DL_ST_DL_FINISH
		"downloadFailure",				//DL_ST_DL_FAILURE
		"upgrade_upgrading",			//DL_ST_UPGRADING
		"ST_UPGR_FINISH",				//DL_ST_UPGR_FINISH
		"ST_UPGR_FAILURE"				//DL_ST_UPGR_FAILURE
		};
	stStr = tRes[st];
}

void dlupgrade::DlUpgrRes2string(DlUpgradeResult res, std::string& stStr, std::string& webStr)
{
	ResState2Web tRes[] = {
		{"DLUPGR_RES_OK",				"DLUPGR_RES_OK"},
		{"DLUPGR_RES_VERCHK_FAILED",	"check_ver_error"},
		{"DLUPGR_RES_PACKSIZE_FAILED",	"get_packsize_failed"},
		{"DLUPGR_RES_PACKSZ_TOOLARGE",	"upgrade_pack_toolarge"},
		{"DLUPGD_RES_MALLOC_MEM_ERROR",	"lack_memory"},
		{"DLUPGD_RES_DOWNLOAD_FAILED",	"pack_download_fialed"}
		};
	
	stStr = tRes[res].inner;
	webStr = tRes[res].web;
}

void dlupgrade::ExtractDigits(std::string &extract_str)
{
	std::string digits_str;
	for(auto it = extract_str.begin(); it != extract_str.end(); ++it)
	{
		if(std::isdigit(*it))
		{
			digits_str += *it;
		}
	}

	if(!digits_str.empty())
	{
		extract_str = digits_str;
	}
}

bool dlupgrade::ParseVersion(const char*pstrVer, std::vector<std::string>& vecVer)
{
	int ret = 0, i = 0;
	char t[6][32] = {{0},{0},{0},{0},{0}};

	if(NULL == pstrVer)		return false;
	
	ret = sscanf_s(pstrVer,"%31[^.].%31[^.].%31[^.].%31[^.].%31[^_]_%31s",t[0],(unsigned)sizeof(t[0]),t[1],(unsigned)sizeof(t[1]), \
		t[2],(unsigned)sizeof(t[2]),t[3],(unsigned)sizeof(t[3]),t[4],(unsigned)sizeof(t[4]),t[5],(unsigned)sizeof(t[5]));
	if(6 != ret)
	{
		ret = sscanf_s(pstrVer,"%31[^.].%31[^.].%31[^.].%31[^.].%31[^_]_%31s",t[0],(unsigned)sizeof(t[0]),t[1],(unsigned)sizeof(t[1]), \
			t[2],(unsigned)sizeof(t[2]),t[3],(unsigned)sizeof(t[3]),t[4],(unsigned)sizeof(t[4]),t[5],(unsigned)sizeof(t[5]));

		if(6 != ret)
		{
			DEBUG("ParseVersion [%s] error: ret=%d!\r\n", pstrVer, ret);
			return false;
		}
	}

	for(i=0;i<ret;i++)
	{
		vecVer.push_back(t[i]);
	}
	ExtractDigits(vecVer[0]);
	return true;
}

bool dlupgrade::IfAssignVersion(ChkVerResult& chkRes, const char* ploaclVer, const char *premoteVer)
{
    std::vector<string> tvec_lv, tvec_rv;

	if(NULL == ploaclVer || NULL== premoteVer) 	return false;

	if(!ParseVersion(ploaclVer, tvec_lv))
	{
		chkRes = CHK_VER_RES_VERINFOERROR;
		return false;
	}
	
	if(!ParseVersion(premoteVer, tvec_rv))
	{
		chkRes = CHK_VER_RES_VERINFOERROR;
		return false;
	}

	std::string chipver_str = ChipVerFlag;
	ExtractDigits(chipver_str);
	if(chipver_str != tvec_rv[0])
	{
		chkRes = CHK_VER_RES_CHECKERROR;
		return false;
	}

	if(tvec_lv[0] != tvec_rv[0])
	{
		chkRes = CHK_VER_RES_CHECKERROR;
		return false;
	}

	if(tvec_lv[5] != tvec_rv[5])
	{
		chkRes = CHK_VER_RES_NO_NEWVER;
		return false;
	}
	else
	{
		chkRes = CHK_VER_RES_OK_UPGRADE;
		return true;
	}

}

bool dlupgrade::IfAssignP2P(ChkVerResult& chkRes, std::string ploaclP2P, std::string premoteP2P)
{
    if(ploaclP2P != premoteP2P)
    {
        chkRes = CHK_VER_RES_NO_NEWVER;
        return false;
    }
    else
    {
    	chkRes = CHK_VER_RES_OK_UPGRADE;
        return true;
    }
}

bool dlupgrade::IfAssignCloudId(ChkVerResult& chkRes, std::string ploaclCloudId, std::string premoteCloudId)
{
	if(ploaclCloudId != premoteCloudId)
	{
		chkRes = CHK_VER_RES_NO_NEWVER;
		return false;
	}
	else
	{
		chkRes = CHK_VER_RES_OK_UPGRADE;
		return true;
	}
}

bool dlupgrade::CompareFirewareVersion(ChkVerResult& chkRes, const char* ploaclVer, const char *premoteVer)
{
	std::vector<string> tvec_lv, tvec_rv;

	if(NULL == ploaclVer || NULL== premoteVer) 	return false;

	if(!ParseVersion(ploaclVer, tvec_lv))
	{
		chkRes = CHK_VER_RES_VERINFOERROR;
		return false;
	}
	
	if(!ParseVersion(premoteVer, tvec_rv))
	{
		chkRes = CHK_VER_RES_VERINFOERROR;
		return false;
	}

	std::string chipver_str = ChipVerFlag;
	ExtractDigits(chipver_str);
	if(0!=strcmp(chipver_str.c_str(), tvec_rv[0].c_str()))
	{
		chkRes = CHK_VER_RES_CHECKERROR;
		return false;
	}
    
	if(0!=strcmp(tvec_lv[0].c_str(), tvec_rv[0].c_str()))
	{
		chkRes = CHK_VER_RES_CHECKERROR;
		return false;
	}

    if(0!=strcmp(tvec_lv[1].c_str(), tvec_rv[1].c_str()))
    {
        chkRes = CHK_VER_RES_CHECKERROR;
        return false;
    }

	if(0<=strcmp(tvec_lv[5].c_str(), tvec_rv[5].c_str()))
	{
		chkRes = CHK_VER_RES_NO_NEWVER;
		return false;
	}
	else
	{
		return true;
	}
}

std::string dlupgrade::SubStrVersionDate(std::string verStr, std::string dstChar, int len)
{
	std::string VerDate;
	size_t pos = verStr.find(dstChar);
	if(pos != std::string::npos)
	{
		VerDate = verStr.substr(pos + 1, len);
	}
	return VerDate;
}

#ifdef _SUPPORT_COMPONENT_UPGRADE_
 
bool dlupgrade::CompareComponentVersion(std::map<std::string, std::string> componentUpgrade, std::map<std::string, std::string>& newVerComponent)
{
	std::string oldVerDate,newVerDate;
	bool isNewVer = false;
	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

	std::map<std::string, std::string>::iterator iter;
	iter = componentUpgrade.find(MODE_UPGRADE_APP);
	if(iter != componentUpgrade.end())
	{
		newVerDate = SubStrVersionDate(iter->second, "V", 6);
		oldVerDate = SubStrVersionDate(GetLocalAppVerison(), "_", 6);
		if(oldVerDate.compare(newVerDate) < 0)
		{
			isNewVer = true;
			newVerComponent[iter->first] = iter->second;
		}
		else
		{
			return false;
		}
	}

	iter = componentUpgrade.find(MODE_UPGRADE_UBOOT);
	if(iter != componentUpgrade.end())
	{
		newVerDate = SubStrVersionDate(iter->second, "V", 6);
		oldVerDate = SubStrVersionDate(pstKeyParam->BootVer, "V", 6);
		if(oldVerDate.compare(newVerDate) < 0)
		{
			newVerComponent[iter->first] = iter->second;
			auto it_fdt = componentUpgrade.find(MODE_UPGRADE_FDT);
			if(it_fdt != componentUpgrade.end())
			{
				newVerComponent[it_fdt->first] = it_fdt->second;
			}
			auto it_loader = componentUpgrade.find(MODE_UPGRADE_LOADER);
			if(it_loader != componentUpgrade.end())
			{
				newVerComponent[it_loader->first] = it_loader->second;
			}
		}
	}

	iter = componentUpgrade.find(MODE_UPGRADE_KERNERL);
	if(iter != componentUpgrade.end())
	{
		newVerDate = SubStrVersionDate(iter->second, "V", 6);
		oldVerDate = SubStrVersionDate(pstKeyParam->KernelVer, "V", 6);
		if(oldVerDate.compare(newVerDate) < 0)
		{
			newVerComponent[iter->first] = iter->second;
		}
	}

	iter = componentUpgrade.find(MODE_UPGRADE_ROOTFS);
	if(iter != componentUpgrade.end())
	{
		newVerDate = SubStrVersionDate(iter->second, "V", 6);
		oldVerDate = SubStrVersionDate(pstKeyParam->RootfsVer, "V", 6);
		if(oldVerDate.compare(newVerDate) < 0)
		{
			newVerComponent[iter->first] = iter->second;
		}
	}

	iter = componentUpgrade.find(MODE_UPGRADE_WWW);
	if(iter != componentUpgrade.end())
	{
		newVerDate = SubStrVersionDate(iter->second, "V", 6);
		oldVerDate = SubStrVersionDate(pstKeyParam->IEVer, "_", 6);
		if(oldVerDate.compare(newVerDate) < 0)
		{
			newVerComponent[iter->first] = iter->second;
		}
	}

	iter = componentUpgrade.find(MODE_UPGRADE_DIR);
	if(iter != componentUpgrade.end())
	{
		newVerComponent[iter->first] = iter->second;
	}
	return isNewVer;
}
#endif

const char* dlupgrade::GetLocalAppVerison()
{
	return pIpcJParmManage().getFuncSwitch()->AppVersion;
}

std::string dlupgrade::GetLocalP2P()
{
	std::string p2pstr;
	char p2pidstr[32] = {0};
    const IpcSysJsonPara::P2PParam_t* pstP2pParam = NULL;
    GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
	#ifdef _SUPPORT_NETWORK_P2PPUSH_
	if(P2P_RST_TUTK == MainThread::Instance()->GetP2pType())
	{
		rs_strncpy_s(p2pidstr, sizeof(p2pidstr), pstP2pParam->Uid + 3, sizeof(pstP2pParam->Uid)-3);
	}
	else
	{
		rs_strncpy_s(p2pidstr, sizeof(p2pidstr), pstP2pParam->Uid, sizeof(pstP2pParam->Uid)-1);
	}
	p2pstr = IsInvalidchar(p2pidstr,sizeof(p2pidstr)) ? "" : p2pidstr;
	#ifdef _SUPPORT_RSP2P_
	char iotidstr[32] = {0};
	ReadOnlyparam_t stReadOnlyparam{};
	pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
	rs_strncpy_s(iotidstr, sizeof(iotidstr), (char*)stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId)-1);
	if(!(IsInvalidchar(iotidstr,sizeof(iotidstr)) || strlen(iotidstr) < 10))
	{
		p2pstr = iotidstr;
	}
	#endif
	#endif
	DEBUG("\033[1m\033[36;40m<%s>(%d)  p2pstr:%s  \033[0m\n", __func__, __LINE__,p2pstr.c_str());
	return p2pstr;
}

std::string dlupgrade::GetLocalCloudId()
{
	std::string cidstr;
	ReadOnlyparam_t stReadOnlyparam;
	pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
	cidstr = stReadOnlyparam.CloudId;
	return cidstr;
}

void UpgradeBase::MakeLoginUPwd(std::string& uPwd)
{
	std::ostringstream os;

	os<<_userName<<":"<<_userPwd;
	uPwd = os.str();
	// DEBUG("Make ftp pwd: %s\r\n", uPwd.c_str());
}

size_t UpgradeBase::dl_firewareVerinfo_cb(void *buffer, size_t size, size_t nmemb, void* pContext)
{
	int tlen = 0, tfree = 0;
	ChkVerCbInfo* pinfo = (ChkVerCbInfo *)pContext;

	tlen = size*nmemb;
	tfree = pinfo->_dbufsz - pinfo->_pos;
	if(tlen>=tfree)
	{
		DEBUG("dl_firewareVerinfo_cb called failed: tlen(%d)>tfree(%d)\r\n",
				tlen, tfree);
		return 0;
	}

	rs_memcpy_s(&pinfo->_databuf[pinfo->_pos], 4096, buffer, tlen);
	pinfo->_pos += tlen;
	return tlen;
}

void UpgradeBase::GetCurrentSupportLanguages(std::map<Language_E, std::string> &mapCurSupportLangs)
{
	std::map<Language_E, std::string> mapAllLangs;
	mapAllLangs[LANGUAGE_CHINESE]			= "CHS";
	mapAllLangs[LANGUAGE_CHINESECOMPLEX] 	= "CHT";
	mapAllLangs[LANGUAGE_CZECH] 			= "CSY";
	mapAllLangs[LANGUAGE_DANISH] 			= "DAN";
	mapAllLangs[LANGUAGE_ENGLISH] 			= "ENU";
	mapAllLangs[LANGUAGE_FINNISH] 			= "FIN";
	mapAllLangs[LANGUAGE_FRENCH] 			= "FRA";
	mapAllLangs[LANGUAGE_GERMAN]			= "DEU";
	mapAllLangs[LANGUAGE_GREEK] 			= "ELL";
	mapAllLangs[LANGUAGE_HEBREW] 			= "HEB";
	mapAllLangs[LANGUAGE_HUNGARIAN] 		= "HUN";
	mapAllLangs[LANGUAGE_INTALIAN] 			= "ITA";
	mapAllLangs[LANGUAGE_JAPANESE] 			= "JPN";
	mapAllLangs[LANGUAGE_POLISH] 			= "PLK";
	mapAllLangs[LANGUAGE_PORTUGUESE] 		= "PTG";
	mapAllLangs[LANGUAGE_RUSSIAN] 			= "RUS";
	mapAllLangs[LANGUAGE_SPANISH] 			= "ESN";
	mapAllLangs[LANGUAGE_THAI] 				= "THA";
	mapAllLangs[LANGUAGE_SLOVENIA] 			= "SLV";
	mapAllLangs[LANGUAGE_ROMANIAN] 			= "ROM";
	mapAllLangs[LANGUAGE_BULGARIAN] 		= "BRG";
	mapAllLangs[LANGUAGE_ARABIC] 			= "ARA";
	mapAllLangs[LANGUAGE_HINDI] 			= "HIN";
	mapAllLangs[LANGUAGE_VIETNAM] 			= "VIE";
	mapAllLangs[LANGUAGE_HOLLAND] 			= "HOL";
	mapAllLangs[LANGUAGE_TURKEY] 			= "TUR";
	mapAllLangs[LANGUAGE_PERSION] 			= "POS";
	mapAllLangs[LANGUAGE_SVENSKA] 			= "SVE";
	mapAllLangs[LANGUAGE_KOREAN] 			= "KOR";
	mapAllLangs[LANGUAGE_INDONESIA] 		= "IND";
	mapAllLangs[LANGUAGE_BRAZILE] 			= "PTB";
	mapAllLangs[LANGUAGE_FLEMISH] 			= "FLM";
	mapAllLangs[LANGUAGE_UKRAINIAN] 		= "UKA";
	mapAllLangs[LANGUAGE_SLOVAK] 			= "SLK";
	
	unsigned long long u64LangStr =  pIpcJParmManage().getFuncSwitch()->LanguageMaskExtend;
	u64LangStr = (u64LangStr << 32) +  pIpcJParmManage().getFuncSwitch()->LanguageMask;
		
	for(int i = LANGUAGE_CHINESE; i < LANGUAGE_MAX; ++i)
    {
        if(u64LangStr & (0x1 << i))
        {
			if(PROGRAM_SIGN_C1 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN) && i == LANGUAGE_RUSSIAN)
				continue;
        	auto iter = mapAllLangs.find((Language_E)i);
			if(iter != mapAllLangs.end())
			{
            	mapCurSupportLangs[(Language_E)i] = iter->second;
			}
        }
    }
}

bool UpgradeBase::GetNewFirewareVerinfo(ChkVerResult& tchkRes, std::string& tNewVer, std::string& tNewPack,
										int& tNewGrade, std::map<std::string, std::string>& modeUpgrade,
										std::map<std::string, std::string>& mapLangTips)
{
	CURL *pCurl = NULL;
	ChkVerCbInfo cbinfo;
	std::string tUrl, tUserPwd, tNewCurr, tNewP2P, tNewCloudId;
	CURLcode curlCode;
	rapidjson::Document document;
	bool fgallow = false;

	pCurl = curl_easy_init();
	if(NULL == pCurl)
	{		
		DEBUG("curl_easy_init() called failed!\r\n");
		tchkRes = CHK_VER_RES_NETWORKERROR;
		return false;
	}

	tUrl = GetOnlineUpgradeURL(FW_VER_FILE);
	MakeLoginUPwd(tUserPwd);

	
	curl_easy_setopt(pCurl, CURLOPT_URL, tUrl.c_str());
	if(tUserPwd.size() > 1)
		curl_easy_setopt(pCurl, CURLOPT_USERPWD, tUserPwd.c_str());

	curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, dl_firewareVerinfo_cb);
	curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, &cbinfo);

	curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 0L);
	curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
	curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 60L);			
	curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 10L);

	curlCode = curl_easy_perform(pCurl);
	if(CURLE_OK != curlCode)
	{
		DEBUG("curl_easy_perform(%s) curlCode(%d) called failed: %s\r\n", 
						tUrl.c_str(), (int)curlCode, curl_easy_strerror(curlCode));
		tchkRes = CHK_VER_RES_NETWORKERROR;
		curl_easy_cleanup(pCurl);		
		return false;
	}

	DEBUG("Upgrade Fireware version info: %s\r\n", cbinfo._databuf);
	if(document.Parse(cbinfo._databuf).HasParseError())
	{
		DEBUG("Json document.Parse error!!!\r\n");
		tchkRes = CHK_VER_RES_VERINFOERROR;
		curl_easy_cleanup(pCurl);		
		return false;
	}
	
	if(document.IsObject())
	{
		if(document.HasMember("AllowList") && document["AllowList"].IsArray())
		{		  
			rapidjson::Value arrMember(rapidjson::kArrayType);
			arrMember.CopyFrom(document["AllowList"], document.GetAllocator());   
			for(unsigned int j = 0; j < arrMember.Size(); ++j)
			{				 
				tNewVer.clear();tNewPack.clear();tNewCurr.clear();tNewP2P.clear();tNewGrade = 1;
				if(arrMember[j].HasMember("CurrentFirmwareVersion") && arrMember[j]["CurrentFirmwareVersion"].IsArray())
				{
					rapidjson::Value arrCurrMember(rapidjson::kArrayType);
					arrCurrMember.CopyFrom(arrMember[j]["CurrentFirmwareVersion"], document.GetAllocator());  
					unsigned int i;
					for(i =0; i < arrCurrMember.Size(); i++)
					{
						tNewCurr = (std::string)arrCurrMember[i].GetString();
						if(IfAssignVersion(tchkRes, GetLocalAppVerison(), tNewCurr.c_str()))
						{
							break;
						}
					}
					if(i == arrCurrMember.Size())
					{	
						continue;
					}

				}
				
				if(arrMember[j].HasMember("P2P") && arrMember[j]["P2P"].IsArray())
				{
					rapidjson::Value arrP2PMember(rapidjson::kArrayType);
					arrP2PMember.CopyFrom(arrMember[j]["P2P"], document.GetAllocator());  
					unsigned int i;
					for(i =0; i < arrP2PMember.Size(); i++)
					{
						tNewP2P = (std::string)arrP2PMember[i].GetString();
						if(IfAssignP2P(tchkRes, GetLocalP2P(), tNewP2P))
						{
							break;
						}
					}
					if(i == arrP2PMember.Size())
					{	
						continue;
					}
				}

				if(arrMember[j].HasMember("Cloudid") && arrMember[j]["Cloudid"].IsArray())
				{
					rapidjson::Value arrCidMember(rapidjson::kArrayType);
					arrCidMember.CopyFrom(arrMember[j]["Cloudid"], document.GetAllocator());  
					unsigned int i;
					for(i =0; i < arrCidMember.Size(); i++)
					{
						tNewCloudId = (std::string)arrCidMember[i].GetString();
						if(IfAssignCloudId(tchkRes, GetLocalCloudId(), tNewCloudId))
						{				
							break;
						}
					}
					if(i == arrCidMember.Size())
					{	
						continue;
					}
				}
			#ifdef _SUPPORT_COMPONENT_UPGRADE_
				if(arrMember[j].HasMember("ModeUpgrade") && arrMember[j]["ModeUpgrade"].IsObject())
				{
					modeUpgrade.clear();
					rapidjson::Value objModeUpgrade(rapidjson::kObjectType);
					objModeUpgrade.CopyFrom(arrMember[j]["ModeUpgrade"], document.GetAllocator());
					if(objModeUpgrade.HasMember(MODE_UPGRADE_DIR) && objModeUpgrade[MODE_UPGRADE_DIR].IsString())
					{
						modeUpgrade[MODE_UPGRADE_DIR] = objModeUpgrade[MODE_UPGRADE_DIR].GetString();
					}
					if(objModeUpgrade.HasMember(MODE_UPGRADE_DETECT) && objModeUpgrade[MODE_UPGRADE_DETECT].IsString())
					{
						std::string fileName;
						auto it_dir = modeUpgrade.find(MODE_UPGRADE_DIR);
						if(it_dir != modeUpgrade.end())
						{
							fileName += it_dir->second;
							fileName += "/";
						}
						fileName += objModeUpgrade[MODE_UPGRADE_DETECT].GetString();
						DEBUG("\033[1m\033[36;40m<%s>(%d)  fileName:%s  \033[0m\n", __func__, __LINE__,fileName.c_str());
						if(!GetDetectVerFileData(tchkRes, fileName, tNewPack, tNewVer, modeUpgrade))
						{
							DEBUG("GetDetectVerFileData failed!\r\n");
							continue;
						}
					}
				}
				else
			#endif
				{
					if(arrMember[j].HasMember("FirmwareVersion"))
					{
						tNewVer = arrMember[j]["FirmwareVersion"].GetString();
					}
					if(arrMember[j].HasMember("FirmwarePack"))
					{
						tNewPack = arrMember[j]["FirmwarePack"].GetString();
					}
					
					if(tNewVer.empty() || tNewPack.empty() )
					{
						continue;
					}
				}
				
				if(arrMember[j].HasMember("Grade"))
				{
					tNewGrade = arrMember[j]["Grade"].GetInt();
				}
				
				if(arrMember[j].HasMember("AllLangTips") && arrMember[j]["AllLangTips"].IsObject())
				{
					rapidjson::Value objAllLangTips(rapidjson::kObjectType);
					objAllLangTips.CopyFrom(arrMember[j]["AllLangTips"], document.GetAllocator());
					std::map<Language_E, std::string> mapCurSupportLangs;
					GetCurrentSupportLanguages(mapCurSupportLangs);
					for(auto it = mapCurSupportLangs.begin(); it != mapCurSupportLangs.end(); it++)
					{
						if(objAllLangTips.HasMember(it->second) && objAllLangTips[it->second].IsString())
						{
							mapLangTips[it->second] = objAllLangTips[it->second].GetString();
						}
					}
				}
				
				fgallow = true;
				break;
		   }
	   }

	   if(!fgallow)
		{
			tNewVer.clear();tNewPack.clear();tNewCurr.clear();tNewP2P.clear();tNewGrade = 1;
			
			if(document.HasMember("CurrentFirmwareVersion") && document["CurrentFirmwareVersion"].IsArray())
			{
				rapidjson::Value arrCurrMember(rapidjson::kArrayType);
				arrCurrMember.CopyFrom(document["CurrentFirmwareVersion"], document.GetAllocator());
				RS_U32 i;
				for(i = 0; i < arrCurrMember.Size(); i++)
				{
					tNewCurr = (std::string)arrCurrMember[i].GetString();
					if(IfAssignVersion(tchkRes, GetLocalAppVerison(), tNewCurr.c_str()))
					{
					   break;
					}
				}
				if(i == arrCurrMember.Size())
				{
					DEBUG("localVer :%s is not assign Version\r\n", GetLocalAppVerison());
					tchkRes = CHK_VER_RES_VERINFOERROR;
					curl_easy_cleanup(pCurl);
					return false;
				}
			} 
		  
			if(document.HasMember("Grade") && document["Grade"].IsInt())
			{
				tNewGrade = document["Grade"].GetInt();
			}

			if(document.HasMember("P2P") && document["P2P"].IsArray())
			{
				rapidjson::Value arrP2PMember(rapidjson::kArrayType);
				arrP2PMember.CopyFrom(document["P2P"], document.GetAllocator());  
				unsigned int i;
				for(i =0; i < arrP2PMember.Size(); i++)
				{
					tNewP2P = (std::string)arrP2PMember[i].GetString();
					if(IfAssignP2P(tchkRes, GetLocalP2P(), tNewP2P))
					{
						break;
					}
				}
				if(i == arrP2PMember.Size())
				{	
					DEBUG("localP2P:%s is not assign P2P\r\n", GetLocalP2P().c_str());
					tchkRes = CHK_VER_RES_VERINFOERROR;
					curl_easy_cleanup(pCurl);
					return false;
				}
			}

			if(document.HasMember("AllLangTips") && document["AllLangTips"].IsObject())
			{
				rapidjson::Value objAllLangTips(rapidjson::kObjectType);
				objAllLangTips.CopyFrom(document["AllLangTips"], document.GetAllocator());
				std::map<Language_E, std::string> mapCurSupportLangs;
				GetCurrentSupportLanguages(mapCurSupportLangs);
				for(auto it = mapCurSupportLangs.begin(); it != mapCurSupportLangs.end(); it++)
				{
					if(objAllLangTips.HasMember(it->second) && objAllLangTips[it->second].IsString())
					{
						mapLangTips[it->second] = objAllLangTips[it->second].GetString();
					}
				}
			}

			if(document.HasMember("Cloudid") && document["Cloudid"].IsArray())
			{
				rapidjson::Value arrCidMember(rapidjson::kArrayType);
				arrCidMember.CopyFrom(document["Cloudid"], document.GetAllocator());  
				unsigned int i;
				for(i =0; i < arrCidMember.Size(); i++)
				{
					tNewCloudId = (std::string)arrCidMember[i].GetString();
					if(IfAssignCloudId(tchkRes, GetLocalCloudId(), tNewCloudId))
					{
						break;
					}
				}
				if(i == arrCidMember.Size())
				{	
					DEBUG("localCloudId:%s is not assign \r\n", GetLocalCloudId().c_str());
					tchkRes = CHK_VER_RES_VERINFOERROR;
					curl_easy_cleanup(pCurl);
					return false;
				}
			}
			
		#ifdef _SUPPORT_COMPONENT_UPGRADE_
			if(document.HasMember("ModeUpgrade") && document["ModeUpgrade"].IsObject())
			{
				rapidjson::Value objModeUpgrade(rapidjson::kObjectType);
				objModeUpgrade.CopyFrom(document["ModeUpgrade"], document.GetAllocator());
				if(objModeUpgrade.HasMember(MODE_UPGRADE_DIR) && objModeUpgrade[MODE_UPGRADE_DIR].IsString())
				{
					modeUpgrade[MODE_UPGRADE_DIR] = objModeUpgrade[MODE_UPGRADE_DIR].GetString();
				}
				if(objModeUpgrade.HasMember(MODE_UPGRADE_DETECT) && objModeUpgrade[MODE_UPGRADE_DETECT].IsString())
				{
					std::string fileName;
					auto it_dir = modeUpgrade.find(MODE_UPGRADE_DIR);
					if(it_dir != modeUpgrade.end())
					{
						fileName += it_dir->second;
						fileName += "/";
					}
					fileName += objModeUpgrade[MODE_UPGRADE_DETECT].GetString();
					DEBUG("\033[1m\033[36;40m<%s>(%d)  fileName:%s  \033[0m\n", __func__, __LINE__,fileName.c_str());
					if(!GetDetectVerFileData(tchkRes, fileName, tNewPack, tNewVer, modeUpgrade))
					{
						DEBUG("GetDetectVerFileData failed!\r\n");
						tchkRes = CHK_VER_RES_VERINFOERROR;
						curl_easy_cleanup(pCurl);
						return false;
					}
				}
			}
			else
		#endif
			{
 				if(document.HasMember("FirmwareVersion") && document["FirmwareVersion"].IsString())
				{
					tNewVer = document["FirmwareVersion"].GetString();
				}

				if(document.HasMember("FirmwarePack") && document["FirmwarePack"].IsString())
				{
					tNewPack = document["FirmwarePack"].GetString();
				}
			}
		}	 
	}

	if(modeUpgrade.empty() && (tNewVer.empty() || tNewPack.empty()))
	{
		DEBUG("Get Upgrade Fireware version info failed: FirewareNewVersion(%s),upgrNewPackName(%s)!\r\n", 
			tNewVer.empty()?"empty":tNewVer.c_str(),
			tNewPack.empty()?"empty":tNewPack.c_str());
		tchkRes = CHK_VER_RES_VERINFOERROR;
		curl_easy_cleanup(pCurl);
		return false;
	}

	curl_easy_cleanup(pCurl);
	return true;
}

#ifdef _SUPPORT_COMPONENT_UPGRADE_
bool UpgradeBase::GetDetectVerFileData(ChkVerResult& tchkRes, const std::string& fileName, std::string& tNewPack, std::string& tNewVer, std::map<std::string, std::string>& modeUpgrade)
{
	CURL *pCurl = NULL;
	ChkVerCbInfo cbinfo;
	char jsonInfo[2048] = {0};
	componentDetectFilehHeader_t fileHead{};
	std::string tUrl, tUserPwd, tNewCurr, tNewP2P;
	CURLcode curlCode;
	rapidjson::Document document;

	pCurl = curl_easy_init();
	if(NULL == pCurl)
	{		
		DEBUG("curl_easy_init() called failed!\r\n");
		tchkRes = CHK_VER_RES_NETWORKERROR;
		return false;
	}

	tUrl = GetOnlineUpgradeURL(fileName);
	MakeLoginUPwd(tUserPwd);


	curl_easy_setopt(pCurl, CURLOPT_URL, tUrl.c_str());
	if(tUserPwd.size() > 1)
		curl_easy_setopt(pCurl, CURLOPT_USERPWD, tUserPwd.c_str());

	curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, dl_firewareVerinfo_cb);
	curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, &cbinfo);

	curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
	curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 60L);			
	curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 10L);

	curlCode = curl_easy_perform(pCurl);
	if(CURLE_OK != curlCode)
	{
		DEBUG("curl_easy_perform(%s) curlCode(%d) called failed: %s\r\n", 
						tUrl.c_str(), (int)curlCode, curl_easy_strerror(curlCode));
		tchkRes = CHK_VER_RES_NETWORKERROR;
		curl_easy_cleanup(pCurl);		
		return false;
	}

	rs_memcpy_s(&fileHead, sizeof(fileHead), cbinfo._databuf, sizeof(fileHead));
	 
	if(!CCipherManange::Instance()->SignVerify((unsigned char*)(cbinfo._databuf + sizeof(fileHead)), fileHead.sign, cbinfo._pos - sizeof(fileHead)))
	{
		DEBUG("RsaVerify failed!!!\r\n");
		curl_easy_cleanup(pCurl);
		return false;
	}

	 
	if(!CCipherManange::Instance()->RsaPublicDecryptData(cbinfo._databuf + sizeof(fileHead), jsonInfo, cbinfo._pos - sizeof(fileHead), fileHead.randkey))
	{
		DEBUG("sign_rsa_public_decrypt failed!!!\r\n");
		curl_easy_cleanup(pCurl);
		return false;
	}

	DEBUG("\033[1m\033[36;40m<%s>(%d)  jsonInfo:%s\033[0m\n", __func__, __LINE__,jsonInfo);
	
	 	
	if(document.Parse(jsonInfo).HasParseError())
	{
		DEBUG("Json document.Parse error!!!\r\n");
		tchkRes = CHK_VER_RES_VERINFOERROR;
		curl_easy_cleanup(pCurl);		
		return false;
	}

	if(document.HasMember("ModeUpgrade") && document["ModeUpgrade"].IsObject())
	{
		rapidjson::Value objModeUpgrade(rapidjson::kObjectType);
		objModeUpgrade.CopyFrom(document["ModeUpgrade"], document.GetAllocator());
		if(objModeUpgrade.HasMember(MODE_UPGRADE_APP) && objModeUpgrade[MODE_UPGRADE_APP].IsString())
		{
			std::string tApp = objModeUpgrade[MODE_UPGRADE_APP].GetString();
			size_t pos = tApp.find("V");
			if(pos != std::string::npos)
			{
				tNewVer = tApp.substr(pos, 7);
			}
			tNewPack = tApp;
			modeUpgrade[MODE_UPGRADE_APP] = tApp;
		}
		if(objModeUpgrade.HasMember(MODE_UPGRADE_UBOOT) && objModeUpgrade[MODE_UPGRADE_UBOOT].IsString())
		{
			modeUpgrade[MODE_UPGRADE_UBOOT] = objModeUpgrade[MODE_UPGRADE_UBOOT].GetString();
		}
		if(objModeUpgrade.HasMember(MODE_UPGRADE_KERNERL) && objModeUpgrade[MODE_UPGRADE_KERNERL].IsString())
		{
			modeUpgrade[MODE_UPGRADE_KERNERL] = objModeUpgrade[MODE_UPGRADE_KERNERL].GetString();
		}
		if(objModeUpgrade.HasMember(MODE_UPGRADE_ROOTFS) && objModeUpgrade[MODE_UPGRADE_ROOTFS].IsString())
		{
			modeUpgrade[MODE_UPGRADE_ROOTFS] = objModeUpgrade[MODE_UPGRADE_ROOTFS].GetString();
		}
		if(objModeUpgrade.HasMember(MODE_UPGRADE_WWW) && objModeUpgrade[MODE_UPGRADE_WWW].IsString())
		{
			modeUpgrade[MODE_UPGRADE_WWW] = objModeUpgrade[MODE_UPGRADE_WWW].GetString();
		}
		
	#if defined(_SDK_NT98525_)
		if(Upgrade::Instance()->m_isCHIP98528)
		{
			if(objModeUpgrade.HasMember(MODE_UPGRADE_LOADER_528) && objModeUpgrade[MODE_UPGRADE_LOADER_528].IsString())
			{
				modeUpgrade[MODE_UPGRADE_LOADER] = objModeUpgrade[MODE_UPGRADE_LOADER_528].GetString();
			}
			if(objModeUpgrade.HasMember(MODE_UPGRADE_FDT_528) && objModeUpgrade[MODE_UPGRADE_FDT_528].IsString())
			{
				modeUpgrade[MODE_UPGRADE_FDT] = objModeUpgrade[MODE_UPGRADE_FDT_528].GetString();
			}
		}
		else
	#endif
		{
			if(objModeUpgrade.HasMember(MODE_UPGRADE_LOADER) && objModeUpgrade[MODE_UPGRADE_LOADER].IsString())
			{
				modeUpgrade[MODE_UPGRADE_LOADER] = objModeUpgrade[MODE_UPGRADE_LOADER].GetString();
			}
			if(objModeUpgrade.HasMember(MODE_UPGRADE_FDT) && objModeUpgrade[MODE_UPGRADE_FDT].IsString())
			{
				modeUpgrade[MODE_UPGRADE_FDT] = objModeUpgrade[MODE_UPGRADE_FDT].GetString();
			}
		}
	
		if(objModeUpgrade.HasMember(MODE_UPGRADE_RANDOMKEY) && objModeUpgrade[MODE_UPGRADE_RANDOMKEY].IsString())
		{
			modeUpgrade[MODE_UPGRADE_RANDOMKEY] = objModeUpgrade[MODE_UPGRADE_RANDOMKEY].GetString();
		}
	}
	else
	{
		DEBUG("Get Upgrade Component Version info failed!\r\n");
		tchkRes = CHK_VER_RES_VERINFOERROR;
		curl_easy_cleanup(pCurl);
		return false;
	}
	
	curl_easy_cleanup(pCurl);
	return true;
}
#endif

bool UpgradeBase::GetNewFirewarePackSize(const std::string& newPackName, unsigned int& packSize)
{
	CURL *pCurl = NULL;
	std::string tUrl;
	std::string tUserPwd;
	CURLcode curlCode;
	RS_DOUBLE filesize = 0.0;

	pCurl = curl_easy_init();
	if(NULL == pCurl)
	{		
		DEBUG("curl_easy_init() called failed!\r\n");		
		return false;
	}

	tUrl = GetOnlineUpgradeURL(newPackName);
	MakeLoginUPwd(tUserPwd);
	
	curl_easy_setopt(pCurl, CURLOPT_URL, tUrl.c_str());
	if(tUserPwd.size() > 1)
		curl_easy_setopt(pCurl, CURLOPT_USERPWD, tUserPwd.c_str());
	
	curl_easy_setopt(pCurl, CURLOPT_NOBODY, 1L);

	curl_easy_setopt(pCurl, CURLOPT_FILETIME, 1L);
	curl_easy_setopt(pCurl, CURLOPT_HEADER, 0L);

	curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
	curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 60L);		 	
	curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 10L);

	curlCode = curl_easy_perform(pCurl);
	if(CURLE_OK != curlCode)
	{
		DEBUG("curl_easy_perform(%s)  curlCode(%d) called failed: %s\r\n", 
				tUrl.c_str(), (int)curlCode, curl_easy_strerror(curlCode));
		curl_easy_cleanup(pCurl);		
		return false;
	}

	curlCode = curl_easy_getinfo(pCurl, CURLINFO_CONTENT_LENGTH_DOWNLOAD, &filesize);
	if(CURLE_OK == curlCode && filesize>0.0)
	{
		DEBUG("GetNewFirewarePackSize [%s] size: %d\r\n", newPackName.c_str(),
				(int)filesize);
		packSize = (unsigned int)filesize;
		curl_easy_cleanup(pCurl);
		return true;
	}
	else
	{
		DEBUG("curl_easy_getinfo CURLINFO_CONTENT_LENGTH_DOWNLOAD error: %s\r\n",
				curl_easy_strerror(curlCode));
	}

	curl_easy_cleanup(pCurl);
	return false;
}

size_t UpgradeBase::dl_firewarePackInfo_cb(void *buffer, size_t size, size_t nmemb, void* pContext)
{
	unsigned int tlen=0, tfree=0;
	OnlineUpgrade *pftp = NULL;
	DlCbInfo *pInfo = NULL;

	pftp = (OnlineUpgrade *)pContext;
	pInfo = &pftp->_cbinfo;
	
	tlen = size*nmemb;
	tfree = pInfo->_bufsz - pInfo->_pos;
	if(tlen>=tfree)
	{
		DEBUG("dl_firewarePackInfo_cb called failed: tlen(%d)>tfree(%d)\r\n",
				tlen, tfree);
		return 0;
	}
	
	rs_memcpy_s(pInfo->_pDatabuf+pInfo->_pos, tlen, buffer, tlen);
	pInfo->_pos += tlen;
	if(NULL != pftp->GetDlHandle())
	{
		pftp->GetDlHandle()->UpdateDlNowSize(pInfo->_pos);
	}
		
	return tlen;
}

size_t UpgradeBase::dl_firewareHeadData_cb(void *buffer, size_t size, size_t nmemb, void* pContext)
{
	unsigned int tlen=0, tfree=0;
	OnlineUpgrade *pftp = NULL;
	DlCbInfo *pInfo = NULL;

	pftp = (OnlineUpgrade *)pContext;
	pInfo = &pftp->_cbinfo;
	
	tlen = size*nmemb;
	tfree = pInfo->_bufsz - pInfo->_pos;
	if(tlen>=tfree)
	{
		DEBUG("dl_firewareHeadData_cb called failed<%d>/<%d>: tlen(%d)>tfree(%d)\r\n",
				pInfo->_bufsz, pInfo->_pos, tlen, tfree);
		return 0;
	}
	
	rs_memcpy_s(pInfo->_pDatabuf+pInfo->_pos, tlen, buffer, tlen);
	pInfo->_pos += tlen;
		
	return tlen;
}


size_t UpgradeBase::ftp_headerinfo_cb(void *ptr, size_t size, size_t nmemb, void* pContext)
{
	int res = 0;
	unsigned int dl_sz = 0;
	OnlineUpgrade *pftp = NULL;

	pftp = (OnlineUpgrade *)pContext;
	res = sscanf((const char*)ptr, "213 %u\n", &dl_sz);
	if(res)
	{
		if(NULL != pftp->GetDlHandle())
		{
			pftp->GetDlHandle()->UpdateDlState(DL_ST_DOWNLOADING);
			pftp->GetDlHandle()->UpdateDlTotalSize(dl_sz);
			pftp->_cbinfo._packsz = dl_sz;
		}
	}
	
	return size*nmemb;
}

bool UpgradeBase::GetDownloadHeadData(const std::string& upgrPackName, unsigned char* headbuf, unsigned int headsz)
{
	CURL *pCurl = NULL;	
	std::string tUrl;
	std::string tUserPwd;
	CURLcode curlCode;
	bool bHandleOk = true;
	struct timespec stStartTime {}, stCurTime {};
	_cbinfo._pos = 0;

	
	clock_gettime(CLOCK_MONOTONIC, &stStartTime);
	CDEBUG(DBG_COLOR_YELLOW, "UpgradePack(%s) Start to download UpgradeFileHeadInfo ...", upgrPackName.c_str());

	while(1)
	{
		if(bHandleOk == false)
		{
		   
		   clock_gettime(CLOCK_MONOTONIC, &stCurTime);
		   if(stCurTime.tv_sec - stStartTime.tv_sec >= 3*60)
		   {
			   CDEBUG(DBG_COLOR_RED, "Download UpgradeFileHeadInfo retry timeout");
			   break;
		   }
		   
		   
		   sleep(1);
		}

		bHandleOk = false;
		char upgradeHead[UPGRADE_HEAD_SIZE+1] = {0};
		std::string strSizeRange = boost::str(boost::format("0-%1%") % ((UPGRADE_HEAD_SIZE) - 1));
		//std::cout<< "strSizeRange:" << strSizeRange << " _cbinfo._pos:"<<_cbinfo._pos<< " _cbinfo._bufsz:"<<_cbinfo._bufsz<<endl; 
		CURL *pCurl = curl_easy_init();
		if(NULL == pCurl)
		{
		   CDEBUG(DBG_COLOR_RED, "curl_easy_init failed");
		   continue;
		}
	   
		tUrl = GetOnlineUpgradeURL(upgrPackName);
		MakeLoginUPwd(tUserPwd);

	  	
		curl_easy_setopt(pCurl, CURLOPT_URL, tUrl.c_str());
		if(tUserPwd.size() > 1)
			curl_easy_setopt(pCurl, CURLOPT_USERPWD, tUserPwd.c_str());			   
		curl_easy_setopt(pCurl, CURLOPT_RANGE, strSizeRange.c_str());	   
		curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, dl_firewareHeadData_cb);	
		curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, (void *)this); 			
		curl_easy_setopt(pCurl, CURLOPT_NOPROGRESS, 1L); 				   
		
		curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L);					   
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L); 			   
		curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 30L);					   
		curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 15L);			   
		if(_cbinfo._pos > 0)
		{
			curl_easy_setopt(pCurl, CURLOPT_RESUME_FROM_LARGE, (curl_off_t)_cbinfo._pos);	
		}

		CURLcode CurlCode = curl_easy_perform(pCurl);
		curl_easy_cleanup(pCurl);
		if(CURLE_OK != CurlCode)
		{
			CDEBUG(DBG_COLOR_RED, "CURLcode :%d",CurlCode);
		   continue;
		}
	   	rs_memcpy_s(headbuf, headsz, _cbinfo._pDatabuf, _cbinfo._pos);

		bHandleOk = true;
		break;
	}

	if(bHandleOk == false)
	{
        _handle->UpdateDlState(DL_ST_DL_FAILURE);
		_handle->UpdateDlResult(DLUPGD_RES_DOWNLOAD_FAILED);
		return false;
	}
	
	return true;
}

bool UpgradeBase::DownloadNewUpgrPack(const std::string& upgrPackName, unsigned int upgrPackSize)
{
	CURL *pCurl = NULL;	
	std::string tUrl;
	std::string tUserPwd;
	CURLcode curlCode;
	bool bHandleOk = true;
	struct timespec stStartTime {}, stCurTime {};
	_cbinfo._pos = 0;
	
	clock_gettime(CLOCK_MONOTONIC, &stStartTime);
	DEBUG("UpgradePack(%s) packSize(%d) download Start,StartTime:%d ...\r\n", upgrPackName.c_str(), upgrPackSize,stStartTime.tv_sec);

	while(1)
	{
		if(bHandleOk == false)
		{
			
			clock_gettime(CLOCK_MONOTONIC, &stCurTime);
			DEBUG("stCurTime:%d", stCurTime.tv_sec);
			if(stCurTime.tv_sec - stStartTime.tv_sec >= 15*60)
			{
				DEBUG("Download upgrade file retry timeout");
				break;
			}
			
			sleep(1);
		}
		bHandleOk = false;

		pCurl = curl_easy_init();
		if(NULL == pCurl)
		{		
			DEBUG("curl_easy_init() called failed!\r\n");
			_handle->UpdateDlResult(DLUPGD_RES_DOWNLOAD_FAILED);
			return false;
		}

		if(NULL != GetDlHandle())
		{
			GetDlHandle()->UpdateDlState(DL_ST_DOWNLOADING);
			GetDlHandle()->UpdateDlTotalSize(upgrPackSize);
			_cbinfo._packsz = upgrPackSize;
		}

		tUrl = GetOnlineUpgradeURL(upgrPackName);
		MakeLoginUPwd(tUserPwd);

		
		curl_easy_setopt(pCurl, CURLOPT_URL, tUrl.c_str());
		if(tUserPwd.size() > 1)
			curl_easy_setopt(pCurl, CURLOPT_USERPWD, tUserPwd.c_str());

		curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, dl_firewarePackInfo_cb);
		curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, (void *)this);

#if 0
		curl_easy_setopt(pCurl, CURLOPT_HEADERFUNCTION, ftp_headerinfo_cb);
	    curl_easy_setopt(pCurl, CURLOPT_HEADERDATA, (void *)this);
#endif

		curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
		curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); 
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
		curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 30L);
		curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 15L);  

		if(_cbinfo._pos > 0)
		{
			curl_easy_setopt(pCurl, CURLOPT_RESUME_FROM_LARGE, (curl_off_t)_cbinfo._pos);	
		}

		curlCode = curl_easy_perform(pCurl);
		curl_easy_cleanup(pCurl);
		if(CURLE_OK == curlCode)
		{
			DEBUG("_pos:%d", _cbinfo._pos);
			
			if(_cbinfo._pos != upgrPackSize)
			{
				DEBUG("Size not match, _pos = %u, upgrPackSize = %d", _cbinfo._pos, upgrPackSize);
                continue;
            }	
		}
		else
    	{
            continue;
    	}

		bHandleOk = true;
        break;
	}

	if(bHandleOk == false)
    {
        _handle->UpdateDlState(DL_ST_DL_FAILURE);
		_handle->UpdateDlResult(DLUPGD_RES_DOWNLOAD_FAILED);
		return false;
    }
	
	DEBUG("UpgradePack(%s) packSize(%d) download Finish ...\r\n", 
			upgrPackName.c_str(), upgrPackSize);
	_handle->UpdateDlState(DL_ST_DL_FINISH);

	sleep(2);
	return true;
}


