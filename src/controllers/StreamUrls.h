#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Ajudas do formulário de input Stream (QML `StreamUrls`): editar o endereço do SRT sem perder
// os parâmetros dele, os limites dos controles e os endereços deste computador na rede local
// (para quem envia e para "Escutar em", no modo listener). As regras de endereço moram no
// domínio (StreamUrl, SrtAddress, StreamSource) e em LocalNetworks; aqui só a ponte com o QML.
class StreamUrls : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int minLatencyMs READ minLatencyMs CONSTANT)
    Q_PROPERTY(int maxLatencyMs READ maxLatencyMs CONSTANT)
    Q_PROPERTY(int defaultLatencyMs READ defaultLatencyMs CONSTANT)
    Q_PROPERTY(QVariantList retryChoices READ retryChoices CONSTANT)
    Q_PROPERTY(int defaultRetrySec READ defaultRetrySec CONSTANT)

public:
    using QObject::QObject;

    int minLatencyMs() const;
    int maxLatencyMs() const;
    int defaultLatencyMs() const;
    QVariantList retryChoices() const;
    int defaultRetrySec() const;

    Q_INVOKABLE QString protocolName(const QString &url) const;
    Q_INVOKABLE int portOf(const QString &url) const;
    Q_INVOKABLE QString hostOf(const QString &url) const;
    Q_INVOKABLE QString listenerUrl(int port) const;
    // Edição do endereço SRT pelos campos (SrtAddress): parâmetros como streamid continuam.
    Q_INVOKABLE QString withHost(const QString &url, const QString &hostText) const;
    Q_INVOKABLE QString withPort(const QString &url, int port) const;
    Q_INVOKABLE QString forMode(const QString &url, const QString &mode) const;
    Q_INVOKABLE QString streamIdOf(const QString &url) const;
    Q_INVOKABLE QString withStreamId(const QString &url, const QString &streamId) const;
    // Endereço colado na aba de URL: as configurações com o endereço e, num srt://, o modo certo.
    Q_INVOKABLE QVariantMap withPastedUrl(const QVariantMap &settings, const QString &url) const;
    // O que digitar no OBS de quem envia: "srt://<este computador>:<porta>?mode=caller&latency=…",
    // com os parâmetros do endereço em que o 4clip escuta (streamid).
    Q_INVOKABLE QString senderUrl(const QString &host, const QString &listenerUrl, int latencyMs) const;
    // "Escutar em" do listener (SrtAddress): vazio = todas as interfaces.
    Q_INVOKABLE QString listenHostOf(const QString &url) const;
    Q_INVOKABLE QString withListenHost(const QString &url, const QString &host) const;
    // Opções de "Escutar em" para o endereço `url` (LocalNetworks::listenChoices).
    Q_INVOKABLE QVariantList listenChoices(const QString &url) const;
    // Os endereços para quem envia, conforme o "Escutar em" de `url` (LocalNetworks::forListenHost).
    Q_INVOKABLE QVariantList senderAddresses(const QString &url) const;
};

} // namespace fourclip
