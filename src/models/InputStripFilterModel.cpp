#include "InputStripFilterModel.h"

#include "InputAudioModel.h"

namespace fourclip {

InputStripFilterModel::InputStripFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true); // estado novo (foi ao ar, saiu do preview) refiltra sozinho
}

void InputStripFilterModel::setMode(Mode mode)
{
    if (m_mode == mode)
        return;
    beginFilterChange();
    m_mode = mode;
    endFilterChange(Direction::Rows);
}

bool InputStripFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    switch (m_mode) {
    case AllWithSound: return true;
    case NoStrips: return false;
    case OnAirOrPreview: break;
    }
    const QModelIndex row = sourceModel()->index(sourceRow, 0, sourceParent);
    return row.data(InputAudioModel::SoundStateRole).toInt() == InputSound::OnAir
           || row.data(InputAudioModel::InProgramRole).toBool() || row.data(InputAudioModel::InPreviewRole).toBool();
}

} // namespace fourclip
