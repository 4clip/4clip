#pragma once

#include "NetworkTransport.h"

#include <QString>
#include <QUrl>

namespace fourclip::plugincommon {

// Servidor do Meu Hinário, que atende os plugins Meu Hinário e Bíblia. `environmentVariable`
// (ex.: "FOURCLIP_MEUHINARIO_URL") troca a raiz nos testes e no desenvolvimento.
inline NetworkTransport::Options meuHinarioServer(const char *environmentVariable, const QString &product)
{
    const QString base = qEnvironmentVariable(environmentVariable);
    NetworkTransport::Options options;
    options.baseUrl = QUrl(base.isEmpty() ? QStringLiteral("https://meuhinario.com.br") : base);
    options.product = product;
    return options;
}

} // namespace fourclip::plugincommon
