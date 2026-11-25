#pragma once

#include "ExternalPluginSpec.h"
#include "PluginHost.h"

#include <optional>

namespace fourclip {
class PackageQml;
}

// O que o 4clip aceita de um processo de plugin, antes de repassar ao PluginHost. Tudo que vem
// do processo é tratado como não confiável: só o que foi declarado no pacote, com tamanho
// limitado, dentro da pasta do plugin.
namespace fourclip::BridgeRules {

inline constexpr qsizetype MaxMapJsonBytes = 64 * 1024;
inline constexpr qsizetype MaxStatusLength = 200;
inline constexpr qsizetype MaxSecretKeyLength = 128;
inline constexpr qsizetype MaxSecretValueLength = 16 * 1024;
inline constexpr qsizetype MaxWebPageUrlLength = 2048;
inline const QString SecretsPermission = QStringLiteral("secrets");
inline const QString LocalServerPermission = QStringLiteral("localServer");

bool acceptsApi(int apiVersion);
// O mapa cabe no limite quando escrito como JSON.
bool fitsLimit(const QVariantMap &map);
// O arquivo existe e, resolvidos links e "..", fica dentro da pasta.
bool isInside(const QString &folder, const QString &file);
bool owns(const plugin::PluginHost &host, InputId input);
bool mayUseSecrets(const ExternalPluginSpec &spec);
bool mayServeLocally(const ExternalPluginSpec &spec);
bool isValidSecretKey(const QString &key);

// Tipo de input declarado no pacote; ações do cartão só as declaradas; formulário e aba só QML
// do próprio pacote (PackageQml), senão ficam vazios.
std::optional<plugin::InputType> inputType(const QVariantMap &map, const ExternalPluginSpec &spec,
                                           const PackageQml &qml);
std::optional<plugin::Action> action(const QVariantMap &map, const ExternalPluginSpec &spec);

// Página do servidor local do próprio processo: url vazia (volta ao quadro) ou
// http://127.0.0.1:<porta>/… com a permissão "localServer" e exatamente a porta que o 4clip
// reservou para este processo (`localPort`, LocalServerPort). Nada de outra porta deste
// computador (a API do 4clip, o servidor de outro plugin), nada da internet.
std::optional<plugin::WebPage> webPage(const QVariantMap &map, const ExternalPluginSpec &spec, int localPort);

} // namespace fourclip::BridgeRules
