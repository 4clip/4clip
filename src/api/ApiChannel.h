#pragma once

#include "ApiServer.h"
#include "ApiSettings.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

class ApiClientModel;

// Um servidor da API como a tela o vê (Configurações › API e WebSocket): ligado ou não, porta,
// endereço para conectar e status ("Ligado · 2 conectados", "Porta 4455 em uso"). Os valores
// moram no ApiSettings do ApiController: mudar aqui pede a ele, que grava e manda o canal
// reiniciar. Porta ocupada vira status, nunca derruba o app.
class ApiChannel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App.api")

    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY settingsChanged)
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY settingsChanged)
    Q_PROPERTY(bool running READ running NOTIFY statusChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString address READ address NOTIFY addressChanged)
    Q_PROPERTY(int defaultPort READ defaultPort CONSTANT)

public:
    // O que distingue um canal do outro.
    struct Spec
    {
        ApiServer *server = nullptr;
        bool ApiSettings::*enabled = nullptr;
        int ApiSettings::*port = nullptr;
        int defaultPort = 0;
        QString addressFormat; // %1: IP, %2: porta ("ws://%1:%2")
        QString protocol;      // ApiClientInfo::protocol dos clientes contados; vazio: nenhum
    };

    struct Parts
    {
        Spec spec;
        const ApiSettings *config = nullptr; // do ApiController, que vive mais que o canal
        ApiClientModel *clients = nullptr;
        // false se o cofre não deixou ler o token: o servidor nem tenta abrir.
        std::function<bool()> ensureToken;
        // Aplica a mudança que a tela pediu (o ApiController grava e reinicia o que mudou).
        std::function<void(const ApiSettings &)> request;
    };

    explicit ApiChannel(Parts parts, QObject *parent = nullptr);

    bool enabled() const { return m_parts.config->*m_parts.spec.enabled; }
    void setEnabled(bool on);
    int port() const { return m_parts.config->*m_parts.spec.port; }
    // Fora da faixa ou na porta de outro servidor: ignorada.
    void setPort(int port);
    bool running() const { return m_running; }
    QString status() const { return m_status; }
    QString address() const;
    int defaultPort() const { return m_parts.spec.defaultPort; }

    // Fecha e, se ligado, abre de novo na porta configurada.
    void restart();
    // O IP deste computador mudou.
    void setHost(const QString &host);
    // O ApiController trocou as configurações: reinicia se o que é deste canal mudou.
    void settingsApplied(const ApiSettings &previous);
    // Ligado mas parado por porta em uso ou sem token: tenta de novo (a porta pode ter sido
    // solta por outro canal, ou o token pode ter sido criado).
    void retryIfBlocked();
    // Recalcula o status (clientes mudaram, idioma mudou); avisa só se mudou.
    void updateStatus();

signals:
    void settingsChanged();
    void statusChanged();
    void addressChanged();

private:
    QString statusText() const;
    QString runningText() const;

    Parts m_parts;
    ListenOutcome m_outcome;
    bool m_running = false;
    QString m_status;
    QString m_host;
};

} // namespace fourclip
