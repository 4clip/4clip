#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

namespace fourclip::plugin::packages {

// Chaves públicas ed25519 em que o 4clip confia (as da loja). Mais de uma ao mesmo tempo para a
// troca de chave: pacotes assinados pela antiga continuam valendo até ela sair da lista. A lista
// vem de fora: o 4clip embute a da loja e lê chaves extras da configuração.
class TrustedKeys
{
public:
    static constexpr qsizetype PublicKeySize = 32;

    // `publicKeyBase64`: os 32 bytes crus da chave em base64. false se inválida ou id repetido.
    bool add(const QString &keyId, const QByteArray &publicKeyBase64);
    std::optional<QByteArray> publicKey(const QString &keyId) const;
    QStringList keyIds() const;
    bool isEmpty() const { return m_keys.isEmpty(); }

private:
    struct Key
    {
        QString id;
        QByteArray publicKey; // 32 bytes crus
    };

    QList<Key> m_keys;
};

} // namespace fourclip::plugin::packages
