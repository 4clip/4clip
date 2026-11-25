#pragma once

#include "StoreTypes.h"

#include <QCryptographicHash>
#include <QObject>
#include <QPointer>
#include <QTemporaryFile>

#include <memory>

class QNetworkAccessManager;

namespace fourclip::store {

class StoreReply;

// Baixa um .4clipplugin para um arquivo temporário conferindo, enquanto chega, o tamanho
// declarado pela loja (nunca mais que isso) e o sha256. Só entrega o arquivo se os dois
// conferem; em qualquer falha o arquivo é apagado. A assinatura é conferida na instalação.
class PackageDownload : public QObject
{
    Q_OBJECT

public:
    PackageDownload(StoreRelease release, const QString &directory, QObject *parent = nullptr);
    ~PackageDownload() override;

    // `url` já resolvida e permitida. Pode emitir failed() antes de voltar.
    void start(QNetworkAccessManager &network, const QUrl &url);

signals:
    void progress(qint64 received, qint64 total);
    // O arquivo passa a ser de quem recebe: apague depois de instalar.
    void finished(const QString &filePath);
    void failed(const QString &reason);

private:
    bool isSuccessResponse() const;
    void checkDeclaredLength();
    void receive();
    QString consume(const QByteArray &chunk); // motivo da falha ou vazio
    static QString tooLarge();
    void complete();
    QString verify() const;

    StoreRelease m_release;
    // Ponteiro para fechar de verdade ao terminar: o close() do QTemporaryFile mantém o arquivo
    // aberto, e no Windows um arquivo aberto não pode ser apagado por quem o recebe.
    std::unique_ptr<QTemporaryFile> m_file;
    QCryptographicHash m_hash{QCryptographicHash::Sha256};
    qint64 m_received = 0;
    StoreReply *m_reply = nullptr;
};

} // namespace fourclip::store
