#include "StreamUrl.h"

#include "SrtAddress.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>
#include <array>
#include <utility>

namespace fourclip::StreamUrl {

namespace {

constexpr int MinPassphraseLength = 10; // limites do libsrt
constexpr int MaxPassphraseLength = 79;
constexpr int MaxPort = 65535;

// Tabela (dados, não lógica): esquema → protocolo e o nome que o operador vê.
struct Scheme
{
    const char *scheme;
    Protocol protocol;
    const char *name;
};

constexpr std::array Schemes{
    Scheme{"srt", Protocol::Srt, "SRT"},       Scheme{"rtmp", Protocol::Rtmp, "RTMP"},
    Scheme{"rtmps", Protocol::Rtmp, "RTMPS"},  Scheme{"rtsp", Protocol::Rtsp, "RTSP"},
    Scheme{"http", Protocol::Http, "HTTP"},    Scheme{"https", Protocol::Http, "HTTPS"},
    Scheme{"rist", Protocol::Rist, "RIST"},    Scheme{"udp", Protocol::Udp, "UDP"},
};

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(StreamUrl)
};

const Scheme *schemeOf(const QString &url)
{
    const QString scheme = QUrl(url).scheme().toLower();
    const auto it = std::find_if(Schemes.cbegin(), Schemes.cend(),
                                 [&scheme](const Scheme &each) { return scheme == QLatin1String(each.scheme); });
    return it != Schemes.cend() ? &*it : nullptr;
}

bool hasControlCharacter(const QString &text)
{
    return std::any_of(text.cbegin(), text.cend(), [](QChar each) { return each.category() == QChar::Other_Control; });
}

QString passphraseProblem(const QString &passphrase)
{
    if (passphrase.isEmpty())
        return {};
    // O libsrt mede em bytes (UTF-8): letra com acento ou emoji conta mais de um.
    const qsizetype bytes = passphrase.toUtf8().size();
    if (bytes < MinPassphraseLength || bytes > MaxPassphraseLength)
        return Text::tr("A senha do SRT precisa ter de 10 a 79 caracteres (letras com acento contam como 2).");
    if (hasControlCharacter(passphrase))
        return Text::tr("A senha do SRT não pode ter quebra de linha nem tabulação.");
    return {};
}

QString srtProblem(const StreamSource &source, const QUrl &url, const QString &passphrase)
{
    if (url.port() <= 0 || url.port() > MaxPort)
        return Text::tr("Falta a porta no endereço SRT (ex.: srt://192.168.0.20:9000).");
    if (source.srtMode == StreamSource::SrtMode::Caller && SrtAddress::isAnyInterface(url.host()))
        return Text::tr("No modo caller, informe o computador do outro lado (ex.: srt://192.168.0.20:9000).");
    if (source.latencyMs < StreamSource::MinLatencyMs || source.latencyMs > StreamSource::MaxLatencyMs)
        return Text::tr("A latência do SRT vai de %1 a %2 ms.")
            .arg(StreamSource::MinLatencyMs)
            .arg(StreamSource::MaxLatencyMs);
    if (QUrlQuery(url).hasQueryItem(QStringLiteral("passphrase")))
        return Text::tr("Tire a senha do endereço e use o campo Senha: no endereço ela iria para o preset.");
    return passphraseProblem(passphrase);
}

// UDP e RIST podem só escutar ("udp://@:1234"); os outros precisam de um servidor.
bool needsHost(Protocol protocol)
{
    return protocol != Protocol::Udp && protocol != Protocol::Rist;
}

bool isHls(const QUrl &url)
{
    return url.path().endsWith(QLatin1String(".m3u8"), Qt::CaseInsensitive);
}

} // namespace

Protocol protocolOf(const QString &url)
{
    const Scheme *scheme = schemeOf(url);
    return scheme ? scheme->protocol : Protocol::Unknown;
}

QString protocolName(const QString &url)
{
    const Scheme *scheme = schemeOf(url);
    if (!scheme)
        return {};
    if (scheme->protocol == Protocol::Http && isHls(QUrl(url)))
        return QStringLiteral("HLS");
    return QString::fromLatin1(scheme->name);
}

QString problem(const StreamSource &source, const QString &passphrase)
{
    if (source.url.isEmpty())
        return Text::tr("Cole o endereço do stream (srt://, rtmp://, https://…m3u8).");
    const QUrl url(source.url, QUrl::StrictMode);
    const Protocol protocol = protocolOf(source.url);
    if (!url.isValid() || protocol == Protocol::Unknown)
        return Text::tr("Endereço não reconhecido. Use srt://, rtmp://, rtmps://, rtsp://, rist://, udp:// "
                        "ou http(s):// (HLS .m3u8).");
    if (protocol == Protocol::Srt)
        return srtProblem(source, url, passphrase);
    if (needsHost(protocol) && url.host().isEmpty())
        return Text::tr("Falta o servidor no endereço (ex.: rtmp://servidor/live/chave).");
    return {};
}

QString label(const StreamSource &source)
{
    const QUrl url(source.url);
    const QString name = protocolName(source.url);
    if (name.isEmpty())
        return {};
    if (protocolOf(source.url) == Protocol::Srt && source.srtMode == StreamSource::SrtMode::Listener) {
        const QString host = listenerHost(source);
        return host.isEmpty() ? Text::tr("SRT · recebe na porta %1").arg(url.port())
                              : Text::tr("SRT · recebe em %1, porta %2").arg(host).arg(url.port());
    }
    const QString host = url.port() > 0 ? QStringLiteral("%1:%2").arg(url.host()).arg(url.port()) : url.host();
    return host.isEmpty() ? name : QStringLiteral("%1 · %2").arg(name, host);
}

QString redacted(const QString &url)
{
    const QUrl parsed(url);
    if (!parsed.isValid() || parsed.scheme().isEmpty())
        return QStringLiteral("(endereço inválido)");
    const QString port = parsed.port() > 0 ? QStringLiteral(":%1").arg(parsed.port()) : QString();
    return QStringLiteral("%1://%2%3").arg(parsed.scheme(), parsed.host(), port);
}

QString redactAll(const QString &text)
{
    static const QRegularExpression Address(QStringLiteral(R"([A-Za-z][A-Za-z0-9+.-]*://[^\s'"]+)"));
    QString result;
    qsizetype from = 0;
    for (const QRegularExpressionMatch &match : Address.globalMatch(text)) {
        result += text.mid(from, match.capturedStart() - from);
        const QString address = match.captured();
        result += protocolOf(address) == Protocol::Unknown ? address : redacted(address);
        from = match.capturedEnd();
    }
    return from == 0 ? text : result + text.mid(from);
}

int listenerPort(const StreamSource &source)
{
    const QUrl url(source.url);
    switch (protocolOf(source.url)) {
    case Protocol::Srt: return source.srtMode == StreamSource::SrtMode::Listener ? url.port() : -1;
    // "udp://@:5000" e "rist://@:5000" abrem a porta local, como o SRT listener (todos UDP).
    case Protocol::Udp:
    case Protocol::Rist: return SrtAddress::isAnyInterface(url.host()) ? url.port() : -1;
    default: return -1;
    }
}

QString listenerHost(const StreamSource &source)
{
    if (protocolOf(source.url) != Protocol::Srt || listenerPort(source) <= 0)
        return {};
    return SrtAddress::listenHostOf(source.url);
}

const Input *portTakenBy(const Input &input, const QList<Input> &inputs)
{
    const int port = input.kind == InputKind::Stream ? listenerPort(StreamSource::fromSettings(input.settings)) : -1;
    if (port <= 0)
        return nullptr;
    for (const Input &other : inputs) {
        if (other.id != input.id && other.kind == InputKind::Stream
            && listenerPort(StreamSource::fromSettings(other.settings)) == port)
            return &other;
    }
    return nullptr;
}

int freeListenerPort(int from, const QList<Input> &inputs, const std::function<bool(int)> &busyElsewhere)
{
    int port = from;
    const auto taken = [&inputs, &busyElsewhere](int candidate) {
        return std::any_of(inputs.cbegin(), inputs.cend(),
                           [candidate](const Input &input) {
                               return input.kind == InputKind::Stream
                                      && listenerPort(StreamSource::fromSettings(input.settings)) == candidate;
                           })
               || (busyElsewhere && busyElsewhere(candidate));
    };
    while (port < MaxPort && taken(port))
        ++port;
    return port;
}

QString withPort(const QString &url, int port)
{
    QUrl parsed(url);
    parsed.setPort(port);
    return parsed.toString(QUrl::FullyEncoded);
}

QString listenerUrl(int port)
{
    return QStringLiteral("srt://0.0.0.0:%1").arg(port);
}

int portOf(const QString &url)
{
    return QUrl(url).port();
}

QString hostOf(const QString &url)
{
    return QUrl(url).host();
}

} // namespace fourclip::StreamUrl
