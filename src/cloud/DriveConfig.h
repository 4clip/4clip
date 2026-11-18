#pragma once

#include <QCoreApplication>
#include <QString>
#include <QVariantMap>

namespace take {

// Destino Google Drive deste computador: a pasta escolhida pelo operador (id e nome para a
// tela). A conta fica no DriveAuth; o token, no SecretStore.
struct DriveConfig
{
    Q_DECLARE_TR_FUNCTIONS(DriveConfig)

public:
    QString folderId;
    QString folderName;

    bool operator==(const DriveConfig &) const = default;

    // O que falta para enviar (texto para a tela); vazio quando está completo.
    QString problem() const;

    // Chaves: folderId, folderName.
    QVariantMap toMap() const;
    static DriveConfig fromMap(const QVariantMap &map);
};

} // namespace take
