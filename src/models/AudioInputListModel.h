#pragma once

#include "AudioInputDevice.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Linhas de "De onde vem o som" no popover do canal: o aparelho que sumiu (se o canal usa um),
// a entrada padrão do sistema e os aparelhos do computador, cada um com o nível da escuta.
class AudioInputListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    // Pico a partir do qual o aparelho "tem som" (fala, música): acima do ruído de um cabo.
    static constexpr double SoundDb = -50.0;
    // Tempo para dizer "Com som agora" depois do último pico e "Sem som chegando" sem nenhum.
    static constexpr qint64 SoundHoldMs = 1500;
    static constexpr qint64 SilenceMs = 3000;

    enum Role {
        DeviceIdRole = Qt::UserRole + 1,
        NameRole,
        InputsRole,
        BuiltInRole,
        KindRole,      // Kind
        LevelDbRole,   // pico mais recente, em dBFS
        HasSoundRole,  // teve som há pouco ("Com som agora")
        SilentRole,    // SilenceMs sem som ("Sem som chegando")
    };

    enum Kind {
        KindDevice,
        KindDefault, // "Entrada padrão do sistema"; o nome é o do aparelho padrão agora
        KindMissing, // o aparelho do canal, que não está no computador agora
    };
    Q_ENUM(Kind)

    struct Row
    {
        AudioInputDevice device;
        Kind kind = KindDevice;
        double levelDb = -60.0;
        qint64 lastSoundMs = -1;
    };

    explicit AudioInputListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // `missing`: aparelho do canal que não está na lista (vazio se não há).
    void setDevices(const QList<AudioInputDevice> &devices, const AudioInputDevice &missing, qint64 nowMs);
    // Níveis de uma leitura da escuta; a linha padrão segue o aparelho padrão.
    void setLevels(const QList<AudioDeviceLevel> &levels, qint64 nowMs);
    // Os aparelhos com som sobem (depois das linhas do aparelho do canal e da padrão).
    void sortBySound();

    const QList<Row> &rows() const { return m_rows; }
    bool hasSound(const Row &row) const;

private:
    void applyLevel(Row &row, double db) const;
    static int rank(const Row &row);

    QList<Row> m_rows;
    qint64 m_nowMs = 0;
    qint64 m_sinceMs = 0; // quando a escuta começou
};

} // namespace fourclip
