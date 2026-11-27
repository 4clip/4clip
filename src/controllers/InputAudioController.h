#pragma once

#include "InputAudio.h"
#include "InputId.h"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace fourclip {

class Engine;
class InputAudioModel;
class InputModel;
class InputStripFilterModel;

// Som de cada input pelo mixer: volume da faixa (separado do ganho das Propriedades, como no
// vMix), quando o som sai ("Segue o vídeo" / "Sempre ligado") e quais faixas aparecem (lembrado
// neste computador). O mudo continua no InputsController (o mesmo ♪ do cartão).
class InputAudioController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("InputStripFilterModel.h")

    Q_PROPERTY(fourclip::InputStripFilterModel *visibleStrips READ visibleStrips CONSTANT)
    // InputStripFilterModel::Mode
    Q_PROPERTY(int stripFilter READ stripFilter WRITE setStripFilter NOTIFY stripFilterChanged)
    // "Sempre ligado" precisa de uma mixagem dos inputs fora do program no motor (etapa 3 do
    // desenho). Até lá, a escolha fica desligada na tela e recusada aqui.
    Q_PROPERTY(bool alwaysOnAvailable READ alwaysOnAvailable CONSTANT)

public:
    struct Parts
    {
        Engine *engine = nullptr;
        InputModel *inputs = nullptr;
        InputAudioModel *strips = nullptr;
        QSettings *settings = nullptr; // filtro das faixas, por computador
    };

    explicit InputAudioController(Parts parts, QObject *parent = nullptr);

    InputStripFilterModel *visibleStrips() const { return m_visible; }
    int stripFilter() const;
    void setStripFilter(int mode);
    bool alwaysOnAvailable() const { return false; }

    // Volume da faixa (AudioVolume::MinDb a MaxDb), arredondado a 0,1 dB.
    Q_INVOKABLE void setVolume(int inputId, double db);
    // InputAudio::Mode como int. Recusa "Sempre ligado" enquanto o motor não o toca.
    Q_INVOKABLE bool setMode(int inputId, int mode);

signals:
    void stripFilterChanged();

private:
    void apply(InputId input, const InputAudio &audio);

    QPointer<Engine> m_engine;
    QPointer<InputModel> m_inputs;
    QPointer<QSettings> m_settings;
    InputStripFilterModel *m_visible;
};

} // namespace fourclip
