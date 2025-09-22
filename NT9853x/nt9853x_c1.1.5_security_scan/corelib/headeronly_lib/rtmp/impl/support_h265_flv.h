#pragma once

#include <hl/json.h>
#include <hl/mutex.h>

#include <boost/enable_shared_from_this.hpp>
#include <boost/asio/io_service.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <boost/optional.hpp>

#include <functional>

#include <rs_buffer.h>
#include <hl/net_driver.h>
#include <rs_common/RSFrame.h>

#ifdef __linux__
#include <rs_common/net_interface.h>
#include <pthread.h>
#endif


#define RTMP_PRINT(x, m, ...) printf("\033[0;31m[%s][%s] <%d>:" x"\033[0;39m\n",  m, __func__, __LINE__ , ##__VA_ARGS__)

#define RTMP_FLV_PRINT(x, ...) RTMP_PRINT(x, "RTMP_FLV", ##__VA_ARGS__)

namespace rtmp
{
    typedef enum _RTMP_ERR_CODE
    {
        RTMP_ERR_OK = 1,
        RTMP_ERR_RECONNECT,
        RTMP_ERR_AUDIOAND_VIDEO_TYPE,
        RTMP_ERR_URL,
        RTMP_ERR_REACH_SERVER,
        RTMP_ERR_CHANGE_RESOLUTION,
    } _RTMP_ERR_CODE;

    class frame_short
    {
        int _frist_v{};
        int _frist_a{};

        unsigned long long _last_v_frame_pts{};
        unsigned long long _last_a_frame_pts{};
        unsigned long long _v{};
        unsigned long long _a{};

    public:
        std::vector<char> get(const rs_buffer::shared_buffer& sb)
        {
            RSFrameHead* now = (RSFrameHead*)sb.data();
            unsigned char* p = (unsigned char*)sb.data();
            std::vector<char> _VA;
            _VA.insert(_VA.end(), p, p + sizeof(RSFrameHead) + now->FrameSize);
            RSFrameHead* va_begin = (RSFrameHead*)_VA.data();

            if (now->FrameType == 'A')
            {
                int _hisi_head_size = 0;
                unsigned short* audio_pack = (unsigned short*)(now + 1);
                if (audio_pack[0] == 0x0100 && audio_pack[1] == (now->AudioHead.PackLen - 4) >> 1)
                    _hisi_head_size = 4;

                unsigned long long _calculate_a_Pts = (now->FrameSize - _hisi_head_size) * 8 * 1000 * 2 / (now->AudioHead.SampleRate * (int)now->AudioHead.BitsPerSample * (int)now->AudioHead.Channels);
                if (now->Pts <= _last_a_frame_pts || now->Pts - _last_a_frame_pts >= 2 * _calculate_a_Pts || _frist_a == 0)
                {
                    _frist_a = 1;
                    va_begin->Pts = _calculate_a_Pts;
                }
                else
                {
                    va_begin->Pts = (now->Pts - _last_a_frame_pts + _a) / 1000;
                    _a = (now->Pts - _last_a_frame_pts + _a) % 1000;
                }
                _last_a_frame_pts = now->Pts;
            }
            else
            {
                if (_frist_v == 0)
                {
                    _last_v_frame_pts = now->Pts;
                    va_begin->Pts = 0;
                    _frist_v = 1;
                    return _VA;
                }
                unsigned long long _calculate_v_Pts = 1000 / now->VideoHead.FrameRate;
                if (now->Pts <= _last_v_frame_pts || now->Pts - _last_v_frame_pts >= 2 * _calculate_v_Pts)
                {
                    va_begin->Pts = _calculate_v_Pts;
                }
                else
                {
                    va_begin->Pts = (now->Pts - _last_v_frame_pts + _v) / 1000;
                    _v = (now->Pts - _last_v_frame_pts + _v) % 1000;
                }

                _last_v_frame_pts = now->Pts;
            }
            return _VA;
        }
    };

    class read_frame : public boost::enable_shared_from_this<read_frame>
    {
    private:
        boost::asio::io_service& _ios;
        rs_buffer::asyn_read _ar;
        frame_short _frame_short;
        bool _dead;
        int _video_number{};
        int _audio_number{};
        int _pts{};
        int _remainder_v{};
        int _remaining_pts{};
        char _a_type{};
        bool _has_audio{};
        int _error_a{};
        int _error_v{};
        unsigned short _frist_height{};
        unsigned short _frist_width{};
        std::function<void(int)> _number_callback;
        std::function<void(const std::vector<char>&, const std::vector<char>&, bool)>  _callback_data;

        void go_internal()
        {
            _ar.read(std::bind(&read_frame::read_callback, shared_from_this(), std::placeholders::_1));
        }


        void read_callback(const rs_buffer::weak_buffer& wb)
        {
            _ios.post(std::bind(&read_frame::read_callback_internal, shared_from_this(), wb));
        }

        void read_callback_internal(const rs_buffer::weak_buffer& wb)
        {
            if (_dead)
                return;


            rs_buffer::shared_buffer rmp = wb;


            if (rmp.data() == NULL)
            {
                RTMP_FLV_PRINT("rmp.data == NULL");
                go_internal();
                return;
            }
            RSFrameHead* now_type = (RSFrameHead*)rmp.data();

            if (now_type->FrameType != 'P' && now_type->FrameType != 'I' && now_type->FrameType != 'V' && now_type->FrameType != 'A')
            {
                go_internal();
                return;
            }

            if (!_has_audio)
            {
                if (now_type->FrameType == 'A')
                {
                    go_internal();
                    return;
                }
            }

            if (now_type->FrameType == 'A')
            {
                if (now_type->EncodeType != 0x01 && now_type->EncodeType != 0x02)
                {
                    _error_a++;
                    if (_error_a == 100)
                    {
                        RTMP_FLV_PRINT("Audio type = %d,Audio type cannot be rtmp streaming", now_type->EncodeType);
                        close_internal();
                        return;
                    }
                    else
                    {
                        go_internal();
                        return;
                    }
                }
            }
            else if(now_type->FrameType == 'I' || now_type->FrameType == 'P' || now_type->FrameType == 'V')
            {
                if (now_type->EncodeType != 0x01 && now_type->EncodeType != 0x02 && now_type->EncodeType != 0x09 && now_type->EncodeType != 0x07 && now_type->EncodeType != 0x08 && now_type->EncodeType != 0x0a)
                {
                    _error_v++;
                    if (_error_v == 100)
                    {
                        RTMP_FLV_PRINT("Video type = %d,Video type cannot be rtmp streaming", now_type->EncodeType);
                        close_internal();
                        return;
                    }
                    else
                    {
                        go_internal();
                        return;
                    }
                }
            }


            if (_has_audio)
            {
                auto sb = _frame_short.get(rmp);
                if (sb.size() == 0)
                {
                    go_internal();
                    return;
                }
                handle(sb);
            }
            else
            {
                unsigned char* p = (unsigned char*)rmp.data();
                std::vector<char> _no_audio;
                _no_audio.insert(_no_audio.end(), p, p + sizeof(RSFrameHead) + now_type->FrameSize);
                handle(_no_audio);
            }
        }

        void handle(const std::vector<char>& sb)
        {
            if (_dead)
                return;
            unsigned char* p = (unsigned char*)sb.data();
            RSFrameHead* rh = (RSFrameHead*)p;

            if (_has_audio)
            {
                _pts = rh->Pts;
            }
            else
            {
                if (rh->FrameType == 'I' || rh->FrameType == 'P' || rh->FrameType == 'V')
                {
                    _pts = (1000 + _remainder_v) / rh->VideoHead.FrameRate;
                    _remainder_v = (1000 + _remainder_v) % rh->VideoHead.FrameRate;
                    record_audio_pts(_pts);
                }
            }

            /*if (rh->FrameType == 'I')
            {
                RTMP_FLV_PRINT("FrameNo = %u, FrameType = %c, pts_difference = %d", rh->FrameNo,rh->FrameType,_pts);
            }*/

            std::vector<char> buf_head;
            std::vector<char> buf_body;

            int vps_size = 0;
            int vps_coordinate = 0;
            int pps_size = 0;
            int pps_coordinate = 0;
            int sps_size = 0;
            int sps_coordinate = 0;
            int I_size = 0;
            int I_coordinate = 0;
            int P_size = 0;
            int P_coordinate = 0;
            int A_size = 0;
            int A_coordinate = 0;
            int frame_begin = 0;
            int type_frame = 0;
            unsigned int frame_in = 0;

            if (rh->FrameType == 'I' || rh->FrameType == 'P' || rh->FrameType == 'V')
            {
                if (rh->EncodeType == 0x01 || rh->EncodeType == 0x02 || rh->EncodeType == 0x09)
                {
                    while ((frame_in + 4) <= rh->FrameSize)
                    {
                        if ((*(p + sizeof(RSFrameHead) + frame_in) == 0x00) && (*(p + sizeof(RSFrameHead) + frame_in + 1) == 0x00) && (*(p + sizeof(RSFrameHead) + frame_in + 2) == 0x00) && (*(p + sizeof(RSFrameHead) + frame_in + 3) == 0x01))
                        {
                            if (frame_begin != 0)
                            {
                                if (type_frame == 7)
                                {
                                    sps_size = frame_in - frame_begin;
                                    sps_coordinate = frame_begin;
                                    type_frame = (*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x1F;
                                }
                                else if (type_frame == 8)
                                {
                                    pps_size = frame_in - frame_begin;
                                    pps_coordinate = frame_begin;
                                    type_frame = (*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x1F;
                                }
                                else if (type_frame == 5)
                                {
                                    I_size = frame_in - frame_begin;
                                    I_coordinate = frame_begin;
                                    type_frame = (*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x1F;
                                }
                                else if (type_frame == 1)
                                {
                                    P_size = frame_in - frame_begin;
                                    P_coordinate = frame_begin;
                                    type_frame = (*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x1F;
                                }
                                else
                                {
                                    type_frame = (*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x1F;
                                }
                                frame_begin += (frame_in - frame_begin + 4);
                            }
                            else
                            {
                                type_frame = (*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x1F;
                                frame_begin = frame_in + 4;
                            }
                        }
                        frame_in++;
                    }

                    if (type_frame == 7)
                    {
                        sps_size = rh->FrameSize - frame_begin;
                        sps_coordinate = frame_begin;
                    }
                    else if (type_frame == 8)
                    {
                        pps_size = rh->FrameSize - frame_begin;
                        pps_coordinate = frame_begin;
                    }
                    else if (type_frame == 5)
                    {
                        I_size = rh->FrameSize - frame_begin;
                        I_coordinate = frame_begin;
                    }
                    else if (type_frame == 1)
                    {
                        P_size = rh->FrameSize - frame_begin;
                        P_coordinate = frame_begin;
                    }
                }
                else
                {
                    while ((frame_in + 4) <= rh->FrameSize)
                    {
                        if ((*(p + sizeof(RSFrameHead) + frame_in) == 0x00) && (*(p + sizeof(RSFrameHead) + frame_in + 1) == 0x00) && (*(p + sizeof(RSFrameHead) + frame_in + 2) == 0x00) && (*(p + sizeof(RSFrameHead) + frame_in + 3) == 0x01))
                        {
                            if (frame_begin != 0)
                            {
                                if (type_frame == 32)
                                {
                                    vps_size = frame_in - frame_begin;
                                    vps_coordinate = frame_begin;
                                    type_frame = ((*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x7E) >> 1;
                                }
                                else if (type_frame == 33)
                                {
                                    sps_size = frame_in - frame_begin;
                                    sps_coordinate = frame_begin;
                                    type_frame = ((*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x7E) >> 1;
                                }
                                else if (type_frame == 34)
                                {
                                    pps_size = frame_in - frame_begin;
                                    pps_coordinate = frame_begin;
                                    type_frame = ((*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x7E) >> 1;
                                }
                                else if (type_frame == 19)
                                {
                                    I_size = frame_in - frame_begin;
                                    I_coordinate = frame_begin;
                                    type_frame = ((*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x7E) >> 1;
                                }
                                else if (type_frame == 1)
                                {
                                    P_size = frame_in - frame_begin;
                                    P_coordinate = frame_begin;
                                    type_frame = ((*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x7E) >> 1;
                                }
                                else
                                {
                                    type_frame = ((*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x7E) >> 1;
                                }
                                frame_begin += (frame_in - frame_begin + 4);
                            }
                            else
                            {
                                type_frame = ((*(p + sizeof(RSFrameHead) + frame_in + 4)) & 0x7E) >> 1;
                                frame_begin = frame_in + 4;
                            }
                        }
                        frame_in++;
                    }

                    if (type_frame == 32)
                    {
                        vps_size = rh->FrameSize - frame_begin;
                        vps_coordinate = frame_begin;
                    }
                    else if (type_frame == 33)
                    {
                        sps_size = rh->FrameSize - frame_begin;
                        sps_coordinate = frame_begin;
                    }
                    else if (type_frame == 34)
                    {
                        pps_size = rh->FrameSize - frame_begin;
                        pps_coordinate = frame_begin;
                    }
                    else if (type_frame == 19)
                    {
                        I_size = rh->FrameSize - frame_begin;
                        I_coordinate = frame_begin;
                    }
                    else if (type_frame == 1)
                    {
                        P_size = rh->FrameSize - frame_begin;
                        P_coordinate = frame_begin;
                    }
                }
            }

            if (rh->FrameType == 'I')
            {
                if (_video_number == 0)
                {
                    _frist_height = rh->VideoHead.Height;
                    _frist_width = rh->VideoHead.Width;
                    std::vector<char> sps_pps_head;
                    std::vector<char> sps_pps_body;
                    int frist_head_size;
                    if (rh->EncodeType == 0x01 || rh->EncodeType == 0x02 || rh->EncodeType == 0x09)
                        frist_head_size = sps_size + pps_size + 16;
                    else
                        frist_head_size = sps_size + pps_size + vps_size + 43;

                    sps_pps_head.reserve(50);
                    sps_pps_body.reserve(frist_head_size+50);
                    sps_pps_head.emplace_back(0x06);
                    sps_pps_head.emplace_back(0);
                    sps_pps_head.emplace_back(0);
                    sps_pps_head.emplace_back(0);
                    sps_pps_head.emplace_back((unsigned char)((frist_head_size >> 16) & 0x000000ff));
                    sps_pps_head.emplace_back((unsigned char)((frist_head_size >> 8) & 0x000000ff));
                    sps_pps_head.emplace_back((unsigned char)(frist_head_size & 0x000000ff));
                    sps_pps_head.emplace_back(0x09);
                    sps_pps_head.emplace_back(0x01);
                    sps_pps_head.emplace_back(0);
                    sps_pps_head.emplace_back(0);
                    sps_pps_head.emplace_back(0);

                    if (rh->EncodeType == 0x01 || rh->EncodeType == 0x02 || rh->EncodeType == 0x09)
                    {
                        sps_pps_body.emplace_back(0x17);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0x01);
                        sps_pps_body.emplace_back(*(p + sizeof(RSFrameHead) + sps_coordinate + 1));
                        sps_pps_body.emplace_back(*(p + sizeof(RSFrameHead) + sps_coordinate + 2));
                        sps_pps_body.emplace_back(*(p + sizeof(RSFrameHead) + sps_coordinate + 3));
                        sps_pps_body.emplace_back(0xff);
                        sps_pps_body.emplace_back(0xe1);
                        sps_pps_body.emplace_back((unsigned char)((sps_size >> 8) & 0x000000ff));
                        sps_pps_body.emplace_back((unsigned char)(sps_size & 0x000000ff));
                        sps_pps_body.insert(sps_pps_body.end(), p + sizeof(RSFrameHead) + sps_coordinate, p + sizeof(RSFrameHead) + sps_coordinate + sps_size);
                        sps_pps_body.emplace_back(0x01);
                        sps_pps_body.emplace_back((unsigned char)((pps_size >> 8) & 0x000000ff));
                        sps_pps_body.emplace_back((unsigned char)(pps_size & 0x000000ff));
                        sps_pps_body.insert(sps_pps_body.end(), p + sizeof(RSFrameHead) + pps_coordinate, p + sizeof(RSFrameHead) + pps_coordinate + pps_size);
                    }
                    else
                    {
                        sps_pps_body.emplace_back(0x1c);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0x01);
                        sps_pps_body.emplace_back(0x01);
                        sps_pps_body.emplace_back(0x60);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0x90);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0x5a);
                        sps_pps_body.emplace_back(0xf0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0xfc);
                        sps_pps_body.emplace_back(0xfd);
                        sps_pps_body.emplace_back(0xf8);
                        sps_pps_body.emplace_back(0xf8);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0x0f);
                        sps_pps_body.emplace_back(0x03);

                        sps_pps_body.emplace_back(0x20);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0x01);
                        sps_pps_body.emplace_back((unsigned char)((vps_size >> 8) & 0x000000ff));
                        sps_pps_body.emplace_back((unsigned char)(vps_size & 0x000000ff));
                        sps_pps_body.insert(sps_pps_body.end(), p + sizeof(RSFrameHead) + vps_coordinate, p + sizeof(RSFrameHead) + vps_coordinate + vps_size);

                        sps_pps_body.emplace_back(0x21);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0x01);
                        sps_pps_body.emplace_back((unsigned char)((sps_size >> 8) & 0x000000ff));
                        sps_pps_body.emplace_back((unsigned char)(sps_size & 0x000000ff));
                        sps_pps_body.insert(sps_pps_body.end(), p + sizeof(RSFrameHead) + sps_coordinate, p + sizeof(RSFrameHead) + sps_coordinate + sps_size);

                        sps_pps_body.emplace_back(0x22);
                        sps_pps_body.emplace_back(0);
                        sps_pps_body.emplace_back(0x01);
                        sps_pps_body.emplace_back((unsigned char)((pps_size >> 8) & 0x000000ff));
                        sps_pps_body.emplace_back((unsigned char)(pps_size & 0x000000ff));
                        sps_pps_body.insert(sps_pps_body.end(), p + sizeof(RSFrameHead) + pps_coordinate, p + sizeof(RSFrameHead) + pps_coordinate + pps_size);
                    }
                   
                    _callback_data(sps_pps_head, sps_pps_body,true);


                    int frameSize = I_size + 9;
                    buf_head.reserve(50);
                    buf_body.reserve(frameSize + 50);
                    buf_head.emplace_back(0x06);
                    buf_head.emplace_back(0);
                    buf_head.emplace_back(0);
                    buf_head.emplace_back(0);
                    buf_head.emplace_back((unsigned char)((frameSize >> 16) & 0x000000ff));
                    buf_head.emplace_back((unsigned char)((frameSize >> 8) & 0x000000ff));
                    buf_head.emplace_back((unsigned char)(frameSize & 0x000000ff));
                    buf_head.emplace_back(0x09);
                    buf_head.emplace_back(0x01);
                    buf_head.emplace_back(0);
                    buf_head.emplace_back(0);
                    buf_head.emplace_back(0);

                    if (rh->EncodeType == 0x01 || rh->EncodeType == 0x02 || rh->EncodeType == 0x09)
                        buf_body.emplace_back(0x17);
                    else
                        buf_body.emplace_back(0x1c);
                    buf_body.emplace_back(0x01);
                    buf_body.emplace_back(0);
                    buf_body.emplace_back(0);
                    buf_body.emplace_back(0);
                    buf_body.emplace_back((unsigned char)(((I_size) >> 24) & 0x000000ff));
                    buf_body.emplace_back((unsigned char)(((I_size) >> 16) & 0x000000ff));
                    buf_body.emplace_back((unsigned char)(((I_size) >> 8) & 0x000000ff));
                    buf_body.emplace_back((unsigned char)((I_size) & 0x000000ff));
                    buf_body.insert(buf_body.end(), p + sizeof(RSFrameHead) + I_coordinate, p + I_size + sizeof(RSFrameHead) + I_coordinate);
                    _video_number++;
                }

                else
                {
                    if(rh->VideoHead.Height != _frist_height || rh->VideoHead.Width != _frist_width)
                    {
                        RTMP_FLV_PRINT("Video resolution sent changed old width = %d, old height = %d, new width = %d, new height = %d", _frist_width,_frist_height, rh->VideoHead.Width, rh->VideoHead.Height);
                        close_internal(RTMP_ERR_CHANGE_RESOLUTION);
                        return;
                    }

                    int frameSize = I_size + 9;
                    buf_head.reserve(50);
                    buf_body.reserve(frameSize + 50);

                    buf_head.emplace_back(0x46);
                    buf_head.emplace_back((unsigned char)((_pts >> 16) & 0x000000ff));
                    buf_head.emplace_back((unsigned char)((_pts >> 8) & 0x000000ff));
                    buf_head.emplace_back((unsigned char)(_pts & 0x000000ff));
                    buf_head.emplace_back((unsigned char)((frameSize >> 16) & 0x000000ff));
                    buf_head.emplace_back((unsigned char)((frameSize >> 8) & 0x000000ff));
                    buf_head.emplace_back((unsigned char)(frameSize & 0x000000ff));
                    buf_head.emplace_back(0x09);

                    if (rh->EncodeType == 0x01 || rh->EncodeType == 0x02 || rh->EncodeType == 0x09)
                        buf_body.emplace_back(0x17);
                    else
                        buf_body.emplace_back(0x1c);

                    buf_body.emplace_back(0x01);
                    buf_body.emplace_back(0);
                    buf_body.emplace_back(0);
                    buf_body.emplace_back(0);
                    buf_body.emplace_back((unsigned char)(((I_size) >> 24) & 0x000000ff));
                    buf_body.emplace_back((unsigned char)(((I_size) >> 16) & 0x000000ff));
                    buf_body.emplace_back((unsigned char)(((I_size) >> 8) & 0x000000ff));
                    buf_body.emplace_back((unsigned char)((I_size) & 0x000000ff));
                    buf_body.insert(buf_body.end(), p + sizeof(RSFrameHead) + I_coordinate, p + I_size + sizeof(RSFrameHead) + I_coordinate);
                }
            }


            else if (rh->FrameType == 'P' || rh->FrameType == 'V')
            {
                int frameSize = P_size + 9;
                buf_head.reserve(50);
                buf_body.reserve(frameSize + 50);
                buf_head.emplace_back(0x46);
                buf_head.emplace_back((unsigned char)((_pts >> 16) & 0x000000ff));
                buf_head.emplace_back((unsigned char)((_pts >> 8) & 0x000000ff));
                buf_head.emplace_back((unsigned char)(_pts & 0x000000ff));
                buf_head.emplace_back((unsigned char)((frameSize >> 16) & 0x000000ff));
                buf_head.emplace_back((unsigned char)((frameSize >> 8) & 0x000000ff));
                buf_head.emplace_back((unsigned char)(frameSize & 0x000000ff));
                buf_head.emplace_back(0x09);

                if (rh->EncodeType == 0x01 || rh->EncodeType == 0x02 || rh->EncodeType == 0x09)
                    buf_body.emplace_back(0x27);
                else
                    buf_body.emplace_back(0x2c);

                buf_body.emplace_back(0x01);
                buf_body.emplace_back(0);
                buf_body.emplace_back(0);
                buf_body.emplace_back(0);
                buf_body.emplace_back((unsigned char)(((P_size) >> 24) & 0x000000ff));
                buf_body.emplace_back((unsigned char)(((P_size) >> 16) & 0x000000ff));
                buf_body.emplace_back((unsigned char)(((P_size) >> 8) & 0x000000ff));
                buf_body.emplace_back((unsigned char)((P_size) & 0x000000ff));
                buf_body.insert(buf_body.end(), p + sizeof(RSFrameHead) + P_coordinate, p + P_size + sizeof(RSFrameHead) + P_coordinate);
            }

            else if (rh->FrameType == 'A')
            {	
                if (rh->EncodeType == 0x01 || rh->EncodeType == 0x02)
                {
                    unsigned short* audio_pack = (unsigned short*)(rh + 1);
                    if (audio_pack[0] == 0x0100 && audio_pack[1] == (rh->AudioHead.PackLen - 4) >> 1)
                        A_coordinate = 4;
                    A_size = rh->FrameSize - A_coordinate;

                    if (_audio_number == 0)
                    {
                        _a_type = get_a_type(rh);

                        int framesize = A_size + 1;
                        buf_head.reserve(50);
                        buf_body.reserve(framesize + 51);
                        buf_head.emplace_back(0x44);
                        buf_head.emplace_back((unsigned char)((_pts >> 16) & 0x000000ff));
                        buf_head.emplace_back((unsigned char)((_pts >> 8) & 0x000000ff));
                        buf_head.emplace_back((unsigned char)(_pts & 0x000000ff));
                        buf_head.emplace_back((unsigned char)((framesize >> 16) & 0x000000ff));
                        buf_head.emplace_back((unsigned char)((framesize >> 8) & 0x000000ff));
                        buf_head.emplace_back((unsigned char)(framesize & 0x000000ff));
                        buf_head.emplace_back(0x08);
                        buf_body.emplace_back(_a_type);
                        buf_body.insert(buf_body.end(), p + sizeof(RSFrameHead) + A_coordinate, p + A_size + sizeof(RSFrameHead) + A_coordinate);
                        _audio_number++;
                    }
                    else
                    {
                        _a_type = get_a_type(rh);

                        int framesize = A_size + 1;
                        buf_head.reserve(50);
                        buf_body.reserve(framesize + 51);
                        buf_head.emplace_back(0x84);
                        buf_head.emplace_back((unsigned char)((_pts >> 16) & 0x000000ff));
                        buf_head.emplace_back((unsigned char)((_pts >> 8) & 0x000000ff));
                        buf_head.emplace_back((unsigned char)(_pts & 0x000000ff));
                        buf_body.emplace_back(_a_type);
                        buf_body.insert(buf_body.end(), p + sizeof(RSFrameHead) + A_coordinate, p + A_size + sizeof(RSFrameHead) + A_coordinate);
                    }
                }
            }
            _callback_data(buf_head, buf_body,false);
        }

        void record_audio_pts(int video_pts)
        {
            _remaining_pts += video_pts;
            while (1)
            {
                if (_remaining_pts >= 60)
                {
                    _remaining_pts -= 60;
                    send_mute_audio();
                }
                else
                    break;
            }
        }

        void send_mute_audio()
        {
            std::vector<char> buf_head;
            std::vector<char> buf_body;
            buf_head.reserve(50);
            buf_body.reserve(500);
            buf_head.emplace_back(0x44);
            buf_head.emplace_back((unsigned char)((60 >> 16) & 0x000000ff));
            buf_head.emplace_back((unsigned char)((60 >> 8) & 0x000000ff));
            buf_head.emplace_back((unsigned char)(60 & 0x000000ff));
            buf_head.emplace_back((unsigned char)((481 >> 16) & 0x000000ff));
            buf_head.emplace_back((unsigned char)((481 >> 8) & 0x000000ff));
            buf_head.emplace_back((unsigned char)(481 & 0x000000ff));
            buf_head.emplace_back(0x08);

            buf_body.emplace_back(0x72);
                   
            for (int i = 0; i < 480; i++)
            {
                buf_body.emplace_back(0xd5);
            }

            _callback_data(buf_head, buf_body, true);
        }

        char get_a_type(RSFrameHead* ty)
        {
            char a_type = 0;
            char audio_type = 0;
            char Sampling_Rate = 0;
            char Sample_size = 0;
            char Soundtrack = 0;

            if (ty->EncodeType == 0x01)
            {
                audio_type = 7;
                Sampling_Rate = get_a_sampling_rate(ty->AudioHead.SampleRate);
                Sample_size = 1;
                Soundtrack = 0;
            }
            else if (ty->EncodeType == 0x02)
            {
                audio_type = 8;
                Sampling_Rate = get_a_sampling_rate(ty->AudioHead.SampleRate);
                Sample_size = 1;
                Soundtrack = 0;
            }
            a_type = (audio_type << 4) | ((Sampling_Rate << 2) & 0x0f) | ((Sample_size << 1) & 0x03) | (Soundtrack & 0x01);
            return a_type;
        }

        char get_a_sampling_rate(unsigned int samplingrate)
        {
            if (samplingrate <= 8250)
            {
                return 0;
            }
            else if (samplingrate <= 16500)
            {
                return 1;
            }
            else if (samplingrate <= 33000)
            {
                return 2;
            }
            else
                return 3;
        }

        void close_internal(int _reture = RTMP_ERR_AUDIOAND_VIDEO_TYPE)
        {
            if (_dead)
                return;

            _dead = true;
            _ar.stop();
            if (_number_callback)
            {
                _number_callback(_reture);
                _number_callback = NULL;
            }
            if (_callback_data)
            {
                _callback_data = NULL;
            }
        }

    public:
        read_frame(const hl::json::document& doc, boost::asio::io_service& ios, bool has_audio, const std::function<void(const std::vector<char>&, const std::vector<char>&, bool)>& callback_data, const std::function<void(int)>& number_callback) : _ios(ios), _ar(_ios)
        {
            _dead = false;
            _ar.start(doc);
            _callback_data = callback_data;
            _number_callback = number_callback;
            _has_audio = has_audio;
        }

        void close()
        {
            close_internal();
        }

        void go()
        {			
            go_internal();
        }


    };

    class flv : public std::enable_shared_from_this<flv>
    {
        boost::shared_ptr<read_frame> _read_demo;
        std::string _id;
    public:
        void read_flv_start(int channel, int stream,std::string id,bool _has_audio, boost::asio::io_service& ios,const std::function<void(const std::vector<char>&, const std::vector<char>&,bool)>& callback_data, const std::function<void(int)>& number_callback)
        {
            hl::json::document doc;
            doc.AddMember("type", "av", doc.GetAllocator());
            rapidjson::Value object_node_id(rapidjson::kObjectType);
            object_node_id.AddMember("channel", channel, doc.GetAllocator());
            object_node_id.AddMember("type", stream, doc.GetAllocator());
            doc.AddMember("id", object_node_id, doc.GetAllocator());

            rapidjson::Value object_node_info(rapidjson::kObjectType);
            static unsigned int s_i = 0;
            object_node_info.AddMember("reader", "rtmp_" + std::to_string(s_i), doc.GetAllocator());
            object_node_info.AddMember("before_time", 0, doc.GetAllocator());
            object_node_info.AddMember("is_before_iframe", false, doc.GetAllocator());
            doc.AddMember("info", object_node_info, doc.GetAllocator());

#ifdef __linux__
            _id = id;
            net_interface::BandwidthInfo _info;
            _info.optType = 0;
            _info.channel = channel;
            _info.streamType = stream;
            net_interface::OutputBandwidthControl::instance()->request_output_bandwidth(id, _info);
#endif

            _read_demo = boost::make_shared<read_frame>(doc, boost::ref(ios), _has_audio, callback_data, number_callback);
        }

        void close()
        {
#ifdef __linux__
            net_interface::OutputBandwidthControl::instance()->release_output_bandwidth(_id);
#endif
            _read_demo->close();
        }

        void get_one_frame()
        {
            _read_demo->go();
        }
    };
}


