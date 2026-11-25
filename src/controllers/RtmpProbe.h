#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QSslSocket>
#include <QTimer>
#include <QUrl>

namespace fourclip {

// Confere um servidor RTMP/RTMPS sem ir ao ar: conecta (TLS no rtmps://) e faz só o aperto de
// mão do RTMP (C0+C1 → S0+S1), sem comando nenhum: nada é publicado e a chave não vai. Se o
// servidor responde como RTMP, ele está lá e aceita conexões; a chave só é conferida ao
// transmitir. Uma sonda faz um teste por vez; o resultado chega por `finished`, uma vez.
class RtmpProbe : public QObject
{
    Q_OBJECT

public:
    static constexpr int DefaultTimeoutMs = 8000;
    static constexpr int HandshakeSize = 1536; // C1/S1 do RTMP
    static constexpr char RtmpVersion = 3;     // C0/S0
    static constexpr quint16 RtmpPort = 1935;
    static constexpr quint16 RtmpsPort = 443;

    enum class Outcome {
        Reachable,      // respondeu ao aperto de mão
        InvalidAddress, // não é rtmp:// nem rtmps:// com servidor
        HostNotFound,
        Refused,
        Unreachable, // sem rota, rede caiu, conexão fechada
        TlsFailed,
        NotRtmp, // algo respondeu, mas não como RTMP
        TimedOut,
    };

    struct Result
    {
        Outcome outcome = Outcome::Unreachable;
        int elapsedMs = 0; // do começo até a resposta do servidor (ou até a falha)
    };

    explicit RtmpProbe(int timeoutMs = DefaultTimeoutMs, QObject *parent = nullptr);

    void start(const QUrl &server);
    void abort();
    bool running() const { return m_running; }

signals:
    void finished(const fourclip::RtmpProbe::Result &result);

private:
    void sendHandshake();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError error);
    void onDisconnected();
    // A conexão caiu antes da resposta: depois do C0+C1, quem estava lá não fala RTMP.
    void closedEarly();
    void finish(Outcome outcome);

    QSslSocket m_socket;
    QTimer m_timeout;
    QElapsedTimer m_clock;
    QByteArray m_reply;
    bool m_running = false;
    bool m_secure = false;        // rtmps://: o aperto de mão do RTMP espera o TLS
    bool m_sentHandshake = false;
};

} // namespace fourclip
