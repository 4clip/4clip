#pragma once

#include <QString>
#include <QVariantMap>

namespace take {

// Um destino de transmissão (YouTube, Facebook, servidor RTMP próprio).
// A chave de transmissão NÃO fica aqui nem no preset: ela é segredo e vai para o cofre do
// sistema (SecretStore), indexada pelo `id` do destino.
struct StreamDestination
{
    enum class Service { YouTube, Facebook, Custom };
    enum class Quality { High, Medium, Economy };
    enum class Encoder { Hardware, Software };

    struct Profile
    {
        int width = 0;
        int height = 0;
        int videoKbps = 0;
    };

    static constexpr int DefaultAudioKbps = 160;

    QString id; // estável; chave do segredo no cofre
    bool enabled = true;
    Service service = Service::YouTube;
    QString server; // só para Custom; os outros serviços têm servidor fixo
    Quality quality = Quality::High;
    Encoder encoder = Encoder::Hardware;
    int audioKbps = DefaultAudioKbps;

    bool operator==(const StreamDestination &) const = default;

    // Servidor RTMP de fato usado (o fixo do serviço, ou `server` no personalizado).
    QString effectiveServer() const;
    Profile profile() const;
    // Vídeo + áudio, em Mbps (para somar o uso de internet).
    double megabits() const;
    // Vazio se dá para transmitir; senão, o motivo para o operador.
    QString problem(bool hasKey) const;

    // Chaves: id, enabled, service ("youtube" | "facebook" | "custom"), server,
    // quality ("high" | "medium" | "economy"), encoder ("hardware" | "software"), audioKbps.
    QVariantMap toMap() const;
    static StreamDestination fromMap(const QVariantMap &map);
};

} // namespace take
