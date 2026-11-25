#pragma once

#include "Ed25519Verifier.h"
#include "InstalledPlugins.h"
#include "PackageInstaller.h"
#include "PluginPackage.h"

#include <QString>

namespace fourclip {

// A pasta dos plugins instalados e as chaves em que o 4clip confia: abre pacotes, instala e lê
// os instalados sempre com o mesmo verificador (que precisa viver mais que quem o usa).
class PluginInstallation
{
public:
    PluginInstallation(QString root, plugin::packages::TrustedKeys keys);

    const QString &root() const { return m_root; }
    const plugin::packages::SignatureVerifier &verifier() const { return m_verifier; }
    plugin::packages::PackageInstaller installer() const { return plugin::packages::PackageInstaller(m_root); }

    plugin::packages::PluginPackage open(const QString &path) const;
    QList<plugin::packages::InstalledPlugin> installed() const;
    plugin::packages::InstalledPlugin installed(const QString &id) const;

private:
    QString m_root;
    plugin::packages::Ed25519Verifier m_verifier;
};

} // namespace fourclip
