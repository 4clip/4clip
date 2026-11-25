#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>

namespace fourclip {

// Chaves públicas Ed25519 que assinam as licenças, por id (`kid`). Vêm do build
// (FOURCLIP_LICENSE_PUBLIC_KEYS = "id=base64;id2=base64"): sem nenhuma, o build não confere
// licença (desenvolvimento e quem compila o código aberto). Levar a chave atual e a próxima
// permite trocar a chave do servidor sem quebrar versões antigas.
class LicenseKeys
{
public:
    static LicenseKeys builtIn();
    static LicenseKeys parse(const QString &spec);

    void add(const QString &keyId, const QByteArray &publicKey) { m_keys.insert(keyId, publicKey); }
    bool isEmpty() const { return m_keys.isEmpty(); }
    // Vazio se o id não for conhecido.
    QByteArray publicKey(const QString &keyId) const { return m_keys.value(keyId); }

private:
    QHash<QString, QByteArray> m_keys;
};

} // namespace fourclip
