
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"
#include <sstream>
#include <dirent.h>
#include <sys/stat.h>
#include "logmanage.h"
#include "ftp-manager.h"
#include <unistd.h>
#include "rs_securec.h"
void Get_Filename(char *filename, int fsz, char *date, int dsz)
{
    char buf[128] = {0};
    char proc_name[256] = {"ifconfig eth0|grep \"HWaddr\"|awk -F ' ' '{print $5}'"};
    FILE *fp = popen(proc_name, "r");
    if (fp == NULL)
    {
        DEBUG_F("popen failed \n");
        return;
    }
    fread(buf, 128, 1, fp);
    rs_snprintf_s(buf, sizeof(buf), sizeof(buf)-1, "%c%c%c%c%c%c%c%c%c%c%c%c", buf[0], buf[1], buf[3], buf[4], buf[6], buf[7], buf[9], buf[10], buf[12], buf[13], buf[15], buf[16]);

    struct tm time_tmp;
    updatetime(&time_tmp);
    char time_filename[64] = {0};
    rs_snprintf_s(time_filename, sizeof(time_filename), sizeof(time_filename)-1, "%d%02d%02d_%02d%02d%02d", time_tmp.tm_year, time_tmp.tm_mon, time_tmp.tm_mday, time_tmp.tm_hour, time_tmp.tm_min, time_tmp.tm_sec);
    rs_snprintf_s(filename, fsz, fsz-1, "%s_%s.log.tar.gz", time_filename, buf);

    char time_date[dsz] = {0};
    rs_snprintf_s(time_date, sizeof(time_date), sizeof(time_date)-1, "%d_%02d_%02d", time_tmp.tm_year, time_tmp.tm_mon, time_tmp.tm_mday);
    rs_sprintf_s(date, dsz, "%s", time_date);
    pclose(fp);
}

void Get_Dirname(char *date, int dsz)
{
    struct tm time_tmp;
    updatetime(&time_tmp);
    char time_date[dsz] = {0};
    rs_snprintf_s(time_date, sizeof(time_date), sizeof(time_date)-1, "%d_%02d_%02d", time_tmp.tm_year, time_tmp.tm_mon, time_tmp.tm_mday);
    rs_sprintf_s(date, dsz, "%s", time_date);
}

int updateTimeZone(const char *tz) 
{
    int ret = setenv("TZ", tz, 1);
    if (ret != 0)
    {
        DEBUG_F("set tz envirment err\n");
    }
    tzset();
    return ret;
}

void updatetime(struct tm *t_time) 
{
    time_t loadtime;
    
    time(&loadtime);
    
    struct tm *p;
    p = localtime(&loadtime);

    t_time->tm_year = 1900 + p->tm_year;
    t_time->tm_mon = 1 + p->tm_mon;
    t_time->tm_mday = p->tm_mday;
    t_time->tm_hour = p->tm_hour;
    t_time->tm_min = p->tm_min;
    t_time->tm_sec = p->tm_sec;
}

int writeToServer(std::string str, tcp_args_t write_tcpargs)
{
    int ret = 0;
    char send_buf[4096] = {0};
    if (0 > write_tcpargs.iSocketFD)
    {
        DEBUG_F("writeToServer iSocketFD error\n");
        return -1;
    }

    memset(send_buf, 0, sizeof(send_buf));
    rs_sprintf_s(send_buf, sizeof(send_buf), "%s\r\n", str.c_str());
    ret = write(write_tcpargs.iSocketFD, send_buf, strlen(send_buf));
    DEBUG_F("writeToServer:[%s]\n", send_buf);
    return ret;
}

void Parse_JSON_data(std::string parse_data, outcli_data_t *parse_outclidata, tcp_args_t parse_tcpargs)
{
    std::string data = parse_data;
    std::string Key_Transfer;
    std::string Value_Transfer;
    rapidjson::Document dom;
    if (!dom.Parse(data.data()).HasParseError())
    {
        if (dom.HasMember("cmd") && dom.HasMember("msgtype") && dom.HasMember("time_zone"))
        {
            for (rapidjson::Value::ConstMemberIterator it = dom.MemberBegin(); it != dom.MemberEnd(); ++it)
            {
                Key_Transfer = it->name.GetString();
                Value_Transfer = it->value.GetString();
                if (dom.HasMember(it->name) && it->value.IsString())
                {
                    if (Key_Transfer == "cmd")
                    {
                        if (Value_Transfer == "logupload_set")
                        {
                            rapidjson::Document doc;
                            doc.SetObject();
                            rapidjson::Document::AllocatorType &allocator = doc.GetAllocator();
                            doc.AddMember("msgtype", "respond", allocator);
                            doc.AddMember("result", "true", allocator);
                            rapidjson::StringBuffer strBuf;
                            rapidjson::Writer<rapidjson::StringBuffer> writer(strBuf);
                            doc.Accept(writer);
                            std::string doc_str = strBuf.GetString();
                            writeToServer(doc_str.c_str(), parse_tcpargs);
                        }
                    }
                    else if (Key_Transfer == "time_zone") 
                    {
                        parse_outclidata->time_zone = Value_Transfer;
                        DEBUG_F("[Parse_JSON_data] time_zone:[%s]\n", parse_outclidata->time_zone.c_str());
                        updateTimeZone(parse_outclidata->time_zone.c_str());
                    }
                }
            }
        }
        else if (dom.HasMember("username") || dom.HasMember("password") || dom.HasMember("server_address") || dom.HasMember("log_collect_mode"))
        {
            for (rapidjson::Value::ConstMemberIterator iter = dom.MemberBegin(); iter != dom.MemberEnd(); ++iter)
            {
                std::string name = (iter->name).GetString();
                const rapidjson::Value &value = iter->value;
                if (value.IsString())
                {
                    if (name == "username")
                    {
                        parse_outclidata->user = value.GetString();
                    }
                    else if (name == "password")
                    {
                        parse_outclidata->pwd = value.GetString();
                    }
                    else if (name == "server_address")
                    {
                        parse_outclidata->server_address = value.GetString();
                    }
                    else if (name == "SD_mountpath")
                    {
                        parse_outclidata->SD_mountpath = value.GetString();
                        DEBUG_F("[Parse_JSON_data] SD_mountpath:[%s]\n", parse_outclidata->SD_mountpath.c_str());
                    }
                }
                else if (value.IsInt())
                {
                    if (name == "log_collect_mode") // 0:NVR 1:SD_Card 2:ftp
                    {
                        parse_outclidata->log_mode = value.GetInt();
                    }
                }
            }
        }
        else if (dom.HasMember("now_uploadflag"))
        {
            for (rapidjson::Value::ConstMemberIterator iter = dom.MemberBegin(); iter != dom.MemberEnd(); ++iter)
            {
                std::string name = (iter->name).GetString();
                const rapidjson::Value &value = iter->value;
                if (value.IsInt())
                {
                    if (name == "now_uploadflag")
                    {
                        parse_outclidata->now_uploadflag = value.GetInt();
                        DEBUG_F("[Parse_JSON_data] now_uploadflag:[%d]\n", parse_outclidata->now_uploadflag);
                    }
                }
            }
        }
        else if (dom.HasMember("time_zone"))
        {
            for (rapidjson::Value::ConstMemberIterator it = dom.MemberBegin(); it != dom.MemberEnd(); ++it)
            {
                Key_Transfer = it->name.GetString();
                Value_Transfer = it->value.GetString();
                if (dom.HasMember(it->name) && it->value.IsString())
                {
                    if (Key_Transfer == "time_zone")
                    {
                        parse_outclidata->time_zone = Value_Transfer;
                        DEBUG_F("[Parse_JSON_data] time_zone:[%s]\n", parse_outclidata->time_zone.c_str());
                        updateTimeZone(parse_outclidata->time_zone.c_str());
                    }
                }
            }
        }
    }
}

int Parse_JSON_logenable_data(std::string parse_data)
{
    int parse_logcollectenable = 1;
    std::string data = parse_data;
    std::string Key_Transfer;
    std::string Value_Transfer;
    rapidjson::Document dom;
    if (!dom.Parse(data.data()).HasParseError())
    {
        if (dom.HasMember("log_collect_enable"))
        {
            for (rapidjson::Value::ConstMemberIterator iter = dom.MemberBegin(); iter != dom.MemberEnd(); ++iter)
            {
                std::string name = (iter->name).GetString();
                const rapidjson::Value &value = iter->value;
                if (value.IsInt())
                {
                    if (name == "log_collect_enable")
                    {
                        parse_logcollectenable = value.GetInt();
                        return parse_logcollectenable;
                    }
                }
            }
        }
    }
    return 1;
}
#if !defined(_SDK_SC335X_16M_)
void MakeRequestUrl(outcli_data_t outcli_data, char *file_name, std::string &fmtcurl) 
{
    std::ostringstream os;
    std::ostringstream ot;
    std::string _filePath;
    FTP_OPT ftp_opt;
    char tmp_os[128], tmp_ot[128];
    _filePath = outcli_data.server_address; 
    if (_filePath.find("ftp://") != std::string::npos || _filePath.find("http://") != std::string::npos || _filePath.find("https://") != std::string::npos)
    {
        if (_filePath[_filePath.size() - 1] != '/')
        {
            os << _filePath << "/" << file_name;
        }
        else
        {
            os << _filePath << file_name;
        }
    }
    fmtcurl = os.str();
    DEBUG_F("MakeRequestUrl fmtcurl:[%s]\n", fmtcurl.c_str());
}

void MakeLoginUPwd(outcli_data_t outcli_data, std::string &user_pwd)
{
    std::ostringstream os;
    char tmp_os[128];
    os << outcli_data.user << ":" << outcli_data.pwd;
    user_pwd = os.str();
}
#endif

void Notify_Ipc(const char *notify_date, const char *notify_filename, tcp_args_t notify_tcpargs)
{
    
    rapidjson::Document doc;
    doc.SetObject();
    rapidjson::Document::AllocatorType &allocator = doc.GetAllocator();
    doc.AddMember("msgtype", "request", allocator);
    rapidjson::Value str_value(rapidjson::kStringType);
    std::string tmp_filepath = notify_filename;
    str_value.SetString(tmp_filepath.c_str(), tmp_filepath.size());
    doc.AddMember("file_name", str_value, allocator);
    std::string tmp_date = notify_date;
    str_value.SetString(tmp_date.c_str(), tmp_date.size());
    doc.AddMember("dir_name", str_value, allocator);

    rapidjson::StringBuffer strBuf;
    rapidjson::Writer<rapidjson::StringBuffer> writer(strBuf);
    doc.Accept(writer);
    std::string doc_str = strBuf.GetString();
    writeToServer(doc_str.c_str(), notify_tcpargs);
}

bool MakeDirectory(const char *directory)
{
    char tmp[256], *StartPtr, *EndPtr;
    int len;
    bool MakeFlag = true;
    char DirTemp[256];

    if ((directory == NULL) || (*(directory + 0) != '/') || (strlen(directory) >= 256))
    {
        return false; // pointer is null or the directory is not an absolute directory
    }
    if (*(directory + 1) == '\0')
    {
        return true; // mkdir "/",so return directly
    }
    StartPtr = (char *)directory + 1; // skip the root directory '/'
    while ((EndPtr = strstr(StartPtr, "/")) != NULL)
    {
        if ((EndPtr - StartPtr) == 0)
        {
            return false; // two '/',i.e:"/test//test"
        }
        StartPtr = EndPtr + 1;
        if (*StartPtr == '\0')
        {
            break;
        }
    }

    strcpy(DirTemp, directory);
    if (*(DirTemp + strlen(DirTemp) - 1) == '/')
    {
        *(DirTemp + strlen(DirTemp) - 1) = '\0'; // the directory is end with '/',replace it with '\0'
    }

    StartPtr = DirTemp + 1; // skip the root directory '/'
    tmp[0] = '/';
    tmp[1] = '\0';
    while ((EndPtr = strstr(StartPtr, "/")) != NULL)
    {
        len = EndPtr - StartPtr;
        if (len > 0)
        {
            strncat_s(tmp,  sizeof(tmp), StartPtr, len);
            if ((mkdir(tmp, 0777) < 0) && (errno != EEXIST)) // directory is exist,so make failed
            {
                MakeFlag = false; // make failed
                break;
            }
            StartPtr = EndPtr + 1;
            if (*StartPtr == '\0')
            {
                break;
            }
            strcat(tmp, "/");
        }
        else
        {
            MakeFlag = false;
            break;
        }
    }

    if (EndPtr == NULL)
    {
        if ((mkdir(DirTemp, 0777) < 0) && (errno != EEXIST))
        {
            MakeFlag = false;
        }
    }

    return MakeFlag;
}
void DmesgLOG_Tar()
{
    
    char sysdemsg[128];
    char systar_demsg[128];
    char sysrm[128];

    rs_sprintf_s(sysdemsg, sizeof(sysdemsg), "dmesg > /tmp/dmesg.log");
    system(sysdemsg);

    
    rs_sprintf_s(systar_demsg, sizeof(systar_demsg), "tar -czf /tmp/dmesg.log.tar.gz /tmp/dmesg.log");
    system(systar_demsg);

    
    rs_sprintf_s(sysrm, sizeof(sysrm), "rm /tmp/dmesg.log -fr");
    system(sysrm);
}
/**************************************
 
****************************************/
void Check_logfile(std::map<std::string, notify_vaule> &check_mp, tcp_args_t check_tcpargs)
{
    char check_filename[64] = {'0'};
    char check_rmcmd[64] = {'0'};
    for (std::map<std::string, notify_vaule>::iterator it = check_mp.begin(); it != check_mp.end();)
    {
        DEBUG_F("file_name:[%s],dir_name:[%s],times:[%d]\n", it->first.c_str(), it->second.dir_name.c_str(), it->second.time_t);
        rs_sprintf_s(check_filename, sizeof(check_filename), "/tmp/%s", it->first.c_str());
        if (access(check_filename, F_OK) == -1)
        {
            
            check_mp.erase(it++);
            DEBUG_F("[Check_logfile] *****************************Log does not exist, delete!!!*********************************\n");
        }
        else
        {
            if (it->second.time_t < 9) // 20 * 9 == 180s
            {
                
                Notify_Ipc(it->second.dir_name.c_str(), it->first.c_str(), check_tcpargs);
                DEBUG_F("[Check_logfile] ***********************Notify NVR to read logs!!!*************************************\n");

                
                it->second.time_t += 1;
                it++;
            }
            else
            {
                
                check_mp.erase(it++);
                
                rs_sprintf_s(check_rmcmd, sizeof(check_rmcmd), "rm %s -rf", check_filename);
                system(check_rmcmd);
                DEBUG_F("[Check_logfile] *********************************Delete logs after 3 minutes!!!*************************\n");
            }
        }
    }
}
/***********************************************
 
***********************************************/
void Addlogtomap(std::map<std::string, notify_vaule> &Add_mp, const char *add_date, const char *add_filename, int add_times)
{
    notify_vaule addtmp;
    addtmp.dir_name = add_date;
    addtmp.time_t = add_times;
    Add_mp.insert(std::pair<std::string, notify_vaule>(add_filename, addtmp));
    DEBUG_F("************************************Addlogtomap OK!!***********************************************\n");
}

void LogFmtPrintA(const char *pcolor, const char *pmodname, const char *pfunc, int iline, const char *format, ...)
{
#if defined(_DEBUG_)
    time_t now;
    struct tm *tm_now;
    struct timeval tval;
    char tbuf[2048] = {0};
    FILE *fp = NULL;
    char tfile[128] = "/tmp/debug_001.log";

    fp = fopen(tfile, "aw");
    if (NULL == fp)
    {
        DEBUG_F("fopen %s failed!!!\r\n", tfile);
        return;
    }

    gettimeofday(&tval, NULL);
    now = tval.tv_sec;
    tm_now = localtime(&now);

    if (strlen(pcolor) > 0)
        fprintf(fp, "%s", pcolor);
    fprintf(fp, "%s <%s>(%d) [%d-%02d-%02d %02d:%02d:%02d.%03ld] ", pmodname, pfunc, iline, tm_now->tm_year - 100, tm_now->tm_mon + 1, tm_now->tm_mday, tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, (tval.tv_usec) / 1000);

    va_list vArgList;
    va_start(vArgList, format);
    vsnprintf(tbuf, sizeof(tbuf), format, vArgList);
    va_end(vArgList);

    if (strlen(pcolor) > 0)
        fprintf(fp, "%s%s\r\n", tbuf, "\033[0m");
    else
        fprintf(fp, "%s\r\n", tbuf);

    fflush(fp);
    fclose(fp);
#endif
}
void LogFmtPrint(const char *pcolor, const char *pmodname, const char *pfunc, int iline, const char *format, ...)
{
#if defined(_DEBUG_)
    time_t now;
    struct tm *tm_now;
    struct timeval tval;
    char tbuf[4096] = {0};

    gettimeofday(&tval, NULL);
    now = tval.tv_sec;
    tm_now = localtime(&now);

    if (strlen(pcolor) > 0)
        fprintf(stdout, "%s", pcolor);
    fprintf(stdout, "%s <%s>(%d) [%d-%02d-%02d %02d:%02d:%02d.%03ld] ", pmodname, pfunc, iline, tm_now->tm_year - 100, tm_now->tm_mon + 1,
            tm_now->tm_mday, tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, (tval.tv_usec) / 1000);

    va_list vArgList;
    va_start(vArgList, format);
    vsnprintf(tbuf, sizeof(tbuf), format, vArgList);
    va_end(vArgList);

    if (strlen(pcolor) > 0)
        fprintf(stdout, "%s%s\r\n", tbuf, "\033[0m");
    else
        fprintf(stdout, "%s\r\n", tbuf);

    fflush(stdout);
#endif
}


void split_number(std::string str, std::string delimit, std::vector<int> &result)
{
    size_t pos = str.find(delimit);
    str += delimit;
    while (pos != std::string::npos)
    {
        std::string temp = str.substr(0, pos);
        int n = atoi(temp.c_str());
        result.push_back(n);
        str = str.substr(pos + 1);
        pos = str.find(delimit);
    }
}
bool comparer(Data object_a, Data object_b)
{
    if (object_a.year == object_b.year)
        if (object_a.month == object_b.month)
            return object_a.day < object_b.day;
        else
            return object_a.month < object_b.month;
    else
        return object_a.year < object_b.year;
}

int Check_SdLogDirNumber(std::string SD_mountpath)
{
    DIR *dp;
    struct dirent *dirp;
    char dirname[64] = {'0'};
    rs_sprintf_s(dirname, sizeof(dirname), "%s/ipc_log", SD_mountpath.c_str());
    DEBUG_F("dirname %s\n", dirname);
    if ((dp = opendir(dirname)) == NULL)
    {
        DEBUG_F("Open Directory faile %s\n", dirname);
        return -1;
    }

    std::vector<std::string> data_split_str;
    while ((dirp = readdir(dp)) != NULL)
    {
        if (strlen(dirp->d_name) == 10) 
        {
            data_split_str.push_back(dirp->d_name);
            DEBUG_F("dirp->d_name:%s", dirp->d_name);
        }
    }
    closedir(dp);

     
    std::vector<std::vector<int>> all;
    for (int i = 0; i < data_split_str.size(); ++i)
    {
        std::vector<int> data_split_num;
        split_number(data_split_str[i], "_", data_split_num);
        DEBUG_F("data_split_num.size[%d]", data_split_num.size());
        if (data_split_num.size() == 3) 
        {
            all.push_back(data_split_num);
        }
    }

     
    std::vector<Data> v_data;
    for (int i = 0; i < all.size(); i++)
    {
        Data temp(all[i][0], all[i][1], all[i][2]);
        v_data.push_back(temp);
    }

     
    sort(v_data.begin(), v_data.end(), comparer);

    char logdirname[64] = {'0'};
    char rm_cmd[64] = {'0'};
    if (v_data.size() > logdir_number)
    {
        int logclear_number = v_data.size() - logdir_number; 
        for (int i = 0; i < logclear_number; ++i)
        {
            DEBUG_F("logclear_number:%d", logclear_number);
            rs_snprintf_s(logdirname, sizeof(logdirname), sizeof(logdirname)-1, "%d_%02d_%02d", v_data[i].year, v_data[i].month, v_data[i].day);
            DEBUG_F("logdirname:%s", logdirname);
            rs_snprintf_s(rm_cmd, sizeof(rm_cmd), sizeof(rm_cmd)-1, "rm %s/ipc_log/%s -fr", SD_mountpath.c_str(), logdirname);
            DEBUG_F("rm_cmd:%s", rm_cmd);
            system(rm_cmd); 
        }
    }
    return 0;
}