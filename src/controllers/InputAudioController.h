#pragma once

#include "InputAudio.h"
#include "InputId.h"

#include <QObject>
#include <QPointer>
#include <QSet>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace fourclip {

class Engine;
class InputAudioModel;
class InputAudioState;
class InputModel;
class InputStripFilterModel;

// Som de cada input pelo mixer: volume da faixa (separado do ganho das Propriedades, como no
// vMix), quando o som sai ("Segue o vídeo" / "Sempre ligado") e quais faixas aparecem (lembrado
// neste computador). O mudo continua no InputsController (o mesmo ♪ do cartão). Regras do
// "Sempre ligado", à prova de vazamento:
// - só existe se o motor toca inputs fora do program;
// - virar "Sempre ligado" com a mídia tocando fora do ar e algo no ar (transmissão, gravação)
//   faz o input entrar mudo, como o canal novo do mixer;
// - com algo no ar, um "Sempre ligado" que começa a soar sem estar no program avisa uma vez por
//   input (o operador pode não ter percebido que ele sai na transmissão).
class InputAudioController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("InputStripFilterModel.h")

    Q_PROPERTY(fourclip::InputStripFilterModel *visibleStrips READ visibleStrips CONSTANT)
    // InputStripFilterModel::Mode
    Q_PROPERTY(int stripFilter READ stripFilter WRITE setStripFilter NOTIFY stripFilterChanged)
    // "Sempre ligado" precisa do motor tocando inputs fora do program; sem isso, desligado.
    Q_PROPERTY(bool alwaysOnAvailable READ alwaysOnAvailable CONSTANT)

public:
    struct Parts
    {
        Engine *engine = nullptr;
        InputModel *inputs = nullptr;
        InputAudioModel *strips = nullptr;
        const InputAudioState *state = nullptr;
        QSettings *settings = nullptr; // filtro das faixas, por computador
    };

    explicit InputAudioController(Parts parts, QObject *parent = nullptr);

    InputStripFilterModel *visibleStrips() const { return m_visible; }
    int stripFilter() const;
    void setStripFilter(int mode);
    bool alwaysOnAvailable() const;

    // Volume da faixa (AudioVolume::MinDb a MaxDb), arredondado a 0,1 dB.
    Q_INVOKABLE void setVolume(int inputId, double db);
    // InputAudio::Mode como int. Recusa "Sempre ligado" se o motor não o toca.
    Q_INVOKABLE bool setMode(int inputId, int mode);

public slots:
    void setOnAir(bool onAir);

signals:
    void stripFilterChanged();
    // O input virou "Sempre ligado" mudo para não vazar (o popover mostra o motivo).
    void enteredMuted(int inputId);
    // Aviso para a faixa de avisos do app, já traduzido.
    void noticeRaised(const QString &message);

private:
    void apply(InputId input, const InputAudio &audio);
    void muteToAvoidLeak(InputId input);
    void warnLeaks();

    QPointer<Engine> m_engine;
    QPointer<InputModel> m_inputs;
    QPointer<QSettings> m_settings;
    QPointer<const InputAudioState> m_state;
    InputStripFilterModel *m_visible;
    bool m_onAir = false;
    QSet<InputId> m_warned; // avisados de que tocam na transmissão sem estar na tela
};

} // namespace fourclip
