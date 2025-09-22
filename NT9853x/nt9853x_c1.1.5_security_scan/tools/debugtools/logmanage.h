#include <map>
#include <vector>
#include <algorithm>

#define DEBUG_F(fmt, ...) LogFmtPrint("", "COMMON", __func__, __LINE__, fmt, ##__VA_ARGS__)
#define logdir_number 7

class Data
{
public:
    int year, month, day;
    Data(int y, int m, int d) : year(y), month(m), day(d) {}
};

class rwmutex
{
public:
    static rwmutex *intance()
    {
        static rwmutex s_obj;
        return &s_obj;
    }
    void rwmutex_init()
    {
        pthread_mutex_init(&m_rwmutex, NULL);
    }
    void rwmutex_lock()
    {
        pthread_mutex_lock(&m_rwmutex);
    }
    void rwmutex_unlock()
    {
        pthread_mutex_unlock(&m_rwmutex);
    }
    void rwmutex_destroy()
    {
        pthread_mutex_destroy(&m_rwmutex);
    }

private:
    pthread_mutex_t m_rwmutex;
};

typedef struct st_readcli_data
{
    std::string user;
    std::string pwd;
    std::string server_address;
    int log_mode;       
    int now_uploadflag; 
    std::string SD_mountpath;
    std::string time_zone; 
    std::string time_dirname;
} outcli_data_t;

 
typedef struct
{
    int time_t;
    std::string dir_name;
} notify_vaule;

typedef struct st_tcp_args_t
{
    int iSocketFD;
} tcp_args_t;

void Get_Filename(char *filename, int fsz, char *date, int dsz);
void Get_Dirname(char *date, int dsz);
int updateTimeZone(const char *tz); 
void updatetime(struct tm *t_time); 
int writeToServer(std::string str, tcp_args_t write_tcpargs);
void Parse_JSON_data(std::string parse_data, outcli_data_t *parse_outclidata, tcp_args_t parse_tcpargs);
int Parse_JSON_logenable_data(std::string parse_data);
#if !defined(_SDK_SC335X_16M_)
void MakeRequestUrl(outcli_data_t outcli_data, char *file_name, std::string &fmtcurl); 
void MakeLoginUPwd(outcli_data_t outcli_data, std::string &user_pwd);
#endif
void Notify_Ipc(const char *notify_date, const char *notify_filename, tcp_args_t notify_tcpargs);
bool MakeDirectory(const char *directory);
void DmesgLOG_Tar();
void Check_logfile(std::map<std::string, notify_vaule> &check_mp, tcp_args_t check_tcpargs);
void Addlogtomap(std::map<std::string, notify_vaule> &Add_mp, const char *add_date, const char *add_filename, int add_times = 0);
void LogFmtPrintA(const char *pcolor, const char *pmodname, const char *pfunc, int iline, const char *format, ...);
void LogFmtPrint(const char *pcolor, const char *pmodname, const char *pfunc, int iline, const char *format, ...);
void split_number(std::string str, std::string delimit, std::vector<int> &result);
bool comparer(Data object_a, Data object_b);
int Check_SdLogDirNumber(std::string SD_mountpath);