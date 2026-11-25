#pragma once

#include <QByteArray>
#include <QString>

#include <cstdio>
#include <optional>

namespace fourclip::plugin::sdk {

// O que o 4clip escreve na entrada padrão do plugin ao iniciá-lo: nome do canal local e token.
struct ChannelInvite
{
    QString serverName;
    QByteArray token;

    // Lê as duas linhas (bloqueia até o 4clip escrevê-las). nullopt: entrada incompleta.
    static std::optional<ChannelInvite> read(FILE *input = stdin);
};

} // namespace fourclip::plugin::sdk
