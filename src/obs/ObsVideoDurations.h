#pragma once

#include "ObsStinger.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QString>

#include <obs.hpp>

#include <map>
#include <optional>

namespace fourclip {

// Duração dos vídeos de stinger e quais deles não abrem, por arquivo, enquanto ele não mudar no
// disco (data e tamanho).
//
// A duração vem de um ffmpeg_source só para isso (o do stinger não pode ser lido antes de saber
// o ponto de corte: ver ObsStinger), liberado assim que a duração chega. Um arquivo que não
// abriu fica guardado como Failed: sem isso, cada aperto do botão esperaria OpenTimeoutMs de
// novo com o switcher ocupado.
class ObsVideoDurations
{
public:
    struct Probe
    {
        ObsStinger::State state = ObsStinger::State::Opening;
        int durationMs = 0; // só com Ready
    };

    // Chame de novo enquanto Opening. Arquivo que sumiu: Failed.
    Probe probe(const QString &path);
    // O stinger deste arquivo não abriu: Failed até o arquivo mudar.
    void markFailed(const QString &path);
    // Duração já medida (Ready, arquivo igual no disco), sem abrir nada; senão vazio.
    std::optional<int> knownDurationMs(const QString &path) const;
    // Desiste de medir um vídeo que ainda abre (fecha o arquivo), sem marcá-lo como Failed.
    void forgetOpening(const QString &path);

private:
    struct Stamp
    {
        QDateTime modified;
        qint64 size = -1;
        bool operator==(const Stamp &) const = default;
    };

    struct Entry
    {
        Stamp stamp;
        ObsStinger::State state = ObsStinger::State::Opening;
        int durationMs = 0;
        OBSSourceAutoRelease media; // enquanto Opening
        QElapsedTimer opening;
    };

    static Stamp stampOf(const QString &path);
    Entry &entry(const QString &path, const Stamp &stamp);
    static void poll(Entry &entry);

    std::map<QString, Entry> m_entries;
};

} // namespace fourclip
