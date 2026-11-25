#pragma once

#include <QList>
#include <QString>

namespace fourclip {

// Uma fonte NDI achada na rede (Engine::ndiSourcesChanged). Fica fora do Engine.h para quem só
// procura fontes (src/ndi, NdiFinder) não depender do motor inteiro; o Engine.h inclui este
// arquivo, como o RuntimeState.h.
struct NdiSourceInfo
{
    QString name;    // "PULPITO-CAM (Câmera 1)": o que vai em NdiSource::ndiName
    QString address; // "192.168.0.21:5961" (pode vir vazio)

    bool operator==(const NdiSourceInfo &) const = default;
};

using NdiSourceList = QList<NdiSourceInfo>;

} // namespace fourclip
