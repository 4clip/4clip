#pragma once

#include "BibleTypes.h"
#include "BookListModel.h"
#include "LoadedVersions.h"
#include "VerseListModel.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <memory>

namespace fourclip::biblia {

// Seleção de uma passagem (versão, livro, capítulo, faixa e o versículo atual), como o bloco
// "Versão / Livro / Capítulo / Do vers. / Até o" do mockup AddBible. Cada formulário, aba ou
// janela cria o seu e liga `library` ao `controller.library` (LoadedVersions). Só lê as versões
// (pede a carga da escolhida); nunca muda a leitura do preset.
//
// Regras do mockup: trocar de livro vai ao capítulo 1 e à faixa 1–1; trocar de capítulo, à faixa
// 1–1; trocar de versão mantém livro, capítulo e faixa se existirem nela. Faixas são encaixadas
// (PassageRules::snap: 28 em 28–29 vira 28–29, bordas sem texto andam para dentro). Clicar num
// versículo da faixa o torna o atual; fora dela, a faixa vira só ele.
class BiblePicker : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QObject *library READ library WRITE setLibrary NOTIFY libraryChanged)
    Q_PROPERTY(QString versionId READ versionId WRITE setVersionId NOTIFY changed)
    Q_PROPERTY(QString bookCode READ bookCode WRITE setBookCode NOTIFY changed)
    Q_PROPERTY(int chapter READ chapter WRITE setChapter NOTIFY changed)
    Q_PROPERTY(int start READ start WRITE setStart NOTIFY changed)
    Q_PROPERTY(int end READ end WRITE setEnd NOTIFY changed)
    Q_PROPERTY(int current READ current WRITE setCurrent NOTIFY changed)
    Q_PROPERTY(fourclip::biblia::BookListModel *books READ books CONSTANT)
    Q_PROPERTY(fourclip::biblia::VerseListModel *verses READ verses CONSTANT)
    Q_PROPERTY(QVariantList chapters READ chapters NOTIFY changed) // números dos capítulos do livro
    Q_PROPERTY(int chapterCount READ chapterCount NOTIFY changed)
    Q_PROPERTY(int verseCount READ verseCount NOTIFY changed) // registros com texto no capítulo
    Q_PROPERTY(QString bookName READ bookName NOTIFY changed)
    Q_PROPERTY(QString reference READ reference NOTIFY changed)               // "Salmos 23:1–3"
    Q_PROPERTY(QString compactReference READ compactReference NOTIFY changed) // "Sl 23:1–3"
    Q_PROPERTY(bool valid READ valid NOTIFY changed)
    Q_PROPERTY(bool loading READ loading NOTIFY changed)
    Q_PROPERTY(QString referenceHint READ referenceHint NOTIFY changed) // "Entendido: Salmos 23:1–3"
    Q_PROPERTY(bool referenceError READ referenceError NOTIFY changed)

public:
    explicit BiblePicker(QObject *parent = nullptr);

    QObject *library() const { return m_library; }
    void setLibrary(QObject *library);
    QString versionId() const { return m_selection.version; }
    void setVersionId(const QString &id);
    QString bookCode() const { return m_selection.book; }
    void setBookCode(const QString &code);
    int chapter() const { return m_selection.chapter; }
    void setChapter(int chapter);
    int start() const { return m_selection.start; }
    void setStart(int start);
    int end() const { return m_selection.end; }
    void setEnd(int end);
    int current() const { return m_selection.current; }
    void setCurrent(int verse);
    BookListModel *books() const { return m_books; }
    VerseListModel *verses() const { return m_verses; }
    QVariantList chapters() const;
    int chapterCount() const;
    int verseCount() const;
    QString bookName() const;
    QString reference() const;
    QString compactReference() const;
    bool valid() const;
    bool loading() const;
    QString referenceHint() const { return m_hint; }
    bool referenceError() const { return m_error; }

    // Referência digitada ("Sl 23.1-3"): true e a seleção muda; false e referenceError.
    Q_INVOKABLE bool goTo(const QString &text);
    Q_INVOKABLE void pickVerse(int number);
    // {version, book, chapter, start, end, verse}; vazio se a seleção não vale.
    Q_INVOKABLE QVariantMap passage() const;

signals:
    void libraryChanged();
    void changed();

private:
    struct Selection
    {
        QString version;
        QString book;
        int chapter = 0;
        int start = 0;
        int end = 0;
        int current = 0;

        bool operator==(const Selection &) const = default;
    };

    // O que o QML vê; `changed` só sai quando isto muda.
    struct Snapshot
    {
        Selection selection;
        QString hint;
        bool error = false;
        bool loaded = false;
        bool loading = false;

        bool operator==(const Snapshot &) const = default;
    };

    std::shared_ptr<const LoadedVersion> package() const;
    const Book *currentBook() const;
    void versionArrived(const QString &id);
    void adaptToVersion();
    void showChapter(int start, int end);
    bool applyRange(int start, int end);
    void clearHint();
    void notify();

    QPointer<LoadedVersions> m_library;
    BookListModel *m_books = nullptr;
    VerseListModel *m_verses = nullptr;
    Selection m_selection;
    QString m_hint;
    bool m_error = false;
    Snapshot m_notified;
};

} // namespace fourclip::biblia
