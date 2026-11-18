#pragma once

#include <QFlags>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

namespace take {

// O que um token da API pode fazer (Configurações › API e WebSocket › Permissões por token).
// As colunas da tabela, nesta ordem. Os valores ficam gravados (QSettings) pelas chaves de
// apiPermissionKey(); permissão nova entra no fim, com chave nova.
enum class ApiPermission {
    Read = 0x1,      // "Leitura": state e eventos
    Inputs = 0x2,    // "Inputs": preview, program, transições, overlays, FTB, itens de Lista/Slides
    Broadcast = 0x4, // "Transmissão": gravar, transmitir, MultiCorder, replay
    Audio = 0x8,     // "Áudio": volume e mudo (nenhuma função ainda; a coluna já vale para o token)
};
Q_DECLARE_FLAGS(ApiPermissions, ApiPermission)
Q_DECLARE_OPERATORS_FOR_FLAGS(ApiPermissions)

// Todas, na ordem das colunas.
const QList<ApiPermission> &apiPermissionList();
// O token principal e quem precisa de tudo.
ApiPermissions allApiPermissions();
// Modelo "App mobile" (mockup): tudo menos Transmissão. Vale para os tokens criados pelo
// pareamento do app Take Remoto.
ApiPermissions mobileAppPermissions();

// "read", "inputs", "broadcast", "audio": nas mensagens da API, no QSettings e no QML.
QString apiPermissionKey(ApiPermission permission);
std::optional<ApiPermission> apiPermissionFromKey(const QString &key);
QStringList apiPermissionKeys(ApiPermissions permissions);
// Chaves desconhecidas são ignoradas.
ApiPermissions apiPermissionsFromKeys(const QStringList &keys);

} // namespace take
