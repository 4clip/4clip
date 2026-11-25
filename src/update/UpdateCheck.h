#pragma once

#include "UpdateConfig.h"
#include "UpdateRelease.h"

#include <QObject>
#include <QPointer>

namespace fourclip {

class UpdateNetwork;
class UpdateTransfer;

// Uma procura: baixa o 4clip-update.json e o .sig, confere a assinatura com as chaves embutidas e
// só então lê o feed. Leve (poucos KB): pode rodar com algo no ar.
class UpdateCheck : public QObject
{
    Q_OBJECT

public:
    enum class Outcome {
        Found,       // versão mais nova que a deste 4clip, com pacote para este sistema
        NoUpdate,    // a mesma ou mais velha, ou sem pacote para este sistema
        Offline,     // sem internet, servidor fora, arquivo que não existe
        BadFeed,     // assinado, mas ilegível: erro de quem publicou
        BadSignature // assinatura ausente, de chave desconhecida ou que não confere
    };
    Q_ENUM(Outcome)

    UpdateCheck(UpdateNetwork &network, const UpdateConfig &config, QObject *parent = nullptr);

    void start();
    // Válido depois de finished(Found).
    UpdateRelease release() const { return m_release; }

signals:
    void finished(fourclip::UpdateCheck::Outcome outcome);

private:
    void collect();
    Outcome evaluate();
    Outcome evaluateFeed(const QByteArray &feed);

    UpdateNetwork &m_network;
    UpdateConfig m_config;
    QPointer<UpdateTransfer> m_feed;
    QPointer<UpdateTransfer> m_signature;
    int m_pending = 0;
    UpdateRelease m_release;
};

} // namespace fourclip
