#pragma once

#include <QByteArray>
#include <QString>

#include <cstdio>
#include <optional>

namespace take::plugin::sdk {

// O que o Take escreve na entrada padrão do plugin ao iniciá-lo: nome do canal local e token.
struct ChannelInvite
{
    QString serverName;
    QByteArray token;

    // Lê as duas linhas (bloqueia até o Take escrevê-las). nullopt: entrada incompleta.
    static std::optional<ChannelInvite> read(FILE *input = stdin);
};

} // namespace take::plugin::sdk
