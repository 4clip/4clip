#pragma once

#include <QCoreApplication>
#include <QFileDevice>
#include <QString>
#include <QTextStream>

namespace fourclip::plugin::packages {

class PackageBuilder;

// Os dois comandos da ferramenta fourclip-plugin-pack. Devolvem o código de saída do processo e
// escrevem as mensagens em `err`.
class PluginPackCommand
{
    Q_DECLARE_TR_FUNCTIONS(PluginPackCommand)

public:
    explicit PluginPackCommand(QTextStream &err);

    struct PackRequest
    {
        QString sourceDirectory;
        QString output;
        QString privateKeyFile; // vazio: pacote sem assinatura
        QString keyId;
    };

    int pack(const PackRequest &request);
    // Grava <prefixo>.key (privada, só o dono lê) e <prefixo>.pub, em base64. Nunca sobrescreve.
    int generateKeys(const QString &prefix);

private:
    bool configureSigner(PackageBuilder &builder, const PackRequest &request);
    static bool writeNewFile(const QString &path, const QByteArray &data, QFileDevice::Permissions permissions);
    static bool replaceFile(const QString &path, const QByteArray &data);
    void report(const QString &message);
    int fail(const QString &message);

    QTextStream &m_err;
};

} // namespace fourclip::plugin::packages
