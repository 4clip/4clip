#pragma once

#include <QByteArray>
#include <QIODevice>

namespace fourclip {

class BandwidthLimiter;
class CloudClock;

// Corpo de um pedido que sai no ritmo do limite de banda. O QNetworkAccessManager lê daqui aos
// poucos; cada bloco pequeno espera a vez no BandwidthLimiter (agendado no CloudClock, sem
// bloquear) e, enquanto espera, a leitura devolve 0 e o Qt aguarda o readyRead. Assim o limite
// vale no fio: um pedaço de 8 MiB não sai de uma vez na velocidade toda do link.
// Acesso aleatório (o Qt pode voltar ao começo para reenviar o pedido).
class PacedBody : public QIODevice
{
    Q_OBJECT

public:
    static constexpr qint64 BlockBytes = 16 * 1024;

    PacedBody(QByteArray data, BandwidthLimiter *limiter, CloudClock *clock, QObject *parent = nullptr);

    bool isSequential() const override { return false; }
    qint64 size() const override { return m_data.size(); }
    bool atEnd() const override;

protected:
    qint64 readData(char *data, qint64 maxSize) override;
    qint64 writeData(const char *, qint64) override { return -1; }

private:
    void releaseNextBlock();

    QByteArray m_data;
    BandwidthLimiter *m_limiter = nullptr;
    CloudClock *m_clock = nullptr;
    qint64 m_released = 0; // bytes já liberados pelo limite, do começo
    bool m_waiting = false;
};

} // namespace fourclip
