#include "QtAudioSink.h"

#include "AudioRing.h"
#include "AudioRingReader.h"
#include "Logging.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QMediaDevices>
#include <QSpan>

namespace fourclip {

namespace {

QAudioFormat stereoFloat(int sampleRate)
{
    QAudioFormat format;
    format.setSampleRate(sampleRate);
    format.setChannelCount(AudioRing::Channels);
    format.setChannelConfig(QAudioFormat::ChannelConfigStereo);
    format.setSampleFormat(QAudioFormat::Float);
    return format;
}

// O id de QAudioDevice no macOS é o UID do CoreAudio, o mesmo que a libobs lista.
QAudioDevice findOutput(const QString &deviceId)
{
    const QByteArray wanted = deviceId.toUtf8();
    for (const QAudioDevice &device : QMediaDevices::audioOutputs()) {
        if (device.id() == wanted)
            return device;
    }
    return {};
}

} // namespace

QtAudioSink::QtAudioSink() = default;

QtAudioSink::~QtAudioSink()
{
    close();
}

bool QtAudioSink::open(const QString &deviceId, AudioRing *ring, int sampleRate)
{
    close();
    const QAudioDevice device = findOutput(deviceId);
    const QAudioFormat format = stereoFloat(sampleRate);
    if (device.isNull() || !ring) {
        qCWarning(lcEngine) << "Saída de áudio não encontrada:" << deviceId;
        return false;
    }
    if (!device.isFormatSupported(format)) {
        qCWarning(lcEngine) << "Saída de áudio não aceita estéreo float a" << sampleRate << "Hz:" << deviceId;
        return false;
    }
    ring->discard(); // sem o que se acumulou enquanto a saída estava fechada
    start(device, format, *ring);
    if (m_sink->error() != QtAudio::NoError) {
        qCWarning(lcEngine) << "Saída de áudio recusou abrir:" << deviceId << m_sink->error();
        close();
        return false;
    }
    qCInfo(lcEngine) << "Saída de áudio aberta:" << device.description();
    return true;
}

void QtAudioSink::start(const QAudioDevice &device, const QAudioFormat &format, AudioRing &ring)
{
    m_reader = std::make_unique<AudioRingReader>(ring);
    m_sink = std::make_unique<QAudioSink>(device, format);
    // Thread de tempo real da placa: só o leitor do anel, que não bloqueia nem aloca.
    m_sink->start([reader = m_reader.get()](QSpan<float> out) {
        reader->read(out.data(), int(out.size() / AudioRing::Channels));
    });
}

void QtAudioSink::close()
{
    if (m_sink)
        m_sink->stop();
    m_sink.reset();
    m_reader.reset();
}

bool QtAudioSink::isOpen() const
{
    return m_sink && m_sink->error() == QtAudio::NoError && m_sink->state() != QtAudio::StoppedState;
}

AudioSinkFactory systemAudioSinks()
{
    // Capturas e checagens nunca tocam som (o mesmo interruptor do motor e do MIDI).
    if (qEnvironmentVariableIsSet("FOURCLIP_NO_DEVICES"))
        return [] { return std::make_unique<SilentAudioSink>(); };
    return [] { return std::make_unique<QtAudioSink>(); };
}

} // namespace fourclip
