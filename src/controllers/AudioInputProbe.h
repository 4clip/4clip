#pragma once

#include "AudioInputDevice.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class AudioInputListModel;
class AudioInputWatch;
class AudioModel;
class Engine;
class MicrophoneAccess;

// Escuta dos aparelhos enquanto o popover do canal está aberto: o operador fala no microfone ou
// toca algo na mesa e o aparelho certo acende. Liga a escuta do motor ao abrir e solta ao fechar
// (nunca fica ligada sozinha). Depois de ListenMs, a lista se reordena uma vez só: quem tem som
// sobe. Também diz se o sistema deixa ouvir o microfone.
class AudioInputProbe : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("AudioInputListModel.h")

    Q_PROPERTY(fourclip::AudioInputListModel *devices READ devices CONSTANT)
    Q_PROPERTY(bool listening READ listening NOTIFY listeningChanged)
    Q_PROPERTY(int deviceCount READ deviceCount NOTIFY devicesChanged)
    // MicrophoneAccess::Status: 0 = ainda não perguntou, 1 = deixou, 2 = negou.
    Q_PROPERTY(int permission READ permission NOTIFY permissionChanged)

public:
    static constexpr int ListenMs = 3000;

    AudioInputProbe(Engine *engine, AudioInputWatch *inputs, MicrophoneAccess *access, QObject *parent = nullptr);
    ~AudioInputProbe() override;

    AudioInputListModel *devices() const { return m_devices; }
    bool listening() const { return m_listening; }
    int deviceCount() const;
    int permission() const;

    // `channelDevice`/`channelDeviceName`: o aparelho do canal em edição (vazio no canal novo).
    Q_INVOKABLE void open(const QString &channelDevice, const QString &channelDeviceName);
    Q_INVOKABLE void close();
    // "Ouvir de novo": refaz a lista e a escuta.
    Q_INVOKABLE void listenAgain();
    // Escolha inicial do canal novo: o primeiro com som; sem nenhum, o primeiro que nenhum canal
    // usa; sem isso, a entrada padrão. Vazio sem aparelhos.
    Q_INVOKABLE QString initialDevice(const QStringList &usedDevices) const;
    // Entradas do aparelho (2 se não se sabe), para a seção "Quais entradas".
    Q_INVOKABLE int inputsOf(const QString &device) const;
    Q_INVOKABLE void requestPermission();
    Q_INVOKABLE void openPermissionSettings();

signals:
    void listeningChanged();
    void devicesChanged();
    void permissionChanged();
    // A escuta terminou e a lista foi reordenada (a tela pode escolher o aparelho inicial).
    void listened();

private:
    void start();
    void finishListening();
    void setListening(bool listening);
    QStringList probedDevices() const;

    QPointer<Engine> m_engine;
    QPointer<AudioInputWatch> m_inputs;
    QPointer<MicrophoneAccess> m_access;
    AudioInputListModel *m_devices;
    AudioInputDevice m_missing; // aparelho do canal em edição que não está no computador
    QString m_channelDevice;
    QElapsedTimer m_clock;
    QTimer m_listenTimer;
    bool m_open = false;
    bool m_listening = false;
};

} // namespace fourclip
