#pragma once

#include "ExternalPluginSpec.h"
#include "PluginHost.h"

#include <optional>

// O que o Take aceita de um processo de plugin, antes de repassar ao PluginHost. Tudo que vem
// do processo é tratado como não confiável: só o que foi declarado no pacote, com tamanho
// limitado, dentro da pasta do plugin.
namespace take::BridgeRules {

inline constexpr qsizetype MaxMapJsonBytes = 64 * 1024;
inline constexpr qsizetype MaxStatusLength = 200;
inline constexpr qsizetype MaxSecretKeyLength = 128;
inline constexpr qsizetype MaxSecretValueLength = 16 * 1024;
inline const QString SecretsPermission = QStringLiteral("secrets");

bool acceptsApi(int apiVersion);
// O mapa cabe no limite quando escrito como JSON.
bool fitsLimit(const QVariantMap &map);
// O arquivo existe e, resolvidos links e "..", fica dentro da pasta.
bool isInside(const QString &folder, const QString &file);
bool owns(const plugin::PluginHost &host, InputId input);
bool mayUseSecrets(const ExternalPluginSpec &spec);
bool isValidSecretKey(const QString &key);

// Tipo de input declarado no pacote; ações do cartão só as declaradas.
std::optional<plugin::InputType> inputType(const QVariantMap &map, const ExternalPluginSpec &spec);
std::optional<plugin::Action> action(const QVariantMap &map, const ExternalPluginSpec &spec);

} // namespace take::BridgeRules
