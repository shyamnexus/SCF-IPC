#ifndef LOCALSOCKETCLIENT_H
#define LOCALSOCKETCLIENT_H

#include <functional>

#include "abstractlocalsocket.h"

class LocalSocketClient : public AbstractLocalSocket
{
public:
    LocalSocketClient(const char *path, const std::function<void(const SVector &)> &cb);
	~LocalSocketClient(){}

private:
    int createConnection();
};

#endif // LOCALSOCKETCLIENT_H
