#include "rsapi_passthrough.h"
//#include "commonfunc.h"
#include "rs_cloud.h"

namespace rs_api
{



    /* Url:/API/Http/PassThrough 
	
	
    "body": {
        "url": "/API/PreviewChannel/PTZ/Control",
        "body": {
            "data": {
                "channel": "CH1",
                "cmd": "Ptz_Cmd_Up",
                "focus_slider": 50,
                "focus_step": 1,
                "speed": 7,
                "state": "Start",
                "zoom_slider": 50,
                "zoom_step": 1
            },
            "version": "1.0"
        },
        "version": "1.0",
        "ip_addr": "127.0.0.1:61146"
    }

	*/
	void RsApi_PassThrough(RsApi_HandleInfo_S &stRsApiHandleInfo)
	{

        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;     
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        printJson(jdRequestBodyObj); 

        std::string Transfer;
        action_ptr functionPtr;
        std::string Ipstr{};
        std::string url{};
        web::register_api_handle_type functionhandle;
        bool bFindUrl = false;
        std::string headInfo;

        RsApiStringNode ndUrl("url", &jdAllocator);
        RsApiObjectNode ndBody("body", &jdAllocator);
        RsApiStringNode ndIp("ip_addr", &jdAllocator);

        if (ndIp.FindMemberFromParent(Transfer, jdRequestBodyObj))
        {
            Ipstr = Transfer; //"127.0.0.1:61062"
        }

        if (ndUrl.FindMemberFromParent(Transfer, jdRequestBodyObj))
        {
            functionPtr = cloudFindUrlPtr(Transfer, bFindUrl);
            if (!functionPtr)
			{
				functionhandle = cloudFindUrlHandle(Transfer, bFindUrl);
			}
                
            url = Transfer;  // =/API/PreviewChannel/PTZ/Control
        }
        else
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj, RAR_ParameterError, "Not found url");
            return;
        }

        hl::json::Value jvBodyInfoObj(hl::json::kObjectType);
        if (ndBody.FindMemberFromParent(jvBodyInfoObj, jdRequestBodyObj))
        {

			hl::json::document bodyDoc;
			const hl::json::Value *v = &hl::json::null_value();
			stRsApiHandleInfo.jdRequestBodyObj.CopyFrom(stRsApiHandleInfo.jdRequestBodyObj["body"], jdAllocator);
			v = &stRsApiHandleInfo.jdRequestBodyObj; 

			
            
            rapidjson::StringBuffer buffer;
            rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
            v->Accept(writer);
            std::string str = buffer.GetString(); 


			//str ===> "body"{...}
            boost::shared_ptr<std::vector<char>> v_body = boost::make_shared<std::vector<char> >();
            hl::http::request req;
            InParam info(new web::api_req_info(v_body, req, string(), Ipstr, PASSTHOUGH_SID, string()));  //typedef boost::shared_ptr<web::api_req_info> InParam;
            info->body.set(str.c_str(), str.size());
			info->plat = web::api_req_info::cloud;
 
            if (bFindUrl)
            {
                if (functionPtr)
                {
                    std::size_t pos = url.find_last_of("/");
                    std::string sOperation = url.substr(pos + 1);
                    ACTION_TYPE operationType = ACTION_NONE;
                    std::map<std::string, ACTION_TYPE> OperationTypeMap = {{"Range", ACTION_RANGE}, {"Get", ACTION_GET}, {"Set", ACTION_SET},
                        {"Test", ACTION_TEST}, {"Add",ACTION_ADD}, {"Delete", ACTION_DELETE}, {"Default", ACTION_DEFAULT}};
                    auto itOpType = OperationTypeMap.find(sOperation);
                    if (itOpType != OperationTypeMap.end())
                    {
                        operationType = itOpType->second;
                    }
                    functionPtr(false, info, HL_STRAND_BIND(rep_handle, std::placeholders::_1, stRsApiHandleInfo.cbResponseFunc, url), operationType, false);
                }
                else
                {
					
					//action_setPtzControl(info, HL_STRAND_BIND(rep_handle, std::placeholders::_1, stRsApiHandleInfo.cbResponseFunc, url));
                    functionhandle(info, HL_STRAND_BIND(rep_handle, std::placeholders::_1, stRsApiHandleInfo.cbResponseFunc, url));
                }
            }
            else
            {
            	RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj, RAR_ParameterError, "unKnow error");
                return;
            }
        }
        else
        {
			RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj, RAR_ParameterError, "Not found body");
            return;
        }
    
	}

	std::string GetErrorCodeStr(const std::string jsonData)
    {
        std::string str;
        if (std::string::npos != jsonData.find("error_code"))
        {
            str = jsonData;
            str = str.substr(str.find("error_code")+13, 
                    str.find("\"", str.find("error_code")+13) - str.find("error_code")-13);
        }
        return str;
    }

    std::string GetReasonStr(const std::string jsonData)
    {
        std::string str;
        if (std::string::npos != jsonData.find("reason"))
        {
            str = jsonData;
            str = str.substr(str.find("reason")+9, 
                    str.find("\"", str.find("reason")+9) - str.find("reason")-9);
        }
        return str;
    }

	void rep_handle(const boost::shared_ptr<hl::http::reply>& rep, cloud_pro::response_type cbResponseFunc, std::string url)
    {
        hl::shared_buffer body = rep->get_content();
        if (body.size() <= 0)
        {
            printf("apiReply json error1");
            return;
        }

        hl::json::document d;
        std::string JsonStr = std::string(static_cast<const char *>(body.data()), body.size());
        std::string reason = GetReasonStr(JsonStr);
        std::string errorCode = GetErrorCodeStr(JsonStr);
        
        if (d.Parse((char *)JsonStr.c_str(), JsonStr.size()).HasParseError())
        {
            printf("apiReply json error2");
            return;
        }

        RsApiResponse(std::move(cbResponseFunc), d, errorCode, url);
    }

}

