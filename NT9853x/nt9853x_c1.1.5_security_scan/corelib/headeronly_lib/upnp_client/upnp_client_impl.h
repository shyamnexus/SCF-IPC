#ifndef __UPNP_CLIENT_IMPL_H__
#define __UPNP_CLIENT_IMPL_H__
#include <boost/asio/steady_timer.hpp>
#include "boost/asio/socket_base.hpp"
#include <boost/asio/ip/tcp.hpp>
#include "boost/asio.hpp"
#include <boost/asio/coroutine.hpp>
#include "boost/enable_shared_from_this.hpp"
#include <boost/make_shared.hpp>
#include <boost/uuid/random_generator.hpp>
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <boost/typeof/typeof.hpp>
#include <functional>
#include <stdlib.h>
#include <securec/securec.h>
#include <boost/format.hpp>
#include <string>
#include <boost/foreach.hpp>
#include <boost/function.hpp>
#include <vector>
#include <string.h>
#include <boost/lexical_cast.hpp>
#include <upnp_client/upnp_client.h>
#include "mxml.h"

#if 1//defined(SUPPORT_UPNP_DISCOVER)
#define MCAST_PORT 1900
#define MCAST_ADDR "239.255.255.250"
#define NOTIFY_MY_HTTP_FORMAT_C   "HTTP/1.1 200 OK\r\n"\
                        "CACHE-CONTROL: max-age=3600\r\n"\
                        "DATE: %s GMT\r\n"\
                        "EXT: \r\n"\
                        "LOCATION: %s\r\n"\
						"SERVER: Linux/3.0.8, UPnP/1.0, Portable SDK for UPnP devices/1.6.17\r\n"\
						"ST: upnp:rootdevice\r\n"\
						"USN: uuid:%s::upnp:rootdevice\r\n\r\n"
#define HTTP_FORMAT_C   "HTTP/1.1 200 OK\r\n"\
                            "CONTENT-LENGTH: %d\r\n"\
                            "CONTENT-TYPE: text/xml \r\n"\
                            "DATE: %s GMT\r\n"\
                            "LAST-MODIFIED: %s GMT\r\n"\
                            "SERVER: Linux/3.0.8, UPnP/1.0, Portable SDK for UPnP devices/1.6.17\r\n"\
                            "X-User-Agent: redsonic\r\n"\
                            "CONNECTION: close\r\n\r\n"

#define NOTIFY_UPNP_C_1 "NOTIFY * HTTP/1.1\r\n"\
                            "HOST: %s:1900\r\n"\
                            "CACHE-CONTROL: max-age=3600\r\n"\
                            "LOCATION: %s\r\n"\
                            "NT: %s\r\n"\
                            "NTS: ssdp:alive\r\n"\
                            "SERVER: Linux/3.0.8, UPnP/1.0, Portable SDK for UPnP devices/1.6.17\r\n"\
                            "USN: uuid:%s\r\n\r\n"
#endif

namespace upnp_client_name_spec
{
	namespace __detail
	{
		namespace pt = boost::property_tree;

		typedef struct
		{
			string inPort;
			string outPort;
			int count;
		}PortInfo;

		class igd_info
		{
		public:
			string _IGDIP;
			string _IGDLC;
			string _IGDPort;
			string _NewInternalClient;
			string _geths;
			std::vector<PortInfo> _portMapsBak;
			map<std::string, std::string> _portMaps;
			RetCB_F _retCB;
			int _updatesec;
		public:
			igd_info()
			{
				_updatesec = 0;
			}
			static igd_info& instance()
			{
				static igd_info sigd;
				return sigd;
			}
		};

		inline void getxmlstring(pt::ptree ptroot, const string &key, string &outstr)
		{
			BOOST_FOREACH(pt::ptree::value_type &v1, ptroot)
			{
				if (!v1.second.data().empty())
				{
					if (v1.first == key)
					{
						outstr = v1.second.data();
						return;
					}
				}
				if (!v1.second.empty())
				{
					if (outstr.empty())
						getxmlstring(v1.second, key, outstr);
				}
			}
		}
		typedef hl::strand::callback<void(const string, std::vector<PortInfo>&, UPNP_OPT_E, bool )> controlcb;
		typedef struct
		{
			string controlURL;
			string IGDIP;
			string IGDPort;
			string IGDLC;
			string NewInternalClient;
		} controlInfo_t;

		class tick_transfer_all_t
		{
			boost::shared_ptr<unsigned long long> _tick;
		public:
			tick_transfer_all_t(const boost::shared_ptr<unsigned long long>& tick) : _tick(tick)
			{

			}

			typedef std::size_t result_type;
			std::size_t operator()(const boost::system::error_code& err, std::size_t size)
			{
				*_tick = 0;
				return boost::asio::transfer_all()(err, size);
			}
		};
		class Upnp_Search : public boost::enable_shared_from_this<Upnp_Search>, public hl::strand::cpu
		{
		public:
			//typedef hl::strand::callback<void(const string &ip, const string &port, const string &lc,const string &interIp, const string &resp)> cb_func_t;
			Upnp_Search(cb_func_t cb) :_udpMultiSock(get_strand()), _udptimer(get_strand())
			{
				_cb = cb;
				_dead = false;
				_recv_tick = 0;
				_recvbuf[RSUPNP_HANDLE_BUFF_SIZE - 1] = '\0';
			}
			~Upnp_Search()
			{
				DBG_UPNP_PRINT(DLEVE_DBG, "---search over----=%p\n",this);
			}
			inline void search()
			{
				if (_dead)
					return;
				DBG_UPNP_PRINT(DLEVE_DBG, "---search start----=%p\n", this);
				_sendEndpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::address::from_string("239.255.255.250"), 1900);
				boost::system::error_code recrcode, ecode;
				boost::asio::ip::multicast::enable_loopback option(false);
				_udpMultiSock.open(boost::asio::ip::udp::v4(), recrcode);
				if (recrcode)
				{
					//DBG_UPNP_PRINT(DLEVE_ERR, "------open error =%s--\n", recrcode.message().c_str());
					return;
				}
				_udpMultiSock.set_option(boost::asio::ip::udp::socket::reuse_address(true), ecode);
				if (recrcode)
				{
					//DBG_UPNP_PRINT(DLEVE_ERR, "------set_option error =%s--\n", recrcode.message().c_str());
					_udpMultiSock.close();
					return;
				}
				_udpMultiSock.set_option(option, ecode);
				if (recrcode)
				{
					//DBG_UPNP_PRINT(DLEVE_ERR, "------set_option error =%s--\n", recrcode.message().c_str());
					_udpMultiSock.close();
					return;
				}
				GetAllIntefaceIpaddr(_interface_ips);
				std::string sg;
				start_timeout(1);
				makeMsearchXml(sg);
				udpSendMsg(sg);
				udpRecMsg();

			}

		private:
			string _IGDIP;
			string _IGDPort;
			string _IGDLC;
			std::vector<string> _interface_ips;
			string _udptimerflag;
			boost::asio::ip::udp::endpoint _sendEndpoint;
			boost::asio::ip::udp::endpoint _srcEndpoint;
			boost::asio::ip::udp::socket _udpMultiSock;
			boost::asio::steady_timer _udptimer;
			cb_func_t _cb;
			bool _dead;
			unsigned int _recv_tick;
			std::vector<char> _sendbuf;
			char _recvbuf[RSUPNP_HANDLE_BUFF_SIZE];

			void on_timeout()
			{
				if (_dead)
					return;
				if (_recv_tick >= 10)
				{
					_udpMultiSock.close();
					_udptimerflag = "udp recv timeout";
					_cb(_IGDIP, _IGDPort, _IGDLC, igd_info::instance()._NewInternalClient, _udptimerflag);
					_dead = true;
				}
				_recv_tick++;
				start_timeout(1);
			}

			void start_timeout(int sec)
			{
				if (_dead)
					return;

				_udptimer.expires_from_now(std::chrono::seconds(sec));
				_udptimer.async_wait(HL_STRAND_BIND(&Upnp_Search::on_timeout, shared_from_this()));
			}

			inline void  udpRecMsg()
			{
				if (_dead)
					return;
				_udpMultiSock.async_receive_from(boost::asio::buffer(_recvbuf, sizeof(_recvbuf) - 1), _srcEndpoint,
					HL_STRAND_BIND(&Upnp_Search::handle_udp_rec_msg, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			inline void  handle_udp_rec_msg(const boost::system::error_code &er, size_t reclen)
			{
				if (_dead)
				{
					DBG_UPNP_PRINT(DLEVE_ERR, "--------\n");
					return;
				}
				DBG_UPNP_PRINT(DLEVE_ERR, "-----starthand---\n");
				_recv_tick = 0;
				_recvbuf[reclen] = '\0';
				if (er || reclen == 0)
				{
					//DBG_UPNP_PRINT(DLEVE_ERR, "---setoption error=%s\n", er.message().c_str());
					_udptimerflag  = "udp recv msg error";
					_cb(_IGDIP, _IGDPort, _IGDLC, igd_info::instance()._NewInternalClient, _udptimerflag);
					_udptimerflag.clear();
					_udpMultiSock.close();
					_dead = true;
					return;
				}

                const char *tmp;
				if ((tmp = strcasestr(_recvbuf, "LOCATION")) != NULL && strcasestr(_recvbuf, "urn:schemas-upnp-org:device:InternetGatewayDevice:1") != NULL)
				{
					const char *phttp = strcasestr(tmp, "http");
					if (phttp != NULL)
					{
						if (parseIGDUrl(phttp) == 0)
						{
							_udptimerflag.clear();
						}
						igd_info::instance()._IGDIP = _IGDIP;
						igd_info::instance()._IGDLC = _IGDLC;
						igd_info::instance()._IGDPort = _IGDPort;
						DBG_UPNP_PRINT(DLEVE_ERR, "ip=%s, port=%s, lc=%s\r\n", _IGDIP.c_str(),_IGDPort.c_str(), _IGDLC.c_str());
					}
				}
				else
				{
					DBG_UPNP_PRINT(DLEVE_ERR, "can not find IGD\r\n");
				}
				_udptimerflag.clear();

				if (_IGDLC.empty())
				{
					_udptimerflag = "udp recv msg error";
				}
				_dead = true;
				_cb(_IGDIP, _IGDPort, _IGDLC, igd_info::instance()._NewInternalClient,_udptimerflag);
			}
			void handle_send_msg(const boost::system::error_code &er, size_t reclen)
			{
				if (er)
				{
					//DBG_UPNP_PRINT(DLEVE_ERR, "---sendmsg error=%s\n", er.message().c_str());
				}
			}
			void  udpSendMsg(std::string &sg)
			{
				if (_dead)
					return;
				_sendbuf.clear();
				_sendbuf.resize(sg.size());
				memcpy_s(&_sendbuf.front(), sg.size(), (const void*)sg.c_str(), sg.size());

				BOOST_AUTO(on_send_to, HL_STRAND_BIND(&Upnp_Search::handle_send_msg, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				boost::system::error_code ec;
				for (BOOST_AUTO(it, _interface_ips.begin()); it != _interface_ips.end(); ++it)
				{
					boost::asio::ip::address_v4 local_interface = boost::asio::ip::address_v4::from_string(*it);
					_udpMultiSock.set_option(boost::asio::ip::multicast::outbound_interface(local_interface),ec);
					if (ec)
					{
						//DBG_UPNP_PRINT(DLEVE_ERR, "---setoption error=%s\n", ec.message().c_str());
						return;
					}
					_udpMultiSock.async_send_to(boost::asio::buffer(_sendbuf, _sendbuf.size()), _sendEndpoint, on_send_to);
				}
				DBG_UPNP_PRINT(DLEVE_ERR, "udp send search msg\n");
			}

			char  parseIGDUrl(const char *purl)
			{
				if (_dead)
					return 0;
				_IGDIP.clear();
				_IGDLC.clear();
				_IGDPort.clear();
				const char *p = purl + 7;
				int i = 0, j = 0, flag = 0;
				if (strstr(p, "\r\n") == NULL)
				{
					DBG_UPNP_PRINT(DLEVE_ERR, "can't find igd\r\n");
					return 0;
				}
				while (1)
				{
					if (*p == '\r')
						break;
					if (*p == ':')
					{
						flag = 1;
						i = 0;
					}
					else if (*p == '/')
					{
						flag = 2;
					}

					if (flag == 0 && i < 31)
					{
						_IGDIP += *p;
						i++;
					}
					if (flag == 1 && *p != ':' && i < 7)
					{
						_IGDPort += *p;
						i++;
					}

					if (flag == 2 && j < 127)
					{
						_IGDLC += *p;
						j++;
					}
					p++;
				}
				return 1;
			}


			void makeMsearchXml(std::string &sg)
			{
				sg = "M-SEARCH * HTTP/1.1\r\n";
				sg += "HOST: 239.255.255.250:1900\r\n";
				sg += "ST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n";
				sg += "MAN: \"ssdp:discover\"\r\n";
				sg += "MX: 2\r\n\r\n";
			}

			void GetAllIntefaceIpaddr(std::vector<string>& interface_ips)
			{
				int socketfd = socket(PF_INET, SOCK_DGRAM, 0);
				if (socketfd < 0)
					return;

				char data[RSUPNP_HANDLE_BUFF_SIZE];
				ifconf ifc;
				ifc.ifc_len = sizeof(data);
				ifc.ifc_buf = data;
				if (ioctl(socketfd, SIOCGIFCONF, &ifc) < 0)
				{
					close(socketfd);
					DBG_UPNP_PRINT(DLEVE_ERR, "get local ip error\n");
					return;
				}

				ifreq* ifr = ifc.ifc_req;
				const size_t nInterfaces = ifc.ifc_len / sizeof(ifreq);
				for (size_t i = 0; i < nInterfaces; ++i)
				{

					ifreq* item = &ifr[i];

					if (ioctl(socketfd, SIOCGIFFLAGS, item) < 0 ||
						(item->ifr_flags & IFF_UP) == 0 ||
						(item->ifr_flags & IFF_LOOPBACK) ||
						strcasestr(item->ifr_name, ":") != NULL ||
						strcasestr(item->ifr_name, "ppp") != NULL)
						continue;



					unsigned char *addr = (unsigned char *)&((sockaddr_in *)(&item->ifr_addr))->sin_addr.s_addr;
					char ip[16];
					sprintf_s(ip, sizeof(ip),"%d.%d.%d.%d", addr[0], addr[1], addr[2], addr[3]);
					DBG_UPNP_PRINT(DLEVE_ERR, "-----i=%d, name=%s, ip=%s\n", i, item->ifr_name, ip);
					if (strcmp(igd_info::instance()._geths.c_str(), item->ifr_name) == 0)
					{
						igd_info::instance()._NewInternalClient =ip;
					}
					interface_ips.push_back(ip);
				}
				close(socketfd);
			}
		};

		class Upnp_Control : public boost::enable_shared_from_this<Upnp_Control>, public hl::strand::cpu
		{
		public:
			Upnp_Control(UPNP_OPT_E opt) :_ControlTimer(get_strand()), _ControlSock(get_strand())
			{
				_opt = opt;
				_dead = false;
				_tcpreclen = 0;
				_time_tik = boost::make_shared<unsigned long long>(0);
				_recvbuf[RSUPNP_HANDLE_BUFF_SIZE - 1] = '\0';
				DBG_UPNP_PRINT(DLEVE_DBG, "_tcpreclen=%d,-opt=%d,this=%p\n", _tcpreclen, _opt, this);
			}
			~Upnp_Control()
			{
				DBG_UPNP_PRINT(DLEVE_DBG, "---opt %d, over,this=%p\n", _opt, this);
				_ControlTimer.cancel();
				_ControlSock.close();
			}

			void run_control(const std::vector<PortInfo> &portMaps, const controlcb &ccb, const controlInfo_t &info)
			{
				HL_STRAND_ENSURE(&Upnp_Control::run_control, shared_from_this(), portMaps, ccb, info);
				if (_dead)
					return;
				_ccb = ccb;
				_portMaps = portMaps;
				_controlURL = info.controlURL;
				_IGDIP = info.IGDIP;
				_IGDPort = info.IGDPort;
				_IGDLC = info.IGDLC;
				_NewInternalClient = info.NewInternalClient;
				boost::asio::ip::tcp::endpoint tcpEndpoint;

				if (_opt == GET_IP_E)
					_ctrstring = "Get ip tcp connect time out";
				if (_opt == ADD_PORT_E)
					_ctrstring = "add map tcp connect time out";
				if (_opt == DEL_PORT_E)
					_ctrstring = "del map tcp connect time out";
				if (_opt == GET_CTR_RUL_E)
					_ctrstring = "get ctrurl tcp connect time out";
				DBG_UPNP_PRINT(DLEVE_DBG, "---this %p,opt=%d, start,ip=%s, port=%s\n", this, _opt, _IGDIP.c_str(),_IGDPort.c_str());
				start_timeout(1, HL_STRAND_BIND(&Upnp_Control::TimeOut_handle, shared_from_this()));
				tcpEndpoint = boost::asio::ip::tcp::endpoint(boost::asio::ip::address::from_string(_IGDIP), atoi(_IGDPort.c_str()));
				creatTcpConnect(tcpEndpoint, HL_STRAND_BIND(&Upnp_Control::tcp_connect, shared_from_this(), std::placeholders::_1));
			}
		private:
			string _ctrstring;
			boost::asio::steady_timer _ControlTimer;
			boost::asio::ip::tcp::socket _ControlSock;
			boost::shared_ptr<unsigned long long > _time_tik;

			UPNP_OPT_E _opt;
			std::vector<PortInfo> _portMaps;
			controlcb _ccb;
			unsigned int _tcpreclen;
			bool _dead;
			char _recvbuf[RSUPNP_HANDLE_BUFF_SIZE];
			string _controlURL;
			string _IGDIP;
			string _IGDPort;
			string _IGDLC;
			string _NewInternalClient;
			std::vector<char> _sendbuf;

			void TimeOut_handle()
			{
				if (_dead)
					return;
				if ((*_time_tik)++ > 20)
				{
					DBG_UPNP_PRINT(DLEVE_DBG, "---this %p,opt=%d, timeout, reasonstr=%s\n", this, _opt, _ctrstring.c_str());
					_ccb(_ctrstring, _portMaps, _opt, false);
					_ctrstring.clear();
					_ControlSock.close();
					_dead = true;
					return;
				}

				start_timeout(1, HL_STRAND_BIND(&Upnp_Control::TimeOut_handle, shared_from_this()));
			}
			template<typename F>
			void start_timeout(int sec, BOOST_ASIO_MOVE_ARG(F) f)
			{
				if (_dead)
					return;
				_ControlTimer.expires_from_now(std::chrono::seconds(sec));
				_ControlTimer.async_wait(BOOST_ASIO_MOVE_CAST(F)(f));
			}
			template<typename F>
			void creatTcpConnect(boost::asio::ip::tcp::endpoint  &ed, BOOST_ASIO_MOVE_ARG(F) f)
			{
				if (_dead)
					return;
				boost::system::error_code recrcode;
				_ControlSock.open(boost::asio::ip::tcp::v4(), recrcode);
				if (recrcode)
				{
					//DBG_UPNP_PRINT(DLEVE_DBG, "terror=%s\n", recrcode.message().c_str());
					return;
				}
				_ControlSock.async_connect(ed, BOOST_ASIO_MOVE_CAST(F)(f));
			}
			void  makeDelMapXml(const std::string &inport, const std::string &outport)
			{
				if (_dead)
					return;
				pt::ptree pdt;
				std::ostringstream sbo;
				std::string typs = "http://schemas.xmlsoap.org/soap/envelope/";
				std::string tt = "http://schemas.xmlsoap.org/soap/encoding/";
				pt::ptree &tree = pdt.add_child("s:Envelope", pt::ptree());
				tree.put("<xmlattr>.xmlns:s", typs);
				tree.put("<xmlattr>.s:encodingStyle", tt);
				pt::ptree &node = tree.add_child("s:Body.u:DeletePortMapping", pt::ptree());
				node.put("NewRemoteHost", "XYZ");

				node.put("NewExternalPort", outport);
				node.put("NewProtocol", "TCP");
				node.put("<xmlattr>.xmlns:u", "urn:schemas-upnp-org:service:WANIPConnection:1");
				pt::write_xml(sbo, pdt);
				std::string sendbuf = sbo.str();
				int sl = sendbuf.find("XYZ");
				sendbuf.erase(sl, 3);
				int len = sendbuf.size();
				char tmp[8];
				sprintf_s(tmp, sizeof(tmp), "%d", len);
				std::string tms;
				tms = "POST " + _controlURL + " HTTP/1.1\r\n";
				tms += "Host: " + _IGDIP + ':' + _IGDPort + "\r\n";
				tms += "Connection: Close\r\n";
				tms += "SOAPAction: \"urn:schemas-upnp-org:service:WANIPConnection:1#DeletePortMapping\"\r\n";
				tms += "Content-Type: text/xml\r\n";
				tms += "Content-Length: ";
				tms += tmp;
				tms += "\r\n";
				tms += "User-Agent: Linux/12.1, UPnP/1.0\r\n\r\n";
				tms += sendbuf;
				_sendbuf.clear();
				_sendbuf.resize(tms.size());

				memcpy_s(&(_sendbuf.front()), tms.size(), (const void*)tms.c_str(), tms.size());
			}
			void makeGetIPmsg()
			{
				if (_dead)
					return;
				pt::ptree pdt;
				std::ostringstream sbo;
				std::string typs = "http://schemas.xmlsoap.org/soap/envelope/";
				std::string tt = "http://schemas.xmlsoap.org/soap/encoding/";
				pt::ptree &tree = pdt.add_child("s:Envelope", pt::ptree());
				tree.put("<xmlattr>.xmlns:s", typs);
				tree.put("<xmlattr>.s:encodingStyle", tt);
				pt::ptree &node = tree.add_child("s:Body.u:GetExternalIPAddress", pt::ptree());

				node.put("<xmlattr>.xmlns:u", "urn:schemas-upnp-org:service:WANIPConnection:1");
				pt::write_xml(sbo, pdt);
				std::string sendbuf = sbo.str();
				int len = sendbuf.size();
				char tmp[8];
				sprintf_s(tmp, sizeof(tmp), "%d", len);
				std::string tms;
				tms = "POST " + _controlURL + " HTTP/1.1\r\n";
				tms += "Host: " + _IGDIP + ':' + _IGDPort + "\r\n";
				tms += "Connection: Close\r\n";
				tms += "SOAPAction: \"urn:schemas-upnp-org:service:WANIPConnection:1#GetExternalIPAddress\"\r\n";
				tms += "Content-Type: text/xml\r\n";
				tms += "Content-Length: ";
				tms += tmp;
				tms += "\r\n";
				tms += "User-Agent: Linux/12.1, UPnP/1.0\r\n\r\n";
				tms += sendbuf;
				_sendbuf.clear();
				_sendbuf.resize(tms.size());
				memcpy_s(&(_sendbuf.front()), tms.size(), (const void*)tms.c_str(), tms.size());
			}
			void makeGetControlUrlMsg()
			{
				if (_dead)
					return;

				std::string tms;
				tms = "GET " + _IGDLC + " HTTP/1.1\r\n";
				tms += "Host: " + _IGDIP + ':' + _IGDPort + "\r\n";
				tms += "Connection: Close\r\n";
				tms += "User-Agent: Linux/12.1, UPnP/1.0\r\n\r\n";
				_sendbuf.clear();
				_sendbuf.resize(tms.size());
				memcpy_s(&(_sendbuf.front()), tms.size(), (const void*)tms.c_str(), tms.size());
				DBG_UPNP_PRINT(DLEVE_DBG, "send:%s\n", tms.c_str());

			}
			void  makeMapMsg(const std::string &inport, const std::string &outport)
			{
				if (_dead)
					return;
				pt::ptree pdt;
				std::ostringstream sbo;
				std::string typs = "http://schemas.xmlsoap.org/soap/envelope/";
				std::string tt = "http://schemas.xmlsoap.org/soap/encoding/";
				pt::ptree &tree = pdt.add_child("s:Envelope", pt::ptree());
				tree.put("<xmlattr>.xmlns:s", typs);
				tree.put("<xmlattr>.s:encodingStyle", tt);
				pt::ptree &node = tree.add_child("s:Body.u:AddPortMapping", pt::ptree());
				node.put("NewRemoteHost", "XYZ");
				node.put("NewExternalPort", outport);
				node.put("NewProtocol", "TCP");
				node.put("NewInternalPort", inport);
				node.put("NewInternalClient", _NewInternalClient);
				node.put("NewEnabled", "1");
				node.put("NewPortMappingDescription", "UpnpClient");
				if(igd_info::instance()._updatesec <= 0)
					node.put("NewLeaseDuration", "600");
				else
				{
					boost::format fb("%1%");
					fb % igd_info::instance()._updatesec;
					node.put("NewLeaseDuration", fb.str());
				}
				node.put("<xmlattr>.xmlns:u", "urn:schemas-upnp-org:service:WANIPConnection:1");
				pt::write_xml(sbo, pdt);
				std::string sendbuf = sbo.str();
				int sl = sendbuf.find("XYZ");
				sendbuf.erase(sl, 3);
				int len = sendbuf.size();
				char tmp[8];
				sprintf_s(tmp, sizeof(tmp), "%d", len);

				std::string tms;
				tms = "POST " + _controlURL + " HTTP/1.1\r\n";
				tms += "Host: " + _IGDIP + ':' + _IGDPort + "\r\n";
				tms += "Connection: Close\r\n";
				tms += "SOAPAction: \"urn:schemas-upnp-org:service:WANIPConnection:1#AddPortMapping\"\r\n";
				tms += "Content-Type: text/xml\r\n";
				tms += "Content-Length: ";
				tms += tmp;
				tms += "\r\n";
				tms += "User-Agent: Linux/12.1, UPnP/1.0\r\n\r\n";
				tms += sendbuf;
				_sendbuf.clear();
				_sendbuf.resize(tms.size());
				memcpy_s(&(_sendbuf.front()), tms.size(), (const void*)tms.c_str(), tms.size());
				//DBG_UPNP_PRINT(DLEVE_DBG, "map xml:%s\n", tms.c_str());
			}
			void tcp_connect(const boost::system::error_code &er)
			{
				if (_dead)
					return;
				_ctrstring.clear();
				if (er || _IGDIP.size() == 0)
				{
					//DBG_UPNP_PRINT(DLEVE_ERR, "--can not connect IGD :%s\r\n", er.message().c_str());
					if (er)
					{
						_ctrstring = er.message();
					}
					return;
				}
				if (_opt == GET_IP_E)
				{
					_ctrstring = "Get ip tcp send time out";
					makeGetIPmsg();
				}
				if (_opt == GET_CTR_RUL_E)
				{
					_ctrstring = "Get control url tcp send time out";
					makeGetControlUrlMsg();
				}
				if (_opt == ADD_PORT_E)
				{
					_ctrstring = "make map tcp send time out";
					if (_portMaps.size() != 0)
					{
						makeMapMsg(_portMaps.begin()->inPort, _portMaps.begin()->outPort);
					}
					else
					{
						return;
					}
				}
				if (_opt == DEL_PORT_E)
				{
					if (_portMaps.size() != 0)
						makeDelMapXml(_portMaps.begin()->inPort, _portMaps.begin()->outPort);
					else
						return;
				}
				DBG_UPNP_PRINT(DLEVE_DBG, "port=%d,opt=%d,this=%p\n", _ControlSock.local_endpoint().port(),_opt,this);

				_ControlSock.async_send(boost::asio::buffer(_sendbuf, _sendbuf.size()), HL_STRAND_BIND(&Upnp_Control::tcp_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
			void  tcp_send(const boost::system::error_code &er, std::size_t slen)
			{
				if (_dead)
					return;
				_ctrstring.clear();
				if (er)
				{
					_ctrstring = er.message();

					//DBG_UPNP_PRINT(DLEVE_ERR, "can not send tcpmsg to IGD :%s\r\n", er.message().c_str());
					return;
				}
				if (_opt == GET_IP_E)
					_ctrstring = "Get ip tcp recv time out";
				if (_opt == ADD_PORT_E)
					_ctrstring = "add map tcp recv time out";
				if (_opt == DEL_PORT_E)
					_ctrstring = "del map tcp recv timeout";
				if (_opt == GET_CTR_RUL_E)
					_ctrstring = "get control url timeout";

				boost::asio::async_read(_ControlSock, boost::asio::buffer(_recvbuf, sizeof(_recvbuf) - 1), tick_transfer_all_t(_time_tik),HL_STRAND_BIND(&Upnp_Control::handle_tcp_recmsg, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}
			void  handle_tcp_recmsg(const boost::system::error_code &er, std::size_t slen)
			{
				if (_dead)
					return;
				DBG_UPNP_PRINT(DLEVE_DBG, "recv tcpmsg len :%d slen=%d _opt=%d\n", _tcpreclen,slen,_opt);

				if (er && slen <= 0)
				{
					string tmp;
					if (er)
					{
						//DBG_UPNP_PRINT(DLEVE_ERR, "recv tcpmsg  :%s\r\n", er.message().c_str());
						_ctrstring = er.message();
					}
					else
					{
						_ctrstring = "recv msg len error";
					}

					return;
				}

				_tcpreclen += slen;
				const char *ptmp = strstr(_recvbuf, "\r\n\r\n");
				if (ptmp == NULL)
				{
					if (_tcpreclen < sizeof(_recvbuf))
					{
						boost::asio::async_read(_ControlSock, boost::asio::buffer(_recvbuf + _tcpreclen, sizeof(_recvbuf) - 1 - _tcpreclen), tick_transfer_all_t(_time_tik), HL_STRAND_BIND(&Upnp_Control::handle_tcp_recmsg, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					}
					else
					{
						DBG_UPNP_PRINT(DLEVE_ERR, "recv tcpmsg len :%d\r\n", slen);
						_ctrstring = "tcp recv msg too long";
					}
					return;
				}
				const char *pt;
				if ((pt = strcasestr(_recvbuf, "Content-Length")) != NULL)
				{
					pt = pt + strlen("Content-Length: ");
					unsigned int len = atoi(pt);
					if (len > _tcpreclen && _tcpreclen < sizeof(_recvbuf) && len < sizeof(_recvbuf))
					{
						boost::asio::async_read(_ControlSock, boost::asio::buffer(_recvbuf + _tcpreclen, sizeof(_recvbuf) - 1 - _tcpreclen), tick_transfer_all_t(_time_tik),HL_STRAND_BIND(&Upnp_Control::handle_tcp_recmsg, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
						return;
					}
				}
				else if (pt == strcasestr(_recvbuf, "\"chunked\"\r\n") && strstr(_recvbuf, "\r\n0\r\n") == NULL)
				{
					if (_tcpreclen < sizeof(_recvbuf))
					{
						boost::asio::async_read(_ControlSock, boost::asio::buffer(_recvbuf + _tcpreclen, sizeof(_recvbuf) - 1 - _tcpreclen), tick_transfer_all_t(_time_tik), HL_STRAND_BIND(&Upnp_Control::handle_tcp_recmsg, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
						return;
					}
				}
				_ctrstring.clear();
				_ControlTimer.cancel();

				_recvbuf[_tcpreclen] = '\0';
				int offset = ptmp - _recvbuf + 4;

				if (_opt == GET_IP_E)
					parseExternIP(offset);
				else if (_opt == GET_CTR_RUL_E)
					parseControlUrl(offset);
				else if (_opt == ADD_PORT_E || _opt == DEL_PORT_E)
					parseRecvMsg();
				_dead = true;
			}

			void  parseRecvMsg()
			{
				if (_dead)
					return;
				if (strcasestr(_recvbuf, "200 OK") == NULL)
                {
					const char *pec = strcasestr(_recvbuf, "<errorCode>");
					const char *pes = strcasestr(_recvbuf, "<errorDescription>");
					string scode;
					string sstr;
					if (pec != NULL && strcasestr(_recvbuf, "</errorCode>"))
					{

						pec += strlen("<errorCode>");
						while (*pec != '<')
						{
							scode += *pec;
							pec++;
						}
					}
					if (pes != NULL && strcasestr(_recvbuf, "</errorDescription>"))
					{

						pes += strlen("<errorDescription>");
						while (*pes != '<')
						{
							sstr += *pes;

							pes++;
						}
					}
                    string ers = scode + " " + sstr;
					_ccb(ers, _portMaps, _opt, false);
				}
				else
				{
					string sb = "200 success";
					_ccb(sb, _portMaps, _opt, true);
				}
			}
			char  parseControlUrl(int offset)
			{

				if (_dead)
					return -1;
				bool flag = false;
				try
				{
					pt::ptree tree;
					std::istringstream sism;
					sism.str(_recvbuf + offset);
					pt::read_xml(sism, tree);
					pt::ptree &subtree = tree.get_child("root.device.deviceList.device.deviceList.device.serviceList");
					string tmp = subtree.get<string>("service.serviceType");

					BOOST_FOREACH(pt::ptree::value_type &v, subtree)
					{
						if (!v.second.empty())
						{
							pt::ptree psub = v.second;
							if (psub.get<string>("serviceType") == "urn:schemas-upnp-org:service:WANIPConnection:1")
							{
								_ctrstring = psub.get<std::string>("controlURL");
								_controlURL = _ctrstring;
								flag = true;
								break;
							}
						}
					}
				}
				catch (std::exception& e)
				{
					std::cout << "[parseIGDXml] info : parse xml (" << e.what() << ")\n";
				}
				if (_ctrstring.empty())
				{
					_ctrstring = "parse xml error";
				}
				else
				{
					DBG_UPNP_PRINT(DLEVE_DBG, "_ctrstring=%s\n", _ctrstring.c_str());
				}

				_ccb(_ctrstring, _portMaps, _opt, flag);
				return 0;
			}

			void  parseExternIP(int offset)
			{
				if (_dead)
					return;
				if (strcasestr(_recvbuf, "200 OK") == NULL)
				{
					DBG_UPNP_PRINT(DLEVE_ERR, "upnp map or del failed:%s\n", _recvbuf);
					const char *pec = strcasestr(_recvbuf, "<errorCode>");
					const char *pes = strcasestr(_recvbuf, "<errorDescription>");
					string scode;
					string sstr;
					if (pec != NULL && strcasestr(_recvbuf, "</errorCode>"))
					{

						pec += strlen("<errorCode>");
						while (*pec != '<')
						{
							scode += *pec;
							pec++;
						}
					}
					if (pes != NULL && strcasestr(_recvbuf, "</errorDescription>"))
					{

						pes += strlen("<errorDescription>");
						while (*pes != '<')
						{
							sstr += *pes;

							pes++;
						}
					}
                    string ers = scode + " " + sstr;
					_ccb(ers, _portMaps, _opt, false);
				}
				else
                {
					try
					{
						pt::ptree tree;
						std::istringstream sism;
						sism.str(_recvbuf + offset);
						pt::read_xml(sism, tree);
						std::string ipaddr;
						getxmlstring(tree, "NewExternalIPAddress", ipaddr);
						_ccb(ipaddr, _portMaps, _opt, true);

					}
					catch (std::exception& e)
                    {
						_ccb("parse Extern IP error ", _portMaps, _opt, false);
						DBG_UPNP_PRINT(DLEVE_ERR, "---error:%s, buf:%s\n", e.what(), _recvbuf);
					}
				}
			}
		};

		class Upnp_Client : public boost::enable_shared_from_this<Upnp_Client>, public boost::asio::coroutine, public hl::strand::cpu
		{
		public:

			std::string _IGDIP;
			std::string _IGDLC;
			std::string _IGDPort;
			std::string _controlURL;
			std::string _tcpsendbuf;
			string _NewInternalClient;
			string _externIpaddr;
			string _eths;
			RetCB_F _RetCB;
			std::vector<PortInfo> _portMaps;
			std::vector<PortInfo> _curPortMaps;
			std::vector<PortInfo> _DelportMaps;

			std::vector<PortInfo> _mportMapsBak;
			bool _dead;
		public:

			/********************
			@param describe
			maps:The first string is an internal port, and the second string is an external port
			retCB: State return function
			ethstring: The name of the network port that connects the router.
			*********************/
			Upnp_Client(std::vector<PortInfo> &maps, std::vector<PortInfo> &delmaps, RetCB_F retCB, string &ethstring)
			{
				DBG_UPNP_PRINT(DLEVE_DBG, "---creat----,this=%p\n", this);
				_dead = false;
				_RetCB = retCB;
				_eths = ethstring;
				_portMaps = maps;
				_DelportMaps = delmaps;
			}
			~Upnp_Client()
			{
				DBG_UPNP_PRINT(DLEVE_DBG, "--------close,this=%p\n", this);
			}

			void serverStar()
			{
				HL_STRAND_ENSURE(&Upnp_Client::serverStar, shared_from_this());
				go();
			}
			void StopUpnpClient(bool no_del_all)
			{
				HL_STRAND_ENSURE(&Upnp_Client::StopUpnpClient, shared_from_this(), no_del_all);
				_DelportMaps = _mportMapsBak;
				_portMaps.clear();
				if (no_del_all)
					_dead = true;
				else
					go();
			}

		private:
			void startSearch()
			{
				if (_dead)
					return;
				if (!_IGDLC.empty())
				{
					go();
					return;
				}
				boost::shared_ptr<Upnp_Search> psearch = boost::make_shared<Upnp_Search>(HL_STRAND_BIND(&Upnp_Client::search_cb,shared_from_this(),std::placeholders::_1,std::placeholders::_2,std::placeholders::_3,std::placeholders::_4,std::placeholders::_5));
				psearch->search();
			}
			void startGetExternIP()
			{
				if (_dead)
					return;
				DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p\n", this);
				if (_controlURL.empty() || !_externIpaddr.empty())
				{
					DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p\n", this);
					go();
					return;
				}
				boost::shared_ptr<Upnp_Control> pGetIp = boost::make_shared<Upnp_Control>(GET_IP_E);
				controlInfo_t info;
				info.controlURL = _controlURL;
				info.IGDIP = _IGDIP;
				info.IGDPort = _IGDPort;
				info.IGDLC = _IGDLC;
				info.NewInternalClient = _NewInternalClient;
				pGetIp->run_control(_curPortMaps, HL_STRAND_BIND(&Upnp_Client::controlCB, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4), info);
			}
			template <typename Target, typename Source>
			inline bool my_lexical_cast(const Source &s, Target &t)
			{
				try
				{
					t = boost::lexical_cast<Target>(s);
				}
				catch (const boost::bad_lexical_cast &e)
				{
					return false;
				}
				return true;
			}
			void startGetCtrUrl()
			{
				if (_dead || _IGDIP.empty())
					return;
				DBG_UPNP_PRINT(DLEVE_DBG, "url=%s,this=%p\n", _controlURL.c_str(), this);
				if (_IGDIP.find('.') == std::string::npos)
				{
					DBG_UPNP_PRINT(DLEVE_DBG, "ipaddr error\n");
					return;
				}
				int tmp;
				if (!my_lexical_cast(_IGDPort, tmp))
				{
					DBG_UPNP_PRINT(DLEVE_DBG, "ipaddr error\n");
					return;
				}
				if (_controlURL.empty())
				{
					boost::shared_ptr<Upnp_Control> pc = boost::make_shared<Upnp_Control>(GET_CTR_RUL_E);

					controlInfo_t info;
					info.controlURL = _controlURL;
					info.IGDIP = _IGDIP;
					info.IGDPort = _IGDPort;
					info.IGDLC = _IGDLC;
					info.NewInternalClient = _NewInternalClient;

					pc->run_control(_curPortMaps, HL_STRAND_BIND(&Upnp_Client::controlCB, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4), info);
				}
				else
					go();
			}

			void  startAddMap()
			{

				if (_dead)
					return;

				if (!_DelportMaps.empty())
				{
					if (_controlURL.empty())
					{
						DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p\n", this);
						return;
					}
					if (_portMaps.size() == 0)
					{
						DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p\n", this);
						go();
						return;
					}
				}
				else
				{
					if (_controlURL.empty() || _portMaps.size() == 0)
					{
						DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p,portmaps=%u\n", this, _portMaps.size());
						return;
					}
				}
				DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p\n", this);
				boost::shared_ptr<Upnp_Control> pc = boost::make_shared<Upnp_Control>(ADD_PORT_E);
				std::vector<PortInfo>::iterator vit, imit;
				imit = _portMaps.begin();
				if (_portMaps.empty())
				{
					DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p,portmaps=%u\n", this, _portMaps.size());
					return;
				}
				if (atoi(imit->inPort.c_str()) == 0 || imit->count == 0)
				{
					DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p\n", this);
					_portMaps.erase(imit);
					go();

					return;
				}
				DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p\n", this);
				PortInfo pio;
				if (atoi(imit->outPort.c_str()) == 0)
				{
					struct timeval ft;

					gettimeofday(&ft, NULL);
					unsigned int r = ft.tv_usec;
					boost::format f("%1%");
					f % ((rand_r(&r) % (65535 - 1024)) + 1024);
					//char tmp[6] = { 0 };
					//sprintf_s(tmp, sizeof(tmp), "%u", (rand_r(&r) % (65535 - 1024)) + 1024);
					imit->outPort = f.str();
					for (vit = _mportMapsBak.begin(); vit != _mportMapsBak.end(); vit++)
					{
						if (vit->inPort == imit->inPort)
						{
							vit->outPort = imit->outPort;
							vit->count = UPNP_MIN_MULTI_COUNT;
						}
					}
				}

				pio.inPort = imit->inPort;
				pio.outPort = imit->outPort;
				pio.count = imit->count;
				DBG_UPNP_PRINT(DLEVE_DBG, "addmap start port=%s, outport=%s,count=%d,internip=%s\n", _portMaps.begin()->inPort.c_str(), imit->outPort.c_str(), imit->count, _NewInternalClient.c_str());

				_curPortMaps.clear();

				_curPortMaps.push_back(pio);
				imit->count--;
				controlInfo_t info;
				info.controlURL = _controlURL;
				info.IGDIP = _IGDIP;
				info.IGDPort = _IGDPort;
				info.IGDLC = _IGDLC;
				info.NewInternalClient = _NewInternalClient;
				DBG_UPNP_PRINT(DLEVE_DBG, "Upnp_Client--------this=%p\n", this);
				pc->run_control(_curPortMaps, HL_STRAND_BIND(&Upnp_Client::controlCB, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4), info);
			}

			void  startDelMap()
			{
				if (_dead)
					return;

				if (_controlURL.empty() || _DelportMaps.empty())
				{
					DBG_UPNP_PRINT(DLEVE_DBG, "_controlURL.empty() =%d,this=%p\n", _controlURL.empty(), this);
					go();
					return;
				}
				map<string, string>::iterator  imit, pmt;

				std::vector<PortInfo>::iterator itv, jtv;
				for (itv = _DelportMaps.begin(); itv != _DelportMaps.end(); itv++)
				{
					for (jtv = _mportMapsBak.begin(); jtv != _mportMapsBak.end(); jtv++)
					{
						if (itv->inPort == jtv->inPort)
						{
							_mportMapsBak.erase(jtv);

							break;
						}
					}

				}

				boost::shared_ptr<Upnp_Control> pc = boost::make_shared<Upnp_Control>(DEL_PORT_E);
				itv = _DelportMaps.begin();
				DBG_UPNP_PRINT(DLEVE_DBG, "delmap start port=%s\n", itv->inPort.c_str());
				PortInfo pio;
				pio.inPort = itv->inPort;
				pio.outPort = itv->outPort;
				_curPortMaps.clear();
				_curPortMaps.push_back(pio);
				controlInfo_t info;
				info.controlURL = _controlURL;
				info.IGDIP = _IGDIP;
				info.IGDPort = _IGDPort;
				info.IGDLC = _IGDLC;
				info.NewInternalClient = _NewInternalClient;

				pc->run_control(_curPortMaps, HL_STRAND_BIND(&Upnp_Client::controlCB, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4), info);
				_DelportMaps.erase(itv);

			}
		public:
			void go()
			{
				if (_dead)
					return;
#include <boost/asio/yield.hpp>
				reenter(this)
				{
					while (1)
					{
						if (igd_info::instance()._IGDIP.empty() || igd_info::instance()._IGDLC.empty() || igd_info::instance()._IGDPort.empty())
							yield startSearch();
						else
						{
							_IGDIP = igd_info::instance()._IGDIP;
							_IGDLC = igd_info::instance()._IGDLC;
							_IGDPort = igd_info::instance()._IGDPort;
							_NewInternalClient = igd_info::instance()._NewInternalClient;
						}
						yield startGetCtrUrl();
						yield startGetExternIP();
						yield startDelMap();
						yield startAddMap();
					}
				}
#include <boost/asio/unyield.hpp>

			}

			void search_cb(const string &ip, const string &port, const string &lc,const string &interip, const string &resp)
			{
				HL_STRAND_ENSURE(&Upnp_Client::search_cb, shared_from_this(), ip, port,lc, interip, resp);

				if (_dead)
					return;

				if (!resp.empty())
				{
					std::map<string ,string> nullinfo;
					_RetCB(resp,nullinfo,ADD_PORT_E);
				}
				if (!ip.empty())
				{
					_IGDIP = ip;
					_IGDLC = lc;
					_IGDPort = port;
					_NewInternalClient = interip;
					go();
				}
			}

			void controlCB(const string &s,    const std::vector<PortInfo> &info, UPNP_OPT_E  opt, bool issuccess)
			{
				HL_STRAND_ENSURE(&Upnp_Client::controlCB, shared_from_this(), s, info, opt, issuccess);

				if (_dead)
					return;
				std::vector<PortInfo>::iterator itv;
				map<string, string> portmaps;
				portmaps.clear();
				if (!info.empty())
					portmaps.insert(pair<string, string>(info.begin()->inPort, info.begin()->outPort));
				if (issuccess)
				{
					switch (opt)
					{
					case GET_CTR_RUL_E:
						_controlURL = s;
						break;
					case GET_IP_E:
						_externIpaddr = s;
						break;
					case ADD_PORT_E:
						if (s == "200 success")
						{
							for (itv = _portMaps.begin(); itv != _portMaps.end(); itv++)
							{
								if (info.begin()->inPort == itv->inPort)
								{
									itv->count = 0;
								}
							}
							std::map<string ,string>::iterator it = igd_info::instance()._portMaps.find(info.begin()->inPort);
							if (it != igd_info::instance()._portMaps.end())
							{
								it->second = info.begin()->outPort;
							}
						}
						break;
					default:
						break;
					}
				}
				_RetCB(s, portmaps, opt);
				go();
			}
		};

    #if 1//defined(SUPPORT_UPNP_DISCOVER)
        class Upnp_Discover : public boost::enable_shared_from_this<Upnp_Discover>, public hl::strand::cpu
        {
            public:
                char _ip_address[32]; //device_ip[32]
                char _gupnpUid[32]; //sn[32]
                char _gUpnp_flag[64];
                char _gUpnp_name[64];
                char _gUpnp_url[64];
                char _gmanufacturer[64];

                bool _f_udprun;
                bool _f_tcprun;

                unsigned short upnpport ;
                pthread_t gtcppid, gudppid;

                static Upnp_Discover &instance()
                {
                    static Upnp_Discover upnp_disc;
                    return upnp_disc;
                }

            public:
                Upnp_Discover()
                {
                    _f_udprun = false;
                    _f_tcprun = false;
					gtcppid = 0;
					gudppid = 0;
                    DBG_UPNP_PRINT(DLEVE_DBG, "--------open,this=%p\n", this);
                }

                ~Upnp_Discover()
                {
                    DBG_UPNP_PRINT(DLEVE_DBG, "--------close,this=%p\n", this);
                }


            private:
                inline char *wday(int i)
                {
                    static const char *wday[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
                    static char day[4]={0};
                    strncpy_s(day, 4 ,wday[i], 4-1);
                    return day;
                }

                inline char *wmonth(int i)
                {
                    static const char *wmonth[]={"Jan","Feb","Mar","Apr","May","Jun","Jul",
                    "Aug","Sep","Oct","Nov","Dec"};
                    static char month[4]={0};
                    strncpy_s(month, 4, wmonth[i], 4-1);
                    return month;
                }

                inline unsigned short upnpwebport(unsigned short i = 0)
                {
                    //static unsigned short upnpwebport;
                    static unsigned short port = 0;
                    if(i != 0)port = i;

                    return port;
                }

                inline void upnpNotify(char *uid)
                {
                    int sfd=0,rs = 0, loop = 0;
                //  struct sockaddr_in client_addr;
                    struct addrinfo hints, *res ;
                    sfd=socket(AF_INET,SOCK_DGRAM,0);  
                    if(sfd<0)
                    {
                        perror("socket error");
                    }

                    struct ip_mreq mreq;
                    mreq.imr_multiaddr.s_addr=inet_addr(MCAST_ADDR);  
                    mreq.imr_interface.s_addr=htonl(INADDR_ANY);  
                    if(setsockopt(sfd,IPPROTO_IP,IP_ADD_MEMBERSHIP,&mreq,sizeof(mreq))<0)
                    {
                        perror("upnpnotifyIP_ADD_MEMBERSHIP");
                        return ;
                    }
                      
                    if(setsockopt(sfd,IPPROTO_IP,IP_MULTICAST_LOOP,&loop,sizeof(loop))<0){
                        perror("upnpnotifyIP_MULTICAST_LOOP");
                        return ;
                    }
                    bzero(&hints, sizeof(struct addrinfo));
                    hints.ai_flags = AI_PASSIVE;
                    hints.ai_family = AF_INET;
                    hints.ai_protocol = IPPROTO_IP;
                    hints.ai_socktype = SOCK_DGRAM;
                    rs = getaddrinfo(MCAST_ADDR,"1900",&hints, &res);
                    if(rs != 0)
                    {
                        fprintf(stderr, "upnpnotify error for %s",gai_strerror(rs));
                        return ;
                    }

                //  char buffer[1024];
                    //int lent = sizeof(client_addr);

                    char descUrl[100] ;
                    char nt[100] ;
                    char ntconst[100] ;
                    char usn[100] ;
                    char send_buffer[1024];
                    const char *descName = "upnpdevicedesc.xml";
                    sprintf_s(descUrl, sizeof(descUrl), "http://%s:%d/%s",_ip_address,upnpport,descName);
                    sprintf_s(nt, sizeof(nt), "%s-%s",_gUpnp_flag,uid);
                    sprintf_s(ntconst, sizeof(ntconst), "upnp:rootdevice");
                    sprintf_s(usn, sizeof(usn), "%s::%s",nt,ntconst);
                    memset_s(send_buffer,sizeof(send_buffer),0,sizeof(send_buffer));
                    sprintf_s(send_buffer, sizeof(send_buffer), NOTIFY_UPNP_C_1,MCAST_ADDR,descUrl,ntconst,usn);
                    if(sendto(sfd,send_buffer,strlen(send_buffer),0,res->ai_addr,res->ai_addrlen)<0)
                    {
                        perror("upnpsearch send error\n");
                    }
                    usleep(1000*200);
                    memset_s(send_buffer,sizeof(send_buffer),0,sizeof(send_buffer));
                    sprintf_s(usn, sizeof(usn), "%s-%s",_gUpnp_flag,uid);
                    sprintf_s(nt, sizeof(nt), "uuid:%s-%s",_gUpnp_flag,uid);
                    sprintf_s(send_buffer, sizeof(send_buffer), NOTIFY_UPNP_C_1,MCAST_ADDR,descUrl,nt,usn);
                    if( sendto(sfd,send_buffer,strlen(send_buffer),0,res->ai_addr,res->ai_addrlen)<0)
                    {
                        perror("upnpsearch send error\n");
                    }
                    usleep(1000*200);
                    memset_s(send_buffer,sizeof(send_buffer),0,sizeof(send_buffer));
                    sprintf_s(nt, sizeof(nt), "urn:schemas-upnp-org:device:DigitalSecurityCamera:1");
                    sprintf_s(usn, sizeof(usn), "%s-%s::%s",_gUpnp_flag,uid,nt);
                    sprintf_s(send_buffer, sizeof(send_buffer), NOTIFY_UPNP_C_1,MCAST_ADDR,descUrl,nt,usn);
                    if(sendto(sfd,send_buffer,strlen(send_buffer),0,res->ai_addr,res->ai_addrlen)<0)
                    {
                        perror("upnpsearch send error\n");
                    }
                    freeaddrinfo(res);
                    close(sfd);
                }

                static void* udpSend(void *arg)
                {
                    prctl(PR_SET_NAME, (unsigned long)"udpSend", 0,0,0);
                //  int *b = (int*)arg;
                    int s=0,rs = 0;
                    struct sockaddr_in Multi_addr;  
                    struct sockaddr_in client_addr;
                    s=socket(AF_INET,SOCK_DGRAM,0);  
                    if(s<0)
                    {
                        perror("socket error");
                    }
                    Multi_addr.sin_family=AF_INET;
                    Multi_addr.sin_port=htons(MCAST_PORT);  
                    Multi_addr.sin_addr.s_addr=htonl(INADDR_ANY);  

#if 1
                    struct ip_mreq mreq;
                    mreq.imr_multiaddr.s_addr=inet_addr(MCAST_ADDR);  
                    mreq.imr_interface.s_addr=htonl(INADDR_ANY);  
                    if(setsockopt(s,IPPROTO_IP,IP_ADD_MEMBERSHIP,&mreq,sizeof(mreq))<0)
                    {
                        perror("IP_ADD_MEMBERSHIP");
                    }
#endif
                    struct timeval stRecvTimeO;
                    struct timeval stSendTimeO;

                    stRecvTimeO.tv_sec = 3;
                    stRecvTimeO.tv_usec = 0;
                    int s32Ret = setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &stRecvTimeO, sizeof(stRecvTimeO));
                    if (s32Ret < 0)
                    {
                        return NULL;
                    }

                    stSendTimeO.tv_sec = 3;
                    stSendTimeO.tv_usec = 0;
                    s32Ret = setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &stSendTimeO, sizeof(stSendTimeO));
                    char buffer[1024];
                    int lent = sizeof(client_addr);

                    char descUrl[100] ;
                    char send_buffer[1024];
                    const char *descName = "upnpdevicedesc.xml";
                      
                    time_t time1;
                    struct tm p ;
                    char daytime[100];
                      
                    if (bind(s,(struct sockaddr *) &Multi_addr,sizeof(Multi_addr)) < 0)
                    {
                       perror("bind error");
                    }

                    //while(grunflag())
                    while(Upnp_Discover::instance()._f_udprun)
                    {
                        memset_s(buffer,sizeof(buffer),0,sizeof(buffer));
                        int recv_size=0;
                        recv_size=recvfrom(s, buffer,sizeof(buffer),0,(struct sockaddr*)&client_addr,(socklen_t*)&lent);
                        if(recv_size<0)
                        {
                            continue;
                        }

                          
                        char check[9];
                        int j = 0;
                        int i;
                        int size = 0;
                        for(i=0;i<8;i++)
                        {
                            check[j++]=buffer[i];
                        }
                        const char *search = "M-SEARCH";


                        if(strcmp(check,search) == 0 )
                        {
                            rs=socket(AF_INET,SOCK_DGRAM,0);  
                            if(rs<=0)
                            {
                                perror("upnpsearch socket error");
                                continue;
                            }
                            stSendTimeO.tv_sec = 3;
                            stSendTimeO.tv_usec = 0;
                            s32Ret = setsockopt(rs, SOL_SOCKET, SO_SNDTIMEO, &stSendTimeO, sizeof(stSendTimeO));

                            time(&time1);
                            gmtime_r(&time1, &p);  
                            sprintf_s(daytime, sizeof(daytime), "%s, %d %s %d %d:%d:%d",Upnp_Discover::instance().wday(p.tm_wday), p.tm_mday,
                                    Upnp_Discover::instance().wmonth(p.tm_mon), (1900+p.tm_year), p.tm_hour, p.tm_min, p.tm_sec);
                            sprintf_s(descUrl, sizeof(descUrl), "http://%s:%d/%s",Upnp_Discover::instance()._ip_address,Upnp_Discover::instance().upnpport,descName);
                            memset_s(send_buffer,sizeof(send_buffer),0,sizeof(send_buffer));
                            char nt[96]; //_gUpnp_flag[64] + _gupnpUid[32]
                            sprintf_s(nt, sizeof(nt), "%s-%s",Upnp_Discover::instance()._gUpnp_flag,Upnp_Discover::instance()._gupnpUid);
                            sprintf_s(send_buffer, sizeof(send_buffer), NOTIFY_MY_HTTP_FORMAT_C,daytime,descUrl,nt);
                            //printf("udp send:%s\n", send_buffer);
                            if((size = sendto(rs,send_buffer,strlen(send_buffer),0,(struct sockaddr*)&client_addr,sizeof(client_addr)))<0)
                            {
                                perror("upnpsearch send error\n");
                            }

                            close(rs);
                        }
                    }
                    close(s);
                    return NULL;
                }

                static void* tcpConnect(void *arg)
                {
                    prctl(PR_SET_NAME, (unsigned long)"tcpConnect", 0,0,0);
                    struct sockaddr_in client_addr;
                    int lent = sizeof(client_addr);
                    std::vector<char> buffer;
					buffer.reserve(1024);
                    struct sockaddr_in hostaddr;
                    memset_s((void *)&hostaddr, sizeof(hostaddr), 0, sizeof(hostaddr));
                    hostaddr.sin_family = AF_INET;

                    hostaddr.sin_port = htons(Upnp_Discover::instance().upnpport);
                    hostaddr.sin_addr.s_addr = htonl(INADDR_ANY);

                      
                    int st=socket(AF_INET,SOCK_STREAM,0);  
                    int on = 1;
                    int ret = setsockopt(st, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on) );
                    if(ret !=0)
                    {
                        perror("enable address\n");
                    }
                    int b= bind(st,(struct sockaddr *)&hostaddr, sizeof(hostaddr));  
                    int app_sock=0;
                    if(b != 0)
                    {
                        perror("bind error\n");
                    }

                      
                    if(listen(st,1024)<0)
                    {
                        perror("listen error\n");
                    }

                    char nt[160]; //_gmanufacturer[64] + _gUpnp_name[64] + _gupnpUid[32]
                      
                    char xmlbuffer[2048];
                    memset_s(xmlbuffer,sizeof(xmlbuffer),0,sizeof(xmlbuffer));
                    char head[64] = "<?xml version=\"1.0\" encoding=\"gbk\"?>";
                    memcpy_s(xmlbuffer, sizeof(xmlbuffer), head, strlen(head));
                    char *tmpbuf = xmlbuffer + strlen(head);
                    mxml_node_t *xml;
                    xml = mxmlNewXML("1.0");
                    mxml_node_t *root;
                    mxml_node_t *version,*device;
                    mxml_node_t *node;
                    root = mxmlNewElement(xml,"root");
                    mxmlElementSetAttr(root, "xmlns","urn:schemas-upnp-org:device-1-0");
                    version = mxmlNewElement(root,"specVersion");
                    node = mxmlNewElement(version,"major");
                    mxmlNewText(node,0,"1");
                    node = mxmlNewElement(version,"minor");
                    mxmlNewText(node,0,"0");
                    device = mxmlNewElement(root,"device");
                    node = mxmlNewElement(device,"deviceType");
                    mxmlNewText(node,0,"urn:schemas-upnp-org:device:DigitalSecurityCamera:1");
                    node = mxmlNewElement(device,"friendlyName");
                    sprintf_s(nt, sizeof(nt), "%s %s - %s",Upnp_Discover::instance()._gmanufacturer,Upnp_Discover::instance()._gUpnp_name,Upnp_Discover::instance()._gupnpUid);
                    mxmlNewText(node,0,nt);
                    node = mxmlNewElement(device,"manufacturer");
                    //const char* gmanufacturer_1=reinpreter_cast<gmanufacturer>(const char* )
                    mxmlNewText(node,0,Upnp_Discover::instance()._gmanufacturer);
                    node = mxmlNewElement(device,"manufacturerURL");
                    mxmlNewText(node,0,Upnp_Discover::instance()._gUpnp_url);
                    node = mxmlNewElement(device,"modelDescription");
                    mxmlNewText(node,0,"IP Camera");
                    node = mxmlNewElement(device,"modelName");
                    //sprintf_s(nt, sizeof(nt), "%s %s",Upnp_Discover::instance()._gmanufacturer, Upnp_Discover::instance()._gUpnp_name);
                    mxmlNewText(node,0,Upnp_Discover::instance()._gUpnp_name);
                    node = mxmlNewElement(device,"modelNumber");
                    mxmlNewText(node,0,Upnp_Discover::instance()._gUpnp_name);
                    node = mxmlNewElement(device,"modelURL");
                    mxmlNewText(node,0,Upnp_Discover::instance()._gUpnp_url);
                //  node = mxmlNewElement(device,"modelName");
                //  mxmlNewText(node,0,"custom IPC");
                    node = mxmlNewElement(device,"serialNumber");
                    mxmlNewText(node,0,Upnp_Discover::instance()._gupnpUid);
                    sprintf_s(nt, sizeof(nt), "uuid:%s-%s",Upnp_Discover::instance()._gUpnp_flag,Upnp_Discover::instance()._gupnpUid);
                    node = mxmlNewElement(device,"UDN");
                    mxmlNewText(node,0,nt);
                    mxml_node_t *serviceList, *service, *presentation;
                    serviceList = mxmlNewElement(device,"serviceList");
                    service = mxmlNewElement(serviceList,"service");
                    node = mxmlNewElement(service,"serviceType");
                    mxmlNewText(node,0,"urn:schemas-upnp-org:service:EmbeddedNetDeviceControl:1");
                    node = mxmlNewElement(service,"serviceId");
                    mxmlNewText(node,0,"urn:upnp-org:serviceId:EmbeddedNetDeviceControl");
                    node = mxmlNewElement(service,"controlURL");
                    mxmlNewText(node,0,"/");
                    node = mxmlNewElement(service,"eventSubURL");
                    mxmlNewText(node,0,"/");
                    node = mxmlNewElement(service,"SCPDURL");
                    mxmlNewText(node,0,"/");
                    char presentUrl[30] ;
                    sprintf_s(presentUrl, sizeof(presentUrl), "http://%s:%d",Upnp_Discover::instance()._ip_address,Upnp_Discover::instance().upnpwebport());
                    presentation = mxmlNewElement(device,"presentationURL");
                    mxmlNewText(presentation,0,presentUrl);
			#ifndef _MXML_4_0_4_    
					mxmlSaveString(root, tmpbuf,sizeof(xmlbuffer)- strlen(head), MXML_NO_CALLBACK); 	
			#else
                    mxmlSaveString(root,NULL, tmpbuf,sizeof(xmlbuffer)- strlen(head));   
			#endif
                    int xml_size = strlen(xmlbuffer);
                    fd_set    fs;
                    struct timeval timeout;
                      
                    //while(grunflag())
                    while(Upnp_Discover::instance()._f_tcprun)
                    {
                        timeout.tv_sec = 3;
                        timeout.tv_usec = 0;
                        FD_ZERO(&fs);
                        FD_SET(st, &fs);
                        int s32SelectRet = select(st + 1, &fs, 0, 0, &timeout);
                        if (s32SelectRet <= 0)
                        {
                            continue;
                        }
                        if (FD_ISSET(st, &fs))
                        {

                            memset_s(&client_addr, sizeof(client_addr), 0, sizeof(client_addr));
                            app_sock = accept(st, (struct sockaddr *) &client_addr, (socklen_t*)&lent);
                            if (app_sock < 0)
                            {
                                perror("accept error %d \n");
                            }

							s32SelectRet = setsockopt(app_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
							if(s32SelectRet !=0)
							{
								perror("enable address\n");
							}
					
                            //printf("welcome %s:%d here!\n", inet_ntoa(client_addr.sin_addr), client_addr.sin_port);
                              
                            memset_s(buffer.data(), 1024, 0, 1024);
                            if (recv(app_sock, buffer.data(), 1024, 0) < 0)
                            {
                                perror("recv error\n");
                            }
                        }
                        else
                            continue;
                          
                        time_t time1;
                        struct tm p ;
                        time(&time1);
                        gmtime_r(&time1, &p);  
                        char daytime[100];
                        sprintf_s(daytime, sizeof(daytime), "%s, %d %s %d %d:%d:%d",Upnp_Discover::instance().wday(p.tm_wday), p.tm_mday,
                            Upnp_Discover::instance().wmonth(p.tm_mon), (1900+p.tm_year), p.tm_hour, p.tm_min, p.tm_sec);
                        sprintf_s(buffer.data(), 1024, HTTP_FORMAT_C,xml_size,daytime,daytime);
                        int size = 0;
                        if((size = send(app_sock,buffer.data(),buffer.size(),0))<0)
                        {
                            perror("send error\n");
                        }

                        if((size = send(app_sock,xmlbuffer,strlen(xmlbuffer),0))<0)
                        {
                            perror("send error\n");
                        }
                        close(app_sock);
                        //printf("send xml message :%s\n",xmlbuffer);
                    }
                    if(root)
                    {
                        mxmlDelete(root);
                    }
                    close(st);
                    return NULL;
                }

            public:
                inline void startDiscoverSer(const UpnpDiscovParam_t &upt)
                {
					
					if(Upnp_Discover::instance()._f_udprun || Upnp_Discover::instance()._f_tcprun)
						return;

                    if(upt.device_ip != NULL)
                    {
                        strcpy_s(Upnp_Discover::instance()._ip_address , sizeof(Upnp_Discover::instance()._ip_address), upt.device_ip);  
                    }
					
                    pthread_attr_t attr;
                    pthread_attr_init(&attr);
                    pthread_attr_setstacksize(&attr, 1024*1024);

                    upnpwebport(upt.web_port);
                    Upnp_Discover::instance().upnpport = upt.port;
                    strncpy_s(Upnp_Discover::instance()._gupnpUid, 32, upt.sn, 32-1);
                    strncpy_s(Upnp_Discover::instance()._gUpnp_name, 64, upt.name, 64-1);
                    strncpy_s(Upnp_Discover::instance()._gUpnp_flag, 64, upt.flag, 64-1);
                    strncpy_s(Upnp_Discover::instance()._gUpnp_url, 64, upt.url, 64-1);
                    strncpy_s(Upnp_Discover::instance()._gmanufacturer, 64, upt.manufacturer, 64-1);
                    upnpNotify(Upnp_Discover::instance()._gupnpUid);
                    Upnp_Discover::instance()._f_udprun = true;
                    if(pthread_create(&Upnp_Discover::instance().gudppid,&attr,udpSend,NULL)!=0)
                    {
                        perror("pthread_create udp\n");
                        Upnp_Discover::instance()._f_udprun = false;
                    }
                    DBG_UPNP_PRINT(DLEVE_DBG, "gudppid[%lu]\n",Upnp_Discover::instance().gudppid);

                    Upnp_Discover::instance()._f_tcprun = true;
                    if(pthread_create(&Upnp_Discover::instance().gtcppid,&attr,tcpConnect,NULL)!=0)
                    {
                        perror("pthread_create tcp\n");
                        Upnp_Discover::instance()._f_tcprun = false;
                    }
                    DBG_UPNP_PRINT(DLEVE_DBG, "gtcppid[%lu]\n",Upnp_Discover::instance().gtcppid);
                    printf("start ok\n");
                }

                inline void stopDiscoverSer()
                {
                    printf("stop start\n");

                    Upnp_Discover::instance()._f_udprun = false;
                    Upnp_Discover::instance()._f_tcprun = false;

                    if (Upnp_Discover::instance().gudppid != 0)
                    {
                        DBG_UPNP_PRINT(DLEVE_DBG, "gudppid[%lu]\n",Upnp_Discover::instance().gudppid);
                        pthread_join(Upnp_Discover::instance().gudppid, NULL);
                        Upnp_Discover::instance().gudppid = 0;
                    }

                    if (Upnp_Discover::instance().gtcppid != 0)
                    {
                        DBG_UPNP_PRINT(DLEVE_DBG, "gtcppid[%lu]\n",Upnp_Discover::instance().gtcppid);
                        pthread_join(Upnp_Discover::instance().gtcppid, NULL);
                        Upnp_Discover::instance().gtcppid = 0;
                    }
                    printf("stop ok\n");
                }
        };
    #endif
		class internal_upnp_client : public hl::strand::cpu
		{

			int _tcount;
			void startTimer()
			{
				_timer.expires_from_now(std::chrono::seconds(1));
				_timer.async_wait(HL_STRAND_BIND(&internal_upnp_client::timerOut, this));
			}

			void timerOut()
			{

				if (igd_info::instance()._updatesec > 1)
				{
					if (++_tcount > igd_info::instance()._updatesec)
					{
						start(igd_info::instance()._portMaps, igd_info::instance()._retCB, igd_info::instance()._geths, igd_info::instance()._updatesec);
						_tcount = 0;
					}
				}
				startTimer();
			}
		public:
			boost::asio::steady_timer _timer;
			boost::shared_ptr<Upnp_Client> _aptr;
        #if 1//defined(SUPPORT_UPNP_DISCOVER)
            boost::shared_ptr<Upnp_Discover> _aptrDisc;
        #endif
			internal_upnp_client() :_timer(get_strand())
			{
				_tcount = 0;
				startTimer();
			}

			static internal_upnp_client& instance()
			{
				static internal_upnp_client s_instance;
				return s_instance;
			}
			void start(const map<std::string, std::string> &maps, RetCB_F retCB,const string &eths, int sec)
			{
				HL_STRAND_ENSURE(&internal_upnp_client::start, this, maps, retCB, eths, sec);
				if (_aptr)
					_aptr->StopUpnpClient(true);
				_aptr.reset();
				igd_info::instance()._portMaps = maps;
				map<string, string>::const_iterator pmit;
				igd_info::instance()._portMapsBak.clear();
				PortInfo pif;
				for (pmit = maps.begin(); pmit != maps.end(); pmit++)
				{
					pif.inPort = pmit->first;
					pif.outPort = pmit->second;
					pif.count = UPNP_MIN_MULTI_COUNT;
					if (atoi(pmit->second.c_str()) == 0)
					{
						pif.count = UPNP_MAX_MULTI_COUNT;
					}
					igd_info::instance()._portMapsBak.push_back(pif);
				}
				igd_info::instance()._retCB = retCB;
				igd_info::instance()._geths = eths;
				igd_info::instance()._updatesec = sec;
				std::vector<PortInfo> delmaps;
				delmaps.clear();
				DBG_UPNP_PRINT(DLEVE_DBG, "start, sec=%d\n",sec);
				boost::shared_ptr<Upnp_Client> ptr(new Upnp_Client(igd_info::instance()._portMapsBak, delmaps, igd_info::instance()._retCB, igd_info::instance()._geths));
				_aptr = ptr;
				_aptr->_mportMapsBak = igd_info::instance()._portMapsBak;
				_aptr->serverStar();
			}
			void stop()
			{
				HL_STRAND_ENSURE(&internal_upnp_client::stop, this);
				if (!_aptr)
					return;
				_aptr->StopUpnpClient(false);
				igd_info::instance()._IGDIP.clear();
				igd_info::instance()._IGDLC.clear();
				igd_info::instance()._IGDPort.clear();
				igd_info::instance()._NewInternalClient.clear();
				igd_info::instance()._portMapsBak.clear();
				_aptr.reset();
			}
			void update(const map<std::string, std::string> &newMaps,const map<std::string, std::string> &delMaps)
			{
				HL_STRAND_ENSURE(&internal_upnp_client::update, this, newMaps, delMaps);
				if (!_aptr)
					return;
				_aptr->StopUpnpClient(false);
				_aptr.reset();
				igd_info::instance()._portMaps = newMaps;
				map<string, string>::const_iterator  pmit;
				PortInfo pif;
				std::vector<PortInfo>::iterator vit;

				std::vector<PortInfo> delmaps;
				delmaps.clear();

				for (pmit = delMaps.begin(); pmit != delMaps.end(); pmit++)
				{
					pif.inPort = pmit->first;
					pif.outPort = pmit->second;
					pif.count = UPNP_MIN_MULTI_COUNT;
					if (atoi(pmit->second.c_str()) == 0)
					{
						pif.count = UPNP_MAX_MULTI_COUNT;
					}
					delmaps.push_back(pif);
					for (vit = igd_info::instance()._portMapsBak.begin(); vit != igd_info::instance()._portMapsBak.end(); vit++)
					{
						if (vit->inPort == pmit->first)
						{
							igd_info::instance()._portMapsBak.erase(vit);
							break;
						}
					}
				}

				char flag = 0;
				for (pmit = newMaps.begin(); pmit != newMaps.end(); pmit++)
				{
					flag = 0;
					for (vit = igd_info::instance()._portMapsBak.begin(); vit != igd_info::instance()._portMapsBak.end(); vit++)
					{
						if (vit->inPort == pmit->first)
						{
							vit->outPort = pmit->second;
							vit->count = 1;
							if (atoi(pmit->second.c_str()) == 0)
							{
								vit->count = 3;
							}
							flag = 1;
							break;
						}
					}
					if (flag == 0)
					{
						pif.inPort = pmit->first;
						pif.outPort = pmit->second;
						pif.count = UPNP_MIN_MULTI_COUNT;
						if (atoi(pmit->second.c_str()) == 0)
						{
							pif.count = UPNP_MAX_MULTI_COUNT;
						}
						igd_info::instance()._portMapsBak.push_back(pif);
					}
				}
				delmaps.clear();
				boost::shared_ptr<Upnp_Client> ptr(new Upnp_Client(igd_info::instance()._portMapsBak, delmaps, igd_info::instance()._retCB, igd_info::instance()._geths));
				for (vit = igd_info::instance()._portMapsBak.begin(); vit != igd_info::instance()._portMapsBak.end(); vit++)
					DBG_UPNP_PRINT(DLEVE_DBG, "update start port=%s\n", vit->inPort.c_str());
				ptr->_mportMapsBak = igd_info::instance()._portMapsBak;
				_aptr = ptr;
				_aptr->serverStar();
			}

        #if 1//defined(SUPPORT_UPNP_DISCOVER)
            void startDisc(const UpnpDiscovParam_t &upt)
            {
                HL_STRAND_ENSURE(&internal_upnp_client::startDisc, this, upt);
                if (_aptrDisc)
                    _aptrDisc->stopDiscoverSer();
                _aptrDisc.reset();
                boost::shared_ptr<Upnp_Discover> ptr(new Upnp_Discover());
                _aptrDisc = ptr;
                _aptrDisc->startDiscoverSer(upt);
            }

            void stopDisc()
            {
                HL_STRAND_ENSURE(&internal_upnp_client::stopDisc, this);
                if (!_aptrDisc)
                    return;
                _aptrDisc->stopDiscoverSer();
                _aptrDisc.reset();
            }
        #endif
        };
	}

	 void startUpnpServer(const map<std::string, std::string> &maps, RetCB_F retCB, const string &eths, int sec)
	{
		__detail::internal_upnp_client::instance().start(maps, retCB, eths, sec);
	}

	 void stopUpnpServer()
	{
		__detail::internal_upnp_client::instance().stop();
	}

	 void UpdatePortMaps(const map<std::string, std::string> &newMaps,const map<std::string, std::string> &delMaps)
	{
		__detail::internal_upnp_client::instance().update(newMaps, delMaps);
	}
#if 1//defined(SUPPORT_UPNP_DISCOVER)
     void startUpnpDiscover(const UpnpDiscovParam_t &upt)
    {
        printf("startUpnpDiscover\n");
        __detail::internal_upnp_client::instance().startDisc(upt);
    }

     void stopUpnpDiscover()
    {
        printf("stopUpnpDiscover\n");
        __detail::internal_upnp_client::instance().stopDisc();
    }

	void startUpnpSearch(const cb_func_t &cb)
    {
        printf("startUpnpSearch\n");
        boost::shared_ptr<__detail::Upnp_Search> psearch = boost::make_shared<__detail::Upnp_Search>(cb);
		psearch->search();
    }
#endif
}
#endif
