#pragma once

#include <QFile>
#include <QString>
#include <QtGlobal>

namespace fourclip {

// Arquivo WAV PCM 24 bits estéreo (o ISO de um input só de áudio no MultiCorder). Recebe
// quadros float intercalados (L R), corta em [-1, 1] e grava 3 bytes little-endian por amostra.
// O cabeçalho é reescrito por updateHeader (chame de tempos em tempos): o arquivo toca até
// onde foi gravado mesmo se o Mac travar antes do close, como o MP4 fragmentado.
//
// O tamanho dos dados no RIFF tem 32 bits: passando de `maxDataBytes` (cerca de 4 GB, umas
// 4 horas a 48 kHz) o append grava o que cabe e falha; o arquivo continua válido até ali.
class WavWriter
{
public:
    static constexpr int BitsPerSample = 24;
    static constexpr int Channels = 2;
    static constexpr int BytesPerFrame = Channels * BitsPerSample / 8;
    static constexpr int HeaderBytes = 44;
    static constexpr quint64 MaxDataBytes = 0xFFFFFFFFULL - (HeaderBytes - 8);

    // `maxDataBytes`: limite dos dados (os testes usam um pequeno).
    explicit WavWriter(quint64 maxDataBytes = MaxDataBytes);
    ~WavWriter();
    WavWriter(const WavWriter &) = delete;
    WavWriter &operator=(const WavWriter &) = delete;

    // Cria (ou trunca) o arquivo e grava o cabeçalho com dados vazios.
    bool open(const QString &path, int sampleRate);
    // `frames` quadros intercalados (2 floats cada).
    bool append(const float *interleaved, int frames);
    bool appendSilence(quint64 frames);
    // Reescreve os tamanhos do cabeçalho com o que já foi gravado e volta ao fim.
    bool updateHeader();
    // Atualiza o cabeçalho e fecha. Sem efeito se não está aberto.
    void close();

    bool isOpen() const { return m_file.isOpen(); }
    quint64 framesWritten() const { return m_dataBytes / BytesPerFrame; }
    quint64 dataBytes() const { return m_dataBytes; }
    // Motivo da última falha, para o aviso do MultiCorder.
    QString error() const { return m_error; }

private:
    bool writeHeader(int sampleRate);
    bool writeData(const QByteArray &bytes);
    bool fail(const QString &reason);
    // Quantos dos `frames` ainda cabem no limite.
    quint64 framesThatFit(quint64 frames) const;

    QFile m_file;
    const quint64 m_maxDataBytes;
    quint64 m_dataBytes = 0;
    QString m_error;
};

} // namespace fourclip
