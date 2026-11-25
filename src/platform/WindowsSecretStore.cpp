#include <windows.h>
#include <wincred.h>

#include "WindowsSecretStore.h"

#include "Logging.h"
#include "SecretEncoding.h"

#include <string>
#include <utility>

namespace fourclip {

namespace {

// Dono da credencial que CredReadW devolve: solta no fim do escopo.
class CredentialHolder
{
public:
    CredentialHolder() = default;
    ~CredentialHolder()
    {
        if (m_value)
            CredFree(m_value);
    }
    CredentialHolder(const CredentialHolder &) = delete;
    CredentialHolder &operator=(const CredentialHolder &) = delete;
    const CREDENTIALW *get() const { return m_value; }
    PCREDENTIALW *out() { return &m_value; }

private:
    PCREDENTIALW m_value = nullptr;
};

} // namespace

WindowsSecretStore::WindowsSecretStore(QString service)
    : m_service(std::move(service))
{
}

std::wstring WindowsSecretStore::target(const QString &key) const
{
    return SecretEncoding::targetName(m_service, key).toStdWString();
}

QString WindowsSecretStore::read(const QString &key) const
{
    return lookup(key).value;
}

// ERROR_NOT_FOUND é "não existe"; qualquer outro erro (perfil sem cofre, sessão sem acesso) é
// falha de leitura, e o segredo pode existir.
SecretStore::Lookup WindowsSecretStore::lookup(const QString &key) const
{
    const std::wstring name = target(key);
    CredentialHolder credential;
    if (!CredReadW(name.c_str(), CRED_TYPE_GENERIC, 0, credential.out())) {
        const DWORD error = GetLastError();
        if (error == ERROR_NOT_FOUND)
            return {Lookup::Status::Missing, {}};
        qCWarning(lcOutput) << "Gerenciador de Credenciais não deixou ler o segredo:" << error;
        return {Lookup::Status::Failed, {}};
    }
    const CREDENTIALW *found = credential.get();
    return {Lookup::Status::Found, SecretEncoding::decode(found->CredentialBlob, found->CredentialBlobSize)};
}

bool WindowsSecretStore::write(const QString &key, const QString &value)
{
    const std::optional<QByteArray> bytes = SecretEncoding::encode(value, CRED_MAX_CREDENTIAL_BLOB_SIZE);
    if (!bytes) {
        qCWarning(lcOutput) << "Segredo grande demais para o Gerenciador de Credenciais:" << key;
        return false;
    }
    std::wstring name = target(key);
    std::wstring account = key.toStdWString();
    CREDENTIALW credential{};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = name.data();
    credential.UserName = account.data();
    credential.CredentialBlobSize = static_cast<DWORD>(bytes->size());
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char *>(bytes->constData()));
    // Só neste computador: não vai junto num perfil móvel do domínio.
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
    // CredWriteW troca a credencial de mesmo nome; não precisa apagar antes.
    if (!CredWriteW(&credential, 0)) {
        qCWarning(lcOutput) << "Gerenciador de Credenciais recusou guardar o segredo:" << GetLastError();
        return false;
    }
    return true;
}

void WindowsSecretStore::remove(const QString &key)
{
    const std::wstring name = target(key);
    if (!CredDeleteW(name.c_str(), CRED_TYPE_GENERIC, 0) && GetLastError() != ERROR_NOT_FOUND)
        qCWarning(lcOutput) << "Gerenciador de Credenciais não apagou o segredo:" << GetLastError();
}

} // namespace fourclip
