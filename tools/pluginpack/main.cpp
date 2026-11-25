#include "PluginPackCommand.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTextStream>

#include <cstdio>
#include <cstdlib>

using fourclip::plugin::packages::PluginPackCommand;

namespace {

struct Options
{
    QCommandLineOption sign {QStringLiteral("sign"),
                             QCoreApplication::translate("PluginPack", "Assina com a chave privada (base64)."),
                             QStringLiteral("chave")};
    QCommandLineOption keyId {QStringLiteral("key-id"),
                              QCoreApplication::translate("PluginPack", "Id da chave que vai no SIGNATURE."),
                              QStringLiteral("id")};
    QCommandLineOption genkey {QStringLiteral("genkey"),
                               QCoreApplication::translate("PluginPack", "Gera um par de chaves ed25519."),
                               QStringLiteral("prefixo")};
};

void configure(QCommandLineParser &parser, const Options &options)
{
    parser.setApplicationDescription(
        QCoreApplication::translate("PluginPack", "Monta um pacote .4clipplugin a partir da pasta do plugin."));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("pasta"), QCoreApplication::translate("PluginPack", "Pasta do plugin."));
    parser.addPositionalArgument(QStringLiteral("saida"),
                                 QCoreApplication::translate("PluginPack", "Arquivo .4clipplugin a gravar."));
    parser.addOptions({options.sign, options.keyId, options.genkey});
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("fourclip-plugin-pack"));
    QCommandLineParser parser;
    const Options options;
    configure(parser, options);
    parser.process(app);
    QTextStream err(stderr);
    PluginPackCommand command(err);
    if (parser.isSet(options.genkey))
        return command.generateKeys(parser.value(options.genkey));
    const QStringList arguments = parser.positionalArguments();
    if (arguments.size() != 2)
        parser.showHelp(EXIT_FAILURE);
    return command.pack({arguments.at(0), arguments.at(1), parser.value(options.sign), parser.value(options.keyId)});
}
