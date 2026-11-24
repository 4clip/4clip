#include "ObsDeviceGate.h"

namespace airo::ObsDeviceGate {

bool devicesDisabled()
{
    static const bool disabled = qEnvironmentVariableIsSet("AIRO_NO_DEVICES");
    return disabled;
}

Input filter(Input input)
{
    if (devicesDisabled()) {
        input.settings.remove(QStringLiteral("device"));
        input.settings.remove(QStringLiteral("display"));
    }
    return input;
}

Project filter(Project project)
{
    if (!devicesDisabled())
        return project;
    for (Input &input : project.inputs)
        input = filter(input);
    for (AudioChannel &channel : project.audioChannels)
        channel.device.clear();
    return project;
}

} // namespace airo::ObsDeviceGate
