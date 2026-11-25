#pragma once

#include "SmartTabs.h"

#include <QAbstractListModel>
#include <QList>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;

// Abas inteligentes que aparecem agora (App.smartTabs): com o interruptor ligado, uma por
// categoria de SmartTabs que tem algum input, na ordem das categorias, com a contagem. Os
// papéis têm os nomes do GroupModel (key, label, dotColor, count): as telas desenham as duas
// listas com o mesmo delegate. Abas entram e saem com inserção e remoção, nunca reset.
class SmartTabModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)

public:
    enum Role {
        KeyRole = Qt::UserRole + 1,
        LabelRole,
        ColorRole,
        CountRole,
    };

    explicit SmartTabModel(InputModel *inputs, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    // A aba inteligente `key` está na tela?
    bool contains(const QString &key) const;
    // O idioma mudou: os rótulos são traduzidos aqui.
    void retranslate();

signals:
    void enabledChanged();
    // Abas entraram ou saíram (a grade volta para "Todos" se a aberta sumiu).
    void tabsChanged();

private:
    void sync();
    void removeUnwanted(const QList<SmartTabs::Category> &wanted);
    void insertMissing(const QList<SmartTabs::Category> &wanted);

    QPointer<InputModel> m_inputs;
    QList<SmartTabs::Category> m_tabs;
    bool m_enabled = false;
};

} // namespace fourclip
