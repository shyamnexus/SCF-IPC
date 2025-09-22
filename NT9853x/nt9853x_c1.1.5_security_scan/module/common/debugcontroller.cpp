#include "debugcontroller.h"

#if defined(DEBUG_CONTROLLER)

DebugController *DebugController::sInstance = NULL;

DebugController *DebugController::instance()
{
	if(sInstance == NULL)
		sInstance = new DebugController();
	return sInstance;
}

DebugController::DebugController()
{
	memset(mData, 0, sizeof(mData));
}

#endif

////////////////////////////////////////////////////////////////////////////////
#include <sys/stat.h>
#include <sgstringlist.h>
#include "systemclock.h"
#include "aitools.h"
//#include "comm_funcs.h"
//#include "intf_base.h"
#include "netlib.h"

void setDebugLogLevel(int level)
{
    setAppLogLevel(level);
    setNetlibLogLevel(level, true);
    setNetlibLogLevel(level, false);
    setRfsLogLevel(level);

    DEBUG("[APP]: debug level set to %d.\n", level);
}

void setRecmLogLevel(int level)
{
    DEBUG("[APP] [RECM]: App log level set to %d.\n", level);
}

void setAppLogLevel(int level)
{
    DEBUG("[APP]: App log level set to %d.\n", level);
}

void setNetlibLogLevel(int level, bool bIsHttp)
{
	#if 0
	if (bIsHttp) {
		if (level < DBG_LEVEL_ERR)
			rs_http_client::print_set_get(LEVE_RSHTTPC_CLOSE);
		else if (level < DBG_LEVEL_INFO)
			rs_http_client::print_set_get(LEVE_RSHTTPC_ERR);
		else if (level < DBG_LEVEL_TRACE)
			rs_http_client::print_set_get(LEVE_RSHTTPC_INFO);
		else
			rs_http_client::print_set_get(LEVE_RSHTTPC_DGB);

		DEBUG("[APP]: Http net lib log level set to %d.\n", level);
	} else {
	#endif
	if (!bIsHttp) {
		if (level < DBG_LEVEL_ERR)
			rs_private_oldnet::print_set_get(LEVE_RSHTTPC_CLOSE);
		else if (level < DBG_LEVEL_INFO)
			rs_private_oldnet::print_set_get(LEVE_RSHTTPC_ERR);
		else if (level < DBG_LEVEL_TRACE)
			rs_private_oldnet::print_set_get(LEVE_RSHTTPC_INFO);
		else
			rs_private_oldnet::print_set_get(LEVE_RSHTTPC_DGB);

		DEBUG("[APP]: Private net lib log level set to %d.\n", level);
	}
	
}

void setRfsLogLevel(int level)
{
#if 0
	if (level < DBG_LEVEL_DEBUG)
		rfs_set_gdb_level(0);
	else if (level < DBG_LEVEL_TRACE)
		rfs_set_gdb_level(1);
	else
		rfs_set_gdb_level(2);
#endif
	DEBUG("[APP]: Rfs log level set to %d.\n", level);

}

SysDumper* SysDumper::m_pInstance = NULL;
SysDumper *SysDumper::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new SysDumper;
    }

    return m_pInstance;
}


SysDumper &SysDumper::dp()
{
    static SysDumper _dp;
    return _dp;
}

bool SysDumper::getFisheyeMaxSize(int &outW, int &outH) const
{
    if (!mFisheyeCfg.enabled || mFisheyeCfg.maxWidth <= 0 || mFisheyeCfg.maxHeight <= 0)
        return false;

    outW = mFisheyeCfg.maxWidth;
    outH = mFisheyeCfg.maxHeight;
    return true;
}

bool SysDumper::getFisheyeScaledSize(int &outW, int &outH) const
{
    if (!mFisheyeCfg.enabled || mFisheyeCfg.scaledWidth <= 0 || mFisheyeCfg.scaledHeight <= 0)
        return false;

    outW = mFisheyeCfg.scaledWidth;
    outH = mFisheyeCfg.scaledHeight;
    return true;
}

SysDumper::SysDumper()
{
    SystemClock::addSecNotify(std::bind(&SysDumper::_check, this));
}

void SysDumper::_check()
{
    if (!_exist("/var/debug"))
        return;

	#if 0
    _parsePreviewCfg();
    _parseStreamCfg();
    _parseAiDataCfg();
    _parseWatchdogCfg();
    _parseFisheyeCfg();
	#endif

	_parseDbgLevelCfg();
}

void SysDumper::_parseDbgLevelCfg()
{
    if (_exist(mDbgLevelCfg.fileName.c_str())) {
        struct stat st;
        if (::stat(mDbgLevelCfg.fileName.c_str(), &st) != 0)
            return;

        if (st.st_mtim.tv_sec == mDbgLevelCfg.modifySecs)
            return;

        mDbgLevelCfg.modifySecs = st.st_mtim.tv_sec;

        SharedCArray dat(AiTools::readFile(mDbgLevelCfg.fileName));
        if (dat.isEmpty())
            return;

        bool bFound = false;
        SGString s(dat.constData());
        SGStringList args(s.simplified().split(' ', SGString::SkipEmptyParts));
        for (int i = 0; i < args.size(); i++) {
            const SGString &arg = args[i].simplified();
            if (arg.contains("app")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    setAppLogLevel(val.toInt());
                    bFound = true;
                }
            } else if (arg.contains("recm")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    setRecmLogLevel(val.toInt());
                    bFound = true;
                }
            } else if (arg.contains("http_net")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    setNetlibLogLevel(val.toInt(), true);
                    bFound = true;
                }
            } else if (arg.contains("private_net")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    setNetlibLogLevel(val.toInt(), false);
                    bFound = true;
                }
            } else if (arg.contains("rfs")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    setRfsLogLevel(val.toInt());
                    bFound = true;
                }
            }
        }

        if (!bFound) {
            DEBUG("[%s], only support app, http_net, private_net, rfs !!! @@@\n",
                   mDbgLevelCfg.fileName.c_str());
        }
    }
}

#if 0
void SysDumper::_parsePreviewCfg()
{
    if (_exist(mPreviewDp.fileName.c_str())) {
        struct stat st;
        if (::stat(mPreviewDp.fileName.c_str(), &st) != 0)
            return;

        if (st.st_mtim.tv_sec == mPreviewDp.modifySecs)
            return;

        mPreviewDp.modifySecs = st.st_mtim.tv_sec;

        SharedCArray dat(AiTools::readFile(mPreviewDp.fileName));
        if (dat.isEmpty())
            return;

        SGString s(dat.constData());
        SGStringList args(s.simplified().split(' ', SGString::SkipEmptyParts));
        for (int i = 0; i < args.size(); i++) {
            const SGString &arg = args[i].simplified();
            if (arg.contains("guiId")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mPreviewDp.guiId = val.toInt();
                }
            } else if (arg.contains("chn")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mPreviewDp.chn = val.toInt();
                }
            } else if (arg.contains("showCtrl")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mPreviewDp.showCtrl = val.toInt();
                }
            } else if (arg.contains("showFrame")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mPreviewDp.showFrame = val.toInt();
                }
            }
        }

        mPreviewDp.enabled = true;

        DEBUG("[%s], enabled=%d, guiId=%d, chn=%d, showCtrl=%d, showFrame=%d @@@\n",
               mPreviewDp.fileName.c_str(), mPreviewDp.enabled, mPreviewDp.guiId,
               mPreviewDp.chn, mPreviewDp.showCtrl, mPreviewDp.showFrame);
    } else {
        mPreviewDp.reset();
    }
}

void SysDumper::_parseStreamCfg()
{
    if (_exist(mStreamDp.fileName.c_str())) {
        struct stat st;
        if (::stat(mStreamDp.fileName.c_str(), &st) != 0)
            return;

        if (st.st_mtim.tv_sec == mStreamDp.modifySecs)
            return;

        mStreamDp.modifySecs = st.st_mtim.tv_sec;

        SharedCArray dat(AiTools::readFile(mStreamDp.fileName));
        if (dat.isEmpty())
            return;

        SGString s(dat.constData());
        SGStringList args(s.simplified().split(' ', SGString::SkipEmptyParts));
        for (int i = 0; i < args.size(); i++) {
            const SGString &arg = args[i].simplified();
            if (arg.contains("chn")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mStreamDp.chn = val.toInt();
                }
            } else if (arg.contains("type")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mStreamDp.type = val.toInt();
                }
            } else if (arg.contains("showAudio")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mStreamDp.showAudio = val.toInt();
                }
            } else if (arg.contains("showVideo")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mStreamDp.showVideo = val.toInt();
                }
            } else if (arg.contains("showMeta")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mStreamDp.showMeta = val.toInt();
                }
            } else if (arg.contains("saveMeta")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mStreamDp.saveMeta = val.toInt();
                }
            } else if (arg.contains("metaSavePath")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mStreamDp.metaSavePath = val.toUtf8().constData();
                }
            }
        }

        mStreamDp.enabled = true;

        DEBUG("[%s], enabled=%d, chn=%d, type=%d, showAudio=%d, showVideo=%d, showMeta=%d, "
               "saveMeta=%d, metaSavePath=(%s) @@@\n", mStreamDp.fileName.c_str(),
               mStreamDp.enabled, mStreamDp.chn, mStreamDp.type, mStreamDp.showAudio,
               mStreamDp.showVideo, mStreamDp.showMeta, mStreamDp.saveMeta,
               mStreamDp.metaSavePath.c_str());
    } else {
        mStreamDp.reset();
    }
}

void SysDumper::_parseAiDataCfg()
{
    if (_exist(mAIDataDp.fileName.c_str())) {
        struct stat st;
        if (::stat(mAIDataDp.fileName.c_str(), &st) != 0)
            return;

        if (st.st_mtim.tv_sec == mAIDataDp.modifySecs)
            return;

        mAIDataDp.modifySecs = st.st_mtim.tv_sec;

        SharedCArray dat(AiTools::readFile(mAIDataDp.fileName));
        if (dat.isEmpty())
            return;

        SGString s(dat.constData());
        SGStringList args(s.simplified().split(' ', SGString::SkipEmptyParts));
        for (int i = 0; i < args.size(); i++) {
            const SGString &arg = args[i].simplified();
            if (arg.contains("chn")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.chn = val.toInt();
                }
            } else if (arg.contains("type")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.type = val.toInt();
                }
            } else if (arg.contains("showMetaData")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.showMetaData = val.toInt();
                }
            } else if (arg.contains("showSnapedFace")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.showSnapedFace = val.toInt();
                }
            } else if (arg.contains("showSnapedObj")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.showSnapedObj = val.toInt();
                }
            } else if (arg.contains("showSnapedPlate")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.showSnapedPlate = val.toInt();
                }
            } else if (arg.contains("showSnapedFt")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.showSnapedFt = val.toInt();
                }
            } else if (arg.contains("showCalcedFt")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.showCalcedFt = val.toInt();
                }
            } else if (arg.contains("showRTCompare")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.showRTCompare = val.toInt();
                }
            } else if (arg.contains("testMode")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mAIDataDp.testMode = val.toInt();
                }
            }
        }

        mAIDataDp.enabled = true;

        DEBUG("[%s], enabled=%d, chn=%d, type=%d, showMetaData=%d, showSnapedFace=%d, showSnapedObj=%d, "
               "showSnapedPlate=%d, showSnapedFt=%d, showCalcedFt=%#x, showRTCompare=%d, testMode=%d @@@\n",
               mAIDataDp.fileName.c_str(), mAIDataDp.enabled, mAIDataDp.chn, mAIDataDp.type, mAIDataDp.showMetaData,
               mAIDataDp.showSnapedFace, mAIDataDp.showSnapedObj, mAIDataDp.showSnapedPlate, mAIDataDp.showSnapedFt,
               mAIDataDp.showCalcedFt, mAIDataDp.showRTCompare, mAIDataDp.testMode);
    } else {
        mAIDataDp.reset();
    }
}

void SysDumper::_parseWatchdogCfg()
{
    if (_exist(mWatchdogCfg.fileName.c_str())) {
        struct stat st;
        if (::stat(mWatchdogCfg.fileName.c_str(), &st) != 0)
            return;

        if (st.st_mtim.tv_sec == mWatchdogCfg.modifySecs)
            return;

        mWatchdogCfg.modifySecs = st.st_mtim.tv_sec;

        SharedCArray dat(AiTools::readFile(mWatchdogCfg.fileName));
        if (dat.isEmpty())
            return;

        bool bFound = false;
        SGString s(dat.constData());
        SGStringList args(s.simplified().split(' ', SGString::SkipEmptyParts));
        for (int i = 0; i < args.size(); i++) {
            const SGString &arg = args[i].simplified();
            if (arg.contains("open")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    bFound = true;
                    SGString val = arg.mid(vPos + 1);
                    bool bOpen = val.toInt();
                    if (bOpen)
                        hi_api_wdt_open();
                    else
                        hi_api_wdt_close();

                    DEBUG("[%s], watchdog open=%d @@@\n", mWatchdogCfg.fileName.c_str(), bOpen);
                }
            } else if (arg.contains("enable")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    bFound = true;
                    SGString val = arg.mid(vPos + 1);
                    bool bEnable = val.toInt();
                    if (bEnable) {
                        hi_api_wdt_enble();
                        hi_api_wdt_feed_wdt();
                    } else {
                        hi_api_wdt_disable();
                    }
                    DEBUG("[%s], watchdog enable=%d @@@\n", mWatchdogCfg.fileName.c_str(), bEnable);
                }
            } else if (arg.contains("timeout")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    bFound = true;
                    SGString val = arg.mid(vPos + 1);
                    int timeout = val.toInt();
                    hi_api_wdt_settimeout(timeout * 1000);
                    DEBUG("[%s], watchdog timout=%ds @@@\n", mWatchdogCfg.fileName.c_str(), timeout);
                }
            }
        }

        if (!bFound) {
            DEBUG("[%s], only support open, enable, timeout !!! @@@\n",
                   mWatchdogCfg.fileName.c_str());
        }
    }
}

void SysDumper::_parseFisheyeCfg()
{
    if (_exist(mFisheyeCfg.fileName.c_str())) {
        struct stat st;
        if (::stat(mFisheyeCfg.fileName.c_str(), &st) != 0)
            return;

        if (st.st_mtim.tv_sec == mFisheyeCfg.modifySecs)
            return;

        mFisheyeCfg.modifySecs = st.st_mtim.tv_sec;

        SharedCArray dat(AiTools::readFile(mFisheyeCfg.fileName));
        if (dat.isEmpty())
            return;

        SGString s(dat.constData());
        SGStringList args(s.simplified().split(' ', SGString::SkipEmptyParts));
        for (int i = 0; i < args.size(); i++) {
            const SGString &arg = args[i].simplified();
            if (arg.contains("maxWidth")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mFisheyeCfg.maxWidth = val.toInt();
                }
            } else if (arg.contains("maxHeight")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mFisheyeCfg.maxHeight = val.toInt();
                }
            } else if (arg.contains("scaledWidth")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mFisheyeCfg.scaledWidth = val.toInt();
                }
            } else if (arg.contains("scaledHeight")) {
                int vPos = arg.indexOf('=');
                if (vPos > 0) {
                    SGString val = arg.mid(vPos + 1);
                    mFisheyeCfg.scaledHeight = val.toInt();
                }
            }
        }

        mFisheyeCfg.enabled = true;

        DEBUG("[%s], enabled=%d, maxWidth=%d, maxHeight=%d, scaledWidth=%d, scaledHeight=%d @@@\n",
               mFisheyeCfg.fileName.c_str(), mFisheyeCfg.enabled, mFisheyeCfg.maxWidth,
               mFisheyeCfg.maxHeight, mFisheyeCfg.scaledWidth, mFisheyeCfg.scaledHeight);
    } else {
        mFisheyeCfg.reset();
    }
}
#endif

bool SysDumper::_exist(const char *fPath) const
{
    return access(fPath, F_OK) == 0;
}
