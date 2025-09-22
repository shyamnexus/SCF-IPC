#ifndef LOCALSOCKETSERVER_H
#define LOCALSOCKETSERVER_H

#include "abstractlocalsocket.h"


class LocalSocketServer : public AbstractLocalSocket
{
public:
    LocalSocketServer(const char *path, const std::function<void(const SVector &)> &cb);
    ~LocalSocketServer();

private:
    int createConnection();

    int mListenSock;
};

#endif // LOCALSOCKETSERVER_H
