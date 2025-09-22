#include "featurecalculator.h"

#ifdef _SUPPORT_INT_V3_
#include "sdkcp_api.h"
#include "rs_feature_compare.h"

FeatureCalculator *FeatureCalculator::m_pSelf = NULL;

void FeatureCalculator::init()
{
    if (m_pSelf)
    {
        return;
	}
	
    m_pSelf = new FeatureCalculator;
}

int FeatureCalculator::featureOfImage(const SharedCArray &imgData, SharedCArray &feature, quint32 &ftVersion)
{
    ImageFeature fc;
    fc.Image = imgData;
    fc.Feature = feature;
    fc.FtVersion = ftVersion;

    SGList<ImageFeature> fcs;
    fcs.append(fc);

    SGVector<int> rcs(calcFeatures(fcs));
    feature = fcs.first().Feature;
    ftVersion = fcs.first().FtVersion;
    return rcs.first();
}

int FeatureCalculator::featureOfImage(const SharedCArray &imgData, SharedCArray &feature,
                                      quint32 &ftVersion, SharedCArray &sfeature)
{
    ImageFeature fc;
    fc.Image = imgData;
    fc.Feature = feature;
    fc.SFeature = sfeature;
    fc.FtVersion = ftVersion;

    SGList<ImageFeature> fcs;
    fcs.append(fc);

    SGVector<int> rcs(calcFeatures(fcs));
    const ImageFeature &ffc = fcs.first();
    feature = ffc.Feature;
    sfeature = ffc.SFeature;
    ftVersion = ffc.FtVersion;

    return rcs.first();
}

SGVector<int> FeatureCalculator::calcFeatures(SGList<FaceInfo> &faces)
{
	SGVector<int> rcs(faces.size(), FCS_CalcFailed);

	if (m_pSelf == NULL)
    {
		return rcs;
    }
	
	for (int i = 0; i < faces.size(); i++)
	{
		
		if (faces[i].Feature.isEmpty())
		{
			ImageFeature images;
			images.Image = faces[i].Image;
	        images.Feature = faces[i].Feature;
	        images.FtVersion = faces[i].FtVersion;
	        
			rcs[i] = m_pSelf->calcFeatureByLocal(images);

			if (rcs[i] != FCS_Success)
			{
				continue;
			}
		
			faces[i].Feature = images.Feature;
			faces[i].FtVersion = images.FtVersion;
		}
		else
		{
			rcs[i] = FCS_Success;
		}
	}

    return rcs;
}

bool FeatureCalculator::getJpgImageSize(const char *pcImage, int iLen, int &iWidth, int &iHeight)
{
    if (NULL == pcImage && iLen < 2)
    {
        return false;
	}
	
    if (0xFF != pcImage[0] || 0xD8 != pcImage[1])  
    {
    	return false;
	}
	
    char *pctmpImage1 = (char *)pcImage;
    char *pctmpImage2 = (char *)pcImage + iLen;
    char *pctmpImage3 = (char *)pcImage + 2;
    unsigned char ctmpType = 0xff;
    int itmpPos = 0;
    
    while (pctmpImage2 > pctmpImage3 && 0xDA != ctmpType)
    {
        while (0xff != *pctmpImage3++);

        do
        {
            ctmpType = *pctmpImage3++;
        }while (0xff == ctmpType);

        switch (ctmpType)
        {
            case 0x00:
            case 0x01:
            case 0xD0:
            case 0xD1:
            case 0xD2:
            case 0xD3:
            case 0xD4:
            case 0xD5:
            case 0xD6:
            case 0xD7:
                break;
            case 0xC0: 
            case 0xC1: 
            case 0xC2: 
                pctmpImage3 += 3;
                iHeight = (*pctmpImage3++) << 8;
                iHeight += *pctmpImage3++;
                iWidth = (*pctmpImage3++) << 8;
                iWidth += *pctmpImage3;
                return true;
            case 0xE0: 
                pctmpImage1 = pctmpImage3;
                itmpPos = (*pctmpImage3++) << 8;
                itmpPos += *pctmpImage3++;
                break;
            default:
                pctmpImage1 = pctmpImage3;
                itmpPos = (*pctmpImage3++) << 8;
                itmpPos += *pctmpImage3++;
                break;
        }

        pctmpImage3 = pctmpImage1 + itmpPos;
    }

    return false;
}

int FeatureCalculator::judgeImgValide(const SharedCArray &vtImage)
{
    /*
           ：   1M    
    			     48 x 48 ~ 1920 x 1080      
 
    
           0：  、        
     		  1：    
     		  2：     
     		  3:      1M
    */
    
    if (vtImage.size() > 1 * 1024 * 1024)
    {
        return 3;
	}
	
    int itmpW = 0;
    int itmpH = 0;
    unsigned short ustmpJpg = 0xD8FF, ustmpBmp = 0x4D42, arustmpPng[4] = {0x5089, 0x474E, 0x0A0D, 0x0A1A};
    unsigned short arustmpPis[5];
    rs_memcpy_s(arustmpPis, sizeof(arustmpPis), vtImage.data(), sizeof(arustmpPis));
    
    if (ustmpJpg == arustmpPis[0])
    {
        getJpgImageSize(vtImage.data(), vtImage.size(), itmpW, itmpH);
    }
    else if (ustmpBmp == arustmpPis[0])
    {
        itmpW = vtImage[17] << 24 | vtImage[18] << 16 | vtImage[19] << 8 | vtImage[20];
        itmpH = vtImage[21] << 24 | vtImage[22] << 16 | vtImage[23] << 8 | vtImage[24];
    }
    else if (arustmpPng[0] == arustmpPis[0] && arustmpPng[1] == arustmpPis[1] && \
    		 arustmpPng[2] == arustmpPis[2] && arustmpPng[3] == arustmpPis[3])
    {
        itmpW = vtImage[16] << 24 | vtImage[17] << 16 | vtImage[18] << 8 | vtImage[19];
        itmpH = vtImage[20] << 24 | vtImage[21] << 16 | vtImage[22] << 8 | vtImage[23];
    }
    else
    {
        return 1;
    }

    if (itmpW <= 0 || itmpH <= 0)
    {
        return 2;
    }
    else if (itmpW > 1920 || itmpH > 1080)
    {
    	return 2;
    }
    else
    {
    	return 0;
	}
}

SGVector<int> FeatureCalculator::calcFeatures(SGList<ImageFeature> &images)
{
    if (!m_pSelf)
    {
        return SGVector<int>(images.size(), FCS_CalcFailed);
    }
    
    SGVector<int> rcs(images.size(), FCS_CalcFailed);
    
    for (int i = 0; i < images.size(); i++)
    {
        rcs[i] = m_pSelf->calcFeatureByLocal(images[i]);
    }
    
    return rcs;
}

void FeatureCalculator::calcFeature(const SAICamSnapedInfo &info, const AIFeatureCalcCB &cb)
{
    if (!cb)
    {
        return;
	}

    if (!m_pSelf)
    {
        cb(info, FCS_NeedCalc);
        return;
    }

    unsigned int faceVer = SdkCp::GetModelVersion(SdkCp::FR_E);

    if (!AiTools::isValidModelVersion(faceVer)) 
	{
        cb(info, FCS_NeedCalc);
        return;
    }
	
    if (faceVer == m_pSelf->mLocalFaceVersion) 
	{
        int rc = m_pSelf->calcFeatureByLocal(info);
		
        cb(info, rc);
		
        return;
    }
}

void FeatureCalculator::calcFeature(const SACSCamSnapedInfo &info,
                                    const ACSFeatureCalcCB &cb)
{
    if (!cb)
        return;

    if (!m_pSelf)
    {
        cb(info, FCS_NeedCalc);
        return;
    }

    unsigned int faceVer = SdkCp::GetModelVersion(SdkCp::FR_E);

    if (!AiTools::isValidModelVersion(faceVer))
    {
        cb(info, FCS_NeedCalc);
        return;
    }

    if (faceVer == m_pSelf->mLocalFaceVersion)
    {
        int rc = m_pSelf->calcFeatureByLocal(info);
        cb(info, rc);
    }
}

SGVector<int> FeatureCalculator::calcFeatures(SGList<ExtraFaceInfo> &extFaces)
{
	SGVector<int> rcs(extFaces.size(), FCS_CalcFailed);
	
	if (m_pSelf == NULL)
    {
		return rcs;
    }
    
	for (int i = 0; i < extFaces.size(); i++)
	{
		
		if (extFaces[i].Feature.isEmpty())
		{
			ImageFeature images;
			images.Image = extFaces[i].Image;
			images.Feature = extFaces[i].Feature;
			images.FtVersion = extFaces[i].FtVersion;
			
			rcs[i] = m_pSelf->calcFeatureByLocal(images);

			if (rcs[i] != FCS_Success)
			{
				continue;
			}
		
			extFaces[i].Feature = images.Feature;
			extFaces[i].FtVersion = images.FtVersion;
		}
		else
		{
			rcs[i] = FCS_Success;
		}
	}
	
    return rcs;
}

bool FeatureCalculator::calcShortFeature(const SharedCArray &lFeature,
                                         SharedCArray &sFeature)
{
    if (lFeature.size() > sizeof(uint32_t)) {
        const uint &ftVerBytes = sizeof(uint32_t);
        const uint &ftBytes = 64;
        sFeature.resize(ftVerBytes + ftBytes);

        char *lftData = (char *)lFeature.constData() + sizeof(uint32_t);
        size_t lftSize = lFeature.size() - sizeof(uint32_t);
        char *sftData = (char *)sFeature.constData() + sizeof(uint32_t);
        size_t sftSize = sFeature.size() - sizeof(uint32_t);
        bool bOk = ::calcShortFeature(lftData, lftSize, sftData, sftSize);
        if (bOk)
        {
        	rs_memcpy_s(sFeature.data(), sFeature.size(), lFeature.data(), ftVerBytes);
        }
		else
        {
        	sFeature.clear();
		}
    }

    return true;
}


FeatureCalculator::FeatureCalculator() : mDelayCheckCnt(0), m_bNeedUpdateCalcs(true)
{
    pthread_rwlock_init(&mCalcLocker, NULL);
    mLocalFaceVersion = SdkCp::GetModelVersion(SdkCp::FR_E);;
}

void FeatureCalculator::checkIfNeedUpdateCalcs()
{
    pthread_rwlock_rdlock(&m_pSelf->mCalcLocker);

    if (mDelayCheckCnt > 0)
    {
        mDelayCheckCnt++;
	}
	
    bool bCheckCalcs = m_pSelf->m_bNeedUpdateCalcs || m_pSelf->mCalcs.isEmpty() || mDelayCheckCnt > 600;
    m_pSelf->m_bNeedUpdateCalcs = false;
    
    if (bCheckCalcs)
    {
        mDelayCheckCnt = 0;
	}
	
    pthread_rwlock_unlock(&m_pSelf->mCalcLocker);

    if (bCheckCalcs)
    {
    	m_pSelf->updateCalcs();
	}
}

void FeatureCalculator::updateCalcs()
{
}

void FeatureCalculator::sortCalcs(SGList<SNetCalc> &calcs)
{
    if (calcs.isEmpty())
    {
        return;
	}
	
    for (int fi = 0; fi < calcs.size(); fi++)
    {
        const SNetCalc &fnc = calcs[fi];
        quint32 minTaskCnt = fnc->taskCount();
        int nPos = -1;
        
        for (int ti = fi + 1; ti < calcs.size(); ti++)
        {
            const SNetCalc &tnc = calcs[ti];
            quint32 taskCnt = tnc->taskCount();
            
            if (taskCnt < minTaskCnt)
            {
                minTaskCnt = taskCnt;
                nPos = ti;
            }
        }

        if (nPos >= 0)
        {
            calcs.swap(fi, nPos);
		}
    }
}

SGList<FeatureCalculator::SNetCalc> FeatureCalculator::validateCalcs(bool bSortResult)
{
    pthread_rwlock_rdlock(&mCalcLocker);
    SGList<SNetCalc> calcs(mCalcs);
    pthread_rwlock_unlock(&mCalcLocker);

    bool bChanged = false;
    
    for (int i = 0; i < calcs.size(); i++)
    {
        if (calcs[i]->bad())
        {
            DEBUG("calcs[i=%d]->channelId():%d, taskCount():%d, was bad, remove it !!!\n", i, calcs[i]->channelId(), calcs[i]->taskCount());

            calcs.removeAt(i);
            i--;
            bChanged = true;
        }
    }

    if (bChanged)
    {
        pthread_rwlock_wrlock(&mCalcLocker);

        mCalcs = calcs;
        
        if (mDelayCheckCnt == 0)
        {
            mDelayCheckCnt = 1;
		}
		
        pthread_rwlock_unlock(&mCalcLocker);
    }

    if (bSortResult)
    {
        sortCalcs(calcs);
	}
	
    return calcs;
}

int FeatureCalculator::calcFeatureByLocal(ImageFeature &fInfo)
{
    const SharedCArray &img = fInfo.Image;
    fInfo.FtVersion = mLocalFaceVersion;

    if (img.isEmpty())
    {
        CDEBUG(DBG_COLOR_RED, "img is empty");
        return FCS_NoFeature;
    }

    int itmpRet = judgeImgValide(img);
    if (1 == itmpRet)
    {
        return FCS_CalcFormat;
    }
    else if (2 == itmpRet)
    {
        return FCS_CalcRes;
    }
    else if (3 == itmpRet)
    {
        return FCS_CalcMem;
    }

    std::vector<float> vFeature = SdkCp::GetFaceFeature(img.constData(), img.size());
    if (vFeature.empty())
    {
        CDEBUG(DBG_COLOR_RED, "vFeature is empty");
        return FCS_NoFeature;
    }

    SharedCArray &lft = fInfo.Feature;
    lft.resize(sizeof(fInfo.FtVersion) + sizeof(float) * vFeature.size());
    rs_memcpy_s(lft.data(), lft.size(), &fInfo.FtVersion, sizeof(fInfo.FtVersion));
    rs_memcpy_s(lft.data() + sizeof(fInfo.FtVersion), lft.size() - sizeof(fInfo.FtVersion),
                vFeature.data(), vFeature.size() * sizeof(float));

    calcShortFeature(lft, fInfo.SFeature);

    return FCS_Success;
}

int FeatureCalculator::calcFeatureByLocal(const SAICamSnapedInfo &info)
{
    ImageFeature ift;
    ift.Image = info->FaceImg;
    ift.FtVersion = info->FtVersion;
    ift.Feature = info->Feature;
    ift.SFeature = info->SFeature;

    int rc = calcFeatureByLocal(ift);
	
    info->Feature = ift.Feature;
    info->SFeature = ift.SFeature;
    info->FtVersion = ift.FtVersion;
	
    return rc;
}

int FeatureCalculator::calcFeatureByLocal(const SACSCamSnapedInfo &info)
{
    ImageFeature ift;
    ift.Image = info->FaceImg;
    ift.FtVersion = info->FtVersion;
    ift.Feature = info->Feature;
    ift.SFeature = info->SFeature;

    int rc = calcFeatureByLocal(ift);

    info->Feature = ift.Feature;
    info->SFeature = ift.SFeature;
    info->FtVersion = ift.FtVersion;

    return rc;
}

FeatureCalculator::NetCalc::NetCalc(int chn, quint32 version)
    : TaskQueue(), mChnId(chn), mErrCnt(0), mVersion(version), m_bBad(false)
{

}

void FeatureCalculator::NetCalc::addTask(FeatureCalculator::CalcReqInfo *pReq, int index)
{
    SyncCalcTask *pTask = new SyncCalcTask;
    pTask->Index = index;
    pTask->pReq = pReq;

    TaskQueue::addTask(pTask);
}

void FeatureCalculator::NetCalc::addTask(const SAICamSnapedInfo &info, const AIFeatureCalcCB &cb)
{
    SnapFeatureCalcTask *pTask = new SnapFeatureCalcTask;
    pTask->Info = info;
    pTask->Cb = cb;

    TaskQueue::addTask(pTask);
}

int FeatureCalculator::NetCalc::calc(const SharedCArray &img, SharedCArray &feature, RS_U32 &ftVersion)
{
	return 0;
}

int FeatureCalculator::NetCalc::processTask(TaskQueue::Task *t)
{
    return 0;
}
#endif
