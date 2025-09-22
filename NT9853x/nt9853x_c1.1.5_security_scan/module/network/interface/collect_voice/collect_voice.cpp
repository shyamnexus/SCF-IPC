#if defined(_SUPPORT_COLLECTVOICE_)

#include "collect_voice.h"
#include "cmder.h"
#include "RSFrame.h"
using namespace std;

Collect_voice::Collect_voice()
{
    rs_memset_s(m_filename, sizeof(m_filename), 0, sizeof(m_filename));
    m_State = false;
    m_HasReader = false;
}

Collect_voice::~Collect_voice()
{
    StopCollect();
}

static void *startCollectThread(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"startCollect", 0, 0, 0);
    time_t StartTime = 0;

    while (1)
    {
        if (StartTime == 0)
        {
            StartTime = time(NULL);
            Collect_voice::Instance()->CreateCollect();
        }

        if ((int)(time(NULL) - StartTime) >= 60)
        {
            Collect_voice::Instance()->StopCollect();
            break;
        }
        sleep(1);
    }

    return NULL;
}

int Collect_voice::StartCollect()
{
    if (CreateDetachedThread(startCollectThread, (void *)(0)) < 0)
    {
        DEBUG("startCollect create thread failed!\n");
    }
    return 0;
}

int Collect_voice::creatreader()
{
    std::string tReaderName = "VoiceReader";

    doc.AddMember("type", "av", doc.GetAllocator());

    rapidjson::Value object_node_id(rapidjson::kObjectType);
    object_node_id.AddMember("channel", 0, doc.GetAllocator());
    object_node_id.AddMember("type", 1, doc.GetAllocator());
    doc.AddMember("id", object_node_id, doc.GetAllocator());

    rapidjson::Value object_node_info(rapidjson::kObjectType);
    hl::json::Value nameVal(tReaderName.c_str(), doc.GetAllocator());
    object_node_info.AddMember("reader", tReaderName, doc.GetAllocator());
    object_node_info.AddMember("before_time", 0, doc.GetAllocator());
    doc.AddMember("info", object_node_info, doc.GetAllocator());

    m_HasReader = true;

    _mViReader.start(doc);

    return 0;
}

int Collect_voice::CreateCollect()
{
    if (!m_HasReader)
    {
        if (creatreader())
        {
            CDEBUG(DBG_COLOR_RED, "COLLECT_VOICE", "StartCollect Creat reader failed");
            return -1;
        }
    }
    m_State = true;

    char cdcmd[128] = {0};
    rs_sprintf_s(cdcmd, sizeof(cdcmd), "rm -rf %s*", CVOICE_PATH);
    Cmder::system(cdcmd);

    _mViReader.read(std::bind(&Collect_voice::readViDataCb, this, std::placeholders::_1));

    return 0;
}

int Collect_voice::StopCollect()
{
    if (access(CVOICE_PATH, F_OK) != -1)
    {
        char cdcmd[128] = {0};
        rs_sprintf_s(cdcmd, sizeof(cdcmd), "chmod 0777 %s*", CVOICE_PATH);
        Cmder::system(cdcmd);
        m_State = false;
    }
    return 0;
}

void Collect_voice::readViDataCb(const rs_buffer::weak_buffer &wb)
{
    rs_buffer::shared_buffer sb = wb;

    if (sb.data())
    {
        RSFrameHead *pHd = (RSFrameHead *)sb.data();
        if (pHd->FrameType == RSAFrame)
        {
            _wbuf = wb;
            _isSucc = 1;

            Writefile(wb);
        }
    }

    if (m_State)
    {
        _mViReader.read(std::bind(&Collect_voice::readViDataCb, this, std::placeholders::_1));
    }
}

int Collect_voice::Writefile(const rs_buffer::weak_buffer &wb)
{
    unsigned char *ptbuf = NULL;
    ofstream outfile;

	rs_buffer::shared_buffer sb = wb;
	ptbuf = (unsigned char*)sb.data();
	#if !defined (__PLATFORM_MTK_SSC379G__)
	ptbuf += sizeof(RSFrameHead)+4;
	#else
	ptbuf += sizeof(RSFrameHead); 
	#endif
	
	outfile.open(CVOICE_PATH, ios::out | ios::app );

	//outfile.write((const char *)ptbuf, sb.size());
	#if !defined (__PLATFORM_MTK_SSC379G__)
	outfile.write((const char *)ptbuf, sb.size() - sizeof(RSFrameHead) - 4);
	#else
	outfile.write((const char *)ptbuf, sb.size() - sizeof(RSFrameHead));
	#endif
	outfile.close();
    return 0;
}


RS_S32 Collect_voice::read_file(const char *path, char *data, unsigned int dataLen)
{
    if (NULL == path || NULL == data || dataLen < 0)
    {
        CDEBUG(DBG_COLOR_RED, "*---[path error]---*");
        return -1;
    }

    FILE *s32FileFd;
    if (((s32FileFd = fopen(path, "rb")) != NULL))
    {
        fseek(s32FileFd, 0L, SEEK_END);
        int filesize = ftell(s32FileFd);
        fseek(s32FileFd, 0L, SEEK_SET);
        int readNul = fread(data, filesize, 1, s32FileFd);
        if (readNul >= 0)
        {
            fclose(s32FileFd);
            return filesize;
        }
        fclose(s32FileFd);
    }
    return -1;
}

#endif
