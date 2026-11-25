#include "PerformanceResultModel.h"

#include "PerformanceRating.h"

#include <cmath>

namespace fourclip {

int PerformanceResultModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_samples.size());
}

QVariant PerformanceResultModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const FormatMeasurement &sample = m_samples.at(index.row());
    switch (role) {
    case LabelRole: return FormatMeasurement::formatName(sample.format);
    case HeadroomRole: return PerformanceRating::key(PerformanceRating::rate(sample));
    case LoadPercentRole: return int(std::lround(PerformanceRating::loadPercent(sample)));
    case EstimatedRole: return sample.isExtrapolated();
    case EncodedRole: return sample.encoded;
    default: return {};
    }
}

QHash<int, QByteArray> PerformanceResultModel::roleNames() const
{
    return {
        {LabelRole, "label"},
        {HeadroomRole, "headroom"},
        {LoadPercentRole, "loadPercent"},
        {EstimatedRole, "estimated"},
        {EncodedRole, "encoded"},
    };
}

void PerformanceResultModel::setSamples(const QList<FormatMeasurement> &samples)
{
    beginResetModel();
    m_samples = samples;
    endResetModel();
}

} // namespace fourclip
