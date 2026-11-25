#include "S3Config.h"

#include <QCoreApplication>
#include <QHostAddress>

namespace fourclip {

namespace {

const QString EndpointKey = QStringLiteral("endpoint");
const QString BucketKey = QStringLiteral("bucket");
const QString RegionKey = QStringLiteral("region");
const QString PrefixKey = QStringLiteral("prefix");
const QString AccessKeyKey = QStringLiteral("accessKey");
const QString AddressingKey = QStringLiteral("addressing");
const QString DefaultRegion = QStringLiteral("us-east-1");

// Pasta remota das gravações sem preset. É caminho no balde, não texto de tela: fica igual em
// qualquer idioma, senão trocar o idioma dividiria as gravações em duas pastas.
const QString NoPresetFolder = QStringLiteral("Sem preset");

CloudMessage message(const char *text)
{
    return CloudMessage::of("S3Config", text);
}

// http só sai da rede da igreja se o servidor estiver nela (MinIO local): na internet, as
// gravações e os pedidos assinados iriam em texto claro.
bool isLocalHost(const QString &host)
{
    const QHostAddress address(host);
    if (address.isNull())
        return host == u"localhost" || host.endsWith(QLatin1String(".localhost"))
            || host.endsWith(QLatin1String(".local"));
    return address.isLoopback() || address.isPrivateUse() || address.isLinkLocal() || address.isUniqueLocalUnicast();
}

bool isAwsHost(const QString &host)
{
    return host.endsWith(QLatin1String(".amazonaws.com"));
}

// Partes vazias saem (barras repetidas, barra no começo ou no fim).
QString cleanPath(const QString &path)
{
    return path.split(QLatin1Char('/'), Qt::SkipEmptyParts).join(QLatin1Char('/'));
}

QString addressingName(S3Config::Addressing addressing)
{
    switch (addressing) {
    case S3Config::Addressing::Path: return QStringLiteral("path");
    case S3Config::Addressing::VirtualHost: return QStringLiteral("virtual");
    case S3Config::Addressing::Auto: break;
    }
    return QStringLiteral("auto");
}

S3Config::Addressing addressingFrom(const QString &name)
{
    if (name == u"path")
        return S3Config::Addressing::Path;
    if (name == u"virtual")
        return S3Config::Addressing::VirtualHost;
    return S3Config::Addressing::Auto;
}

} // namespace

QString S3Config::effectiveRegion() const
{
    return region.trimmed().isEmpty() ? DefaultRegion : region.trimmed();
}

QUrl S3Config::endpointUrl() const
{
    const QString text = endpoint.trimmed();
    if (text.isEmpty())
        return QUrl(QStringLiteral("https://s3.%1.amazonaws.com").arg(effectiveRegion()));
    // Sem esquema (como o B2, o R2 e o Wasabi mostram o endereço), https: nunca http sozinho.
    const QString withScheme = text.contains(QLatin1String("://")) ? text : QStringLiteral("https://") + text;
    const QUrl url = QUrl::fromUserInput(withScheme);
    return url.adjusted(QUrl::RemovePath | QUrl::RemoveQuery | QUrl::RemoveFragment | QUrl::RemoveUserInfo);
}

bool S3Config::usesPathStyle() const
{
    if (addressing != Addressing::Auto)
        return addressing == Addressing::Path;
    // Balde com ponto quebra o certificado *.s3.amazonaws.com; fora da AWS (IP, MinIO local,
    // outros provedores) o caminho funciona em todos.
    return !isAwsHost(endpointUrl().host()) || bucket.contains(QLatin1Char('.'));
}

QUrl S3Config::objectUrl(const QString &key) const
{
    QUrl url = endpointUrl();
    const QString cleanKey = cleanPath(key);
    if (usesPathStyle()) {
        url.setPath(QLatin1Char('/') + bucket + (cleanKey.isEmpty() ? QString() : QLatin1Char('/') + cleanKey));
        return url;
    }
    url.setHost(bucket + QLatin1Char('.') + url.host());
    url.setPath(QLatin1Char('/') + cleanKey);
    return url;
}

QString S3Config::objectKey(const QString &fileName, const QString &presetName, const QDateTime &recordedAt) const
{
    QString folder = prefix;
    QString preset = presetName.trimmed();
    preset.replace(QLatin1Char('/'), QLatin1Char('-'));
    folder.replace(QLatin1String("{preset}"), preset.isEmpty() ? NoPresetFolder : preset);
    folder.replace(QLatin1String("{data}"), recordedAt.date().toString(u"yyyy-MM-dd"));
    return cleanPath(folder + QLatin1Char('/') + fileName);
}

CloudMessage S3Config::problem() const
{
    const QUrl url = endpointUrl();
    if (!url.isValid() || url.host().isEmpty() || (url.scheme() != u"https" && url.scheme() != u"http"))
        return message(QT_TRANSLATE_NOOP("S3Config", "Endereço do servidor inválido."));
    if (url.scheme() == u"http" && !isLocalHost(url.host()))
        return message(QT_TRANSLATE_NOOP("S3Config", "O endereço usa http, sem criptografia. Use https (http só para um servidor na rede local)."));
    if (bucket.trimmed().isEmpty())
        return message(QT_TRANSLATE_NOOP("S3Config", "Informe o balde (bucket)."));
    if (accessKey.trimmed().isEmpty() || secretKey.isEmpty())
        return message(QT_TRANSLATE_NOOP("S3Config", "Informe a chave de acesso e o segredo."));
    return {};
}

QVariantMap S3Config::toMap() const
{
    return {
        {EndpointKey, endpoint},
        {BucketKey, bucket},
        {RegionKey, region},
        {PrefixKey, prefix},
        {AccessKeyKey, accessKey},
        {AddressingKey, addressingName(addressing)},
    };
}

S3Config S3Config::fromMap(const QVariantMap &map)
{
    S3Config config;
    config.endpoint = map.value(EndpointKey).toString();
    config.bucket = map.value(BucketKey).toString();
    config.region = map.value(RegionKey).toString();
    config.prefix = map.value(PrefixKey, config.prefix).toString();
    config.accessKey = map.value(AccessKeyKey).toString();
    config.addressing = addressingFrom(map.value(AddressingKey).toString());
    return config;
}

} // namespace fourclip
