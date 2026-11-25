#include "NdiFinder.h"

namespace fourclip {

std::unique_ptr<NdiFinder> NdiFinder::create(const ndi::NdiApi &api)
{
    std::unique_ptr<NdiFinder> finder(new NdiFinder(api));
    constexpr bool ShowLocalSources = true;
    const ndi::FindCreate settings{ShowLocalSources, nullptr, nullptr};
    finder->m_instance = api.findCreate(&settings);
    if (!finder->m_instance)
        return nullptr;
    return finder;
}

NdiFinder::NdiFinder(const ndi::NdiApi &api)
    : m_api(api)
{
}

NdiFinder::~NdiFinder()
{
    if (m_instance)
        m_api.findDestroy(m_instance);
}

NdiSourceList NdiFinder::sources() const
{
    std::uint32_t count = 0;
    const ndi::Source *found = m_api.findSources(m_instance, &count);
    NdiSourceList list;
    if (!found)
        return list;
    list.reserve(qsizetype(count));
    for (std::uint32_t index = 0; index < count; ++index) {
        const ndi::Source &source = found[index];
        if (!source.name)
            continue;
        list.append({QString::fromUtf8(source.name),
                     source.urlAddress ? QString::fromUtf8(source.urlAddress) : QString()});
    }
    return list;
}

} // namespace fourclip
