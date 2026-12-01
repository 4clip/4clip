#pragma once

#include "Input.h"

#include <QAbstractListModel>
#include <QHash>
#include <QPair>
#include <QList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Lista de inputs do projeto, na ordem da grade.
class InputModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        InputIdRole = Qt::UserRole + 1,
        NumberRole,
        NameRole,
        KindRole,
        DetailRole,
        SlideTitleRole,
        SlideTextRole,
        SlideLayoutRole, // "fullScreen" | "lowerThird" (SlideLayouts)
        GroupsRole,
        MutedRole,
        SettingsRole,
        SequenceIndexRole, // posição atual em Lista/Slides (0 = primeiro); -1 se não é sequência
        SequenceCountRole,
        MediaPositionRole, // ms; mídia tocando no input (vídeo, item de lista)
        MediaDurationRole, // ms; 0 = sem mídia ou duração desconhecida
        MediaStateRole,    // valor de MediaState
        FrameRole,         // input de plugin: URL do quadro desenhado pelo plugin ("" = ainda nenhum)
        PluginStatusRole,  // input de plugin: linha curta para o cartão ("Hino 15 · 2/6")
        MissingFilesRole,  // quantos arquivos do input não existem no disco (movidos ou apagados)
        SignalRole,        // Stream: valor de InputSignal (conectando, ao vivo, sem sinal, porta em uso); None nos outros
        AudioRole,         // InputAudio::toMap (volume da faixa, modo do som, ganho...)
        MinimizedRole,     // cartão estreito na grade (Input::minimized)
    };
    Q_ENUM(Role)

    explicit InputModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_inputs.size()); }
    void setInputs(QList<Input> inputs);
    void append(const Input &input);
    bool replace(const Input &input); // mesmo id; false se não existe
    // Só o som (volume da faixa, modo): avisa só AudioRole. false se o input não existe.
    bool setAudio(InputId id, const InputAudio &audio);
    bool remove(InputId id);
    InputId nextId() const;
    int countOfKind(InputKind::Value kind) const;
    // Primeiro input do tipo na ordem da grade; NoInput se não houver.
    InputId firstOfKind(InputKind::Value kind) const;
    // Posição de uma sequência, informada pelo motor (estado de execução, não vai para o preset).
    void setSequencePosition(InputId id, int index, int count);
    void setMediaStatus(InputId id, int positionMs, int durationMs, int state);
    // Estado de execução de inputs de plugin (não vai para o preset).
    void setFrame(InputId id, const QString &imageFile);
    void setPluginStatus(InputId id, const QString &status);
    // Sinal de um input Stream, informado pelo motor (estado de execução, não vai para o preset).
    void setSignal(InputId id, int signal);
    // Sinal do Stream agora (InputSignal), sem montar o mapa inteiro do input como `get`.
    Q_INVOKABLE int signalOf(int id) const { return m_signals.value(id); }
    // Quadro do input de plugin agora, sem montar o mapa inteiro do input como `get`.
    Q_INVOKABLE QString frameOf(int id) const { return m_frames.value(id); }
    // Leva o input para a posição `toRow` da grade (número muda). false se inválido.
    bool move(InputId id, int toRow);
    const QList<Input> &inputs() const { return m_inputs; }
    const Input *find(InputId id) const;
    // Duração da mídia informada pelo motor; 0 sem mídia ou desconhecida.
    int mediaDurationMs(InputId id) const { return m_media.value(id).durationMs; }
    int rowOf(InputId id) const;
    bool contains(InputId id) const { return rowOf(id) >= 0; }
    Q_INVOKABLE int countInGroup(const QString &groupKey) const;

    // Dados de um input para o QML (vazio se o id não existe).
    Q_INVOKABLE QVariantMap get(int inputId) const;
    // "4 · Boas-vindas", usado nos cabeçalhos dos monitores; vazio se o id não existe.
    Q_INVOKABLE QString label(int inputId) const;
    // Só o modelo; o ♪ do cartão passa pelo InputsController::toggleMute, que leva ao motor.
    void toggleMute(int inputId);
    // Cartão estreito ou normal na grade: avisa só MinimizedRole. False se o id não existe ou
    // nada mudou.
    bool setMinimized(InputId id, bool minimized);
    // Uma configuração (Input::settings[key]) sem refazer o resto: avisa só SettingsRole. Quem
    // chama leva ao motor (ex.: MediaController::toggleLoop). False se o id não existe.
    bool setSetting(InputId id, const QString &key, const QVariant &value);

signals:
    void countChanged();

private:
    QList<Input> m_inputs;
    QHash<InputId, QPair<int, int>> m_sequences; // id -> (índice, total)
    struct MediaStatus
    {
        int positionMs = 0;
        int durationMs = 0;
        int state = 0;
        bool operator==(const MediaStatus &) const = default;
    };
    QHash<InputId, MediaStatus> m_media;
    QHash<InputId, QString> m_frames;
    QHash<InputId, QString> m_pluginStatus;
    QHash<InputId, int> m_signals;
    // Conferido no disco quando o input entra ou muda, não a cada leitura do QML.
    QHash<InputId, int> m_missingFiles;

    void checkFiles(const Input &input);
};

} // namespace fourclip
