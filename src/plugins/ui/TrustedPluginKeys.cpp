#include "TrustedPluginKeys.h"

#include "Logging.h"

#include <QSettings>

#include <array>

namespace fourclip::TrustedPluginKeys {

namespace {

struct EmbeddedKey
{
    const char *keyId;
    const char *publicKeyBase64;
};

// Chaves da loja embutidas no 4clip. Duas ao mesmo tempo durante a troca de chave.
// TODO(loja): acrescentar a chave pública da loja quando ela for publicada.
constexpr std::array<EmbeddedKey, 0> EmbeddedKeys{};

void addConfigured(plugin::packages::TrustedKeys &keys, const QString &item)
{
    const qsizetype separator = item.indexOf(QLatin1Char(':'));
    const QString keyId = item.left(separator).trimmed();
    const QByteArray key = item.mid(separator + 1).trimmed().toLatin1();
    if (separator <= 0 || !keys.add(keyId, key))
        qCWarning(lcPlugins) << "Chave confiável inválida na configuração:" << keyId;
}

} // namespace

plugin::packages::TrustedKeys load(const QSettings &settings)
{
    plugin::packages::TrustedKeys keys;
    for (const EmbeddedKey &key : EmbeddedKeys)
        keys.add(QString::fromLatin1(key.keyId), QByteArray(key.publicKeyBase64));
    const QStringList configured = settings.value(SettingsKey).toStringList();
    for (const QString &item : configured)
        addConfigured(keys, item);
    return keys;
}

QString entry(const QString &keyId, const QByteArray &publicKeyBase64)
{
    return keyId + QLatin1Char(':') + QString::fromLatin1(publicKeyBase64);
}

} // namespace fourclip::TrustedPluginKeys
