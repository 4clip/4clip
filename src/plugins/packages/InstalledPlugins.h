#pragma once

#include "PackageManifest.h"
#include "PluginPlatform.h"

#include <QList>
#include <QString>

namespace fourclip::plugin::packages {

class SignatureVerifier;
struct InstallRecord;

// Um plugin instalado, na versão ativa. `problem` (traduzido) não vazio: não deve ser iniciado.
struct InstalledPlugin
{
    QString id;
    QString version;
    QString directory;  // pasta da versão ativa
    QString executable; // caminho absoluto
    PackageManifest manifest;
    bool isSigned = false;
    QString keyId;
    QString problem;
};

// Lê os plugins instalados numa raiz (a mesma do PackageInstaller) e confere cada um de novo:
// arquivos iguais aos da instalação (hash), assinatura ainda válida e executável presente.
// Sem assinatura não é problema aqui: quem decide é a opção de desenvolvedor (camada acima).
class InstalledPlugins
{
public:
    InstalledPlugins(const QString &root, const SignatureVerifier &verifier,
                     const QString &platform = PluginPlatform::current());

    QList<InstalledPlugin> load() const;
    InstalledPlugin load(const QString &id) const;

private:
    QString firstProblem(InstalledPlugin &plugin, const InstallRecord &record) const;
    QString checkManifest(InstalledPlugin &plugin) const;
    QString checkFiles(const InstalledPlugin &plugin, const InstallRecord &record) const;
    QString checkExecutable(InstalledPlugin &plugin) const;

    QString m_root;
    const SignatureVerifier &m_verifier;
    QString m_platform;
};

} // namespace fourclip::plugin::packages
