#pragma once

#include "Project.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Canais do mixer: configuração (do projeto) + níveis medidos em tempo real (do motor) + de onde
// vem o som (AudioInputWatch). O QML fala pela linha; o motor e o roteamento, pelo id do canal.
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
        ChannelIdRole,
        DeviceRole,       // id do aparelho ("default": a entrada do sistema)
        DeviceNameRole,   // nome do aparelho agora (vazio se não se sabe)
        DeviceInputsRole, // entradas do aparelho (o "1-2" da linha de origem)
        DeviceBuiltInRole, // o microfone do próprio computador
        SourceStateRole,  // SourceState
    };

    // De onde vem o som do canal, para a linha de origem na faixa.
    enum SourceState {
        SourceReady,        // aparelho presente
        SourceDisconnected, // estava presente e sumiu (cabo USB, interface desligada)
        SourceNotFound,     // não estava neste computador ao abrir o preset
        SourceNoPermission, // o sistema não deixa o 4clip ouvir o microfone
    };
    Q_ENUM(SourceState)

    // O que o AudioInputWatch sabe do aparelho de um canal.
    struct Source
    {
        QString deviceName;
        int deviceInputs = 2;
        bool builtIn = false;
        SourceState state = SourceReady;

        bool operator==(const Source &) const = default;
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
    int rowOf(AudioChannelId id) const; // -1 se não existe
    AudioChannelId idAt(int row) const;
    AudioChannel channel(int row) const;
    // Linha do Master; -1 se o projeto não tem.
    int masterRow() const;

    // Canal novo (ou que volta pelo Desfazer) na linha `row`; o Master continua o primeiro.
    void insertChannel(int row, const AudioChannel &channel);
    void removeChannel(AudioChannelId id);
    void setName(AudioChannelId id, const QString &name);
    void setDevice(AudioChannelId id, const QString &device);
    void setSource(AudioChannelId id, const Source &source);

    // Para onde o canal vai (sem verificar buses ativos: isso é do AudioRouting).
    AudioMixes::Mask mixes(int row) const;
    void setMixes(int row, AudioMixes::Mask mixes);

    Q_INVOKABLE void setVolume(int row, double db);
    Q_INVOKABLE void toggleMute(int row);
    void setMuted(int row, bool muted);

public slots:
    void setLevels(AudioChannelId channel, double leftDb, double rightDb);

signals:
    // Mudanças feitas pelo operador, para o motor aplicar (pelo id do canal).
    void volumeChanged(AudioChannelId channel, double db);
    void muteChanged(AudioChannelId channel, bool muted);
    void mixesChanged(AudioChannelId channel, int mixes); // AudioMixes::Mask

private:
    struct Strip
    {
        AudioChannel channel;
        Source source;
        double levelLeftDb = MinDb;
        double levelRightDb = MinDb;
    };

    QVariant sourceData(const Strip &strip, int role) const;
    void notify(int row, const QList<int> &roles);

    QList<Strip> m_strips;
};

} // namespace fourclip
