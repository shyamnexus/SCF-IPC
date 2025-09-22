#pragma once

//RS_VOID *PTZCtrl::ptz_sendIRTypeToMcuThread(RS_VOID * arg)
#include "dome_common.h"

namespace domeirled
{
    typedef enum _dome_irled_ctrl_e_
    {
        DOME_IRLED_OFF,
        DOME_IRLED_ON,
        DOME_IRLED_AUTO,
    }_DPME_IRLED_CTRL_E;

    typedef enum _dome_irled_type_e_
    {
        DOME_IRLED_NONE,
        DOME_IRLED_ONEGROP,
        DOME_IRLED_TWOGROP,
    }_DPME_IRLED_TYPE_E;


    namespace domephotosensitive
    {
        typedef enum _dome_photosensitive_status_e_
        {
            DOME_PHOTOSENSITIVE_DAY,
            DOME_PHOTOSENSITIVE_NIGHT,
        }_DPME_PHOTOSENSITIVE_STATUS_E;

        class photosensitive
        {
        public:
            photosensitive():m_u32CurrPhotValue(DOME_PHOTOSENSITIVE_DAY)
            {}
            ~photosensitive()
            {}
        public:
            void setPhotosensitiveValue(const _DPME_PHOTOSENSITIVE_STATUS_E& val);
            const _DPME_PHOTOSENSITIVE_STATUS_E& getPhotosensitiveValue() const;
        private:
            /* data */
            _DPME_PHOTOSENSITIVE_STATUS_E m_u32CurrPhotValue;
        };
    }

    class irled
    {
    private:
        /* data */
        _DPME_IRLED_CTRL_E m_eCurLedStatus;
        _DPME_IRLED_TYPE_E m_eCurLedType;
        std::function<void(DOME_OPERA_CTRL_CMD_E,int)> m_upirledControlDome;
    public:
        irled(const std::function<void(DOME_OPERA_CTRL_CMD_E,int)>& _upirledControlDome)
			: m_upirledControlDome(_upirledControlDome), m_eCurLedStatus(DOME_IRLED_OFF), m_eCurLedType(DOME_IRLED_NONE)
        {}
        ~irled()
        {}

        int setIRLedStatus(_DPME_IRLED_CTRL_E status);
        int setIRLedType(_DPME_IRLED_TYPE_E type);
    };
}

typedef domeirled::_DPME_IRLED_CTRL_E DPME_IRLED_CTRL_E;
typedef domeirled::_DPME_IRLED_TYPE_E DPME_IRLED_TYPE_E;
typedef domeirled::domephotosensitive::_DPME_PHOTOSENSITIVE_STATUS_E DPME_PHOTOSENSITIVE_STATUS_E;



class irledctr : public CDomeSingleton<irledctr>, public std::enable_shared_from_this<irledctr>
{
public:
    irledctr(/* args */):m_brun(false), m_bisMcuPhoto(false), m_bisMcuLed(false)
    {}
    ~irledctr()
    {}
public:
    void init(const bool& isMcuLed, const bool& isMcuPhoto);
    int irLedStatusSetControl(DPME_IRLED_CTRL_E status);
    int irLedTypeSetControl(DPME_IRLED_TYPE_E type);

    void irPhotosensitiveSetControl(const DPME_PHOTOSENSITIVE_STATUS_E& val);
    const DPME_PHOTOSENSITIVE_STATUS_E& irPhotosensitiveGetControl();
private:
    void irledControlDome(DOME_OPERA_CTRL_CMD_E cmd, int ledtypeorstatus);
private:
    bool m_brun;
    bool m_bisMcuPhoto;
    bool m_bisMcuLed;
    std::shared_ptr<domeirled::irled> m_ptrIRled;
    std::shared_ptr<domeirled::domephotosensitive::photosensitive> m_ptrPhoto;
};