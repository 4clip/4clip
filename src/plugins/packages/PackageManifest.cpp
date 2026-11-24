#include "PackageManifest.h"

namespace airo::plugin::packages {

Manifest PackageManifest::toPluginManifest() const
{
    Manifest manifest;
    manifest.id = id;
    manifest.name = name;
    manifest.version = version;
    manifest.vendor = vendor;
    manifest.description = description;
    manifest.apiVersion = supportsApi(ApiVersion) ? ApiVersion : apiMax;
    manifest.permissions = permissions;
    manifest.events = events;
    return manifest;
}

} // namespace airo::plugin::packages
