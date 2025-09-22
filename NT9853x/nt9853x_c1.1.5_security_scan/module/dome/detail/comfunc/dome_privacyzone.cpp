#include "dome_comfunc.h"
#include "dome_manage.h"
#include "lensctrl.h"

namespace dome
{
    namespace detail
    {
 /**
 *
 *  privateZone3d
 *
 **/
        struct DomeComFunc::privateZone3d : public DomeThreadTask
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

            //float                                           m_fCameraRotate;
            // float                                           m_fpMaxFieldAngle;
            // float                                           m_ftMaxFieldAngle;
            float                                           m_privacyPara[MAX_COVER_NUM][4][3]{};                  
            DomePosRadInfo_T                                m_stPosRadInfo{}, m_stPtzPosRadInfoBp{};
            std::function<void(DomePosRadInfo_T&)>          m_getPosRadInfo;
            std::function<float()>                          m_getZoomValue;
            std::function<void(bool,int,DomeRect_T&)>       m_upCoverCfgFromdome;
            bool                                            m_bDisplay_Refresh;  
            bool                                            m_bSupportLENSDF;
            //std::function<void()>                           m_upSavedataCoverParm;
            //std::unique_ptr<DomeThread>                     m_ThisModeDomeThread;

            privateZone3d(  const std::function<void(DomePosRadInfo_T&)>& _getPosRadInfo,
                            const std::function<float()>& _getZoomValue,
                            const std::function<void(bool,int, DomeRect_T&)>& _upCoverCfgFromdome):
                            //m_fCameraRotate(1.0),
                            DomeThreadTask("dome_Privacy3dZoneProcessTask"),
                            m_getPosRadInfo(_getPosRadInfo),
                            m_getZoomValue(_getZoomValue),
                            m_upCoverCfgFromdome(_upCoverCfgFromdome),
                            m_bDisplay_Refresh(false)
            {
                const DomeFuncSwitch_T& stDomeFuncSwitch = domemanage::Instance()->getSwitch();
                m_bSupportLENSDF = stDomeFuncSwitch.bSupportLENSDF;
                // float fHorizontalMaxFA = lensctrl::Instance()->GetHorizontalFieldAngleAtOne();
                // float fVerticalTMaxFA = lensctrl::Instance()->GetVerticalFieldAngleAtOne();
                
                

                // m_ThisModeDomeThread = std::make_unique<DomeThread>(std::bind(&privateZone3d::Privacy3dZoneProcessTask, this),
                //                                                     std::string("dome_Privacy3dZoneProcessTask"));
                // m_ThisModeDomeThread->startModeHandle();
            }

            ~privateZone3d() noexcept
            {
                // if(m_ThisModeDomeThread)
                // {
                //     m_ThisModeDomeThread->stopModeHandle();
                //     m_ThisModeDomeThread = nullptr;
                // }
            }

            privateZone3d(const privateZone3d&) = delete;
            privateZone3d& operator=(const privateZone3d&) = delete;

            void runTask() override
            {
                Privacy3dZoneProcessTask();
            }

            void CurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect) 
            {
                float zoomScale = m_getZoomValue();	
                dstRect.left = ((srcRect.left - SCREENWIDTH / 2) / zoomScale + SCREENWIDTH / 2); 
                dstRect.top = ((srcRect.top - SCREENHEIGHT / 2) / zoomScale + SCREENHEIGHT / 2); 
                dstRect.right = srcRect.right / zoomScale;
                dstRect.bottom = srcRect.bottom / zoomScale;
            }

            void Privacy3dZoneProcessTask()
            {
                static bool bReadyPrivacy3dZone = false;
                if(!bReadyPrivacy3dZone)
                {
                    bReadyPrivacy3dZone = Privacy3dZoneProcessReady();
                }
                else
                {
                    Privacy3dZoneProcess();
                }
            }

            bool Privacy3dZoneProcessReady()
            {
                m_getPosRadInfo(m_stPosRadInfo);
                if(true == m_stPosRadInfo.isValid)
                {
                    rs_memcpy_s(&m_stPtzPosRadInfoBp, sizeof(DomePosRadInfo_T), &m_stPosRadInfo, sizeof(DomePosRadInfo_T));
                }
                else
                {
                    //const IpcSysJsonPara::CoverParam_t (*pCover)[MAX_COVER_NUM] = (const IpcSysJsonPara::CoverParam_t (*)[MAX_COVER_NUM])pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CoverParam_t>(IpcSysJsonPara::TYPE_LIVE_COVER);
                    IpcSysJsonPara::CoverParam_t (*pCover)[MAX_COVER_NUM] = NULL;
					GetStructPtrArrayM(pCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);

                    for(int i = 0; i < MAX_COVER_NUM; ++i)
                    {
                        
                        int zoom = pCover[0][i].BallZoom;
                        float posRadh = pCover[0][i].BallPosh;
                        float posRadv = pCover[0][i].BallPosv;
                        Save3dPrivacyZonePara(i, pCover[0][i].Rect, &zoom, &posRadh, &posRadv);
                    }
                    return true;
                }
                domeglobal::secsleep_for(1);
                return false;
            }

            void Privacy3dZoneProcess()
            {
                bool bHaveEnable = false;
                //const IpcSysJsonPara::CoverParam_t (*pCover)[MAX_COVER_NUM] = (const IpcSysJsonPara::CoverParam_t (*)[MAX_COVER_NUM])pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CoverParam_t>(IpcSysJsonPara::TYPE_LIVE_COVER);
                IpcSysJsonPara::CoverParam_t (*pCover)[MAX_COVER_NUM] = NULL;
				GetStructPtrArrayM(pCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
                for(int i = 0; i < MAX_COVER_NUM; i++)
                {
                    if(pCover[0][i].CoverEnable == RS_TRUE && pCover[0][i].CoverSwitch == RS_TRUE)
                    {
                        bHaveEnable = true;
                        break;
                    }
                }

                if(bHaveEnable)
                {
                    m_getPosRadInfo(m_stPosRadInfo);
                    if( (m_stPosRadInfo.zoomValue != m_stPtzPosRadInfoBp.zoomValue) ||
                        ((m_stPosRadInfo.isValid) &&
                        (m_stPosRadInfo.posRadh != m_stPtzPosRadInfoBp.posRadh ||
                        m_stPosRadInfo.posRadv != m_stPtzPosRadInfoBp.posRadv)) || m_bDisplay_Refresh)
                    {
                        rs_memcpy_s(&m_stPtzPosRadInfoBp, sizeof(DomePosRadInfo_T), &m_stPosRadInfo, sizeof(DomePosRadInfo_T));
                        m_bDisplay_Refresh = false;
                        // PRINT_TIME_START();
                        // PRINT_TIMESTAMP("draw rect start");

                        bool ret = false;
                        bool bEnable = false;
                        DomeRect_T stDstRotCoverRECT{0,4,0,4};
                        Rect_t stSrcRotCoverRECT{};
                        DomeRect_T stDstCoverRECT{};
                        for(int i = 0; i < MAX_COVER_NUM; i++)
                        {
                            if(pCover[0][i].CoverEnable == RS_TRUE && pCover[0][i].CoverSwitch == RS_TRUE)
                            {
        
                                //DEBUG("\033[1;31;40m<%s>(%d)[ljr]lensctrl::Instance()->GetCurZoomDisplayMultiple()=%d, pCover[0][i].DisplayFactor:%d\033[0m\n", __func__, __LINE__, lensctrl::Instance()->GetCurZoomDisplayMultiple(), pCover[0][i].DisplayFactor);
                                if((lensctrl::Instance()->GetCurZoomDisplayMultiple() >= pCover[0][i].DisplayFactor) || m_bSupportLENSDF)
                                {
                                    ret = true;
                                }
                                else
                                {
                                    ret = false;
                                }
                                rs_memset_s(&stSrcRotCoverRECT, sizeof(Rect_t), 0, sizeof(Rect_t));
                                rs_memset_s(&stDstCoverRECT, sizeof(DomeRect_T), 0, sizeof(DomeRect_T));
                                PrivacyZoneProcess(i, stSrcRotCoverRECT);
                                if(0 == stSrcRotCoverRECT.Width || 0 == stSrcRotCoverRECT.Height)
                                {
                                    bEnable = false;
                                }
                                else
                                {
                                    bEnable = true;
                                }
                                stDstCoverRECT.left = stSrcRotCoverRECT.X;
                                stDstCoverRECT.top = stSrcRotCoverRECT.Y;
                                stDstCoverRECT.right = stSrcRotCoverRECT.X + stSrcRotCoverRECT.Width;
                                stDstCoverRECT.bottom = stSrcRotCoverRECT.Y - stSrcRotCoverRECT.Height;
                                stDstRotCoverRECT = stDstCoverRECT;
                            }
                            else
                            {
                                ret = false;
                                stDstRotCoverRECT = {0,4,0,4};
                            }
                            
                            m_upCoverCfgFromdome(ret == true ? bEnable:false, i, stDstRotCoverRECT);
                        }
                        // PRINT_TIMESTAMP("draw rect end");
                        // PRINT_TIME_END("draw rect");
                    }
                    else
                    {
                        domeglobal::msleep_for(5);
                    }
                }
                else
                {
                    domeglobal::secsleep_for(1);
                }

                // else
                // {
                //     bool bHaveEnable = false;
                //     const CoverParam_t (*pCover)[MAX_COVER_NUM] = (const CoverParam_t (*)[MAX_COVER_NUM])IpcParameter::Instance()->GetStructPtr<CoverParam_t>(TYPE_LIVE_COVER);
                //     for(int i = 0; i < MAX_COVER_NUM; i++)
                //     {
                //         if(pCover[0][i].CoverEnable == RS_TRUE && pCover[0][i].CoverSwitch == RS_TRUE)
                //         {
                //             bHaveEnable = true;
                //             break;
                //         }
                //     }

                //     if(bHaveEnable)
                //     {
                //         domeglobal::msleep_for(500);
                //     }
                //     else
                //     {
                //         domeglobal::secsleep_for(1);
                //     }
                // }
                return ;
            }

            RS_VOID Save3dPrivacyZonePara(int index, Rect_t rect, int *pZoom, RS_FLOAT *pPosRadh, RS_FLOAT *pPosRadv)
            {
                //DEBUG("OK");
                float panCurRad = *pPosRadh, tiltCurRad= *pPosRadv;
                int zoomValue = *pZoom;


                const RS_FLOAT displayConvertWidth = SCREENWIDTH;	
                const RS_FLOAT displayConvertHeight = SCREENHEIGHT;	

                //const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
				GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                int x[4] = {0};
                int y[4] = {0};

                if(RS_TRUE == pIpcJParmManage().getFuncSwitch()->IsNeedFlip)
                {
                    RS_U8 rotate = 2;
                    RotateRect(&rect, rotate, &rect);
                }

                x[0] = rect.X;
                y[0] = rect.Y;
                x[1] = x[0] + rect.Width;
                y[1] = y[0];
                x[2] = x[0];
                y[2] = y[0] + rect.Height;
                x[3] = x[0] + rect.Width;
                y[3] = y[0] + rect.Height;
                for(int i = 0; i < 4; i++)
                {
                    Vector3f vec3f;
                    ScreenToCart(x[i], y[i], lensctrl::Instance()->GetFieldAngleH(zoomValue), lensctrl::Instance()->GetFieldAngleV(zoomValue), vec3f, panCurRad, tiltCurRad);
                    m_privacyPara[index][i][0] = vec3f.x;
                    m_privacyPara[index][i][1] = vec3f.y;
                    m_privacyPara[index][i][2] = vec3f.z;
                }
                //DEBUG("(%d, %d) (%d, %d) (%d, %d) (%d, %d)", x[0], y[0], x[1], y[1], x[2], y[2], x[3], y[3]);
                //DEBUG("(%f, %f, %f) (%f, %f, %f) (%f, %f, %f) (%f, %f, %f)", m_privacyPara[0][0], m_privacyPara[0][1], m_privacyPara[0][2], m_privacyPara[1][0], m_privacyPara[1][1], m_privacyPara[1][2], m_privacyPara[2][0], m_privacyPara[2][1], m_privacyPara[2][2], m_privacyPara[3][0], m_privacyPara[3][1], m_privacyPara[3][2]);
            }

            

            RS_VOID Save3dPrivacyZonePara(int index, int X, int Y, int Width, int Height)
            {
                Rect_t rect = {X, Y, Width, Height};
                DomePosRadInfo_T stPosInfo{};
                domemanage::Instance()->ptz_GetPosRadInfo(stPosInfo);
                float panCurRad = stPosInfo.posRadh;
                float tiltCurRad = stPosInfo.posRadv;
                int zoomValue;
                lensctrl::Instance()->ptz_GetZoomValue(zoomValue);
                Save3dPrivacyZonePara(index, rect, &zoomValue, &panCurRad, &tiltCurRad);
                
            }

            RS_VOID CoverRefreshDisplayFactor()
            {
                m_bDisplay_Refresh = true;
            }

            array<Point_t, 4> PrivacyZoneProcess(int index)
            {
                array<Point_t, 4> stPoint;
                int x[4] = {0};
                int y[4] = {0};
                for(int i = 0; i < 4; i++)
                {
                    //DEBUG("m_privacyPara(x, y, z)=(%f, %f, %f)", m_privacyPara[i][0], m_privacyPara[i][1], m_privacyPara[i][2]);
                    int ret = CartToScreen(index, i, x[i], y[i]);
                    if(ret != 0)
                    {
                        
                        for(int j = 0; j < 4; j++)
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

            void PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
            {
                Rect_t rect = {X, Y, Width, Height};
                PrivacyZoneProcess(index, rect);
                X = rect.X;
                Y = rect.Y;
                Width = rect.Width;
                Height = rect.Height;
            }
#if 1
            void PrivacyZoneProcess(int index, Rect_t& rect)
            {
                const RS_FLOAT displayConvertWidth = SCREENWIDTH;	
                const RS_FLOAT displayConvertHeight = SCREENHEIGHT;	
                //MainThread *pMainThread = MainThread::Instance();
                //const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
				GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                auto stPoint = PrivacyZoneProcess(index);
                //DEBUG("\033[1;31m== (%d, %d) (%d, %d) (%d, %d) (%d, %d) ==\033[0m\n", stPoint[0].x, stPoint[0].y, \
                //                                                                          stPoint[1].x, stPoint[1].y, \
                //                                                                          stPoint[2].x, stPoint[2].y, \
                //                                                                          stPoint[3].x, stPoint[3].y);
                int xMin = min(min(min(stPoint[0].x, stPoint[1].x), stPoint[2].x), stPoint[3].x);
                int yMin = min(min(min(stPoint[0].y, stPoint[1].y), stPoint[2].y), stPoint[3].y);
                int xMax = max(max(max(stPoint[0].x, stPoint[1].x), stPoint[2].x), stPoint[3].x);
                int yMax = max(max(max(stPoint[0].y, stPoint[1].y), stPoint[2].y), stPoint[3].y);
                xMin = max(min(xMin, (int)displayConvertWidth), 0);
                yMin = max(min(yMin, (int)displayConvertHeight), 0);
                xMax = max(min(xMax, (int)displayConvertWidth), 0);
                yMax = max(min(yMax, (int)displayConvertHeight), 0);
                rect.X = xMin;
                rect.Y = yMin;
                rect.Width = xMax - xMin;
                rect.Height = yMax - yMin;

                // if((RS_TRUE == pMainThread->m_pSysPara->getFuncSwitch()->IsNeedFlip && 0 == pstCamera[0].Rotate) ||
                // 	(RS_FALSE == pMainThread->m_pSysPara->getFuncSwitch()->IsNeedFlip && 2 == pstCamera[0].Rotate))
                // {
                // 	rect.X = xMax;
                // 	rect.Y = yMax;
                // }
                RotateRect(&rect, pstCamera[0].Rotate, &rect);
                //DEBUG("\033[1;31m== rect(%d, %d, %d, %d)==\033[0m\n", rect.X, rect.Y, rect.Width, rect.Height);
            }

#else
            void PrivacyZoneProcess(int index, Rect_t& rect)
            {
                const RS_FLOAT displayConvertWidth = SCREENWIDTH;	
                const RS_FLOAT displayConvertHeight = SCREENHEIGHT;	
                // MainThread *pMainThread = MainThread::Instance();
                const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
				GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                IpcSysJsonPara::CoverParam_t (*pCover)[MAX_COVER_NUM] = NULL;
				GetStructPtrArrayM(pCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
                
                float f32FocalLength = lensctrl::Instance()->ZoomToFocalLength(pCover[0][index].BallZoom);

                auto stPoint = PrivacyZoneProcess(index);
                int xMin = min(min(min(stPoint[0].x, stPoint[1].x), stPoint[2].x), stPoint[3].x);
                int yMin = min(min(min(stPoint[0].y, stPoint[1].y), stPoint[2].y), stPoint[3].y);
                int xMax = max(max(max(stPoint[0].x, stPoint[1].x), stPoint[2].x), stPoint[3].x);
                int yMax = max(max(max(stPoint[0].y, stPoint[1].y), stPoint[2].y), stPoint[3].y);
                xMin = max(min(xMin, (int)displayConvertWidth), 0);
                yMin = max(min(yMin, (int)displayConvertHeight), 0);
                xMax = max(min(xMax, (int)displayConvertWidth), 0);
                yMax = max(min(yMax, (int)displayConvertHeight), 0);
                rect.X = xMin;
                rect.Y = yMin;
                rect.Width = xMax - xMin;
                rect.Height = yMax - yMin;
                DEBUG("\033[1;31m== index %d zoom %d rect(%d, %d, %d, %d)==\033[0m\n", index, pCover[0][index].BallZoom, rect.X, rect.Y, rect.Width, rect.Height);
                 
                RotateRect(&rect, pstCamera[0].Rotate, &rect);


                DEBUG("\033[1;31m== rect(%d, %d, %d, %d)==\033[0m\n", rect.X, rect.Y, rect.Width, rect.Height);

                Point_t CenterPos;
                CenterPos.x = rect.X + rect.Width / 2;
                CenterPos.y = rect.Y + rect.Height / 2;

                DEBUG("\033[1;31m== Point_t(%d, %d)==\033[0m\n", CenterPos.x, CenterPos.y);
                DomePosRadInfo_T stPosInfo{};
                domemanage::Instance()->ptz_GetPosRadInfo(stPosInfo);
                
                float f32CurFocalLength = lensctrl::Instance()->ZoomToFocalLength(stPosInfo.zoomValue);
                {
                    int coefficient = RangeMap(f32CurFocalLength, f32FocalLength, 15.6, 1000, 2000);
                    DEBUG("\033[1;31m== f32FocalLength = %f f32CurFocalLength = %f coefficient(%d)==\033[0m\n", f32FocalLength, f32CurFocalLength, coefficient);
                    rect.Width *= coefficient;
                    rect.Height *= coefficient;
                }

                
                rect.Width /= 1000;
                rect.Height /= 1000;
                DEBUG("\033[1;31m== Point_t(%d, %d)==\033[0m\n", CenterPos.x, CenterPos.y);
                
                rect.X = (CenterPos.x - rect.Width / 2) <= 0 ? 0 : (CenterPos.x - rect.Width / 2);
                rect.Y = (CenterPos.y - rect.Height / 2) <= 0 ? 0 : (CenterPos.y - rect.Height / 2);
                DEBUG("\033[1;31m== rect(%d, %d, %d, %d)==\033[0m\n", rect.X, rect.Y, rect.Width, rect.Height);
            }
#endif

            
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
                
                Vector3f vec3f(m_privacyPara[index][rect][0], m_privacyPara[index][rect][1], m_privacyPara[index][rect][2]);

                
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
                
                if (tiltTmp < -PI/2 || tiltTmp > 0)
                {
                    return -1;
                }
                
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
        };

    }

    namespace detail
    {
        void DomeComFunc::Init3DPrivateZone3dHandle(const std::function<void(DomePosRadInfo_T&)>& _getPosRadInfo,
                                                    const std::function<float()>& _getZoomValue,
                                                    const std::function<void(bool,int, DomeRect_T&)>& _upCoverCfgFromdome)
        {
            if(!m_ptr3DPrivateZone3dHandle)
            {
                m_ptr3DPrivateZone3dHandle = make_shared<privateZone3d>(_getPosRadInfo, _getZoomValue, _upCoverCfgFromdome);
                DomeThreadPool::Instance()->Access().pushThread<DomeCricThread>(m_ptr3DPrivateZone3dHandle.get());
            }
        }

        void DomeComFunc::CurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect)
        {
            if(m_ptr3DPrivateZone3dHandle)
            {
                m_ptr3DPrivateZone3dHandle->CurrentToOriginalRect(srcRect,  dstRect);
            }
        }

        void DomeComFunc::Save3dPrivacyZonePara(int index, int X, int Y, int Width, int Height)
        {
            if(m_ptr3DPrivateZone3dHandle)
            {
                m_ptr3DPrivateZone3dHandle->Save3dPrivacyZonePara(index, X, Y, Width, Height);
            }
        }

        void DomeComFunc::PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
        {
            if(m_ptr3DPrivateZone3dHandle)
            {
                m_ptr3DPrivateZone3dHandle->PrivacyZoneProcess(index, X, Y, Width, Height);
            }
        }

        void DomeComFunc::CoverRefreshDisplayFactor()
        {
            if(m_ptr3DPrivateZone3dHandle)
            {
                m_ptr3DPrivateZone3dHandle->CoverRefreshDisplayFactor();
            }
        }
    }
}