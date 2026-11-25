#pragma once

#include "NdiSourceInfo.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Uma fonte NDI da lista do "Adicionar input", já resolvida pelo NdiDiscoveryController.
struct NdiSourceRow
{
    NdiSourceInfo info;
    bool ownOutput = false; // saída NDI de um 4clip neste computador (NdiSourceName::isFourclipOutput)

    bool operator==(const NdiSourceRow &) const = default;
};

// Fontes NDI achadas na rede (aba NDI do Adicionar input). Atualiza por diferença: fonte que
// sumiu sai, fonte nova entra no fim e a que mudou de endereço avisa só esse papel; a ordem das
// que ficam não muda, para a lista não pular embaixo do mouse do operador.
class NdiSourceModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1, // nome completo, "PULPITO-CAM (Câmera 1)": vai em NdiSource::ndiName
        MachineRole,                 // antes do parêntese: "PULPITO-CAM"
        SourceNameRole,              // dentro do parêntese: "Câmera 1"
        AddressRole,                 // "192.168.0.21:5961" (pode vir vazio)
        OwnOutputRole,               // NdiSourceRow::ownOutput
    };
    Q_ENUM(Role)

    explicit NdiSourceModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_rows.size()); }
    const QList<NdiSourceRow> &rows() const { return m_rows; }
    // A fonte com esse nome completo está na lista agora.
    Q_INVOKABLE bool contains(const QString &name) const { return indexOf(name) >= 0; }

    // Aplica a lista nova (nomes repetidos contam uma vez só).
    void setRows(const QList<NdiSourceRow> &rows);
    void clear();

signals:
    void countChanged();

private:
    qsizetype indexOf(const QString &name) const;
    void removeMissing(const QList<NdiSourceRow> &rows);
    void updateKept(const QList<NdiSourceRow> &rows);
    void appendNew(const QList<NdiSourceRow> &rows);
    static QList<NdiSourceRow> withoutRepeats(const QList<NdiSourceRow> &rows);

    QList<NdiSourceRow> m_rows;
};

} // namespace fourclip
