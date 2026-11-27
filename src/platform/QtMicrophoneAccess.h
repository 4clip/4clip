#pragma once

#include "MicrophoneAccess.h"

namespace fourclip {

// MicrophoneAccess pelo QMicrophonePermission do Qt (o Info.plist tem a frase de uso).
class QtMicrophoneAccess final : public MicrophoneAccess
{
    Q_OBJECT

public:
    using MicrophoneAccess::MicrophoneAccess;

    Status status() const override;
    void request() override;
    void openSystemSettings() override;
};

} // namespace fourclip
