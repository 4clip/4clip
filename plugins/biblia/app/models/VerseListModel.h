#pragma once

#include "BibleTypes.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip::biblia {

// Versículos do capítulo escolhido no seletor (BiblePicker): número, texto, se está na faixa
// escolhida e se é o atual (o da prévia). Trocar de capítulo refaz a lista; mudar a faixa ou o
// atual só avisa (dataChanged) as linhas afetadas, com os papéis inRange e current.
class VerseListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo BiblePicker")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        NumberRole = Qt::UserRole + 1, // 28 (o primeiro número do registro)
        LabelRole,                     // "28–29"
        TextRole,
        BlankRole,                     // registro sem texto nesta versão (não clicável)
        InRangeRole,
        CurrentRole,
    };

    explicit VerseListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_verses.size()); }
    const QList<Verse> &verses() const { return m_verses; }

    // Lista igual: nada muda (a faixa continua).
    void setVerses(const QList<Verse> &verses);
    // Faixa start–end (inclusive) e versículo atual; 0 = nenhum.
    void setRange(int start, int end, int current);

signals:
    void countChanged();

private:
    bool inRange(const Verse &verse) const { return m_start > 0 && verse.number >= m_start && verse.end <= m_end; }
    bool isCurrent(const Verse &verse) const { return m_current > 0 && verse.contains(m_current); }

    QList<Verse> m_verses;
    int m_start = 0;
    int m_end = 0;
    int m_current = 0;
};

} // namespace fourclip::biblia
