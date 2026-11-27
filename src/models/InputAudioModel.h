#pragma once

#include "Engine.h"
#include "InputSound.h"

#include <QAbstractListModel>
#include <QList>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;

// Faixas de input do mixer: um por input que tem som (InputKind::hasAudio), na ordem da grade.
// Nome, número, volume, modo e mudo vêm do InputModel; o "som no ar" e os níveis, do
// InputAudioState. As faixas nascem e somem com os inputs.
class InputAudioModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    enum Role {
        InputIdRole = Qt::UserRole + 1,
        NumberRole,
        NameRole,
        KindRole,
        VolumeDbRole,
        MutedRole,
        AudioModeRole,  // InputAudio::Mode como int
        SoundStateRole, // InputSound::State
        OffScreenRole,  // o som sai e o vídeo não está no program
        InProgramRole,
        InPreviewRole,
        LevelLeftRole,
        LevelRightRole,
    };

    // O que o InputAudioState sabe de um input agora.
    struct Live
    {
        InputSound::State state = InputSound::Silent;
        bool offScreen = false;
        bool inProgram = false;
        bool inPreview = false;
        InputAudioLevel level;

        bool operator==(const Live &) const = default;
    };

    explicit InputAudioModel(const InputModel *inputs, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QList<InputId> ids() const;
    int rowOf(InputId id) const;
    // Estado e níveis novos; avisa só os papéis que mudaram.
    void setLive(InputId id, const Live &live);

private:
    struct Row
    {
        InputId id = NoInput;
        Live live;
    };

    void rebuild();
    void forwardChange(const QModelIndex &topLeft, const QModelIndex &bottomRight, const QList<int> &roles);
    QVariant inputData(const Row &row, int role) const;
    QVariant liveData(const Row &row, int role) const;
    static QList<int> changedRoles(const Live &before, const Live &after);

    QPointer<const InputModel> m_inputs;
    QList<Row> m_rows;
};

} // namespace fourclip
