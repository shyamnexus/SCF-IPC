#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

#include "localsocketclient.h"
#include "timerpool.h"


LocalSocketClient::LocalSocketClient(const char *path,
                                     const std::function<void(const SVector &)> &cb)
    : AbstractLocalSocket(path, cb)
{
    start();
}

int LocalSocketClient::createConnection()
{
    int sfd = socket(AF_LOCAL, SOCK_STREAM, 0);
    if (sfd < 0)
        return -1;

    sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));

    addr.sun_family = AF_LOCAL;
    rs_strncpy_s(addr.sun_path, sizeof(addr.sun_path), filePath().c_str(), sizeof(addr.sun_path));

    if (connect(sfd, (sockaddr *)&addr, sizeof(addr)) < 0) {
        close(sfd);
        return -1;
    }

    return sfd;
}
