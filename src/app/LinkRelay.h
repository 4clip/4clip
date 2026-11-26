#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

class QLocalServer;
class QLocalSocket;

namespace fourclip {

// Um link `fourclip://` por processo: no Windows e no Linux o sistema abre o link iniciando outro
// 4clip com o link como argumento. Esse segundo processo entrega o link ao 4clip que já está
// aberto (send) e sai; o primeiro escuta (listen) e avisa por `received`. O canal é um socket
// local deste usuário; o que chega por ele é tratado como vindo de fora (tamanho limitado, só
// `fourclip:`) e ainda passa pela validação do SignInLink ou do PresetLinkController.
class LinkRelay : public QObject
{
    Q_OBJECT

public:
    static constexpr int MaxMessageBytes = 2048;
    static constexpr int SendTimeoutMs = 1000;

    explicit LinkRelay(QString serverName, QObject *parent = nullptr);

    // Nome do canal desta instalação. Um 4clip com FOURCLIP_SETTINGS próprio tem canal próprio.
    static QString defaultServerName();
    // O primeiro argumento que é um link `fourclip:`; inválido se não há.
    static QUrl linkIn(const QStringList &arguments);
    // true se um 4clip aberto recebeu o link. Link inválido ou ninguém escutando: false.
    static bool send(const QString &serverName, const QUrl &link);

    // false se outro 4clip já escuta neste canal (ele continua recebendo os links).
    bool listen();

signals:
    void received(const QUrl &link);

private:
    void accept();
    void read(QLocalSocket *socket);
    static bool isFourclipLink(const QUrl &link);
    static bool someoneListens(const QString &serverName);

    QString m_serverName;
    QLocalServer *m_server = nullptr;
};

} // namespace fourclip
