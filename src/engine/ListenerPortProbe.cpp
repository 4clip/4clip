#include "ListenerPortProbe.h"

#include <QHostAddress>
#include <QUdpSocket>

namespace take::ListenerPortProbe {

namespace {

constexpr int MaxPort = 65535;

} // namespace

bool inUse(int port)
{
    if (port <= 0 || port > MaxPort)
        return false;
    QUdpSocket socket;
    if (socket.bind(QHostAddress::AnyIPv4, quint16(port), QAbstractSocket::DontShareAddress))
        return false; // o socket fecha ao sair: a porta fica livre para a fonte
    return socket.error() == QAbstractSocket::AddressInUseError;
}

} // namespace take::ListenerPortProbe
