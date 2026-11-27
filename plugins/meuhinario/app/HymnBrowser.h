#pragma once

#include "HymnSource.h"

#include <QHash>
#include <QObject>
#include <QTimer>
#include <QVariantList>

namespace fourclip::meuhinario {

// Busca da janela Hinário: hinos do cache (funciona sem internet) mais, com conta e internet,
// os da busca do Meu Hinário. `hymnal`: 0 = todos, -1 = favoritos, > 0 = um hinário.
class HymnBrowser : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(int hymnal READ hymnal WRITE setHymnal NOTIFY queryChanged)
    // [{id, number, name, hymnalName, hymnalDescription, blocks}]
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    Q_PROPERTY(bool searchingOnline READ searchingOnline NOTIFY resultsChanged)
    // Hino aberto: {id, number, name, hymnalName, stanzas: [{tag, chorus, preview}]}; vazio se nenhum.
    Q_PROPERTY(QVariantMap opened READ opened NOTIFY openedChanged)

public:
    HymnBrowser(HymnSource *source, MeuHinarioClient *client, LibraryStore *store, QObject *parent = nullptr);

    QString query() const { return m_query; }
    void setQuery(const QString &query);
    int hymnal() const { return m_hymnal; }
    void setHymnal(int hymnal);
    QVariantList results() const { return m_results; }
    bool searchingOnline() const { return m_searchingOnline; }
    QVariantMap opened() const { return m_opened; }

    Q_INVOKABLE void open(int hymnId);
    // O cache mudou (sincronização): refaz a busca local.
    Q_INVOKABLE void refresh();

    static QVariantList stanzasOf(const Hymn &hymn);
    static QVariantMap describe(const Hymn &hymn);

signals:
    void queryChanged();
    void resultsChanged();
    void openedChanged();

private:
    void searchLocal();
    void searchOnline();
    void publish(const QList<Hymn> &hymns);
    QHash<int, QString> hymnalDescriptions() const;

    HymnSource *m_source = nullptr;
    MeuHinarioClient *m_client = nullptr;
    LibraryStore *m_store = nullptr;
    QString m_query;
    int m_hymnal = 0;
    QList<Hymn> m_local;
    QHash<int, Hymn> m_online;
    QVariantList m_results;
    QVariantMap m_opened;
    bool m_searchingOnline = false;
    QTimer m_onlineDelay;
    int m_round = 0;
};

} // namespace fourclip::meuhinario
