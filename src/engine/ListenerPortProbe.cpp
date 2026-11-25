#include "ListenerPortProbe.h"

#include <QHostAddress>
#include <QUdpSocket>

namespace fourclip::ListenerPortProbe {

namespace {

constexpr int MaxPort = 65535;

// Endereço a testar; nulo para um nome que só o libsrt resolve.
QHostAddress addressOf(const QString &host)
{
    if (host.isEmpty())
        return QHostAddress(QHostAddress::AnyIPv4);
    if (host.compare(QLatin1String("localhost"), Qt::CaseInsensitive) == 0)
        return QHostAddress(QHostAddress::LocalHost);
    return QHostAddress(host);
}

} // namespace

State check(const QString &host, int port)
{
    if (port <= 0 || port > MaxPort)
        return State::Free;
    const QHostAddress address = addressOf(host);
    if (address.isNull())
        return State::Free; // nome (estudio.local): o libsrt decide
    QUdpSocket socket;
    if (socket.bind(address, quint16(port), QAbstractSocket::DontShareAddress))
        return State::Free; // o socket fecha ao sair: a porta fica livre para a fonte
    switch (socket.error()) {
    case QAbstractSocket::AddressInUseError: return State::InUse;
    case QAbstractSocket::SocketAddressNotAvailableError: return State::AddressMissing;
    default: return State::Free;
    }
}

bool inUse(int port)
{
    return check({}, port) == State::InUse;
}

InputSignal::Value signalOf(State state)
{
    switch (state) {
    case State::Free: return InputSignal::None;
    case State::InUse: return InputSignal::PortInUse;
    case State::AddressMissing: return InputSignal::AddressMissing;
    }
    return InputSignal::None;
}

} // namespace fourclip::ListenerPortProbe
