#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

#include "localsocketserver.h"
#include "timerpool.h"
#include "rs_securec.h"


LocalSocketServer::LocalSocketServer(const char *path,
                                     const std::function<void(const SVector &)> &cb)
    : AbstractLocalSocket(path, cb)
{
    unlink(path);

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_LOCAL;
    rs_strncpy_s(addr.sun_path, sizeof(addr.sun_path), path, sizeof(addr.sun_path) - 1);

    mListenSock = socket(AF_LOCAL, SOCK_STREAM, 0);
    bind(mListenSock, (const sockaddr *)&addr, sizeof(addr));
    listen(mListenSock, 512);

    start();
}

LocalSocketServer::~LocalSocketServer()
{
    shutdown(mListenSock, SHUT_RDWR);
    close(mListenSock);
    mListenSock = -1;
}

int LocalSocketServer::createConnection()
{
    socklen_t clen;
    sockaddr_un cAddr;

    int sfd = -1;
	clen = sizeof(cAddr);
    while ((sfd = accept(mListenSock, (sockaddr *) &cAddr, &clen)) < 0) {
        if (errno == EINTR)
            continue;

        break;
    }

    return sfd;
}
