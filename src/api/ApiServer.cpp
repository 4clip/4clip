#include "ApiServer.h"

#include "Logging.h"

#include <QTcpServer>

namespace fourclip {

ListenOutcome listenOnAnyAddress(QTcpServer *server, int port)
{
    if (server->listen(QHostAddress::Any, quint16(port)))
        return {};
    qCWarning(lcApi) << "Não foi possível ouvir na porta" << port << server->errorString();
    if (server->serverError() == QAbstractSocket::AddressInUseError)
        return {ListenOutcome::Kind::PortInUse, {}};
    return {ListenOutcome::Kind::Failed, server->errorString()};
}

} // namespace fourclip
