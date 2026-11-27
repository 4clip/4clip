#pragma once

#include "AudioChannel.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

class AudioInputWatch;
class AudioModel;
class Engine;

// Criar, editar e remover canais do mixer (microfone, mesa de som, interface USB). Regras:
// - no máximo MaxAudioChannels canais, mais o Master; o Master não sai nem muda de aparelho;
// - com algo no ar (transmitindo ou gravando), o canal novo entra mudo;
// - trocar o aparelho é refazer a fonte (o som corta por um instante): no ar, a tela confirma;
// - remover guarda o canal para o "Desfazer", que o devolve na mesma posição, igual.
class AudioChannelsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool canAdd READ canAdd NOTIFY countChanged)
    Q_PROPERTY(int maxChannels READ maxChannels CONSTANT)
    Q_PROPERTY(int maxNameLength READ maxNameLength CONSTANT)
    Q_PROPERTY(bool onAir READ onAir NOTIFY onAirChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoChanged)
    Q_PROPERTY(QString removedName READ removedName NOTIFY undoChanged)

public:
    // Pico abaixo do qual o canal está calado (troca de aparelho sem confirmação).
    static constexpr double SilentDb = -60.0;

    AudioChannelsController(Engine *engine, AudioModel *channels, AudioInputWatch *inputs, QObject *parent = nullptr);

    bool canAdd() const;
    int maxChannels() const { return MaxAudioChannels; }
    int maxNameLength() const;
    bool onAir() const { return m_onAir; }
    bool canUndo() const { return m_removed.has_value(); }
    QString removedName() const { return m_removed ? m_removed->channel.name : QString(); }

    // Canal novo no fim do mixer. Devolve a linha dele, ou -1 se recusado (limite, sem aparelho).
    Q_INVOKABLE int add(const QString &device, const QString &name, int mixes);
    Q_INVOKABLE void rename(int row, const QString &name);
    Q_INVOKABLE void setDevice(int row, const QString &device);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void undoRemove();
    Q_INVOKABLE void dismissUndo();
    // O canal está no ar agora: sem mudo, com som, indo para o Master e com a live ou a gravação
    // ligadas. Trocar o aparelho dele corta o som.
    Q_INVOKABLE bool isAudibleOnAir(int row) const;

    Q_INVOKABLE QString suggestedName(const QString &device) const;
    Q_INVOKABLE QString duplicateName(const QString &name, int exceptRow) const;

public slots:
    void setOnAir(bool onAir);

signals:
    void countChanged();
    void onAirChanged();
    void undoChanged();
    // Aviso para a faixa de avisos do app, já traduzido.
    void noticeRaised(const QString &message);

private:
    struct Removed
    {
        AudioChannel channel;
        int row = -1;
    };

    bool isEditable(int row) const;
    AudioChannelId takeId();
    void restore(const Removed &removed);

    QPointer<Engine> m_engine;
    QPointer<AudioModel> m_channels;
    QPointer<AudioInputWatch> m_inputs;
    bool m_onAir = false;
    std::optional<Removed> m_removed;
    AudioChannelId m_nextId = 0; // nunca volta: o Desfazer reusa o id do canal removido
};

} // namespace fourclip
