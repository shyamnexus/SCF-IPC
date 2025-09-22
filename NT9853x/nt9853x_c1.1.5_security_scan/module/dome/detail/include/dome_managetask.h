#pragma once

#include "dome_common.h"

namespace dome
{
    enum class DomeTaskType : std::uint8_t
    {
        Dome_Task_Type_RsprivateCtr,
        Dome_Task_Type_OnvifCtr,
        Dome_Task_Type_RshttpApiCtr,
        Dome_Task_Type_AppCtr,
        Dome_Task_Type_Max
    };

    struct __dome_TaskQueue__ : public TaskQueue
    {
    public:
        struct __dome_task_info__ : public Task
        {
            __dome_task_info__(	DomeTaskType tasktype_e,
                            DOME_OPERA_CTRL_CMD_E cmd_e,
                            const shared_ptr<DomeArgBase> targ) :
                            type(tasktype_e),cmd(cmd_e),arg(targ)
                            {}

            __dome_task_info__(__dome_task_info__&& c) = delete;
            __dome_task_info__(const __dome_task_info__&) = delete;
            __dome_task_info__& operator=(const __dome_task_info__&) = delete;
            __dome_task_info__& operator=(__dome_task_info__&& other) = delete;

            DomeTaskType 			type;
            DOME_OPERA_CTRL_CMD_E 	cmd;
            shared_ptr<DomeArgBase> arg;

            int process();
        };
    };
    typedef __dome_TaskQueue__::__dome_task_info__ DomeTaskInfo;

}
