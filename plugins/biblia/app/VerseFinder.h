#pragma once

#include "LoadedVersions.h"
#include "VerseSearchModel.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip::biblia {

// Busca por palavra ("Por palavra" do mockup AddBible) na versão escolhida, sem internet
// (VerseSearch do pacote em memória). Espera DelayMs depois da última tecla antes de buscar;
// até VerseSearch::MaxResults resultados, com hasMore quando havia mais. Cada formulário ou
// janela cria o seu e liga `library` ao `controller.library` (LoadedVersions).
class VerseFinder : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QObject *library READ library WRITE setLibrary NOTIFY libraryChanged)
    Q_PROPERTY(QString versionId READ versionId WRITE setVersionId NOTIFY versionIdChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(fourclip::biblia::VerseSearchModel *results READ results CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY resultsChanged)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY resultsChanged)

public:
    static constexpr int DelayMs = 250;

    explicit VerseFinder(QObject *parent = nullptr);

    QObject *library() const { return m_library; }
    void setLibrary(QObject *library);
    QString versionId() const { return m_version; }
    void setVersionId(const QString &id);
    QString query() const { return m_query; }
    void setQuery(const QString &query);
    VerseSearchModel *results() const { return m_results; }
    int count() const { return m_results->count(); }
    bool hasMore() const { return m_hasMore; }

    // {version, book, chapter, start, end, verse} do resultado; vazio se a linha não existe.
    Q_INVOKABLE QVariantMap passageAt(int row) const;

signals:
    void libraryChanged();
    void versionIdChanged();
    void queryChanged();
    void resultsChanged();

private:
    void search();
    void versionArrived(const QString &id);

    QPointer<LoadedVersions> m_library;
    QString m_version;
    QString m_query;
    VerseSearchModel *m_results = nullptr;
    QTimer m_delay;
    bool m_hasMore = false;
};

} // namespace fourclip::biblia
