#pragma once

#include <QObject>
#include <QPointer>
#include <QString>

class QLocalSocket;
class QRemoteObjectDynamicReplica;
class QRemoteObjectNode;

namespace fourclip {

// O lado do 4clip do canal de controladores de um plugin (segunda conexão, BridgeProtocol.h):
// um nó cliente do Qt Remote Objects. O controlador que o processo publica chega como réplica
// dinâmica (propriedades, sinais e métodos; o QML do pacote usa como `controller`). O socket e
// o pedido do HostBridge chegam em qualquer ordem; a réplica sai uma vez, já inicializada.
class ControllerLink : public QObject
{
    Q_OBJECT

public:
    explicit ControllerLink(QObject *parent = nullptr);

    // Socket já autenticado pelo PluginChannel; passa a ser deste objeto.
    void connectSocket(QLocalSocket *socket);
    // Pede a réplica do objeto `name`. Repetido: ignorado (um controlador por plugin).
    void acquire(const QString &name);
    QObject *controller() const;

signals:
    // A réplica recebeu o estado inicial. Ela vive enquanto este objeto (a sessão) viver.
    void ready(QObject *controller);

private:
    void acquireWhenConnected();

    QRemoteObjectNode *m_node = nullptr;
    QPointer<QLocalSocket> m_socket;
    QString m_name;
    QRemoteObjectDynamicReplica *m_replica = nullptr;
};

} // namespace fourclip
