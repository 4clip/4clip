#pragma once

#include "Project.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Canais do mixer: configuração (do projeto) + níveis medidos em tempo real (do motor).
class AudioModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(double minDb READ minDb CONSTANT)
    Q_PROPERTY(double maxDb READ maxDb CONSTANT)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        VolumeDbRole,
        LevelLeftRole,
        LevelRightRole,
        MutedRole,
        MixesRole,  // AudioMixes::Mask como int (bit 0 = Master, 1–5 = buses A–E)
        MasterRole, // a faixa do Master (sem fonte e sem roteamento)
    };

    static constexpr double MinDb = AudioVolume::MinDb;
    static constexpr double MaxDb = AudioVolume::MaxDb;

    explicit AudioModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    double minDb() const { return MinDb; }
    double maxDb() const { return MaxDb; }

    void setChannels(const QList<AudioChannel> &channels);
    QList<AudioChannel> channels() const;

    bool validRow(int row) const { return row >= 0 && row < m_strips.size(); }
    // Linha do Master; -1 se o projeto não tem.
    int masterRow() const;
    // Para onde o canal vai (sem verificar buses ativos: isso é do AudioRouting).
    AudioMixes::Mask mixes(int row) const;
    void setMixes(int row, AudioMixes::Mask mixes);

    Q_INVOKABLE void setVolume(int row, double db);
    Q_INVOKABLE void toggleMute(int row);
    void setMuted(int row, bool muted);

public slots:
    void setLevels(int row, double leftDb, double rightDb);

signals:
    // Mudanças feitas pelo operador, para o motor aplicar.
    void volumeChanged(int row, double db);
    void muteChanged(int row, bool muted);
    void mixesChanged(int row, int mixes); // AudioMixes::Mask

private:
    struct Strip
    {
        AudioChannel channel;
        double levelLeftDb = MinDb;
        double levelRightDb = MinDb;
    };

    void notify(int row, const QList<int> &roles);

    QList<Strip> m_strips;
};

} // namespace fourclip
