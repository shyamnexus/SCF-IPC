#include "simple_server.h"
#include <sys/prctl.h>
#include "json_param_manage.h"

using namespace SimpleServer;

std::map<std::string,bool(*)(std::vector<std::string>&, SERVER*)> SERVER::m_map;
std::vector<std::string> SERVER::m_vec;
bool (*(SERVER::m_func)) (std::vector<std::string>&, SERVER*);    



SERVER::SERVER()
{
    m_threadID = -1;       
    pthread_mutex_init(&m_mutex, NULL);    
    pthread_cond_init(&m_cond, NULL);
    m_fgStop = true;              
    m_sockfd = -1;              
    m_confd = -1;               
    m_len = -1;
    m_port = -1;  
    m_nfds = -1;                
    m_timeout.tv_sec = 0;   
    m_timeout.tv_usec = 300*1000;    
    
    m_TimeridSendMsg = 0;
    m_TimerFlag = false;       
    m_ifCheckTimer = false;  

    m_map.clear();
    m_vec.clear();
    m_func = NULL;
   
}   


SERVER::~SERVER()
{
    if(!m_fgStop)
        SERVER::StopServer();
    pthread_mutex_destroy(&m_mutex);
    pthread_cond_destroy(&m_cond);
}  


bool SERVER::StartServer(const char* port)
{
    SERVER *pself = SERVER::Instance();
	if(pself->SockFdGet() != -1)
	{
		return false;
	}
    SERVER::RegisterOrder();    
    
    pthread_mutex_t tmutex = pself->MutexGet();
    pthread_mutex_lock(&tmutex); 
    
    pself->FlagStopSet(false);  
    pself->PortSet(port);   

    
     int tsockfd = -1;
     tsockfd = socket(AF_INET, SOCK_STREAM, 0);
     if (tsockfd == -1)
         error_handler("socket error");
     pself->SockFdSet(tsockfd);

     int loop = 1;
     if(-1 == setsockopt(pself->SockFdGet(), SOL_SOCKET, SO_REUSEADDR, (void *)&loop, sizeof(loop)))
         error_handler("setsockopt SO_REUSEADDR fail!");

     
     struct sockaddr_in taddr;  
     taddr.sin_family = AF_INET;
     taddr.sin_port = htons(pself->PortGet());    
	 taddr.sin_addr.s_addr = inet_addr("127.0.0.1");
     pself->AddrSet(taddr);
     DEBUG("PORT = %u , server IP = %s\n", pself->PortGet() , pself->ServerIPGet());
     
     
     int r = bind(pself->SockFdGet(), (struct sockaddr*)&(pself->AddrGet()), sizeof(pself->AddrGet()));
     if (r == -1)
         error_handler("bind error");

     
     r = listen(pself->SockFdGet(), 10);       
     if (r == -1)
         error_handler("listen error");

    fd_set treadfds= pself->ReadFdsGet();
    FD_ZERO(&treadfds);                         
    FD_SET(pself->SockFdGet(), &treadfds);   
    pself->ReadFdsSet(treadfds);
    
    pself->NFdsSet(pself->SockFdGet());         
    
    pthread_mutex_unlock(&tmutex); 
    
    pthread_t thId;
    r = pthread_create(&thId, NULL, run, (void *)pself);
    if(0 != r)
        error_handler("create pthread error");
    pself->ThreadIDSet(thId);

    return true;
}

bool SERVER::StopServer()
{    
    SERVER *pself = SERVER::Instance();
	if(pself->SockFdGet() == -1)
	{
		return false;
	}
    pself->FlagStopSet(true);
    pthread_cond_t tcond = pself->CondGet();
    pthread_cond_broadcast(&tcond); 
    
    if (pself->SockFdGet() != -1)
        close(pself->SockFdGet());
    if (pself->ConFdGet() != -1)
        close(pself->ConFdGet());

    pself->ThreadIDSet(-1); 
    pself->FlagStopSet(true);
    pself->SockFdSet(-1);
    pself->ConFdSet(-1);
    pself->LenSet(-1);
    pself->PortSet("-1");
    pself->NFdsSet(-1);
    //pself->TimeoutSet(0, 0);

    pself->TimerIDSet(0);   
    pself->TimerFlagSet(false);
    pself->IfCheckTimerSet(false);
    pself->FuncSet(NULL);

    std::vector<std::string> vec;
    vec.clear(); 
    pself->VectorSet(vec);  
  

    fd_set treadfds= pself->ReadFdsGet();
    FD_ZERO(&treadfds);             
    pself->ReadFdsSet(treadfds);
    return true;

}


bool SERVER::RegisterOrder()
{
    m_map.insert({"help",SERVER::HelpHandler}); // C++11
    m_map.insert({"showsensor",SERVER::ShowSensorHandler});     
    m_map.insert({"showflashwritecount",SERVER::ShowFlashWriteCountHandler});     
    m_map.insert({"stop",SERVER::StopHandler});    
    m_map.insert({"exit",SERVER::ExitHandler});     
    m_map.insert({"",SERVER::EnterHandler});

    
    return true;
}


bool SERVER::HandlerCallback(std::vector<std::string>& vec, SERVER* pself, bool(*Callback)(std::vector<std::string>&, SERVER*)) 
{    
    Callback(vec, pself);
    DEBUG("HandlerCallback success");
    return true;
}

bool SERVER::HelpHandler(std::vector<std::string>& vec,      SERVER* pself)
{
    pself->SendString("01 help\r\n");
    pself->SendString("02 showsensor  [1 softlight, 2 warmlight, 3 smartIR]\r\n");
	pself->SendString("03 showflashwritecount\r\n");
    //exit
    pself->SendString("04 exit\r\n");
    pself->SendString("\r\n");
    return true;      
}


void SERVER::CheckNormalTimer(unsigned int tid)
{
    SERVER *pself = SERVER::Instance();
    pself->IfCheckTimerSet(true);
    DEBUG("CheckNormalTimer success");
}



bool SERVER::ShowSensorHandler(std::vector<std::string>& vec, SERVER* pself) 
{
    pself->SendString("receive order showsensor\r\n");
    if(vec.size() != 0)
    {       
        char plogbuf[1024] = {0};
        unsigned int lbuf_sz = sizeof(plogbuf);   
        auto it = vec.begin();
        unsigned int slogType = atoi((*it).c_str());
        DEBUG("slog Type = %u", slogType);
        pself->SendString(plogbuf);
    }
    pself->SendString("\r\n");
    return true;
}

bool SERVER::ShowFlashWriteCountHandler(std::vector<std::string>& vec , SERVER* pself)
{
	pself->SendString("receive order showflashwritecount\r\n");
	char plogbuf[512] = {0};
	const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
    GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	rs_sprintf_s(plogbuf, sizeof(plogbuf), "FlashWriteTotalCount:[%u]\r\n", pstKeyParam->FlashWriteCount);
	pself->SendString(plogbuf);
	return true;
}

bool SERVER::EnterHandler(std::vector<std::string>&vec, SERVER* pself)
{
    return true;
}

bool SERVER::StopHandler(std::vector<std::string>& vec, SERVER* pself)
{
    pself->SendString("receive order stop\r\n");
  
    if (pself->TimerIDGet())
        TimerPool::killTimer(pself->TimerIDGet());
    
    pself->TimerIDSet(0);
    pself->TimerFlagSet(false);
    pself->IfCheckTimerSet(false);
    
    pself->FuncSet(NULL);
    vec.clear();        
    pself->VectorSet(vec);  
    
    pself->SendString("\r\n");
    DEBUG("stop Timer success");
    return true;
}

bool SERVER::ExitHandler(std::vector<std::string>& vec,     SERVER* pself)
{
    pself->SendString("receive orders exit\r\n");

    fd_set treadfds = pself->ReadFdsGet();
    FD_CLR(pself->ConFdGet(), &treadfds); 
    pself->ReadFdsSet(treadfds);
    
    close(pself->ConFdGet());   
    pself->ConFdSet(-1);
    pself->LenSet(-1);
    return true;
}

void* SERVER::run(void *server)
{
	prctl(PR_SET_NAME, (unsigned long)"simplerun", 0,0,0);
    SERVER *pself = NULL;
    pself = static_cast<SERVER*>(server);
    pthread_detach(pself->ThreadIDGet());
    pthread_mutex_t tmutex = pself->MutexGet();

    pthread_mutex_lock(&tmutex);    
    

    while(1)
    {
        pself->autoOutSensorInfo();
        
        if(pself->FlagStopGet())    
        {              
            pthread_cond_t tcond = pself->CondGet();
            pthread_cond_wait(&tcond, &tmutex); 
            if(pself->FlagStopGet())    
                break;   
        }
        fd_set tmpfds = pself->ReadFdsGet();    
		
        if(!pself->IfReadfdsReady(tmpfds)) 
            continue;
        else 
            pself->ReadyFdHandler(tmpfds);    

    
    }
     pthread_mutex_unlock(&tmutex); 
    return NULL;

}


bool SERVER::IfReadfdsReady(fd_set& tmpfds)
{
    SERVER *pself = SERVER::Instance();
	
    struct timeval timeout;
    timeout.tv_sec = m_timeout.tv_sec;         
    timeout.tv_usec = m_timeout.tv_usec;

    int r = select(pself->NFdsGet()+1, &tmpfds, NULL, NULL, &timeout); 
    if (r == -1)
        error_handler("select error");
    else if (r == 0) 
       return false;
    else            
        return true;

	return true;
}


bool SERVER::ReadyFdHandler(fd_set& tmpfds)
{
    SERVER *pself = SERVER::Instance();       

    if(FD_ISSET(pself->SockFdGet(), &tmpfds))     //server
    {   
       if(pself->AcceptHandler())
        {
            DEBUG("accept confd success");
            return true;
        }
    }
    else if(FD_ISSET(pself->ConFdGet(), &tmpfds)) //client
    {   
        if(pself->ConnectionHandler())
        {
            DEBUG("connection handler success");
            return true;
        }
    }

	return false;
}


bool SERVER::AcceptHandler()
{
    SERVER *pself = SERVER::Instance();   
    
    pself->LenSet(sizeof(pself->ClientAddrGet()));
    int tconfd = -1; 
    socklen_t len = pself->LenGet();
    tconfd = accept(pself->SockFdGet(), (struct sockaddr*)&(pself->ClientAddrGet()), &len);
    if (tconfd == -1)
        error_handler("accept error");    
        
    if (pself->ConFdGet() > 0)    
    {
        DEBUG("already have confd accept");      
        close(tconfd);               
        return false;
    }    

    pself->ConFdSet(tconfd);
    fd_set treadfds = pself->ReadFdsGet();
    FD_SET(pself->ConFdGet(), &treadfds); 
    pself->ReadFdsSet(treadfds);
    
    if (pself->NFdsGet()< pself->ConFdGet())       
        pself->NFdsSet(pself->ConFdGet());
    
    DEBUG("sockfd = %d, confd = %d, m_nfds = %d, cllient IP = %s\n", pself->SockFdGet(), pself->ConFdGet(), pself->NFdsGet(),pself->ClientIPGet());

    return true;
}


bool SERVER::ConnectionHandler()
{
    std::vector<std::string> vec;
    vec.clear(); 

    SERVER *pself = SERVER::Instance();   
    
    
    char buf[1024] = {0};
    int len = sizeof(buf);
    int read_bytes = 0;
    int index = -1;
    while (1)
    {
        int r = read(pself->ConFdGet(), buf + read_bytes, len - read_bytes);
        if (r == -1)
            error_handler("read error");
        if (r == 0)
            break;
        read_bytes += r;
        if ((read_bytes == len) || ((buf[read_bytes-1] == '\n') && (buf[read_bytes-2] == '\r')) )
        {
            index = 0;
            break;
        }
        else if((read_bytes == len) || (buf[read_bytes-1] == '\n'))
        {
            index = 1;
            break;
        }
    }
    
    if(index == 0)
        buf[read_bytes-2] = '\0';    
    else if(index == 1)
        buf[read_bytes-1] = '\0';
    
    if (read_bytes == -1)
        error_handler("recv error");
    else if (read_bytes == 0)    
    {
        fd_set treadfds = pself->ReadFdsGet();
        FD_CLR(pself->ConFdGet(), &treadfds); 
        pself->ReadFdsSet(treadfds);
        
        close(pself->ConFdGet());   
        pself->ConFdSet(-1);
        pself->LenSet(-1);
        return false;
    }
    else
    {
        char order[1024] = {0};
        ParseOrder(buf,order,vec);  
               
        DEBUG("recvd order = %s, recvd param num = %d", order, vec.size());

        std::string tmp = order;
        auto it = m_map.find(tmp);    
        if (it != m_map.end())     
        {           
            DEBUG("found success!");
            std::cout << "it->first = " << it->first << std::endl; 

            if(vec.size() != 0)
            {     
                if(strcmp((vec.back()).c_str(), "auto") == 0)    
                 {
                    if(m_func == NULL)
                        pself->FuncSet(it->second);     

                    pself->VectorSet(vec);          

                    DEBUG("printf m_vec:");
                    print_vector(m_vec);
                    
                     DEBUG("start Timer!");
                     timer_id TimeridSendMsg = TimerPool::startTimer(1*1000, pself->CheckNormalTimer);
                     pself->TimerIDSet(TimeridSendMsg);
                     pself->TimerFlagSet(true);
                }
            }

            if(!pself->TimerFlagGet() || (pself->TimerFlagGet() && strcmp(it->first.c_str(), "stop") == 0))  
                SERVER::HandlerCallback(vec, this, it->second);   

        }
        else                    
        {
            DEBUG("not found!");
            if(index == 0)
                buf[read_bytes-2] = '\0';
            else if(index == 1)
                buf[read_bytes-1] = '\0';
            
            if(!pself->TimerFlagGet())  
                InvalidHandler(buf);
        }     
    }

    return true;
}


int SERVER::autoOutSensorInfo()
{
    if(this->IfCheckTimerGet())    
    {
        SERVER::HandlerCallback(m_vec, this, m_func);   
        this->IfCheckTimerSet(false);
    } 

    return 0;
}



bool SERVER::ParseOrder(char* buf, char* order, std::vector<std::string>& vec)
{
    vec.clear(); 
    char* p = buf;
    bool flag = false;
    while(*p != '\0' && (*p != '\n'))
    {
        char s[1024] = {0};  
        int i = 0;
        while ((*p != ' ') && (*p!= '\0'))
        {
            s[i] = *p;
            i++;
            p++;
        }   
        s[i] = '\0';
     
        if (!flag)
        {    
            for (;i >= 0; i--)
                order[i] = s[i];
            flag = true;
        }
        else        
        {
            vec.push_back(s);
        }           
        p++;
    }
    return true;
}


bool SERVER::InvalidHandler(const char* buf) 
{ 
    SERVER *pself = SERVER::Instance();   

    char tbuf[1024] = {0}; 
    rs_sprintf_s(tbuf, sizeof(tbuf), "%s'%s', %s\n", "Invalid command : ", buf, "You can use command 'help' to see the supported commands");
    SendString(tbuf);
    SendString("\r\n");
    return true; 
}


const pthread_t& SERVER::ThreadIDGet() const 
{
    return m_threadID;
}
void SERVER::ThreadIDSet(pthread_t threadID)
{
    m_threadID = threadID;
}


const pthread_mutex_t& SERVER::MutexGet() const
{
    return m_mutex;
}


const pthread_cond_t& SERVER::CondGet() const
{
    return m_cond;
}


bool SERVER::FlagStopGet() const
{
    return m_fgStop;
}
void SERVER::FlagStopSet(bool fgStop)
{
    m_fgStop = fgStop;
}

 
const int& SERVER::SockFdGet() const     
{
    return m_sockfd;
}
void SERVER::SockFdSet(int sockfd)
{
    m_sockfd = sockfd;
}


const int& SERVER::ConFdGet() const   
{
    return m_confd;
}
void SERVER::ConFdSet(int confd)
{
    m_confd = confd;
}


const struct sockaddr_in& SERVER::AddrGet() const
{
    return m_addr;
}
void SERVER::AddrSet(struct sockaddr_in addr)
{
    m_addr = addr;
}


const sockaddr_in& SERVER::ClientAddrGet() const
{
    return m_caddr;
}
void SERVER::ClientAddrSet(struct sockaddr_in caddr)
{
    m_caddr = caddr;
}

const socklen_t& SERVER::LenGet() const
{
    return m_len;
}
void SERVER::LenSet(socklen_t len)
{
    m_len = len;
}


const unsigned short SERVER::PortGet() const         
{
    return m_port;
}
void SERVER::PortSet(const char* port)
{
    m_port = atoi(port);
}


const fd_set& SERVER::ReadFdsGet() const
{
    return m_readfds;
}
void SERVER::ReadFdsSet(fd_set readfds)
{
    m_readfds = readfds;
}


const int SERVER::NFdsGet() const
{
    return m_nfds;
}
void SERVER::NFdsSet(int nfds)
{
    m_nfds = nfds;
}


const timer_id& SERVER::TimerIDGet() const                            
{
    return m_TimeridSendMsg;

}

void SERVER::TimerIDSet(timer_id TimeridSendMsg)
{
    m_TimeridSendMsg = TimeridSendMsg;
}


const bool& SERVER::TimerFlagGet() const                 
{
    return m_TimerFlag;
}

void SERVER::TimerFlagSet(bool TimerFlag)
{
    m_TimerFlag = TimerFlag;
}



const bool& SERVER::IfCheckTimerGet() const              
{
    return m_ifCheckTimer;
}

void SERVER::IfCheckTimerSet(bool ifCheckTimer)
{
    m_ifCheckTimer = ifCheckTimer;
}


const struct timeval& SERVER::TimeoutGet() const  
{
    return m_timeout;
}


void SERVER::TimeoutSet(long tv_sec, long tv_usec)  
{
    m_timeout.tv_sec = tv_sec;         
    m_timeout.tv_usec = tv_usec;

}


const char* SERVER::ServerIPGet() const
{
    return inet_ntoa(m_addr.sin_addr);
}


const char* SERVER::ClientIPGet() const
{
    return inet_ntoa(m_caddr.sin_addr);
}


 void SERVER::VectorSet(std::vector<std::string> vec)
{
    m_vec.assign(vec.begin(),vec.end());    
}

 

void SERVER::FuncSet(bool(*func)(std::vector<std::string>&, SERVER*))
{
    m_func = func;
}


int SERVER::SendString(const char* buf)
{
    SERVER *pself = SERVER::Instance();   
    char* tbuf = const_cast<char*>(buf);
    int len = strlen(buf);
    int write_bytes = 0;

    while (1)
    {
        int r = write(pself->ConFdGet(), tbuf + write_bytes, len - write_bytes);
        if (r == -1)
            error_handler("read error");
        if (r == 0)
            break;
        write_bytes += r;
        if ((write_bytes == len) || (tbuf[write_bytes-1] == '\n')) 
            break; 
    }
    return write_bytes;

}


void SimpleServer::error_handler(const char* errmsg)
{   
    perror(errmsg);
    exit(1);
}


int SimpleServer::readn(int fd, char *buf, int len)
{
    int readed_bytes = 0;
    while (1)
    {
        int r = read(fd, buf + readed_bytes, len - readed_bytes);
        if (r == -1)
            return -1;

        if (r == 0)
            return readed_bytes;
        readed_bytes += r;

        if (readed_bytes == len)
            return readed_bytes;
    }
}


int SimpleServer::writen(int fd, char* buf, int len)
{
    int write_bytes = 0;
    while(1)
    {
        int r = write(fd, buf + write_bytes, len - write_bytes);
        if (r == -1)    
            return -1;
        if (r == 0) 
            return write_bytes;
        write_bytes += r;
        if (write_bytes == len)
            return write_bytes;           
    }
}



