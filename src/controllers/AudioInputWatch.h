#pragma once

#include "AudioChannel.h"
#include "AudioInputDevice.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>

namespace fourclip {

class AudioModel;
class Engine;
class MicrophoneAccess;

// De onde vem o som de cada canal do mixer. O Qt avisa quando uma interface entra ou sai
// (QMediaDevices::audioInputsChanged); não há varredura periódica, porque listar o WASAPI na
// thread da interface trava o Windows. Aparelho presente, desconectado (estava e sumiu), não
// encontrado (preset de outro computador) ou sem permissão do microfone. Um canal nunca passa
// sozinho para outro aparelho: quando o dele volta, só a fonte é refeita.
class AudioInputWatch : public QObject
{
    Q_OBJECT

public:
    AudioInputWatch(Engine *engine, AudioModel *channels, MicrophoneAccess *access, QObject *parent = nullptr);

    // Confere agora (projeto aberto, canal novo, popover aberto).
    void check();
    // Aparelhos da última conferência.
    QList<AudioInputDevice> devices() const { return m_devices; }
    // O aparelho de verdade por trás de `device` ("default" vira o padrão do sistema).
    QString resolve(const QString &device) const;
    const AudioInputDevice *find(const QString &device) const;

signals:
    // Aviso para a faixa de avisos do app (aparelho desconectado), já traduzido.
    void noticeRaised(const QString &message);
    // A lista de aparelhos mudou desde a última conferência.
    void devicesChanged();

private:
    void restart();
    void updateChannel(int row);
    int stateOf(const AudioChannel &channel) const;
    void warnDisconnected(const AudioChannel &channel);

    QPointer<Engine> m_engine;
    QPointer<AudioModel> m_channels;
    QPointer<MicrophoneAccess> m_access;
    QList<AudioInputDevice> m_devices;
    QSet<QString> m_seen;              // aparelhos já vistos neste computador desde que o preset abriu
    QSet<AudioChannelId> m_unavailable; // canais desconectados ou não encontrados agora
};

} // namespace fourclip
