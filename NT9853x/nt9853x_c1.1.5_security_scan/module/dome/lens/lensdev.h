#pragma once

#include "dome_debug.h"
#include "intf_rsfocus.h"

namespace lensdev
{
    typedef struct
    {
        float hFieldViewAngle;
        float vFieldViewAngle;
    } tFieldViewAngle;

    typedef struct
    {
        
        int s32FactorActMax;				
        int s32FactorDisMax;				
        int *pFactorActTransform;
        int *pFactorDisTransform;

        float SensorImageAreaWidth;		
        float SensorImageAreaHight;		
        float AppImageAreaWidth;			
        float AppImageAreaHight;			
        float FocalLengthAtOne;			
        float P_MaxFiledAngle;			
        float T_MaxFiledAngle;			
    } PtzProductParamConfig_t;

    namespace __detail
    {

        enum parse_sensor_type
        {
            parse_sensor_none_0 = 0,
            parse_sensor_imx307_29 = 29,
            parse_sensor_sc8238_38 = 38,
            parse_sensor_os05a20_41 = 41,
            parse_sensor_sc200ai_48 = 48,
            parse_sensor_sc4210_49 = 49,
			parse_sensor_sc850sl_55 = 55,
            parse_sensor_os08c10_60 = 60,
        };
             static const int g_factorActMax_F028w = 24;
            static const int g_factorActTransform_F028w[g_factorActMax_F028w + 1] = {
                0, 6084, 8691, 10247, 11320, 12135, 12800, 13358, 13830, 14249, 14614, 14925, 15193, 15418, 15611,
                15772, 15901, 16008, 16094, 16169, 16223, 16277, 16320, 16352, 16384
            };
            
            static const int g_factorDisMax_F028w = 33;
            static const int g_factorDisTransform_F028w[g_factorDisMax_F028w + 1] = {
                0, 4989, 7468, 9024, 10129, 10966, 11642, 12199, 12682, 13111, 13487, 13830, 14142, 14420, 14667,
                14903, 15107, 15279, 15440, 15579, 15697, 15805, 15901, 15976, 16051, 16105, 16159, 16202, 16245,
                16277, 16309, 16341, 16363, 16384
            };

            
            
            static const int g_factorActMax_F162z = 14;
            static const int g_factorActTransform_F162z[g_factorActMax_F162z + 1] = {
                0, 5905, 8645, 10355, 11583, 12541, 13328, 13993, 14562, 15045, 15447, 15772, 16031, 16232, 16384
            };
            
            static const int g_factorDisMax_F162z = 18;
            static const int g_factorDisTransform_F162z[g_factorDisMax_F162z + 1] = {
                0, 5021, 7614, 9291, 10509, 11462, 12244, 12908, 13485, 13993, 14444, 14841, 15187, 15486, 15740,
                15951, 16127, 16269, 16384
            };

            
            
            static const int g_factorActMax_F027z = 19;
            static const int g_factorActTransform_F027z[g_factorActMax_F027z + 1] = {
                0, 6099, 8762, 10369, 11495, 12358, 13058, 13646, 14150, 14583, 14954, 15268, 15529, 15742, 15916,
                16056, 16168, 16257, 16328, 16384
            };
            
            static const int g_factorDisMax_F027z = 25;
            static const int g_factorDisTransform_F027z[g_factorDisMax_F027z + 1] = {
                0, 5140, 7682, 9282, 10421, 11295, 12003, 12597, 13109, 13558, 13958, 14314, 14631, 14913, 15161,
                15379, 15566, 15727, 15864, 15981, 16081, 16164, 16234, 16293, 16343, 16384
            };
			
			
            
            static const int g_factorActMax_T5097n = 20;
            static const int g_factorActTransform_T5097n[g_factorActMax_T5097n + 1] = {
                0, 5700, 8242, 9801, 10895, 11757, 12458, 13068, 13613, 14107, 14538, 14917, 15260, 15498, 15723,
                15914, 16008, 16102, 16196, 16290, 16384
            };
            
            static const int g_factorDisMax_T5097n = 25;
            static const int g_factorDisTransform_T5097n[g_factorDisMax_T5097n + 1] = {
                0, 4954, 7398, 8952, 10054, 10895, 11593, 12186, 12708, 13180, 13613, 14007, 14367, 14710, 14985,
                15260, 15454, 15633, 15813, 15933, 16008, 16083, 16158, 16234, 16309, 16384

            };

            
            
            static const int g_factorActMax_F143t = 27;
            static const int g_factorActTransform_F143t[g_factorActMax_F143t + 1] =  {
                0, 5647, 8209, 9775, 10866, 11693, 12344, 12879, 13327, 13706, 14039, 14323, 14574, 14798, 14994, 
                15177, 15340, 15489, 15625, 15754, 15876, 15984, 16072, 16147, 16215, 16276, 16330, 16384
            };
            
            static const int g_factorDisMax_F143t = 37;
            static const int g_factorDisTransform_F143t[g_factorDisMax_F143t + 1] = {
                0, 5647, 8209, 9775, 10866, 11000, 11500, 11693, 12000, 12344, 12500, 12879, 13000, 13327, 13500, 
                13706, 14000, 14039, 14323, 14500, 14574, 14798, 14994, 15000, 15177, 15340, 15489, 15625, 15754, 
                15876, 15984, 16000, 16072, 16147, 16215, 16276, 16330, 16384
            };
        /**************************************************************************************************/

        
	    // const int g_fnoToPirisValue_F028W[11] = {0, 0, 0, 0, 0, 185, 140, 95, 50, 5, 0};
        
        // const float g_focalLengthToPirisValue_F028W[17][2] = {{5.27, 0}, {5.83, 16}, {6.50, 33}, {7.29, 50}, {8.26, 68}, {9.45, 85}, {10.93, 102},
        //                                                                 {12.80, 111}, {15.23, 120}, {18.43, 130}, {22.73, 139}, {28.58, 148}, {36.58, 158},
        //                                                                 {47.48, 167}, {63.01, 176}, {95.10, 185}, {143.98, 185}};

        const int g_fnoToPirisValue_F028W[11] = {0, 0, 0, 0,0, 241, 198, 133, 46, 0,0};
         
        const float g_focalLengthToPirisValue_F028W[25][2] = {
            {5.3, 136}, {5.48, 136}, {6.04, 136}, 
            {6.48, 136}, {6.97, 136}, {7.52, 136}, {8.14, 136}, 
            {8.86, 136}, {9.67, 136}, {10.62, 136}, {11.71, 131}, 
            {13.00, 127}, {14.51, 121}, {16.31, 117}, {18.47, 123}, {21.08, 130},{24.24, 132}, {28.11, 137}, {32.83, 147},
            {38.59, 152}, {45.61, 162}, {54.28, 169}, {65.65, 182}, {83.81, 192}, {132.5, 174}};

         const int g_fnoToPirisValue_T5097N[11] = {0, 0, 0, 0,0,  370, 335,282 , 211, 105,0};//{0, 0, 0, 0, 0, 0, 0, 284, 80, 73, 0};
        const float g_focalLengthToPirisValue_T5097N[21][2] = {
            {5.35, 73}, {5.82, 86}, {6.36, 101}, {6.98, 118}, 
            {7.7, 138}, {8.54, 161}, {9.52, 188}, {10.69, 221},     
            {12.08, 217}, {13.76, 212}, {15.81, 206}, {18.3, 210}, 
            {21.4, 216}, {25.28, 219}, {30.11, 221}, {35.93, 239}, 
            {43.07, 249}, {51.4, 259}, {61.62, 272}, {77.03, 282}, {112.35, 325}};


        const int g_fnoToPirisValue_F027Z[11] = {0, 0, 0, 0, 0, 248, 207, 145, 63, 0,0};
        const float g_focalLengthToPirisValue_F027Z[20][2] = {
            {5.54, 185}, {6.03, 187}, {6.57, 190}, {7.2, 192}, {7.92, 196}, {8.77, 200}, {9.77, 204}, {10.95, 210}, 
            {12.37, 211}, {14.09, 211}, {16.19, 213}, {18.79, 205}, {22.03, 194}, {26.10, 187}, {31.24, 194}, 
            {37.73, 210}, {45.95, 217}, {56.63, 216}, {72.48, 232}, {110.81, 207}};

        const int g_fnoToPirisValue_F143T[11] = {0, 0, 0, 0, 0, 715, 652, 556, 428, 350, 0};
        const float g_focalLengthToPirisValue_F143T[28][2] = {
            {6.79, 412}, {7.24, 424}, {7.75, 437}, {8.3, 451}, {8.92, 467}, {9.61, 485}, {10.37, 504}, {11.22, 526}, 
            {12.19, 551}, {13.28, 579}, {14.54, 588}, {15.96, 590}, {17.58, 592}, {19.44, 594}, {21.6, 594}, {24.13, 592}, 
            {27.09, 590}, {30.61, 587}, {34.8, 584}, {39.84, 582}, {45.94, 575}, {54.43, 570},{62.75, 595},{74.62, 615}, {90.26, 626}, {111.72, 634}, {141.78, 640}, {190.39, 645}};



         /**************************************************************************************************/
        #ifndef PI
        #define PI 3.1415926
        #endif


        class impl
        {
            
            bool m_binit;
            int  m_s32SensorType;
            ParmFocusLenFg_E m_ePtzLensType;
            PtzProductParamConfig_t m_ptzProductParamConfig;
            int m_fnoToPirisValue[11]{};
            float m_focalLengthToPirisValue[64][2]{};
        public:
            impl():m_binit(false),m_s32SensorType(parse_sensor_none_0),m_ePtzLensType((ParmFocusLenFg_E)0x00),m_ptzProductParamConfig({})
            {
            	rs_memset_s(m_fnoToPirisValue, sizeof(m_fnoToPirisValue), 0, sizeof(m_fnoToPirisValue));
				rs_memset_s(m_focalLengthToPirisValue, sizeof(m_focalLengthToPirisValue), 0, sizeof(m_focalLengthToPirisValue));
			}

            bool _parseLensType()
            {
                if(parmfocusF028WlenFg_1 == m_ePtzLensType)
                {
                    m_ptzProductParamConfig.FocalLengthAtOne = 5.3;
                    m_ptzProductParamConfig.s32FactorActMax = g_factorActMax_F028w;
                    m_ptzProductParamConfig.pFactorActTransform = (int *)malloc(sizeof(g_factorActTransform_F028w));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorActTransform, sizeof(g_factorActTransform_F028w), g_factorActTransform_F028w, sizeof(g_factorActTransform_F028w));
                    m_ptzProductParamConfig.s32FactorDisMax = g_factorDisMax_F028w;
                    m_ptzProductParamConfig.pFactorDisTransform = (int *)malloc(sizeof(g_factorDisTransform_F028w));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorDisTransform, sizeof(g_factorDisTransform_F028w), g_factorDisTransform_F028w, sizeof(g_factorDisTransform_F028w));
					rs_memcpy_s(m_fnoToPirisValue, sizeof(g_fnoToPirisValue_F028W), g_fnoToPirisValue_F028W, sizeof(g_fnoToPirisValue_F028W));
					rs_memcpy_s(m_focalLengthToPirisValue, sizeof(g_focalLengthToPirisValue_F028W), g_focalLengthToPirisValue_F028W, sizeof(g_focalLengthToPirisValue_F028W));
				}
                else if(parmfocusF162ZlenFg_2 == m_ePtzLensType)
                {
                    m_ptzProductParamConfig.FocalLengthAtOne = 5.8;
                    m_ptzProductParamConfig.s32FactorActMax = g_factorActMax_F162z;
                    m_ptzProductParamConfig.pFactorActTransform = (int *)malloc(sizeof(g_factorActTransform_F162z));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorActTransform, sizeof(g_factorActTransform_F162z), g_factorActTransform_F162z, sizeof(g_factorActTransform_F162z));
                    m_ptzProductParamConfig.s32FactorDisMax = g_factorDisMax_F162z;
                    m_ptzProductParamConfig.pFactorDisTransform = (int *)malloc(sizeof(g_factorDisTransform_F162z));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorDisTransform, sizeof(g_factorDisTransform_F162z), g_factorDisTransform_F162z, sizeof(g_factorDisTransform_F162z));
                }
                else if(parmfocusF027ZlenFg_3 == m_ePtzLensType)
                {
                    m_ptzProductParamConfig.FocalLengthAtOne = 5.54;
                    m_ptzProductParamConfig.s32FactorActMax = g_factorActMax_F027z;
                    m_ptzProductParamConfig.pFactorActTransform = (int *)malloc(sizeof(g_factorActTransform_F027z));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorActTransform, sizeof(g_factorActTransform_F027z), g_factorActTransform_F027z, sizeof(g_factorActTransform_F027z));
                    m_ptzProductParamConfig.s32FactorDisMax = g_factorDisMax_F027z;
                    m_ptzProductParamConfig.pFactorDisTransform = (int *)malloc(sizeof(g_factorDisTransform_F027z));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorDisTransform, sizeof(g_factorDisTransform_F027z), g_factorDisTransform_F027z, sizeof(g_factorDisTransform_F027z));
					rs_memcpy_s(m_fnoToPirisValue, sizeof(g_fnoToPirisValue_F027Z), g_fnoToPirisValue_F027Z, sizeof(g_fnoToPirisValue_F027Z));
					rs_memcpy_s(m_focalLengthToPirisValue, sizeof(g_focalLengthToPirisValue_F027Z), g_focalLengthToPirisValue_F027Z, sizeof(g_focalLengthToPirisValue_F027Z));
                }
                else if(parmdfYt30028FblenFg_4 == m_ePtzLensType)
                {
                    m_ptzProductParamConfig.FocalLengthAtOne = 3.269;
                    m_ptzProductParamConfig.s32FactorActMax = 2;		
                    const int factorActTransform[m_ptzProductParamConfig.s32FactorActMax + 1] = {0, 8120, 16384};
                    m_ptzProductParamConfig.pFactorActTransform = (int *)malloc(sizeof(factorActTransform));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorActTransform, sizeof(factorActTransform), factorActTransform, sizeof(factorActTransform));
                }
                else if(parmdfYt30033FblenFg_5 == m_ePtzLensType)
                {
	                m_ptzProductParamConfig.FocalLengthAtOne = 4.381;
		            m_ptzProductParamConfig.s32FactorActMax = 1;		
		            const int factorActTransform[m_ptzProductParamConfig.s32FactorActMax + 1] = {0, 16384};
                    m_ptzProductParamConfig.pFactorActTransform = (int *)malloc(sizeof(factorActTransform));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorActTransform, sizeof(factorActTransform), factorActTransform, sizeof(factorActTransform));
                }
                else if(parmfocusGdT5097NlenFg_6 == m_ePtzLensType)
                {
                    m_ptzProductParamConfig.FocalLengthAtOne = 5.35;
                    m_ptzProductParamConfig.s32FactorActMax = g_factorActMax_T5097n;
                    m_ptzProductParamConfig.pFactorActTransform = (int *)malloc(sizeof(g_factorActTransform_T5097n));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorActTransform, sizeof(g_factorActTransform_T5097n), g_factorActTransform_T5097n, sizeof(g_factorActTransform_T5097n));
                    m_ptzProductParamConfig.s32FactorDisMax = g_factorDisMax_T5097n;
                    m_ptzProductParamConfig.pFactorDisTransform = (int *)malloc(sizeof(g_factorDisTransform_T5097n));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorDisTransform, sizeof(g_factorDisTransform_T5097n), g_factorDisTransform_T5097n, sizeof(g_factorDisTransform_T5097n));
                    rs_memcpy_s(m_fnoToPirisValue, sizeof(g_fnoToPirisValue_T5097N), g_fnoToPirisValue_T5097N, sizeof(g_fnoToPirisValue_T5097N));
                    rs_memcpy_s(m_focalLengthToPirisValue, sizeof(g_focalLengthToPirisValue_T5097N), g_focalLengthToPirisValue_T5097N, sizeof(g_focalLengthToPirisValue_T5097N));

                }  
                else if(parmfocusF143TlenFg_8 == m_ePtzLensType)
                {
                    m_ptzProductParamConfig.FocalLengthAtOne = 6.79;
                    m_ptzProductParamConfig.s32FactorActMax = g_factorActMax_F143t;
                    m_ptzProductParamConfig.pFactorActTransform = (int *)malloc(sizeof(g_factorActTransform_F143t));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorActTransform, sizeof(g_factorActTransform_F143t), g_factorActTransform_F143t, sizeof(g_factorActTransform_F143t));
                    m_ptzProductParamConfig.s32FactorDisMax = g_factorDisMax_F143t;
                    m_ptzProductParamConfig.pFactorDisTransform = (int *)malloc(sizeof(g_factorDisTransform_F143t));
                    rs_memcpy_s(m_ptzProductParamConfig.pFactorDisTransform, sizeof(g_factorDisTransform_F143t), g_factorDisTransform_F143t, sizeof(g_factorDisTransform_F143t));

                     rs_memcpy_s(m_fnoToPirisValue, sizeof(g_fnoToPirisValue_F143T), g_fnoToPirisValue_F143T, sizeof(g_fnoToPirisValue_F143T));
                    rs_memcpy_s(m_focalLengthToPirisValue, sizeof(g_focalLengthToPirisValue_F143T), g_focalLengthToPirisValue_F143T, sizeof(g_focalLengthToPirisValue_F143T));

                } 
                else
                {
                    DOMEDEBUG(DBG_LEVE_ERR, "parseLens fail!!");
                    return false;
                }
                return true;
            }

            bool _parseSensorConfig()
            {
                
                if (m_s32SensorType == parse_sensor_os05a20_41)
                {
                    
                    m_ptzProductParamConfig.SensorImageAreaWidth = 5.43456;
                    m_ptzProductParamConfig.SensorImageAreaHight = 3.94805;
                    m_ptzProductParamConfig.AppImageAreaWidth = m_ptzProductParamConfig.SensorImageAreaWidth * (2592.0 / 2688.0); 
                    m_ptzProductParamConfig.AppImageAreaHight = m_ptzProductParamConfig.SensorImageAreaHight;

                }
                else if (m_s32SensorType == parse_sensor_sc200ai_48)
                {
                    m_ptzProductParamConfig.SensorImageAreaWidth = 6.260;
                    m_ptzProductParamConfig.SensorImageAreaHight = 4.069;
                    m_ptzProductParamConfig.AppImageAreaWidth = m_ptzProductParamConfig.SensorImageAreaWidth;
                    m_ptzProductParamConfig.AppImageAreaHight = m_ptzProductParamConfig.SensorImageAreaHight;
                }
                else if (m_s32SensorType == parse_sensor_imx307_29)
                {
                    m_ptzProductParamConfig.SensorImageAreaWidth = 5.640;
                    m_ptzProductParamConfig.SensorImageAreaHight = 3.181;
                    m_ptzProductParamConfig.AppImageAreaWidth = m_ptzProductParamConfig.SensorImageAreaWidth;
                    m_ptzProductParamConfig.AppImageAreaHight = m_ptzProductParamConfig.SensorImageAreaHight;
                }
                else if (m_s32SensorType == parse_sensor_sc8238_38)
                {
                    m_ptzProductParamConfig.SensorImageAreaWidth = 6.816;
                    m_ptzProductParamConfig.SensorImageAreaHight = 4.648;
                    m_ptzProductParamConfig.AppImageAreaWidth = m_ptzProductParamConfig.SensorImageAreaWidth;
                    m_ptzProductParamConfig.AppImageAreaHight = m_ptzProductParamConfig.SensorImageAreaHight;
                }
                else if (m_s32SensorType == parse_sensor_sc4210_49)//sui bian
                {
                    m_ptzProductParamConfig.SensorImageAreaWidth = 7.680;
                    m_ptzProductParamConfig.SensorImageAreaHight = 4.320;
                    m_ptzProductParamConfig.AppImageAreaWidth = m_ptzProductParamConfig.SensorImageAreaWidth;
                    m_ptzProductParamConfig.AppImageAreaHight = m_ptzProductParamConfig.SensorImageAreaHight;
                }
                else if (m_s32SensorType == parse_sensor_os08c10_60)
                {
                    m_ptzProductParamConfig.SensorImageAreaWidth = 5.564;//5.610;
                    m_ptzProductParamConfig.SensorImageAreaHight = 3.130;//3.176;
                    m_ptzProductParamConfig.AppImageAreaWidth = m_ptzProductParamConfig.SensorImageAreaWidth;
                    m_ptzProductParamConfig.AppImageAreaHight = m_ptzProductParamConfig.SensorImageAreaHight;
                }
                else if (m_s32SensorType == parse_sensor_sc850sl_55)
                {
					m_ptzProductParamConfig.SensorImageAreaWidth = 7.680;
                    m_ptzProductParamConfig.SensorImageAreaHight = 4.320;
                    m_ptzProductParamConfig.AppImageAreaWidth = m_ptzProductParamConfig.SensorImageAreaWidth;
                    m_ptzProductParamConfig.AppImageAreaHight = m_ptzProductParamConfig.SensorImageAreaHight;
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_ERR, "parseSensor fail!!");
                    return false;
                }

                m_ptzProductParamConfig.P_MaxFiledAngle = (2 * atan(m_ptzProductParamConfig.AppImageAreaWidth / 2 / m_ptzProductParamConfig.FocalLengthAtOne) * 180 / PI);
                m_ptzProductParamConfig.T_MaxFiledAngle = (2 * atan(m_ptzProductParamConfig.AppImageAreaHight / 2 / m_ptzProductParamConfig.FocalLengthAtOne) * 180 / PI);
                return true;
            }

            void _init(int SensorType, ParmFocusLenFg_E LensType)
            {
                if(m_binit)
                {
                    DOMEDEBUG(DBG_LEVE_ERR, "afdev is init!!");
                    return;
                }

                m_ePtzLensType = LensType;
                m_s32SensorType = SensorType;

                if(!_parseLensType())
                {
                    DOMEDEBUG(DBG_LEVE_ERR, "lensType is invalid :%d", m_ePtzLensType);
                    return;
                }

                if(!_parseSensorConfig())
                {
                    DOMEDEBUG(DBG_LEVE_ERR, "sensorType is invalid :%d", m_s32SensorType);
                    return;
                }

                m_binit = true;
            }

            void _deinit()
            {
                if(m_binit)
                {
                    m_binit = false;
                    m_ptzProductParamConfig.s32FactorActMax = 0;
                    m_ptzProductParamConfig.s32FactorDisMax = 0;
                    if(m_ptzProductParamConfig.pFactorActTransform)
                    {
                        free(m_ptzProductParamConfig.pFactorActTransform);
                        m_ptzProductParamConfig.pFactorActTransform = NULL;
                    }

                    if(m_ptzProductParamConfig.pFactorDisTransform)
                    {
                        free(m_ptzProductParamConfig.pFactorDisTransform);
                        m_ptzProductParamConfig.pFactorDisTransform = NULL;
                    }
                }
            }

            void _setLens(ParmFocusLenFg_E LensType)
            {
                if(m_binit)
                {
                    _deinit();
                    _init(m_s32SensorType, LensType);
                }
                else
                {
                    m_ePtzLensType = LensType;
                }
            }

            void _getLens(ParmFocusLenFg_E& LensType)
            {
                if(m_binit)
                {
                    LensType = m_ePtzLensType;
                }
            }

            
            int _zoom2FactorActual(int zoom)
            {
                if(zoom < 0 || zoom > 16384)
                {
                    zoom = max(min(zoom, 16384), 0);
                    DOMEDEBUG(DBG_LEVE_ERR, "ERROR! Zoom is invalid.");
                }
                int factor = 0;
                for(int i = 0; i < m_ptzProductParamConfig.s32FactorActMax; ++i)
                {
                    if(zoom >= m_ptzProductParamConfig.pFactorActTransform[i] && zoom <= m_ptzProductParamConfig.pFactorActTransform[i + 1])
                    {
                        factor = i + 1;
                        break;
                    }
                }
                return factor;
            }

            float _zoom2FocalLength(int zoom)
            {
                if(m_binit)
                {
                    float focalLength = 0;
                    int factor = _zoom2FactorActual(zoom);
                    focalLength = RangeMap(zoom, m_ptzProductParamConfig.pFactorActTransform[factor - 1], m_ptzProductParamConfig.pFactorActTransform[factor], m_ptzProductParamConfig.FocalLengthAtOne * factor * 100, m_ptzProductParamConfig.FocalLengthAtOne * (factor + 1) * 100) / 100.0;
                    return focalLength;
                }
                return 0.0;
            }

            
            float _getFieldAngleH(int zoom)
            {
                if(m_binit)
                {
                    float focalLength = _zoom2FocalLength(zoom);
                    float fieldAngleH = 2 * atan(m_ptzProductParamConfig.AppImageAreaWidth / 2 / focalLength) * 180 / PI;
                    DOMEDEBUG(DBG_LEVE_MSG, "focalLength:%f, fieldAngleH:%f",focalLength,fieldAngleH);
                    return fieldAngleH;
                }
                return 0.0;
            }

            
            float _getFieldAngleV(int zoom)
            {
                if(m_binit)
                {
                    float focalLength = _zoom2FocalLength(zoom);
                    float fieldAngleV = 2 * atan(m_ptzProductParamConfig.AppImageAreaHight / 2 / focalLength) * 180 / PI;
                    DOMEDEBUG(DBG_LEVE_MSG, "focalLength:%f,fieldAngleV:%f",focalLength,fieldAngleV);
                    return fieldAngleV;
                }
                return 0.0;
            }

            
            int _zoom2DisplayMultiple(int zoom)
            {
                if(zoom < 0 || zoom > 16384)
                {
                    zoom = max(min(zoom, 16384), 0);
                }
                int factor = 0;

                for(int i = 0; i < m_ptzProductParamConfig.s32FactorDisMax; ++i)
                {
                    if(zoom >= m_ptzProductParamConfig.pFactorDisTransform[i] && zoom <= m_ptzProductParamConfig.pFactorDisTransform[i + 1])
                    {
                        factor = i + 1;
                        break;
                    }
                }
                return factor;
            }

            int _zoom2ActualMultiple(int zoom)
            {
                if(zoom < 0 || zoom > 16384)
                {
                    zoom = max(min(zoom, 16384), 0);
                }
                int factor = 0;

                for(int i = 0; i < m_ptzProductParamConfig.s32FactorActMax; ++i)
                {
                    if(zoom >= m_ptzProductParamConfig.pFactorActTransform[i] && zoom < m_ptzProductParamConfig.pFactorActTransform[i + 1])
                    {
                        factor = i + 1;
                        break;
                    }
                }
                return factor;
            }


#if 0
            void _getDiffFocusViewAngel(tFieldViewAngle* pstFieldViewAngle , int ZoomFactor)
            {
                int zoom = 0;
                float FocalLength = 0;
                ptz_GetZoomValue(zoom);
                FocalLength = _zoom2FocalLength(zoom);
                float pMaxFieldAngle = P_MAX_FILED_ANGLE/180.0*PI;
                float tMaxFieldAngle = T_MAX_FILED_ANGLE/180.0*PI;
                
                float DisFocus = FocalLength;
                float Sensorh = tan(pMaxFieldAngle / 2) * 5.3;
                float Sensorv = tan(tMaxFieldAngle / 2) * 5.3;
                pstFieldViewAngle->hFieldViewAngle = 2 * atan(Sensorh / DisFocus) ;
                pstFieldViewAngle->vFieldViewAngle = 2 * atan(Sensorv / DisFocus) ;
            }
#endif

            int _getFno2PirisValue(int pos) const
            {
				return m_fnoToPirisValue[pos];
            }


            int _getfocalLengthPirisValue(int zoom)
            {
                int pirisValue = 0;
                float focalLength = _zoom2FocalLength(zoom);
                for(int i = 0; i < m_ptzProductParamConfig.s32FactorActMax ; ++i)
                {
                    if(focalLength >= m_focalLengthToPirisValue[i][0] && focalLength <= m_focalLengthToPirisValue[i + 1][0])
                    {
						pirisValue = RangeMap(focalLength * 100, m_focalLengthToPirisValue[i][0] * 100, m_focalLengthToPirisValue[i + 1][0] * 100, \
											m_focalLengthToPirisValue[i][1], m_focalLengthToPirisValue[i + 1][1]);
                        break;
                    }
                }
                return pirisValue;
            }
            
            float _getHorizontalFieldAngleAt(int focalLength)
            {
                if(m_ptzProductParamConfig.SensorImageAreaWidth == 1 && m_ptzProductParamConfig.SensorImageAreaHight == 1 && m_ptzProductParamConfig.AppImageAreaWidth == 1 && m_ptzProductParamConfig.AppImageAreaHight == 1 && m_ptzProductParamConfig.FocalLengthAtOne == 1)
                {
                    assert(0);
                }

                if(focalLength == 1)
                {
                    return (2 * atan(m_ptzProductParamConfig.AppImageAreaWidth / 2 / m_ptzProductParamConfig.FocalLengthAtOne) * 180 / PI);
                }
                return 0.0;
            }
            
            float _getVerticalFieldAngleAt(int focalLength)
            {
                if(m_ptzProductParamConfig.SensorImageAreaWidth == 1 && m_ptzProductParamConfig.SensorImageAreaHight == 1 && m_ptzProductParamConfig.AppImageAreaWidth == 1 && m_ptzProductParamConfig.AppImageAreaHight == 1 && m_ptzProductParamConfig.FocalLengthAtOne == 1)
                {
                    assert(0);
                }

                if(focalLength == 1)
                {
                    return (2 * atan(m_ptzProductParamConfig.AppImageAreaHight / 2 / m_ptzProductParamConfig.FocalLengthAtOne) * 180 / PI);
                }
				return 0.0;
            }

            int _GetCurFactorZoomValue(int factor){
                if(factor > m_ptzProductParamConfig.s32FactorActMax + 1 || factor == 0)
                    return m_ptzProductParamConfig.pFactorActTransform[0];
                return m_ptzProductParamConfig.pFactorActTransform[factor - 1];
            }


            void _getLensMaxFactor(int &actualFactor, int &displayFactor){
                actualFactor = m_ptzProductParamConfig.s32FactorActMax;
                displayFactor = m_ptzProductParamConfig.s32FactorDisMax;
            }

            static impl &instance()
            {
                static impl s_impl;
                return s_impl;
            }
        };
    }

    inline void init(int SensorType, ParmFocusLenFg_E LensType)
    {
        return __detail::impl::instance()._init(SensorType, LensType);
    }

    inline void deinit()
    {
        return __detail::impl::instance()._deinit();
    }

    inline void SetLens(ParmFocusLenFg_E LensType)
    {
        return __detail::impl::instance()._setLens(LensType);
    }

    inline void GetLens(ParmFocusLenFg_E& LensType)
    {
        return __detail::impl::instance()._getLens(LensType);
    }

    inline float GetFieldAngleH(int zoom)
    {
        return __detail::impl::instance()._getFieldAngleH(zoom);
    }

    inline float GetFieldAngleV(int zoom)
    {
        return __detail::impl::instance()._getFieldAngleV(zoom);
    }

    inline int GetFno2PirisValue(int pos)
    {
        return __detail::impl::instance()._getFno2PirisValue(pos);
    }

    inline int GetZoom2DisplayMultiple(int zoom)
    {
        return __detail::impl::instance()._zoom2DisplayMultiple(zoom);
    }

    inline int GetZoom2ActualMultiple(int zoom){
        return __detail::impl::instance()._zoom2ActualMultiple(zoom);
    }

    inline int GetFocalLenPirisValue(int zoom)
    {
        return __detail::impl::instance()._getfocalLengthPirisValue(zoom);
    }

    inline float Zoom2FocalLength(int zoom)
    {
        return __detail::impl::instance()._zoom2FocalLength(zoom);
    }

    /*inline int Zoom2DisplayMultiple(int zoom)
    {
        return __detail::impl::instance()._zoom2DisplayMultiple(zoom);
    }*/

    inline float GetHorizontalFieldAngleAt(int focalLength = 1)
    {
        return __detail::impl::instance()._getHorizontalFieldAngleAt(focalLength);
    }

    inline float GetVerticalFieldAngleAt(int focalLength = 1)
    {
        return __detail::impl::instance()._getVerticalFieldAngleAt(focalLength);
    }
    
    inline int GetCurFactorZoomValue(int factor = 1)
    {
        return __detail::impl::instance()._GetCurFactorZoomValue(factor);
    }
    
    inline void GetLensMaxFactor(int &actualFactor, int &displayFactor)
    {
        return __detail::impl::instance()._getLensMaxFactor(actualFactor, displayFactor);
    }
}
