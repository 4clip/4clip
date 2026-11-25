#pragma once

#include "FormatMeasurement.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Resultado do último teste de desempenho, um formato por linha (cartão TESTE DE DESEMPENHO).
class PerformanceResultModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    enum Role {
        LabelRole = Qt::UserRole + 1, // "720p30", "4K 30"
        HeadroomRole,                 // PerformanceRating::key: "plenty", "comfortable", "tight", "notRecommended"
        LoadPercentRole,              // carga medida, em % do tempo de um quadro
        EstimatedRole,                // taxa acima da que o teste rodou (FormatMeasurement::isExtrapolated)
        EncodedRole,                  // o encoder da gravação rodou na medida
    };
    Q_ENUM(Role)

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Um teste novo troca a lista inteira.
    void setSamples(const QList<FormatMeasurement> &samples);
    const QList<FormatMeasurement> &samples() const { return m_samples; }

private:
    QList<FormatMeasurement> m_samples;
};

} // namespace fourclip
