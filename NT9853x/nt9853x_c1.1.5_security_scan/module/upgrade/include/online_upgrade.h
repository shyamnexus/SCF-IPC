#ifndef __FTP_UPGRADE_H__
#define __FTP_UPGRADE_H__

#include <string>
#include <vector>
#include "rs_securec.h"
#include "upgrade_common.h"
#include <map>
#include "commonenum.h"
#ifdef _SUPPORT_COMPONENT_UPGRADE_
#include "rapidjson/document.h"
#endif
//#define FW_VER_FILE "UpgradeHistory.info"
//#define UPGRADE_HEAD_SIZE 		3*1024

#if defined(_SDK_SC339G_128M_)
	#define ChipVerFlag "VC21"
#elif defined(_SDK_SC338G_128M_)
	#define ChipVerFlag "VC24"
#elif defined(_SDK_SC335X_16M_)
	#define ChipVerFlag "VC25"
#elif defined(_SDK_SC327DE_128M_)
	#define ChipVerFlag "VC18"
#elif defined(_SDK_SC338Q_64M_)
	#define ChipVerFlag "VC26"
#elif defined(_SDK_SC30KQ_128M_)
	#define ChipVerFlag "VC31"
#elif defined(_SDK_SC30KD_64M_)
	#define ChipVerFlag "VC36"
#elif defined(_SDK_NT98528_)
	#ifdef __RS_DOME__
		#define ChipVerFlag "VC40"
    #elif defined(_SUPPORT_THERMAL_)
		#define ChipVerFlag "VC45"
	#else
		#define ChipVerFlag "VC27"
	#endif
#elif defined(_SDK_NT98525_)
	#ifdef __RS_DOME__
		#define ChipVerFlag "VC35"
	#else
		#define ChipVerFlag "VC34"
	#endif
#elif defined(_SDK_NT98529_)
	#ifdef __RS_DOME__
		#define ChipVerFlag "VC43"
	#else
		#define ChipVerFlag "VC30"
	#endif
#elif defined(__PLATFORM_AX620__)
	#define ChipVerFlag "VC42"
#elif defined(_SDK_SC369G_128M_)
	#define ChipVerFlag "VC44"
#elif defined(__PLATFORM_NT9856X__)
	#define ChipVerFlag "VC39"
#elif defined(_SDK_SC379G_128M_)
	#ifdef __RS_DOME__
		#define ChipVerFlag "VC46"
	#elif defined(_SUPPORT_THERMAL_)
		#define ChipVerFlag "VC47"
	#endif
#elif defined(__PLATFORM_NT9853X__)
	#ifdef _SDK_NT98539_
		#define ChipVerFlag "VC49"
	#elif defined(_SDK_NT98538_)
		#define ChipVerFlag "VC50"
	#elif defined(_SDK_NT98539_E8G_)
		#define ChipVerFlag "VC51"
	#endif
#else
	#define ChipVerFlag "VC1"
#endif

#define CheckServerUpgradeInterval 24*60*60*1000 //ms
#ifdef _SUPPORT_COMPONENT_UPGRADE_
#define MODE_UPGRADE_DIR	 	"Directory"
#define MODE_UPGRADE_UBOOT		"Uboot"
#define MODE_UPGRADE_KERNERL	"Kernel"
#define MODE_UPGRADE_ROOTFS		"Rootfs"
#define MODE_UPGRADE_APP		"Application"
#define MODE_UPGRADE_WWW		"WWW"
#define MODE_UPGRADE_LOADER		"Loader"
#define MODE_UPGRADE_FDT		"Fdt"
#define MODE_UPGRADE_ATF		"Atf"
#define MODE_UPGRADE_RANDOMKEY	"RandomKey"
#define MODE_UPGRADE_DETECT		"ComponentDetectFile"
#if defined(_SDK_NT98525_)
#define MODE_UPGRADE_LOADER_528	"Loader_528"
#define MODE_UPGRADE_FDT_528	"Fdt_528"
#endif
#endif

namespace dlupgrade
{
	enum DownloadState
	{
		DL_ST_UNDEF = 0,
		DL_ST_START,
		DL_ST_VERCHK,
		DL_ST_DL_PREPARE,
		DL_ST_DL_START,
		DL_ST_DOWNLOADING,
		DL_ST_DL_FINISH,
		DL_ST_DL_FAILURE,
		DL_ST_UPGRADING,
		DL_ST_UPGR_FINISH,
		DL_ST_UPGR_FAILURE,
		DL_ST_MAX
	};

	enum ChkVerResult
	{
		CHK_VER_RES_OK_UPGRADE=0,
		CHK_VER_RES_TIMEOUT=1,
		CHK_VER_RES_NETWORKERROR,
		CHK_VER_RES_VERINFOERROR,
		CHK_VER_RES_CHECKERROR,
		CHK_VER_RES_NO_NEWVER,
		CHK_VER_RES_MAX
	};

	enum DlUpgradeResult
	{
		DLUPGR_RES_OK=0,
		DLUPGR_RES_VERCHK_FAILED,
		DLUPGR_RES_PACKSIZE_FAILED,
		DLUPGR_RES_PACKSZ_TOOLARGE,
		DLUPGD_RES_MALLOC_MEM_ERROR,
		DLUPGD_RES_DOWNLOAD_FAILED,
		DLUPGD_RES_MAX
	};

	struct ResState2Web
	{
		char inner[32];
		char web[32];
	};
	
	void ChkverRes2string(ChkVerResult res, std::string& resStr, std::string& webStr);
	void DLState2string(DownloadState st, std::string& stStr);
	void DlUpgrRes2string(DlUpgradeResult res, std::string& stStr, std::string& webStr);

	const char *GetLocalAppVerison();
	std::string GetLocalP2P();
	std::string GetLocalCloudId();
	void ExtractDigits(std::string &extract_str);
	bool ParseVersion(const char*pstrVer, std::vector<std::string>& vecVer);
	bool CompareFirewareVersion(ChkVerResult& chkRes, const char* ploaclVer, const char *premoteVer);
	std::string SubStrVersionDate(std::string verStr, std::string dstChar, int len);
#ifdef _SUPPORT_COMPONENT_UPGRADE_
	bool CompareComponentVersion(std::map<std::string, std::string> componentUpgrade, std::map<std::string, std::string>& newVerComponent);
#endif
	bool IfAssignVersion(ChkVerResult& chkRes, const char* ploaclVer, const char *premoteVer);
    bool IfAssignP2P(ChkVerResult& chkRes, std::string ploaclP2P, std::string premoteP2P);
	bool IfAssignCloudId(ChkVerResult& chkRes, std::string ploaclCloudId, std::string premoteCloudId);
	class DownloadHandle
	{
	public:				
		virtual ~DownloadHandle()	{}

		virtual bool UpdateDlState(DownloadState dl_st) = 0;
		virtual bool UpdateDlResult(DlUpgradeResult res) = 0;
		virtual bool UpdateDlTotalSize(unsigned int total_sz) = 0;
		virtual bool UpdateDlNowSize(unsigned int download_nowsz) = 0;
	};
	
	class UpgradeBase
	{
		struct DlCbInfo
		{
			char *_pDatabuf;
			unsigned int _bufsz;
			unsigned int _packsz;
			unsigned int _pos;	//�����ļ����ȣ��������ֽ�����		

			DlCbInfo():_pDatabuf(NULL),_bufsz(0),_packsz(0),_pos(0)
			{
			}
		};

		struct ChkVerCbInfo
		{
			char _databuf[4096];
			unsigned _dbufsz;
			unsigned _pos;

			ChkVerCbInfo():_dbufsz(0), _pos(0)
			{
				_dbufsz = sizeof(_databuf);
				rs_memset_s(_databuf, _dbufsz, 0, _dbufsz);
			}
		};

	public:
		UpgradeBase(const std::string& userName, const std::string& userPwd, const std::string& filePath):
					_userName(userName),_userPwd(userPwd),_filePath(filePath),_handle(NULL)
		{}
				
		virtual ~UpgradeBase() {}	

		void GetCurrentSupportLanguages(std::map<Language_E, std::string> &mapCurSupportLangs);
		bool GetNewFirewareVerinfo(ChkVerResult& tchkRes, std::string& tNewVer, std::string& tNewPack,
							int& tNewGrade, std::map<std::string, std::string>& modeUpgrade,
							std::map<std::string, std::string>& mapLangTips);
	#ifdef _SUPPORT_COMPONENT_UPGRADE_
		bool GetDetectVerFileData(ChkVerResult& tchkRes, const std::string& fileName, std::string& tNewPack, std::string& tNewVer, std::map<std::string, std::string>& modeUpgrade);
	#endif
		bool GetNewFirewarePackSize(const std::string& newPackName, unsigned int& packSize);
		bool GetDownloadHeadData(const std::string& upgrPackName, unsigned char* headbuf, unsigned int headsz);
		bool DownloadNewUpgrPack(const std::string& upgrPackName, unsigned int upgrPackSize);

		void SetHandle(DownloadHandle *pHandle) {_handle = pHandle;}
		void SetDownloadCbinfo(char* pdatabuf, unsigned int buf_sz)
		{
			_cbinfo._pDatabuf = pdatabuf;
			_cbinfo._bufsz = buf_sz;
		}
		DownloadHandle* GetDlHandle() {return _handle;}

		std::string _userName;
		std::string _userPwd;
		std::string _filePath;
		
	public:
		DlCbInfo _cbinfo;
			
	private:
		static size_t dl_firewareVerinfo_cb(void *buffer, size_t size, size_t nmemb, void* pContext);
		static size_t dl_firewarePackInfo_cb(void *buffer, size_t size, size_t nmemb, void* pContext);
		static size_t ftp_headerinfo_cb(void *ptr, size_t size, size_t nmemb, void* pContext);
		static size_t dl_firewareHeadData_cb(void *buffer, size_t size, size_t nmemb, void* pContext);
			
		void MakeLoginUPwd(std::string& uPwd);
		DownloadHandle* _handle;		
	};

	class OnlineUpgrade: public UpgradeBase
	{
		public:
			OnlineUpgrade(const std::string& userName, const std::string& userPwd, const std::string& filePath):
						UpgradeBase(userName, userPwd, filePath)
			{}
			virtual ~OnlineUpgrade() {}

	};
}

#endif
