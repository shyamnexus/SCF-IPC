#include "dome_comfunc.h"
#include "dome_manage.h"
#include "lensctrl.h"
#include "dome_ptztrack.h"
#if defined(_SUPPORT_INT_V3_)
#include "intelligent.h"
 #endif

namespace dome
{
    namespace detail
    {
 /**
 *
 *  intelligentzone3d
 *
 **/
        struct DomeComFunc::intelligentzone3d : public DomeThreadTask
        {
            typedef struct
            {
                float hFieldViewAngle;
                float vFieldViewAngle;
            } FIELD_VIEW_ANGLE_T;

            typedef struct
            { 
                int x, y, w, h;
                float posRadh;
                float posRadv;
                int zoomFactor;
                char CoverSwitch;				 
                unsigned char reserve[3];
            }VIDEO_COVER_RECT_RAD_S;


            float                                           m_intelligentPara[4][8][3]{};  
            INT_CONTROL_TYPE_E                              m_curIntProcZone;               
            DomePosRadInfo_T                                m_stPosRadInfo{}, m_stPtzPosRadInfoBp{};
            std::function<void(DomePosRadInfo_T&)>          m_getPosRadInfo;
            std::function<float()>                          m_getZoomValue;
            std::function<void(bool,int,Point_t *,int)>       m_upIntelligentZoneCfgFromdome;
            bool                                            m_bSupportLENSDF;
            bool                                            bTarckPresetEnable; 


            intelligentzone3d(  const std::function<void(DomePosRadInfo_T&)>& _getPosRadInfo,
                            const std::function<float()>& _getZoomValue,
                            const std::function<void(bool,int, Point_t *, int)>& _upIntelligentZoneCfgFromdome):
                            //m_fCameraRotate(1.0),
                            DomeThreadTask("dome_intelligent3dZoneProcessTask"),
                            m_getPosRadInfo(_getPosRadInfo),
                            m_getZoomValue(_getZoomValue),
                            m_upIntelligentZoneCfgFromdome(_upIntelligentZoneCfgFromdome),
                            m_curIntProcZone(E_INT_CONTROL_NONE)
            {
                const DomeFuncSwitch_T& stDomeFuncSwitch = domemanage::Instance()->getSwitch();
                m_bSupportLENSDF = stDomeFuncSwitch.bSupportLENSDF;
                bTarckPresetEnable = false;
               
            }

            ~intelligentzone3d() noexcept
            {

            }

            intelligentzone3d(const intelligentzone3d&) = delete;
            intelligentzone3d& operator=(const intelligentzone3d&) = delete;

            void runTask() override
            {
                intelligent3dZoneProcessTask(); 
                
            }

            void intelligent3dZoneProcessTask()
            {
                
                static bool bReadyintelligent3dZone = false;
                 
                if(!bReadyintelligent3dZone)
                {
                     
                    bReadyintelligent3dZone = intelligent3dZoneProcessReady();        
                }
                else
                {
                    intelligent3dZoneProcess();        
                }
                 
            }

            bool intelligent3dZoneProcessReady()
            {
                
                m_getPosRadInfo(m_stPosRadInfo);
                
                if(true == m_stPosRadInfo.isValid)
                {
                    rs_memcpy_s(&m_stPtzPosRadInfoBp, sizeof(DomePosRadInfo_T), &m_stPosRadInfo, sizeof(DomePosRadInfo_T));
                }
                else
                {
                    const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
                    GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
                    Point_t readyPonit[8] = {0};
                    float readyPanCurRad = 0.0;
                    float readyTiltCurRad = 0.0 ;
                    int readyZoomValue = 0;
                    m_curIntProcZone = (INT_CONTROL_TYPE_E)pstDomeParam->stDomeIntelligentParam.u8CurIntProcZone;
                    for (int i = 0; i < 4; i++)
                    {
                        for (int j = 0; j < 8; j++)
                        {
                            readyPonit[j].x = pstDomeParam->stDomeIntelligentParam.RuleLine[i*8 + j].x;
                            readyPonit[j].y = pstDomeParam->stDomeIntelligentParam.RuleLine[i*8 + j].y;
                        }
                        readyPanCurRad = pstDomeParam->stDomeIntelligentParam.BallPosh[i];
                        readyTiltCurRad = pstDomeParam->stDomeIntelligentParam.BallPosv[i];
                        readyZoomValue = pstDomeParam->stDomeIntelligentParam.BallZoom[i];
                        DOMEDEBUG(DBG_LEVE_INFO, "[ljr]readyPanCurRad=%f, readyTiltCurRad=%f", readyPanCurRad, readyTiltCurRad);
                        Save3dintelligentZoneParaPos(i, readyPonit, &readyZoomValue, &readyPanCurRad, &readyTiltCurRad);
                        rs_memset_s(readyPonit, sizeof(readyPonit),  0, sizeof(readyPonit));  
                        
                    }
                    
                    return true;
                }
                domeglobal::secsleep_for(1);
                return false;
            }

            RS_VOID RotatePoint(const Point_t *pSrcPoint, RS_U8 Rotate, Point_t *pDstPoint)
            {
                Size_t tsize;
                Size_t stCurSize;
                Point_t Point = {0};
                RS_S32 tmpX;
                RS_S32 tmpY;
                tsize.w = 704;
                tsize.h = 576;
                stCurSize.w = 704;
                stCurSize.h = 576;

                Point.x = pSrcPoint->x;
                Point.y	= pSrcPoint->y;

                if(Rotate == 1)
                {
                    stCurSize.w = tsize.h;
                    stCurSize.h = tsize.w;
                    tmpX  = pSrcPoint->x;
                    tmpY = pSrcPoint->y;
                    Point.x	 = (tsize.h-tmpY);//tmpY;
                    Point.y	 = tmpX;//(tsize.w - tmpX - tmpW);
                }
                else if(Rotate == 2)
                {
                    Point.x = tsize.w - pSrcPoint->x;
                    Point.y = tsize.h - pSrcPoint->y;
                }
                else if(Rotate == 3)
                {
                    stCurSize.w = tsize.h;
                    stCurSize.h = tsize.w;
                    tmpX  = pSrcPoint->x;
                    tmpY = pSrcPoint->y;
                    Point.x = tmpY;//tmpY;
                    Point.y = (tsize.w - tmpX);
                }

                pDstPoint->x	 = Point.x * tsize.w /  stCurSize.w;
                pDstPoint->y 	 = Point.y * tsize.h / stCurSize.h;

            }


            
            RS_VOID Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene)
            {
                if (pZonePoint == NULL)
                {
                    return;
                }


                if(m_curIntProcZone != intelligentType)
                {
                    m_curIntProcZone = (INT_CONTROL_TYPE_E)intelligentType;
                    rs_memset_s(m_intelligentPara, sizeof(m_intelligentPara),  0, sizeof(m_intelligentPara));  
                }
                Point_t ZonePoint[8] = {0};
                rs_memcpy_s(ZonePoint, sizeof(ZonePoint),  pZonePoint, sizeof(ZonePoint));

                DomePosRadInfo_T stPosInfo{};
                domemanage::Instance()->ptz_GetPosRadInfo(stPosInfo);
                float panCurRad = stPosInfo.posRadh;
                float tiltCurRad = stPosInfo.posRadv;
                int zoomValue;
                lensctrl::Instance()->ptz_GetZoomValue(zoomValue);
                Save3dintelligentZoneParaPos(index, ZonePoint, &zoomValue, &panCurRad, &tiltCurRad);

            }

            RS_VOID Save3dintelligentZoneParaPos(int index, Point_t *pZonePoint, int *pZoom, RS_FLOAT *pPosRadh, RS_FLOAT *pPosRadv)
            {

                float panCurRad = *pPosRadh, tiltCurRad= *pPosRadv;
                int zoomValue = *pZoom;

                for (int i = 0; i < 8; i++)
                {
                    DOMEDEBUG(DBG_LEVE_INFO, "[ljr]pZonePoint[%d].x=%d, pZonePoint[%d].y=%d", i, pZonePoint[i].x, i, pZonePoint[i].y);
                }

                const RS_FLOAT displayConvertWidth = SCREENWIDTH;	
                const RS_FLOAT displayConvertHeight = SCREENHEIGHT;	

                int x[8] = {0};
                int y[8] = {0};

                // if(RS_TRUE == pIpcJParmManage().getFuncSwitch()->IsNeedFlip)
                // {
                //     RS_U8 rotate = 2;
                //     for(int i = 0; i < 8; i++)
                //     {
                //         RotatePoint(&pZonePoint[i], rotate, &pZonePoint[i]);
                //     }   
                // }
                const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
				GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

                if((RS_TRUE == pIpcJParmManage().getFuncSwitch()->IsNeedFlip && 0 == pstCamera[0].Rotate) ||
                (RS_FALSE == pIpcJParmManage().getFuncSwitch()->IsNeedFlip && 2 == pstCamera[0].Rotate))
                {
                    RS_U8 rotate = 2;
                    for(int i = 0; i < 8; i++)
                    {
                        RotatePoint(&pZonePoint[i], 2, &pZonePoint[i]);
                    }  
                }

                for(int i = 0; i < 8; i++)
                {
                    x[i] = pZonePoint[i].x;
                    y[i] = pZonePoint[i].y;
                }

                for(int i = 0; i < 8; i++)
                {
                    Vector3f vec3f;
                    ScreenToCart(x[i], y[i], lensctrl::Instance()->GetFieldAngleH(zoomValue), lensctrl::Instance()->GetFieldAngleV(zoomValue), vec3f, panCurRad, tiltCurRad);
                    m_intelligentPara[index][i][0] = vec3f.x;
                    m_intelligentPara[index][i][1] = vec3f.y;
                    m_intelligentPara[index][i][2] = vec3f.z;
                }
                //DEBUG("(%d, %d) (%d, %d) (%d, %d) (%d, %d)", x[0], y[0], x[1], y[1], x[2], y[2], x[3], y[3]);
                //DEBUG("(%f, %f, %f) (%f, %f, %f) (%f, %f, %f) (%f, %f, %f)", m_intelligentPara[0][0], m_intelligentPara[0][1], m_intelligentPara[0][2], m_intelligentPara[1][0], m_intelligentPara[1][1], m_intelligentPara[1][2], m_intelligentPara[2][0], m_intelligentPara[2][1], m_intelligentPara[2][2], m_intelligentPara[3][0], m_intelligentPara[3][1], m_intelligentPara[3][2]);
                
            }
             array<Point_t, 8> intelligentZoneProcess(int index)
            {
                array<Point_t, 8> stPoint;
                int x[8] = {0};
                int y[8] = {0};
                for(int i = 0; i < 8; i++)
                {
                    //DEBUG("m_intelligentPara(x, y, z)=(%f, %f, %f)", m_intelligentPara[i][0], m_intelligentPara[i][1], m_intelligentPara[i][2]);
                    int ret = CartToScreen(index, i, x[i], y[i]);
                    if(ret != 0)
                    {
                        
                        for(int j = 0; j < 8; j++)
                        {
                            stPoint[j].x = 0;
                            stPoint[j].y = 0;
                        }
                        return stPoint;
                    }
                    stPoint[i].x = x[i];
                    stPoint[i].y = y[i];
                }
                return stPoint;
            }

            bool intelligentZoneProcess(int index, Point_t *pstSrcPoint)
            {
                const RS_FLOAT displayConvertWidth = SCREENWIDTH;	
                const RS_FLOAT displayConvertHeight = SCREENHEIGHT;	
                //MainThread *pMainThread = MainThread::Instance();
                //const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
				GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                auto stPoint = intelligentZoneProcess(index);
                //DEBUG("\033[1;31m== (%d, %d) (%d, %d) (%d, %d) (%d, %d) ==\033[0m\n", stPoint[0].x, stPoint[0].y, \
                //                                                                          stPoint[1].x, stPoint[1].y, \
                //                                                                          stPoint[2].x, stPoint[2].y, \
                //                                                                          stPoint[3].x, stPoint[3].y);

                
                for (int i = 0; i < 8; i++)
                {
                    stPoint[i].x = stPoint[i].x <= 0 ? 0 : stPoint[i].x;
                    stPoint[i].x = stPoint[i].x >= displayConvertWidth ? displayConvertWidth :  stPoint[i].x;
                    stPoint[i].y = stPoint[i].y <= 0 ? 0 : stPoint[i].y;
                    stPoint[i].y = stPoint[i].y >= displayConvertHeight ? displayConvertHeight :  stPoint[i].y;

                    pstSrcPoint[i].x = stPoint[i].x;
                    pstSrcPoint[i].y = stPoint[i].y;
                     //RotatePoint(&pstSrcPoint[i], pstCamera[0].Rotate, &pstSrcPoint[i]);

            
                    DOMEDEBUG(DBG_LEVE_INFO, "[ljr]pstCamera[0].Rotate=%d", pstCamera[0].Rotate);
                    DOMEDEBUG(DBG_LEVE_INFO, "pstSrcPoint[%d].x=%d, pstSrcPoint[%d].y=%d", i, pstSrcPoint[i].x, i, pstSrcPoint[i].y);
                    RotatePoint(&pstSrcPoint[i], 0, &pstSrcPoint[i]);
                //    if(pstCamera[0].Rotate == 2)
                //    {
                //         pstSrcPoint[i].x = 704 - pstSrcPoint[i].x;
                //    }

                }

                
                unsigned char isvalidFlag = 0;
                for (int i = 0; i < 8; i++)
                {
                    if( (stPoint[i].x == 0 || stPoint[i].x == displayConvertWidth) || (stPoint[i].y == 0 || stPoint[i].y == displayConvertHeight) )
                    {
                        isvalidFlag++;
                    }
                }    

                if(isvalidFlag == 8)
                {
                   
                   return false;
                }
                else
                {
                    return true;
                }   
            }


            void intelligent3dZoneProcess()
            {
            #ifdef _SUPPORT_INT_V3_
                bool bHaveEnable = false;
                int ruleNum = 4;  
                const IntelligentRulesInfo_S *pstIntelligentRulesInfo = CIntelligent::Instance()->GettRulesInfo();
                if(pstIntelligentRulesInfo != NULL)
                {
                    if(m_curIntProcZone == E_INT_CONTROL_DLFD)
                    {
                        if(pstIntelligentRulesInfo->stFdRulesInfo.enable == RS_TRUE)
                        {
                            
                            if(pstIntelligentRulesInfo->stFdRulesInfo.rules[0].enable == RS_TRUE && pstIntelligentRulesInfo->stFdRulesInfo.rules[0].type == 1)
                            {
                                bHaveEnable = true;
                            }
                            else
                            {
                                for(int i = 0; i < ruleNum; i++)
                                {
                                    
                                    if(pstIntelligentRulesInfo->stFdRulesInfo.rules[i].enable == RS_TRUE && (pstIntelligentRulesInfo->stFdRulesInfo.rules[i].type == 2))
                                    {
                                        bHaveEnable = true;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    else if(m_curIntProcZone == E_INT_CONTROL_DLPD)
                    {

                        if(pstIntelligentRulesInfo->stTdRulesInfo.enable == RS_TRUE)
                        {
                            for(int i = 0; i < ruleNum; i++)
                            {
                                
                                if((pstIntelligentRulesInfo->stTdRulesInfo.rules[i].enable == RS_TRUE) && (pstIntelligentRulesInfo->stTdRulesInfo.rules[i].type == 2))
                                {
                                    bHaveEnable = true;
                                    break;
                                }
                            }
                        }

                        if(bHaveEnable == true)
                        {
                            
                            if(ptztrack::Instance()->getTrackSceneConvert() == 2) 
                            {
                                bHaveEnable = false;
                                bTarckPresetEnable = true;
                            }
                        }
                    }
                }
                #endif

                DOMEDEBUG(DBG_LEVE_INFO, "[ljr]bHaveEnable=%d", bHaveEnable);
               
                if(bHaveEnable)
                {
                     
                    m_getPosRadInfo(m_stPosRadInfo);
                     
                    if( (m_stPosRadInfo.zoomValue != m_stPtzPosRadInfoBp.zoomValue) ||
                        ((m_stPosRadInfo.isValid) &&
                        (m_stPosRadInfo.posRadh != m_stPtzPosRadInfoBp.posRadh ||
                        m_stPosRadInfo.posRadv != m_stPtzPosRadInfoBp.posRadv)) || (bTarckPresetEnable))
                    {
                        rs_memcpy_s(&m_stPtzPosRadInfoBp, sizeof(DomePosRadInfo_T), &m_stPosRadInfo, sizeof(DomePosRadInfo_T));
                        bTarckPresetEnable = false;

                        bool ret = false;
                        bool bEnable = false;
                        Point_t stSrcPointZone[8];
                        Point_t stMakeSrcPointZone[4*8];
                        rs_memset_s(&stMakeSrcPointZone, sizeof(stMakeSrcPointZone), 0, sizeof(stMakeSrcPointZone));
                        for(int i = 0; i < ruleNum; i++)
                        {
                            rs_memset_s(&stSrcPointZone, sizeof(stSrcPointZone), 0, sizeof(stSrcPointZone));
                            ret = intelligentZoneProcess(i, stSrcPointZone);
                            
                            for(int j=0;j < 8; j++)
                            {
                                stMakeSrcPointZone[i*8 + j].x = stSrcPointZone[j].x;
                                stMakeSrcPointZone[i*8 + j].y = stSrcPointZone[j].y;
                            }   
                        }
                        
                        m_upIntelligentZoneCfgFromdome(ret , 0, stMakeSrcPointZone, m_curIntProcZone);
                    }
                }

                domeglobal::secsleep_for(1);

                return ;
            }
            

            
            int CartToScreen(int index, int rect, int &x, int &y)
            {
                const float param = 1.05;

                
                DomePosRadInfo_T stPosInfo{};
                domemanage::Instance()->ptz_GetPosRadInfo(stPosInfo);
                float panCurRad = stPosInfo.posRadh;
                float tiltCurRad = stPosInfo.posRadv;
                auto fieldRadH = AngleToRad(lensctrl::Instance()->GetFieldAngleH(stPosInfo.zoomValue))*param;
                auto fieldRadV = AngleToRad(lensctrl::Instance()->GetFieldAngleV(stPosInfo.zoomValue))*param;

                auto actualZoom = lensctrl::Instance()->GetZoomToActualMultiple(stPosInfo.zoomValue);
                //DEBUG("actualZoom:%d, stPosInfo.factor:%d, stPosInfo.zoomValue:%d, fieldRadH:%f, fieldRadV:%f\n",actualZoom, stPosInfo.zoomFactor, stPosInfo.zoomValue, fieldRadH, fieldRadV);
                //auto r = (SCREENWIDTH / 2) / std::sin(fieldRadH / 2);
                //auto h = (SCREENWIDTH / 2) / std::tan(fieldRadH / 2);
                //DEBUG("panCurRad:%f, tiltCurRad:%f, fieldRadH:%f, fieldRadV:%f, r:%f, h:%f\n", panCurRad, tiltCurRad, fieldRadH, fieldRadV, r, h);
                
                Vector3f vec3f(m_intelligentPara[index][rect][0], m_intelligentPara[index][rect][1], m_intelligentPara[index][rect][2]);

                
                const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
				GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                if((RS_TRUE == pIpcJParmManage().getFuncSwitch()->IsNeedFlip && 0 == pstCamera[0].Rotate) ||
                    (RS_FALSE == pIpcJParmManage().getFuncSwitch()->IsNeedFlip && 2 == pstCamera[0].Rotate))
                {
                    vec3f = CoordinateTransform(vec3f, Vector3f(0, 0, 0), 0, 0,  panCurRad + PI / 2);
                    vec3f = CoordinateTransform(vec3f, Vector3f(0, 0, 0), -(tiltCurRad + PI / 2), 0, 0);
                    // vec3f = CoordinateTransform(vec3f, Vector3f(0, 0, r), 0, 0, 0);
                }
                else
                {
                    vec3f = CoordinateTransform(vec3f, Vector3f(0, 0, 0), 0, 0,  panCurRad - PI / 2);
                    vec3f = CoordinateTransform(vec3f, Vector3f(0, 0, 0), tiltCurRad + PI / 2, 0, 0);
                    // vec3f = CoordinateTransform(vec3f, Vector3f(0, 0, r), 0, 0, 0);
                }

                
                float panTmp{0}, tiltTmp{0}, rTmp{0};

                CartToSph(vec3f.x, vec3f.y, vec3f.z, panTmp, tiltTmp, rTmp);    
                auto xyr = (tiltTmp + PI/2) * SCREENWIDTH / fieldRadH;          
                vec3f.x = xyr * std::cos(panTmp);
                vec3f.y = xyr * std::sin(panTmp);
                // SphToCart(panTmp, tiltTmp, h, vec3f.x, vec3f.y, vec3f.z);

                
                x = std::round(vec3f.x);
                auto yscale = (SCREENWIDTH/SCREENHEIGHT)/(std::tan(fieldRadH / 2)/std::tan(fieldRadV / 2)); 
                y = std::round(vec3f.y/yscale);
                x += SCREENWIDTH / 2;
                y += SCREENHEIGHT / 2;
                return 0;
            }



#if 0
            void CurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect) 
            {
                float zoomScale = m_getZoomValue();	
                dstRect.left = ((srcRect.left - SCREENWIDTH / 2) / zoomScale + SCREENWIDTH / 2); 
                dstRect.top = ((srcRect.top - SCREENHEIGHT / 2) / zoomScale + SCREENHEIGHT / 2); 
                dstRect.right = srcRect.right / zoomScale;
                dstRect.bottom = srcRect.bottom / zoomScale;
            }
             void intelligentZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
            {
                Rect_t rect = {X, Y, Width, Height};
                intelligentZoneProcess(index, rect);
                X = rect.X;
                Y = rect.Y;
                Width = rect.Width;
                Height = rect.Height;
            }



#endif
        };

    }

    namespace detail
    {
        void DomeComFunc::Init3DIntelligentZone3dHandle(const std::function<void(DomePosRadInfo_T&)>& _getPosRadInfo,
                                                    const std::function<float()>& _getZoomValue,
                                                    const std::function<void(bool,int, Point_t *, int)>& _upIntelligentZoneCfgFromdome)
        {
            if(!m_ptr3Dintelligentzone3dHandle)
            {
                m_ptr3Dintelligentzone3dHandle = make_shared<intelligentzone3d>(_getPosRadInfo, _getZoomValue, _upIntelligentZoneCfgFromdome);
                DomeThreadPool::Instance()->Access().pushThread<DomeCricThread>(m_ptr3Dintelligentzone3dHandle.get());
            }
        }

        void DomeComFunc::Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene)
        {
            if(m_ptr3Dintelligentzone3dHandle)
            {
                m_ptr3Dintelligentzone3dHandle->Save3dintelligentZonePara(index, pZonePoint, intelligentType, ruleLine, scene);
            }
        }

#if 0
        void DomeComFunc::CurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect)
        {
            if(m_ptr3Dintelligentzone3dHandle)
            {
                m_ptr3Dintelligentzone3dHandle->CurrentToOriginalRect(srcRect,  dstRect);
            }
        }



        void DomeComFunc::intelligentZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
        {
            if(m_ptr3Dintelligentzone3dHandle)
            {
                m_ptr3Dintelligentzone3dHandle->intelligentZoneProcess(index, X, Y, Width, Height);
            }
        }

        void DomeComFunc::CoverRefreshDisplayFactor()
        {
            if(m_ptr3Dintelligentzone3dHandle)
            {
                m_ptr3Dintelligentzone3dHandle->CoverRefreshDisplayFactor();
            }
        }
#endif
    }
}
