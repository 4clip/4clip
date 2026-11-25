#include "OutputRouting.h"

#include <QHash>

namespace fourclip {

namespace {

using Kind = OutputDestination::Kind;
using State = OutputPlacement::State;

int indexOfScreen(const QList<ScreenInfo> &screens, const QString &id)
{
    for (int i = 0; i < screens.size(); ++i) {
        if (screens.at(i).id == id)
            return i;
    }
    return -1;
}

// Monitores em tela cheia: índice do monitor -> número da saída que ficou com ele.
class ScreenClaims
{
public:
    OutputPlacement claim(int screen, int outputNumber)
    {
        if (m_owners.contains(screen))
            return {State::ScreenInUse, -1, m_owners.value(screen), false};
        m_owners.insert(screen, outputNumber);
        return {State::Fullscreen, screen, 0, false};
    }
    bool isFree(int screen) const { return !m_owners.contains(screen); }

private:
    QHash<int, int> m_owners;
};

int firstFreeSecondary(const QList<ScreenInfo> &screens, const ScreenClaims &claims)
{
    for (int i = 0; i < screens.size(); ++i) {
        if (!screens.at(i).primary && claims.isFree(i))
            return i;
    }
    return -1;
}

} // namespace

OutputPlacements OutputRouting::place(const ExternalOutputs &outputs, const QList<ScreenInfo> &screens,
                                      const Availability &engineSupports)
{
    OutputPlacements placements{};
    ScreenClaims claims;
    // Monitores escolhidos pelo nome primeiro: o "segundo monitor" automático fica com o que sobrar.
    for (int i = 0; i < ExternalOutputCount; ++i) {
        const ExternalOutput &output = outputs[i];
        if (!output.active || output.destination.kind != Kind::Screen)
            continue;
        const int screen = indexOfScreen(screens, output.destination.screen);
        placements[i] = screen < 0 ? OutputPlacement{State::Disconnected} : claims.claim(screen, i + 1);
    }
    for (int i = 0; i < ExternalOutputCount; ++i) {
        const ExternalOutput &output = outputs[i];
        if (!output.active || output.destination.kind == Kind::Screen)
            continue;
        if (!output.destination.usesWindow()) {
            placements[i] = placeEngine(output, engineSupports);
        } else if (output.destination.kind == Kind::Window) {
            placements[i] = {State::Windowed, primaryScreen(screens)};
        } else {
            const int screen = firstFreeSecondary(screens, claims);
            placements[i] = screen >= 0 ? claims.claim(screen, i + 1)
                                        : OutputPlacement{State::Windowed, primaryScreen(screens), 0, true};
        }
    }
    return placements;
}

// O motor não compõe o multiview nem gera "tela preta": nesses casos nada vai para ele (e o
// Program nunca vaza para a rede no lugar de uma fonte que não existe mais).
OutputPlacement OutputRouting::placeEngine(const ExternalOutput &output, const Availability &engineSupports)
{
    const OutputSource::Kind source = output.source.kind;
    const bool engineSource = source != OutputSource::Kind::Multiview && source != OutputSource::Kind::None;
    const bool supported = engineSource && engineSupports && engineSupports(output.destination.kind);
    return {supported ? State::Engine : State::Unavailable};
}

int OutputRouting::primaryScreen(const QList<ScreenInfo> &screens)
{
    for (int i = 0; i < screens.size(); ++i) {
        if (screens.at(i).primary)
            return i;
    }
    return screens.isEmpty() ? -1 : 0;
}

} // namespace fourclip
