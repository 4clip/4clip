#pragma once

#include "UpdateRelease.h"

#include <QObject>
#include <QPointer>
#include <QString>

namespace fourclip {

class UpdateNetwork;
class UpdateTransfer;

// Baixa o pacote de uma versão para a pasta de downloads (<nome>.part) e só o entrega com o nome
// final se o tamanho e o SHA-256 conferem com o feed assinado. Em qualquer falha, ou ao
// cancelar, o arquivo parcial é apagado.
class UpdateDownload : public QObject
{
    Q_OBJECT

public:
    enum class Outcome { Ready, Offline, Corrupt };
    Q_ENUM(Outcome)

    UpdateDownload(UpdateNetwork &network, const UpdatePackage &package, const QString &folder,
                   QObject *parent = nullptr);
    ~UpdateDownload() override;

    void start();
    void cancel();
    // O pacote conferido, depois de finished(Ready).
    QString filePath() const;
    qint64 received() const;

    // Apaga o que sobrou de downloads antigos (ao abrir o 4clip).
    static void clearFolder(const QString &folder);

signals:
    void progress(qint64 received, qint64 total);
    void finished(fourclip::UpdateDownload::Outcome outcome);

private:
    QString partPath() const;
    void complete();
    bool matchesFeed() const;
    void discard();

    UpdateNetwork &m_network;
    UpdatePackage m_package;
    QString m_folder;
    QPointer<UpdateTransfer> m_transfer;
};

} // namespace fourclip
