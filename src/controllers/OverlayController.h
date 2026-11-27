#pragma once

#include "Engine.h"
#include "Input.h"
#include "Project.h"

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <array>

namespace fourclip {

class InputModel;

// Overlays 1–4: inputs desenhados por cima do program (lower thirds, logo, letra).
class OverlayController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Um id de input por canal; NoInput (-1) quando o canal está vazio.
    Q_PROPERTY(QVariantList channels READ channelsForQml NOTIFY channelsChanged)
    Q_PROPERTY(int channelCount READ channelCount CONSTANT)

public:
    using Channels = std::array<InputId, OverlayChannelCount>;

    OverlayController(Engine *engine, const InputModel *inputs, QObject *parent = nullptr);

    void reset(const Channels &channels);
    // O input foi removido: sai de qualquer canal em que estivesse.
    void forgetInput(InputId input);
    const Channels &channels() const { return m_channels; }
    int channelCount() const { return OverlayChannelCount; }

    // Liga o input no canal (já ligado: nada muda). Para regras do app, como a Programação.
    void show(int channel, InputId input);

    // Liga o input no canal; se ele já estiver lá, desliga.
    Q_INVOKABLE void toggle(int channel, int inputId);
    Q_INVOKABLE void clear(int channel);

signals:
    void channelsChanged();

private:
    static bool validChannel(int channel) { return channel >= 0 && channel < OverlayChannelCount; }
    QVariantList channelsForQml() const;

    QPointer<Engine> m_engine;
    const InputModel *m_inputs = nullptr;
    Channels m_channels{NoInput, NoInput, NoInput, NoInput};
};

} // namespace fourclip
