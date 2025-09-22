#pragma once

#include <string>
#include <iostream>
#include <thread>
#include <queue>
#include <vector>
#include <regex>

#include <hl/net_driver.h>
#include <hl/smart_buffer.h>

#include <boost/asio.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/asio/ssl.hpp>
#include "impl/AMFObject.h"
#include "impl/flv.h"
#include <random>

#define RTMP_PUSH_PRINT(x, ...) RTMP_PRINT(x, "RTMP_PUSH", ##__VA_ARGS__)

#define RTMP_SIG_SIZE  1536
#define RTMP_LARGEheader_SIZE 12

#define RTMP_PACKET_SIZE_LARGE    0
#define RTMP_PACKET_SIZE_MEDIUM   1

namespace rtmp
{
    typedef unsigned char BYTE;
    struct rtmp_pthread;
    typedef ho::net_service2<rtmp_pthread> rtmp_service;

    struct param
    {
        std::string host;
        std::string port;
        std::string live;
        std::string specified_key;
        bool is_url;
    };

    struct RTMPPacket
    {
        BYTE	headertype;
        BYTE	packettype;
        BYTE	nChannel;
        int32_t nInfoField;
        uint32_t nBodySize;
        std::vector<char> body;
        std::vector<char> header;
    };

    class connection : public std::enable_shared_from_this<connection>
    {
        boost::asio::ip::tcp::socket _sock{ rtmp_service::get_io_service() };
        boost::asio::ip::tcp::resolver _resolve{ rtmp_service::get_io_service() };
        boost::asio::ssl::context _ctx{ boost::asio::ssl::context_base::sslv23 };
        boost::asio::ssl::stream<boost::asio::ip::tcp::socket> _ssl_sock{ rtmp_service::get_io_service() ,_ctx };
        std::function<void(bool)> _callback;
        std::string _host;
        std::string _port;
        std::string _pem;
        std::string _domain;
        bool _dead{};
        int _frist{};
        bool _is_ssl{};
    public:
        connection(std::string host, std::string port, const std::function<void(bool)>& callback, const std::string& pem="")
        {
            _host = host;
            _port = port;
            _callback = callback;
            _pem = pem;
            _domain = host;
            if (!pem.empty())
                _is_ssl = true;
            std::regex re_v4("\\d{1,3}\\.\\d{1,3}\\.\\d{1,3}\\.\\d{1,3}");
            std::smatch color_match;

            if (std::regex_search(host, color_match, re_v4))
            {
                if (color_match.size() > 0)
                    _frist = 1;
            }

        }

        void stop()
        {
            if (_dead)
                return;
            _dead = true;
            _sock.close();
            _resolve.cancel();
            _ssl_sock.lowest_layer().close();
        }

        void start()
        {
            _resolve.async_resolve(_host, _port, std::bind(&connection::resolve_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
        }

        void resolve_handler(const boost::system::error_code& error, const boost::asio::ip::tcp::resolver::results_type& results)
        {
            if (error)
            {
                DEBUG("%s", error.message().c_str());
                if (_callback)
                {
                    _callback(false);
                    _callback = NULL;
                }
                return;
            }
            if (_frist == 0)
            {
                for (boost::asio::ip::tcp::resolver::iterator iter = results.begin(); iter != results.end(); ++iter)
                {
                    if (iter->endpoint().address().to_string().find(":") == std::string::npos)
                    {
                        _host = iter->endpoint().address().to_string();
                        _frist = 1;
                        start();
                        return;
                    }
                }
                DEBUG("domain name resolution no IPv4");
                if (_callback)
                {
                    _callback(false);
                    _callback = NULL;
                }
            }

            if (_is_ssl)
            {
                if (!SSL_set_tlsext_host_name(_ssl_sock.native_handle(), _domain.c_str()))
                    DEBUG("SSL_set_tlsext_host_name error!");
                try
                {
                    _ctx.load_verify_file(_pem);
                    _ssl_sock.set_verify_mode(boost::asio::ssl::context::verify_peer);
                    _ssl_sock.set_verify_callback(boost::asio::ssl::host_name_verification(_domain));
                }
                catch (const boost::system::error_code& ec)
                {
                    DEBUG("%s", ec.message());
                    if (_callback)
                    {
                        _callback(false);
                        _callback = NULL;
                    }
                    return;
                }
                boost::asio::async_connect(_ssl_sock.lowest_layer(), results, std::bind(&connection::connect_handle, shared_from_this(), std::placeholders::_1));
                return;
            }
            boost::asio::async_connect(_sock, results, std::bind(&connection::connect_handle, shared_from_this(), std::placeholders::_1));
        }

        void on_handshake(const boost::system::error_code& error)
        {
            if (error)
            {
                DEBUG("%s", error.message().c_str());
                if (_callback)
                {
                    _callback(false);
                    _callback = NULL;
                }
                return;
            }

            if (_callback)
            {
                _callback(true);
                _callback = NULL;
            }
        }

        void connect_handle(const boost::system::error_code& error)
        {
            if (error)
            {
                DEBUG("%s", error.message().c_str());
                if (_callback)
                {
                    _callback(false);
                    _callback = NULL;
                }
                return;
            }

            if (_is_ssl)
            {
                _ssl_sock.async_handshake(boost::asio::ssl::stream_base::handshake_type::client, std::bind(&connection::on_handshake, shared_from_this(), std::placeholders::_1));
                return;
            }

            if (_callback)
            {
                _callback(true);
                _callback = NULL;
            }
        }

        template <typename ConstBufferSequence, typename WriteHandler>
        void write(const ConstBufferSequence& buffer, const WriteHandler& handle)
        {
            if(_is_ssl)
                boost::asio::async_write(_ssl_sock, buffer, handle);
            else
                boost::asio::async_write(_sock, buffer, handle);
        }

        template <typename MutableBufferSequence, typename ReadHandler>
        void read_some(const MutableBufferSequence& buffer, const ReadHandler& handle)
        {
            if (_is_ssl)
                _ssl_sock.async_read_some(buffer, handle);
            else
                _sock.async_read_some(buffer, handle);

        }

        template <typename MutableBufferSequence, typename ReadHandler>
        void read(const MutableBufferSequence& buffer, const ReadHandler& handle)
        {
            if(_is_ssl)
                boost::asio::async_read(_ssl_sock, buffer, handle);
            else
                boost::asio::async_read(_sock, buffer, handle);
        }
    };

    class handshake : public std::enable_shared_from_this<handshake>, public boost::asio::coroutine
    {
#include <boost/asio/yield.hpp>
    private:
        std::shared_ptr<connection> _conn;
        std::vector<char> _C0_and_C1;
        std::vector<char> _S1;
        std::vector<char> _S0;
        std::vector<char> _S2;
        std::function<void(bool)> _callback;
        bool _dead{};

        void send_buffer()
        {
            _C0_and_C1.resize(RTMP_SIG_SIZE + 1);
            _S1.resize(RTMP_SIG_SIZE);
            _S0.resize(1);
            _S2.resize(RTMP_SIG_SIZE);

            _C0_and_C1[0] = 0x03;

            uint32_t uptime = 0;
            rs_memcpy_s(_C0_and_C1.data() + 1, _C0_and_C1.size() - 1, &uptime, 4);  //time

            memset(&_C0_and_C1[5], 0, 4);  //zero

            for (int i = 1; i <= RTMP_SIG_SIZE; i++)
            {
				RAND_bytes((unsigned char *)&_C0_and_C1[i], 256);
            }
        }

    public:
        handshake(std::shared_ptr<connection> conn, const std::function<void(bool)>& callback)
        {
            _conn = conn;
            _callback = callback;
        }

        void stop()
        {
            if (_dead)
            {
                return;
            }
            _dead = true;
            if (_callback)
            {
                _callback(false);
                _callback = NULL;
            }
        }

        void go(const boost::system::error_code& error = boost::system::error_code(), size_t bytes_transferred = 0)
        {
            if (_dead)
            {
                return;
            }

            if (error)
            {
                DEBUG("connect handler error code : %s\n", error.message().c_str());
                stop();
                return;
            }

            reenter(this)
            {
                send_buffer();

                //write C0 + C1
                yield _conn->write(boost::asio::buffer(_C0_and_C1.data(), _C0_and_C1.size()), std::bind(&handshake::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

                //read _S0
                yield _conn->read(boost::asio::buffer(_S0.data(), _S0.size()), std::bind(&handshake::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

                //read _S1
                yield _conn->read(boost::asio::buffer(_S1.data(), _S1.size()), std::bind(&handshake::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

                //send C2
                yield _conn->write(boost::asio::buffer(_S1.data(), _S1.size()), std::bind(&handshake::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

                //read _S2
                yield _conn->read(boost::asio::buffer(_S2.data(), _S2.size()), std::bind(&handshake::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

                _callback(true);
                _callback = NULL;
            }
        }
#include <boost/asio/unyield.hpp>
    };

    class order : public std::enable_shared_from_this<order>
    {
        std::function<void(int)> _number_callback;
        std::shared_ptr<connection> _conn;
        using queue_type = std::pair<std::vector<char>, std::vector<char>>;
        std::vector<unsigned char> _body;
        std::queue<queue_type> _queue_buffer;
        std::vector<char> _buffer{};
        std::vector<int> _packetSize{ 12, 8, 4, 1 };
        std::shared_ptr<rtmp::flv> _flv;
        std::vector<char> _bufs;
        boost::asio::coroutine _cor1;
        boost::asio::coroutine _cor2;
        RTMPPacket _packet;
        size_t _body_size{};
        param _rtmp_param;
        int  _chunkSize{};
        bool _dead{};
        int _nSize{};
        char _sep{};
        bool _is_get_flv{ false };
        int _loop{};
        bool _is_writting{ false };
        int _count{};
        int _chunk_size{};
        int _is_push_flow{};
        int _channel{};
        int _stream{};
        bool _has_audio{};
        int _recv_size{};
        bool _is_reconnet{ false };

        void set_func(RTMPPacket& packet)
        {
            _chunkSize = 4096;
            _nSize = 12;
            char* buf{};

            packet.header.resize(RTMP_LARGEheader_SIZE);

            packet.header[0] = (char)((packet.headertype << 6) | packet.nChannel);

            buf = packet.header.data();

            if (_nSize > 1)
                EncodeInt24(buf + 1, packet.headertype, packet.header.size());

            if (_nSize > 4)
            {
                EncodeInt24(buf + 4, packet.nBodySize, packet.header.size());
                packet.header[7] = packet.packettype;
            }

            if (_nSize > 8)
                EncodeInt32LE(buf + 8, packet.nInfoField, packet.header.size());

            packet.header.resize(_packetSize[packet.headertype]);
        }

        void flv_callback_(const std::vector<char>& flvhead, const std::vector<char>& flvbody,bool is_join)
        {
            if (_dead)
            {
                return;
            }

            if (is_join)
            {
                queue_type flv;
                flv.first.reserve(flvhead.size() + 50);
                flv.second.reserve(flvbody.size() + 50);
                flv.first = flvhead;
                flv.second = flvbody;
                _queue_buffer.push(flv);
            }
            else
            {
                _is_reconnet = true;
                queue_type flv_data;
                flv_data.first.reserve(flvhead.size() + 50);
                flv_data.second.reserve(flvbody.size() + 50);
                flv_data.first = flvhead;
                flv_data.second = flvbody;
                _queue_buffer.push(flv_data);
                if (false == _is_writting)
                {
                    SendRTMP();
                }
            }
        }

        void flv_callback(const std::vector<char>& flvhead, const std::vector<char>& flvbody, bool is_join)
        {
            rtmp_service::get_io_service().post(std::bind(&order::flv_callback_, shared_from_this(), flvhead, flvbody, is_join));
        }

#include <boost/asio/yield.hpp>
        void read_some(const boost::system::error_code& error = boost::system::error_code(), size_t bytes_transferred = 0)
        {
            if (_dead)
            {
                return;
            }

            if (error)
            {
                DEBUG("%s", error.message().c_str());
                stop();
                return;
            }

            reenter(_cor1)
            {
                for (;;)
                {
                    _buffer.clear();
                    _buffer.resize(100);

                    yield _conn->read_some(boost::asio::buffer(_buffer.data(), _recv_size), std::bind(&order::read_some, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

                    if (0 == _loop)
                    {
                        _loop++;
                        _queue_buffer.push(SendreleaseStream());

                        _queue_buffer.push(SendFCPublish());

                        _queue_buffer.push(send_create_stream());

                        _queue_buffer.push(SendCheckBW());
                        if (false == _is_writting)
                        {
                            SendRTMP();
                        }

                        continue;
                    }
                    else if (1 == _loop)
                    {
                        _loop++;
                        _queue_buffer.push(Sendpublish());
                        if (false == _is_writting)
                        {
                            SendRTMP();
                        }
                        continue;
                    }
                    else if (2 == _loop)
                    {
                        _is_get_flv = true;
                        _flv = std::make_shared<rtmp::flv>();
                        std::string id = "rtmp_" + _rtmp_param.host + "_" + _rtmp_param.port + "_" + _rtmp_param.live + "_" + _rtmp_param.specified_key;
                        _flv->read_flv_start(_channel, _stream, id, _has_audio,rtmp_service::get_io_service(),std::bind(&order::flv_callback, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3),std::bind(&order::Audio_video_callback,shared_from_this(), std::placeholders::_1));
                        if (false == _is_writting)
                        {
                            SendRTMP();
                        }
                        _recv_size = 100;
                        _loop++;
                        continue;
                    }
                    else
                    {

                    }
                }
            }
        }

        void Audio_video_callback(int _retult)
        {
            if (_number_callback)
            {
                _number_callback(_retult);
                _number_callback = NULL;
            }
        }

        void SendRTMP(const boost::system::error_code& error = boost::system::error_code(), size_t bytes_transferred = 0)
        {
            if (_dead)
            {
                return;
            }

            if (error)
            {
                DEBUG("%s", error.message().c_str());
                stop();
                return;
            }

            reenter(_cor2)
            {
                for (;;)
                {
                    for (; _queue_buffer.size() != 0;)
                    {
                        _count = 0;
                        _is_writting = true;
                        _chunk_size = 4096;
                        _bufs.clear();
                        _bufs.reserve(_queue_buffer.front().first.size() + _queue_buffer.front().second.size() + 50);

                        _bufs.insert(_bufs.end(), _queue_buffer.front().first.data(), _queue_buffer.front().first.data() + _queue_buffer.front().first.size());

                        _sep = (0xc0 | *(_queue_buffer.front().first.data()));
                        _nSize = _queue_buffer.front().second.size();

                        while (_nSize > _chunk_size)
                        {
                            _bufs.insert(_bufs.end(), _queue_buffer.front().second.data() + _count, _queue_buffer.front().second.data() + (_count + _chunk_size));
                            _bufs.emplace_back(_sep);
                            _nSize -= _chunk_size;
                            _count += _chunk_size;
                        }

                        _bufs.insert(_bufs.end(), _queue_buffer.front().second.data() + _count, _queue_buffer.front().second.data() + _count + _nSize);

                        _body_size = _bufs.size();

                        yield _conn->write(boost::asio::buffer(_bufs.data(), _body_size), std::bind(&order::SendRTMP, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

                        _queue_buffer.pop();
                    }

                    _is_writting = false;

                    if (_is_get_flv)
                    {
                        _flv->get_one_frame();
                    }

                    yield;
                }
            }
        }


#include <boost/asio/unyield.hpp>

        queue_type send_connect_packet()
        {
            RTMPPacket packet;

            packet.nChannel = 0x03;   // control channel (invoke)
            packet.headertype = RTMP_PACKET_SIZE_LARGE;
            packet.packettype = 0x14; // INVOKE
            packet.body.resize(4096);

            char* enc = packet.body.data();

            enc += EncodeString(enc, "connect", packet.body.size());
            enc += EncodeNumber(enc, 0xf03f,packet.body.size());
            *enc = 0x03; //Object Datatype
            enc++;

            std::string url_name = "rtmp://" + _rtmp_param.host + ":" + _rtmp_param.port + "/" + _rtmp_param.live;

            enc += EncodeString(enc, "app", _rtmp_param.live, packet.body.size());
            enc += EncodeString(enc, "type", "nonprivate", packet.body.size());
            enc += EncodeString(enc, "flashVer", "FMLE/3.0 (compatible; FMSc/1.0)", packet.body.size());
            enc += EncodeString(enc, "swfUrl", url_name, packet.body.size());
            enc += EncodeString(enc, "tcUrl", url_name, packet.body.size());
            enc += 2; // end of object - 0x00 0x00 0x09
            *enc = 0x09;
            enc++;

            packet.nBodySize = enc - packet.body.data();

            set_func(packet);

            queue_type packet_data;
            packet_data.first = packet.header;
            std::vector<char>::const_iterator First = packet.body.begin();
            std::vector<char>::const_iterator Second = packet.body.begin() + packet.nBodySize;
            std::vector<char> packet_bodysub(First, Second);
            packet_data.second = packet_bodysub;

            return packet_data;
        }

        queue_type SendServerBW()
        {
            RTMPPacket packet;
            packet.nChannel = 0x02;   // control channel (invoke)
            packet.headertype = RTMP_PACKET_SIZE_LARGE;
            packet.packettype = 0x05; // Server BW

            packet.body.resize(4);
            packet.nBodySize = 4;
            char* enc = packet.body.data();

            enc += EncodeInt32(enc, 60000, packet.body.size()); // hard coded for now

            set_func(packet);

            queue_type packet_data;
            packet_data.first = packet.header;
            std::vector<char>::const_iterator First = packet.body.begin();
            std::vector<char>::const_iterator Second = packet.body.begin() + packet.nBodySize;
            std::vector<char> packet_bodysub(First, Second);
            packet_data.second = packet_bodysub;

            return packet_data;
        }

        queue_type SendSetchunkSize()
        {
            RTMPPacket packet;
            packet.nChannel = 0x02;   // control channel (invoke)
            packet.headertype = RTMP_PACKET_SIZE_LARGE;
            packet.packettype = 0x01; // Server BW

            packet.body.resize(4);
            packet.nBodySize = 4;
            char* enc = packet.body.data();

            enc += EncodeInt32(enc, 4096, packet.body.size()); // hard coded for now

            set_func(packet);

            queue_type packet_data;
            packet_data.first = packet.header;
            std::vector<char>::const_iterator First = packet.body.begin();
            std::vector<char>::const_iterator Second = packet.body.begin() + packet.nBodySize;
            std::vector<char> packet_bodysub(First, Second);
            packet_data.second = packet_bodysub;

            return packet_data;
        }

        queue_type send_create_stream()
        {
            RTMPPacket packet;

            packet.nChannel = 0x03;   // control channel (invoke)
            packet.headertype = 1;
            packet.packettype = 0x14; // INVOKE

            packet.body.resize(256);

            char* enc = packet.body.data();
            enc += EncodeString(enc, "createStream",packet.body.size());
            enc += EncodeNumber(enc, 0x1040,packet.body.size());
            *enc = 0x05; // NULL
            enc++;

            packet.nBodySize = enc - packet.body.data();

            set_func(packet);

            queue_type packet_data;
            packet_data.first = packet.header;
            std::vector<char>::const_iterator First = packet.body.begin();
            std::vector<char>::const_iterator Second = packet.body.begin() + packet.nBodySize;
            std::vector<char> packet_bodysub(First, Second);
            packet_data.second = packet_bodysub;

            return packet_data;
        }

        queue_type SendreleaseStream()
        {
            RTMPPacket packet;

            packet.nChannel = 0x43;   // we make 8 our stream channel
            packet.headertype = 1;
            packet.packettype = 0x14; // INVOKE

            packet.body.resize(256);

            char* enc = packet.body.data();
            enc += EncodeString(enc, "releaseStream",packet.body.size());
            enc += EncodeNumber(enc, 64,packet.body.size());
            *enc = 0x05; // NULL
            enc++;

            enc += EncodeString(enc, _rtmp_param.specified_key,packet.body.size());

            packet.nBodySize = enc - packet.body.data();

            set_func(packet);

            queue_type packet_data;
            packet_data.first = packet.header;
            std::vector<char>::const_iterator First = packet.body.begin();
            std::vector<char>::const_iterator Second = packet.body.begin() + packet.nBodySize;
            std::vector<char> packet_bodysub(First, Second);
            packet_data.second = packet_bodysub;

            return packet_data;
        }


        queue_type SendFCPublish()
        {
            RTMPPacket packet;

            packet.nChannel = 0x43;   // we make 8 our stream channel
            packet.headertype = 1;
            packet.packettype = 0x14; // INVOKE

            packet.body.resize(256);

            char* enc = packet.body.data();
            enc += EncodeString(enc, "FCPublish",packet.body.size());
            enc += EncodeNumber(enc, 0x0840,packet.body.size());
            *enc = 0x05; // NULL
            enc++;

            enc += EncodeString(enc, _rtmp_param.specified_key,packet.body.size());

            packet.nBodySize = enc - packet.body.data();

            set_func(packet);

            queue_type packet_data;
            packet_data.first = packet.header;
            packet_data.second.insert(packet_data.second.end(), packet.body.data(), packet.body.data() + packet.nBodySize);

            return packet_data;
        }

        queue_type Sendpublish()
        {
            RTMPPacket packet;

            packet.nChannel = 0x04;
            packet.headertype = RTMP_PACKET_SIZE_LARGE;
            packet.packettype = 0x14; // INVOKE
            packet.nInfoField = 0x01000000;

            packet.body.resize(1024);

            char* enc = packet.body.data();
            enc += EncodeString(enc, "publish",packet.body.size());
            enc += EncodeNumber(enc, 0x1840,packet.body.size());
            *enc = 0x05; // NULL
            enc++;

            enc += EncodeString(enc, _rtmp_param.specified_key,packet.body.size());
            enc += EncodeString(enc, "live",packet.body.size());

            packet.nBodySize = enc - packet.body.data();

            set_func(packet);

            queue_type packet_data;
            packet_data.first = packet.header;
            std::vector<char>::const_iterator First = packet.body.begin();
            std::vector<char>::const_iterator Second = packet.body.begin() + packet.nBodySize;
            std::vector<char> packet_bodysub(First, Second);
            packet_data.second = packet_bodysub;

            return packet_data;
        }

        queue_type SendCheckBW()
        {
            RTMPPacket packet;

            packet.nChannel = 0x03;   // control channel (invoke)
            packet.headertype = RTMP_PACKET_SIZE_LARGE;
            packet.packettype = 0x14; // INVOKE

            packet.body.resize(256);

            char* enc = packet.body.data();
            enc += EncodeString(enc, "_checkbw",packet.body.size());
            enc += EncodeNumber(enc, 0x1440,packet.body.size());
            *enc = 0x05; // NULL
            enc++;

            packet.nBodySize = enc - packet.body.data();

            set_func(packet);

            queue_type packet_data;
            packet_data.first = packet.header;
            std::vector<char>::const_iterator First = packet.body.begin();
            std::vector<char>::const_iterator Second = packet.body.begin() + packet.nBodySize;
            std::vector<char> packet_bodysub(First, Second);
            packet_data.second = packet_bodysub;

            return packet_data;
        }

    public:
        order(const std::shared_ptr<connection>& conn, int channel, int stream, const param& _param, bool has_audio, const std::function<void(int)>& number_callback)
        {
            _conn = conn;
            _number_callback = number_callback;
            _rtmp_param = _param;
            _channel = channel;
            _stream = stream;
            _has_audio = has_audio;
            _recv_size = 1;
        }

        void start()
        {
            _queue_buffer.push(SendSetchunkSize());
            _queue_buffer.push(send_connect_packet());

            read_some();

            if (false == _is_writting)
            {
                SendRTMP();
            }
        }

        void stop()
        {
            if (_dead)
                return;

            _dead = true;

            if (_number_callback)
            {
                if(_is_reconnet)
                    _number_callback(RTMP_ERR_RECONNECT);
                else
                    _number_callback(RTMP_ERR_REACH_SERVER);
                _number_callback = NULL;
            }

            if (_flv != NULL)
            {
                _flv->close();
            }
        }
    };

    class rtmp_push : public std::enable_shared_from_this<rtmp_push>
    {
        bool _dead{};
        bool _has_audio{};
        std::shared_ptr<connection> _conn;
        std::shared_ptr<handshake> _handshake;
        std::shared_ptr<order> _order;

        std::function<void(int)> _number_callback;
        int _channel;
        int _stream;
        param _rtmp_param;
        std::string _url;

        void number_callback(int result)
        {
            if (_dead)
                return;

            if (_number_callback)
            {
                _number_callback(result);
                _number_callback = NULL;
            }

            DEBUG("order stop error !");
            stop();
            return;
        }

        void hands_callback(bool result)
        {
            if (_dead)
                return;
            if (!result)
            {
                if (_number_callback)
                {
                    _number_callback(RTMP_ERR_REACH_SERVER);
                    _number_callback = NULL;
                }
                DEBUG("handshake stop error !");
                stop();
                return;
            }

            _order = std::make_shared<order>(_conn, _channel, _stream, _rtmp_param, _has_audio, std::bind(&rtmp_push::number_callback, shared_from_this(), std::placeholders::_1));
            _order->start();
        }

        void conn_callback(bool result)
        {
            if (_dead)
                return;
            if (!result)
            {
                if (_number_callback)
                {
                    _number_callback(RTMP_ERR_REACH_SERVER);
                    _number_callback = NULL;
                }
                DEBUG("connect stop error !");
                stop();
                return;
            }

            _handshake = std::make_shared<handshake>(_conn, std::bind(&rtmp_push::hands_callback, shared_from_this(), std::placeholders::_1));
            _handshake->go();
        }

    public:
        rtmp_push(int channel, int stream, const param& _param, std::string url, bool has_audio,const std::function<void(int)>& number_callback)
        {
            _url = url;
            _rtmp_param = _param;
            _channel = channel;
            _stream = stream;
            _has_audio = has_audio;
            _number_callback = number_callback;
        }

        void start(const std::string& pem)
        {
            _conn = std::make_shared<connection>(_rtmp_param.host, _rtmp_param.port, std::bind(&rtmp_push::conn_callback, shared_from_this(), std::placeholders::_1), pem);
            _conn->start();
        }

        void stop()
        {
            if (_dead)
                return;

            _dead = true;

            if (_conn != NULL)
            {
                _conn->stop();
            }

            if (_handshake != NULL)
            {
                _handshake->stop();
            }

            DEBUG("stop internal rtmp push channel %d, stream %d, ip:%s, port:%s, live:%s, specified_key:%s",
                _channel, _stream, _rtmp_param.host.c_str(), _rtmp_param.port.c_str(), _rtmp_param.live.c_str(), _rtmp_param.specified_key.c_str());

            if (_order != NULL)
            {
                _order->stop();
            }
        }
    };

    static std::map<unsigned long long, std::weak_ptr<rtmp::rtmp_push>>  g_rpma;

    inline param rtmp_parse(const std::string& _url)
    {
        param _param;
        std::string url = _url;
        bool tls = false;
        if (url.find("rtmp://") != std::string::npos)
            url.erase(0, 7);
        else if (url.find("rtmps://") != std::string::npos)
        {
            tls = true;
            url.erase(0, 8);
        }
        else
        {
            _param.is_url = false;
            return _param;
        }

        int position_host = url.find(":");
        if (position_host == -1)
        {
            if (tls)
                _param.port = "443";
            else
                _param.port = "1935";
            position_host = url.find("/");
            if (position_host == -1)
            {
                _param.is_url = false;
                return _param;
            }
            else
            {
                _param.host = url.substr(0, position_host);
                url.erase(0, position_host + 1);
            }
        }
        else
        {
            _param.host = url.substr(0, position_host);
            url.erase(0, position_host + 1);
            int position_port = url.find("/");
            if (position_port == -1)
            {
                _param.is_url = false;
                return _param;
            }
            else
            {
                _param.port = url.substr(0, position_port);
                url.erase(0, position_port + 1);
            }
        }
        int position_live = url.find("/");
        if (position_live != -1)
        {
            _param.live = url.substr(0, position_live);
            url.erase(0, position_live + 1);
        }
        else
        {
            _param.is_url = false;
            return _param;
        }
        _param.specified_key = url;
        _param.is_url = true;
        return _param;

    }

    inline void stop_internal(int channel, int stream)
    {
        unsigned long long code = ((unsigned long long)channel << 32) + stream;

        auto it = g_rpma.find(code);
        if (it == g_rpma.end())
            return;

        DEBUG("stop rtmp push channel %d, stream %d", channel, stream);

        auto rp = it->second;

        auto s_rp = rp.lock();
        if (s_rp)
            s_rp->stop();

        g_rpma.erase(it);
    }

    inline void start_conduct(int channel, int stream, std::string url, bool has_audio, const std::function<void(int)>& number_callback, const std::string& pem = "")
    {
        rtmp_service::get_io_service().post([channel, stream, url, has_audio, number_callback, pem] {
            stop_internal(channel, stream);
            param _param = rtmp_parse(url);
            if (!_param.is_url)
            {
                DEBUG("strat rtmp push URL error channel %d, stream %d",channel, stream);
                number_callback(RTMP_ERR_URL);
                return;
            }

            DEBUG("strat rtmp push channel %d, stream %d, ip:%s, port:%s, live:%s, specified_key:%s, has_audio:%d",
                channel, stream, _param.host.c_str(), _param.port.c_str(), _param.live.c_str(), _param.specified_key.c_str(), has_audio);
            auto rp = std::make_shared<rtmp::rtmp_push>(channel, stream, _param, url, has_audio,number_callback);
            unsigned long long code = ((unsigned long long)channel << 32) + stream;
            g_rpma[code] = rp;
            rp->start(pem);
            });
    }

    inline void stop_conduct(int channel, int stream)
    {
        rtmp_service::get_io_service().post([channel, stream] {
            DEBUG("try stop rtmp push channel %d, stream %d", channel, stream);
            stop_internal(channel, stream);
            });
    }
}
 