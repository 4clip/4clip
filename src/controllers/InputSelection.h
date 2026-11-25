#pragma once

#include "InputId.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QAbstractItemModel;

namespace fourclip {

class InputModel;

// Cartões selecionados na grade de inputs (Cmd-clique e Shift-clique), para arrastar vários
// de uma vez para uma aba ou para outra posição. É estado da tela, não do switcher: não muda
// preview nem program. A seleção é sempre um subconjunto dos cartões visíveis; quando a aba ou
// a busca escondem um cartão, ele sai da seleção.
//
// Criado no QML pela grade (InputSelection { inputs: App.inputs; visible: App.visibleInputs }).
class InputSelection : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(fourclip::InputModel *inputs READ inputs WRITE setInputs NOTIFY inputsChanged)
    Q_PROPERTY(QAbstractItemModel *visible READ visible WRITE setVisible NOTIFY visibleChanged)
    Q_PROPERTY(QList<int> ids READ ids NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    explicit InputSelection(QObject *parent = nullptr);

    InputModel *inputs() const { return m_inputs; }
    void setInputs(InputModel *inputs);
    QAbstractItemModel *visible() const { return m_visible; }
    void setVisible(QAbstractItemModel *visible);
    QList<int> ids() const { return m_ids; }
    int count() const { return int(m_ids.size()); }

    Q_INVOKABLE bool contains(int inputId) const { return m_ids.contains(inputId); }
    // Clique simples: limpa a seleção e passa a contar a faixa do Shift a partir daqui.
    Q_INVOKABLE void setAnchor(int inputId);
    // Cmd-clique: liga ou desliga um cartão.
    Q_INVOKABLE void toggle(int inputId);
    // Shift-clique: seleciona do último cartão clicado até este, na ordem visível.
    Q_INVOKABLE void extendTo(int inputId);
    Q_INVOKABLE void clear();
    // O que vai junto ao arrastar `inputId`: a seleção (na ordem da grade) se ele faz parte
    // dela; senão, só ele.
    Q_INVOKABLE QList<int> dragged(int inputId) const;
    // Passos {inputId, position} para InputsController::reorder, em ordem, ao soltar `moving`
    // na posição `dropIndex` dos cartões visíveis. Ver GridReorder.
    Q_INVOKABLE QVariantList reorderSteps(const QList<int> &moving, int dropIndex) const;

signals:
    void inputsChanged();
    void visibleChanged();
    void changed();

private:
    QList<InputId> visibleIds() const;
    QList<InputId> gridIds() const;
    void setIds(QList<InputId> ids);
    void keepVisibleOnly();

    QPointer<InputModel> m_inputs;
    QPointer<QAbstractItemModel> m_visible;
    QList<InputId> m_ids;
    InputId m_anchor = NoInput;
};

} // namespace fourclip
