#include "LocalServerPort.h"

#include <QHostAddress>
#include <QTcpServer>

namespace airo::LocalServerPort {

int reserve()
{
    QTcpServer server;
    if (!server.listen(QHostAddress::LocalHost, 0))
        return 0;
    return int(server.serverPort());
}

} // namespace airo::LocalServerPort
