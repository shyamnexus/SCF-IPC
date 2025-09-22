#include <boost/enable_shared_from_this.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/make_shared.hpp>
#include <boost/bind.hpp>

#include <hl/version_check/boost_impl.h>
#include <hl/version_check/rapidjson_impl.h>
#include <rs_buffer_impl.h>
#include <rs_buffer.h>
#include "rtmp_push_impl.h"


class write_demo : public boost::enable_shared_from_this<write_demo>
{
private:
    std::string _id;
    boost::asio::io_service &ios;
    boost::asio::steady_timer _timer;
    rs_buffer::sync_write _sw;
    FILE *_file;
    unsigned char *_data;
    int a{};



    boost::chrono::steady_clock::time_point _tp;

    bool _dead;

    void close()
    {
        _dead = true;
        _timer.cancel();
    }

public:
    int a_time{};
    int a_one{};
    std::vector<std::vector<char>> _aframe_que;
    int iiii = 0;

    write_demo(const hl::json::document& doc, boost::asio::io_service& ioss, const std::string& id) : _id(id), ios(ioss), _timer(ioss)
    {
        _file = NULL;
        _data = NULL;
        _dead = false;
        _sw.start(doc);
        _tp = boost::chrono::steady_clock::now();
    }

    void go()
    {
        RTP_buf_init();
        RTP_buf_read();
    }

    /*void start_time(int t = 33)
    {
        _timer.expires_from_now(boost::chrono::milliseconds(t));
        _timer.async_wait(boost::bind(&write_demo::RTP_buf_read, shared_from_this()));
    }*/

    void time()
    {
        a_time++;
    }

    void RTP_buf_init()
    {
        if (_file)
            fclose(_file);
     // _file = fopen("F:/rs_buffer/testaudio.264", "rb");
     _file = fopen("F:/rs_buffer/h264+_g711a.rf", "rb");
      // _file = fopen("F:/rs_buffer/h264_g711u.rf", "rb");
     // _file = fopen("F:/rs_buffer/CH08-20230110-192828-193254.rf", "rb");
        //_file = fopen("F:/rs_buffer/IP_CH01-20230206-030911-031111.rf", "rb");
        // _file = fopen("F:/rs_buffer/h264__g711a.rf", "rb");

        if (!_file)
        {
            printf("openfile error:%s\n", strerror(errno));
            return;
        }

        if (!_data)
            _data = (unsigned char*)malloc(3 * 1024 * 1024);
        if (!_data)
        {
            printf("malloc error:%s\n", strerror(errno));
            fclose(_file);
            return;
        }

        memset(_data, 0, 3 * 1024 * 1024);

        fseek(_file, 56, SEEK_SET);
    }




    void restart()
    {
        go();
    }

    void RTP_buf_read()
    {
        if (_dead)
            return;


        unsigned int readNum = 0;
        RSFrameHead frameHead;

        memset(&frameHead, 0, sizeof(RSFrameHead));
        readNum = fread(&frameHead, 1, sizeof(RSFrameHead), _file);
        if (readNum != sizeof(RSFrameHead))
        {
            printf("---Read frame head error!, readnum = %u, sizeof(RSFrameHead) = %lu\n", readNum, sizeof(RSFrameHead));
            //restart();
            return;
        }

        if (frameHead.FrameTag != RSFrameTag)
        {
            printf("***********************************************************\n\n\n\n\n\n\n\n");
            printf("<%s>:(%d), get frame faile, continue!!!!!\n", __FUNCTION__, __LINE__);

            //restart();
            return;
        }

        memcpy(_data, &frameHead, sizeof(frameHead));

        int frameDataSize = ((frameHead.FrameSize + 7)&(~7));
        readNum = fread(_data + sizeof(frameHead), 1, frameDataSize, _file);
        if (readNum != frameDataSize)
        {
            printf("Frame data has some problem!\n");
            //restart();
            return;
        }

        RSFrameHead *rrr = (RSFrameHead *)_data;
        //if (rrr->FrameType != 'A')
        if (rrr->FrameType != 'I' && rrr->FrameType != 'P' && rrr->FrameType != 'V'&& rrr->FrameType != 'A')
        {
            RTP_buf_read();
            return;
        }

        /*if (rrr->FrameType == 'I' || rrr->FrameType == 'P' || rrr->FrameType == 'V')
        {
            printf("Height %d Width %d FrameRate %d\n", rrr->VideoHead.Height, rrr->VideoHead.Width, rrr->VideoHead.FrameRate);
        }*/

        //if (rrr->FrameType != 'A')
        //printf("--%llu\n", rrr->Pts);

        //rrr->Time = (unsigned long long)(boost::chrono::steady_clock::now().time_since_epoch().count() / 1000);

        std::vector<hl::buffer_view> bv;
        
        bv.emplace_back(hl::buffer_view(_data, sizeof(frameHead)));
        bv.emplace_back(hl::buffer_view(_data + sizeof(frameHead), frameHead.FrameSize));
        _sw.write(bv.data(), 2);

        if (_file == NULL)
        {
            return;
        }
        if (rrr->FrameType != 'A')
        {
            _timer.expires_from_now(boost::chrono::milliseconds(33));
            _timer.async_wait(boost::bind(&write_demo::RTP_buf_read, shared_from_this()));
        }
        else
        {
            RTP_buf_read();
            /*ios.post(boost::bind(&write_demo::RTP_buf_read, shared_from_this()));
            iiii++;
            if (iiii >= 100 && iiii < 120)
            {
                std::vector<char> bbb;
                bbb.insert(bbb.end(), _data, _data + sizeof(frameHead) + frameHead.FrameSize);
                _aframe_que.emplace_back(bbb);
                return;
            }

            if (iiii == 150)
            {
                for (auto& it : _aframe_que)
                {
                    bv.emplace_back(hl::buffer_view(it.data(), it.size()));
                    _sw.write(bv.data(), 1);
                }
            }*/
        }

        //bv.emplace_back(hl::buffer_view(_data, sizeof(frameHead)));
        //bv.emplace_back(hl::buffer_view(_data + sizeof(frameHead), frameHead.FrameSize));
        //_sw.write(bv.data(), 2);
    }
};

void test_write(const hl::json::document& doc, boost::asio::io_service& ios, const std::string& id)
{
    ios.post(boost::bind(&write_demo::go, boost::make_shared<write_demo>(doc, boost::ref(ios), id)));
}

struct _write_buffer_pthread1;
typedef ho::net_service2<_write_buffer_pthread1> write_service1;

static void write1()
{
    hl::json::document doc;
    doc.AddMember("type", "av", doc.GetAllocator());
    rapidjson::Value object_node(rapidjson::kObjectType);
    object_node.AddMember("channel", 0, doc.GetAllocator());
    object_node.AddMember("type", 0, doc.GetAllocator());
    doc.AddMember("id", object_node, doc.GetAllocator());
    test_write(doc, write_service1::get_io_service(), "1");
}

struct _write_buffer_pthread1;
typedef ho::net_service2<_write_buffer_pthread1> write_service2;

static void write2()
{
    hl::json::document doc;
    doc.AddMember("type", "av", doc.GetAllocator());
    rapidjson::Value object_node(rapidjson::kObjectType);
    object_node.AddMember("channel", 1, doc.GetAllocator());
    object_node.AddMember("type", 0, doc.GetAllocator());
    doc.AddMember("id", object_node, doc.GetAllocator());
    test_write(doc, write_service2::get_io_service(), "2");
}

#include <boost/asio/impl/src.hpp>

void aa(int vv)
{
    printf("%d", vv);
}

int main()
{
    rs_buffer::init(1000 * 1024 * 1024);
    write1();
    write2();
    std::string url_1 = "rtmp://x.rtmp.youtube.com/live2/c317-myb7-02y1-rj4e-8vgx"; 
    std::string url_2 = "rtmp://a.rtmp.youtube.com/live2/221";
    std::string url_5 = "rtmp://172.18.1.240:1935/live/221";
    std::string url_3 = "rtmp://172.16.8.146:8899/live/huyalive";
    std::string url_4 = "rtmp://172.20.48.31:3519/live/200911821?sign=DAuqn2KVg";

    rtmp::start_conduct(0, 0, url_5,true, aa);
    //rtmp::start_conduct(1, 0, url_2, true, aa);
    /*Sleep(1000);
    rtmp::stop_conduct(0, 0);*/
    while (1)
        ;

    

}

