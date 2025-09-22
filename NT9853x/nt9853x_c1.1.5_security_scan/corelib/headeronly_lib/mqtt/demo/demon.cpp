#include <iostream>
#include "tcp-mqtt.h"
using namespace std;

void MqttInfoCb(const n_rs_mqtt::pub_messgae& _pub_msg, n_rs_mqtt::_recv_info_cbfun _msg_cb) {}
void MqttHeartbeatTimeoutCb(std::string url) {}
void MqttStatus(int status)
{
    MQTT_PRINT(MQTT_ERR, "*********mqtt����status********** %d  \n ", status);
}

int main()
{
  //  n_rs_mqtt::control_mqtt* tt = new  n_rs_mqtt::control_mqtt;
   // std::shared_ptr<n_rs_mqtt::control_mqtt> m_mqtt_protocol = std::make_shared<n_rs_mqtt::control_mqtt>();

    n_rs_mqtt::mqtt_param param;
   // param.is_ssl = true;
   // param.server_ip = "broker.emqx.io";
   // param.server_port = "8883";
    param.is_ssl = false;
    param.server_ip = "120.24.186.67";
    param.server_port = "1883";
    param.Client_id = "1638680";
    param.user = "admin";
    param.password = "123456";
    param.sub_topic = "/NVR/AL/NVR_CONTROL/1638680";
    param.response_topic = "/NVR/AL/MESSAGE_CONFIRM";
    param.alarm_topic = "/NVR/AL/NVR_EMERGENCY";
    param.info_cb = HL_STRAND_BIND(MqttInfoCb, std::placeholders::_1, std::placeholders::_2);
    param.heartbeat_timeout_cb = HL_STRAND_BIND(MqttHeartbeatTimeoutCb,std::placeholders::_1);

    n_rs_mqtt::control_mqtt::mqtt_server().start(param,HL_STRAND_BIND(MqttStatus,std::placeholders::_1));

//    system("puase");
    int i;
    std::cin >> i;
	


    return 0;
}

