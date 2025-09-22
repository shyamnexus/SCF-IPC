#include "mainthread.h"
#include "producttype.h"
#include "sensor_list.h"
#ifdef _SUPPORT_RS_FOCUS_
#include "intf_rsfocus.h"
#endif
#include "dome_public.h"
#include "json_param_manage.h"
ProductType::ProductType()
{
    m_pstProductTypeParam = new ProductTypeParam_t;
    m_pstFuncsFromProductType = new FuncsFromProductType_t;
}

ProductType::~ProductType()
{
    delete m_pstProductTypeParam;
    delete m_pstFuncsFromProductType;
}

RS_BOOL ProductType::GetSensorAndChipInfo(RS_S8 *pSensorType, RS_S8 *pChipType, RS_U8 u8SensorId)
{
    if (!pSensorType || !pChipType)
    {
        return RS_FALSE;
    }

    rs_memcpy_s(pSensorType, sizeof(m_pstProductTypeParam->SensorType[u8SensorId]), m_pstProductTypeParam->SensorType[u8SensorId], sizeof(m_pstProductTypeParam->SensorType[u8SensorId]));
    rs_memcpy_s(pChipType, sizeof(m_pstProductTypeParam->ChipType), m_pstProductTypeParam->ChipType, sizeof(m_pstProductTypeParam->ChipType));
    return RS_TRUE;
}

RS_S8 ProductType::ParseProductType(const RS_S8 *pProductType)
{
    DEBUG("OK");

    if (pProductType == NULL)
    {
        DEBUG("null ptr ...");
        return RS_FALSE;
    }

    RS_S8 s8ProductType[64] = {0};
    rs_sprintf_s(s8ProductType, sizeof(s8ProductType), "%s", pProductType);
    rs_memset_s(m_pstProductTypeParam, sizeof(ProductTypeParam_t), 0, sizeof(ProductTypeParam_t));
    rs_memset_s(m_pstFuncsFromProductType, sizeof(FuncsFromProductType_t), 0, sizeof(FuncsFromProductType_t));
    m_pstFuncsFromProductType->ApertureType = 3; 

    RS_S8 s8SPtype[PRT_BUTTON][32] = {0};
    RS_S32 index = (RS_S32)PRT_COMP;
    DEBUG("\033[1;31;40m Product Type: %s\033[0m\n", s8ProductType);

    RS_S8 *pt = strtok(s8ProductType, "-");
    while (pt)
    {
        rs_sprintf_s(s8SPtype[index], sizeof(s8SPtype[index]), "%s", pt);
        switch (index)
        {
        case PRT_COMP:
            break;
        case PRT_MAIN:
        {
            if (strncmp(s8SPtype[index], "JX", strlen("JX")) == 0)
            {
                for (RS_S32 i = (RS_S32)strlen(s8SPtype[index]); i > 2; i--)
                {
                    s8SPtype[index][i] = s8SPtype[index][i - 1];
                }
                s8SPtype[index][0] = 'C';
                s8SPtype[index][1] = 'H';
                s8SPtype[index][2] = '8';
            }
        }
        break;
        case PRT_SPEC:
        {
            for (RS_S32 i = 0; i < (RS_S32)strlen(s8SPtype[index]); i++)
            {
                if (isdigit(s8SPtype[index][i]))
                {
                    rs_memcpy_s(s8SPtype[PRT_LENS], sizeof(s8SPtype[PRT_SPEC]), s8SPtype[PRT_SPEC], sizeof(s8SPtype[PRT_SPEC]));
                    rs_memset_s(s8SPtype[PRT_SPEC], sizeof(s8SPtype[PRT_SPEC]), 0, sizeof(s8SPtype[PRT_SPEC]));
                    index++;
                    break;
                }
            }
        }
        break;
        case PRT_LENS:
        {
            RS_BOOL bLensPart = RS_FALSE;
            for (RS_S32 i = 0; i < (RS_S32)strlen(s8SPtype[index]); i++)
            {
                if (isdigit(s8SPtype[index][i]))
                {
                    bLensPart = RS_TRUE;
                    break;
                }
            }
#ifdef __RS_DOME__
            if (strncmp(s8SPtype[index], "AP", strlen("AP")) == 0)
            {
                bLensPart = RS_TRUE;
            }
#endif
            if (!bLensPart)
            {
                strcat_s(s8SPtype[PRT_SPEC], sizeof(s8SPtype[PRT_SPEC]), s8SPtype[PRT_LENS]);
                rs_memset_s(s8SPtype[PRT_LENS], sizeof(s8SPtype[PRT_LENS]), 0, sizeof(s8SPtype[PRT_LENS]));
                index--;
            }
        }
        break;
        case PRT_FUNC:
        {
            if ((strncmp(s8SPtype[index], "A", strlen("A")) != 0) &&
                (strncmp(s8SPtype[index], "M", strlen("M")) != 0) &&
                (strncmp(s8SPtype[index], "L", strlen("L")) != 0) &&
                (strncmp(s8SPtype[index], "PIR", strlen("PIR")) != 0) &&
                (strncmp(s8SPtype[index], "IR", strlen("IR")) != 0) &&
                (strncmp(s8SPtype[index], "485", strlen("485")) != 0))
            {
                rs_memcpy_s(s8SPtype[PRT_CUSTOM], sizeof(s8SPtype[PRT_FUNC]), s8SPtype[PRT_FUNC], sizeof(s8SPtype[PRT_FUNC]));
                rs_memset_s(s8SPtype[PRT_FUNC], sizeof(s8SPtype[PRT_FUNC]), 0, sizeof(s8SPtype[PRT_FUNC]));
                index++;
            }
        }
        break;
        case PRT_CUSTOM:
        {
            if ((strncmp(s8SPtype[index], "A", strlen("A")) == 0) ||
                (strncmp(s8SPtype[index], "M", strlen("M")) == 0) ||
                (strncmp(s8SPtype[index], "PIR", strlen("PIR")) == 0) ||
                (strncmp(s8SPtype[index], "IR", strlen("IR")) == 0) ||
                (strncmp(s8SPtype[index], "485", strlen("485")) == 0))
            {
                char s8TmpBuf[64]{};
                rs_sprintf_s(s8TmpBuf, sizeof(s8TmpBuf), "%s%s", s8SPtype[PRT_FUNC], s8SPtype[PRT_CUSTOM]);
                rs_strcpy_s(s8SPtype[PRT_FUNC], sizeof(s8SPtype[PRT_FUNC]), s8TmpBuf);
                rs_memset_s(s8SPtype[PRT_CUSTOM], sizeof(s8SPtype[PRT_CUSTOM]), 0, sizeof(s8SPtype[PRT_CUSTOM]));
                index--;
            }
        }
        break;
        default:
            DEBUG("\033[1;31;40m product type error part[%d]\033[0m\n", index);
            break;
        }

        DEBUG("\033[1;31;40m s8SPtype[%d]: %s\033[0m\n", index, s8SPtype[index]);
        index++;
        pt = strtok(NULL, "-");
    }

    if (s8SPtype[PRT_MAIN][0] != '\0')
    {
        if (RS_FALSE == ParseBackwardMirrorFlag(s8SPtype[PRT_MAIN]))
        {
            DEBUG("Parse SensorScheme fail");
        }
        if (s8SPtype[PRT_LENS][0] != '\0')
        {
            if (RS_FALSE == ParseWDRFlag(s8SPtype[PRT_LENS]))
            {
                DEBUG("Parse WDRFlag fail");
            }
        }
        if (RS_FALSE == ParseCGJFlag(s8SPtype[PRT_MAIN], s8SPtype[PRT_LENS]))
        {
            DEBUG("Parse CFJFlag fail");
        }
        if (RS_FALSE == ParseDoorBellFlag(s8SPtype[PRT_MAIN]))
        {
            DEBUG("Parse DoorBellFlag fail");
        }
        if (RS_FALSE == ParseSensorAndChip(s8SPtype[PRT_MAIN]))
        {
            DEBUG("Parse SensorAndChip fail");
        }
        if (s8SPtype[PRT_FUNC][0] != '\0')
        {
            if (RS_FALSE == ParseBoxBulletFlag(s8SPtype[PRT_MAIN], s8SPtype[PRT_FUNC]))
            {
                DEBUG("Parse ParseBoxBulletFlag fail");
            }
        }
    }

    if (s8SPtype[PRT_SPEC][0] != '\0')
    {
        if (RS_FALSE == ParseAutoFocusFlag(s8SPtype[PRT_SPEC]))
        {
            DEBUG("Parse AutoFocusFlag fail");
        }
        if (RS_FALSE == ParseZoomFocusFlag(s8SPtype[PRT_SPEC]))
        {
            DEBUG("Parse ParseZoomFocusFlag fail");
        }
        if (RS_FALSE == ParseSDCardFlag(s8SPtype[PRT_SPEC]))
        {
            DEBUG("Parse ParseSDCardFlag fail");
        }
        if (RS_FALSE == ParseFlootLightFlag(PRT_SPEC, s8SPtype[PRT_SPEC]))
        {
            DEBUG("Parse ParseFlootLightFlag fail");
            return RS_FALSE;
        }
        if (RS_FALSE == ParseWirelessFlag(s8SPtype[PRT_SPEC]))
        {
            DEBUG("Parse ParseWirelessFlag fail");
        }
    }

    if (s8SPtype[PRT_LENS][0] != '\0')
    {
        if (RS_FALSE == ParseGlobalFunction(s8SPtype[PRT_LENS]))
        {
            DEBUG("Parse GlobalFunction fail");
        }
        if (RS_FALSE == ParseAFLensType(s8SPtype[PRT_LENS], s8SPtype[PRT_MAIN]))
        {
            DEBUG("Parse AFLensType fail");
        }
#ifdef _SUPPORT_THERMAL_
        if (RS_FALSE == ParseThermalLensFocus(s8SPtype[PRT_LENS]))
        {
            DEBUG("Parse ThermalLensFocus fail");
        }
#endif
        if (RS_FALSE == ParseChipZoomFlag(s8SPtype[PRT_LENS]))
        {
            DEBUG("Parse ParseChipZoomFlag fail");
        }
    }

    if (s8SPtype[PRT_FUNC][0] != '\0')
    {
        if (RS_FALSE == ParseFlootLightFlag(PRT_FUNC, s8SPtype[PRT_FUNC]))
        {
            DEBUG("Parse ParseFlootLightFlag fail");
            return RS_FALSE;
        }
        if (RS_FALSE == ParseAudioFlag(s8SPtype[PRT_FUNC]))
        {
            DEBUG("Parse AudioFlag fail");
        }
        if (RS_FALSE == ParsePIRFlag(s8SPtype[PRT_FUNC]))
        {
            DEBUG("Parse AudioFlag fail");
        }
        if (RS_FALSE == ParseBOX485Flag(s8SPtype[PRT_FUNC]))
        {
            DEBUG("Parse BOX485Flag fail");
        }
    }

    if ((s8SPtype[PRT_SPEC][0] != '\0') && (s8SPtype[PRT_LENS][0] != '\0'))
    {
        if (RS_FALSE == ParseFullColorFunc(s8SPtype[PRT_SPEC], s8SPtype[PRT_LENS]))
        {
            DEBUG("Parse FullColorFunc fail");
        }

        if (RS_FALSE == ParseApertureType(s8SPtype[PRT_SPEC], s8SPtype[PRT_LENS]))
        {
            DEBUG("Parse ApertureType fail");
        }
    }

    if (s8SPtype[PRT_CUSTOM][0] != '\0')
    {
        DEBUG("Cusotmer: %s", s8SPtype[PRT_CUSTOM]);
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseAudioFlag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    RS_S32 index = 0;
    do
    {
        if (pStr[index] == 'A')
        {
            m_pstProductTypeParam->AudioFlag = 1;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
        }
        if (pStr[index] == 'M')
        {
            m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
        }
        index++;
    } while (pStr[index] != '\0');

    return RS_TRUE;
}

RS_BOOL ProductType::ParsePIRFlag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }
    if (strstr(pStr, "PIR") != NULL)
    {
        m_pstFuncsFromProductType->PirEnable = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseBackwardMirrorFlag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    if ((strstr(pStr, "356MKA") != NULL) ||
        (strstr(pStr, "356MKB") != NULL) ||
        (strstr(pStr, "358MKA") != NULL) ||
        (strstr(pStr, "358MKB") != NULL) ||
        (strstr(pStr, "258MCF") != NULL) ||
        (strstr(pStr, "256MCF") != NULL) ||
        (strstr(pStr, "348M3KB") != NULL))
    {
        m_pstFuncsFromProductType->BackwardMirror = RS_TRUE;
    }
    else
    {
        m_pstFuncsFromProductType->BackwardMirror = RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseBoxBulletFlag(const RS_S8 *pMainStr, const RS_S8 *pSubStr)
{
    if (pMainStr == NULL || pSubStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }
    if (('1' == pMainStr[2]) &&
        ((('9' == pMainStr[3] || '5' == pMainStr[3] || '2' == pMainStr[3]) &&
          ('1' == pMainStr[4] || '2' == pMainStr[4] || '3' == pMainStr[4])) ||
         (('8' == pMainStr[3] || '2' == pMainStr[3]) && ('1' == pMainStr[4] || '6' == pMainStr[4]))))
    {
        if (strstr(pSubStr, "IR") != NULL)
        {
            m_pstFuncsFromProductType->BoxBoltIpcFlag = RS_TRUE;
            m_pstFuncsFromProductType->HidenGPIOAuto = RS_TRUE;
            m_pstFuncsFromProductType->IOtriggerEnable = RS_TRUE;
        }
        else
        {
            m_pstFuncsFromProductType->BoxBoltIpcFlag = RS_FALSE;
            m_pstFuncsFromProductType->HidenGPIOAuto = RS_FALSE;
            m_pstFuncsFromProductType->IOtriggerEnable = RS_FALSE;
        }
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseApertureType(const RS_S8 *pStr_SPEC, const RS_S8 *pStr_LENS)
{
    if ((pStr_SPEC == NULL) || (pStr_LENS == NULL))
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    m_pstFuncsFromProductType->ApertureType = (strstr(pStr_LENS, "LF") != NULL) ? 0 : 3;

    return RS_TRUE;
}

RS_BOOL ProductType::ParseGlobalFunction(const RS_S8 *pStr)
{
#ifndef _SDK_FLASH_8M_
    RS_S32 index = 0;
    do
    {
        if (pStr[index] == 'A')
        {
            m_pstProductTypeParam->GlobalFunction = 1;
            m_pstFuncsFromProductType->u8IOAlarmInNum = 1;
            m_pstFuncsFromProductType->u8IOAlarmOutNum = 1;
            m_pstFuncsFromProductType->ReFactoryEnable = RS_TRUE;
            m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
            m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
            break;
        }
        index++;
    } while (!isdigit(pStr[index]) && (pStr[index] != '\0'));
#endif

    return RS_TRUE;
}

RS_BOOL ProductType::ParseFullColorFunc(const RS_S8 *pStr_SPEC, const RS_S8 *pStr_LENS)
{
    if ((pStr_SPEC == NULL) || (pStr_LENS == NULL))
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    if (((strstr(pStr_SPEC, "L") != NULL) && ((strstr(pStr_LENS, "LF") != NULL) || (strstr(pStr_LENS, "L")))) || m_pstFuncsFromProductType->CGJFlag)
    {
        m_pstFuncsFromProductType->FloodLightFlag = RS_TRUE;
        if (strstr(pStr_SPEC, "TL") == NULL)
        {
            m_pstFuncsFromProductType->SupportFullColorMode = RS_TRUE;
        }

        if (strstr(pStr_SPEC, "H") != NULL)
        {
            m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
            m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
            m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;

#if defined(__RS_DOME__) && defined(_SDK_NT98529_)
            m_pstFuncsFromProductType->EnforcerLightEnable = RS_FALSE;
#else
            
            m_pstFuncsFromProductType->EnforcerLightEnable = RS_TRUE;
#endif
        }
    }
    else if ((strstr(pStr_SPEC, "L") != NULL) && (strstr(pStr_LENS, "AP") != NULL))
    {
#if defined(__RS_DOME__)
        m_pstFuncsFromProductType->FloodLightFlag = RS_TRUE;
        m_pstFuncsFromProductType->SupportFullColorMode = RS_TRUE;

        if (strstr(pStr_SPEC, "H") != NULL)
        {
            m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
            m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
            m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;

#if defined(__RS_DOME__) && defined(_SDK_NT98529_)
            m_pstFuncsFromProductType->EnforcerLightEnable = RS_FALSE;
#else
            
            m_pstFuncsFromProductType->EnforcerLightEnable = RS_TRUE;
#endif
        }

#endif
    }

     
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_NT98529_) || \
    defined(_SDK_NT98525_) || defined(_SDK_SC379G_128M_) || defined(__PLATFORM_NT9853X__)
    if ((strstr(pStr_SPEC, "H") != NULL) && (strstr(pStr_LENS, "A") != NULL))
    {
        m_pstFuncsFromProductType->MicAndLineEnable = RS_TRUE;
    }
#endif

    return RS_TRUE;
}

RS_BOOL ProductType::ParseFlootLightFlag(ProductType_E eType, const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    if (eType == PRT_SPEC)
    {
#ifndef _SDK_FLASH_8M_
// if(strstr(pStr, "TA") != NULL)
#ifndef __RS_DOME__
        if (strstr(pStr, "A") != NULL)
        {
            
            m_pstFuncsFromProductType->RedBlueLightEnable = RS_TRUE;
            m_pstFuncsFromProductType->SupportOrderPwmNum = RS_TRUE;
        }
#endif
#ifdef __PLATFORM_NT9856X__
        if (strstr(pStr, "L") != NULL)
        {
            m_pstFuncsFromProductType->FloodLightFlag = 1;
        }
#endif
        if (strstr(pStr, "TL") != NULL)
        {
            if (strstr(pStr, "WTL") != NULL)
            {
                m_pstFuncsFromProductType->FloodLightFlag = 1;
                m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
                m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
                m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
                m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
                m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
                m_pstFuncsFromProductType->WifiEnable = RS_TRUE;
                m_pstFuncsFromProductType->WirelessEnable = RS_TRUE;
            }
            else
            {
                if (strstr(pStr, "TLA") != NULL)
                {
                    
                    m_pstFuncsFromProductType->RedBlueLightEnable = RS_TRUE;
                }
                m_pstFuncsFromProductType->FloodLightFlag = 1;
                m_pstFuncsFromProductType->PirEnable = RS_TRUE;
                m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
                m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
                m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
                m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
                m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
            }
        }
        else if (strstr(pStr, "LTF") != NULL)
        {
            m_pstFuncsFromProductType->FloodLightFlag = 1;
            m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
            m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
        }
        else if (strstr(pStr, "TW") != NULL)
        {
            m_pstFuncsFromProductType->FloodLightFlag = 1;
            m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
            m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
            m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
            m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
        }
        else if (strstr(pStr, "DTF") != NULL)
        {
            m_pstFuncsFromProductType->SMDFloodLightFlag = RS_TRUE;
            m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
        }
        else if (strstr(pStr, "DA") != NULL)
        {
            m_pstFuncsFromProductType->SMDFloodLightFlag = RS_TRUE;
            m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
            m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
            m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
        }
        else if (strstr(pStr, "TA") != NULL)
        {
            
            m_pstFuncsFromProductType->RedBlueLightEnable = RS_TRUE;
#ifdef __RS_DOME__
            
            m_pstFuncsFromProductType->EnforcerLightEnable = RS_TRUE;
#endif
            
            m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
            m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
            m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
            m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
        }
        else if (pStr[0] == 'D' && pStr[1] == '\0')
        {
            m_pstFuncsFromProductType->SMDFloodLightFlag = RS_TRUE;
        }
        else if (strstr(pStr, "HLA") != NULL)
        {
            m_pstFuncsFromProductType->FloodLightFlag = RS_TRUE;
            m_pstFuncsFromProductType->RedBlueLightEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
            m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
            m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
            m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
            m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
        }
#endif
    }
    else if (eType == PRT_FUNC)
    {
        if (strstr(pStr, "L") != NULL)
        {
            m_pstFuncsFromProductType->FloodLightFlag = 1;
        }
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseWirelessFlag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }
    RS_S32 index = 0;

    do
    {
        if (pStr[index] == 'W')
        {
#if defined(_SUPPORT_NETWORK_WIFI_)
            m_pstFuncsFromProductType->WifiEnable = RS_TRUE;
#endif
#if defined(_SUPPORT_NETWORK_WIFI_56X_)
            m_pstFuncsFromProductType->SupportWifiOn56x = RS_TRUE;
#endif
        }
        index++;
    } while (pStr[index] != '\0');

    return RS_TRUE;
}

RS_BOOL ProductType::ParseAutoFocusFlag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    if (strstr(pStr, "AF") != NULL)
    {
        m_pstProductTypeParam->AutoFocusFlag = 1;
        m_pstFuncsFromProductType->AutoFocusEnable = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseZoomFocusFlag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    if (strstr(pStr, "DF") != NULL)
    {
        m_pstFuncsFromProductType->ZoomFocusEnable = RS_TRUE;
    }
#ifndef _SDK_FLASH_8M_
    else if ((strstr(pStr, "DT") != NULL) && (strstr(pStr, "DTF") == NULL))
    {
        m_pstFuncsFromProductType->ZoomFocusEnable = RS_TRUE;
        m_pstFuncsFromProductType->FloodLightFlag = 1;
        m_pstFuncsFromProductType->PirEnable = RS_TRUE;
        m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
        m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
        m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
        m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
        m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
    }
#endif

    return RS_TRUE;
}

RS_BOOL ProductType::ParseSDCardFlag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    if (strstr(pStr, "TF") != NULL)
    {
        m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseWDRFlag(const RS_S8 *pStr)
{
    RS_S32 index = 0;

    do
    {
        if (pStr[index] == 'W')
        {
            m_pstProductTypeParam->WDRFlag = 1;
            break;
        }
        index++;
        if (index >= strlen(pStr))
            break;
    } while (!isdigit(pStr[index]));

    return RS_TRUE;
}


RS_BOOL ProductType::ParseCGJFlag(const RS_S8 *pMainStr, const RS_S8 *pSubStr)
{
    if (pMainStr == NULL || pSubStr == NULL)
    {
        DEBUG("pMainStr is Null");
        return RS_FALSE;
    }
    if ((strstr(pMainStr, "CH2") != NULL) ||
        (strstr(pMainStr, "CH3") != NULL))
    {
        if (strstr(pSubStr, "20P") != NULL)
        {
            m_pstFuncsFromProductType->CGJFlag = RS_TRUE;
        }
    }
    return RS_TRUE;
}

RS_BOOL ProductType::ParseDoorBellFlag(const RS_S8 *pStr)
{
	if(pStr == NULL)
	{
		DEBUG("pStr is Null");
		return RS_FALSE;
	}
	
	if(pStr[0] == 'C' && pStr[1] == 'B')
	{
		m_pstFuncsFromProductType->DoorBellFlag = RS_TRUE;
	}
	return RS_TRUE;
}

RS_BOOL ProductType::ParseAFLensType(const RS_S8 *pMainStr, const RS_S8 *pSubStr)
{
    if (strstr(pMainStr, "2812") != NULL)
    {
        m_pstProductTypeParam->AFLensType = ((strstr(pSubStr, "58M") != NULL) ||
                                             (strstr(pSubStr, "51H7") != NULL) ||
                                             (strstr(pSubStr, "21H4") != NULL) ||
                                             (strstr(pSubStr, "58H1") != NULL) ||
                                             (strstr(pSubStr, "25H2") != NULL))
                                                ? AF_LENS_2713
                                                : AF_LENS_3013;
        m_pstProductTypeParam->AFLensType = ((strstr(pSubStr, "40H5") != NULL) ||
                                             (strstr(pSubStr, "40H6") != NULL) ||
                                             (strstr(pSubStr, "40N3") != NULL))
                                                ? AF_LENS_3135
                                                : m_pstProductTypeParam->AFLensType;
        m_pstProductTypeParam->AFLensType = (strstr(pSubStr, "22M6") != NULL) ? AF_LENS_30031 : m_pstProductTypeParam->AFLensType;
    }
    else if (strstr(pMainStr, "2808") != NULL)
    {
        m_pstProductTypeParam->AFLensType = AF_LENS_3005;
    }
    else if (strstr(pMainStr, "3312") != NULL)
    {
        m_pstProductTypeParam->AFLensType = AF_LENS_3312A;
    }
    else if (strstr(pMainStr, "0622") != NULL)
    {
        m_pstProductTypeParam->AFLensType = AF_LENS_0622A;
    }
    else if (strstr(pMainStr, "0550") != NULL)
    {
        m_pstProductTypeParam->AFLensType = AF_LENS_3017;
    }
    else
    {
        m_pstProductTypeParam->AFLensType = AF_LENS_BUTT;
    }

    return RS_TRUE;
}

#ifdef _SUPPORT_THERMAL_
RS_BOOL ProductType::ParseThermalLensFocus(const RS_S8 *pStr)
{
    return sscanf(pStr, "%*[^0-9]%[0-9]", m_pstProductTypeParam->ThermalLensFocus) ? RS_TRUE : RS_FALSE;
}
#endif

RS_BOOL ProductType::ParseBOX485Flag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        DEBUG("pStr is Null");
        return RS_FALSE;
    }

    if (NULL == strstr(pStr, "485"))
    {
        m_pstProductTypeParam->BOX485Flag = RS_FALSE;
    }
    else
    {
        m_pstProductTypeParam->BOX485Flag = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseChipZoomFlag(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        return RS_FALSE;
    }

    if (((strstr(pStr, "2812") != NULL) || (strstr(pStr, "2808") != NULL)) &&
        ((strncmp(m_pstProductTypeParam->SensorType[0], "SC5035_5M", strlen("SC5035_5M")) == 0) ||
         (strncmp(m_pstProductTypeParam->SensorType[0], "SC5235_5M", strlen("SC5235_5M")) == 0) ||
         (strncmp(m_pstProductTypeParam->SensorType[0], "IMX335", strlen("IMX335")) == 0) ||
         (strncmp(m_pstProductTypeParam->SensorType[0], "IMX307", strlen("IMX307")) == 0) ||
         (strncmp(m_pstProductTypeParam->SensorType[0], "IMX290", strlen("IMX290")) == 0) ||
         (strncmp(m_pstProductTypeParam->SensorType[0], "SC2310_2M", strlen("SC2310_2M")) == 0)))
    {
#ifdef _SDK_SC327DE_128M_
        if (strncmp(m_pstProductTypeParam->SensorType[0], "SC5235_5M", strlen("SC5235_5M")) == 0)
        {
            m_pstFuncsFromProductType->IsChipZoomEnable = RS_FALSE;
        }
        else
#endif
        {
            m_pstFuncsFromProductType->IsChipZoomEnable = RS_TRUE;
        }
    }
    else
    {
        m_pstFuncsFromProductType->IsChipZoomEnable = RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseSensorAndChip(const RS_S8 *pStr)
{
    if (pStr == NULL)
    {
        return RS_FALSE;
    }

#if defined(_SDK_SC338G_128M_) || defined(_SDK_SC339G_128M_)
    if ((pStr[5] == 'M') && ((pStr[6] == '5') || ((pStr[3] == '6'))))
    {
        m_pstFuncsFromProductType->SC338GFlag = RS_TRUE;
    }
    else if ((pStr[5] == 'M') && (pStr[6] == '4'))
    {
        m_pstFuncsFromProductType->SC338GFlag = RS_FALSE;
    }
#endif

#if defined(__RS_DOME__)
    if ((pStr[7] == 'C' || pStr[7] == 'D') && (strstr(&pStr[7], "25") != NULL))
    {
        m_pstFuncsFromProductType->S32rsFocusLens = parmfocusF027ZlenFg_3;
        m_pstFuncsFromProductType->SupportMcuDome = RS_TRUE;

#if defined(_SDK_NT98528_)
        if (pStr[1] == 'H' && pStr[3] == '5' && pStr[4] == '2')
        {
            
            // RS-CH852N6D25-AP
            m_pstFuncsFromProductType->S32rsFocusLens = parmfocusGdT5097NlenFg_6;
            m_pstFuncsFromProductType->SupportMcuDome = RS_TRUE;
        }
#endif

#if defined(_SDK_NT98529_)
        // RS-CH842N4D25-AP
        m_pstFuncsFromProductType->S32rsFocusLens = parmfocusGdT5097NlenFg_6;
        m_pstFuncsFromProductType->SupportMcuDome = RS_TRUE;
#endif
    }
    else if ((pStr[7] == 'C') && (strstr(&pStr[7], "33") != NULL))
    {
        m_pstFuncsFromProductType->S32rsFocusLens = parmfocusF028WlenFg_1;
        m_pstFuncsFromProductType->SupportMcuDome = RS_TRUE;
        m_pstFuncsFromProductType->S32rsDomeDimensionsSize = 1;
    }
    else if ((pStr[7] == 'D') && strstr(&pStr[7], "18") != NULL)
    {
        m_pstFuncsFromProductType->S32rsFocusLens = parmfocusF162ZlenFg_2;
        m_pstFuncsFromProductType->SupportMcuDome = RS_TRUE;
    }
    else
    {
#if defined(__PLATFORM_MTK_SSC379G__)
        printf("__PLATFORM_MTK_SSC379G____PLATFORM_MTK_SSC379G____PLATFORM_MTK_SSC379G____PLATFORM_MTK_SSC379G__\n");
        m_pstFuncsFromProductType->S32rsFocusLens = parmfocusF143TlenFg_8;
        m_pstFuncsFromProductType->SupportMcuDome = RS_TRUE;
        m_pstFuncsFromProductType->S32rsDomeDimensionsSize = 1; // DOME_DIMENSIONS_SIZE_7
#else
        DEBUG("invalid Lens type");
#endif
    }

    if ((pStr[7] == 'D') && (strstr(&pStr[7], "25") != NULL || strstr(&pStr[7], "18") != NULL))
    {
        m_pstFuncsFromProductType->S32rsDomeDimensionsSize = 2; // DOME_DIMENSIONS_SIZE_5
        m_pstFuncsFromProductType->SupportDefogFan = RS_TRUE;
        m_pstFuncsFromProductType->SupportMcuDome = RS_TRUE;
    }
    else if ((pStr[7] == 'C') && strstr(&pStr[7], "25") != NULL)
    {
        m_pstFuncsFromProductType->S32rsDomeDimensionsSize = 1; // DOME_DIMENSIONS_SIZE_7
        m_pstFuncsFromProductType->SupportMcuDome = RS_TRUE;
    }
#endif

    if (pStr[3] == '9')
    {
        if (pStr[4] == '3')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_AR0330_3M;
        }
        else if (pStr[4] == '2')
        {
#if defined(__PLATFORM_NT9856X__)
            m_pstProductTypeParam->sensorType[0] = (pStr[5] == 'N') ? SENSOR_SC4336P : SENSOR_OV4689_4M;
#else
            m_pstProductTypeParam->sensorType[0] = SENSOR_OV4689_4M;
#endif
        }
        else if (pStr[4] == '1')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_IMX123;
        }
        else if (pStr[4] == '4')
        {
#ifdef __PLATFORM_AX620__
            m_pstProductTypeParam->sensorType[0] = SENSOR_OS04A10;
#else
            m_pstProductTypeParam->sensorType[0] = SENSOR_IMX117;
#endif
        }
        else if (pStr[4] == '5')
        {
#if defined(__PLATFORM_NT9856X__)
            m_pstProductTypeParam->sensorType[0] = (pStr[5] == 'N') ? SENSOR_SC4336P : SENSOR_OV5658_5M;
#else
            m_pstProductTypeParam->sensorType[0] = SENSOR_OV5658_5M;
#endif
        }
        else if (pStr[4] == '6')
        {
#ifdef __PLATFORM_NT9852X__
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC4210;
#else
            m_pstProductTypeParam->sensorType[0] = SENSOR_SCMARS_4M;
#endif
        }
#ifdef __PLATFORM_NT9856X__
        else if (pStr[4] == '8')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC401AI;
        }
#endif
        else
        {
            DEBUG("Unknown sensortype,sensorcode=%c,ProductType=%s", pStr[4], pStr);
            return RS_FALSE;
        }
    }
    else if (pStr[3] == '4')
    {
        if (pStr[4] == '1')
        {
            if (m_pstProductTypeParam->FishEye)  
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_IMX226_9M;
            }
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_IMX274;
                m_pstFuncsFromProductType->IPC4KEnable = RS_TRUE;
            }
        }
        else if (pStr[4] == '2')  
        {
            if (m_pstFuncsFromProductType->DoubleEyeEnable)
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_OV4689_4M;
            }
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_OV12895_8M;
                m_pstFuncsFromProductType->IPC4KEnable = RS_TRUE;
            }
            m_pstProductTypeParam->sensorType[0] = SENSOR_OS08C10;
            m_pstFuncsFromProductType->IPC4KEnable = RS_TRUE;
        }
        else if (pStr[4] == '0')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_IMX415;
            m_pstFuncsFromProductType->IPC4KEnable = RS_TRUE;
        }
        else if (pStr[4] == '8')
        {
            m_pstFuncsFromProductType->IPC4KEnable = RS_TRUE;

            if (pStr[5] == 'M' && pStr[6] == '8') 
            {
                #if defined(__PLATFORM_MTK_SSC369G__) || defined(_SDK_NT98539_)
                    m_pstProductTypeParam->sensorType[0] = SENSOR_SC850SL;
                    m_pstProductTypeParam->sensorType[1] = SENSOR_SC850SL;
                    m_pstProductTypeParam->sensorType[2] = SENSOR_SC850SL;
                    m_pstProductTypeParam->sensorType[3] = SENSOR_SC850SL;
                #endif
            }
            else if (pStr[5] == 'M' && pStr[6] == '6')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC850SL;
            }
            else if (pStr[5] == 'N' && pStr[6] == '6')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC835HAI;
            }
            else if (pStr[5] == 'N' && pStr[6] == '2')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC850SL;
            }
#if defined(_SDK_NT98529_)
            else if (pStr[5] == 'N' && pStr[6] == '4')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC850SL;
            }
#endif
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC8238_4K;
            }
        }
        else if (pStr[4] == '6') 
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC500AI_SLAVE;
        }
#if defined(__PLATFORM_NT9856X__)
        else if (pStr[4] == '5')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC5338;
        }
#endif
        else
        {
            CDEBUG(DBG_COLOR_RED, "Unknown sensortype,sensorcode=%c,ProductType=%s", pStr[4], pStr);
            return RS_FALSE;
        }
    }
    else if (pStr[3] == '8')  
    {
        if (pStr[4] == '1')
        {
            if (m_pstProductTypeParam->WDRFlag)
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_IMX307_2M;
            }
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_IMX323;
            }
#ifdef __RS_DOME__
#if defined(_SDK_NT98525_)
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC200AI;
#endif
#endif
        }
        else
        {
            DEBUG("Unknown sensortype,sensorcode=%c,ProductType=%s", pStr[4], pStr);
            return RS_FALSE;
        }
    }
    else if (pStr[3] == '5')
    {
        if (pStr[4] == '1')
        {
            if (m_pstProductTypeParam->WDRFlag)
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_IMX335;
            }
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_IMX326_5M;
            }
        }
        else if (pStr[4] == '5')
        {
#if defined(__PLATFORM_NT9856X__)
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC5338;
#else
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC5335;
#endif
        }
        else if (pStr[4] == '6')
        {
            if (m_pstProductTypeParam->WDRFlag || (pStr[5] == 'N' && pStr[6] == '4'))
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC500AI;
            }
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC5035_5M;
            }
        }
        else if (pStr[4] == '8')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC5235;
        }
        else if (pStr[4] == '2')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_OS05A20;

            if (pStr[1] == 'T')
            {
                #if defined(__PLATFORM_MTK_SSC369G__) || defined(_SDK_NT98539_)
                    if (pStr[5] == 'N' && pStr[6] == '6')
                    {
                        m_pstProductTypeParam->sensorType[1] = SENSOR_TINY;
                    }
                    else if (pStr[5] == 'M' && pStr[6] == '8')
                    {
                        m_pstProductTypeParam->sensorType[1] = SENSOR_RTD;
                    }
                    else
                    {
                        CDEBUG(DBG_COLOR_RED, "Unknown sensortype, pStr[5] = %c, pStr[6] = %c", pStr[5], pStr[6]);
                    }
                #endif
            }
        }
        else
        {
            DEBUG("Unknown sensortype,sensorcode=%c,ProductType=%s", pStr[4], pStr);
            return RS_FALSE;
        }
    }
    else if (pStr[3] == '2')
    {
        if (pStr[4] == '6')
        {
            if (pStr[2] == '7')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_GC2033;
            }
            else if (pStr[5] == 'M' && pStr[6] == '8')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC2315_2M;
            }
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC2235_2M;
            }
        }
        else if (pStr[4] == '8')
        {
            if (m_pstProductTypeParam->WDRFlag)
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC2330;

                if ((pStr[5] == 'N') && (pStr[6] == '0') || (pStr[6] == '4'))
                {
                    m_pstProductTypeParam->sensorType[0] = SENSOR_SC200AI;
                }
                else if (pStr[5] == 'M' && pStr[6] == '6')
                {
                    m_pstProductTypeParam->sensorType[0] = SENSOR_SC2315_2M;
                }
                else if (pStr[5] == 'M' && pStr[6] == '8')
                {
                    m_pstProductTypeParam->sensorType[0] = SENSOR_SC2330;
                }
            }
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC2315_2M;
            }

#if defined(__RS_DOME__) && defined(_SDK_NT98528_)
            if (pStr[5] == 'N' && pStr[6] == '8')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC200AI;
            }
#endif
        }
        else if (pStr[4] == '1')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_IMX307_2M;
        }
        else if (pStr[4] == '2')
        {
            if (pStr[6] == '1')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SP2305_2M;
            }
            else if (pStr[5] == 'M' && pStr[6] == '6')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SP2305_2M;
            }
            else
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_OS02K10;
            }
        }
        else if (pStr[4] == '4')
        {
            if (pStr[5] == 'M' && pStr[6] == '6')
            {
                m_pstProductTypeParam->sensorType[0] = SENSOR_SC2336;
            }
#if defined(__PLATFORM_NT9856X__)
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC2336;
#endif
        }
        else if (pStr[4] == '5')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC2238H_2M;
        }
        else if (pStr[4] == '7')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC2239;
        }
        else
        {
            DEBUG("Unknown sensortype,sensorcode=%c,ProductType=%s", pStr[4], pStr);
            return RS_FALSE;
        }
    }
    else if (pStr[3] == '3')
    {
        if (pStr[4] == '6')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_SC3235;
        }
        else
        {
            DEBUG("Unknown sensortype,sensorcode=%c,ProductType=%s", pStr[4], pStr);
            return RS_FALSE;
        }
    }
    else if (pStr[3] == '1' && pStr[4] == '2')
    {
        if (pStr[5] == '2' && pStr[6] == 'M')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_OV12895_9M;
            m_pstFuncsFromProductType->FishEyeResolutionEnable = RS_TRUE;
        }
        else if (pStr[5] == '2')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_OV12895_12M;
            m_pstFuncsFromProductType->IPC4KEnable = RS_TRUE;
        }
        else if (pStr[5] == '4')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_SP8235;
            m_pstFuncsFromProductType->IPC4KEnable = RS_TRUE;
        }
        else if (pStr[5] == '1' && pStr[6] == 'N')
        {
            m_pstProductTypeParam->sensorType[0] = SENSOR_IMX676;
            m_pstFuncsFromProductType->FishEyeEnable = RS_TRUE;
            m_pstFuncsFromProductType->FishEyeResolutionEnable = RS_TRUE;
        }
        else
        {
            DEBUG("Unknown sensortype,sensorcode=%c,ProductType=%s", pStr[5], pStr);
            return RS_FALSE;
        }
    }
    else
    {
        DEBUG("Not support,ProductType=%s", pStr);
        return RS_FALSE;
    }

    for (int i = 0; i < MAX_CHN_NUM; i++)
    {
        if ((SENSOR_MAX <= m_pstProductTypeParam->sensorType[i]) ||
            (GetSensorStr(m_pstProductTypeParam->SensorType[i], m_pstProductTypeParam->sensorType[i]) != 0))
        {
            DEBUG("check sensor[%d] type error: sensorType(%d), SensorTypeStr(%s)",
                  i, m_pstProductTypeParam->sensorType[i], m_pstProductTypeParam->SensorType[i]);
            return RS_FALSE;
        }
    }

     
#ifdef __CHIPTYPE__
    m_pstProductTypeParam->chipType = __CHIPTYPE__;
#else
#ifndef __RS_DOME__
    if (pStr[5] == 'H') 
    {
        if (pStr[3] == '8')
        {
            if (pStr[6] == '3')
            {
                m_pstProductTypeParam->chipType = CHIP_HI3516D_HK;
            }
        }
        else if (pStr[3] == '4')
        {
            m_pstProductTypeParam->chipType = CHIP_HI3519;
        }
        else if (pStr[3] == '5')
        {
            m_pstProductTypeParam->chipType = CHIP_HI3516D;
        }
        else if (pStr[3] == '3')
        {
            m_pstProductTypeParam->chipType = CHIP_HI3516D;
        }
        else if (pStr[3] == '2')
        {
            m_pstProductTypeParam->chipType = CHIP_HI3516A;
        }
        else
        {
            DEBUG("Unknown chiptype,chipcode=%c,ProductType=%s", pStr[3], pStr);
            return RS_FALSE;
        }
    }
    else if (pStr[5] == 'M')
    {
        if (pStr[6] == '1') // 313
        {
            m_pstProductTypeParam->chipType = CHIP_CH226;
        }
        else if (pStr[6] == '2') // 316
        {
            m_pstProductTypeParam->chipType = CHIP_CH256;
        }
        else if (pStr[6] == '3')
        {
            m_pstProductTypeParam->chipType = CHIP_SC327DE_128M;
        }
        else if (pStr[6] == '8' || pStr[6] == '6')
        {
            m_pstProductTypeParam->chipType = CHIP_SC30KQ_128M;
        }
        else if (pStr[6] == '7') // 08C10
        {
            m_pstProductTypeParam->chipType = CHIP_SC338Q_64M;
        }
        else
        {
            if (pStr[3] == '5')
            {
                m_pstProductTypeParam->chipType = CHIP_CH256;
            }
            else if (pStr[3] == '2')
            {
                m_pstProductTypeParam->chipType = CHIP_CH226;
            }
        }
    }
    else if (pStr[5] == 'N' || pStr[6] == 'N')
    {
        if (pStr[5] == 'N')
        {
            m_pstProductTypeParam->chipType = CHIP_NT98528;
            if ('4' == pStr[6])
            {
                m_pstProductTypeParam->chipType = CHIP_NT98525;
            }
            else if ('6' == pStr[6])
            {
                m_pstProductTypeParam->chipType = CHIP_NT98566;
            }
        }
        else if (pStr[6] == 'N')
        {
            m_pstProductTypeParam->chipType = CHIP_NT98529;
        }
    }
    else if (pStr[5] == 'A')
    {
        if (pStr[6] == '2')
        {
            m_pstProductTypeParam->chipType = CHIP_AX620;
        }
    }
    else
    {
        DEBUG("Unknown chip platform,platformcode=%c,ProductType=%s", pStr[5], pStr);
        return RS_FALSE;
    }
#else
#if defined(_SDK_NT98525_)
    m_pstProductTypeParam->chipType = CHIP_NT98525_DOME;
#elif defined(_SDK_NT98528_)
    m_pstProductTypeParam->chipType = CHIP_NT98528_DOME;
#elif defined(_SDK_NT98529_) && defined(_SDK_MEM_768M_)
    m_pstProductTypeParam->chipType = CHIP_NT98529_DOME;
#elif defined(_SDK_NT98529_)
    m_pstProductTypeParam->chipType = CHIP_NT98529_M512M_DOME;
#endif
#endif
#endif

    if ((CHIP_MAX <= m_pstProductTypeParam->chipType) ||
        (GetChipStr(m_pstProductTypeParam->ChipType, m_pstProductTypeParam->chipType) != 0))
    {
        DEBUG("check chip type error ...");
        return RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseLensFunc(const RS_U8 DFFunc, const RS_U8 LenFactoryFunc, const RS_U8 LenTypeFunc)
{
    if ((1 != DFFunc) && (2 != DFFunc))
    {
        DEBUG("df func is not enable, it will not parse lens type ...");
        return RS_TRUE;
    }

    switch (LenFactoryFunc)
    {
    case LEN_FACTORY_FUGUANG:
    {
        switch (LenTypeFunc)
        {
        case LEN_HD027135FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_2713;
        }
        break;
        case LEN_IR03312FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_3312A;
        }
        break;
        case LEN_HD03135FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_3135;
        }
        break;
        case LEN_FG20030_2808A:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_2808A;
        }
        break;
        case LEN_FG20180AD:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_20180;
        }
        break;
        default:
        {
            DEBUG("LEN TYPE invalid,please check len type");
            return RS_FALSE;
        }
        break;
        }
    }
    break;
    case LEN_FACTORY_YUTONG:
    {
        switch (LenTypeFunc)
        {
        case LEN_YT3005_B3_H50:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_3005;
        }
        break;
        case LEN_YTM0622FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_0622A;
        }
        break;
        case LEN_YT_3017FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_3017;
        }
        break;
        case LEN_YT3013FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_3013;
        }
        break;
        case LEN_YT30021FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_30021;
        }
        break;
        case LEN_YT30031FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_30031;
        }
        break;
        case LEN_YT30028FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_30028;
            m_pstFuncsFromProductType->S32rsFocusLens = parmdfYt30028FblenFg_4;
        }
        break;
        case LEN_YT30033FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_30033;
            m_pstFuncsFromProductType->S32rsFocusLens = parmdfYt30033FblenFg_5;
        }
        break;
        case LEN_YT30035FB:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_30035;
        }
        break;
        case LEN_YT50020:
        {
            m_pstFuncsFromProductType->S32rsFocusLens = parmfocusYT50020lenFg_7;
        }
        break;
        default:
        {
            DEBUG("LEN TYPE invalid,please check len type");
            return RS_FALSE;
        }
        break;
        }
    }
    break;
    case LEN_FACTORY_FUTEKE:
    {
        switch (LenTypeFunc)
        {
        case LEN_D14_0622:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_0622;
        }
        break;
        default:
        {
            DEBUG("LEN TYPE invalid,please check len type");
            return RS_FALSE;
        }
        break;
        }
    }
    break;
    case LEN_FACTORY_KAILI:
    {
        switch (LenTypeFunc)
        {
        case LEN_LK77_D2812:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_2812A;
        }
        break;
        default:
        {
            DEBUG("LEN TYPE invalid,please check len type");
            return RS_FALSE;
        }
        break;
        }
    }
    break;
    case LEN_FACTORY_LIDING:
    {
        switch (LenTypeFunc)
        {
        case LEN_LDE5522A:
        {
            m_pstProductTypeParam->AFLensType = AF_LENS_E5522A;
        }
        break;
        default:
        {
            DEBUG("LEN TYPE invalid,please check len type");
            return RS_FALSE;
        }
        break;
        }
    }
    break;
    default:
    {
        DEBUG("LEN FACTORY invalid,please check len factory");
        return RS_FALSE;
    }
    break;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseLEDFunc(const RS_U8 LEDFunc, const RS_U8 LED1TypeFunc, const RS_U8 LED2TypeFunc)
{
    m_pstFuncsFromProductType->LEDType = (LEDFunc > 2) ? 0 : LEDFunc;
    if (m_pstFuncsFromProductType->SupportOrderPwmNum)
    {
        m_pstFuncsFromProductType->LED1ControlType = LED1TypeFunc;
        m_pstFuncsFromProductType->LED2ControlType = LED2TypeFunc;
    }
    else
    {
        m_pstFuncsFromProductType->LED1ControlType = (LED1TypeFunc > 2) ? 0 : LED1TypeFunc;
        m_pstFuncsFromProductType->LED2ControlType = (LED2TypeFunc > 2) ? 0 : LED2TypeFunc;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseWhiteLightFunc(const RS_U8 WhiteLightFunc, const RS_U8 WhiteLightTypeFunc)
{
    if (WhiteLightFunc == 1)
    {
        ReadOnlyparam_t stReadOnlyparam = {0};
        if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam))
        {
             
            m_pstFuncsFromProductType->AudioAlarmFlag = (m_pstFuncsFromProductType->DualTalkEnable && m_pstFuncsFromProductType->AudioShowFlag) ? RS_TRUE : RS_FALSE;
        }
        else
        {
            m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
        }

        m_pstFuncsFromProductType->FloodLightFlag = 1;
    }

    m_pstFuncsFromProductType->WhiteLightControlType = WhiteLightTypeFunc;

     
    if (m_pstFuncsFromProductType->SupportFullColorMode)
    {
        if ((m_pstFuncsFromProductType->WhiteLightControlType == 0) || (WhiteLightFunc == 0))
        {
            if ((m_pstFuncsFromProductType->WarmLightEnable) && (m_pstFuncsFromProductType->WarmLightControlType != 0))
            {
                m_pstFuncsFromProductType->WhiteLightControlType = m_pstFuncsFromProductType->WarmLightControlType;
            }
        }
    }

#ifdef __PLATFORM_MTK_SSC369G__
    if (m_pstFuncsFromProductType->FloodLightFlag)
    {
        m_pstFuncsFromProductType->FloodLightFlag = MAX_CHN_NUM;
    }
#endif

    return RS_TRUE;
}

RS_BOOL ProductType::ParseEnforcerLightFunc(const RS_U8 EnforcerLightFunc, const RS_U8 EnforcerLightMode)
{
    if (EnforcerLightFunc == 1)
    {
        if (EnforcerLightMode == 0) 
        {
            m_pstFuncsFromProductType->RedBlueLightEnable = RS_TRUE;
        }
    }

    return RS_TRUE;
}
#ifdef __PLATFORM_NT9856X__
RS_BOOL ProductType::ParseIndicatorLightFunc(const RS_U8 IndicatorLightFunc)
{
    if (0 == IndicatorLightFunc)
    {
        if (RS_TRUE == m_pstFuncsFromProductType->RedBlueLightEnable)
        {
            m_pstFuncsFromProductType->LedStatuMode = 2;
        }
    }
    else if (2 == IndicatorLightFunc)
    {
        m_pstFuncsFromProductType->LedStatuMode = 1;
    }
    else if (1 == IndicatorLightFunc)
    {
        m_pstFuncsFromProductType->LedStatuMode = 3;
    }
    else if (3 == IndicatorLightFunc)
    {
        m_pstFuncsFromProductType->LedStatuMode = 4;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParsePTZFunc(const RS_U8 PTZFunc)
{
    if (1 == PTZFunc) 
    {
        m_pstFuncsFromProductType->SupportPTZ = RS_TRUE;
    }

    return RS_TRUE;
}
#endif

RS_BOOL ProductType::ParseSDCardFunc(const RS_U8 SDCardFunc)
{
    if (SDCardFunc == 1)
    {
        m_pstFuncsFromProductType->RecToFileEnable = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseReSetButtonFunc(const RS_U8 ReSetButtonFunc)
{
    if (ReSetButtonFunc == 1)
    {
        m_pstFuncsFromProductType->ReFactoryEnable = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseRockerFuncFunc(const RS_U8 RockerFunc)
{
    if (RockerFunc == 1)
    {
        m_pstFuncsFromProductType->KeyBoardEnable = RS_TRUE;
    }
    else
    {
        m_pstFuncsFromProductType->KeyBoardEnable = RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParsePirFuncFunc(const RS_U8 PirFunc)
{
    if (PirFunc == 1)
    {
        m_pstFuncsFromProductType->PirEnable = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseIRCutFuncFunc(const RS_U8 IRCutFunc)
{
    if (IRCutFunc == 1)
    {
        m_pstFuncsFromProductType->IRCutOrder = RS_TRUE;
    }
    else
    {
        m_pstFuncsFromProductType->IRCutOrder = RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseIRISFuncFunc(const RS_U8 IRISFunc)
{
    if (IRISFunc == 1)
    {
        m_pstFuncsFromProductType->IRISEnable = RS_TRUE;
    }
    else
    {
        m_pstFuncsFromProductType->IRISEnable = RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseBox415FuncFunc(const RS_U8 Box485Func)
{
    if (Box485Func == 1)
    {
        m_pstFuncsFromProductType->Box485Enable = RS_TRUE;
    }
    else
    {
        m_pstFuncsFromProductType->Box485Enable = RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseAFFuncFunc(const RS_U8 AFFunc)
{
    if (AFFunc == 1)
    {
        m_pstFuncsFromProductType->AutoFocusEnable = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseDFFuncFunc(const RS_U8 DFFunc)
{
    if (DFFunc == 2)
    {
        m_pstFuncsFromProductType->ZoomFocusEnable = RS_TRUE;
        m_pstFuncsFromProductType->IsNewAFDriverFlag = RS_TRUE;
#if defined(__RS_DOME__) && defined(_SDK_NT98528_)
        
        ReadOnlyparam_t stReadOnlyparam = {0};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        if (strncmp(stReadOnlyparam.ProductType, "RS-CH848N3E-TA-2812PW", strlen("RS-CH848N3E-TA-2812PW")) == 0)
        {
            m_pstFuncsFromProductType->DFRestoreMaxFlag = RS_TRUE;
        }
#endif

#if !defined(__RS_DOME__) && !defined(_SDK_SC369G_128M_)
        m_pstFuncsFromProductType->DFRestoreMaxFlag = RS_TRUE;
#endif
    }
    else if (DFFunc == 1)
    {
        m_pstFuncsFromProductType->ZoomFocusEnable = RS_TRUE;
    }
    else
    {
        m_pstFuncsFromProductType->IsNewAFDriverFlag = RS_FALSE;
        m_pstFuncsFromProductType->DFRestoreMaxFlag = RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParsePhotoSensoFunc(const RS_U8 PhotosensoFunc)
{
    if (PhotosensoFunc == 2)
    {
        m_pstFuncsFromProductType->SupportAdcPhotosensoFlag = RS_TRUE;
    }
    else if (PhotosensoFunc == 0)
    {
        m_pstFuncsFromProductType->HidenGPIOAuto = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseAudioInFunc(const RS_U8 AudioInFunc)
{
    if (AudioInFunc == 1)
    {
        m_pstProductTypeParam->AudioFlag = 1;
        m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
    }
    else if (AudioInFunc == 2)
    {
        m_pstFuncsFromProductType->MicInEnable = RS_TRUE;
        m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
    }
    else if (AudioInFunc == 3)
    {
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_NT98529_) || \
    defined(_SDK_NT98525_) || defined(_SDK_SC379G_128M_) || defined(__PLATFORM_NT9853X__)
        m_pstFuncsFromProductType->MicAndLineEnable = RS_TRUE;
#endif
        m_pstFuncsFromProductType->AudioShowFlag = RS_TRUE;
    }

    return RS_TRUE;
}

RS_BOOL ProductType::ParseAudioOutFunc(const RS_U8 AudioOutFunc)
{
    if ((AudioOutFunc == 1) || (AudioOutFunc == 2) || (AudioOutFunc == 3))
    {
        m_pstFuncsFromProductType->DualTalkEnable = RS_TRUE;
    }

    if (AudioOutFunc == 2 || AudioOutFunc == 3)
    {
        m_pstFuncsFromProductType->AudioAlarmFlag = RS_TRUE;
    }

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_NT98529_) || \
    defined(_SDK_NT98525_) || defined(_SDK_SC379G_128M_) || defined(__PLATFORM_NT9853X__)
    if (AudioOutFunc == 3)
    {
        m_pstFuncsFromProductType->MicAndLineEnable = RS_TRUE;
    }
#endif

    return RS_TRUE;
}

RS_BOOL ProductType::ParseIOAlarmInFunc(const RS_U8 IOAlarmInFunc)
{
    m_pstFuncsFromProductType->u8IOAlarmInNum = IOAlarmInFunc;
    return RS_TRUE;
}

RS_BOOL ProductType::ParseIOAlarmOutFunc(const RS_U8 IOAlarmOutFunc)
{
    m_pstFuncsFromProductType->u8IOAlarmOutNum = IOAlarmOutFunc;
    return RS_TRUE;
}

RS_BOOL ProductType::ParseWarmLightFunc(const RS_U8 WarmLightFunc, const RS_U8 WarmLightTypeFunc, const RS_U8 WarmLight2TypeFunc)
{
    m_pstFuncsFromProductType->WarmLightEnable = (WarmLightFunc > 2) ? 0 : WarmLightFunc;
    m_pstFuncsFromProductType->WarmLightControlType = (WarmLightTypeFunc > 4) ? 0 : WarmLightTypeFunc;
    m_pstFuncsFromProductType->WarmLightControlType2 = (WarmLight2TypeFunc > 4) ? 0 : WarmLight2TypeFunc;

    return RS_TRUE;
}

RS_BOOL ProductType::ParseWifiFuncFunc(const RS_U8 WifiFunc)
{
#ifdef _SUPPORT_NETWORK_WIFI_
    if (WifiFunc == 1)
    {
        m_pstFuncsFromProductType->WifiEnable = RS_TRUE;
        m_pstFuncsFromProductType->WirelessEnable = RS_TRUE;
    }
    else
    {
        m_pstFuncsFromProductType->WirelessEnable = RS_FALSE;
    }
#endif

    return RS_TRUE;
}

RS_BOOL ProductType::ParseLensModeFunc(const RS_U8 LensMode)
{
    m_pstFuncsFromProductType->LensType = (LensMode > 2) ? 0 : LensMode;
    return RS_TRUE;
}

RS_BOOL ProductType::ParseSensorTypeFunc(const RS_U8 SensorType, const RS_U8 SensorId)
{
    m_pstProductTypeParam->AutoSensorCfg = 0;
    if (0 == SensorType)
    {
        m_pstProductTypeParam->AutoSensorCfg = 1;
        return RS_TRUE;
    }

    if (SensorType < SENSOR_IMX178_5M || SensorType >= SENSOR_MAX)
    {
        DEBUG("sensor type error! ...");
        return RS_FALSE;
    }

    if (m_pstProductTypeParam->sensorType[SensorId] == SensorType)
    {
        DEBUG("same sensor type, not need to change ...");
        return RS_TRUE;
    }

    unsigned int u32SensorList[4] = {0};
    ipccommon::sensor::filelist::instance().checkSensorSupport("/mnt/sensor_configs", u32SensorList);

    if (!CHK_BIT_UNINT(&u32SensorList[0], SensorType))
    {
        DEBUG("not support sensor type <%d>, please check ...", SensorType);
        return RS_FALSE;
    }

    if (GetSensorStr(m_pstProductTypeParam->SensorType[SensorId], SensorType) != 0)
    {
        DEBUG("check sensor type <%d> error, please check ...", SensorType);
        return RS_FALSE;
    }

    m_pstProductTypeParam->sensorType[SensorId] = SensorType;

    return RS_TRUE;
}

RS_BOOL ProductType::ParseHardwareFunctionParam(const RS_VOID *pFunctionParam)
{
    DEBUG("OK");
    const HardwareFunctionParam_t *pstFuncParam = (HardwareFunctionParam_t *)pFunctionParam;

    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable || pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1)
    {
        m_pstFuncsFromProductType->SupportOrderPwmNum = RS_TRUE;
    }
    else
    {
        m_pstFuncsFromProductType->SupportOrderPwmNum = pstFuncParam->OrderPwmNumFunc ? RS_TRUE : RS_FALSE;
    }

    if (!ParseLensFunc(pstFuncParam->DFFunc, pstFuncParam->LenFactoryFunc, pstFuncParam->LenTypeFunc))
    {
        DEBUG("Parse Lens Func failed");
    }
    if (!ParseLEDFunc(pstFuncParam->LEDFunc, pstFuncParam->LED1TypeFunc, pstFuncParam->LED2TypeFunc))
    {
        DEBUG("Parse LED Func failed");
    }
    if (!ParseWarmLightFunc(pstFuncParam->WarmLightFunc, pstFuncParam->WarmLightTypeFunc, pstFuncParam->WarmLight2TypeFunc))
    {
        DEBUG("Parse ParseWarmLightFunc Func failed");
    }
    if (!ParseSDCardFunc(pstFuncParam->SDCardFunc))
    {
        DEBUG("Parse SD Card Func failed");
    }
    if (!ParseReSetButtonFunc(pstFuncParam->ReSetButtonFunc))
    {
        DEBUG("Parse ReSetButton failed");
    }
    if (!ParseRockerFuncFunc(pstFuncParam->RockerFunc))
    {
        DEBUG("Parse Rocker Func failed");
    }
    if (!ParsePirFuncFunc(pstFuncParam->PirFunc))
    {
        DEBUG("Parse Pir Func failed");
    }
    if (!ParseIRCutFuncFunc(pstFuncParam->IRCutFunc))
    {
        DEBUG("Parse IRCut Func failed");
    }
    if (!ParseIRISFuncFunc(pstFuncParam->IRISFunc))
    {
        DEBUG("Parse IRIS Func failed");
    }
    if (!ParseBox415FuncFunc(pstFuncParam->Box485Func))
    {
        DEBUG("Parse Box485 Func failed");
    }
    if (!ParseAFFuncFunc(pstFuncParam->AFFunc))
    {
        DEBUG("Parse AF Func failed");
    }
    if (!ParseDFFuncFunc(pstFuncParam->DFFunc))
    {
        DEBUG("Parse DF Func failed");
    }
    if (!ParsePhotoSensoFunc(pstFuncParam->PhotosensoFunc))
    {
        DEBUG("Parse PhotosensoFunc failed");
    }
    if (!ParseAudioInFunc(pstFuncParam->AudioInFunc))
    {
        DEBUG("Parse AudioInFunc failed");
    }
    if (!ParseAudioOutFunc(pstFuncParam->AudioOutFunc))
    {
        DEBUG("Parse AudioOutFunc failed");
    }
    if (!ParseIOAlarmInFunc(pstFuncParam->IOAlarmInFunc))
    {
        DEBUG("Parse IOAlarmInFunc failed");
    }
    if (!ParseIOAlarmOutFunc(pstFuncParam->IOAlarmOutFunc))
    {
        DEBUG("Parse IOAlarmOutFunc failed");
    }
    if (!ParseWifiFuncFunc(pstFuncParam->WifiFunc))
    {
        DEBUG("Parse ParseWifiFuncFunc failed");
    }
    if (!ParseLensModeFunc(pstFuncParam->LensModeFunc))
    {
        DEBUG("Parse ParseLensModeFunc failed");
    }
    if (!ParseSensorTypeFunc(pstFuncParam->SensorTypeFunc))
    {
        DEBUG("Parse ParseSensorTypeFunc failed");
    }
    if (!ParseWhiteLightFunc(pstFuncParam->WhiteLightFunc, pstFuncParam->WhiteLightTypeFunc))
    {
        DEBUG("Parse WhiteLight Func failed");
    }
    if (!ParseEnforcerLightFunc(pstFuncParam->EnforcerLightFunc, pstFuncParam->EnforcerLightMode))
    {
        DEBUG("Parse EnforcerLight Func failed");
    }
#ifdef __PLATFORM_NT9856X__
    if (!ParseIndicatorLightFunc(pstFuncParam->SupportIndicator))
    {
        DEBUG("Parse IndicatorLight Func failed");
    }
    if (!ParsePTZFunc(pstFuncParam->SupportPTZ))
    {
        DEBUG("Parse IndicatorLight Func failed");
    }
#endif
    return RS_TRUE;
}
