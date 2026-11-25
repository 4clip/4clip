#pragma once

#include "UpdateNetwork.h"

#include <QCryptographicHash>
#include <QPointer>

#include <memory>

class QFile;
class QNetworkReply;

namespace fourclip {

// Um pedido do QtUpdateNetwork. Sem arquivo, guarda o corpo na memória; com arquivo, grava e
// calcula o SHA-256 enquanto chega. Passou de maxBytes, para e falha.
class QtUpdateTransfer : public UpdateTransfer
{
    Q_OBJECT

public:
    QtUpdateTransfer(QNetworkReply *reply, std::unique_ptr<QFile> file, qint64 maxBytes, QObject *parent);
    ~QtUpdateTransfer() override;

    void abort() override;
    bool failed() const override { return !m_error.isEmpty(); }
    QString errorText() const override { return m_error; }
    qint64 received() const override { return m_received; }
    QByteArray data() const override { return m_data; }
    QByteArray sha256() const override { return m_hash.result(); }

private:
    void receive();
    void complete();
    void fail(const QString &error);
    void finish();

    QPointer<QNetworkReply> m_reply;
    std::unique_ptr<QFile> m_file;
    qint64 m_maxBytes = 0;
    qint64 m_received = 0;
    QByteArray m_data;
    QCryptographicHash m_hash {QCryptographicHash::Sha256};
    QString m_error;
    bool m_done = false;
};

} // namespace fourclip
