#pragma once

#include <QString>
#include <QVariantMap>

namespace fourclip {

// Configuração de um input NDI (InputKind::Network), guardada em Input::settings:
//   "ndiName" (nome completo da fonte na rede, "MÁQUINA (fonte)"; vazio = nenhuma escolhida),
//   "bandwidth" ("high" | "low"; ausente ou inválido = "high"), "receiveAudio" (som da fonte;
//   ausente = ligado) e "tally" (luz da câmera; ausente = ligado).
// Domínio puro: quem conecta é o motor.
struct NdiSource
{
    // Banda da recepção. Alta: qualidade total (program). Baixa: a prévia reduzida que o NDI manda
    // (multiview, Wi-Fi).
    enum class Bandwidth { High, Low };

    QString ndiName;
    Bandwidth bandwidth = Bandwidth::High;
    bool receiveAudio = true; // "Receber o áudio da fonte"
    bool tally = true;        // "Enviar tally para a câmera"

    static NdiSource fromSettings(const QVariantMap &settings);
    QVariantMap toSettings() const;

    // Vazio quando dá para receber; senão, o motivo para o operador.
    QString problem() const;

    bool operator==(const NdiSource &) const = default;
};

} // namespace fourclip
