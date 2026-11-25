#pragma once

#include "StoreTypes.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <QPointer>

#include <chrono>



namespace fourclip::store {

// Uma resposta da loja em andamento. Segue redirecionamentos só para endereços permitidos
// (StoreEndpoints::isAllowed, e nunca de https para http) e guarda o motivo legível de uma
// falha, seja da rede, do HTTP ou de quem a recusou com fail(). Destruir aborta o pedido sem
// emitir finished().
class StoreReply : public QObject
{
    Q_OBJECT

public:
    // Pedido com tempo limite de inatividade e política de redirecionamento da loja.
    static QNetworkRequest request(const QUrl &url, std::chrono::milliseconds transferTimeout);

    explicit StoreReply(QNetworkReply *reply, QObject *parent = nullptr); // assume o reply
    ~StoreReply() override;

    QNetworkReply &reply() const { return *m_reply; }
    // Aborta e registra `reason` como o motivo da falha.
    void fail(const QString &reason);
    // Vazio enquanto não terminou ou se terminou bem.
    QString failure() const { return m_failure; }

signals:
    void finished();

private:
    void checkRedirect(const QUrl &target);
    void finish();

    QPointer<QNetworkReply> m_reply;
    QString m_failure;
    bool m_finished = false;
};

} // namespace fourclip::store
