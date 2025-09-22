#if !defined(_SDK_SC335X_16M_)

#ifndef _FTP_MANAGER_H_
#define _FTP_MANAGER_H_

#include <string>

/*FTP OPERATION CODE*/
typedef enum FTP_STATE
{
    FTP_UPLOAD_SUCCESS,
    FTP_UPLOAD_FAILED,
    FTP_DOWNLOAD_SUCCESS,
    FTP_DOWNLOAD_FAILED
} FTP_STATE;

/*FTP OPERATIONS OPTIONS*/
typedef struct FTP_OPT
{
    std::string url;      /*url of ftp*/
    std::string user_key; /*username:password*/
    std::string file;     /*filepath*/
} FTP_OPT;

/*upload file to ftp server*/
FTP_STATE ftp_upload(const FTP_OPT ftp_option);

FTP_STATE ftp_start(std::string s_url, std::string s_user_key, std::string s_file);

#endif
#endif