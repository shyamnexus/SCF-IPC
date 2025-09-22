#ifndef DEBUGCONTROLLER_H
#define DEBUGCONTROLLER_H

#if defined(DEBUG_CONTROLLER)

#define pDbgCtrl DebugController::instance()

/**
 
 */
enum DebugOpt
{
	DCOPT_NONE = 0,
	DCOPT_AUTOWAKE,
	DCOPT_SHOWFPS,
	DCOPT_MAX
};

/**
 
 
 
 */
class DebugController
{
public:
	static DebugController* instance();
	inline bool getDbgOpt(DebugOpt opt) const { return mData[opt]; }
	inline bool* data() { return mData; }
	inline int size() const { return sizeof(mData); }
private:
	DebugController();
	static DebugController* sInstance;
	bool mData[DCOPT_MAX];
};

#endif


////////////////////////////////////////////////////////////////////////////////
#include <string>

#define LEVE_RSHTTPC_DGB 8
#define LEVE_RSHTTPC_INFO 7

#define LEVE_RSHTTPC_ERR 6
#define LEVE_RSHTTPC_CLOSE 5


void setDebugLogLevel(int level);
void setAppLogLevel(int level);
void setRecmLogLevel(int level);
void setNetlibLogLevel(int level, bool bIsHttp);
void setRfsLogLevel(int level);

/**
  */

class SysDumper
{
public:
    static SysDumper* Instance();
    static SysDumper &dp();

    inline bool dumpPreviewCtrl(int guiId, int chn) const
    {
        return mPreviewDp.enabled && mPreviewDp.showCtrl && mPreviewDp.guiId == guiId
                && mPreviewDp.chn == chn;
    }

    inline bool dumpPreviewFrame(int guiId, int chn) const
    {
        return mPreviewDp.enabled && mPreviewDp.showFrame && mPreviewDp.guiId == guiId
                && mPreviewDp.chn == chn;
    }

    inline bool dumpAudioStream(int chn, int type) const
    {
        return mStreamDp.enabled && mStreamDp.showAudio && mStreamDp.chn == chn
                && mStreamDp.type == type;
    }

    inline bool dumpVideoStream(int chn, int type) const
    {
        return mStreamDp.enabled && mStreamDp.showVideo && mStreamDp.chn == chn
                && mStreamDp.type == type;
    }

    inline bool dumpMetaStream(int chn) const
    {
        return mStreamDp.enabled && mStreamDp.showMeta
                && (mStreamDp.chn < 0 || mStreamDp.chn == chn);
    }

    inline bool streamDumpEnabled() const
    { return mStreamDp.enabled; }

    inline bool saveMetaStream() const
    { return mStreamDp.enabled && mStreamDp.saveMeta; }

    inline const std::string &metaStreamSavePath() const
    { return mStreamDp.metaSavePath; }

    inline bool dumpAiMetaData(int chn, int type) const
    {
        return mAIDataDp.enabled && mAIDataDp.showMetaData
                && (mAIDataDp.chn < 0 || mAIDataDp.chn == chn)
                && (mAIDataDp.type < 0 || mAIDataDp.type == type);
    }

    inline bool dumpSnapedFace() const
    { return mAIDataDp.enabled && mAIDataDp.showSnapedFace; }

    inline bool dumpSnapedObject() const
    { return mAIDataDp.enabled && mAIDataDp.showSnapedObj; }

    inline bool dumpSnapedPlate() const
    { return mAIDataDp.enabled && mAIDataDp.showSnapedPlate; }

    inline bool dumpAiSnapedFeature(int chn, int type) const
    {
        return mAIDataDp.enabled && mAIDataDp.showSnapedFt
                && (mAIDataDp.chn < 0 || mAIDataDp.chn == chn)
                && (mAIDataDp.type < 0 || mAIDataDp.type == type);
    }

    inline bool dumpAiCalcedFeature(int chn, int type) const
    {
        return mAIDataDp.enabled && mAIDataDp.showCalcedFt & 0x2
                && (mAIDataDp.chn < 0 || mAIDataDp.chn == chn)
                && (mAIDataDp.type < 0 || mAIDataDp.type == type);
    }

    inline bool showAiLocalCalcInfo() const
    {
        return mAIDataDp.enabled && mAIDataDp.showCalcedFt & 0x1;
    }

    inline bool dumpAiRTCompare(int type) const
    {
        return mAIDataDp.enabled && mAIDataDp.showRTCompare
                && (mAIDataDp.type < 0 || mAIDataDp.type == type);
    }

    inline bool isAiTestMode(int chn, int type) const
    {
        return mAIDataDp.enabled && mAIDataDp.testMode
                && (mAIDataDp.chn < 0 || mAIDataDp.chn == chn)
                && (mAIDataDp.type < 0 || mAIDataDp.type == type);
    }

    bool getFisheyeMaxSize(int &outW, int &outH) const;
    bool getFisheyeScaledSize(int &outW, int &outH) const;

	SysDumper();

private:

    static SysDumper *m_pInstance;
    void _check();
	void _parseDbgLevelCfg();
	#if 0
    void _parsePreviewCfg();
    void _parseStreamCfg();
    void _parseAiDataCfg();
    void _parseWatchdogCfg();
    void _parseFisheyeCfg();
	#endif
    bool _exist(const char *fPath) const;

    /**
 
     * mkdir -p /var/debug
     * echo guiId=0 chn=0 showCtrl=0 showFrame=1 > /var/debug/preview
     */
    struct PreviewDp_t {
        PreviewDp_t()
            : fileName("/var/debug/preview")
        {
            reset();
        }

        void reset()
        {
            guiId = -1;
            chn = -1;
            modifySecs = 0;
            showFrame = false;
            enabled = false;
			showCtrl = false;
        }

        std::string fileName;
        time_t modifySecs;
        int guiId;
        int chn;
        bool showFrame;
        bool showCtrl;
        bool enabled;
    };

    /**
      * mkdir -p /var/debug
     * echo app=6 http_net=3 private_net=3 rfs=8 > /var/debug/log_level
     */
    struct DebugLevelCfg_t {
        DebugLevelCfg_t() : fileName("/var/debug/log_level"), modifySecs(0) {}

        std::string fileName;
        time_t modifySecs;
    };

    /**
      * mkdir -p /var/debug
     * echo enable=1 timeout=60 > /var/debug/watchdog
     */
    struct WatchdogCfg_t {
        WatchdogCfg_t() : fileName("/var/debug/watchdog"), modifySecs(0) {}

        std::string fileName;
        time_t modifySecs;
    };

    /**
      * mkdir -p /var/debug
     * echo maxWidth=4000 maxHeight=3000 scaledWidth=1800 scaledHeight=1800 > /var/debug/fisheye
     */
    struct FishEyeCfg_t {
        FishEyeCfg_t() : fileName("/var/debug/fisheye"), modifySecs(0)
        {
            reset();
        }

        void reset()
        {
            modifySecs = 0;
            maxWidth = 0;
            maxHeight = 0;
            scaledWidth = false;
            scaledHeight = false;
            enabled = false;
        }

        std::string fileName;
        time_t modifySecs;
        int maxWidth;
        int maxHeight;
        int scaledWidth;
        int scaledHeight;
        bool enabled;
    };

    /**
 
 
     * mkdir -p /var/debug
     * echo chn=0 type=0 showVideo=1 showAudio=0 > /var/debug/stream
     * echo saveMeta=1 metaSavePath=/hidev/usb1-1/metafiles > /var/debug/stream
     *
 
 
 
     */
    struct StreamDp_t {
        StreamDp_t()
            : fileName("/var/debug/stream")
        {
            reset();
        }

        void reset()
        {
            metaSavePath.clear();
            chn = -1;
            type = -1;
            modifySecs = 0;
            showAudio = false;
            showVideo = false;
            showMeta = false;
            saveMeta = false;
            enabled = false;
        }

        std::string fileName;
        std::string metaSavePath;
        time_t modifySecs;
        int chn;
        int type;
        bool showAudio;
        bool showVideo;
        bool showMeta;
        bool saveMeta;
        bool enabled;
    };

    /**
 
 
     * mkdir -p /var/debug
     * echo chn=-1 type=-1 showMetaData=1 showSnapedFt=0, showCalcedFt=0, showRTCompare=0, showSearchInfo=0 > /var/debug/ai
     *
      */
    struct AIDataDp_t {
        AIDataDp_t()
            : fileName("/var/debug/ai")
        {
            reset();
        }

        void reset()
        {
            chn = -1;
            type = -1;
            modifySecs = 0;
            showMetaData = 0;
            showSnapedFace = false;
            showSnapedObj = false;
            showSnapedPlate = false;
            showSnapedFt = false;
            showCalcedFt = false;
            showRTCompare = false;
            testMode = false;
            enabled = false;
        }

        std::string fileName;
        time_t modifySecs;
        int chn;
        int type;
        int showSnapedFt;
        bool showMetaData;
        bool showSnapedFace;
        bool showSnapedObj;
        bool showSnapedPlate;
        bool showCalcedFt;
        bool showRTCompare;
        bool testMode;
        bool enabled;
    };


    PreviewDp_t mPreviewDp;
    StreamDp_t mStreamDp;
    AIDataDp_t mAIDataDp;
    DebugLevelCfg_t mDbgLevelCfg;
    WatchdogCfg_t mWatchdogCfg;
    FishEyeCfg_t mFisheyeCfg;
};

#endif // DEBUGCONTROLLER_H
