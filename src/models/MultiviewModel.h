#pragma once

#include "AudioMixes.h"
#include "Multiview.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Um quadro do multiview, já resolvido pelo MultiviewController.
struct MultiviewCell
{
    enum class Tally { None, Program, Preview };

    OutputSource source;      // None também quando o input do quadro foi apagado
    MultiviewCellRect rect;
    int inputNumber = 0;      // número do input na grade (0 se não é input)
    QString name;             // nome do input
    Tally tally = Tally::None;
    bool meter = false; // mostra o medidor de áudio (opção ligada e a fonte pode ter som)
    bool muted = false; // o input do quadro está mudo: o medidor esmaece

    bool operator==(const MultiviewCell &) const = default;
};

// Quadros do multiview, para a prévia nas Configurações e para a janela do multiview.
class MultiviewModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    enum Role {
        NumberRole = Qt::UserRole + 1, // 1 em diante
        SourceKeyRole,
        SourceKindRole, // "program" | "preview" | "input" | "none"
        InputIdRole,
        InputNumberRole,
        NameRole,
        TallyRole, // "program" | "preview" | ""
        ColumnRole,
        RowRole,
        ColumnSpanRole,
        RowSpanRole,
        MeterRole,
        MutedRole,
        LevelLeftRole, // dBFS (AudioVolume::MinDb a 0); muda ~20 vezes por segundo
        LevelRightRole,
    };
    Q_ENUM(Role)

    explicit MultiviewModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Mesmo número de quadros: avisa só os papéis que mudaram (os níveis ficam). Outro layout:
    // lista nova, com os níveis em silêncio.
    void setCells(const QList<MultiviewCell> &cells);
    const QList<MultiviewCell> &cells() const { return m_cells; }
    // Nível do medidor de um quadro; avisa só os dois papéis de nível, e só quando muda.
    // Linha inválida: ignorada.
    void setLevels(int row, double leftDb, double rightDb);

private:
    struct Level
    {
        double left = AudioVolume::MinDb;
        double right = AudioVolume::MinDb;
        bool operator==(const Level &) const = default;
    };

    static QVariant value(const MultiviewCell &cell, int index, int role);
    // Papéis que vêm do quadro (todos menos os níveis).
    QList<int> cellRoles() const;

    QList<MultiviewCell> m_cells;
    QList<Level> m_levels; // um por quadro, fora de MultiviewCell: muda o tempo todo
};

} // namespace fourclip
