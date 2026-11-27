#pragma once

#include "AudioMixes.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class AudioInputWatch;
class AudioModel;
class AudioSettingsController;
class Engine;

// Avisos do popover do canal, que nunca bloqueiam: o aparelho já está em outro canal, o mesmo
// som entra duas vezes no Master (dobra o volume, pode dar eco) e risco de microfonia (microfone
// embutido com o monitoramento nos alto-falantes do computador). "Entrada padrão" é comparada
// pelo aparelho que é o padrão de fato.
class AudioChannelChecks : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    struct Parts
    {
        Engine *engine = nullptr;
        AudioModel *channels = nullptr;
        AudioInputWatch *inputs = nullptr;
        AudioSettingsController *settings = nullptr;
    };

    explicit AudioChannelChecks(Parts parts, QObject *parent = nullptr);

    // Nome do primeiro canal (fora `exceptRow`) que usa o mesmo aparelho; vazio se nenhum.
    Q_INVOKABLE QString usedBy(const QString &device, int exceptRow) const;
    // Nome do canal (fora `exceptRow`) cujo som já entra no Master pelo mesmo aparelho, quando
    // `mixes` também manda para o Master; vazio se não há.
    Q_INVOKABLE QString sameSource(const QString &device, int mixes, int exceptRow) const;
    Q_INVOKABLE bool feedbackRisk(const QString &device) const;
    // Aparelhos dos canais (para a escolha inicial do canal novo).
    Q_INVOKABLE QStringList usedDevices() const;

private:
    QString channelWith(const QString &device, int exceptRow, AudioMixes::Mask required) const;
    bool monitorsOnBuiltInSpeakers() const;

    QPointer<Engine> m_engine;
    QPointer<AudioModel> m_channels;
    QPointer<AudioInputWatch> m_inputs;
    QPointer<AudioSettingsController> m_settings;
};

} // namespace fourclip
