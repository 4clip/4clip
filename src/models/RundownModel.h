#pragma once

#include "Rundown.h"

#include <QSet>

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;

// O que a tela destaca em cada item: no ar, em preview, a seguir e selecionado.
struct RundownMarks
{
    RundownItemId onAir = NoRundownItem;
    RundownItemId preview = NoRundownItem;
    RundownItemId next = NoRundownItem;
    QList<RundownItemId> selected;

    bool operator==(const RundownMarks &) const = default;
};

// Itens da programação em ordem, com o que o QML desenha: nome e número do input, duração,
// o pedaço do bloco (primeiro/último, nome, horário) e as marcas.
// Duração prevista: o tempo no ar do item, se marcado; senão a da mídia do input, se conhecida;
// senão a duração prevista do item (editável).
// Compacto: quando cabem só `fullCapacity` itens inteiros, ficam inteiros os mais perto do
// item no ar (ou em preview, ou do começo), preferindo os que vêm depois.
class RundownModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo RundownController")
    Q_PROPERTY(int fullCapacity READ fullCapacity WRITE setFullCapacity NOTIFY fullCapacityChanged)

public:
    enum Role {
        ItemIdRole = Qt::UserRole + 1,
        InputIdRole,
        NumberRole, // número do input na grade
        NameRole,
        KindRole,       // InputKind do input (o cartão desenha o ícone do tipo)
        DurationRole,   // texto "4:30"
        HasMediaRole,   // duração vem da mídia (não editável)
        BlockIdRole,    // NoBlock fora de bloco
        BlockNameRole,
        BlockTimeRole,  // "20:02–20:06"
        BlockFixedTimeRole, // hora marcada "20:00"; vazio sem hora marcada
        BlockLateRole,      // o que vem antes passa da hora marcada
        BlockAutoAdvanceRole,
        BlockFirstRole,
        BlockLastRole,
        BlockSizeRole,
        BlockFullCountRole, // itens do bloco que não estão compactos
        CompactRole,
        OnAirRole,
        PreviewRole,
        NextRole,
        SelectedRole,
        CueRole, // rótulo do pedido ao plugin ("Hino 15 · Castelo forte"); vazio no item comum
        StartTimeRole,     // início previsto "19:42"
        EndTimeRole,       // fim previsto "19:47"
        FixedTimeRole,     // hora marcada do item "18:00"; vazio sem hora marcada
        LateRole,          // o que vem antes passa da hora marcada do item
        AirLimitRole,      // tempo no ar "5:00"; vazio: fica até o operador trocar
        OverlayCountRole,  // canais de overlay que o item liga ao ir ao ar
        BlockEndTimeRole,  // hora de fim marcada do bloco "20:30"; vazio sem
        BlockOverrunRole,  // os itens do bloco passam da hora de fim
    };

    explicit RundownModel(const InputModel *inputs, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Leva as linhas à programação nova com inserções, remoções e movimentos (sem reset).
    void sync(const Rundown &rundown);
    void setMarks(const RundownMarks &marks);
    int fullCapacity() const { return m_fullCapacity; }
    void setFullCapacity(int capacity);
    QList<RundownItemId> order() const;

signals:
    void fullCapacityChanged();

private:
    struct Block
    {
        int first = 0;
        int last = 0;
    };

    void syncRows(const QList<RundownItem> &items);
    void placeAfterPredecessor(const QList<RundownItem> &items, int target);
    QList<RundownItemId> settledIds(const QList<RundownItem> &items) const;
    void refreshInputs();
    void refreshTiming();
    void refreshCompact();
    void emitRoles(const QList<int> &roles);
    int mediaDurationMs(InputId input) const;
    QVariant inputData(InputId input, int role) const;
    QVariant timingData(int row, int role) const;
    QVariant blockData(int row, int role) const;
    Block blockRange(int row) const;

    const InputModel *m_inputs = nullptr;
    Rundown m_rundown;
    QList<int> m_durationsMs;
    QList<qint64> m_startsMs; // desde a hora de início
    QSet<RundownBlockId> m_lateBlocks;
    QSet<RundownItemId> m_lateItems;
    QSet<RundownBlockId> m_overrunBlocks;
    QList<bool> m_compact;
    RundownMarks m_marks;
    int m_fullCapacity = 1000;
};

} // namespace fourclip
