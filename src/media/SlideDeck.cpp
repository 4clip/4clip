#include "SlideDeck.h"

#include "SlideCache.h"
#include "SlideFiles.h"
#include "SlidePageFolder.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QPdfDocument>
#include <QSaveFile>
#include <QStandardPaths>

namespace fourclip {
namespace SlideDeck {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(SlideDeck)
};

// Um PDF aberto e onde as páginas dele vão, em que tamanho.
struct Render
{
    QPdfDocument *document = nullptr;
    QString folder;
    QSize size;
};

// Pasta de cache que muda quando o arquivo, a data de modificação ou o tamanho mudam.
QString cacheFolder(const QString &pdfFile, QSize size)
{
    const QFileInfo info(pdfFile);
    const QByteArray key = QStringLiteral("%1|%2|%3x%4")
                               .arg(info.absoluteFilePath(), info.lastModified().toString(Qt::ISODateWithMs))
                               .arg(size.width())
                               .arg(size.height())
                               .toUtf8();
    const QString hash = QString::fromLatin1(QCryptographicHash::hash(key, QCryptographicHash::Sha1).toHex());
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/slides/") + hash;
}

// Página sobre fundo branco: PDFs costumam ter fundo transparente.
QImage renderPage(QPdfDocument &document, int page, QSize size)
{
    const QSize target = document.pagePointSize(page).scaled(QSizeF(size), Qt::KeepAspectRatio).toSize();
    QImage canvas(target, QImage::Format_RGB32);
    canvas.fill(Qt::white);
    QPainter painter(&canvas);
    painter.drawImage(0, 0, document.render(page, target));
    return canvas;
}

// Gravada inteira ou nada: outra thread pode estar gravando ou lendo a mesma página.
bool savePage(const QImage &image, const QString &path)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && image.save(&file, "PNG") && file.commit();
}

// Imagens que o próprio programa gravou ao converter a apresentação (PowerPoint do Windows).
QStringList convertedImages(const QString &file)
{
    if (!SlideFiles::isPresentation(file) || !QFileInfo::exists(file))
        return {};
    return SlidePageFolder::pages(SlideCache::pagesFolderFor(file));
}

// O PDF que se abre para `file`: ele mesmo, ou o convertido da apresentação (vazio enquanto
// ele não existe).
QString pdfOf(const QString &file)
{
    if (!SlideFiles::isPresentation(file))
        return file;
    const QString pdf = SlideCache::pdfFor(file);
    return QFileInfo::exists(file) && QFileInfo(pdf).size() > 0 ? pdf : QString();
}

// Desenha só as páginas que ainda não estão na pasta; vazio (e `error`) se uma não grava.
QStringList renderMissing(const Render &render, const RenderWatch &watch, QString *error)
{
    QStringList pages;
    const int total = render.document->pageCount();
    for (int page = 0; page < total; ++page) {
        if (watch.canceled && watch.canceled->load())
            return {};
        const QString path = SlidePageFolder::pagePath(render.folder, page);
        if (!QFileInfo::exists(path) && !savePage(renderPage(*render.document, page, render.size), path)
            && !QFileInfo::exists(path)) {
            *error = Text::tr("Não foi possível guardar a página %1 do PDF.").arg(page + 1);
            return {};
        }
        pages.append(path);
        if (watch.progress)
            watch.progress(page + 1, total);
    }
    return pages;
}

} // namespace

int pageCount(const QString &file)
{
    const QStringList images = convertedImages(file);
    if (!images.isEmpty())
        return int(images.size());
    const QString pdfFile = pdfOf(file);
    QPdfDocument document;
    return !pdfFile.isEmpty() && document.load(pdfFile) == QPdfDocument::Error::None ? document.pageCount() : 0;
}

QStringList renderPages(const QString &file, QSize size, QString *error, const RenderWatch &watch)
{
    const QStringList images = convertedImages(file);
    if (!images.isEmpty())
        return images;
    const QString pdfFile = pdfOf(file);
    if (pdfFile.isEmpty())
        return {}; // ainda sem arquivo ou ainda convertendo: não é falha
    QPdfDocument document;
    if (document.load(pdfFile) != QPdfDocument::Error::None) {
        *error = Text::tr("Não foi possível abrir o PDF: %1").arg(QFileInfo(file).fileName());
        return {};
    }

    const Render render {&document, cacheFolder(pdfFile, size), size};
    QDir().mkpath(render.folder);
    return renderMissing(render, watch, error);
}

} // namespace SlideDeck
} // namespace fourclip
