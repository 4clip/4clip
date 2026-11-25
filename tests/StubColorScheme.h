#pragma once

#include "SystemColorScheme.h"

#include <optional>

namespace fourclip::test {

// Esquema do sistema que o teste muda à mão (o "Do sistema" sem depender do macOS).
class StubColorScheme final : public SystemColorScheme
{
public:
    bool light() const override { return m_light; }
    void applyToNativeUi(std::optional<bool> light) override
    {
        native = light;
        ++nativeCalls;
    }

    void setLight(bool light)
    {
        if (light == m_light)
            return;
        m_light = light;
        emit changed();
    }

    std::optional<bool> native; // o último pedido para a moldura e diálogos nativos
    int nativeCalls = 0;

private:
    bool m_light = false;
};

} // namespace fourclip::test
