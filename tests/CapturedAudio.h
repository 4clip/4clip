#pragma once

#include "AudioRing.h"
#include "AudioSinkPort.h"

#include <QElapsedTimer>
#include <QHash>
#include <QString>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <vector>

// Mixagens da libobs tocando em "dispositivos" de teste (ObsEngine::Options::audioSinks): em vez
// de tocar, cada porta guarda o anel que a placa leria. Nada sai nos alto-falantes de quem roda
// o teste.
namespace fourclip::test {

struct CapturedRings
{
    QHash<QString, AudioRing *> byDevice;
    QHash<QString, int> opens;
    QString refusing; // este dispositivo recusa abrir (formato, placa travada)
};

class CaptureSink final : public AudioSinkPort
{
public:
    explicit CaptureSink(CapturedRings &rings)
        : m_rings(rings)
    {
    }
    ~CaptureSink() override { close(); }

    bool open(const QString &deviceId, AudioRing *ring, int) override
    {
        ++m_rings.opens[deviceId];
        if (deviceId == m_rings.refusing)
            return false;
        m_device = deviceId;
        m_rings.byDevice.insert(deviceId, ring);
        return true;
    }
    void close() override
    {
        if (!m_device.isEmpty())
            m_rings.byDevice.remove(m_device);
        m_device.clear();
    }
    bool isOpen() const override { return !m_device.isEmpty(); }

private:
    CapturedRings &m_rings;
    QString m_device;
};

struct Listened
{
    int frames = 0;
    float peak = 0.0f;
};

// Lê o que chegou ao anel de cada dispositivo durante `ms` (o laço de eventos roda entre as
// leituras).
inline QHash<QString, Listened> listen(const CapturedRings &rings, int ms)
{
    constexpr int ChunkFrames = 2048;
    QHash<QString, Listened> heard;
    std::vector<float> buffer(std::size_t(ChunkFrames) * AudioRing::Channels);
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < ms) {
        QTest::qWait(20);
        for (auto it = rings.byDevice.cbegin(); it != rings.byDevice.cend(); ++it) {
            Listened &listened = heard[it.key()];
            int read = 0;
            while ((read = it.value()->read(buffer.data(), ChunkFrames)) > 0) {
                listened.frames += read;
                for (int i = 0; i < read * AudioRing::Channels; ++i)
                    listened.peak = std::max(listened.peak, std::fabs(buffer[std::size_t(i)]));
            }
        }
    }
    return heard;
}

} // namespace fourclip::test
