#pragma once

#include "TrustedKeys.h"

class QSettings;

namespace fourclip {

// Chaves públicas da loja em que o 4clip confia: as embutidas no 4clip (nenhuma ainda: a loja não
// tem chave publicada) e as extras da configuração, "plugins/trustedKeys" = ["<keyId>:<base64>"],
// para uma loja de testes ou de desenvolvimento. Entrada inválida é ignorada com aviso no log.
namespace TrustedPluginKeys {

inline const QString SettingsKey = QStringLiteral("plugins/trustedKeys");

plugin::packages::TrustedKeys load(const QSettings &settings);
// Texto de uma entrada da configuração ("<keyId>:<base64>").
QString entry(const QString &keyId, const QByteArray &publicKeyBase64);

} // namespace TrustedPluginKeys

} // namespace fourclip
