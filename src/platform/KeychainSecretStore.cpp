#include "KeychainSecretStore.h"

#include "Logging.h"

#include <QByteArray>

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include <utility>

namespace fourclip {

namespace {

// Dono de um objeto CoreFoundation: solta no fim do escopo.
template<typename T>
class CFHolder
{
public:
    explicit CFHolder(T value = nullptr)
        : m_value(value)
    {
    }
    ~CFHolder()
    {
        if (m_value)
            CFRelease(m_value);
    }
    CFHolder(const CFHolder &) = delete;
    CFHolder &operator=(const CFHolder &) = delete;
    T get() const { return m_value; }
    T *out() { return &m_value; }

private:
    T m_value;
};

CFStringRef toCF(const QString &text)
{
    return text.toCFString();
}

// Consulta base: senha genérica deste serviço e conta.
CFMutableDictionaryRef query(const QString &service, const QString &account)
{
    CFMutableDictionaryRef dict = CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks,
                                                            &kCFTypeDictionaryValueCallBacks);
    CFHolder<CFStringRef> serviceRef(toCF(service));
    CFHolder<CFStringRef> accountRef(toCF(account));
    CFDictionarySetValue(dict, kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(dict, kSecAttrService, serviceRef.get());
    CFDictionarySetValue(dict, kSecAttrAccount, accountRef.get());
    return dict;
}

} // namespace

KeychainSecretStore::KeychainSecretStore(QString service)
    : m_service(std::move(service))
{
}

QString KeychainSecretStore::read(const QString &key) const
{
    return lookup(key).value;
}

// errSecItemNotFound é "não existe"; qualquer outro erro (acesso negado, keychain bloqueado,
// interação não permitida) é falha de leitura, e o segredo pode existir.
SecretStore::Lookup KeychainSecretStore::lookup(const QString &key) const
{
    CFHolder<CFMutableDictionaryRef> dict(query(m_service, key));
    CFDictionarySetValue(dict.get(), kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(dict.get(), kSecMatchLimit, kSecMatchLimitOne);
    CFHolder<CFTypeRef> result;
    const OSStatus status = SecItemCopyMatching(dict.get(), result.out());
    if (status == errSecItemNotFound)
        return {Lookup::Status::Missing, {}};
    if (status != errSecSuccess || !result.get()) {
        qCWarning(lcOutput) << "Keychain não deixou ler o segredo:" << status;
        return {Lookup::Status::Failed, {}};
    }
    const auto data = static_cast<CFDataRef>(result.get());
    return {Lookup::Status::Found, QString::fromUtf8(QByteArray(reinterpret_cast<const char *>(CFDataGetBytePtr(data)),
                                                                CFDataGetLength(data)))};
}

bool KeychainSecretStore::write(const QString &key, const QString &value)
{
    remove(key);
    const QByteArray bytes = value.toUtf8();
    CFHolder<CFDataRef> data(CFDataCreate(nullptr, reinterpret_cast<const UInt8 *>(bytes.constData()),
                                          bytes.size()));
    CFHolder<CFMutableDictionaryRef> dict(query(m_service, key));
    CFDictionarySetValue(dict.get(), kSecValueData, data.get());
    // Só neste computador, e só com a sessão do usuário desbloqueada.
    CFDictionarySetValue(dict.get(), kSecAttrAccessible, kSecAttrAccessibleWhenUnlockedThisDeviceOnly);
    const OSStatus status = SecItemAdd(dict.get(), nullptr);
    if (status != errSecSuccess)
        qCWarning(lcOutput) << "Keychain recusou guardar o segredo:" << status;
    return status == errSecSuccess;
}

void KeychainSecretStore::remove(const QString &key)
{
    CFHolder<CFMutableDictionaryRef> dict(query(m_service, key));
    SecItemDelete(dict.get());
}

} // namespace fourclip
