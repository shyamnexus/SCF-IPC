#ifndef __RSAPPLY_PARAMS_H__
#define __RSAPPLY_PARAMS_H__

#include "taskqueue.h"
#include <memory>

class RsApplyParams : public TaskQueue
{
public:
    static RsApplyParams *Instance()
    {
        static RsApplyParams obj;
        return &obj;
    }

    void ApplyParams(const unsigned int u32ParamType, const void *pOld, const void *pNew,
                     const unsigned int u32ChnBit = 0, bool bAddTask = true, bool bForceApply = false);

private:
    struct ApplyTask_S : public Task
    {
        unsigned int u32ParamType;
        unsigned int u32ChnBit;
        std::shared_ptr<void> pOld;
        std::shared_ptr<void> pNew;
    };

    RsApplyParams();
    ~RsApplyParams() {}

    bool needDropRepeatTypeTask() { return true; }
    bool isRepeatTypeTask(Task *listTask, Task *newTask);
    void taskDroped(Task *);
    int processTask(Task *t);
    const char *threadName() const { return "RsApplyParams"; }

    void AnalysisParamType(const unsigned int u32ParamType, const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyGeneralParam(const void *pOld, const void *pNew);
    void ApplyUserParam(const void *pOld, const void *pNew);
    void ApplyNtpParam(const void *pOld, const void *pNew);
    void ApplyCameraParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyCameraNightParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyCameraTempParam(const void *pOld, const void *pNew);
    void ApplyMainStreamParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplySubStreamParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyMobileStreamParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyFourthStreamParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyAreaStreamParam(const void *pOld, const void *pNew);
    void ApplyGeneralRecordParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyColorParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyBlackWhiteColorParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyVolumeParam(const void *pOld, const void *pNew);
    void ApplyOsdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyCoverParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyNetworkParam(const void *pOld, const void *pNew);
    void ApplyEmailParam(const void *pOld, const void *pNew);
    void ApplySnmpParam(const void *pOld, const void *pNew);
    void ApplyRtspParam(const void *pOld, const void *pNew);
    void ApplyFtpParam(const void *pOld, const void *pNew);
    void ApplyIpFilterParam(const void *pOld, const void *pNew);
    void ApplyFtpUpgradeParam(const void *pOld, const void *pNew);
    void ApplyIoParam(const void *pOld, const void *pNew);
    void ApplyMotionParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyPirParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyOdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyLcdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyPidParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplySodParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyPdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyMultiTypeParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyFdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyFattParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyCcParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyHeatMapParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyCdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyQdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyLpdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyStorageParam(const void *pOld, const void *pNew);
    void ApplyFisheyeParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyFloodLightParam(const void *pOld, const void *pNew);
    void ApplyPreviewCtrlParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyHttpsParam(const void *pOld, const void *pNew);
    void ApplySoundDetectionParam(const void *pOld, const void *pNew);
    void ApplyNasParam(const void *pOld, const void *pNew);
    void ApplyWifiParam(const void *pOld, const void *pNew);
    void ApplyEventParam(const void *pOld, const void *pNew);
    void ApplyFireParam(const void *pOld, const void *pNew);
    void ApplyMeasureParam(const void *pOld, const void *pNew);
    void ApplyRsdParam(const void *pOld, const void *pNew);
    void ApplyAiFuncScheduleParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyIntrusionParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyRegionEntranceParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyRegionExitingParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit);
    void ApplyMulticastParam(const void *pOld, const void *pNew);
    void ApplyIEEE8021XParam(const void *pOld, const void *pNew);
    void ApplyRtmpParam(const void *pOld, const void *pNew);
    void ApplyConsumerInfoParam(const void *pOld, const void *pNew);
    void ApplyBabyModeParam(const void *pOld, const void *pNew);
    void ApplyLedStatusParam(const void *pOld, const void *pNew);
    void ApplyPTZConsumerParam(const void *pOld, const void *pNew);
    void ApplyDoorLockParam(const void *pOld, const void *pNew);
    void ApplyRS485Param(const void *pOld, const void *pNew);
    void ApplyWiegandParam(const void *pOld, const void *pNew);
    void ApplySIPParam(const void *pOld, const void *pNew);
};

#endif

