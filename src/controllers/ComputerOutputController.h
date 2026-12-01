#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QSettings;

namespace fourclip {

class AudioSettingsController;

// "Som neste computador": o Master tocando numa saída deste computador (a padrão do sistema, que
// acompanha a escolha do macOS ou do Windows, ou uma escolhida). É deste computador, nunca do
// preset (QSettings audio/computerOutput/*). Regras:
// - padrão na primeira vez: ligado (com um aviso; com mesa ou microfone no preset, o aviso fala de
//   som em dobro e microfonia);
// - mesmo dispositivo dos fones: os fones ganham e esta saída cala;
// - saída escolhida que some volta à padrão (na saída, cair no padrão é o seguro).
// A lista de saídas só é enumerada de novo quando o Qt avisa que ela mudou, ou quando a saída
// padrão do sistema muda. O timer não varre o WASAPI.
// Enquanto os inputs não têm mixagem própria (etapa 3), toca "Tudo do Master".
class ComputerOutputController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool enabled READ enabled NOTIFY changed)
    // Saída escolhida; vazio = a padrão do sistema.
    Q_PROPERTY(QString device READ device NOTIFY changed)
    // Nome de onde toca agora (a padrão resolvida, ou a escolhida).
    Q_PROPERTY(QString playingOn READ playingOn NOTIFY changed)
    Q_PROPERTY(QString defaultName READ defaultName NOTIFY changed)
    // O computador tem alguma saída de som.
    Q_PROPERTY(bool available READ available NOTIFY changed)
    // Ligada, mas calada porque os fones já tocam no mesmo dispositivo.
    Q_PROPERTY(bool sharedWithHeadphones READ sharedWithHeadphones NOTIFY changed)

public:
    static constexpr int CheckIntervalMs = 3000;

    struct Parts
    {
        Engine *engine = nullptr;
        AudioSettingsController *audio = nullptr;
        QSettings *settings = nullptr;
        std::function<DeviceInfo()> defaultOutput; // a saída padrão do sistema agora
    };

    explicit ComputerOutputController(Parts parts, QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    QString device() const { return m_device; }
    QString playingOn() const;
    QString defaultName() const;
    bool available() const { return !m_outputs.isEmpty() || !m_default.id.isEmpty(); }
    bool sharedWithHeadphones() const;

    Q_INVOKABLE void setEnabled(bool on);
    Q_INVOKABLE void setDevice(const QString &device);
    // Projeto aberto: liga na primeira vez neste computador; com mesa ou microfone, o aviso muda.
    void projectOpened(bool hasDeskOrMicrophone);
    // A saída que toca agora (vazio: nenhuma).
    QString resolvedDevice() const;
    // Confere agora as saídas e a padrão do sistema.
    void check();
    // Só a padrão do sistema (timer). Se ela não mudou, não enumera as saídas.

signals:
    void changed();
    // Aviso para a faixa de avisos, já traduzido.
    void noticeRaised(const QString &message);

private:
    void watchDefault();
    void send();
    void save();
    QString nameOf(const QString &id) const;
    bool hasOutput(const QString &id) const;

    QPointer<Engine> m_engine;
    QPointer<AudioSettingsController> m_audio;
    QPointer<QSettings> m_settings;
    std::function<DeviceInfo()> m_defaultOutput;
    QList<DeviceInfo> m_outputs;
    DeviceInfo m_default;
    QString m_device;
    bool m_enabled = false;
    bool m_decided = false; // já houve uma escolha (do operador ou do padrão) neste computador
    QTimer m_timer;
};

} // namespace fourclip
