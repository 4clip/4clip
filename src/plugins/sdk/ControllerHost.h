#pragma once

#include "ChannelInvite.h"

#include <QLocalSocket>
#include <QPointer>
#include <QRemoteObjectHost>

namespace fourclip::plugin::sdk {

// O canal dos controladores no processo do plugin (BridgeProtocol.h, passo 5): na primeira
// publicação abre a segunda conexão com "<token> controllers" e publica o controlador como
// fonte dinâmica do Qt Remote Objects. No 4clip ele vira réplica, que o QML do pacote recebe como
// `controller`: propriedades com NOTIFY, sinais e métodos (Q_INVOKABLE/slots) atravessam. Use
// tipos simples (números, texto, QVariantList/QVariantMap); modelos de lista ainda não atravessam.
class ControllerHost
{
public:
    static constexpr int ConnectTimeoutMs = 5000;

    explicit ControllerHost(ChannelInvite invite);

    // false: o canal não abriu ou já há outro controlador (um por plugin).
    bool publish(QObject *controller);

private:
    bool open();

    ChannelInvite m_invite;
    QLocalSocket m_socket;
    QRemoteObjectHost m_host;
    QPointer<QObject> m_published;
};

} // namespace fourclip::plugin::sdk
