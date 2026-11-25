#pragma once

#include "RtmpProbe.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

class StreamingController;

// "Testar conexão" de cada destino de transmissão (App.streamTest): conecta ao servidor do
// destino sem ir ao ar (RtmpProbe: só o aperto de mão do RTMP, sem a chave) e guarda o
// resultado para o cartão. Regras:
//  - um teste por destino de cada vez; pedir de novo durante o teste não faz nada;
//  - destinos diferentes testam ao mesmo tempo;
//  - mudar o servidor (ou o serviço) do destino apaga o resultado, que já não vale;
//  - destino apagado: o teste dele para e o resultado some.
class StreamConnectionTest : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    // id do destino -> {state: "testing" | "ok" | "failed", message}. Destino sem teste não aparece.
    Q_PROPERTY(QVariantMap results READ results NOTIFY resultsChanged)

public:
    explicit StreamConnectionTest(const StreamingController *streaming, int timeoutMs = RtmpProbe::DefaultTimeoutMs,
                                  QObject *parent = nullptr);

    QVariantMap results() const;
    bool testing(const QString &destinationId) const;

    Q_INVOKABLE void test(const QString &destinationId);
    // O idioma mudou: as mensagens são traduzidas na leitura.
    void retranslate() { emit resultsChanged(); }

signals:
    void resultsChanged();

private:
    struct Entry
    {
        QPointer<RtmpProbe> probe; // não nulo enquanto testa
        QString server;            // o servidor testado (mudou: o resultado cai)
        RtmpProbe::Result result;
    };

    // Servidor de fato usado pelo destino; nulo se o destino não existe.
    std::optional<QString> serverOf(const QString &destinationId) const;
    void onFinished(const QString &destinationId, const RtmpProbe::Result &result);
    void onDestinationsChanged();
    QString message(const RtmpProbe::Result &result) const;

    const StreamingController *m_streaming = nullptr;
    int m_timeoutMs = RtmpProbe::DefaultTimeoutMs;
    QHash<QString, Entry> m_entries;
};

} // namespace fourclip
