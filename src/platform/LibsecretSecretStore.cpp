#include "LibsecretSecretStore.h"

#include "Logging.h"
#include "SecretEncoding.h"

// O gio (puxado pela libsecret) tem membros chamados `signals`, que o Qt define como macro.
#pragma push_macro("signals")
#undef signals
#include <libsecret/secret.h>
#pragma pop_macro("signals")

#include <utility>

namespace fourclip {

namespace {

const char *const ServiceAttribute = "service";
const char *const AccountAttribute = "account";

// Esquema próprio: o nome separa os itens do 4clip dos de outros apps no mesmo cofre.
// A struct tem campos reservados; zerada com {} e preenchida campo a campo, nenhum fica de fora
// (o build com -Werror=missing-field-initializers recusa a lista parcial).
SecretSchema makeSchema()
{
    SecretSchema schema{};
    schema.name = "io.fourclip.studio.Secret";
    schema.flags = SECRET_SCHEMA_NONE;
    schema.attributes[0] = {ServiceAttribute, SECRET_SCHEMA_ATTRIBUTE_STRING};
    schema.attributes[1] = {AccountAttribute, SECRET_SCHEMA_ATTRIBUTE_STRING};
    schema.attributes[2] = {nullptr, SECRET_SCHEMA_ATTRIBUTE_STRING};
    return schema;
}

const SecretSchema *schema()
{
    static const SecretSchema fourclipSchema = makeSchema();
    return &fourclipSchema;
}

// Loga e solta o erro da libsecret. Devolve se havia erro.
bool takeError(GError *error, const char *what)
{
    if (!error)
        return false;
    qCWarning(lcOutput) << what << error->message;
    g_error_free(error);
    return true;
}

} // namespace

LibsecretSecretStore::LibsecretSecretStore(QString service)
    : m_service(std::move(service))
{
}

QString LibsecretSecretStore::read(const QString &key) const
{
    return lookup(key).value;
}

// Nulo sem erro é "não existe"; com erro (cofre trancado e recusado, sem Secret Service) é falha
// de leitura, e o segredo pode existir.
SecretStore::Lookup LibsecretSecretStore::lookup(const QString &key) const
{
    const QByteArray service = m_service.toUtf8();
    const QByteArray account = key.toUtf8();
    GError *error = nullptr;
    gchar *password = secret_password_lookup_sync(schema(), nullptr, &error, ServiceAttribute,
                                                  service.constData(), AccountAttribute, account.constData(),
                                                  static_cast<const char *>(nullptr));
    if (takeError(error, "Secret Service não deixou ler o segredo:"))
        return {Lookup::Status::Failed, {}};
    if (!password)
        return {Lookup::Status::Missing, {}};
    QString value = QString::fromUtf8(password);
    secret_password_free(password);
    return {Lookup::Status::Found, std::move(value)};
}

bool LibsecretSecretStore::write(const QString &key, const QString &value)
{
    const QByteArray service = m_service.toUtf8();
    const QByteArray account = key.toUtf8();
    const QByteArray label = SecretEncoding::label(m_service, key).toUtf8();
    const QByteArray password = value.toUtf8();
    GError *error = nullptr;
    // Com os mesmos atributos, a libsecret troca o item que já existe.
    const gboolean stored = secret_password_store_sync(schema(), SECRET_COLLECTION_DEFAULT, label.constData(),
                                                       password.constData(), nullptr, &error, ServiceAttribute,
                                                       service.constData(), AccountAttribute,
                                                       account.constData(), static_cast<const char *>(nullptr));
    if (takeError(error, "Secret Service recusou guardar o segredo:"))
        return false;
    return stored;
}

void LibsecretSecretStore::remove(const QString &key)
{
    const QByteArray service = m_service.toUtf8();
    const QByteArray account = key.toUtf8();
    GError *error = nullptr;
    secret_password_clear_sync(schema(), nullptr, &error, ServiceAttribute, service.constData(), AccountAttribute,
                               account.constData(), static_cast<const char *>(nullptr));
    takeError(error, "Secret Service não apagou o segredo:");
}

} // namespace fourclip
