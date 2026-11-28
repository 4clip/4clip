#include "SlideDeck.h"

#include "SlideFiles.h"
#include "SlidePdfCache.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QPdfDocument>
#include <QStandardPaths>

namespace fourclip {
namespace SlideDeck {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(SlideDeck)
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

QString pagePath(const QString &folder, int page)
{
    return QStringLiteral("%1/page-%2.png").arg(folder).arg(page + 1, 3, 10, QLatin1Char('0'));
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

} // namespace

int pageCount(const QString &file)
{
    const QString pdfFile = SlidePdfCache::resolve(file);
    QPdfDocument document;
    return !pdfFile.isEmpty() && document.load(pdfFile) == QPdfDocument::Error::None ? document.pageCount() : 0;
}

QStringList renderPages(const QString &file, QSize size, QString *error)
{
    if (file.isEmpty() || (SlideFiles::isPresentation(file) && !SlidePdfCache::isReady(file)))
        return {}; // ainda sem arquivo ou ainda convertendo: não é falha
    const QString pdfFile = SlideFiles::isPdf(file) ? file : SlidePdfCache::pdfFor(file);
    QPdfDocument document;
    if (document.load(pdfFile) != QPdfDocument::Error::None) {
        *error = Text::tr("Não foi possível abrir o PDF: %1").arg(QFileInfo(file).fileName());
        return {};
    }

    const QString folder = cacheFolder(pdfFile, size);
    QDir().mkpath(folder);

    QStringList pages;
    for (int page = 0; page < document.pageCount(); ++page) {
        const QString path = pagePath(folder, page);
        if (!QFileInfo::exists(path) && !renderPage(document, page, size).save(path)) {
            *error = Text::tr("Não foi possível guardar a página %1 do PDF.").arg(page + 1);
            return {};
        }
        pages.append(path);
    }
    return pages;
}

} // namespace SlideDeck
} // namespace fourclip
