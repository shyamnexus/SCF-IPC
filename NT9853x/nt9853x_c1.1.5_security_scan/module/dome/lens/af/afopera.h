#pragma once

#include "intf_rsfocus.h"

namespace afopera
{
    namespace __detail
    {
        class impl
        {
            bool                        m_binit;
            bool                        m_bwait;
            std::mutex                  m_utlock{};
			std::condition_variable     m_cvlock{};
        public:
            impl():m_binit(false),m_bwait(true)
            {
            }

            void _init()
            {
                if(m_binit)
                {
                    return;
                }

                #ifdef __USE_FOCUS_AUTOFOCUS__
                    PTZ_FOCUS_AUTOFOCUS::Instance()->Focus_AutoFocusInit();
                #endif
                m_binit = true;
                // _setStopAutoFocus();
            }

            void _deinit()
            {
                if(m_binit)
                {
                    m_binit = false;
                }
            }

            int _getZoomValue(int &zoom)
            {
                if(m_binit)
                {
                #if defined(_SUPPORT_RS_FOCUS_)
                    CIntfRSFocus::Instance()->RS_GetCurZoom(zoom);
                #elif defined(__USE_FOCUS_AUTOFOCUS__)
                    PTZ_FOCUS_AUTOFOCUS::Instance()->Focus_GetZoomValue(zoom);
                #endif
                }
                return 0;
            }

            int _getFocusValue(int &focus)
            {
                if(m_binit)
                {
                #if defined(_SUPPORT_RS_FOCUS_)
                    CIntfRSFocus::Instance()->RS_GetCurFocus(focus);
                #elif defined(__USE_FOCUS_AUTOFOCUS__)
                    PTZ_FOCUS_AUTOFOCUS::Instance()->Focus_GetFocusValue(focus);
                #endif
                }
                return 0;
            }

            int _getCurPirisValue()
            {
                if(m_binit)
                {
                #if defined(_SUPPORT_RS_FOCUS_)
                    int irisValue = 0;
                    CIntfRSFocus::Instance()->RS_GetIrisValue(irisValue);
                    return irisValue;
                #elif defined(__USE_FOCUS_AUTOFOCUS__)
                    return PTZ_FOCUS_AUTOFOCUS::Instance()->Focus_GetCurrentPirisValue();
                #endif
                }
                return 0;
            }

            int _setPirisValue(int destPos)
            {
                if(m_binit)
                {
                    #if defined(_SUPPORT_RS_FOCUS_)
                        CIntfRSFocus::Instance()->RS_SetIrisValue(destPos);
                    #elif defined(__USE_FOCUS_AUTOFOCUS__)
                        PTZ_FOCUS_AUTOFOCUS::Instance()->Focus_PirisControl(destPos);
                    #endif
                }
                return 0;
            }

            void _checkCalibrateCurve()
            {
                if(m_binit)
                {
                #if defined(__USE_FOCUS_AUTOFOCUS__)
                    PTZ_FOCUS_AUTOFOCUS::Instance()->Focus_CalibrateCurve();
                #else
                    #if defined(_SUPPORT_RS_FOCUS_)
                    CIntfRSFocus::Instance()->RS_CalibrateCurve();
                    #endif
                #endif
                }
                return ;
            }

            void _setOperateReady(bool _b)
            {
                DEBUG("\033[1;33m [%s]<%d>[lwk][---_b=%d----]\033[0;39m\n",__func__,__LINE__,_b);
                if(_b)
                {
                    _initCurrentMinFocus();
                    DEBUG("\033[1;33m [%s]<%d>initCurrentMinFocus ok\033[0;39m\n",__func__,__LINE__);
                }
                std::lock_guard<std::mutex> lk(m_utlock); // cvlock
                m_bwait = !_b;
                m_cvlock.notify_all();
            }

            void _setZoomAndFocus(DOME_OPERA_CTRL_CMD_E cmd, int pos)
            {
                if(!m_binit)
                {
                    return;
                }

            #if defined(_SUPPORT_RS_FOCUS_)
                if(m_bwait)
                {
                    DEBUG("\033[1;31;40m<%s>(%d)[lwk][cmd:%d ---wait-start--m_bwait = %d-]\033[0m\n", __func__, __LINE__, cmd, m_bwait);
                    std::unique_lock<std::mutex> lk(m_utlock); // cvlock
                    m_cvlock.wait(lk, [this](){
                        return !m_bwait;
                    });
                    DEBUG("\033[1;31;40m<%s>(%d)[lwk][---wait-done---]\033[0m\n", __func__, __LINE__);
                }
                
                switch(cmd)
                {
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMIN:
                    CIntfRSFocus::Instance()->RS_ZoomTele();
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT:
                    CIntfRSFocus::Instance()->RS_ZoomWide();
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_NEAR:
                    CIntfRSFocus::Instance()->RS_FocusNear();
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_FAR:
                    CIntfRSFocus::Instance()->RS_FocusFar();
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION:
                    CIntfRSFocus::Instance()->RS_SetZoomValue(pos);
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION:
                    CIntfRSFocus::Instance()->RS_SetFocusValue(pos);
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_ONEPUSH:
                    CIntfRSFocus::Instance()->RS_FocusOnePush();
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_STOP:
                    CIntfRSFocus::Instance()->RS_ZoomStop();
                    CIntfRSFocus::Instance()->RS_FocusStop();
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:
                    CIntfRSFocus::Instance()->RS_ZoomStop();
                    break;
                case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP:
                    CIntfRSFocus::Instance()->RS_FocusStop();
                    break;
                case  DOME_OPERA_CTRLENS_MINFOCUS_DISTANCE:
                    CIntfRSFocus::Instance()->RS_SetMinFocusDistance(pos); 
                    break;
                default:
                    DOMEDEBUG(DBG_LEVE_ERR, "Unsuported cmd");
                    break;
                }
            #elif defined(__USE_FOCUS_AUTOFOCUS__)
                PTZ_FOCUS_AUTOFOCUS::Instance()->Focus_ZoomFocusControl(cmd, pos);
            #endif
            }

            void _setAutoFocusMode(RSFOCUS_MODE_E mode){
                if(!m_binit)
                {
                    return;
                }
                 #if defined(_SUPPORT_RS_FOCUS_)
                CIntfRSFocus::Instance()->RS_SetFocusMode(mode);
                #endif
            }

            // void _setStartAutoFocus()
            // {
            //     if(!m_binit)
            //     {
            //         return;
            //     }
            //     DOMEDEBUG(DBG_LEVE_INFO, "OK!");
            //     CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_AUTO);
            // }

            // void _setStopAutoFocus()
            // {
            //     if(!m_binit)
            //     {
            //         return;
            //     }
            //     DOMEDEBUG(DBG_LEVE_INFO, "OK!");
            //     CIntfRSFocus::Instance()->RS_SetFocusMode(RSFOCUS_MODE_NO_FOCUS);
            // }

            bool _checkMoveingFocus()
            {
                if(!m_binit)
                {
                    return false;
                }
                DOMEDEBUG(DBG_LEVE_INFO, "OK!");
                int isFocusing = 0;
                 #if defined(_SUPPORT_RS_FOCUS_)
                CIntfRSFocus::Instance()->RS_GetFocusState(isFocusing);
                #endif
                return isFocusing == 0 ? false:true;
            }

             
            void _initCurrentMinFocus()
            {
                const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
                GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);
                int s32MinFocusDistance = 60;
                if(pstPtzSet->MinFocusDistance == 0)
                {
                    s32MinFocusDistance = 5;
                }
                else if(pstPtzSet->MinFocusDistance == 1)
                {
                    s32MinFocusDistance = 10;
                }
                else if(pstPtzSet->MinFocusDistance == 2)
                {
                    s32MinFocusDistance = 15;
                }
                else if(pstPtzSet->MinFocusDistance == 3)
                {
                    s32MinFocusDistance = 30;
                }
                else if(pstPtzSet->MinFocusDistance == 4)
                {
                    s32MinFocusDistance = 60;						
                }
                else if(pstPtzSet->MinFocusDistance == 5)
                {
                    s32MinFocusDistance = 100;
                }
                else if(pstPtzSet->MinFocusDistance == 6)
                {
                    s32MinFocusDistance = 200;
                }
                else if(pstPtzSet->MinFocusDistance == 7)
                {
                    s32MinFocusDistance = 5;
                }
                CIntfRSFocus::Instance()->RS_SetMinFocusDistance(s32MinFocusDistance);
            }

            static impl &instance()
            {
                static impl s_impl;
                return s_impl;
            }
        };
    }

    inline void init()
    {
        return __detail::impl::instance()._init();
    }

    inline void deinit()
    {
        return __detail::impl::instance()._deinit();
    }

    inline int GetZoomValue(int &zoom)
    {
        return __detail::impl::instance()._getZoomValue(zoom);
    }

    inline int GetFocusValue(int &focus)
    {
        return __detail::impl::instance()._getFocusValue(focus);
    }

    inline int GetCurPirisValue()
    {
        return __detail::impl::instance()._getCurPirisValue();
    }

    inline int SetPirisValue(int destPos)
    {
        return __detail::impl::instance()._setPirisValue(destPos);
    }

    inline void CheckCalibrateCurve()
    {
        return __detail::impl::instance()._checkCalibrateCurve();
    }

    inline void SetZoomAndFocus(DOME_OPERA_CTRL_CMD_E cmd, int pos)
    {
        return __detail::impl::instance()._setZoomAndFocus(cmd, pos);
    }

    // inline void SetStartAutoFocus()
    // {
    //     return __detail::impl::instance()._setStartAutoFocus();
    // }

    inline void SetAutoFocusMode(RSFOCUS_MODE_E mode)
    {
        return __detail::impl::instance()._setAutoFocusMode(mode);
    }

    // inline void SetStopAutoFocus()
    // {
    //     return __detail::impl::instance()._setStopAutoFocus();
    // }

    inline bool checkMoveingFocus()
    {
        return __detail::impl::instance()._checkMoveingFocus();
    }

    inline void setOperateReady(bool _b)
    {
        return __detail::impl::instance()._setOperateReady(_b);
    }
}