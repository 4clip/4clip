#pragma once

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace fourclip {

// Taxa de amostragem do áudio (Configurações › Áudio): preferência deste computador, não do
// preset. A libobs só troca a taxa com obs_reset_audio, que exige nada no ar e nenhuma fonte de
// áudio viva; por segurança ela vale só ao iniciar o 4clip. Escolher outra fica guardado e a tela
// avisa que vale ao reabrir.
class SampleRateController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // A escolhida (Hz): 44100 ou 48000.
    Q_PROPERTY(int chosen READ chosen NOTIFY chosenChanged)
    // A que o motor está usando agora.
    Q_PROPERTY(int running READ running CONSTANT)
    Q_PROPERTY(bool restartNeeded READ restartNeeded NOTIFY chosenChanged)

public:
    // `running`: a taxa do motor (Engine::audioSampleRate).
    SampleRateController(QSettings *settings, int running, QObject *parent = nullptr);

    // A guardada neste computador (48 kHz se nada ou um valor inválido).
    static int saved(const QSettings &settings);

    int chosen() const { return m_chosen; }
    int running() const { return m_running; }
    bool restartNeeded() const { return m_chosen != m_running; }

    // Taxa que o 4clip não oferece é ignorada.
    Q_INVOKABLE void choose(int hz);

signals:
    void chosenChanged();

private:
    QPointer<QSettings> m_settings;
    int m_running;
    int m_chosen;
};

} // namespace fourclip
