#include <openssl/aes.h>
#include <hl/crypto/MD5.h>
#include "aitools.h"
#include "commonfunc.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_INT_V3_
#include "sdkcp_api.h"
#include "rs_feature_compare.h"
#endif

AIDiskId_t AIDiskId_t::null = {0};

namespace AiTools
{
    char *convert(const SGByteArray &s, char *pBufStart, char *pBufCurPos, DATA_INFO_S &info)
    {
        info.Offset = pBufCurPos - pBufStart;

        if (s.size())
        {
            info.Size = s.size() + 1;
            rs_memcpy_s(pBufCurPos, info.Size, s.constData(), info.Size);
        }
        else
        {
            info.Size = 0;
        }

        return pBufCurPos + info.Size;
    }

    char *convert(const SGVector<char> &dat, char *pBufStart, char *pBufCurPos, DATA_INFO_S &info)
    {
        info.Offset = pBufCurPos - pBufStart;
        info.Size = dat.size();

        if (info.Size)
        {
            rs_memcpy_s(pBufCurPos, info.Size, dat.constData(), info.Size);
        }

        return pBufCurPos + info.Size;
    }

    char *convert(const SharedCArray &dat, char *pBufStart, char *pBufCurPos, DATA_INFO_S &info)
    {
        info.Offset = pBufCurPos - pBufStart;
        info.Size = dat.size();

        if (info.Size)
        {
            rs_memcpy_s(pBufCurPos, info.Size, dat.constData(), info.Size);
        }

        return pBufCurPos + info.Size;
    }

    void convert(const DATA_INFO_S &info, char *pBuf, SGVector<char> &dat)
    {
        if (info.Size > 0)
        {
            dat.resize(info.Size);
            rs_memcpy_s(dat.data(), info.Size, pBuf + info.Offset, info.Size);
        }
    }

    void convert(const DATA_INFO_S &info, char *pBuf, SharedCArray &dat)
    {
        if (info.Size > 0)
        {
            dat.resize(info.Size);
            rs_memcpy_s(dat.data(), info.Size, pBuf + info.Offset, info.Size);
        }
    }

    void convert(const DATA_INFO_S &info, char *pBuf, SGByteArray &s)
    {
        s.fromRawBytes(pBuf + info.Offset, info.Size);
    }

    void convert(const output_event_t &evt, event_detail &detail)
    {
        detail.start_time = evt.start_time;
        detail.end_time = evt.end_time;
        detail.event_id = evt.event_id;
        detail.record_id = evt.record_id;
        detail.rec_type = evt.rec_type;
        detail.data_start_offset = evt.data_start_offset;
        detail.file_size = evt.file_size;
        detail.i_start_offset = evt.i_start_offset;
        detail.i_end_offset = evt.i_end_offset;
        detail.m_start_offset = evt.m_start_offset;
        detail.m_end_offset = evt.m_end_offset;
        detail.handle = evt.handle;
        detail.buf_id = evt.buf_id;
        detail.cover_flag = evt.cover_flag;
        detail.disk_event_id = evt.disk_event_id;
        detail.chn = evt.chn;
        detail.rec_norm = evt.rec_norm;
        detail.rec_resolution = evt.rec_resolution;
#ifdef RFS_EVENT_LOCK
        detail.lock_flag = evt.lock_flag;
#endif
#ifdef RFS_DST
        detail.dst_type = evt.dst_type;
        detail.dst_offset = evt.dst_offset;
#endif
    }

    void convert(const event_detail &detail, output_event_t &evt)
    {
        evt.start_time = detail.start_time;
        evt.end_time = detail.end_time;
        evt.event_id = detail.event_id;
        evt.record_id = detail.record_id;
        evt.rec_type = detail.rec_type;
        evt.data_start_offset = detail.data_start_offset;
        evt.file_size = detail.file_size;
        evt.i_start_offset = detail.i_start_offset;
        evt.i_end_offset = detail.i_end_offset;
        evt.m_start_offset = detail.m_start_offset;
        evt.m_end_offset = detail.m_end_offset;
        evt.handle = detail.handle;
        evt.buf_id = detail.buf_id;
        evt.cover_flag = detail.cover_flag;
        evt.disk_event_id = detail.disk_event_id;
        evt.chn = detail.chn;
        evt.rec_norm = detail.rec_norm;
        evt.rec_resolution = detail.rec_resolution;
#ifdef RFS_EVENT_LOCK
        evt.lock_flag = detail.lock_flag;
#endif
#ifdef RFS_DST
        evt.dst_type = detail.dst_type;
        evt.dst_offset = detail.dst_offset;
#endif
    }

    ////////////////////////////////////////////////////////////////////////////////

    void Document::addMember(rapidjson::Value &v, const char *key, SharedCArray &s)
    {
        if (s.isEmpty())
        {
            v.AddMember(rapidjson::StringRef(key), "", GetAllocator());
        }
        else
        {
            mSCache.append(s);

            v.AddMember(rapidjson::StringRef(key),
                        rapidjson::StringRef(mSCache.last().constData()),
                        GetAllocator());
        }
    }

    void Document::pushBack(rapidjson::Value &array, SharedCArray &s)
    {
        mSCache.append(s);

        rapidjson::Value v(rapidjson::kStringType);
        v.SetString(s.constData(), s.size());
        array.PushBack(v, GetAllocator());
    }

    ////////////////////////////////////////////////////////////////////////////////
    SharedCArray base64Encode(const void *dat, int bytes)
    {
        SharedCArray buf;

        if (!dat || bytes <= 0)
        {
            return buf;
        }

        int outBytes = 4 * bytes / 3;
        int rem = outBytes % 4;
        outBytes += rem ? 4 - rem : 0;
        buf.resize(outBytes + 1);
        base64_bits_to_64((uchar *)buf.data(), (uchar *)dat, bytes);
        buf[outBytes] = 0;
        buf.resize(outBytes);

        return buf;
    }

    void base64Decode(SharedCArray &buf, const char *s, int size)
    {
        if (!s)
        {
            return;
        }

        if (size < 0)
        {
            size = strlen(s);
        }

        buf.resize(3 * size / 4 + 8);
        int bytes = base64_64_to_bits(buf.data(), s);

        if (bytes < 0)
        {
            bytes = 0;
        }

        buf.resize(bytes);
    }

    const char *toCStr(const SGByteArray &s)
    {
        if (s.constData())
        {
            return s.constData();
        }

        return "";
    }

    void toJson(AiTools::Document &doc, rapidjson::Value &fa, const FaceInfo &fc, bool bSimpleInfo, bool bGetMd5)
    {
        rapidjson::Value fm(rapidjson::kObjectType);

        fm.AddMember("Id", (int64_t)fc.Id, doc.GetAllocator());
        fm.AddMember("GrpId", (int64_t)fc.GrpId, doc.GetAllocator());
        fm.AddMember("Name", rapidjson::StringRef(toCStr(fc.Name)), doc.GetAllocator());

        if (bGetMd5 || !bSimpleInfo)
        {
            fm.AddMember("MD5", rapidjson::StringRef(toCStr(fc.MD5)), doc.GetAllocator());
        }

        if (!bSimpleInfo)
        {
            fm.AddMember("SnapId", 0, doc.GetAllocator());
            fm.AddMember("Score", 0, doc.GetAllocator());
            fm.AddMember("StartTime", 0, doc.GetAllocator());
            fm.AddMember("EndTime", 0, doc.GetAllocator());
            fm.AddMember("Similarity", 0, doc.GetAllocator());
            fm.AddMember("Sex", fc.Sex, doc.GetAllocator());
            fm.AddMember("Age", fc.Age, doc.GetAllocator());
            fm.AddMember("Chn", 0, doc.GetAllocator());
            fm.AddMember("StrChn", "CH1", doc.GetAllocator());
            fm.AddMember("ModifyCnt", fc.ModifyCnt, doc.GetAllocator());
            fm.AddMember("Country", rapidjson::StringRef(toCStr(fc.Country)), doc.GetAllocator());
            fm.AddMember("Nation", rapidjson::StringRef(toCStr(fc.Nation)), doc.GetAllocator());
            fm.AddMember("NativePlace", rapidjson::StringRef(toCStr(fc.NativePos)), doc.GetAllocator());
            fm.AddMember("IdCode", rapidjson::StringRef(toCStr(fc.IdCode)), doc.GetAllocator());
            fm.AddMember("Job", rapidjson::StringRef(toCStr(fc.Occupaiton)), doc.GetAllocator());
            fm.AddMember("Phone", rapidjson::StringRef(toCStr(fc.Phone)), doc.GetAllocator());
            fm.AddMember("Email", rapidjson::StringRef(toCStr(fc.Email)), doc.GetAllocator());
            fm.AddMember("Domicile", rapidjson::StringRef(toCStr(fc.Domicile)), doc.GetAllocator());
            fm.AddMember("Remark", rapidjson::StringRef(toCStr(fc.Remark)), doc.GetAllocator());

            rapidjson::Value enChnAlarm(rapidjson::kArrayType);

            for (int i = 0; i < fc.EnableChnAlarm.size(); i++)
            {
                enChnAlarm.PushBack((uchar)fc.EnableChnAlarm.constData()[i], doc.GetAllocator());
            }

            fm.AddMember("EnableChnAlarm", enChnAlarm, doc.GetAllocator());

            SharedCArray img1Enc = AiTools::base64Encode(fc.Image.data(), fc.Image.size());
            SharedCArray featureEnc = AiTools::base64Encode(fc.Feature.data(), fc.Feature.size());

            if (img1Enc.size())
            {
                doc.addMember(fm, "Image1", img1Enc);
            }

            if (featureEnc.size())
            {
                doc.addMember(fm, "Feature", featureEnc);
                fm.AddMember("FtVersion", fc.FtVersion, doc.GetAllocator());
            }
        }

        fa.PushBack(fm, doc.GetAllocator());
    }

    void toJson(AiTools::Document &doc, rapidjson::Value &fa, const AlarmFaceInfo &fc, bool bSimpleInfo, bool bGetMd5)
    {
        rapidjson::Value fm(rapidjson::kObjectType);
        fm.AddMember("Id", (int64_t)fc.Id, doc.GetAllocator());
        fm.AddMember("GrpId", (int64_t)fc.GrpId, doc.GetAllocator());
        fm.AddMember("Name", rapidjson::StringRef(toCStr(fc.Name)), doc.GetAllocator());

        if (bGetMd5 || !bSimpleInfo)
        {
            fm.AddMember("MD5", rapidjson::StringRef(toCStr(fc.MD5)), doc.GetAllocator());
        }

        if (!bSimpleInfo)
        {
            const AIFaceAttr &fAttr = fc.SnapFaceAttr;

            fm.AddMember("SnapId", fc.SnapId, doc.GetAllocator());
            fm.AddMember("Type", 0, doc.GetAllocator());
            fm.AddMember("Score", fc.SnapScore, doc.GetAllocator());
            fm.AddMember("StartTime", (uint64_t)fc.StartTime, doc.GetAllocator());
            fm.AddMember("EndTime", (uint64_t)fc.EndTime, doc.GetAllocator());
            fm.AddMember("BgImgWidth", fc.SnapBgImgWidth, doc.GetAllocator());
            fm.AddMember("BgImgHeight", fc.SnapBgImgHeight, doc.GetAllocator());

            if (fc.Id >= 0)
            {
                fm.AddMember("Similarity", fc.Similarity, doc.GetAllocator());
            }

            fm.AddMember("ModifyCnt", fc.ModifyCnt, doc.GetAllocator());
            fm.AddMember("Chn", fc.SnapChn, doc.GetAllocator());
            fm.AddMember("Sex", fc.Sex, doc.GetAllocator()); 
            fm.AddMember("Age", fc.Age, doc.GetAllocator()); 
            fm.AddMember("Chn", fc.SnapChn, doc.GetAllocator());
            if(GetMaxChnNum() > 1)
            {
            std::string strChn = GetChannelStr(fc.SnapChn);
            fm.AddMember("StrChn", strChn, doc.GetAllocator());
            }

            
            if (fAttr.Gender >= 0 && fAttr.Gender < 2)
            {
                fm.AddMember("Gender", fAttr.Gender == GD_Female ? HST_Woman : HST_Man, doc.GetAllocator()); 
            }
            else
            {
                fm.AddMember("Gender", fAttr.Gender, doc.GetAllocator());
            }

            if (fAttr.Beauty >= 0)
            {
                fm.AddMember("Beauty", fAttr.Beauty, doc.GetAllocator());
            }

            fm.AddMember("fAttrAge", fAttr.Age, doc.GetAllocator()); 
            fm.AddMember("Expression", fAttr.Expression, doc.GetAllocator());
            fm.AddMember("GlassesType", fAttr.GlassType, doc.GetAllocator());
            fm.AddMember("MouthMask", fAttr.MouthMask, doc.GetAllocator());
            fm.AddMember("Race", fAttr.Race, doc.GetAllocator());
            fm.AddMember("Country", rapidjson::StringRef(toCStr(fc.Country)), doc.GetAllocator());
            fm.AddMember("Nation", rapidjson::StringRef(toCStr(fc.Nation)), doc.GetAllocator());
            fm.AddMember("NativePlace", rapidjson::StringRef(toCStr(fc.NativePos)), doc.GetAllocator());
            fm.AddMember("IdCode", rapidjson::StringRef(toCStr(fc.IdCode)), doc.GetAllocator());
            fm.AddMember("Job", rapidjson::StringRef(toCStr(fc.Occupaiton)), doc.GetAllocator());
            fm.AddMember("Phone", rapidjson::StringRef(toCStr(fc.Phone)), doc.GetAllocator());
            fm.AddMember("Email", rapidjson::StringRef(toCStr(fc.Email)), doc.GetAllocator());
            fm.AddMember("Domicile", rapidjson::StringRef(toCStr(fc.Domicile)), doc.GetAllocator());
            fm.AddMember("Remark", rapidjson::StringRef(toCStr(fc.Remark)), doc.GetAllocator());

            SharedCArray matchedFcEnc = AiTools::base64Encode(fc.Image.data(), fc.Image.size());
            SharedCArray snapFcEnc = AiTools::base64Encode(fc.SnapFaceImg.data(), fc.SnapFaceImg.size());
            SharedCArray snapBdEnc = AiTools::base64Encode(fc.SnapBodyImg.data(), fc.SnapBodyImg.size());
            SharedCArray snapBgEnc = AiTools::base64Encode(fc.SnapBgImg.data(), fc.SnapBgImg.size());
            SharedCArray snapFtEnc = AiTools::base64Encode(fc.SnapFeature.data(), fc.SnapFeature.size());

            SharedCArray snapAllinfo = AiTools::base64Encode(fc.vImageInfo.data(), fc.vImageInfo.size());
            if (snapAllinfo.size())
            {
                doc.addMember(fm, "ImageAllInfo", snapAllinfo);
            }

            if (matchedFcEnc.size())
            {
                doc.addMember(fm, "Image1", matchedFcEnc);
            }

            if (snapFcEnc.size())
            {
                doc.addMember(fm, "Image2", snapFcEnc);
            }

            if (snapBdEnc.size())
            {
                doc.addMember(fm, "Image3", snapBdEnc);
            }

            if (snapBgEnc.size())
            {
                doc.addMember(fm, "Image4", snapBgEnc);
            }

            if (snapFtEnc.size())
            {
                doc.addMember(fm, "Feature", snapFtEnc);
                fm.AddMember("FtVersion", fc.SnapFtVersion, doc.GetAllocator());
            }
        }

        fa.PushBack(fm, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const SGList<FaceInfo> &fcs, bool bSimpleInfo, bool bGetMd5)
    {
        rapidjson::Value face(rapidjson::kArrayType);

        for (int i = 0; i < fcs.size(); i++)
        {
            toJson(doc, face, fcs[i], bSimpleInfo, bGetMd5);
        }

        pn.AddMember("FaceInfo", face, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const ExtraFaceInfo &fc)
    {
        rapidjson::Value fm(rapidjson::kObjectType);

        fm.AddMember("Id", (int64_t)fc.Id, doc.GetAllocator());
        fm.AddMember("FaceId", (int64_t)fc.FaceId, doc.GetAllocator());

        SharedCArray imgEnc = AiTools::base64Encode(fc.Image.data(), fc.Image.size());
        SharedCArray featureEnc = AiTools::base64Encode(fc.Feature.data(), fc.Feature.size());

        if (imgEnc.size())
        {
            doc.addMember(fm, "Image", imgEnc);
        }

        if (featureEnc.size())
        {
            doc.addMember(fm, "Feature", featureEnc);
            fm.AddMember("FtVersion", fc.FtVersion, doc.GetAllocator());
        }

        pn.PushBack(fm, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const SGList<ExtraFaceInfo> &fcs)
    {
        rapidjson::Value face(rapidjson::kArrayType);

        for (int i = 0; i < fcs.size(); i++)
        {
            toJson(doc, face, fcs[i]);
        }

        pn.AddMember("ExtFaceInfo", face, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const SnapedFaceInfo &fc, bool bSimpleInfo, bool bNeedTime)
    {
        rapidjson::Value fm(rapidjson::kObjectType);

        SharedCArray uuid = AiTools::base64Encode(&fc.Id, sizeof(AIDiskId_t));
        doc.addMember(fm, "UUId", uuid);

        if (fc.MatchedId >= 0)
        {
            fm.AddMember("MatchedFaceId", (int64_t)fc.MatchedId, doc.GetAllocator());
            fm.AddMember("Similarity", fc.Similarity, doc.GetAllocator());
            fm.AddMember("MatchedMD5", rapidjson::StringRef(toCStr(fc.MatchedMD5)), doc.GetAllocator());
        }

        if(bNeedTime)
        {
            fm.AddMember("StartTime", (uint64_t)fc.StartTime, doc.GetAllocator());
            fm.AddMember("EndTime", (uint64_t)fc.EndTime, doc.GetAllocator());
        }

        if (!bSimpleInfo)
        {
            fm.AddMember("Chn", fc.Chn, doc.GetAllocator());
            std::string strChn = GetChannelStr(fc.Chn);
            if(GetMaxChnNum() > 1)
                fm.AddMember("StrChn", strChn, doc.GetAllocator());
            else
                fm.AddMember("StrChn", "CH1", doc.GetAllocator());
            if(!bNeedTime)
            {
                fm.AddMember("StartTime", (uint64_t)fc.StartTime, doc.GetAllocator());
                fm.AddMember("EndTime", (uint64_t)fc.EndTime, doc.GetAllocator());
            }
            
            fm.AddMember("SnapId", fc.SnapId, doc.GetAllocator());
            fm.AddMember("Type", 0, doc.GetAllocator());
            fm.AddMember("Score", fc.Score, doc.GetAllocator());

            if (fc.Gender >= 0 && fc.Gender < 2)
            {
                fm.AddMember("Gender", fc.Gender == GD_Female ? HST_Woman : HST_Man, doc.GetAllocator());
            }

            if (fc.Age >= 0)
            {
                fm.AddMember("fAttrAge", fc.Age, doc.GetAllocator());
            }

            if (fc.Beauty >= 0)
            {
                fm.AddMember("Beauty", fc.Beauty, doc.GetAllocator());
            }

            if (fc.Expression >= 0)
            {
                fm.AddMember("Expression", fc.Expression, doc.GetAllocator());
            }

            if (fc.GlassType >= 0)
            {
                fm.AddMember("GlassesType", fc.GlassType, doc.GetAllocator());
            }

            if (fc.MouthMask >= 0)
            {
                fm.AddMember("MouthMask", fc.MouthMask, doc.GetAllocator());
            }

            if (fc.Race >= 0)
            {
                fm.AddMember("Race", fc.Race, doc.GetAllocator());
            }

            SharedCArray faceImgEnc = AiTools::base64Encode(fc.FaceImg.data(), fc.FaceImg.size());
            SharedCArray bodyImgEnc = AiTools::base64Encode(fc.BodyImg.data(), fc.BodyImg.size());
            SharedCArray bgImgEnc = AiTools::base64Encode(fc.BgImg.data(), fc.BgImg.size());
            SharedCArray featureEnc = AiTools::base64Encode(fc.Feature.data(), fc.Feature.size());

            if (faceImgEnc.size())
            {
                doc.addMember(fm, "FaceImage", faceImgEnc);
            }

            if (bodyImgEnc.size())
            {
                doc.addMember(fm, "BodyImage", bodyImgEnc);
            }

            if (bgImgEnc.size())
            {
                doc.addMember(fm, "Background", bgImgEnc);
            }

            if (featureEnc.size())
            {
                doc.addMember(fm, "Feature", featureEnc);
                fm.AddMember("FtVersion", fc.FtVersion, doc.GetAllocator());
            }
        }

        pn.PushBack(fm, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, SGList<SAISnapedFaceInfo> &fcs, bool bSimpleInfo, bool bNeedTime)
    {
        rapidjson::Value face(rapidjson::kArrayType);

        for (int i = 0; i < fcs.size(); i++)
        {
            toJson(doc, face, *fcs[i], bSimpleInfo, bNeedTime);
        }

        pn.AddMember("SnapedFaceInfo", face, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const SnapedObjInfo &obj, bool bSimpleInfo, bool bAlarmInfo)
    {
        rapidjson::Value om(rapidjson::kObjectType);

#if defined(_SUPPORT_BEIJING_SMART_)
        std::string DevTransfer;
        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
        DevTransfer = pstKeyParam->DeviceType;
        if (strncmp(DevTransfer.c_str(), "OPD3", strlen("OPD3")) == 0 ||
            strncmp(DevTransfer.c_str(), "SVD3", strlen("SVD3")) == 0 ||
            strncmp(DevTransfer.c_str(), "FDD3", strlen("FDD3")) == 0 ||
            strncmp(DevTransfer.c_str(), "BBD3", strlen("BBD3")) == 0)
        {
            om.AddMember("AlgID", DevTransfer.substr(0, 3), doc.GetAllocator());
        }
        else if (strncmp(DevTransfer.c_str(), "IDS", strlen("IDS")) == 0 ||
                 strncmp(DevTransfer.c_str(), "SOD", strlen("SOD")) == 0)
        {
            om.AddMember("AlgID", DevTransfer, doc.GetAllocator());
        }
        else if ((strncmp(DevTransfer.c_str(), "FD", strlen("FD")) == 0) && (strncmp(DevTransfer.c_str(), "FDD3", strlen("FDD3")) != 0))
        {
            om.AddMember("AlgID", "FD", doc.GetAllocator());
        }
#endif

        if (!bAlarmInfo)
        {
            SharedCArray uuid = AiTools::base64Encode(&obj.Id, sizeof(AIDiskId_t));
            doc.addMember(om, "UUId", uuid);
        }

        if (!bSimpleInfo)
        {
            om.AddMember("Chn", obj.Chn, doc.GetAllocator());
            if (GetMaxChnNum() > 1)
            {
                std::string strChn = GetChannelStr(obj.Chn);
                om.AddMember("StrChn", strChn, doc.GetAllocator());
            }
            om.AddMember("StartTime", (uint64_t)obj.StartTime, doc.GetAllocator());
            om.AddMember("EndTime", (uint64_t)obj.EndTime, doc.GetAllocator());
            om.AddMember("SnapId", obj.SnapId, doc.GetAllocator());
            om.AddMember("Type", obj.Type, doc.GetAllocator());
            om.AddMember("BgImgWidth", obj.SnapBgImgWidth, doc.GetAllocator());
            om.AddMember("BgImgHeight", obj.SnapBgImgHeight, doc.GetAllocator());

            if (obj.GrpId != 0xffffffff)
            {
                om.AddMember("GrpId", obj.GrpId, doc.GetAllocator());
                om.AddMember("Plate", rapidjson::StringRef(toCStr(obj.Plate)), doc.GetAllocator());
                om.AddMember("MatchedPlate", rapidjson::StringRef(toCStr(obj.MatchedPlate)), doc.GetAllocator());
            }

            SharedCArray objImgEnc = AiTools::base64Encode(obj.ObjImg.data(), obj.ObjImg.size());
            SharedCArray bgImgEnc = AiTools::base64Encode(obj.BgImg.data(), obj.BgImg.size());

            SharedCArray snapAllinfo = AiTools::base64Encode(obj.vImageInfo.data(), obj.vImageInfo.size());
            if (snapAllinfo.size())
            {
                doc.addMember(om, "ImageAllInfo", snapAllinfo);
            }

            if (objImgEnc.size())
            {
                doc.addMember(om, "ObjectImage", objImgEnc);
            }

            if (bgImgEnc.size())
            {
                doc.addMember(om, "Background", bgImgEnc);
            }
        }

        pn.PushBack(om, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, SGList<SAISnapedObjInfo> &objs, bool bSimpleInfo)
    {
        rapidjson::Value objects(rapidjson::kArrayType);

        for (int i = 0; i < objs.size(); i++)
        {
            toJson(doc, objects, *objs[i], bSimpleInfo);
        }

        pn.AddMember("SnapedObjInfo", objects, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const SharedDLGroup &grp, bool bSimpleInfo)
    {
        rapidjson::Value gm(rapidjson::kObjectType);
        gm.AddMember("Id", (int64_t)grp->Id, doc.GetAllocator());
        gm.AddMember("Name", rapidjson::StringRef(grp->Name), doc.GetAllocator());
        gm.AddMember("Policy", grp->Policy, doc.GetAllocator());
        gm.AddMember("DetectType", grp->DetectType, doc.GetAllocator());
        gm.AddMember("Similarity", grp->Similarity, doc.GetAllocator());
        gm.AddMember("CanDel", grp->bCanDel, doc.GetAllocator());
        gm.AddMember("Enabled", grp->GrpSwitch, doc.GetAllocator());
        gm.AddMember("EnableAlarm", grp->AlarmSwitch, doc.GetAllocator());

        if (!bSimpleInfo)
        {
            
            rapidjson::Value enableChnAlarm(rapidjson::kArrayType);
            enableChnAlarm.PushBack(grp->ChnSwitch, doc.GetAllocator());
            gm.AddMember("EnableChnAlarm", enableChnAlarm, doc.GetAllocator());

            
            if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
            {
                rapidjson::Value AlarmOut(rapidjson::kObjectType);
                rapidjson::Value Local(rapidjson::kArrayType);
                for (int i = 0; i < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; i++)
                {
                    std::string str = std::string("Local->") + std::to_string(i + 1);
                    hl::json::Value jsrtmpVal(hl::json::kObjectType);
                    jsrtmpVal.SetString(str.c_str(), str.length(), doc.GetAllocator());
                    Local.PushBack(jsrtmpVal, doc.GetAllocator());
                }
                AlarmOut.AddMember("Local", Local, doc.GetAllocator());
                gm.AddMember("AlarmOut", AlarmOut, doc.GetAllocator());
            }

            rapidjson::Value cfgs(rapidjson::kArrayType);
            rapidjson::Value cfg(rapidjson::kObjectType);

            if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
            {
                
                rapidjson::Value AlarmOutEnable(rapidjson::kArrayType);
                AlarmOutEnable.PushBack(grp->AlarmOutEnable, doc.GetAllocator());
                cfg.AddMember("AlarmOutEnable", AlarmOutEnable, doc.GetAllocator());

                
                rapidjson::Value ChnAlarmOut(rapidjson::kArrayType);
                for (int chn = 0; chn < GetMaxChnNum(); chn++)
                {
                    rapidjson::Value alarmout(rapidjson::kArrayType);
                    rapidjson::Value alarmoutItem(rapidjson::kArrayType);
                    alarmoutItem.PushBack(grp->AlarmOutLink[chn], doc.GetAllocator());
                    alarmout.PushBack(alarmoutItem, doc.GetAllocator());
                    ChnAlarmOut.PushBack(alarmout, doc.GetAllocator());
                }
                cfg.AddMember("ChnAlarmOut", ChnAlarmOut, doc.GetAllocator());

                rapidjson::Value latchTime(rapidjson::kArrayType);
                for (int chn = 0; chn < GetMaxChnNum(); chn++)
                {
                    latchTime.PushBack(grp->AlarmOutTime[chn], doc.GetAllocator());
                }
                cfg.AddMember("LatchTimeOpt", latchTime, doc.GetAllocator());
            }

            if (pIpcJParmManage().getFuncSwitch()->EmailEnable)
            {
                rapidjson::Value sendEmail(rapidjson::kArrayType);
                sendEmail.PushBack(grp->SendEmail, doc.GetAllocator());
                cfg.AddMember("SendEmail", sendEmail, doc.GetAllocator());
            }

            if (pIpcJParmManage().getFuncSwitch()->FtpEnable)
            {
                rapidjson::Value ftp(rapidjson::kArrayType);
                ftp.PushBack(grp->UploadToFtp, doc.GetAllocator());
                cfg.AddMember("UploadToFtp", ftp, doc.GetAllocator());
            }

            if (pIpcJParmManage().getFuncSwitch()->DropBoxEnable)
            {
                rapidjson::Value cloud(rapidjson::kArrayType);
                cloud.PushBack(grp->UploadToCloud, doc.GetAllocator());
                cfg.AddMember("UploadToCloud", cloud, doc.GetAllocator());
            }

            if (GetMaxChnNum() > 1) 
            {
                rapidjson::Value AlarmSchedule(rapidjson::kArrayType);
                for (int ch = 0; ch < GetMaxChnNum(); ch++)
                {
                    rapidjson::Value ChnAlarmSchedule(rapidjson::kArrayType);

                    for (unsigned int i = 0; i < 8; ++i)
                    {
                        hl::json::Value ScheduleListObj(hl::json::kObjectType);
                        ScheduleListObj.AddMember("enable", grp->AlarmSchedule[ch][i]._enable, doc.GetAllocator());
                        ScheduleListObj.AddMember("start_time", grp->AlarmSchedule[ch][i]._start_time, doc.GetAllocator());
                        ScheduleListObj.AddMember("end_time", grp->AlarmSchedule[ch][i]._end_time, doc.GetAllocator());

                        hl::json::Value WeekdayArr(hl::json::kArrayType);
                        for (int d = 0; d < 7; d++)
                        {
                            if (CHK_BIT_UNINT(&grp->AlarmSchedule[ch][i]._weekday, d))
                            {
                                if (d == 0)
                                {
                                    WeekdayArr.PushBack("Sunday", doc.GetAllocator());
                                }
                                else if (d == 1)
                                {
                                    WeekdayArr.PushBack("Monday", doc.GetAllocator());
                                }
                                else if (d == 2)
                                {
                                    WeekdayArr.PushBack("Tuesday", doc.GetAllocator());
                                }
                                else if (d == 3)
                                {
                                    WeekdayArr.PushBack("Wednesday", doc.GetAllocator());
                                }
                                else if (d == 4)
                                {
                                    WeekdayArr.PushBack("Thursday", doc.GetAllocator());
                                }
                                else if (d == 5)
                                {
                                    WeekdayArr.PushBack("Friday", doc.GetAllocator());
                                }
                                else if (d == 6)
                                {
                                    WeekdayArr.PushBack("Saturday", doc.GetAllocator());
                                }
                            }
                        }
                        ScheduleListObj.AddMember("weekday", WeekdayArr, doc.GetAllocator());

                        if (grp->AlarmSchedule[ch][i]._enable ||
                            grp->AlarmSchedule[ch][i]._weekday != 0 ||
                            grp->AlarmSchedule[ch][i]._start_time != 0 ||
                            grp->AlarmSchedule[ch][i]._end_time != 0)
                        {
                            ChnAlarmSchedule.PushBack(ScheduleListObj, doc.GetAllocator());
                        }
                    }

                    AlarmSchedule.PushBack(ChnAlarmSchedule, doc.GetAllocator());
                }

                cfg.AddMember("AlarmSchedule", AlarmSchedule, doc.GetAllocator());
            }
            else 
            {
                rapidjson::Value sche_info(rapidjson::kObjectType);
                hl::json::Value ScheduleListArr(hl::json::kArrayType);
                for (unsigned int i = 0; i < 8; ++i)
                {
                    hl::json::Value ScheduleListObj(hl::json::kObjectType);
                    ScheduleListObj.AddMember("enable", grp->AlarmSchedule[0][i]._enable, doc.GetAllocator());
                    ScheduleListObj.AddMember("start_time", grp->AlarmSchedule[0][i]._start_time, doc.GetAllocator());
                    ScheduleListObj.AddMember("end_time", grp->AlarmSchedule[0][i]._end_time, doc.GetAllocator());

                    hl::json::Value WeekdayArr(hl::json::kArrayType);
                    for (int d = 0; d < 7; d++)
                    {
                        if (CHK_BIT_UNINT(&grp->AlarmSchedule[0][i]._weekday, d))
                        {
                            if (d == 0)
                            {
                                WeekdayArr.PushBack("Sunday", doc.GetAllocator());
                            }
                            else if (d == 1)
                            {
                                WeekdayArr.PushBack("Monday", doc.GetAllocator());
                            }
                            else if (d == 2)
                            {
                                WeekdayArr.PushBack("Tuesday", doc.GetAllocator());
                            }
                            else if (d == 3)
                            {
                                WeekdayArr.PushBack("Wednesday", doc.GetAllocator());
                            }
                            else if (d == 4)
                            {
                                WeekdayArr.PushBack("Thursday", doc.GetAllocator());
                            }
                            else if (d == 5)
                            {
                                WeekdayArr.PushBack("Friday", doc.GetAllocator());
                            }
                            else if (d == 6)
                            {
                                WeekdayArr.PushBack("Saturday", doc.GetAllocator());
                            }
                        }
                    }
                    ScheduleListObj.AddMember("weekday", WeekdayArr, doc.GetAllocator());

                    if (grp->AlarmSchedule[0][i]._enable ||
                        grp->AlarmSchedule[0][i]._weekday != 0 ||
                        grp->AlarmSchedule[0][i]._start_time != 0 ||
                        grp->AlarmSchedule[0][i]._end_time != 0)
                    {
                        ScheduleListArr.PushBack(ScheduleListObj, doc.GetAllocator());
                    }
                }

                sche_info.AddMember("schedule_data", ScheduleListArr, doc.GetAllocator());
                cfg.AddMember("Schedule", sche_info, doc.GetAllocator());
            }

            cfgs.PushBack(cfg, doc.GetAllocator());
            gm.AddMember("PolicyConfigs", cfgs, doc.GetAllocator());
        }

        pn.PushBack(gm, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const SGVector<SharedDLGroup> &grps, bool bSimpleInfo)
    {
        rapidjson::Value ga(rapidjson::kArrayType);

        for (int i = 0; i < grps.size(); i++)
        {
            toJson(doc, ga, grps[i], bSimpleInfo);
        }

        pn.AddMember("Group", ga, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pla, const PlateInfo &pl)
    {
        rapidjson::Value fm(rapidjson::kObjectType);

        fm.AddMember("Id", rapidjson::StringRef(toCStr(pl.Id)), doc.GetAllocator());
        fm.AddMember("GrpId", (int64_t)pl.GrpId, doc.GetAllocator());
        fm.AddMember("PlateColor", pl.PlateColor, doc.GetAllocator());
        fm.AddMember("Sex", pl.Sex, doc.GetAllocator());
        fm.AddMember("CarBrand", rapidjson::StringRef(toCStr(pl.CarBrand)), doc.GetAllocator());
        fm.AddMember("CarType", rapidjson::StringRef(toCStr(pl.CarType)), doc.GetAllocator());
        fm.AddMember("Owner", rapidjson::StringRef(toCStr(pl.Owner)), doc.GetAllocator());
        fm.AddMember("IdCode", rapidjson::StringRef(toCStr(pl.IdCode)), doc.GetAllocator());
        fm.AddMember("Job", rapidjson::StringRef(toCStr(pl.Occupation)), doc.GetAllocator());
        fm.AddMember("Phone", rapidjson::StringRef(toCStr(pl.Phone)), doc.GetAllocator());
        fm.AddMember("Domicile", rapidjson::StringRef(toCStr(pl.Domicile)), doc.GetAllocator());
        fm.AddMember("Remark", rapidjson::StringRef(toCStr(pl.Remark)), doc.GetAllocator());

        pla.PushBack(fm, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const SGList<PlateInfo> &pls)
    {
        rapidjson::Value jPlates(rapidjson::kArrayType);

        for (int i = 0; i < pls.size(); i++)
        {
            toJson(doc, jPlates, pls[i]);
        }

        pn.AddMember("PlateInfo", jPlates, doc.GetAllocator());
    }

    void toJson(AiTools::Document &doc, rapidjson::Value &pla, const AlarmPlateInfo &pl)
    {
        rapidjson::Value fm(rapidjson::kObjectType);

        fm.AddMember("Id", rapidjson::StringRef(toCStr(pl.Id)), doc.GetAllocator());
        fm.AddMember("GrpId", pl.GrpId, doc.GetAllocator());
        fm.AddMember("SnapId", rapidjson::StringRef(toCStr(pl.SnapId)), doc.GetAllocator());
        fm.AddMember("Type", ACPT_LicensePlate, doc.GetAllocator());
        fm.AddMember("StartTime", (uint64_t)pl.StartTime, doc.GetAllocator());
        fm.AddMember("EndTime", (uint64_t)pl.EndTime, doc.GetAllocator());
        fm.AddMember("BgImgWidth", pl.SnapBgImgWidth, doc.GetAllocator());
        fm.AddMember("BgImgHeight", pl.SnapBgImgHeight, doc.GetAllocator());
        fm.AddMember("Chn", pl.SnapChn, doc.GetAllocator());
        std::string strChn = GetChannelStr(pl.SnapChn);
        fm.AddMember("StrChn", strChn, doc.GetAllocator());
        fm.AddMember("Sex", pl.Sex, doc.GetAllocator());
        fm.AddMember("PlateColor", pl.PlateColor, doc.GetAllocator());
        fm.AddMember("CarBrand", rapidjson::StringRef(toCStr(pl.CarBrand)), doc.GetAllocator());
        fm.AddMember("CarType", rapidjson::StringRef(toCStr(pl.CarType)), doc.GetAllocator());
        fm.AddMember("Owner", rapidjson::StringRef(toCStr(pl.Owner)), doc.GetAllocator());
        fm.AddMember("IdCode", rapidjson::StringRef(toCStr(pl.IdCode)), doc.GetAllocator());
        fm.AddMember("Job", rapidjson::StringRef(toCStr(pl.Occupation)), doc.GetAllocator());
        fm.AddMember("Phone", rapidjson::StringRef(toCStr(pl.Phone)), doc.GetAllocator());
        fm.AddMember("Domicile", rapidjson::StringRef(toCStr(pl.Domicile)), doc.GetAllocator());
        fm.AddMember("Remark", rapidjson::StringRef(toCStr(pl.Remark)), doc.GetAllocator());

        SharedCArray snapPlEnc = AiTools::base64Encode(pl.PlateImg.data(), pl.PlateImg.size());
        SharedCArray snapBgEnc = AiTools::base64Encode(pl.BgImg.data(), pl.BgImg.size());

        SharedCArray snapAllinfo = AiTools::base64Encode(pl.vImageInfo.data(), pl.vImageInfo.size());
        if (snapAllinfo.size())
        {
            doc.addMember(fm, "ImageAllInfo", snapAllinfo);
        }

        if (snapPlEnc.size())
        {
            doc.addMember(fm, "PlateImg", snapPlEnc);
        }

        if (snapBgEnc.size())
        {
            doc.addMember(fm, "BgImg", snapBgEnc);
        }

        pla.PushBack(fm, doc.GetAllocator());
    }

    void toJson(Document &doc, rapidjson::Value &pn, const SGList<ACSUserInfo> &acs, bool bSimpleInfo)
    {
        rapidjson::Value acsu(rapidjson::kArrayType);

        for (int i = 0; i < acs.size(); i++)
        {
            toJson(doc, acsu, acs[i], bSimpleInfo);
        }

        pn.AddMember("ACSUserInfo", acsu, doc.GetAllocator());
    }

	void toJson(AiTools::Document &doc, rapidjson::Value &av, const ACSUserInfo &acs, bool bSimpleInfo)
    {
        rapidjson::Value am(rapidjson::kObjectType);

        am.AddMember("Id", (int64_t)acs.Id, doc.GetAllocator());
        am.AddMember("UserID", rapidjson::StringRef(toCStr(acs.Uuid)), doc.GetAllocator());
        am.AddMember("Name", rapidjson::StringRef(toCStr(acs.Name)), doc.GetAllocator());

        if (!bSimpleInfo)
        {
            am.AddMember("ValidSdt", (uint64_t)acs.ValidSdt, doc.GetAllocator());
            am.AddMember("ValidEdt", (uint64_t)acs.ValidEdt, doc.GetAllocator());
            am.AddMember("FloorNo", rapidjson::StringRef(toCStr(acs.Floor)), doc.GetAllocator());
            am.AddMember("RoomNo", rapidjson::StringRef(toCStr(acs.Room)), doc.GetAllocator());
            am.AddMember("QRCode", rapidjson::StringRef(toCStr(acs.QRCode)), doc.GetAllocator());

			int authFlags = toAuthFlags(acs.AuthFlags);
			am.AddMember("AuthFlags", authFlags, doc.GetAllocator());
            am.AddMember("ValidCount", acs.ValidCount, doc.GetAllocator());
            am.AddMember("Gender", acs.Gender, doc.GetAllocator());
            am.AddMember("PersonType", acs.Role, doc.GetAllocator());
            am.AddMember("SchedId", acs.SchedId, doc.GetAllocator());
            am.AddMember("Notify", acs.Notify, doc.GetAllocator());
			

            rapidjson::Value cardinfo(rapidjson::kArrayType);
            for (int i = 0; i < acs.Cards.size(); i++)
            {
				rapidjson::Value cm(rapidjson::kObjectType);
				cm.AddMember("Id", (int64_t)acs.Cards[i].Id, doc.GetAllocator());
				cm.AddMember("UserId", (int64_t)acs.Cards[i].UserId, doc.GetAllocator());
				cm.AddMember("CardNo", rapidjson::StringRef(toCStr(acs.Cards[i].CardId)), doc.GetAllocator());
				cm.AddMember("CardType", acs.Cards[i].Type, doc.GetAllocator());
				
                cardinfo.PushBack(cm, doc.GetAllocator());
            }
			am.AddMember("CardInfo", cardinfo, doc.GetAllocator());

            SharedCArray sfeatureEnc = AiTools::base64Encode(acs.SFeature.data(), acs.SFeature.size());
            SharedCArray featureEnc = AiTools::base64Encode(acs.Feature.data(), acs.Feature.size());
            SharedCArray img1Enc = AiTools::base64Encode(acs.Photo.data(), acs.Photo.size());

            if (img1Enc.size())
            {
                doc.addMember(am, "Image", img1Enc);
            }

            if (sfeatureEnc.size())
            {
                doc.addMember(am, "sFeature", sfeatureEnc);
            }

            if (featureEnc.size())
            {
                doc.addMember(am, "Feature", featureEnc);
            }
			
			if(sfeatureEnc.size() || featureEnc.size())
			{
				am.AddMember("FtVersion", acs.FtVersion, doc.GetAllocator());
			}
        }

        av.PushBack(am, doc.GetAllocator());
    }

    void toByteArray(const rapidjson::Value &fm, const char *key, SGByteArray &s)
    {
        if (fm.HasMember(key))
        {
            const rapidjson::Value &sv = fm[key];

            if (sv.IsString())
            {
                s.fromRawBytes((char *)sv.GetString());
            }
        }
    }

    void toByteArray(const rapidjson::Value &fm, SGByteArray &s)
    {
        if (fm.IsString())
        {
            s.fromRawBytes((char *)fm.GetString());
        }
    }

    RS_S64 toInt64(const rapidjson::Value &pv, const char *key, RS_S64 defVal)
    {
        if (pv.HasMember(key))
        {
            const rapidjson::Value &v = pv[key];

            if (v.IsInt64())
            {
                return v.GetInt64();
            }
        }

        return defVal;
    }

    RS_U64 toUInt64(const rapidjson::Value &pv, const char *key, RS_U64 defVal)
    {
        if (pv.HasMember(key))
        {
            const rapidjson::Value &v = pv[key];

            if (v.IsUint64())
            {
                return v.GetUint64();
            }
        }

        return defVal;
    }

    RS_U32 toUInt(const rapidjson::Value &pv, const char *key, RS_U32 defVal)
    {
        if (pv.HasMember(key))
        {
            const rapidjson::Value &v = pv[key];

            if (v.IsUint())
            {
                return v.GetUint();
            }
        }

        return defVal;
    }

    RS_S32 toInt(const rapidjson::Value &pv, const char *key, RS_S32 defVal)
    {
        if (pv.HasMember(key))
        {
            const rapidjson::Value &v = pv[key];

            if (v.IsInt())
            {
                return v.GetInt();
            }
        }

        return defVal;
    }

    float toFloat(const rapidjson::Value &pv, const char *key, float defVal)
    {
        if (pv.HasMember(key))
        {
            const rapidjson::Value &v = pv[key];

            if (v.IsFloat())
            {
                return v.GetFloat();
            }
        }

        return defVal;
    }

    bool toBool(const rapidjson::Value &pv, const char *key, bool defVal)
    {
        if (pv.HasMember(key))
        {
            const rapidjson::Value &v = pv[key];

            if (v.IsBool())
            {
                return v.GetBool();
            }
        }

        return defVal;
    }

    record_time_t toRecTime(const rapidjson::Value &pv, const char *key)
    {
        record_time_t dt;
        dt.datetime = 0;

        if (!key || pv.HasMember(key))
        {
            const rapidjson::Value &v = key ? pv[key] : pv;

            if (v.IsString() && v.GetStringLength() > 1)
            {
                int y = 0, M = 0, d = 0, h = 0, m = 0, s = 0;
                sscanf(v.GetString(), "%d-%d-%d %d:%d:%d", &y, &M, &d, &h, &m, &s);

                dt.year = y - 2000;
                dt.month = M;
                dt.day = d;
                dt.hour = h;
                dt.minute = m;
                dt.second = s;
            }
        }

        return dt;
    }

    DateTime_t toRsTime(const rapidjson::Value &pv, const char *key)
    {
        DateTime_t dt;

        if (pv.HasMember(key))
        {
            const rapidjson::Value &v = pv[key];

            if (v.IsString() && v.GetStringLength() > 1)
            {
                int y = 0, M = 0, d = 0, h = 0, m = 0, s = 0;
                sscanf(v.GetString(), "%d-%d-%d %d:%d:%d", &y, &M, &d, &h, &m, &s);

                dt.year = y - 2000;
                dt.month = M;
                dt.day = d;
                dt.hour = h;
                dt.minute = m;
                dt.second = s;
            }
        }

        return dt;
    }

    bool toDiskId(AIDiskId_t &id, const rapidjson::Value &v)
    {
        if (!v.IsString())
        {
            return false;
        }

        SharedCArray sid;
        AiTools::base64Decode(sid, v.GetString(), v.GetStringLength());

        if (sid.size() == sizeof(AIDiskId_t))
        {
            id = *(AIDiskId_t *)sid.constData();
        }

        return true;
    }

    bool toFeatureID(AIFeatureID &id, const rapidjson::Value &v)
    {
        if (!v.IsString())
        {
            return false;
        }

        SharedCArray sid;
        AiTools::base64Decode(sid, v.GetString(), v.GetStringLength());

        if (sid.size() == sizeof(AIFeatureID))
        {
            id = *(AIFeatureID *)sid.constData();
        }

        return true;
    }

    SGList<FaceInfo> toFaces(rapidjson::Value &fa)
    {
        SGList<FaceInfo> faces;

        if (!fa.IsArray())
        {
            return faces;
        }

        for (rapidjson::SizeType i = 0; i < fa.Size(); i++)
        {
            const rapidjson::Value &fm = fa[i];

            if (!fm.IsObject())
            {
                continue;
            }

            FaceInfo fi;

            fi.Id = toInt64(fm, "Id", -1);
            fi.GrpId = toInt64(fm, "GrpId", -1);
            fi.ModifyCnt = toUInt(fm, "ModifyCnt", 0);
            fi.Sex = toUInt(fm, "Sex", HST_All);
            fi.Age = toUInt(fm, "Age", 0xff);

            toByteArray(fm, "Name", fi.Name);
            toByteArray(fm, "Country", fi.Country);
            toByteArray(fm, "Nation", fi.Nation);
            toByteArray(fm, "NativePlace", fi.NativePos);
            toByteArray(fm, "IdCode", fi.IdCode);
            toByteArray(fm, "Job", fi.Occupaiton);
            toByteArray(fm, "Phone", fi.Phone);
            toByteArray(fm, "Email", fi.Email);
            toByteArray(fm, "Domicile", fi.Domicile);
            toByteArray(fm, "Remark", fi.Remark);
            toByteArray(fm, "MD5", fi.MD5);

            if (fm.HasMember("EnableChnAlarm"))
            {
                const rapidjson::Value &enChnAlarm = fm["EnableChnAlarm"];
                if (enChnAlarm.IsArray() && enChnAlarm.Size())
                {
                    fi.EnableChnAlarm.resize(enChnAlarm.Size());
                    for (rapidjson::SizeType i = 0; i < enChnAlarm.Size(); i++)
                    {
                        fi.EnableChnAlarm.data()[i] = enChnAlarm[i].GetUint();
                    }
                }
            }

            if (fm.HasMember("Image1"))
            {
                const rapidjson::Value &es = fm["Image1"];

                if (es.IsString())
                {
                    AiTools::base64Decode(fi.Image, es.GetString(), es.GetStringLength());
                }
            }

            if (fm.HasMember("Feature"))
            {
                const rapidjson::Value &es = fm["Feature"];

                if (es.IsString())
                {
                    AiTools::base64Decode(fi.Feature, es.GetString(), es.GetStringLength());
                    fi.FtVersion = toUInt(fm, "FtVersion", 0);
                }
            }

            faces.append(fi);
        }

        return faces;
    }

    SGList<ExtraFaceInfo> toExtraFaces(rapidjson::Value &fa)
    {
        SGList<ExtraFaceInfo> faces;

        if (!fa.IsArray())
        {
            return faces;
        }

        for (rapidjson::SizeType i = 0; i < fa.Size(); i++)
        {
            const rapidjson::Value &fm = fa[i];

            if (!fm.IsObject())
            {
                continue;
            }

            ExtraFaceInfo fi;

            fi.Id = toInt64(fm, "Id", -1);
            fi.FaceId = toInt64(fm, "FaceId", -1);

            if (fm.HasMember("Image"))
            {
                const rapidjson::Value &es = fm["Image"];

                if (es.IsString())
                {
                    AiTools::base64Decode(fi.Image, es.GetString(), es.GetStringLength());
                }
            }

            if (fm.HasMember("Feature"))
            {
                const rapidjson::Value &es = fm["Feature"];

                if (es.IsString() && es.GetStringLength() > 0)
                {
                    AiTools::base64Decode(fi.Feature, es.GetString(), es.GetStringLength());
                    fi.FtVersion = toUInt(fm, "FtVersion", 0);
                }
            }

            faces.append(fi);
        }

        return faces;
    }

    SGList<FeatureInfo> toFeatures(rapidjson::Value &fa)
    {
        SGList<FeatureInfo> features;

        if (!fa.IsArray())
        {
            return features;
        }

        for (rapidjson::SizeType i = 0; i < fa.Size(); i++)
        {
            const rapidjson::Value &fm = fa[i];

            if (!fm.IsObject())
            {
                continue;
            }

            FeatureInfo fi;

            fi.Id = toInt64(fm, "Id", -1);
            toByteArray(fm, "MD5", fi.MD5);

            if (fm.HasMember("Feature"))
            {
                const rapidjson::Value &es = fm["Feature"];

                if (es.IsString())
                {
                    AiTools::base64Decode(fi.Feature, es.GetString(), es.GetStringLength());
                    fi.FtVersion = toUInt(fm, "FtVersion", 0);
                }
            }

            features.append(fi);
        }

        return features;
    }

    SGList<PlateInfo> toPlates(rapidjson::Value &pla)
    {
        SGList<PlateInfo> plates;

        if (!pla.IsArray())
        {
            return plates;
        }

        for (rapidjson::SizeType i = 0; i < pla.Size(); i++)
        {
            const rapidjson::Value &fm = pla[i];

            if (!fm.IsObject())
            {
                continue;
            }

            PlateInfo pi;

            toByteArray(fm, "Id", pi.Id);

            if (pi.Id.size() >= 25)
            {
                pi.Id = SGByteArray();
            }

            pi.GrpId = toInt64(fm, "GrpId", 0xffffffff);
            pi.Sex = toUInt(fm, "Sex", HST_All);
            pi.PlateColor = toUInt(fm, "PlateColor", APC_Max);

            toByteArray(fm, "CarBrand", pi.CarBrand);
            toByteArray(fm, "CarType", pi.CarType);
            toByteArray(fm, "Owner", pi.Owner);
            toByteArray(fm, "IdCode", pi.IdCode);
            toByteArray(fm, "Job", pi.Occupation);
            toByteArray(fm, "Phone", pi.Phone);
            toByteArray(fm, "Domicile", pi.Domicile);
            toByteArray(fm, "Remark", pi.Remark);

            plates.append(pi);
        }

        return plates;
    }

    SGVector<SharedDLGroup> toGroups(rapidjson::Value &ga)
    {
        SGVector<SharedDLGroup> grps;

        if (!ga.IsArray())
        {
            return grps;
        }

        for (rapidjson::SizeType i = 0; i < ga.Size(); i++)
        {
            const rapidjson::Value &gm = ga[i];

            if (!gm.IsObject())
            {
                continue;
            }

            SharedDLGroup grp(new DLGroupConfig);
            rs_memset_s(grp.get(), sizeof(DLGroupConfig), 0, sizeof(DLGroupConfig));

            grp->Id = toInt64(gm, "Id", -1);
            grp->DetectType = toUInt(gm, "DetectType", 0);
            grp->Policy = toUInt(gm, "Policy", 0);
            grp->Similarity = toUInt(gm, "Similarity", 0);
            grp->bCanDel = toUInt(gm, "CanDel", 0);
            grp->GrpSwitch = toUInt(gm, "Enabled", 0);
            grp->AlarmSwitch = toUInt(gm, "EnableAlarm", 0);

            if (gm.HasMember("Name"))
            {
                const rapidjson::Value &name = gm["Name"];

                if (name.IsString())
                {
                    rs_strncpy_s(grp->Name, sizeof(grp->Name), name.GetString(), name.GetStringLength());
                }
            }

            if (gm.HasMember("PolicyConfigs"))
            {
                const rapidjson::Value &cfgs = gm["PolicyConfigs"];
                if (cfgs.IsArray() && (cfgs.Size() > 0))
                {
                    const rapidjson::Value &cfg = cfgs[0];
                    if (cfg.IsObject())
                    {
                        if (cfg.HasMember("LatchTimeOpt"))
                        {
                            const rapidjson::Value &latchTime = cfg["LatchTimeOpt"];
                            if (latchTime.IsArray() && (latchTime.Size() == GetMaxChnNum()))
                            {
                                for (int chn = 0; chn < GetMaxChnNum(); chn++)
                                {
                                    grp->AlarmOutTime[chn] = latchTime[chn].GetUint();
                                }
                            }
                        }

                        if (cfg.HasMember("SendEmail"))
                        {
                            const rapidjson::Value &email = cfg["SendEmail"];
                            if (email.IsArray() && (email.Size() > 0))
                            {
                                grp->SendEmail = email[0].GetUint();
                            }
                        }

                        if (cfg.HasMember("UploadToFtp"))
                        {
                            const rapidjson::Value &ftp = cfg["UploadToFtp"];
                            if (ftp.IsArray() && (ftp.Size() > 0))
                            {
                                grp->UploadToFtp = ftp[0].GetUint();
                            }
                        }

                        if (cfg.HasMember("UploadToCloud"))
                        {
                            const rapidjson::Value &cloud = cfg["UploadToCloud"];
                            if (cloud.IsArray() && (cloud.Size() > 0))
                            {
                                grp->UploadToCloud = cloud[0].GetUint();
                            }
                        }

                        if (cfg.HasMember("AlarmOutEnable"))
                        {
                            const rapidjson::Value &alarmOutEnable = cfg["AlarmOutEnable"];
                            if (alarmOutEnable.IsArray() && (alarmOutEnable.Size() > 0))
                            {
                                grp->AlarmOutEnable = alarmOutEnable[0].GetUint();
                            }
                        }

                        if (cfg.HasMember("ChnAlarmOut"))
                        {
                            const rapidjson::Value &chnAlarmOut = cfg["ChnAlarmOut"];
                            if (chnAlarmOut.IsArray() && (chnAlarmOut.Size() == GetMaxChnNum()))
                            {
                                for (int chn = 0; chn < GetMaxChnNum(); chn++)
                                {
                                    const rapidjson::Value &alarmOut = chnAlarmOut[chn];
                                    if (alarmOut.IsArray() && (alarmOut.Size() > 0) &&
                                        alarmOut[0].IsArray() && (alarmOut[0].Size() > 0))
                                    {
                                        grp->AlarmOutLink[chn] = alarmOut[0][0].GetUint();
                                    }
                                }
                            }
                        }

                        if (GetMaxChnNum() > 1)
                        {
                            if (cfg.HasMember("AlarmSchedule") && cfg["AlarmSchedule"].IsArray())
                            {
                                const rapidjson::Value &alarmSchedule = cfg["AlarmSchedule"];
                                if (alarmSchedule.IsArray() && (alarmSchedule.Size() == GetMaxChnNum()))
                                {
                                    for (int chn = 0; chn < GetMaxChnNum(); chn++)
                                    {
                                        const rapidjson::Value &schedule = alarmSchedule[chn];
                                        if (schedule.IsArray())
                                        {
                                            for (unsigned int i = 0; i < schedule.Size(); i++)
                                            {
                                                const hl::json::Value &ScheduleListItemObj = schedule[i];
                                                if (ScheduleListItemObj.HasMember("enable") && ScheduleListItemObj["enable"].IsBool())
                                                {
                                                    grp->AlarmSchedule[chn][i]._enable = ScheduleListItemObj["enable"].GetBool();
                                                }

                                                if (ScheduleListItemObj.HasMember("weekday") && ScheduleListItemObj["weekday"].IsArray())
                                                {
                                                    const rapidjson::Value &cfgWeekday = ScheduleListItemObj["weekday"];
                                                    std::string WeekdayList[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
                                                    for (rapidjson::SizeType index = 0; index < cfgWeekday.Size(); index++)
                                                    {
                                                        for (int k = 0; k < 7; k++)
                                                        {
                                                            if (cfgWeekday[index].GetString() == WeekdayList[k])
                                                            {
                                                                SET_BIT_UNINT(&grp->AlarmSchedule[chn][i]._weekday, k);
                                                            }
                                                        }
                                                    }
                                                }
                                                if (ScheduleListItemObj.HasMember("start_time") && ScheduleListItemObj["start_time"].IsInt())
                                                {
                                                    grp->AlarmSchedule[chn][i]._start_time = ScheduleListItemObj["start_time"].GetInt();
                                                }

                                                if (ScheduleListItemObj.HasMember("end_time") && ScheduleListItemObj["end_time"].IsInt())
                                                {
                                                    grp->AlarmSchedule[chn][i]._end_time = ScheduleListItemObj["end_time"].GetInt();
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        } 
                        else 
                        {
                            if (cfg.HasMember("Schedule") && cfg["Schedule"].IsObject())
                            {
                                const rapidjson::Value &alarmSchedule = cfg["Schedule"];
                                if (alarmSchedule.IsObject())
                                {
                                    if (alarmSchedule.HasMember("schedule_data") && alarmSchedule["schedule_data"].IsArray())
                                    {
                                        const rapidjson::Value &ScheduleData = alarmSchedule["schedule_data"];
                                        for (unsigned int i = 0; i < ScheduleData.Size(); i++)
                                        {
                                            const hl::json::Value &ScheduleListItemObj = ScheduleData[i];

                                            if (ScheduleListItemObj.HasMember("enable") && ScheduleListItemObj["enable"].IsBool())
                                            {
                                                grp->AlarmSchedule[0][i]._enable = ScheduleListItemObj["enable"].GetBool();
                                            }

                                            if (ScheduleListItemObj.HasMember("weekday") && ScheduleListItemObj["weekday"].IsArray())
                                            {
                                                const rapidjson::Value &cfgWeekday = ScheduleListItemObj["weekday"];
                                                std::string WeekdayList[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
                                                for (rapidjson::SizeType index = 0; index < cfgWeekday.Size(); index++)
                                                {
                                                    for (int k = 0; k < 7; k++)
                                                    {
                                                        if (cfgWeekday[index].GetString() == WeekdayList[k])
                                                        {
                                                            SET_BIT_UNINT(&grp->AlarmSchedule[0][i]._weekday, k);
                                                        }
                                                    }
                                                }
                                            }
                                            if (ScheduleListItemObj.HasMember("start_time") && ScheduleListItemObj["start_time"].IsInt())
                                            {
                                                grp->AlarmSchedule[0][i]._start_time = ScheduleListItemObj["start_time"].GetInt();
                                            }

                                            if (ScheduleListItemObj.HasMember("end_time") && ScheduleListItemObj["end_time"].IsInt())
                                            {
                                                grp->AlarmSchedule[0][i]._end_time = ScheduleListItemObj["end_time"].GetInt();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (gm.HasMember("EnableChnAlarm"))
            {
                const rapidjson::Value &enChnAlarm = gm["EnableChnAlarm"];
                if (enChnAlarm.IsArray() && (enChnAlarm.Size() > 0))
                {
                    grp->ChnSwitch = enChnAlarm[0].GetUint();
                }
            }

            grps.append(grp);
        }

        return grps;
    }

    SGList<ACSUserInfo> toACS(rapidjson::Value &pla, bool &forcemodifyimage)
    {
        SGList<ACSUserInfo> acs;

        if (!pla.IsArray())
        {
            return acs;
        }

        static uint64_t idCounter = 0;

        for (rapidjson::SizeType i = 0; i < pla.Size(); i++)
        {
            const rapidjson::Value &am = pla[i];

            if (!am.IsObject())
            {
                continue;
            }

            ACSUserInfo ai;

             
            ai.Id = toUInt64(am, "Id", -1);
            toByteArray(am, "UserID", ai.Uuid);
			toByteArray(am, "Name", ai.Name);
            toByteArray(am, "FloorNo", ai.Floor);
            toByteArray(am, "RoomNo", ai.Room);
            ai.Gender = toUInt(am, "Gender", GD_Unknown);
            ai.Role = toUInt(am, "PersonType", ACSUR_MaxRoleCnt);
			if (am.HasMember("CardInfo"))
            {
                const rapidjson::Value &cardInfo = am["CardInfo"];
                if (cardInfo.IsArray() && cardInfo.Size())
                {
                    ai.Cards.reserve(cardInfo.Size());
                    for (rapidjson::SizeType i = 0; i < cardInfo.Size(); i++)
                    {
                        ACSCardInfo card;
						const rapidjson::Value &cardarr = cardInfo[i];
						toByteArray(cardarr, "CardNo", card.CardId);
                        card.Type = toUInt(cardarr, "CardType", ACSCT_CardMax);
                        ai.Cards.append(card);
                    }
                }
            }
            if (am.HasMember("Image"))
            {
                const rapidjson::Value &es = am["Image"];

                if (es.IsString())
                {
                    AiTools::base64Decode(ai.Photo, es.GetString(), es.GetStringLength());
                }
				forcemodifyimage = true;
            }

			int authflag = 0;
			
            authflag = toUInt(am, "AuthFlags", 0x0);
			if(authflag == 0)
			{
				SET_BIT_SHORT(&ai.AuthFlags,ACSAT_Face);
				SET_BIT_SHORT(&ai.AuthFlags,ACSAT_Card);
				SET_BIT_SHORT(&ai.AuthFlags,ACSAT_QRCode);
			}
			else if(authflag == 1)
			{
				SET_BIT_SHORT(&ai.AuthFlags,ACSAT_Card);
			}
			else if(authflag == 2)
			{
				SET_BIT_SHORT(&ai.AuthFlags,ACSAT_Face);
				SET_BIT_SHORT(&ai.AuthFlags,ACSAT_Card);
			}
			else if(authflag == 3)
			{
				SET_BIT_SHORT(&ai.AuthFlags,ACSAT_Face);
			}
			else if(authflag == 4)
			{
				SET_BIT_SHORT(&ai.AuthFlags,ACSAT_QRCode);
			}
			
             

            ai.ValidSdt = toUInt64(am, "ValidSdt", 0);
            ai.ValidEdt = toUInt64(am, "ValidEdt", 0);

            ai.ValidCount = toInt(am, "ValidCount", 0);
            ai.SchedId = toInt(am, "SchedId", -1);
            ai.Notify = toUInt(am, "Notify", 0x0);

            acs.append(ai);
        }

        return acs;
    }

    SGVector<char> toRawData(const SGList<FaceInfo> &faces)
    {
        int count = faces.size();
        quint32 totalSize = sizeof(FACE_INFO_LIST_S) + count * sizeof(FACE_INFO_S);

        for (int i = 0; i < count; i++)
        {
            const FaceInfo &face = faces[i];
            totalSize += face.Name.size() + 1;
            totalSize += face.Country.size() + 1;
            totalSize += face.Nation.size() + 1;
            totalSize += face.NativePos.size() + 1;
            totalSize += face.IdCode.size() + 1;
            totalSize += face.Occupaiton.size() + 1;
            totalSize += face.Phone.size() + 1;
            totalSize += face.Email.size() + 1;
            totalSize += face.Domicile.size() + 1;
            totalSize += face.Remark.size() + 1;
            totalSize += face.EnableChnAlarm.size();
            totalSize += face.Image.size();
            totalSize += face.Feature.size();
        }

        SGVector<char> rawData(totalSize);
        FACE_INFO_LIST_S *pInfoList = (FACE_INFO_LIST_S *)rawData.data();
        pInfoList->TotoalSize = totalSize;
        pInfoList->InfoCount = count;
        char *pData = pInfoList->Data;
        FACE_INFO_S *pInfo = (FACE_INFO_S *)pData;
        char *pBufStart = pData + count * sizeof(FACE_INFO_S);
        char *pBufCurPos = pBufStart;

        for (int i = 0; i < count; i++)
        {
            const FaceInfo &face = faces[i];
            FACE_INFO_S &info = pInfo[i];
            info.Id = face.Id;
            info.GrpId = face.GrpId;
            info.Sex = face.Sex;
            info.Age = face.Age;
            info.ModifyCnt = face.ModifyCnt;
            info.FtVersion = face.FtVersion;
            pBufCurPos = AiTools::convert(face.Name, pBufStart, pBufCurPos, info.Name);
            pBufCurPos = AiTools::convert(face.Country, pBufStart, pBufCurPos, info.Country);
            pBufCurPos = AiTools::convert(face.Nation, pBufStart, pBufCurPos, info.Nation);
            pBufCurPos = AiTools::convert(face.NativePos, pBufStart, pBufCurPos, info.Native);
            pBufCurPos = AiTools::convert(face.IdCode, pBufStart, pBufCurPos, info.IdCode);
            pBufCurPos = AiTools::convert(face.Occupaiton, pBufStart, pBufCurPos, info.Occupaiton);
            pBufCurPos = AiTools::convert(face.Phone, pBufStart, pBufCurPos, info.Phone);
            pBufCurPos = AiTools::convert(face.Email, pBufStart, pBufCurPos, info.Email);
            pBufCurPos = AiTools::convert(face.Domicile, pBufStart, pBufCurPos, info.Domicile);
            pBufCurPos = AiTools::convert(face.Remark, pBufStart, pBufCurPos, info.Remark);
            pBufCurPos = AiTools::convert(face.EnableChnAlarm, pBufStart, pBufCurPos, info.EnableChnAlarm);
            pBufCurPos = AiTools::convert(face.Image, pBufStart, pBufCurPos, info.Image);
            pBufCurPos = AiTools::convert(face.Feature, pBufStart, pBufCurPos, info.Feature);
        }

        return rawData;
    }

    SGVector<char> toRawData(const SGList<ExtraFaceInfo> &faces)
    {
        int count = faces.size();
        quint32 totalSize = sizeof(FACE_INFO_LIST_S) + count * sizeof(EXTRA_FACE_INFO_S);

        for (int i = 0; i < count; i++)
        {
            totalSize += faces[i].Image.size();
            totalSize += faces[i].Feature.size();
        }

        SGVector<char> rawData(totalSize);
        FACE_INFO_LIST_S *pInfoList = (FACE_INFO_LIST_S *)rawData.data();
        pInfoList->TotoalSize = totalSize;
        pInfoList->InfoCount = count;
        char *pData = pInfoList->Data;
        EXTRA_FACE_INFO_S *pInfo = (EXTRA_FACE_INFO_S *)pData;
        char *pBufStart = pData + count * sizeof(EXTRA_FACE_INFO_S);
        char *pBufCurPos = pBufStart;

        for (int i = 0; i < count; i++)
        {
            EXTRA_FACE_INFO_S &info = pInfo[i];
            info.Id = faces[i].Id;
            info.FaceId = faces[i].FaceId;
            info.FtVersion = faces[i].FtVersion;
            pBufCurPos = AiTools::convert(faces[i].Image, pBufStart, pBufCurPos, info.Image);
            pBufCurPos = AiTools::convert(faces[i].Feature, pBufStart, pBufCurPos, info.Feature);
        }

        return rawData;
    }

    SGVector<char> toRawData(const FaceInfo &face)
    {
        quint32 totalSize = sizeof(FACE_INFO_LIST_S) + sizeof(FACE_INFO_S);
        totalSize += face.Name.size() + 1;
        totalSize += face.Country.size() + 1;
        totalSize += face.Nation.size() + 1;
        totalSize += face.NativePos.size() + 1;
        totalSize += face.IdCode.size() + 1;
        totalSize += face.Occupaiton.size() + 1;
        totalSize += face.Phone.size() + 1;
        totalSize += face.Email.size() + 1;
        totalSize += face.Domicile.size() + 1;
        totalSize += face.Remark.size() + 1;
        totalSize += face.EnableChnAlarm.size();
        totalSize += face.Image.size();
        totalSize += face.Feature.size();

        SGVector<char> rawData(totalSize);
        FACE_INFO_LIST_S *pInfoList = (FACE_INFO_LIST_S *)rawData.data();
        pInfoList->TotoalSize = totalSize;
        pInfoList->InfoCount = 1;
        char *pData = pInfoList->Data;
        FACE_INFO_S *pInfo = (FACE_INFO_S *)pData;
        char *pBufStart = pData + sizeof(FACE_INFO_S);
        char *pBufCurPos = pBufStart;

        FACE_INFO_S &info = *pInfo;
        info.Id = face.Id;
        info.GrpId = face.GrpId;
        info.Sex = face.Sex;
        info.Age = face.Age;
        info.ModifyCnt = face.ModifyCnt;
        info.FtVersion = face.FtVersion;
        pBufCurPos = AiTools::convert(face.Name, pBufStart, pBufCurPos, info.Name);
        pBufCurPos = AiTools::convert(face.Country, pBufStart, pBufCurPos, info.Country);
        pBufCurPos = AiTools::convert(face.Nation, pBufStart, pBufCurPos, info.Nation);
        pBufCurPos = AiTools::convert(face.NativePos, pBufStart, pBufCurPos, info.Native);
        pBufCurPos = AiTools::convert(face.IdCode, pBufStart, pBufCurPos, info.IdCode);
        pBufCurPos = AiTools::convert(face.Occupaiton, pBufStart, pBufCurPos, info.Occupaiton);
        pBufCurPos = AiTools::convert(face.Phone, pBufStart, pBufCurPos, info.Phone);
        pBufCurPos = AiTools::convert(face.Email, pBufStart, pBufCurPos, info.Email);
        pBufCurPos = AiTools::convert(face.Domicile, pBufStart, pBufCurPos, info.Domicile);
        pBufCurPos = AiTools::convert(face.Remark, pBufStart, pBufCurPos, info.Remark);
        pBufCurPos = AiTools::convert(face.EnableChnAlarm, pBufStart, pBufCurPos, info.EnableChnAlarm);
        pBufCurPos = AiTools::convert(face.Image, pBufStart, pBufCurPos, info.Image);
        pBufCurPos = AiTools::convert(face.Feature, pBufStart, pBufCurPos, info.Feature);

        return rawData;
    }

    SGVector<char> toRawData(const AlarmFaceInfo &face)
    {
        quint32 totalSize = sizeof(FACE_INFO_LIST_S) + sizeof(ALARM_FACE_INFO_S);
        totalSize += face.Name.size() + 1;
        totalSize += face.Country.size() + 1;
        totalSize += face.Nation.size() + 1;
        totalSize += face.NativePos.size() + 1;
        totalSize += face.IdCode.size() + 1;
        totalSize += face.Occupaiton.size() + 1;
        totalSize += face.Phone.size() + 1;
        totalSize += face.Email.size() + 1;
        totalSize += face.Domicile.size() + 1;
        totalSize += face.Remark.size() + 1;
        totalSize += face.EnableChnAlarm.size();
        totalSize += face.Image.size();
        totalSize += face.SnapFaceImg.size();
        totalSize += face.SnapBodyImg.size();
        totalSize += face.SnapBgImg.size();
        totalSize += face.Feature.size();
        totalSize += face.SnapFeature.size();

        SGVector<char> rawData(totalSize);
        FACE_INFO_LIST_S *pInfoList = (FACE_INFO_LIST_S *)rawData.data();
        pInfoList->TotoalSize = totalSize;
        pInfoList->InfoCount = 1;
        char *pData = pInfoList->Data;
        ALARM_FACE_INFO_S *pInfo = (ALARM_FACE_INFO_S *)pData;
        char *pBufStart = pData + sizeof(ALARM_FACE_INFO_S);
        char *pBufCurPos = pBufStart;

        ALARM_FACE_INFO_S &info = *pInfo;
        info.Id = face.Id;
        info.StartTime = face.StartTime;
        info.EndTime = face.EndTime;
        info.GrpId = face.GrpId;
        info.SnapId = face.SnapId;
        info.AppearCnt = face.AppearCnt;
        info.Gender = face.SnapFaceAttr.Gender;
        info.Age = face.SnapFaceAttr.Age;
        info.Expression = face.SnapFaceAttr.Expression;
        info.Beauty = face.SnapFaceAttr.Beauty;
        info.Race = face.SnapFaceAttr.Race;
        info.GlassType = face.SnapFaceAttr.GlassType;
        info.MouthMask = face.SnapFaceAttr.MouthMask;
        info.SnapChn = face.SnapChn;
        info.SnapScore = face.SnapScore;
        info.Similarity = face.Similarity;
        info.DBFtVersion = face.FtVersion;
        info.SnapFtVersion = face.SnapFtVersion;
        pBufCurPos = AiTools::convert(face.Name, pBufStart, pBufCurPos, info.Name);
        pBufCurPos = AiTools::convert(face.Country, pBufStart, pBufCurPos, info.Country);
        pBufCurPos = AiTools::convert(face.Nation, pBufStart, pBufCurPos, info.Nation);
        pBufCurPos = AiTools::convert(face.NativePos, pBufStart, pBufCurPos, info.Native);
        pBufCurPos = AiTools::convert(face.IdCode, pBufStart, pBufCurPos, info.IdCode);
        pBufCurPos = AiTools::convert(face.Occupaiton, pBufStart, pBufCurPos, info.Occupaiton);
        pBufCurPos = AiTools::convert(face.Phone, pBufStart, pBufCurPos, info.Phone);
        pBufCurPos = AiTools::convert(face.Email, pBufStart, pBufCurPos, info.Email);
        pBufCurPos = AiTools::convert(face.Domicile, pBufStart, pBufCurPos, info.Domicile);
        pBufCurPos = AiTools::convert(face.Remark, pBufStart, pBufCurPos, info.Remark);
        pBufCurPos = AiTools::convert(face.Image, pBufStart, pBufCurPos, info.DBFaceImg);
        pBufCurPos = AiTools::convert(face.SnapFaceImg, pBufStart, pBufCurPos, info.SnapFaceImg);
        pBufCurPos = AiTools::convert(face.SnapBodyImg, pBufStart, pBufCurPos, info.SnapBodyImg);
        pBufCurPos = AiTools::convert(face.SnapBgImg, pBufStart, pBufCurPos, info.SnapBgImg);
        pBufCurPos = AiTools::convert(face.Feature, pBufStart, pBufCurPos, info.DBFaceFeature);
        pBufCurPos = AiTools::convert(face.SnapFeature, pBufStart, pBufCurPos, info.SnapFaceFeature);

        return rawData;
    }

    SGVector<char> toRawData(const ExtraFaceInfo &face)
    {
        quint32 totalSize = sizeof(FACE_INFO_LIST_S) + sizeof(EXTRA_FACE_INFO_S);
        totalSize += face.Image.size();
        totalSize += face.Feature.size();

        SGVector<char> rawData(totalSize);
        FACE_INFO_LIST_S *pInfoList = (FACE_INFO_LIST_S *)rawData.data();
        pInfoList->TotoalSize = totalSize;
        pInfoList->InfoCount = 1;
        char *pData = pInfoList->Data;
        EXTRA_FACE_INFO_S *pInfo = (EXTRA_FACE_INFO_S *)pData;
        char *pBufStart = pData + sizeof(EXTRA_FACE_INFO_S);
        char *pBufCurPos = pBufStart;

        EXTRA_FACE_INFO_S &info = *pInfo;
        info.Id = face.Id;
        info.FaceId = face.FaceId;
        info.FtVersion = face.FtVersion;
        pBufCurPos = AiTools::convert(face.Image, pBufStart, pBufCurPos, info.Image);
        pBufCurPos = AiTools::convert(face.Feature, pBufStart, pBufCurPos, info.Feature);

        return rawData;
    }

    SGVector<char> toRawData(const SnapedObjInfo &obj)
    {
        int dataBytes = obj.ObjImg.size() + obj.BgImg.size();

        dataBytes += sizeof(SNAPED_ITEM_LIST_S) + sizeof(SNAPED_OBJ_INFO_S);
        SGVector<char> msgBuf(dataBytes);
        SNAPED_ITEM_LIST_S *pInfoList = (SNAPED_ITEM_LIST_S *)msgBuf.data();
        pInfoList->Count = 1;
        pInfoList->ResultCnt = 1;
        char *pData = pInfoList->Data;
        SNAPED_OBJ_INFO_S *pInfo = (SNAPED_OBJ_INFO_S *)pData;
        char *pBufStart = pData + sizeof(SNAPED_OBJ_INFO_S);
        char *pBufCurPos = pBufStart;

        SNAPED_OBJ_INFO_S &info = pInfo[0];
        info.Id = 0;
        info.UUId = obj.Id;
        info.Chn = obj.Chn;
        info.StartTime = obj.StartTime;
        info.EndTime = obj.EndTime;
        info.Type = obj.Type;
        info.SnapId = obj.SnapId;
        pBufCurPos = convert(obj.ObjImg, pBufStart, pBufCurPos, info.ObjImg);
        pBufCurPos = convert(obj.BgImg, pBufStart, pBufCurPos, info.BgImg);

        return msgBuf;
    }

    SGList<FaceInfo> toFaceList(FACE_INFO_LIST_S *pInfoList)
    {
        int count = pInfoList->InfoCount;
        char *pData = pInfoList->Data;
        FACE_INFO_S *pInfo = (FACE_INFO_S *)pData;
        char *pBuf = pData + count * sizeof(FACE_INFO_S);

        SGList<FaceInfo> faces;
        for (int i = 0; i < count; i++)
        {
            FaceInfo face;
            const FACE_INFO_S &info = pInfo[i];
            face.Id = info.Id;
            face.GrpId = info.GrpId;
            face.Sex = info.Sex;
            face.Age = info.Age;
            face.ModifyCnt = info.ModifyCnt;
            face.FtVersion = info.FtVersion;
            AiTools::convert(info.Name, pBuf, face.Name);
            AiTools::convert(info.Country, pBuf, face.Country);
            AiTools::convert(info.Nation, pBuf, face.Nation);
            AiTools::convert(info.Native, pBuf, face.NativePos);
            AiTools::convert(info.IdCode, pBuf, face.IdCode);
            AiTools::convert(info.Occupaiton, pBuf, face.Occupaiton);
            AiTools::convert(info.Phone, pBuf, face.Phone);
            AiTools::convert(info.Email, pBuf, face.Email);
            AiTools::convert(info.Domicile, pBuf, face.Domicile);
            AiTools::convert(info.Remark, pBuf, face.Remark);
            AiTools::convert(info.EnableChnAlarm, pBuf, face.EnableChnAlarm);
            AiTools::convert(info.Image, pBuf, face.Image);
            AiTools::convert(info.Feature, pBuf, face.Feature);

            faces.append(face);
        }

        return faces;
    }

    SGList<ExtraFaceInfo> toExtraFaceList(FACE_INFO_LIST_S *pInfoList)
    {
        int count = pInfoList->InfoCount;
        char *pData = pInfoList->Data;
        EXTRA_FACE_INFO_S *pInfo = (EXTRA_FACE_INFO_S *)pData;
        char *pBuf = pData + count * sizeof(EXTRA_FACE_INFO_S);

        SGList<ExtraFaceInfo> faces;

        for (int i = 0; i < count; i++)
        {
            ExtraFaceInfo face;
            const EXTRA_FACE_INFO_S &info = pInfo[i];
            face.Id = info.Id;
            face.FaceId = info.FaceId;
            face.FtVersion = info.FtVersion;
            AiTools::convert(info.Image, pBuf, face.Image);
            AiTools::convert(info.Feature, pBuf, face.Feature);

            faces.append(face);
        }

        return faces;
    }

    SGList<PlateInfo> toPlateList(AI_INFO_LIST_S *pInfoList)
    {
        int count = pInfoList->InfoCount;
        char *pData = pInfoList->Data;
        PLATE_INFO_S *pInfo = (PLATE_INFO_S *)pData;
        char *pBuf = pData + count * sizeof(PLATE_INFO_S);

        SGList<PlateInfo> plates;

        for (int i = 0; i < count; i++)
        {
            PlateInfo plate;
            const PLATE_INFO_S &info = pInfo[i];
            plate.GrpId = info.GrpId;
            plate.PlateColor = info.PlateColor;
            plate.Sex = info.Sex;
            AiTools::convert(info.Id, pBuf, plate.Id);
            AiTools::convert(info.CarBrand, pBuf, plate.CarBrand);
            AiTools::convert(info.CarType, pBuf, plate.CarType);
            AiTools::convert(info.Owner, pBuf, plate.Owner);
            AiTools::convert(info.IdCode, pBuf, plate.IdCode);
            AiTools::convert(info.Occupation, pBuf, plate.Occupation);
            AiTools::convert(info.Phone, pBuf, plate.Phone);
            AiTools::convert(info.Domicile, pBuf, plate.Domicile);
            AiTools::convert(info.Remark, pBuf, plate.Remark);
            AiTools::convert(info.EnableChnAlarm, pBuf, plate.EnableChnAlarm);
            AiTools::convert(info.AudioFiles, pBuf, plate.AudioFiles);
            AiTools::convert(info.AudioChns, pBuf, plate.AudioChns);
            AiTools::convert(info.AudioSchedule, pBuf, plate.AudioSchedule);

            plates.append(plate);
        }

        return plates;
    }

    void time_tToRecTime(time_t secs, record_time_t &recTime)
    {
        SGDateTime dt(SGDateTime::fromTime_t(secs).toUTC());

        SGTime t(dt.time());
        int y, m, d;
        dt.date().getDate(&y, &m, &d);

        recTime.year = y - 2000;
        recTime.month = m;
        recTime.day = d;
        recTime.hour = t.hour();
        recTime.minute = t.minute();
        recTime.second = t.second();
    }

    void msecsToRecTime(RS_U64 msecs, record_time_t &recTime)
    {
        SGDateTime dt(SGDateTime::fromMSecsSinceEpoch(msecs).toUTC());

        SGTime t(dt.time());
        int y, m, d;
        dt.date().getDate(&y, &m, &d);

        recTime.year = y - 2000;
        recTime.month = m;
        recTime.day = d;
        recTime.hour = t.hour();
        recTime.minute = t.minute();
        recTime.second = t.second();
    }

    RS_U64 recTimeToTime_t(const record_time_t &rt)
    {
        return SGDateTime(SGDate(rt.year + 2000, rt.month, rt.day), SGTime(rt.hour, rt.minute, rt.second), SG::UTC).toTime_t();
    }

    RS_U64 dateTimeToTime_t(const DateTime_t &dt)
    {
        return SGDateTime(SGDate(dt.year, dt.month, dt.day), SGTime(dt.hour, dt.minute, dt.second), SG::UTC).toTime_t();
    }

    void time_tToRsTime(time_t secs, DateTime_t &rsTime)
    {
        SGDateTime dt(SGDateTime::fromTime_t(secs).toUTC());
        SGTime t(dt.time());
        int y, m, d;
        dt.date().getDate(&y, &m, &d);

        rsTime.year = y - 2000;
        rsTime.month = m;
        rsTime.day = d;
        rsTime.hour = t.hour();
        rsTime.minute = t.minute();
        rsTime.second = t.second();
    }

    SharedCArray readFile(const std::string &file, quint32 maxBytes)
    {
        SharedCArray buf;
        if (FILE *fp = fopen(file.c_str(), "rb"))
        {
            fseek(fp, 0, SEEK_END);
            size_t fSize = ftell(fp);
            if (fSize <= maxBytes)
            {
                rewind(fp);
                buf.resize(fSize);
                fread(buf.data(), fSize, 1, fp);
            }
            fclose(fp);
        }

        return buf;
    }

    bool aesEncrypt(const void *in, const char *key, void *out, int len)
    {
        if (!in || !key || !out)
        {
            return false;
        }

        unsigned char iv[AES_BLOCK_SIZE];

        for (int i = 0; i < AES_BLOCK_SIZE; i++)
        {
            iv[i] = 0;
        }

        AES_KEY aes;

        if (AES_set_encrypt_key((const uchar *)key, 128, &aes) < 0)
        {
            return false;
        }

        AES_cbc_encrypt((const uchar *)in, (uchar *)out, len, &aes, iv, AES_ENCRYPT);

        return true;
    }

    int aesDecrypt(const void *in, const char *key, void *out, int len)
    {
        if (!in || !key || !out)
        {
            return false;
        }

        unsigned char iv[AES_BLOCK_SIZE];

        for (int i = 0; i < AES_BLOCK_SIZE; i++)
        {
            iv[i] = 0;
        }

        AES_KEY aes;

        if (AES_set_decrypt_key((const uchar *)key, 128, &aes) < 0)
        {
            return false;
        }

        AES_cbc_encrypt((const uchar *)in, (uchar *)out, len, &aes, iv, AES_DECRYPT);

        return true;
    }

    SGByteArray md5Of(const SharedCArray &dat)
    {
        if (dat.isEmpty())
        {
            return SGByteArray();
        }

        hl::crypto::MD5 ct;
        ct.update(dat.constData(), dat.size());
        ct.finalize();
        SGString s(ct.hexdigest().c_str());

        return s.toUpper().toUtf8();
    }

    MD5Calc::MD5Calc() : d(NULL) {}

    MD5Calc::~MD5Calc()
    {
        _release();
    }

    void MD5Calc::_init()
    {
        if (d)
        {
            return;
        }

        d = new hl::crypto::MD5;
    }

    void MD5Calc::addData(const void *dat, quint32 len)
    {
        if (!d)
        {
            _init();
        }

        hl::crypto::MD5 *ct = static_cast<hl::crypto::MD5 *>(d);
        ct->update((const char *)dat, len);
    }

    SGByteArray MD5Calc::finish()
    {
        hl::crypto::MD5 *ct = static_cast<hl::crypto::MD5 *>(d);
        ct->finalize();
        SGString s(ct->hexdigest().c_str());
        _release();

        return s.toUpper().toUtf8();
    }

    void MD5Calc::_release()
    {
        if (!d)
        {
            return;
        }

        hl::crypto::MD5 *ct = static_cast<hl::crypto::MD5 *>(d);
        delete ct;
        d = NULL;
    }

    SGByteArray md5OfFile(const char *fName)
    {
        if (!fName)
        {
            return SGByteArray();
        }

        SGByteArray fmd5;
        FILE *fp = fopen(fName, "rb");

        if (fp)
        {
            fmd5 = md5OfFile(fp);
            fclose(fp);
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
        }
        return fmd5;
    }

    SGByteArray md5OfFile(FILE *fp)
    {
        qint32 fpos = ftell(fp);

        if (fpos != 0)
        {
            rewind(fp);
        }

        AiTools::MD5Calc md5Calc;
        std::vector<char> buf(512 * 1024);
        quint32 rpos = 0;
        while (1)
        {
            quint32 rbytes = fread(buf.data(), 1, buf.size(), fp);

            if (rbytes == 0)
            {
                break;
            }

            rpos += rbytes;
            md5Calc.addData(buf.data(), rbytes);
        }

        fseek(fp, fpos, SEEK_SET);

        return md5Calc.finish();
    }

#ifdef _SUPPORT_INT_V3_
    SharedCArray featureOfImage(const SharedCArray imgData)
    {
        std::vector<float> vFeature = SdkCp::GetFaceFeature(imgData.constData(), imgData.size());
        if (vFeature.empty())
        {
            CDEBUG(DBG_COLOR_RED, "vFeature is empty");
            return {};
        }

        SharedCArray data(sizeof(float) * vFeature.size());
        rs_memcpy_s(data.data(), data.size(), vFeature.data(), sizeof(float) * vFeature.size());
        return data;
    }

    bool compareFace(const SharedCArray &sft, const SGVector<AIShortFeature> &shortFts,
                     const SGVector<uint64_t> &ids, const SGVector<uchar> &sftValidStates,
                     SGVector<MCS_SEARCH_RESULT_S> &result, uint32_t topK)
    {
        if (shortFts.isEmpty())
            return true;

        if (shortFts.size() != ids.size()) {
            CDEBUG(DBG_COLOR_RED, "shortFts.size() != ids.size()!\n");
            return false;
        }

        size_t ftCount = shortFts.size();

        if (topK == 0) {
            topK = shortFts.size() * 0.002;
            topK = topK < 5 ? (std::min(shortFts.size(), 5)) : topK;
        }

        if (topK > ftCount)
            topK = ftCount;

        result.reserve(topK);

        float minConfidence = 0;
        for (size_t fi = 0; fi < ftCount; fi++) {
            if (!sftValidStates[fi])
                continue;

            const AIShortFeature &dsft = shortFts[fi];
            uint32_t rc = compareShortFeature(sft.constData(), sft.size(), dsft.buf, dsft.size());
            if ((uint)result.size() < topK) {
                MCS_SEARCH_RESULT_S sr;
                sr.uiPrivateVar = ids[fi];
                sr.ftConfidence = rc;
                result.append(sr);
            } else {
                if (rc <= minConfidence)
                    continue;

                int writePos = -1;
                int minRc = 512;
                for (int i = 0; i < result.size(); i++) {
                    const MCS_SEARCH_RESULT_S &sr = result[i];
                    if (rc <= sr.ftConfidence)
                        continue;

                    if (writePos < 0 || int(sr.ftConfidence) < minRc) {
                        minRc = sr.ftConfidence;
                        writePos = i;
                    }
                }

                if (writePos >= 0) {
                    MCS_SEARCH_RESULT_S &sr = result[writePos];
                    sr.uiPrivateVar = ids[fi];
                    sr.ftConfidence = rc;

                    minConfidence = -1;
                    for (int i = 0; i < result.size(); i++) {
                        const MCS_SEARCH_RESULT_S &sr = result[i];
                        if (minConfidence < 0 || sr.ftConfidence < minConfidence)
                            minConfidence = sr.ftConfidence;
                    }
                }
            }
        }

        return true;
    }
#endif

    float featureCompare(const char *feat1, int len1, const char *feat2, int len2)
    {
        if(!feat1 || !feat2)
            return -1.0;

        if (len1 != len2 || len1 <= 0)
            return -1.0;

        float *pF1 = (float *)feat1;
        float *pF2 = (float *)feat2;
        int floatCnt = len1 / sizeof(float);

        float fComPara = 0;
        for (int i = 0; i < floatCnt; i++)
            fComPara += pF1[i] * pF2[i];

        if (fComPara >= 0.8)
            fComPara = 1;
        else if (fComPara >= 0.45)
            fComPara = fComPara + 0.2;
        else if (fComPara >= 0.3)
            fComPara = 7 * fComPara / 3 - 0.4;
        else if (fComPara < 0)
            fComPara = 0;

        return fComPara * 100;
    }

    float matching(const SharedCArray &f1, const SharedCArray &f2)
    {
        const int &ftVerBytes = sizeof(uint32_t);
        int ft1Bytes = f1.size() - ftVerBytes;
        int ft2Bytes = f2.size() - ftVerBytes;

        if (ft1Bytes != ft2Bytes || ft1Bytes == 0)
            return 0;

        return featureCompare(f1.data() + ftVerBytes, ft1Bytes,
                              f2.data() + ftVerBytes, ft2Bytes);
    }

    int editDistanceOf(const SGString &rs, const SGString &cs, std::vector<int> &cache)
    {
        if (rs.isEmpty() || cs.isEmpty())
            return 255;
            
        int rowCnt = rs.size() + 1;
        int colCnt = cs.size() + 1;

        uint matSz = rowCnt * colCnt;

        if (cache.size() < matSz)
        {
            cache.resize(matSz);
        }

        int *d = cache.data();

        for (int r = 0; r < rowCnt; r++)
        {
            d[r * colCnt] = r;
        }

        for (int c = 0; c < colCnt; c++)
        {
            d[c] = c;
        }

        for (int r = 1; r < rowCnt; r++)
        {
            for (int c = 1; c < colCnt; c++)
            {
                int cost = rs.unicode()[r - 1] == cs.unicode()[c - 1] ? 0 : 1; 
                int replace = d[(r - 1) * colCnt + c - 1] + cost;              
                int insert = d[r * colCnt + c - 1] + 1;                        
                int del = d[(r - 1) * colCnt + c] + 1;                         
                d[r * colCnt + c] = sgMin(sgMin(insert, del), replace);        
            }
        }

        return d[(rowCnt - 1) * colCnt + colCnt - 1];
    }

    int toAuthFlags(unsigned short AuthFlags)
    {
		uint16_t face = 0;
		uint16_t card = 0;
		uint16_t qrcode = 0;
		face = CHK_BIT_SHORT(&AuthFlags,ACSAT_Face);
		card = CHK_BIT_SHORT(&AuthFlags,ACSAT_Card);
		qrcode = CHK_BIT_SHORT(&AuthFlags,ACSAT_QRCode);
		if(face && card && qrcode)
		{
			return 0;
		}
		else if(!face && card && !qrcode)
		{
			return 1;
		}
		else if(face && card && !qrcode)
		{
			return 2;
		}
		else if(face && !card && !qrcode)
		{
			return 3;
		}
		else if(!face && !card && qrcode)
		{
			return 4;
		}
		return 0;
	}

}
