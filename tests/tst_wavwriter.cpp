#include "AudioTimeline.h"
#include "TimedWavFile.h"
#include "WavWriter.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <array>
#include <vector>

using namespace fourclip;

// O WAV do MultiCorder (input só de áudio): cabeçalho PCM 24 bits estéreo, amostras em 3 bytes
// little-endian, cabeçalho válido antes do close, limite do RIFF e o relógio que completa com
// silêncio o tempo em que a fonte não tocou.
class TestWavWriter : public QObject
{
    Q_OBJECT

private:
    static constexpr int Rate = 48000;
    QTemporaryDir dir;

    static quint32 le32(const QByteArray &bytes, int offset)
    {
        quint32 value = 0;
        for (int i = 3; i >= 0; --i)
            value = (value << 8) | quint8(bytes.at(offset + i));
        return value;
    }

    static quint16 le16(const QByteArray &bytes, int offset)
    {
        return quint16(quint8(bytes.at(offset)) | (quint8(bytes.at(offset + 1)) << 8));
    }

    static QByteArray contents(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    QString path(const char *name) const { return dir.filePath(QString::fromLatin1(name)); }

    // Quadro `frame` do arquivo é silêncio (as 6 bytes zeradas)?
    static bool silentFrame(const QByteArray &bytes, quint64 frame)
    {
        const QByteArray sample = bytes.mid(qsizetype(WavWriter::HeaderBytes + frame * WavWriter::BytesPerFrame),
                                            WavWriter::BytesPerFrame);
        return sample == QByteArray(WavWriter::BytesPerFrame, '\0');
    }

    static constexpr quint64 NanosecondsPerMillisecond = 1'000'000;
    static quint64 frames(int ms) { return quint64(Rate) * quint64(ms) / 1000; }
    static quint64 at(int ms) { return quint64(ms) * NanosecondsPerMillisecond; }

private slots:
    void headerDescribesPcm24Stereo()
    {
        WavWriter writer;
        QVERIFY(writer.open(path("cabecalho.wav"), Rate));
        writer.close();
        const QByteArray bytes = contents(path("cabecalho.wav"));
        QCOMPARE(bytes.size(), WavWriter::HeaderBytes);
        QCOMPARE(bytes.left(4), QByteArray("RIFF"));
        QCOMPARE(le32(bytes, 4), quint32(36));
        QCOMPARE(bytes.mid(8, 8), QByteArray("WAVEfmt "));
        QCOMPARE(le32(bytes, 16), quint32(16));
        QCOMPARE(le16(bytes, 20), quint16(1)); // PCM
        QCOMPARE(le16(bytes, 22), quint16(2));
        QCOMPARE(le32(bytes, 24), quint32(Rate));
        QCOMPARE(le32(bytes, 28), quint32(Rate * 6));
        QCOMPARE(le16(bytes, 32), quint16(6));
        QCOMPARE(le16(bytes, 34), quint16(24));
        QCOMPARE(bytes.mid(36, 4), QByteArray("data"));
        QCOMPARE(le32(bytes, 40), quint32(0));
    }

    // 2^23 − 1 de escala; fora de [-1, 1] é cortado.
    void samplesBecome24BitLittleEndian()
    {
        WavWriter writer;
        QVERIFY(writer.open(path("amostras.wav"), Rate));
        const std::array<float, 4> samples{0.5f, -1.0f, 1.2f, 0.0f};
        QVERIFY(writer.append(samples.data(), 2));
        QCOMPARE(writer.framesWritten(), quint64(2));
        writer.close();
        const QByteArray data = contents(path("amostras.wav")).mid(WavWriter::HeaderBytes);
        QCOMPARE(data, QByteArray::fromHex("000040" "010080" "ffff7f" "000000"));
    }

    // O Mac travou antes do close: o cabeçalho já descreve o que foi gravado até a última
    // atualização.
    void headerSizesFollowTheDataBeforeClose()
    {
        WavWriter writer;
        QVERIFY(writer.open(path("sem-close.wav"), Rate));
        const std::array<float, 8> samples{};
        QVERIFY(writer.append(samples.data(), 4));
        QVERIFY(writer.updateHeader());
        const QByteArray bytes = contents(path("sem-close.wav"));
        QCOMPARE(bytes.size(), WavWriter::HeaderBytes + 24);
        QCOMPARE(le32(bytes, 4), quint32(bytes.size() - 8));
        QCOMPARE(le32(bytes, 40), quint32(24));
        QVERIFY(writer.append(samples.data(), 4)); // continua gravando no fim depois da atualização
        writer.close();
        QCOMPARE(contents(path("sem-close.wav")).size(), WavWriter::HeaderBytes + 48);
    }

    void silenceAppendsZeros()
    {
        WavWriter writer;
        QVERIFY(writer.open(path("silencio.wav"), Rate));
        QVERIFY(writer.appendSilence(5000)); // mais de um bloco interno
        QCOMPARE(writer.framesWritten(), quint64(5000));
        writer.close();
        const QByteArray data = contents(path("silencio.wav")).mid(WavWriter::HeaderBytes);
        QCOMPARE(data.size(), 5000 * 6);
        QCOMPARE(data.count('\0'), data.size());
    }

    // Passando do limite, grava o que cabe e falha com o motivo; o arquivo fica válido até ali.
    void growingPastTheLimitFails()
    {
        WavWriter writer(60);
        QVERIFY(writer.open(path("limite.wav"), Rate));
        const std::array<float, 16> samples{};
        QVERIFY(writer.append(samples.data(), 8));
        QVERIFY(!writer.append(samples.data(), 8));
        QVERIFY(!writer.error().isEmpty());
        QCOMPARE(writer.dataBytes(), quint64(60));
        QVERIFY(!writer.appendSilence(1));
        writer.close();
        const QByteArray bytes = contents(path("limite.wav"));
        QCOMPARE(bytes.size(), WavWriter::HeaderBytes + 60);
        QCOMPARE(le32(bytes, 40), quint32(60));
    }

    void openFailsOnAFolderThatCannotBeWritten()
    {
        WavWriter writer;
        QVERIFY(!writer.open(dir.filePath(QStringLiteral("nao-existe/x.wav")), Rate));
        QVERIFY(!writer.error().isEmpty());
        QVERIFY(!writer.isOpen());
    }

    // A fonte parou 1 s: o arquivo ganha o silêncio que falta para alcançar o relógio.
    void timelineFillsGapsLongerThanTheTolerance()
    {
        const quint64 start = 5 * AudioTimeline::NanosecondsPerSecond;
        const AudioTimeline timeline(Rate, start, Rate / 4);
        const quint64 oneSecondLater = start + AudioTimeline::NanosecondsPerSecond;
        QCOMPARE(timeline.expectedFrames(oneSecondLater), quint64(Rate));
        QCOMPARE(timeline.silenceBefore(oneSecondLater, 0), quint64(Rate));
        QCOMPARE(timeline.silenceBefore(oneSecondLater, Rate / 2), quint64(Rate / 2));
        QCOMPARE(timeline.expectedFrames(start - 1), quint64(0));
    }

    // O som chega em blocos: atraso abaixo da tolerância não vira silêncio; à frente, nada falta.
    void timelineIgnoresSmallJitter()
    {
        const AudioTimeline timeline(Rate, 0, Rate / 4);
        const quint64 now = 2 * AudioTimeline::NanosecondsPerSecond;
        QCOMPARE(timeline.silenceBefore(now, 2 * Rate - 1024), quint64(0));
        QCOMPARE(timeline.missingFrames(now, 2 * Rate - 1024), quint64(1024));
        QCOMPARE(timeline.missingFrames(now, 3 * Rate), quint64(0));
        // Horas de gravação não estouram a conta em nanossegundos.
        const quint64 tenHours = 10ULL * 3600 * AudioTimeline::NanosecondsPerSecond;
        QCOMPARE(timeline.expectedFrames(tenHours), quint64(10ULL * 3600 * Rate));
    }

    // A fonte começa a tocar entre dois drains depois de um tempo calada: o silêncio que falta vai
    // ANTES do som que chegou, nunca no meio dele ([som][silêncio][resto do som] era um corte).
    void timedFilePutsTheSilenceBeforeTheSoundThatArrived()
    {
        TimedWavFile file(Rate, 0);
        QVERIFY(file.open(path("tempo.wav")));
        QVERIFY(file.drain(at(100))); // 0,1 s calado: abaixo da tolerância
        QVERIFY(file.drain(at(200)));
        QCOMPARE(file.framesWritten(), quint64(0));

        const std::vector<float> sound(frames(100), 0.5F);
        file.push(sound.data(), nullptr, int(frames(30))); // o som começa em 0,27 s
        QVERIFY(file.drain(at(300)));
        file.push(sound.data(), nullptr, int(frames(100)));
        QVERIFY(file.drain(at(400)));
        QVERIFY(file.finish(at(400)));

        const QByteArray bytes = contents(path("tempo.wav"));
        QCOMPARE(file.framesWritten(), frames(400));
        QVERIFY(silentFrame(bytes, 0));
        QVERIFY(silentFrame(bytes, frames(270) - 1));
        for (quint64 frame = frames(270); frame < frames(400); frame += frames(10))
            QVERIFY2(!silentFrame(bytes, frame), qPrintable(QString::number(frame)));
    }

    // Som contínuo, em blocos: nada de silêncio no meio.
    void timedFileKeepsContinuousSoundWhole()
    {
        TimedWavFile file(Rate, 0);
        QVERIFY(file.open(path("continuo.wav")));
        const std::vector<float> block(frames(100), 0.25F);
        for (int i = 1; i <= 10; ++i) {
            file.push(block.data(), block.data(), int(block.size()));
            QVERIFY(file.drain(at(100 * i)));
        }
        QVERIFY(file.finish(at(1000)));
        const QByteArray bytes = contents(path("continuo.wav"));
        QCOMPARE(file.framesWritten(), frames(1000));
        for (quint64 frame = 0; frame < frames(1000); frame += frames(10))
            QVERIFY(!silentFrame(bytes, frame));
    }
};

QTEST_GUILESS_MAIN(TestWavWriter)
#include "tst_wavwriter.moc"
