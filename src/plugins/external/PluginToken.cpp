#include "PluginToken.h"

#include "BridgeProtocol.h"

#include <QRandomGenerator>

#include <array>

namespace fourclip::PluginToken {

QByteArray generate()
{
    std::array<quint32, plugin::bridge::TokenBytes / sizeof(quint32)> words{};
    QRandomGenerator::system()->fillRange(words.data(), words.size());
    const QByteArray raw(reinterpret_cast<const char *>(words.data()), plugin::bridge::TokenBytes);
    return raw.toHex();
}

bool matches(const QByteArray &expected, const QByteArray &received)
{
    if (expected.isEmpty() || expected.size() != received.size())
        return false;
    unsigned char difference = 0;
    for (qsizetype i = 0; i < expected.size(); ++i)
        difference |= static_cast<unsigned char>(expected.at(i) ^ received.at(i));
    return difference == 0;
}

} // namespace fourclip::PluginToken
