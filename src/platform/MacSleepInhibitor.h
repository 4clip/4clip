#pragma once

#include "SleepInhibitor.h"

#include <cstdint>

namespace fourclip {

// Asserção kIOPMAssertionTypePreventUserIdleDisplaySleep do IOKit. A de tela, e não a de
// sistema (PreventUserIdleSystemSleep), porque o operador e o telão precisam da imagem: com a
// tela apagada o Mac continua acordado, mas o program some do monitor de quem opera. Impedir o
// repouso da tela também impede o do sistema. Solta ao destruir (e o sistema solta sozinho se o
// processo terminar).
class MacSleepInhibitor final : public SleepInhibitor
{
public:
    MacSleepInhibitor() = default;
    ~MacSleepInhibitor() override;
    MacSleepInhibitor(const MacSleepInhibitor &) = delete;
    MacSleepInhibitor &operator=(const MacSleepInhibitor &) = delete;

    bool inhibit(const QString &reason) override;
    void release() override;
    bool active() const override { return m_assertion != NoAssertion; }

private:
    static constexpr std::uint32_t NoAssertion = 0; // kIOPMNullAssertionID
    std::uint32_t m_assertion = NoAssertion;
};

} // namespace fourclip
