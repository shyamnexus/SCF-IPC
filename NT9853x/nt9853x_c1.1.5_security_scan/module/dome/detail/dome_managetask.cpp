#include "dome_manage.h"
#include "dome_managetask.h"

namespace dome
{
    int DomeTaskInfo::process()
    {
        if(this->type == DomeTaskType::Dome_Task_Type_RsprivateCtr)
        {
            auto ptr = dynamic_pointer_cast<DomeArgDerive<Net2DomeManageArg_T>>(this->arg);
            domemanage::Instance()->controlDome(DOME_OPERA_MODE_NET_SET, this->cmd, ptr);
        }
        else if(this->type == DomeTaskType::Dome_Task_Type_AppCtr)
        {
            auto apparg = dynamic_pointer_cast<DomeArgDerive<App2DomeManageArg_T>>(this->arg);
            domemanage::Instance()->controlDome(DOME_OPERA_MODE_PTZCTRL_SET, this->cmd, apparg);
        }
        else if(this->type == DomeTaskType::Dome_Task_Type_RshttpApiCtr)
        {
            auto ptr = dynamic_pointer_cast<DomeArgDerive<HttpApi2DomeManageArg_T>>(this->arg);
            domemanage::Instance()->controlDome(DOME_OPERA_MODE_HTTPAPI_SET, this->cmd, ptr);
        }
        else if(this->type == DomeTaskType::Dome_Task_Type_OnvifCtr)
        {
            auto ptr = dynamic_pointer_cast<DomeArgDerive<Onvif2DomeManageArg_T>>(this->arg);
            domemanage::Instance()->controlDome(DOME_OPERA_MODE_ONVIF_SET, this->cmd, ptr);
        }
        return 0;
   }
}
