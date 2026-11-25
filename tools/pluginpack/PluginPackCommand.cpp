#include "PluginPackCommand.h"

#include "Ed25519Signer.h"
#include "PackageBuilder.h"

#include <QFile>
#include <QSaveFile>

#include <cstdlib>

namespace fourclip::plugin::packages {

namespace {

constexpr qint64 MaxKeyFileSize = 1024;
constexpr QFileDevice::Permissions OwnerOnly = QFileDevice::ReadOwner | QFileDevice::WriteOwner;
constexpr QFileDevice::Permissions Readable = OwnerOnly | QFileDevice::ReadGroup | QFileDevice::ReadOther;

} // namespace

PluginPackCommand::PluginPackCommand(QTextStream &err)
    : m_err(err)
{
}

int PluginPackCommand::pack(const PackRequest &request)
{
    PackageBuilder builder;
    const QString error = builder.addDirectory(request.sourceDirectory);
    if (!error.isEmpty())
        return fail(error);
    if (!request.privateKeyFile.isEmpty() && !configureSigner(builder, request))
        return EXIT_FAILURE;
    const PackageBuilder::Result result = builder.build();
    if (!result.succeeded())
        return fail(result.error);
    if (!replaceFile(request.output, result.package))
        return fail(tr("Não foi possível gravar %1.").arg(request.output));
    report(tr("Pacote gravado em %1.").arg(request.output));
    return EXIT_SUCCESS;
}

bool PluginPackCommand::configureSigner(PackageBuilder &builder, const PackRequest &request)
{
    QFile file(request.privateKeyFile);
    if (request.keyId.isEmpty() || !file.open(QIODevice::ReadOnly) || file.size() > MaxKeyFileSize) {
        report(tr("Informe um arquivo de chave privada válido e o --key-id para assinar."));
        return false;
    }
    const Ed25519Signer signer(QByteArray::fromBase64(file.readAll().trimmed()));
    if (!signer.isValid()) {
        report(tr("A chave privada é inválida."));
        return false;
    }
    builder.setSigner(signer, request.keyId);
    return true;
}

int PluginPackCommand::generateKeys(const QString &prefix)
{
    const std::optional<Ed25519KeyPair> pair = Ed25519KeyPair::generate();
    if (!pair)
        return fail(tr("Não foi possível gerar as chaves."));
    const QString privatePath = prefix + QStringLiteral(".key");
    const QString publicPath = prefix + QStringLiteral(".pub");
    if (!writeNewFile(privatePath, pair->privateKey.toBase64() + '\n', OwnerOnly)
        || !writeNewFile(publicPath, pair->publicKey.toBase64() + '\n', Readable))
        return fail(tr("Não foi possível gravar as chaves (os arquivos já existem?)."));
    report(tr("Chaves gravadas em %1 e %2.").arg(privatePath, publicPath));
    return EXIT_SUCCESS;
}

// A permissão é ajustada antes de escrever: a chave privada nunca fica legível por outros.
bool PluginPackCommand::writeNewFile(const QString &path, const QByteArray &data, QFileDevice::Permissions permissions)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly) || !file.setPermissions(permissions))
        return false;
    return file.write(data) == data.size();
}

bool PluginPackCommand::replaceFile(const QString &path, const QByteArray &data)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
        return false;
    return file.commit();
}

void PluginPackCommand::report(const QString &message)
{
    m_err << message << Qt::endl;
}

int PluginPackCommand::fail(const QString &message)
{
    report(message);
    return EXIT_FAILURE;
}

} // namespace fourclip::plugin::packages
