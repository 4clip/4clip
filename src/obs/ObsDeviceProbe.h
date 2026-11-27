#pragma once

#include "AudioInputDevice.h"

#include <QList>
#include <QStringList>

#include <obs.hpp>

#include <atomic>
#include <memory>
#include <vector>

namespace fourclip {

// Escuta de aparelhos de entrada para o "Novo canal de áudio": uma fonte de captura por
// aparelho, com medidor, num canal de saída próprio e sem nenhuma mixagem (mixers 0, sem
// monitoramento). Assim o som chega à libobs e é medido, mas não vai para o Master, os buses
// nem os alto-falantes. Só existe enquanto o popover está aberto.
class ObsDeviceProbe
{
public:
    ObsDeviceProbe() = default;
    ~ObsDeviceProbe();
    ObsDeviceProbe(const ObsDeviceProbe &) = delete;
    ObsDeviceProbe &operator=(const ObsDeviceProbe &) = delete;

    // Troca a lista escutada (no máximo Engine::MaxProbedDevices).
    void start(const QStringList &devices);
    void stop();
    bool isActive() const { return !m_probes.empty(); }
    // O pico de cada aparelho desde a última leitura.
    QList<AudioDeviceLevel> poll();

    // Aparelhos de entrada que a fonte de captura da libobs conhece, com o padrão do sistema
    // marcado e o número de entradas do Qt Multimedia.
    static QList<AudioInputDevice> devices();

private:
    struct Probe
    {
        QString device;
        uint32_t outputChannel = 0;
        OBSSourceAutoRelease source;
        OBSVolMeter meter;
        std::atomic<float> peakDb{-60.0f};
    };

    static void onMeter(void *data, const float magnitude[], const float peak[], const float inputPeak[]);
    std::unique_ptr<Probe> create(const QString &device, uint32_t outputChannel);

    std::vector<std::unique_ptr<Probe>> m_probes;
};

} // namespace fourclip
