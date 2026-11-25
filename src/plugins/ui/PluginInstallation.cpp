#include "PluginInstallation.h"

#include <utility>

namespace fourclip {

using namespace plugin::packages;

PluginInstallation::PluginInstallation(QString root, TrustedKeys keys)
    : m_root(std::move(root))
    , m_verifier(std::move(keys))
{
}

PluginPackage PluginInstallation::open(const QString &path) const
{
    return PluginPackage::open(path, m_verifier);
}

QList<InstalledPlugin> PluginInstallation::installed() const
{
    return InstalledPlugins(m_root, m_verifier).load();
}

InstalledPlugin PluginInstallation::installed(const QString &id) const
{
    return InstalledPlugins(m_root, m_verifier).load(id);
}

} // namespace fourclip
