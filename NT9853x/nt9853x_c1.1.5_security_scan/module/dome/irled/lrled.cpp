#include "irled.h"
#include "dome_manage.h"


namespace domeirled
{
    namespace domephotosensitive
    {
        void photosensitive::setPhotosensitiveValue(const DPME_PHOTOSENSITIVE_STATUS_E& val)
        {
            m_u32CurrPhotValue = val;
        }

        const DPME_PHOTOSENSITIVE_STATUS_E& photosensitive::getPhotosensitiveValue() const
        {
            return m_u32CurrPhotValue;
        }
    }



    int irled::setIRLedStatus(DPME_IRLED_CTRL_E status)
    {
        m_upirledControlDome(DOME_OPERA_PTZCTR_IRLED, status);
        m_eCurLedStatus = status;
        return 0;
    }

    int irled::setIRLedType(DPME_IRLED_TYPE_E type)
    {
        if(type == DOME_IRLED_ONEGROP)
        {
            m_upirledControlDome(DOME_OPERA_PTZCTR_IRLEDTYPE, 0);
        }
        else if(type == DOME_IRLED_TWOGROP)
        {
            m_upirledControlDome(DOME_OPERA_PTZCTR_IRLEDTYPE, 1);
        }
        m_eCurLedType = type;
        return 0;
    }
}



void irledctr::init(const bool& isMcuLed, const bool& isMcuPhoto)
{
    if(isMcuPhoto)
    {
        m_ptrPhoto = make_shared<domeirled::domephotosensitive::photosensitive>();
    }

    if(isMcuLed)
    {
        m_ptrIRled = make_shared<domeirled::irled>(std::bind(&irledctr::irledControlDome, this, std::placeholders::_1, std::placeholders::_2));
    }

    m_bisMcuLed =  isMcuLed;
    m_bisMcuPhoto =  isMcuPhoto;
}


int irledctr::irLedStatusSetControl(DPME_IRLED_CTRL_E status)
{
    if(m_bisMcuLed)
    {
        return m_ptrIRled->setIRLedStatus(status);
    }
    DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
    return -1;
}

int irledctr::irLedTypeSetControl(DPME_IRLED_TYPE_E type)
{
    if(m_bisMcuLed)
    {
        return m_ptrIRled->setIRLedType(type);
    }
    DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
    return -1;
}

void irledctr::irPhotosensitiveSetControl(const DPME_PHOTOSENSITIVE_STATUS_E& val)
{
    if(m_bisMcuPhoto)
    {
        m_ptrPhoto->setPhotosensitiveValue(val);
        return;
    }
}

const DPME_PHOTOSENSITIVE_STATUS_E& irledctr::irPhotosensitiveGetControl()
{
    //if(m_bisMcuPhoto)
    //{
        return m_ptrPhoto->getPhotosensitiveValue();
    //}
}


void irledctr::irledControlDome(DOME_OPERA_CTRL_CMD_E cmd, int ledtypeorstatus)
{
    shared_ptr<DomeArgDerive<IrLed2DomeManageArg_T>> ptrIrLed2DomeManageArg =  make_shared<DomeArgDerive<IrLed2DomeManageArg_T>>();
    DomeArgDerive<IrLed2DomeManageArg_T>& arg = *ptrIrLed2DomeManageArg.get();
    switch (cmd)
    {
    case DOME_OPERA_PTZCTR_IRLED:
        arg->ledstatus = ledtypeorstatus;
        domemanage::Instance()->controlDome(DOME_OPERA_MODE_IRLED_SETGET, cmd, ptrIrLed2DomeManageArg);
        break;
    case DOME_OPERA_PTZCTR_IRLEDTYPE:
        arg->ledtype = ledtypeorstatus;
        domemanage::Instance()->controlDome(DOME_OPERA_MODE_IRLED_SETGET, cmd, ptrIrLed2DomeManageArg);
        break;
    default:
        break;
    }
}
