#pragma once

#include "commontype.h"
#include <boost/asio/steady_timer.hpp>
#include <set>
#include <map>

#define USER_LOGIN_LIMIT_COUNTER 5
#define USER_LOCK_TIME (3*60)

struct VerifyInfo_t
{
    RS_S8 ErrorCount{};
    RS_S32 LockTime{};
};

enum VerifyInfo_TYPE_E
{
    VT_COUNT,
    VT_TIME
};

class NetLoginCounter
{
public:
    NetLoginCounter();
    ~NetLoginCounter() {}
    static NetLoginCounter *instance() {static NetLoginCounter s_obj; return &s_obj;};
    RS_S32 getLockValue(RS_S32 userId, const std::string &ip, VerifyInfo_TYPE_E type);
    void setLockValue(RS_S32 userId, const std::string &ip, VerifyInfo_TYPE_E type, RS_S32 value);
    void loginSuccess(RS_S32 userId, const std::string &ip);

private:
    void init();
    void on_timer();
    void insertInfo(RS_S32 userId, const std::string &ip);
    std::string popBack(RS_S32 userId);
    void eraseInfo(RS_S32 userId, const std::string &ip);
    void clearUpInfo(RS_S32 userId);

    boost::asio::steady_timer m_timer;

    typedef std::map<std::string, VerifyInfo_t> ipMap;
    std::map<RS_U8, ipMap> m_lockTimeMap;
};
