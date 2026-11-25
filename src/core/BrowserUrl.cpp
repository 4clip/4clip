#include "BrowserUrl.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QRegularExpression>

namespace fourclip::BrowserUrl {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(BrowserUrl)
};

bool isWeb(const QUrl &url)
{
    return url.scheme() == QLatin1String("http") || url.scheme() == QLatin1String("https");
}

// "[PORTA]", "[ID-DA-LIVE]", "[SITE-DA-IGREJA]" dos atalhos prontos: maiúsculas, dígitos e
// hífen. Não confunde com IPv6 ("[::1]", que tem dois-pontos) nem com colchetes de query, que
// costumam vir em minúsculas ("?filtro[nome]=x").
QString placeholderIn(const QString &typed)
{
    static const QRegularExpression placeholder(QStringLiteral("\\[[A-ZÀ-Þ][A-ZÀ-Þ0-9_\\-]*\\]"));
    return placeholder.match(typed).captured();
}

// http://absolute/<caminho> é a rota interna do obs-browser para arquivos locais: passaria por
// fora da conferência do arquivo. Página deste computador vem por file://.
bool isInternalRoute(const QUrl &url)
{
    return url.host() == QLatin1String("absolute");
}

QString fileProblem(const QUrl &url)
{
    const QFileInfo file(url.toLocalFile());
    if (!file.isFile())
        return Text::tr("Arquivo não encontrado: %1")
            .arg(file.fileName().isEmpty() ? url.toLocalFile() : file.fileName());
    return {};
}

} // namespace

QUrl resolved(const QString &typed)
{
    const QString text = typed.trimmed();
    if (text.isEmpty())
        return {};
    if (text.startsWith(QLatin1Char('/')))
        return QUrl::fromLocalFile(text);
    if (text.contains(QStringLiteral("://")) || text.startsWith(QLatin1String("file:"), Qt::CaseInsensitive))
        return QUrl(text, QUrl::TolerantMode);
    return QUrl::fromUserInput(text);
}

QString problem(const QString &typed)
{
    if (typed.trimmed().isEmpty())
        return Text::tr("Digite o endereço da página.");
    if (const QString placeholder = placeholderIn(typed); !placeholder.isEmpty())
        return Text::tr("Troque %1 no endereço pelo valor de verdade (por exemplo, o número da porta).")
            .arg(placeholder);
    const QUrl url = resolved(typed);
    if (!url.isValid())
        return Text::tr("Endereço inválido. Confira o que foi digitado.");
    if (url.isLocalFile())
        return fileProblem(url);
    if (!isWeb(url))
        return Text::tr("Use um endereço http://, https:// ou file:// (página deste computador).");
    if (url.host().isEmpty())
        return Text::tr("Falta o servidor no endereço, como em http://localhost:3000.");
    if (isInternalRoute(url))
        return Text::tr("Para uma página deste computador, use file:// ou o caminho do arquivo.");
    return {};
}

QString label(const QString &typed)
{
    const QUrl url = resolved(typed);
    if (!url.isValid())
        return {};
    if (url.isLocalFile())
        return QFileInfo(url.toLocalFile()).fileName();
    return url.port() > 0 ? QStringLiteral("%1:%2").arg(url.host()).arg(url.port()) : url.host();
}

QString localFile(const QString &typed)
{
    const QUrl url = resolved(typed);
    return url.isLocalFile() ? url.toLocalFile() : QString();
}

} // namespace fourclip::BrowserUrl
