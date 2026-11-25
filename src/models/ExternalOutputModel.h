#pragma once

#include "OutputRouting.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Uma linha da tabela de saídas, já resolvida pelo ExternalOutputController.
struct ExternalOutputRow
{
    // Situação mostrada ao operador e usada pela janela da saída.
    enum class Status {
        Off,
        Fullscreen,     // tela cheia num monitor
        Windowed,       // janela comum (escolhida)
        NoSecondScreen, // "segundo monitor" sem segundo monitor: janela comum
        Starting,       // pedido ao motor, esperando confirmação
        Live,           // o motor confirmou
        Failed,         // o motor recusou ou a saída caiu
        Disconnected,   // monitor escolhido não está ligado
        ScreenInUse,    // outra saída já está nesse monitor
        Unavailable,    // o motor não faz esse destino (ou essa fonte nele)
    };

    ExternalOutput output;
    Status status = Status::Off;
    int screenIndex = -1;
    ScreenInfo screen; // vazio se não há monitor
    int conflictWith = 0;
    QString networkName; // nome com que aparece para os outros (NDI, câmera virtual)
    // Status Unavailable: por que o motor não faz o destino ("ndiMissing", "ndiIncomplete",
    // "engine"); vazio nos outros casos (ver EngineOutputSync::unavailableReason).
    QString reasonKey;

    bool operator==(const ExternalOutputRow &) const = default;
    bool showsWindow() const
    {
        return status == Status::Fullscreen || status == Status::Windowed || status == Status::NoSecondScreen;
    }
};

// As quatro saídas externas, para a tabela das Configurações e para as janelas das saídas.
class ExternalOutputModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    enum Role {
        NumberRole = Qt::UserRole + 1, // 1 a 4
        SourceKeyRole,                 // OutputSource::key()
        SourceKindRole,                // "program" | "preview" | "multiview" | "input" | "none"
        InputIdRole,                   // fonte Input; senão -1
        DestinationKeyRole,            // OutputDestination::key()
        DestinationKindRole,           // "auto" | "screen" | "window" | "ndi" | "sdi" | "vcam"
        ActiveRole,
        StatusRole,                    // ver statusKey()
        ShowsWindowRole,               // a janela da saída deve estar aberta
        FullscreenRole,
        ScreenIndexRole,               // índice em Qt.application.screens; -1 sem monitor
        ScreenNameRole,
        ScreenWidthRole,
        ScreenHeightRole,
        RefreshRateRole,
        ConflictWithRole,
        NetworkNameRole,
        ReasonKeyRole,                 // ExternalOutputRow::reasonKey
    };
    Q_ENUM(Role)

    explicit ExternalOutputModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Troca as linhas avisando só os papéis que mudaram.
    void setRows(const QList<ExternalOutputRow> &rows);
    const QList<ExternalOutputRow> &rows() const { return m_rows; }

    // "off", "fullscreen", "window", "noSecondScreen", "starting", "live", "failed",
    // "disconnected", "inUse", "unavailable".
    static QString statusKey(ExternalOutputRow::Status status);

private:
    static QVariant value(const ExternalOutputRow &row, int index, int role);

    QList<ExternalOutputRow> m_rows;
};

} // namespace fourclip
