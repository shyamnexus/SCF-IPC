#include "tutk_push.h"
#include <boost/enable_shared_from_this.hpp>
#include <boost/exception/to_string.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/socket_base.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/make_shared.hpp>
#include <boost/asio.hpp>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <sl/crypto/base64.h>
#include <hl/net_driver.h>
#include <vector>
//#include <regex>
#include <boost/format.hpp>
#include <boost/function.hpp>
#include <boost/bind/bind.hpp>
#define BOOST_BIND_GLOBAL_PLACEHOLDERS
#include "commontype.h"
#include "commondebug.h"
#include "alarmlist.h"
#include "hddmanage.h"
#include "json_param_manage.h"
#include "NewEventAlarm.h"
#include "disarmmanage.h"

typedef enum{
	RSNET_HDDSTATUS_NULL		= 0,
	RSNET_HDDSTATUS_OK			= 1,
	RSNET_HDDSTATUS_UNFORMAT	= 2,
	RSNET_HDDSTATUS_FERROR		= 3,
	RSNET_HDDSTATUS_FULL		= 4,
	RSNET_HDDSTATUS_BAD
}RS_HDDSTATUS_E;

namespace ipccommon
{
    namespace tutk_push
    {
        namespace __detail
        {
            static bool is_running = false;
            bool tgp_register_flag;

            struct tutk_push_T {};
            typedef ho::net_service2<tutk_push_T> tutk_push_server;
            typedef boost::function<void()> tutkPushNotify_f;

            class tutk_push_operator : public boost::enable_shared_from_this<tutk_push_operator>, public boost::asio::coroutine
            {
            private:
                boost::asio::ip::tcp::socket _sock;
                boost::asio::steady_timer _timer;
                boost::asio::ip::tcp::resolver _resolver;

                bool _dead;
                bool _regFlag;
                size_t _recvd_len;
				ALARM_INFO_S _stP2PAlarmInfo;
                tutk_push_param_t _pm;
                std::vector<char> _buf;
                tutkPushNotify_f _notifyFunc;

            public:
                tutk_push_operator(const tutk_push_param_t &pmt) : _sock(tutk_push_server::get_io_service()), _timer(tutk_push_server::get_io_service()), _resolver(tutk_push_server::get_io_service())
                {
                    _dead = false;
                    _regFlag = false;
                    _pm = pmt;
					_recvd_len = 0;
                }

                ~tutk_push_operator()
                {
                    _notifyFunc();
                    CDEBUG(DBG_COLOR_RED, "#TutkPush# closed ...");
                }

                void timerOutHandle()
                {
                    _sock.close();
                    _timer.cancel();
                    _resolver.cancel();
                    _dead = true;
                }

                void start_timer(int t)
                {
                    if (_dead)
                        return;

                    _timer.expires_from_now(std::chrono::seconds(t));
                    _timer.async_wait(boost::bind(&tutk_push_operator::timerOutHandle, shared_from_this()));
                }

                void go(bool regflag, ALARM_INFO_S &stP2PAlarmInfo, const tutkPushNotify_f &ncbfunc)
                {
                    _regFlag = regflag;
                    _notifyFunc = ncbfunc;
					_stP2PAlarmInfo = stP2PAlarmInfo;

                    start_timer(5);

                    boost::system::error_code ec;
                    _sock.open(boost::asio::ip::tcp::v4(), ec);

                    if (ec)
                    {
                        CDEBUG(DBG_COLOR_RED, "#TutkPush# socket-failed, ERR: %s", ec.message().c_str());
                        return;
                    }

                    boost::asio::ip::tcp::resolver::query query(_pm.host, _pm.port);
                    _resolver.async_resolve(query, boost::bind(&tutk_push_operator::start_connect, shared_from_this(), boost::asio::placeholders::error, boost::asio::placeholders::iterator));
                }

                void start_connect(const boost::system::error_code& ec, boost::asio::ip::tcp::resolver::iterator endpoint)
                {
                    if (_dead)
                        return;

                    if (ec)
                    {
                        CDEBUG(DBG_COLOR_RED, "#TutkPush# resolve-failed, ERR: %s", ec.message().c_str());
                        _timer.cancel();
                        return;
                    }

                    boost::asio::async_connect(_sock, endpoint, boost::bind(&tutk_push_operator::on_connect, shared_from_this(), boost::placeholders::_1));
                }

                void on_connect(const boost::system::error_code& ec)
                {
                    if (_dead)
                        return;

                    if (ec)
                    {
                        CDEBUG(DBG_COLOR_RED, "#TutkPush# oconnect-failed, ERR: %s", ec.message().c_str());
                        _timer.cancel();
                        return;
                    }

                    if (_regFlag)
                    {
                        make_push_msg();
                        boost::asio::async_write(_sock, boost::asio::buffer(&_buf.front() , strlen(&_buf.front())), boost::bind(&tutk_push_operator::on_write, shared_from_this(), boost::placeholders::_1, false));
                    }
                    else
                    {
                        make_reg_msg();
                        boost::asio::async_write(_sock, boost::asio::buffer(_buf), boost::bind(&tutk_push_operator::on_write, shared_from_this(), boost::placeholders::_1, true));
                    }
                }

                void on_write(const boost::system::error_code& ec, bool is_register)
                {
                    if (_dead)
                        return;

                    if (ec)
                    {
                        CDEBUG(DBG_COLOR_RED, "#TutkPush# owrite-failed, ERR: %s", ec.message().c_str());
                        _timer.cancel();
                        return;
                    }

                    CDEBUG(DBG_COLOR_RED, "#TutkPush# Info: %s", &_buf.front());
                    _buf.clear();
                    _buf.resize(1024);
                    _recvd_len = 0;
                    _sock.async_read_some(boost::asio::buffer(&_buf.front() + _recvd_len, _buf.size() - _recvd_len - 1), boost::bind(&tutk_push_operator::on_read, shared_from_this(), boost::placeholders::_1, boost::placeholders::_2, is_register));
                }

                void on_read(const boost::system::error_code& ec, size_t byte_transfered, bool is_register)
                {
                    if (_dead)
                        return;

                    if (ec)
                    {
                        CDEBUG(DBG_COLOR_RED, "#TutkPush# oread-failed, ERR: %s", ec.message().c_str());
                        _timer.cancel();
                        return;
                    }

                    _recvd_len += byte_transfered;
                    _buf[_recvd_len] = '\0';
                    const char *pos = strstr(&_buf.front(), "\r\n\r\n");

                    if (pos)
                    {
                        const char *len_pos = strstr(&_buf.front(), "Length");
                        char tmp_pos[9];
                        for (int i = 0; i < 8; ++i)
                        {
                            tmp_pos[i] = *(len_pos + 8 + i);
                        }

                        unsigned int msg_size = atoi(tmp_pos);
                        if ((pos - &_buf[0] + 4 + msg_size) >= _buf.size())
                        {
                            CDEBUG(DBG_COLOR_RED, "#TutkPush# oread-failed, ERR: %s", "Message OverSize");
                            _timer.cancel();
                            return;
                        }

                        int msg_real_size = msg_size - (_recvd_len - (pos - &_buf[0] + 4));
                        if (msg_real_size > 0)
                        {
                            boost::asio::async_read(_sock, boost::asio::buffer(&_buf.front() + _recvd_len, msg_real_size), boost::bind(&tutk_push_operator::on_read, shared_from_this(), boost::placeholders::_1, boost::placeholders::_2, is_register));
                        }
                        else
                        {
                            _buf[pos - &_buf[0] + 4 + msg_size] = '\0';

                            if (is_register)
                            {
                                if (strstr(pos, "200 Success") != NULL)
                                {
                                    _regFlag = true;
                                    tgp_register_flag = false;
                                    CDEBUG(DBG_COLOR_RED, "#TutkPush# oread-success, Info: %s", "Reg OK");
                                }
                            }
                            else
                            {
                                if (strstr(pos, "200 Success") != NULL)
                                {
                                    CDEBUG(DBG_COLOR_RED, "#TutkPush# oread-success, Info: %s", "Push OK");
                                }
                            }

                            _timer.cancel();
                            return;
                        }
                    }
                    else
                    {
                        if (_recvd_len + 1 == _buf.size())
                        {
                            CDEBUG(DBG_COLOR_RED, "#TutkPush# oread-failed, ERR: %s", "Message OverSize");
                            _timer.cancel();
                            return;
                        }
                        else
                        {
                            _sock.async_read_some(boost::asio::buffer(&_buf.front() + _recvd_len, _buf.size() - _recvd_len - 1), boost::bind(&tutk_push_operator::on_read, shared_from_this(), boost::placeholders::_1, boost::placeholders::_2, is_register));
                        }
                    }
                }

                void make_reg_msg()
                {
                    char head[1024]{};

                    int reg_size = sprintf_s(head, sizeof(head), 
                        "GET /tpns?cmd=device&uid=%s HTTP/1.1\r\nHOST: %s\r\nAccept: */*\r\nContent-Length: 0\r\n\r\n",
                        _pm.p2pid.c_str(), _pm.host.c_str());

                    _buf.resize(reg_size);
                    rs_memcpy_s(&_buf.front(), _buf.size(), head, reg_size);
                }

                void make_push_msg()
                {
					unsigned int netPushType = 0;
                    std::string push_type, push_info, push_time = boost::str(boost::format("%02d:%02d:%02d - %02d/%02d/%04d") \
                        % (int)_stP2PAlarmInfo.AlarmTime.hour % (int)_stP2PAlarmInfo.AlarmTime.minute % (int)_stP2PAlarmInfo.AlarmTime.second \
                        % (int)_stP2PAlarmInfo.AlarmTime.month % (int)_stP2PAlarmInfo.AlarmTime.day % (int)_stP2PAlarmInfo.AlarmTime.year);

                    switch (_stP2PAlarmInfo.AlarmType)
                    {
                        case MOTION_ALARM_E:
                        {
                            push_type = "Motion";
                            push_info = "MSG_PUSH_MOTION_VV";
							netPushType = 1;
                        }
                            break;
                        case IO_ALARM_E:
                        {
                            push_type = "IO Alarm";
                            push_info = "MSG_PUSH_IOALARM_VV";
							netPushType = 0;
                        }
                            break;
                        case HDDSTATUS_REGULAR_ALARM_E:
                        {
                        	netPushType = 13;
                            switch (_stP2PAlarmInfo.HddStatusAlarm.HddStatus)
                            {
                                case HDDS_BAD:
                                {
                                    push_type = "HDD Error";
                                    push_info = "MSG_PUSH_HDDALARM_ERROR_VV";
                                }
                                    break;
                                case HDDS_NONE:
                                {
                                    push_type = "HDD Error";
                                    push_info = "MSG_PUSH_HDDALARM_NULL_VV";
                                }
                                    break;
                                case HDDS_FULL:
                                {
                                    push_type = "HDD ALARM";
                                    push_info = "MSG_PUSH_HDDALARM_FULL_VV";
                                }
                                    break;
                                case HDDS_UNFORMAT:
                                {
                                    push_type = "HDD ALARM";
                                    push_info = "MSG_PUSH_HDDALARM_UNFORMAT_VV";
                                }
                                    break;
                                default:
                                {
                                    push_type = "HDD ALARM";
                                    push_info = "MSG_PUSH_HDDALARM_FERROR_VV";
                                }
                                    break;
                            }
                        }
                            break;
                        case MOTION_PIR_ALARM_E:
                        {
                        	netPushType = 35;
                            push_type = "PIR ALARM";
                            push_info = "MSG_PUSH_PIRDALARM_VV";
                        }
                            break;
                        case VIDEO_HIDE_ALARM_E:
                        case INT_MANAGE_ALARM_E:
                        {
                        	netPushType = 31;
                            push_type = "INTELLECT ALARM";
                            push_info = "MSG_PUSH_INTELLECT_VV";
                        }
                            break;
                        default:
                            break;
                    }
                    //CDEBUG(DBG_COLOR_CYAN, "#TutkPush# Info: Alaaaarm ~~~ %s Type: %d", push_info.c_str(), _stP2PAlarmInfo.AlarmType);

                    unsigned int u32ChnInfo[8]{};
                    switch(_stP2PAlarmInfo.AlarmType)
                    {
                        case MOTION_ALARM_E:
                        case IO_ALARM_E:
                        case MOTION_PIR_ALARM_E:
                        case VIDEO_HIDE_ALARM_E:
                        case INT_MANAGE_ALARM_E:
                        {
                            u32ChnInfo[0] = _stP2PAlarmInfo.GeneralAlarm.u32ChannelBit & _stP2PAlarmInfo.GeneralAlarm.s32Status;
                        }
                            break;
                        default:
                            break;
                    }

                    rapidjson::StringBuffer payLoadInfo;

                     
                    do
                    {
						const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
						GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
                        bool is_first_pos = true;
                        std::string payload_detail_info, chn_name, dev_name = pstKeyParam->DeviceName;
                        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
                        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
                        for (int i = 0; i < 256; ++i)
                        {
                            if (u32ChnInfo[i / 32] & (1 << (i % 32)))
                            {
                                chn_name.clear();
                                chn_name = pstOsdParam[i][OSD_CHN_NAME].Content;
                                if (is_first_pos)
                                {
                                    payload_detail_info += dev_name;
                                    payload_detail_info += " - ";

                                    is_first_pos = false;
                                    payload_detail_info += chn_name;
                                }
                                else
                                {
                                    payload_detail_info += ',';
                                    payload_detail_info += chn_name;
                                }
                            }
                        }

                        rapidjson::Writer<rapidjson::StringBuffer> w(payLoadInfo);

                        w.StartObject();
                        w.Key("loc_args");

                        switch(_stP2PAlarmInfo.AlarmType)
                        {
                            case HDDSTATUS_ALARM_E:
                            case HDDSTATUS_REGULAR_ALARM_E:
                            {
                                w.StartArray();
                                w.String(dev_name.c_str());
                                w.String(push_time.c_str());
                                w.EndArray();
                            }
                                break;
                            default:
                            {
                                w.StartArray();
                                w.String(payload_detail_info.c_str());
                                w.String(push_time.c_str());
                                w.EndArray();
                            }
                                break;
                        }

                        std::string title_info;
                        title_info += push_info;
                        title_info += "_TITLE";
                        w.Key("loc_key");
                        w.String(push_info.c_str());
                        w.Key("title_loc_key");
                        w.String(title_info.c_str());
                        w.EndObject();
                    }while(0);

                    std::string encodePayLoadInfo(sl::crypto::base64::encoded_size(payLoadInfo.GetSize()), 0);
                    if(sl::crypto::base64::encode(payLoadInfo.GetString(), payLoadInfo.GetSize(), const_cast<char *>(encodePayLoadInfo.data()), encodePayLoadInfo.size()))
                    {
                    	CDEBUG(DBG_COLOR_CYAN, "#TutkPush# payLoadInfo: %s", payLoadInfo.GetString());
                        while(encodePayLoadInfo.find('+') != std::string::npos)
                            encodePayLoadInfo.replace(encodePayLoadInfo.find('+'), 1, "%2B");
                        while(encodePayLoadInfo.find('/') != std::string::npos)
                            encodePayLoadInfo.replace(encodePayLoadInfo.find('/'), 1, "%2F");
                    }

                    rapidjson::StringBuffer msgPushInfo;

                     
                    do
                    {
                        std::string chn_info = boost::str(boost::format("%u-%u-%u-%u-%u-%u-%u-%u") % u32ChnInfo[0] % u32ChnInfo[1] % u32ChnInfo[2] \
                                        % u32ChnInfo[3] % u32ChnInfo[4] % u32ChnInfo[5] % u32ChnInfo[6] % u32ChnInfo[7]);

                        rapidjson::Writer<rapidjson::StringBuffer> w(msgPushInfo);

                        w.StartObject();
                        w.Key("alarmType");
                        w.Int(netPushType);
                        w.Key("alarmTime");
                        w.String(push_time);

                        switch(_stP2PAlarmInfo.AlarmType)
                        {
                            case HDDSTATUS_ALARM_E:
                            case HDDSTATUS_REGULAR_ALARM_E:
                            {
                                w.Key("hddSubType");
								if(_stP2PAlarmInfo.HddStatusAlarm.HddStatus == HDDS_UNFORMAT)
                                	w.Int(RSNET_HDDSTATUS_UNFORMAT);
								else if(_stP2PAlarmInfo.HddStatusAlarm.HddStatus == HDDS_OK)
									w.Int(RSNET_HDDSTATUS_OK);
								else if(_stP2PAlarmInfo.HddStatusAlarm.HddStatus == HDDS_BAD)
									w.Int(RSNET_HDDSTATUS_BAD);
								else if(_stP2PAlarmInfo.HddStatusAlarm.HddStatus == HDDS_FULL)
									w.Int(RSNET_HDDSTATUS_FULL);
								else if(_stP2PAlarmInfo.HddStatusAlarm.HddStatus == HDDS_RDONLY)
									w.Int(RSNET_HDDSTATUS_FERROR);
								else
								{
									w.Int(RSNET_HDDSTATUS_NULL);
								}
								
                                w.Int(_stP2PAlarmInfo.HddStatusAlarm.HddStatus);
                                w.Key("HDDSN");
                                w.String("");
                                w.Key("HDDModel");
                                w.String("NULL");
                            }
                                break;
                            case IO_ALARM_E:
                            {
                                w.Key("channelID");
                                w.String(chn_info.c_str());
                                w.Key("ioName");
                                w.String("");
                            }
                                break;
                            default:
                            {
                                w.Key("channelID");
                                w.String(chn_info.c_str());
                            }
                                break;
                        }

                        time_t secTime2 = 0, secTime1 = 0;
                        struct tm ptmpTime = { 0 };
                        struct timeval realtime;
                        long long  timedif;
                        localtime_r(&realtime.tv_sec, &ptmpTime);
                        secTime1 = mktime(&ptmpTime);
                        gmtime_r(&realtime.tv_sec, &ptmpTime);
                        secTime2 = mktime(&ptmpTime);
                        timedif = secTime1 /* + tgp_device_interface->GetDstOffsetValue()*/ - secTime2;

                        w.Key("pushID");
                        w.String(_pm.p2pid.c_str());
                        w.Key("timeDiff");
                        w.Int64(timedif);
                        w.EndObject();
                    }while(0);

                    _buf.clear();

                    std::string encodeMsgPushInfo(sl::crypto::base64::encoded_size(msgPushInfo.GetSize()), 0);
                    if(sl::crypto::base64::encode(msgPushInfo.GetString(), msgPushInfo.GetSize(), const_cast<char *>(encodeMsgPushInfo.data()), encodeMsgPushInfo.size()))
                    {
                        DEBUG("#TutkPush# Info: %s", msgPushInfo.GetString());
                        _buf.resize(encodePayLoadInfo.size() + encodeMsgPushInfo.size() + 512);
                        rs_sprintf_s(&_buf.front(),_buf.size(), 
                            "GET /tpns?cmd=event&uid=%s&msg=%s&pushver=2&payload_info=%s HTTP/1.1\r\nHOST: %s\r\nAccept: */*\r\nContent-Length: 0\r\n\r\n",
                            _pm.p2pid.c_str(), encodeMsgPushInfo.c_str(), encodePayLoadInfo.c_str(), _pm.host.c_str());
                    }
                }
            };

            class tutk_push : public boost::enable_shared_from_this<tutk_push>, public boost::asio::coroutine
            {
            private:
                boost::asio::steady_timer _timer;

                bool _dead;
                bool _regFlag;
                bool _pushFlag;
				std::string	_pushEventSid;   
				unsigned int _u32ReadIndex;
				unsigned int _u32ReadPos;
				std::bitset<SUBS_MAX_NUM> _subscribeType;
				ALARM_INFO_S _stP2PAlarmInfo;
                tutk_push_param_t _pm;

            public:
                tutk_push(const tutk_push_param_t &pmt) : _timer(tutk_push_server::get_io_service())
                {
                    _dead = false;
                    _regFlag = false;
                    _pushFlag = false;
                    _pm = pmt;
					_u32ReadIndex = 0;
					_u32ReadPos = 0;
					_subscribeType[SUBS_MOTION] = 1;
					_subscribeType[SUBS_IO] = 1;
					_subscribeType[SUBS_MOTION_PIR] = 1;
					_subscribeType[SUBS_VIDEO_HIDE] = 1;
					_subscribeType[SUBS_INT_MANAGE] = 1;
					_subscribeType[SUBS_HDDSTATUS_REGULAR] = 1;
                }

                ~tutk_push()
                {
                    CDEBUG(DBG_COLOR_RED, "#TutkPush# Info: %s", "Process Over");
                }

                void timerOutHandle()
                {
                    if(_dead)
                        return;

                    go();
                }

                void start_timer(int t)
                {
                    if (_dead)
                        return;

                    _timer.expires_from_now(std::chrono::seconds(t));
                    _timer.async_wait(boost::bind(&tutk_push::timerOutHandle, shared_from_this()));
                }

                void go()
                {
                    if (_dead)
                        return;

        #include <boost/asio/yield.hpp>
                    reenter(this)
                    {
                        while (1)
                        {
                            _pushFlag = get_alarm_msg();
                            if (_pushFlag)
                            {
                                yield start_push_msg();
                            }
                            else
                            {
                                yield start_timer(1);
                            }   
                        }
                    }
        #include <boost/asio/unyield.hpp>
                }

                void start_register()
                {
                    boost::shared_ptr<tutk_push_operator> pushobj = boost::make_shared<tutk_push_operator>(_pm);
                    pushobj->go(false, _stP2PAlarmInfo, boost::bind(&tutk_push::go, shared_from_this()));
                }

                void start_push_msg()
                {
                    boost::shared_ptr<tutk_push_operator> pushobj = boost::make_shared<tutk_push_operator>(_pm);
                    pushobj->go(true, _stP2PAlarmInfo, boost::bind(&tutk_push::go, shared_from_this()));
                }

                bool get_alarm_msg()
                {
                    bool is_need_push = true;
					
                    if (_pushEventSid.empty())
                    {
                        _pushEventSid = newEventManage::instance().CreateSid(); 
                        newEventManage::instance().subscribe(_pushEventSid, _u32ReadIndex, _u32ReadPos, _subscribeType, NO_SNAP, false, 60);
                    }
					
					int ret = 0;
					std::vector<std::shared_ptr<newAlarmBase>> eventV = newEventManage::instance().takeAlarm(_pushEventSid, _u32ReadIndex, _u32ReadPos, ret, 2000, true);
					if (ret == -1) 
					{
						_u32ReadIndex = 0;
						newEventManage::instance().subscribe(_pushEventSid, _u32ReadIndex, _u32ReadPos, _subscribeType, NO_SNAP, false, 60);
					}

                    if (!eventV.empty())
                    {
						if (DisarmManage::Instance()->CheckMobilePush())
						{
							return false;
						}

						std::shared_ptr<newAlarmBase> AlarmBase = eventV[0];
						if (AlarmBase->getAlarmType() != ALARMEVENT)
						{
							return false;
						}
                        if (DisarmManage::Instance()->CheckNvrDisarm())
                        {
                            if (DisarmManage::Instance()->CheckMobilePush())
                            {
                                return false;
                            }
                        }
                        else
                        {
                            if (DisarmManage::Instance()->CheckMobilePush() && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
				            {
				            	return false;
				            }
                        }
						std::shared_ptr<newAlarmEvent> newAlarmEventInfo =  std::dynamic_pointer_cast<newAlarmEvent>(AlarmBase);
						_stP2PAlarmInfo = *(newAlarmEventInfo->getEventInfo());

						const IpcSysJsonPara::PushMsgParam_t *pstPushMsgParam = NULL;
        				GetStructPtrM(pstPushMsgParam, IpcSysJsonPara::PushMsgParam_t, IpcSysJsonPara::TYPE_PUSHMSGPARAM);
                        switch (_stP2PAlarmInfo.AlarmType)
                        {
                            case MOTION_ALARM_E:
                            {
                                if ((pstPushMsgParam->motionAlarm == 0) || (_stP2PAlarmInfo.GeneralAlarm.s32Status == 0))
                                    is_need_push = false;
                            }
                                break;
                            case MOTION_PIR_ALARM_E:
                            {
                                if ((pstPushMsgParam->pirAlarm == 0) || (_stP2PAlarmInfo.GeneralAlarm.s32Status == 0))
                                    is_need_push = false;
                            }
                                break;
                            case IO_ALARM_E:
                            {
                                if ((pstPushMsgParam->ioAlarm == 0) || (_stP2PAlarmInfo.GeneralAlarm.s32Status == 0))
                                    is_need_push = false;
                            }
                                break;
                            case INT_MANAGE_ALARM_E:
                            {
                                if ((pstPushMsgParam->smartAlarm == 0) || (_stP2PAlarmInfo.GeneralAlarm.s32Status == 0))
                                    is_need_push = false;
                            }
                                break;
                            case HDDSTATUS_REGULAR_ALARM_E:
                            {
                                if (pstPushMsgParam->hddPush == 0 || _stP2PAlarmInfo.HddStatusAlarm.HddStatus == HDDS_OK)
                                    is_need_push = false;  
                            }
                                break;
							case VIDEO_HIDE_ALARM_E:
                            {
                                if ((pstPushMsgParam->smartAlarm == 0) || (_stP2PAlarmInfo.GeneralAlarm.s32Status == 0))
                                    is_need_push = false;
                            }
                                break;
                            default:
                                is_need_push = false;
                                break;
                        }

                        if (is_need_push)
                        {
                           //CDEBUG(DBG_COLOR_CYAN, "#TutkPush# Info: Alaaaarm ~~~ Type: %d, Status: %d", _stP2PAlarmInfo.AlarmType,_stP2PAlarmInfo.GeneralAlarm.s32Status);
                        }
                    }
                    else
                    {
                        is_need_push = false;
                    }

                    return is_need_push;
                }
            };

            static void go_internal(const tutk_push_param_t& para)
            {
                tgp_register_flag = true;
                boost::shared_ptr<tutk_push> p = boost::make_shared<tutk_push>(para);
                p->go();
            }

            void start(tutk_push_param_t &para)
            {
                if(!is_running)
                {
                    is_running = true;
                    tutk_push_server::async_call(boost::bind(&go_internal, para));
                }
            }
        }

        void start(tutk_push_param_t &para)
        {
            return __detail::start(para);
        }
    }
}
