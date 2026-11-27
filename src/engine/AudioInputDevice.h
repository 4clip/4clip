#pragma once

#include <QList>
#include <QMetaType>
#include <QString>

namespace fourclip {

// Aparelho de entrada de som (microfone, mesa pelo cabo de linha, interface USB) como o motor
// o vê. `id` é o que vai no `device` do canal.
struct AudioInputDevice
{
    QString id;
    QString name;
    int inputs = 2;         // entradas (canais) do aparelho; 1 no microfone embutido
    bool builtIn = false;   // o microfone do próprio computador
    bool isDefault = false; // é a entrada escolhida no sistema agora

    bool operator==(const AudioInputDevice &) const = default;
};

// Pico de um aparelho na escuta (Engine::startDeviceProbe), em dBFS.
struct AudioDeviceLevel
{
    QString device;
    double peakDb = -60.0;

    bool operator==(const AudioDeviceLevel &) const = default;
};

} // namespace fourclip

Q_DECLARE_METATYPE(fourclip::AudioDeviceLevel)
