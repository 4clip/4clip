#include "InstalledPluginSpec.h"

namespace fourclip {

ExternalPluginSpec specFor(const plugin::packages::InstalledPlugin &installed)
{
    ExternalPluginSpec spec;
    spec.manifest = installed.manifest.toPluginManifest();
    // Sem manifesto legível (instalação com problema) o registro ainda mostra o plugin pelo id.
    if (spec.manifest.id.isEmpty()) {
        spec.manifest.id = installed.id;
        spec.manifest.name = installed.id;
        spec.manifest.version = installed.version;
    }
    for (const plugin::Action &action : installed.manifest.actions)
        spec.declaredActions.append(action.id);
    for (const plugin::InputType &type : installed.manifest.inputTypes)
        spec.declaredInputTypes.append(type.typeId);
    spec.executable = installed.executable;
    spec.workingDirectory = installed.directory;
    return spec;
}

} // namespace fourclip
