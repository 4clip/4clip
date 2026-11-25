#include "ChannelInvite.h"

#include "BridgeProtocol.h"

#include <QFile>

namespace fourclip::plugin::sdk {

std::optional<ChannelInvite> ChannelInvite::read(FILE *input)
{
    QFile file;
    if (!file.open(input, QIODevice::ReadOnly))
        return std::nullopt;
    const QByteArray serverName = file.readLine(bridge::MaxTokenLineBytes * 4).trimmed();
    const QByteArray token = file.readLine(bridge::MaxTokenLineBytes).trimmed();
    if (serverName.isEmpty() || token.isEmpty())
        return std::nullopt;
    return ChannelInvite{QString::fromUtf8(serverName), token};
}

} // namespace fourclip::plugin::sdk
