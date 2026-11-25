#pragma once

#include "AudioMixes.h"
#include "InputId.h"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

class AudioSettingsController;
class Engine;
class InputModel;

// "Solo nos fones" da aba Áudio (mockup Properties): a saída dos fones (Configurações › Áudio)
// toca só o som de um input, pré-fader, como o PFL de uma mesa. Regras:
//   - só com saída dos fones (AudioSettings::soloRoute) e só input conhecido que tem som;
//   - um solo por vez: ligar o de outro input tira o anterior; desligar o de um input que não
//     está em solo não faz nada;
//   - os fones mudaram de dispositivo ou mixagem: o solo segue a rota nova; sumiram: o solo sai;
//   - o input sumiu (ou outro preset abriu): o solo sai.
// É estado da operação, não do preset: no evento seguinte os fones voltam à mixagem.
class HeadphonesSolo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Input em solo (NoInput sem solo).
    Q_PROPERTY(int input READ input NOTIFY changed)
    // Há saída dos fones para receber o solo.
    Q_PROPERTY(bool available READ available NOTIFY changed)

public:
    HeadphonesSolo(Engine *engine, const InputModel *inputs, const AudioSettingsController *settings,
                   QObject *parent = nullptr);

    int input() const { return m_input; }
    bool available() const { return m_route.has_value(); }

    // Liga ou desliga o solo do input; false (e nada muda) se ligar foi recusado.
    Q_INVOKABLE bool setSolo(int inputId, bool on);
    // Outro preset abriu: sem solo.
    void reset();

signals:
    void changed();

private:
    bool accepts(InputId inputId) const;
    void followSettings();
    void revalidate();
    void select(InputId inputId);

    QPointer<Engine> m_engine;
    QPointer<const InputModel> m_inputs;
    QPointer<const AudioSettingsController> m_settings;
    InputId m_input = NoInput;
    std::optional<AudioOutputRoute> m_route; // a dos fones agora (soloRoute)
};

} // namespace fourclip
