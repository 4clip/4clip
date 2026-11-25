#include "ApiToken.h"

#include "Logging.h"
#include "SecretStore.h"

#include <QCryptographicHash>
#include <QRandomGenerator>

#include <array>

namespace fourclip {

namespace {

const QString SecretKey = QStringLiteral("api/token");
const QString Prefix = QStringLiteral("stk_");
constexpr int VisibleChars = 4;
constexpr int MaskedChars = 8;

} // namespace

ApiToken::ApiToken(SecretStore *secrets)
    : m_secrets(secrets)
{
    load();
}

QString ApiToken::ensure()
{
    if (m_value.isEmpty())
        load();
    if (m_value.isEmpty() && !m_unreadable)
        regenerate();
    return m_value;
}

QString ApiToken::regenerate()
{
    m_value = generate();
    m_unreadable = false;
    if (!m_secrets->write(SecretKey, m_value))
        qCWarning(lcApi) << "Não foi possível guardar o token da API no cofre do sistema";
    return m_value;
}

bool ApiToken::matches(const QString &candidate) const
{
    if (m_value.isEmpty())
        return false;
    return sameDigest(digest(m_value), digest(candidate));
}

QString ApiToken::masked() const
{
    return mask(m_value);
}

QString ApiToken::mask(const QString &token)
{
    if (token.isEmpty())
        return {};
    return token.left(Prefix.size() + VisibleChars) + QString(MaskedChars, QChar(0x2022));
}

// Os dois lados viram SHA-256 antes de comparar: o tempo não depende do tamanho nem do
// ponto em que os textos diferem.
QByteArray ApiToken::digest(const QString &text)
{
    return QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256);
}

bool ApiToken::sameDigest(const QByteArray &expected, const QByteArray &given)
{
    if (expected.isEmpty() || expected.size() != given.size())
        return false;
    char difference = 0;
    for (qsizetype i = 0; i < expected.size(); ++i)
        difference |= char(expected.at(i) ^ given.at(i));
    return difference == 0;
}

void ApiToken::load()
{
    const SecretStore::Lookup found = m_secrets->lookup(SecretKey);
    m_unreadable = found.status == SecretStore::Lookup::Status::Failed;
    m_value = found.value;
    if (m_unreadable)
        qCWarning(lcApi) << "Não foi possível ler o token da API do cofre do sistema";
}

QString ApiToken::generate()
{
    std::array<quint32, RandomBytes / sizeof(quint32)> words{};
    QRandomGenerator::system()->fillRange(words.data(), qsizetype(words.size()));
    const QByteArray bytes(reinterpret_cast<const char *>(words.data()), RandomBytes);
    return Prefix
        + QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

} // namespace fourclip
