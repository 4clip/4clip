#pragma once

#include "InstallRecord.h"

#include <QString>
#include <QStringList>

#include <optional>

namespace fourclip::plugin::packages {

class PluginPackage;

// Pacote sem assinatura da loja: só entra com a opção de desenvolvedor ligada.
enum class UnsignedPolicy { Refuse, AllowForDeveloper };
// Instalar uma versão nova já a deixa ativa, ou guarda para aplicar depois ("Atualização
// pronta", quando nenhum input do plugin estiver no ar).
enum class Activation { ActivateNow, KeepCurrent };

struct InstallOptions
{
    UnsignedPolicy unsignedPolicy = UnsignedPolicy::Refuse;
    Activation activation = Activation::ActivateNow;
};

struct InstallResult
{
    QString error;     // traduzido; vazio se deu certo
    QString directory; // pasta da versão instalada

    bool succeeded() const { return error.isEmpty(); }
};

// Instala pacotes em <raiz>/<id>/<versão>/, versões lado a lado, com <raiz>/<id>/install.json
// dizendo a ativa. Extrai numa pasta temporária ao lado e renomeia no fim (atômico no mesmo
// disco): uma instalação interrompida nunca deixa uma versão pela metade.
class PackageInstaller
{
public:
    explicit PackageInstaller(const QString &root);

    InstallResult install(const PluginPackage &package, const InstallOptions &options = {}) const;
    QStringList versions(const QString &id) const; // da mais antiga para a mais nova
    QString activeVersion(const QString &id) const;
    InstallResult activate(const QString &id, const QString &version) const; // voltar atrás
    InstallResult uninstall(const QString &id) const; // apaga a pasta do plugin inteira
    QString pluginDirectory(const QString &id) const;

private:
    static QString refusalFor(const PluginPackage &package, UnsignedPolicy policy);
    InstallResult extractVersion(const PluginPackage &package, const QString &pluginDir) const;
    static InstallResult record(const PluginPackage &package, const QString &pluginDir, Activation activation,
                                const QString &versionDir);
    std::optional<InstallRecord> recordOf(const QString &id) const;

    QString m_root;
};

} // namespace fourclip::plugin::packages
