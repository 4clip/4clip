#include "MultiviewMeters.h"

#include "AudioModel.h"
#include "InputMeterFeed.h"
#include "MultiviewController.h"
#include "MultiviewModel.h"
#include "SwitcherController.h"

#include <algorithm>

namespace fourclip {

MultiviewMeters::MultiviewMeters(const Parts &parts, QObject *parent)
    : QObject(parent)
    , m_multiview(parts.multiview)
    , m_switcher(parts.switcher)
    , m_feed(parts.feed)
    , m_audio(parts.audio)
{
    Q_ASSERT(parts.multiview && parts.switcher && parts.feed && parts.audio);
    connect(parts.multiview, &MultiviewController::optionsChanged, this, &MultiviewMeters::updateRequest);
    connect(parts.switcher, &SwitcherController::previewIdChanged, this, &MultiviewMeters::updateRequest);
    connect(parts.switcher, &SwitcherController::programIdChanged, this, &MultiviewMeters::updateRequest);
    connect(parts.feed, &InputMeterFeed::levelsChanged, this, &MultiviewMeters::pushLevels);
    connectCells();
    connectMaster();
    updateRequest();
}

// Layout, fonte, tipo ou mudo de um quadro mudaram: o pedido pode mudar. Os avisos dos próprios
// níveis (setLevels) não contam.
void MultiviewMeters::connectCells()
{
    const MultiviewModel *cells = m_multiview->cells();
    connect(cells, &MultiviewModel::modelReset, this, &MultiviewMeters::updateRequest);
    connect(cells, &MultiviewModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (!roles.contains(MultiviewModel::LevelLeftRole))
                    updateRequest();
            });
}

void MultiviewMeters::connectMaster()
{
    connect(m_audio.data(), &AudioModel::dataChanged, this,
            [this](const QModelIndex &topLeft, const QModelIndex &bottomRight, const QList<int> &roles) {
                const int master = m_audio->masterRow();
                if (master >= topLeft.row() && master <= bottomRight.row() && roles.contains(AudioModel::LevelLeftRole))
                    pushLevels();
            });
    connect(m_audio.data(), &AudioModel::modelReset, this, &MultiviewMeters::pushLevels);
}

void MultiviewMeters::updateRequest()
{
    if (!m_multiview || !m_feed)
        return;
    QList<InputId> inputs;
    if (m_multiview->meters()) {
        for (const MultiviewCell &cell : m_multiview->cells()->cells()) {
            const InputId input = cell.meter ? inputOf(cell) : NoInput;
            if (input != NoInput)
                inputs.append(input);
        }
    }
    m_feed->request(this, inputs);
    pushLevels();
}

void MultiviewMeters::pushLevels()
{
    if (!m_multiview || !m_feed)
        return;
    MultiviewModel *model = m_multiview->cells();
    const QList<MultiviewCell> cells = model->cells();
    for (int row = 0; row < cells.size(); ++row) {
        const InputAudioLevel level = levelOf(cells.at(row));
        model->setLevels(row, level.leftDb, level.rightDb);
    }
}

InputId MultiviewMeters::inputOf(const MultiviewCell &cell) const
{
    switch (cell.source.kind) {
    case OutputSource::Kind::Input: return cell.source.input;
    case OutputSource::Kind::Preview: return m_switcher ? m_switcher->previewId() : NoInput;
    case OutputSource::Kind::Program: return m_switcher ? m_switcher->programId() : NoInput;
    default: return NoInput;
    }
}

InputAudioLevel MultiviewMeters::levelOf(const MultiviewCell &cell) const
{
    if (!cell.meter)
        return {};
    InputAudioLevel level = m_feed->level(inputOf(cell));
    if (cell.source.kind == OutputSource::Kind::Program) {
        const InputAudioLevel master = masterLevel();
        level.leftDb = std::max(level.leftDb, master.leftDb);
        level.rightDb = std::max(level.rightDb, master.rightDb);
    }
    return level;
}

InputAudioLevel MultiviewMeters::masterLevel() const
{
    InputAudioLevel level;
    const int row = m_audio ? m_audio->masterRow() : -1;
    if (row < 0)
        return level;
    const QModelIndex index = m_audio->index(row);
    level.leftDb = m_audio->data(index, AudioModel::LevelLeftRole).toDouble();
    level.rightDb = m_audio->data(index, AudioModel::LevelRightRole).toDouble();
    return level;
}

} // namespace fourclip
