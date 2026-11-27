#pragma once

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Quais faixas de input o mixer mostra (o "Todos ▾" do grupo INPUTS). Uma faixa no ar nunca
// some: com "Só no ar ou em preview" ela fica.
class InputStripFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    enum Mode {
        AllWithSound,   // todos os inputs com som (padrão)
        OnAirOrPreview, // só os que estão no ar ou em preview
        NoStrips,       // nenhum: o mixer fica só com os canais
    };
    Q_ENUM(Mode)

    explicit InputStripFilterModel(QObject *parent = nullptr);

    Mode mode() const { return m_mode; }
    void setMode(Mode mode);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    Mode m_mode = AllWithSound;
};

} // namespace fourclip
