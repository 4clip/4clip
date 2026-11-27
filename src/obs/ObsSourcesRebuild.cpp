#include "ObsSourcesRebuild.h"

#include "AudioMixOutputs.h"
#include "ObsAlwaysOnAudio.h"
#include "ObsInputScenes.h"
#include "ObsIsoRecorder.h"
#include "ObsNdiOutputs.h"

namespace fourclip {

ObsSourcesRebuild::ObsSourcesRebuild(const Holders &holders, InputId input)
    : m_holders(holders)
    , m_input(input)
{
    if (m_holders.solo)
        m_holders.solo->suspendSolo();
    if (m_holders.iso && m_input != NoInput)
        m_holders.iso->retargetAudio(m_input, nullptr);
    if (m_holders.ndi)
        m_holders.ndi->releaseScenes(m_input);
    if (m_holders.alwaysOn)
        m_holders.alwaysOn->release(m_input);
}

ObsSourcesRebuild::~ObsSourcesRebuild()
{
    if (m_holders.alwaysOn)
        m_holders.alwaysOn->restore();
    if (m_holders.ndi)
        m_holders.ndi->restoreScenes();
    if (m_holders.iso && m_input != NoInput && m_holders.scenes)
        m_holders.iso->retargetAudio(m_input, m_holders.scenes->mediaSource(m_input));
    if (m_holders.solo)
        m_holders.solo->resumeSolo();
}

} // namespace fourclip
