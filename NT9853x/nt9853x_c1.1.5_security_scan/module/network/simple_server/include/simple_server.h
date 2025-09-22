#ifndef __SIMPLE_SERVER_H__
#define __SINPLE_SERVER_H__

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <string.h>
#include <vector>
#include <iostream>
#include <pthread.h>
#include <mutex>
#include <map>
#include <string.h>
#include "sgglobal.h"
#include "timerpool.h"
#include "commondebug.h"

namespace SimpleServer
{

class SERVER
{
public:     
 
	static SERVER* Instance() {static SERVER s_obj; return &s_obj;}
	static bool StartServer(const char* port);              
	static bool StopServer();                               


private:
    static bool RegisterOrder();                            
 
    
    static bool HandlerCallback(std::vector<std::string>& vec,  SERVER* pself, bool(*Callback)(std::vector<std::string>&, SERVER*)) ;
    static bool HelpHandler(std::vector<std::string>& vec,      SERVER* pself);             
    static bool ShowSensorHandler(std::vector<std::string>& vec , SERVER* pself); 
    static bool ShowFlashWriteCountHandler(std::vector<std::string>& vec , SERVER* pself); 
    static bool StopHandler(std::vector<std::string>& vec, SERVER* pself);                  
    static bool ExitHandler(std::vector<std::string>& vec,     SERVER* pself);              
    static bool EnterHandler(std::vector<std::string>& vec,      SERVER* pself);            
    
    bool InvalidHandler(const char* buf);                                                   

    static void CheckNormalTimer(unsigned int tid);

    bool IfReadfdsReady(fd_set& tmpfds);                    
    bool ReadyFdHandler(fd_set& tmpfds);                    
    bool AcceptHandler();                                   
    bool ConnectionHandler();                               
    
    bool ParseOrder(char* buf,char* order, std::vector<std::string>& vec);

    const pthread_t& ThreadIDGet() const;                   
    void ThreadIDSet(pthread_t threadID);

    const pthread_mutex_t& MutexGet() const;                
    const pthread_cond_t& CondGet() const;                  
      
    bool FlagStopGet() const;                               
    void FlagStopSet(bool fgStop);

    const int& SockFdGet() const;                           
    void SockFdSet(int sockfd);    
         
    const int& ConFdGet() const;                            
    void ConFdSet(int confd);

    const struct sockaddr_in& AddrGet() const;              
    void AddrSet(struct sockaddr_in addr);

    const sockaddr_in& ClientAddrGet() const;               
    void ClientAddrSet(struct sockaddr_in caddr);

    const socklen_t& LenGet() const;
    void LenSet(socklen_t len);

    const unsigned short PortGet() const;                   
    void PortSet(const char* port);

    const fd_set& ReadFdsGet() const;                       
    void ReadFdsSet(fd_set readfds);
        
    const int NFdsGet() const;                              
    void NFdsSet(int nfds);

    const timer_id& TimerIDGet() const;                     
    void TimerIDSet(timer_id TimeridSendMsg);

    const bool& TimerFlagGet() const;                       
    void TimerFlagSet(bool TimerFlag);

    const bool& IfCheckTimerGet() const;                    
     void IfCheckTimerSet(bool ifCheckTimer);     

    const struct timeval& TimeoutGet() const;               
    void TimeoutSet(long tv_sec, long tv_usec); 

    const char* ServerIPGet() const;                        

    const char* ClientIPGet() const;                        

    
    void VectorSet(std::vector<std::string> vec);         

    
     void FuncSet(bool(*func)(std::vector<std::string>&, SERVER*));     
   
    int SendString(const char* buf);                    
    
    ~SERVER();                                              
    SERVER();                                           
    SERVER(const SERVER &) = delete;                    
    SERVER &operator=(const SERVER&) = delete;          

    int autoOutSensorInfo();
	static void* run(void *server);                     

    pthread_t m_threadID;       
    pthread_mutex_t m_mutex;    
    pthread_cond_t m_cond;      
    bool m_fgStop;              
    int m_sockfd;               
    int m_confd;                
    
    struct sockaddr_in m_addr;  
    struct sockaddr_in m_caddr; 
    socklen_t m_len;
    unsigned short m_port;      
    fd_set m_readfds;           
    int m_nfds;                 
    struct timeval m_timeout;   
    
    timer_id m_TimeridSendMsg;  
    bool m_TimerFlag;           
    bool m_ifCheckTimer;        
    
    static std::map<std::string,bool(*)(std::vector<std::string>&,  SERVER*)> m_map;   
    static std::vector<std::string> m_vec;                          
    static bool(*m_func)(std::vector<std::string>&, SERVER*);       
  
};

void error_handler(const char* errmsg);


int readn(int fd, char *buf, int len);


int writen(int fd, char* buf, int len);


template <typename T>
void print_vector(const T &v)
{
    for (const auto &value : v)
    {
        std::cout << value << " ";
    }
    std::cout << std::endl;
}


template<typename T>
void print_map(const T & m)
{
    for (auto it = m.begin(); it != m.end(); ++it)
    {
        std::cout << it->first << ", " << it->second << std::endl;
    }
    std::cout << "-----------------" << std::endl;
}

}


#endif
