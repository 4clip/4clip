#pragma once

#include <QByteArray>
#include <QObject>
#include <QTcpServer>
#include <QUrl>

class QTcpSocket;

namespace exemplo {

// O servidor local do exemplo (permissão "localServer"): uma página HTML transparente com o
// número da contagem, em http://127.0.0.1:<porta que o 4clip reservou>/<segredo>/. O segredo muda
// a cada execução; a página busca o número em <segredo>/count a cada meio segundo. Só GET, uma
// resposta por conexão.
class CounterPage : public QObject
{
    Q_OBJECT

public:
    static constexpr qsizetype MaxRequestBytes = 8 * 1024;

    explicit CounterPage(QObject *parent = nullptr);

    // Abre em 127.0.0.1:`port`. false: sem porta (plugin sem "localServer") ou ocupada.
    bool listen(int port);
    // Endereço da página; vazio se o servidor não abriu.
    QUrl url() const;
    void setCount(int count) { m_count = count; }

private:
    void accept();
    void read(QTcpSocket *socket);
    QByteArray answerFor(const QByteArray &path) const;

    QTcpServer m_server;
    QByteArray m_secret;
    int m_count = 0;
};

} // namespace exemplo
