#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Controles do vídeo na prévia do "Adicionar input" (AddVideo): tocar/pausar, voltar ao início,
// posição e tempo. Agem só na mídia do rascunho (Engine::mediaCommand/seekMedia com
// DraftThumbnailKey), nunca num input do projeto. Quem diz o que está no motor é o
// DraftPreviewController:
//   - attach: uma fonte nova foi ao motor; a mídia da anterior não vale e os avisos com
//     DraftThumbnailKey passam a contar;
//   - detach: a fonte saiu; avisos atrasados são ignorados;
//   - setShown: o vídeo está na tela (Showing). Os controles só ligam (`ready`) com ele na tela
//     e a mídia já informada pelo motor; o motor simulado não toca mídia, então ali ficam
//     desligados.
class DraftMediaTransport : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo DraftPreviewController")

    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    // Posição (0..1), tempo tocado e duração ("0:07"); 0 e vazio sem duração conhecida.
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(QString elapsedText READ elapsedText NOTIFY changed)
    Q_PROPERTY(QString durationText READ durationText NOTIFY changed)

public:
    explicit DraftMediaTransport(Engine *engine, QObject *parent = nullptr);

    bool ready() const { return m_shown && m_media.state != MediaState::None; }
    bool playing() const { return ready() && m_media.state == MediaState::Playing; }
    double progress() const;
    QString elapsedText() const;
    QString durationText() const;

    // Sem `ready`, nada acontece. No fim ou parado, tocar recomeça.
    Q_INVOKABLE void playPause();
    // Volta ao início e fica pausado (AddVideo: o rewind não toca sozinho).
    Q_INVOKABLE void restart();

    void attach();
    void detach();
    void setShown(bool shown);

signals:
    void changed();

private:
    struct Media
    {
        int positionMs = 0;
        int durationMs = 0;
        MediaState state = MediaState::None;
        bool operator==(const Media &) const = default;
    };

    bool hasDuration() const { return ready() && m_media.durationMs > 0; }
    void onStatus(int input, int positionMs, int durationMs, int state);
    void setMedia(const Media &media);

    QPointer<Engine> m_engine;
    bool m_attached = false; // há fonte do rascunho no motor
    bool m_shown = false;    // e ela é um vídeo na tela
    Media m_media;
};

} // namespace fourclip
