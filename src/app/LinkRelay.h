#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

class QLocalServer;
class QLocalSocket;

namespace airo {

// Um link `airo://` por processo: no Windows e no Linux o sistema abre o link iniciando outro
// Airo com o link como argumento. Esse segundo processo entrega o link ao Airo que já está
// aberto (send) e sai; o primeiro escuta (listen) e avisa por `received`. O canal é um socket
// local deste usuário; o que chega por ele é tratado como vindo de fora (tamanho limitado, só
// `airo:`) e ainda passa pela validação do PresetLinkController.
class LinkRelay : public QObject
{
    Q_OBJECT

public:
    static constexpr int MaxMessageBytes = 2048;
    static constexpr int SendTimeoutMs = 1000;

    explicit LinkRelay(QString serverName, QObject *parent = nullptr);

    // Nome do canal desta instalação. Um Airo com AIRO_SETTINGS próprio tem canal próprio.
    static QString defaultServerName();
    // O primeiro argumento que é um link `airo:`; inválido se não há.
    static QUrl linkIn(const QStringList &arguments);
    // true se um Airo aberto recebeu o link. Link inválido ou ninguém escutando: false.
    static bool send(const QString &serverName, const QUrl &link);

    // false se outro Airo já escuta neste canal (ele continua recebendo os links).
    bool listen();

signals:
    void received(const QUrl &link);

private:
    void accept();
    void read(QLocalSocket *socket);
    static bool isAiroLink(const QUrl &link);
    static bool someoneListens(const QString &serverName);

    QString m_serverName;
    QLocalServer *m_server = nullptr;
};

} // namespace airo
