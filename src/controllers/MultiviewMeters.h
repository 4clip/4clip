#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>

namespace fourclip {

class AudioModel;
class InputMeterFeed;
class MultiviewController;
class SwitcherController;
struct MultiviewCell;

// A parte viva dos medidores do multiview: pede ao InputMeterFeed os inputs dos quadros que
// mostram medidor e leva os níveis a cada quadro (MultiviewModel::setLevels). O que tem
// medidor e o mudo são do MultiviewController.
//   Input    o nível do input
//   Preview  o nível do input no preview
//   Program  o maior entre o Master do mixer e o input no ar (o Master ainda não leva o som
//            dos inputs; overlays não entram)
//   Vazio, ou sem medidor: silêncio
class MultiviewMeters : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        MultiviewController *multiview = nullptr;
        const SwitcherController *switcher = nullptr;
        InputMeterFeed *feed = nullptr;
        const AudioModel *audio = nullptr;
    };

    explicit MultiviewMeters(const Parts &parts, QObject *parent = nullptr);

private:
    void connectCells();
    void connectMaster();
    void updateRequest();
    void pushLevels();
    InputId inputOf(const MultiviewCell &cell) const;
    InputAudioLevel levelOf(const MultiviewCell &cell) const;
    InputAudioLevel masterLevel() const;

    QPointer<MultiviewController> m_multiview;
    QPointer<const SwitcherController> m_switcher;
    QPointer<InputMeterFeed> m_feed;
    QPointer<const AudioModel> m_audio;
};

} // namespace fourclip
