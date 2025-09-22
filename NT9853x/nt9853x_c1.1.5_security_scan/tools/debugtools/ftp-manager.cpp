#if !defined(_SDK_SC335X_16M_)
#include <curl/curl.h>
#include "rs_securec.h"
#include "ftp-manager.h"
#include "logmanage.h"

/*****************util api******************/
int get_file_size(FILE *file)
{
    int size = 0;
    fseek(file, 0L, SEEK_END);
    size = ftell(file);
    fseek(file, 0L, SEEK_SET);
    return size;
}

/******************curl api****************/
CURL *curl_init()
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
    CURL *curl = curl_easy_init();
    if (NULL == curl)
    {
        DEBUG_F("Init curl failed.\n");
        exit(1);
    }
    return curl;
}

void curl_set_upload_opt(CURL *curl, std::string url, std::string user_key, FILE *file)
{
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USERPWD, user_key.c_str());
    curl_easy_setopt(curl, CURLOPT_READDATA, file);
    curl_easy_setopt(curl, CURLOPT_UPLOAD, 1);
    curl_easy_setopt(curl, CURLOPT_INFILESIZE, get_file_size(file));
    
    curl_easy_setopt(curl, CURLOPT_FTP_CREATE_MISSING_DIRS, 1);
    curl_easy_setopt(curl, CURLOPT_VERBOSE, 1);
}

void curl_exit(CURL *curl)
{
    curl_easy_cleanup(curl);
    curl_global_cleanup();
}

CURLcode curl_perform(CURL *curl)
{
    CURLcode ret = curl_easy_perform(curl);
    if (ret != 0)
    {
        DEBUG_F("Perform curl failed.\n");
        // curl_exit(curl);
        // exit(1);
    }
    return ret;
}

/****************ftp upload & download api******************/
FTP_STATE ftp_upload(const FTP_OPT ftp_option)
{
    FTP_STATE state;
    CURL *curl;
    char ftpupload_path[64];
    rs_sprintf_s(ftpupload_path, sizeof(ftpupload_path), "/tmp/%s", ftp_option.file.c_str());
    DEBUG_F("ftp_upload ftpupload_path:[%s]\n", ftpupload_path);
    FILE *fp = fopen(ftpupload_path, "r");
    if (NULL == fp)
    {
        DEBUG_F("Open file failed at %s:%d\n", __FILE__, __LINE__);
        perror("open fail errno ");
        return FTP_UPLOAD_FAILED;
    }

    curl = curl_init();
    curl_set_upload_opt(curl, ftp_option.url, ftp_option.user_key, fp);
    if (CURLE_OK == curl_perform(curl))
        state = FTP_UPLOAD_SUCCESS;
    else
        state = FTP_UPLOAD_FAILED;

    curl_exit(curl);
    fclose(fp);
    return state;
}

FTP_STATE ftp_start(std::string s_url, std::string s_user_key, std::string s_file)
{
    FTP_OPT ftp_opt;
    FTP_STATE ftp_status;
    ftp_opt.url = s_url;
    ftp_opt.user_key = s_user_key;
    ftp_opt.file = s_file;
    ftp_status = ftp_upload(ftp_opt);
    if (FTP_UPLOAD_SUCCESS == ftp_status)
        DEBUG_F("Upload success.\n");
    else
        DEBUG_F("Upload failed.\n");
    return ftp_status;
}
#endif
