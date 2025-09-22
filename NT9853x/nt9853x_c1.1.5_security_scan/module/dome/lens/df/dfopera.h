#pragma once

#include "operationfocus.h"

namespace dfopera
{
    namespace __detail
    {
         
        enum
        {
            df_focus_zoom_in_0 = 0, /*zoom in*/
            df_focus_zoom_out_1,    /*zoom out*/
            df_focus_near_2,        /*Focus*/
            df_focus_far_3,
            df_focus_setpreset_4,    
            df_focus_clearpreset_5,   
            df_focus_callreset_6,
            df_focus_autofocus_7,	 
            df_focus_zoomposition_8,
            df_focus_focusposition_9,
            df_focus_zoommove_10,
            df_focus_focusmove_11,
            df_focus_refreash_12, 
            df_focus_doing_13, 
            df_focus_calibration_14,
            df_focus_max,
        };

        class impl
        {
            bool                                            m_binit;
            std::function<bool(unsigned int, int, int)>     m_funcSetFocusParam;
        public:
            impl():m_binit(false)
            {
            }

            void _init(const std::function<bool(unsigned int, int, int)>& _funcSetFocusParam)
            {
                if(m_binit)
                {
                    return;
                }
                m_funcSetFocusParam = _funcSetFocusParam;
                m_binit = true;
            }

            void _deinit()
            {
                if(m_binit)
                {
                    m_binit = false;
                }
            }

            int _getZoomPositionCur(unsigned int &zoomMax, unsigned int &zoom)
            {
                if(m_binit)
                {
					OperationAF* pOperationAF = OperationAFManager::Instance()->Get(0);
					pOperationAF->Rs_GetAutoFocusValue(AF_GET_ZOOM_VALUE, (unsigned int *)&zoomMax, (unsigned int *)&zoom);
                }
                return 0;
            }

            int _getZoomValue(int &zoom)
            {
                if(m_binit)
                {
                    int zoomPositionCur = 0,zoomPositionMax = 0;
					OperationAF* pOperationAF = OperationAFManager::Instance()->Get(0);
					pOperationAF->Rs_GetAutoFocusValue(AF_GET_ZOOM_VALUE, (unsigned int *)&zoomPositionMax, (unsigned int *)&zoomPositionCur);
                    zoom = RangeMap(zoomPositionCur, 0, zoomPositionMax, 0, 16384);
                }
                return 0;
            }

            int _getFocusValue(int &focus)
            {
                if(m_binit)
                {
                    int focusPositionCur = 0;
                    int focusPositionMax = 0;
					OperationAF* pOperationAF = OperationAFManager::Instance()->Get(0);
					pOperationAF->Rs_GetAutoFocusValue(AF_GET_FOCUS_VALUE, (unsigned int *)&focusPositionMax, (unsigned int *)&focusPositionCur);
                    focus = RangeMap(focusPositionCur, 0, focusPositionMax, 0, 16384);
                }
                return 0;
            }


            void _setZoomAndFocus(DOME_OPERA_CTRL_CMD_E cmd, int pos)
            {
                if(!m_binit)
                {
                    return;
                }

                DOMEDEBUG(DBG_LEVE_INFO, "[DF]cmd=%d pos=%d", cmd, pos);
                switch(cmd)
                {
                    case DOME_OPERA_CTRLENS_FOCUS_ZOOMIN:
                        m_funcSetFocusParam(df_focus_zoom_in_0, 2, 0);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT:
                        m_funcSetFocusParam(df_focus_zoom_out_1, 2, 0);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_NEAR:
                        m_funcSetFocusParam(df_focus_near_2, 2, 0);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_FAR:
                        m_funcSetFocusParam(df_focus_far_3, 2, 0);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION:
                        m_funcSetFocusParam(df_focus_zoomposition_8, pos, 0);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION:
                        m_funcSetFocusParam(df_focus_focusposition_9, pos, 0);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_ONEPUSH:
                        m_funcSetFocusParam(df_focus_autofocus_7, 0, 0);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_STOP:
                        m_funcSetFocusParam(df_focus_zoom_in_0, 0, 1);
                        m_funcSetFocusParam(df_focus_near_2, 0, 1);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:
                        m_funcSetFocusParam(df_focus_zoom_in_0, 0, 1);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP:
                        m_funcSetFocusParam(df_focus_near_2, 0, 1);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_LOCK:
                        m_funcSetFocusParam(df_focus_calibration_14, 0, 0);
                        break;
                    case DOME_OPERA_CTRLENS_FOCUS_LENSRESET:
                        m_funcSetFocusParam(df_focus_callreset_6, 0, 0);
                        break;
                    default:
                    {
                        DOMEDEBUG(DBG_LEVE_ERR, "Unsuported cmd");
                        break;
                    }
                }
            }


            static impl &instance()
            {
                static impl s_impl;
                return s_impl;
            }
        };
    }

    inline void init(const std::function<bool(unsigned int, int, int)>& _funcSetFocusParam)
    {
        return __detail::impl::instance()._init(_funcSetFocusParam);
    }

    inline void deinit()
    {
        return __detail::impl::instance()._deinit();
    }

    inline int GetZoomPositionCur(unsigned int &zoomMax, unsigned int &zoom)
    {
        return __detail::impl::instance()._getZoomPositionCur(zoomMax, zoom);
    }

    inline int GetZoomValue(int &zoom)
    {
        return __detail::impl::instance()._getZoomValue(zoom);
    }

    inline int GetFocusValue(int &focus)
    {
        return __detail::impl::instance()._getFocusValue(focus);
    }

    inline void SetZoomAndFocus(DOME_OPERA_CTRL_CMD_E cmd, int pos)
    {
        return __detail::impl::instance()._setZoomAndFocus(cmd, pos);
    }

}
