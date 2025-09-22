#include <iostream>  
#include <string>  
#include "curl.h"
#include <unistd.h> 
#include <stdlib.h>
  

static size_t WriteCallback(void *contents, size_t size, size_t nmemb, std::string *userp) {  
    ((std::string*)userp)->append((char*)contents, size * nmemb);  
    return size * nmemb;  
}  


bool POST_BlockDetect(std::string &destApi)
{
	CURL *curl;
	std::string readBuffer; 
	CURLcode res;

	
	curl = curl_easy_init();  
	if (NULL == curl)
	{
		std::cout << "curl_easy_init() called failed!" << std::endl;
		return false;
	}

	
	curl_easy_setopt(curl, CURLOPT_URL, destApi.c_str());  
	curl_easy_setopt(curl, CURLOPT_POST, 1L); 

	
	
	std::string postData = "data=value";  
	curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData.c_str());  

	
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);  
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);  

	
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);  

	
	readBuffer.clear();  

	
	res = curl_easy_perform(curl);	
	if (CURLE_OK != res)
	{
		std::cerr << "apiBlockDetect.cpp Failed to send POST request: " << curl_easy_strerror(res)  << "begin reboot" << std::endl;  
		curl_easy_cleanup(curl);
		return false;
	}

	curl_easy_cleanup(curl);
	return true;
}

int main(int argc,char *argv[]) {  
	std::string destApi;
	if(argc == 2)
	{
		int port = std::stoi(argv[1]);
		destApi = "http://127.0.0.1:" +std::to_string(port) + "/API/BlockDetect";
	}
	else
	{
		destApi = "http://127.0.0.1/API/BlockDetect";
	}

	std::cout << "blockapi:" <<destApi << std::endl;

	while(true)
	{
		POST_BlockDetect(destApi);

		
		sleep(20);
	}

    return 0;  
} 
