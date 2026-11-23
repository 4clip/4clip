#include "ObsSourcesRebuild.h"

#include "AudioMixOutputs.h"
#include "ObsInputScenes.h"
#include "ObsIsoRecorder.h"

namespace take {

ObsSourcesRebuild::ObsSourcesRebuild(const Holders &holders, InputId input)
    : m_holders(holders)
    , m_input(input)
{
    if (m_holders.solo)
        m_holders.solo->suspendSolo();
    if (m_holders.iso && m_input != NoInput)
        m_holders.iso->retargetAudio(m_input, nullptr);
}

ObsSourcesRebuild::~ObsSourcesRebuild()
{
    if (m_holders.iso && m_input != NoInput && m_holders.scenes)
        m_holders.iso->retargetAudio(m_input, m_holders.scenes->mediaSource(m_input));
    if (m_holders.solo)
        m_holders.solo->resumeSolo();
}

} // namespace take
