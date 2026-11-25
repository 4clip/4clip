#pragma once

#include "CloudMessage.h"

#include <QString>
#include <QVariantMap>

namespace fourclip {

// Destino Google Drive deste computador: a pasta escolhida pelo operador (id e nome para a
// tela). A conta fica no DriveAuth; o token, no SecretStore.
struct DriveConfig
{
    QString folderId;
    QString folderName;

    bool operator==(const DriveConfig &) const = default;

    // O que falta para enviar; vazio quando está completo.
    CloudMessage problem() const;

    // Chaves: folderId, folderName.
    QVariantMap toMap() const;
    static DriveConfig fromMap(const QVariantMap &map);
};

} // namespace fourclip
