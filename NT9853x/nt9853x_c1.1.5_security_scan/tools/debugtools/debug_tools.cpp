
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/un.h>
#include "ftp-manager.h"
#include "logmanage.h"
#include <sys/types.h>
#include <sys/stat.h>
#include "serialog.h"
#include <unistd.h>
#include "rs_securec.h"
#define UNIX_DOMAIN "/tmp/unix.socket"
#if !defined(_SDK_SC335X_16M_)
int Console_size = 512 * 1024;
#else
int Console_size = 256 * 1024;
#endif

#define ReadBuffer_size 4 * 1024

static char readbuf[ReadBuffer_size] = {0};  
static int readbuf_size = ReadBuffer_size;  
static char *End = readbuf;                 

// static const char g_key[]="=#?@!@[Raysharp]&#&{Ipc}^~^<IPCNORMAL>%`%(LogFile)&*&_Key_$|$?#=";
// static unsigned int g_index=0;

static int g_logcollectenable = 1;
static int g_logcollectLastupload = 0; 
tcp_args_t g_tcp_arg;
outcli_data_t g_outcli_data;
static int first_online = 1;

std::map<std::string, notify_vaule> g_notify_mp;

pthread_mutex_t mapmut;

int read_frame(std::string &readframe, int *data_flag)
{
    if (!strlen(readbuf))
    {
        DEBUG_F("[read_frame] buffer no data!");
        return -1;
    }
    char frame_end[] = "\r\n";
    char *pos = NULL;
    char fullframe[ReadBuffer_size] = {0}; 
    int ret = 0;                           

    pos = strstr(readbuf, frame_end);
    if ((pos == NULL) && (End == readbuf + readbuf_size)) 
    {
        DEBUG_F("[read_frame] data over buffer,give up prase!\n");
        DEBUG_F("[read_frame] data is :%s\n", readbuf);
        *data_flag = 1;
        memset(readbuf, 0, readbuf_size);
        End = readbuf;
        return -1;
    }
    else if (pos == NULL) 
    {
        DEBUG_F("[read_frame] No \r\n,save data!!!\n");
        *data_flag = 1;
        return -1;
    }
    
    pos = pos + 2;
    ret = pos - readbuf;          
    for (int a = 0; a < ret; ++a) 
    {
        fullframe[a] = readbuf[a];
    }
    readframe.append(fullframe);
    DEBUG_F("[read_frame] one frame data :[%s]\n", readframe.c_str());

    if ((ret == readbuf_size) || (End == pos)) 
    {
        
        memset(readbuf, 0, readbuf_size);
        End = readbuf;
        *data_flag = 1;
        return ret;
    }

    *data_flag = 0;
    memmove(readbuf, pos, End - pos);
    End = readbuf + (End - pos);

    return ret;
}

void *tcp_connect_send(void *args)
{
    std::string strkeep = "";
    int num1 = 0, num2 = 0, num3 = 0, check_times = 0;
    while (g_logcollectenable)
    {
        num1++;
        num2++;
        check_times++;
        num3++;
        sleep(1);
        if (num3 == 10)
        {
            rwmutex::intance()->rwmutex_lock();
            writeToServer(strkeep, g_tcp_arg);
            rwmutex::intance()->rwmutex_unlock();
            DEBUG_F("keeplive send success\n");
            num3 = 0;
        }

        if (num1 == 30)
        {
            system("free");
            system("netstat -naptu");
            num1 = 0;
        }
        if (num2 == 60)
        {
            system("top -n 1");
            num2 = 0;
        }
        if (check_times == 20) 
        {
            pthread_mutex_lock(&mapmut);
            Check_logfile(g_notify_mp, g_tcp_arg);
            pthread_mutex_unlock(&mapmut);

            check_times = 0;
        }
    }
    return NULL;
}

void *tcp_connect_recv(void *args)
{
    int iSocketFD = 0;
    std::string readbufstr;
    iSocketFD = socket(PF_UNIX, SOCK_STREAM, 0);
    if (iSocketFD < 0)
    {
        DEBUG_F("  socket  ：%d\n", errno);
        g_logcollectenable = 0;
        return 0;
    }

    unsigned int iRemoteAddr = 0;
    struct sockaddr_un stRemoteAddr = {0};
    stRemoteAddr.sun_family = AF_UNIX;
    strcpy(stRemoteAddr.sun_path, UNIX_DOMAIN);

    if (connect(iSocketFD, (struct sockaddr *)&stRemoteAddr, sizeof(stRemoteAddr)) < 0)
    {
        DEBUG_F("  socket  ：%d\n", errno);
        g_logcollectenable = 0;
        close(iSocketFD);
        return 0;
    }

    pthread_t child_tid = 0;
    g_tcp_arg.iSocketFD = iSocketFD;
    pthread_create(&child_tid, NULL, tcp_connect_send, NULL);
    pthread_detach(child_tid);

    int iRecvLen = 0;
    fd_set fds;
    struct timeval tv;
    int res;

    while (g_logcollectenable)
    {
        FD_ZERO(&fds);
        FD_SET(iSocketFD, &fds);
        tv.tv_sec = 1;
        tv.tv_usec = 200 * 1000;

        errno = 0;
        res = select(iSocketFD + 1, &fds, NULL, NULL, &tv);
        if (res < 0)
        {
            if (errno == EINTR || errno == EAGAIN)
            {
                continue;
            }
            perror("select failed");
            g_logcollectenable = 0;
            break;
        }

        if (res == 0)
        {
            DEBUG_F("CLI_over time\n");
            continue;
        }

        if (FD_ISSET(iSocketFD, &fds))
        {
            iRecvLen = read(iSocketFD, End, readbuf_size - (End - readbuf));
            if (iRecvLen <= 0)
            {
                rwmutex::intance()->rwmutex_lock();
                DEBUG_F("CLI_failed:%d\n", errno);
                printf("**************************************************************************************************************\n");
                printf("***********************************{secureye_ipc exit,start debug_tools}**************************************\n");
                printf("**************************************************************************************************************\n");
                usleep(1000 * 1000); 
                g_logcollectLastupload = 1;
                rwmutex::intance()->rwmutex_unlock();
                break;
            }
            else
            {
                DEBUG_F("CLI_read:[%s]\n", readbuf);
                End = readbuf + iRecvLen;
                int data_flag = 0; 
                int ret = 0;
                while (1)
                {
                    if (data_flag == 1)
                    {
                        DEBUG_F("[connect_recv] readFromClt get data handle over!\n");
                        break;
                    }

                    std::string readframe;
                    readframe.clear();
                    ret = read_frame(readframe, &data_flag);
                    if (ret == -1) 
                    {
                        break;
                    }
                    Parse_JSON_data(readframe, &g_outcli_data, g_tcp_arg);
                    g_logcollectenable = Parse_JSON_logenable_data(readframe);
                }
            }
        }
    }
    close(iSocketFD);
    return NULL;
}

void Read_console()
{
    DEBUG_F("Read_console OK!!!\n");
    int ret = -1;
    struct stat statbuf;
    char filename[128] = {'0'};
    char date[16] = {'0'};
    char systar[128], rm_cmd[128], syssd[128];
    char dir_path[16];
#if !defined(_SDK_SC335X_16M_)
    FTP_OPT ftp_opt;
#endif
    char buf_filename[32] = {"/tmp/log_1.txt"};
    char filename_dmesg[128] = {"dmesg.log.tar.gz"};
    char date_dmesg[16] = {'0'};

    while (g_logcollectenable)
    {
        SerialLog::SLogDataBuf td_buf;
        FILE *fp;
        if (0 == SerialLog::Instance()->PopLog4Deque(td_buf) && NULL != td_buf._pbuf)
        {
            fp = fopen(buf_filename, "a");
            fwrite(td_buf._pbuf, td_buf._lens, 1, fp);
            DEBUG_F("fwrite OK!!!\n");
            fclose(fp);
            free(td_buf._pbuf);
        }

        if (access(buf_filename, F_OK) != -1)
        {
            stat(buf_filename, &statbuf);
        }
        else
        {
            statbuf.st_size = 0; 
        }
        if (first_online == 1 && statbuf.st_size >= Console_size)
        {
            switch (g_outcli_data.log_mode)
            {
            case 0:
            {
                DEBUG_F("upload dmesg log to NVR\n");
                DmesgLOG_Tar();
                Get_Dirname(date_dmesg, sizeof(date_dmesg));

                Notify_Ipc(date_dmesg, filename_dmesg, g_tcp_arg);
                pthread_mutex_lock(&mapmut);
                Addlogtomap(g_notify_mp, date_dmesg, filename_dmesg);
                pthread_mutex_unlock(&mapmut);
            }
            break;
            case 1:
            {
                DEBUG_F("upload dmesg log to SD\n");
                DmesgLOG_Tar();
                Get_Dirname(date_dmesg, sizeof(date_dmesg));

                memset(syssd, 0, sizeof(syssd));
                rs_sprintf_s(syssd, sizeof(syssd) ,"cp /tmp/%s %s/ipc_log/%s/", filename_dmesg, g_outcli_data.SD_mountpath.c_str(), date_dmesg);
                system(syssd);

                memset(rm_cmd, 0, sizeof(rm_cmd));
                rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm /tmp/%s -fr", filename_dmesg);
                system(rm_cmd); 
            }
            break;
#if !defined(_SDK_SC335X_16M_)
            case 2:
            {
                DEBUG_F("upload dmesg log to FTP\n");
                DmesgLOG_Tar();
                ftp_opt.file = filename_dmesg;
                MakeRequestUrl(g_outcli_data, filename_dmesg, ftp_opt.url);
                MakeLoginUPwd(g_outcli_data, ftp_opt.user_key);

                DEBUG_F("filename_dmesg:[%s]\n", filename_dmesg);
                ftp_start(ftp_opt.url, ftp_opt.user_key, ftp_opt.file);
                memset(rm_cmd, 0, sizeof(rm_cmd));
                rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm /tmp/%s -fr", filename_dmesg);
                system(rm_cmd); 
            }
            break;
#endif
            default:
                break;
            }
            first_online = 0;
        }

        if ((1 == g_outcli_data.now_uploadflag && statbuf.st_size >= 1024) || (statbuf.st_size >= Console_size) || g_logcollectLastupload == 1)
        {
            switch (g_outcli_data.log_mode)
            {
            case 0: // NVR
            {
                DEBUG_F("upload to NVR\n");
                Get_Filename(filename, sizeof(filename), date, sizeof(date));
                rs_sprintf_s(systar, sizeof(systar) ,"tar -czf /tmp/%s %s", filename, buf_filename);
                system(systar); 
                
                Notify_Ipc(date, filename, g_tcp_arg);
                memset(rm_cmd, 0, sizeof(rm_cmd));
                rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm %s -fr", buf_filename);
                system(rm_cmd); 
                pthread_mutex_lock(&mapmut);
                Addlogtomap(g_notify_mp, date, filename);
                pthread_mutex_unlock(&mapmut);
            }
            break;
            case 1: // SD card
            {
                DEBUG_F("upload to SD\n");
                Get_Filename(filename, sizeof(filename), date, sizeof(date));
                rs_sprintf_s(systar, sizeof(systar) , "tar -czf /tmp/%s %s", filename, buf_filename);
                system(systar); 

                rs_sprintf_s(dir_path, sizeof(dir_path), "%s/ipc_log/%s/", g_outcli_data.SD_mountpath.c_str(), date);
                DEBUG_F("dir_path:[%s]\n", dir_path);

                if (access(dir_path, F_OK) == -1)
                {
                    DEBUG_F("dir_path no exist ok!!");
                    MakeDirectory(dir_path);
                }

                Check_SdLogDirNumber(g_outcli_data.SD_mountpath);

                rs_sprintf_s(syssd, sizeof(syssd), "cp /tmp/%s %s/ipc_log/%s/", filename, g_outcli_data.SD_mountpath.c_str(), date);
                system(syssd);
                rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm /tmp/%s -fr", filename);
                system(rm_cmd); 

                memset(rm_cmd, 0, sizeof(rm_cmd));
                rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm %s -fr", buf_filename);
                system(rm_cmd); 
            }
            break;
#if !defined(_SDK_SC335X_16M_)
            case 2: // ftp
            {
                DEBUG_F("upload to FTP\n");
                Get_Filename(filename, sizeof(filename), date, sizeof(date));
                ftp_opt.file = filename;
                MakeRequestUrl(g_outcli_data, filename, ftp_opt.url);
                MakeLoginUPwd(g_outcli_data, ftp_opt.user_key);

                rs_sprintf_s(systar, sizeof(systar) , "tar -czf /tmp/%s %s", filename, buf_filename);
                system(systar); 

                ftp_start(ftp_opt.url, ftp_opt.user_key, ftp_opt.file);
                rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm /tmp/%s -fr", filename);
                system(rm_cmd); 

                memset(rm_cmd, 0, sizeof(rm_cmd));
                rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm %s -fr", buf_filename);
                system(rm_cmd); 
            }
            break;
#endif
            default:
                break;
            }
            if (g_outcli_data.now_uploadflag == 1)
            {
                g_outcli_data.now_uploadflag = 0; 
            }
        }
        if (g_logcollectLastupload == 1)
        {
            g_logcollectenable = 0; 
        }

        usleep(100 * 1000); 
    }
     
    memset(rm_cmd, 0, sizeof(rm_cmd));
    rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm %s -fr", buf_filename);
    system(rm_cmd);
}

int main(void)
{
    pthread_t stPid = 0;
    pthread_mutex_init(&mapmut, NULL);
    rwmutex::intance()->rwmutex_init();
    pthread_create(&stPid, NULL, tcp_connect_recv, NULL);

    SerialLog::Instance()->start();
    Read_console();
    SerialLog::Instance()->stop();
    pthread_mutex_destroy(&mapmut);
    rwmutex::intance()->rwmutex_destroy();
    printf("main exit()!!!");

    return 0;
}
