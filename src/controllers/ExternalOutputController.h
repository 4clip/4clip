#pragma once

#include "OutputRouting.h"

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class Engine;
class EngineOutputSync;
class ExternalOutputModel;
class InputModel;
class ScreenList;
class TrainingMode;
struct ExternalOutputRow;

// Saídas externas (Configurações › Saídas externas e multiview): o que cada uma das quatro
// mostra, para onde vai e se está ligada. As regras de monitor (desconectado, já usado,
// segundo monitor automático) ficam em OutputRouting; NDI, SDI e câmera virtual vão ao motor
// pelo EngineOutputSync; telas cheias e janelas são abertas pelo QML a partir de `outputs`.
class ExternalOutputController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("ExternalOutputModel.h")

    Q_PROPERTY(fourclip::ExternalOutputModel *outputs READ outputs CONSTANT)
    // {id, kind, number, name}: ver OutputSourceChoices.
    Q_PROPERTY(QVariantList sources READ sources NOTIFY sourcesChanged)
    // {id, kind, number, name, primary, connected, available, reason}. `reason` diz por que um
    // destino do motor está indisponível: ver EngineOutputSync::unavailableReason.
    Q_PROPERTY(QVariantList destinations READ destinations NOTIFY destinationsChanged)
    // O botão Tela cheia do rodapé: a primeira saída que manda o program para um monitor ou
    // janela (ProgramScreenOutput). `screenOutputActive` é o pedido (o interruptor); o status e
    // `screenOutputShowing` dizem o que está de fato na tela (monitor desligado, já usado...).
    Q_PROPERTY(bool screenOutputActive READ screenOutputActive NOTIFY screenOutputActiveChanged)
    Q_PROPERTY(bool screenOutputShowing READ screenOutputShowing NOTIFY screenOutputStateChanged)
    // ExternalOutputModel::statusKey da saída do botão ("off" se não há nenhuma).
    Q_PROPERTY(QString screenOutputStatus READ screenOutputStatus NOTIFY screenOutputStateChanged)
    // Número do monitor (1, 2...) onde ela abriu; 0 sem monitor.
    Q_PROPERTY(int screenOutputScreen READ screenOutputScreen NOTIFY screenOutputStateChanged)
    // Para onde vai a saída do botão ("auto", "screen:<id>", "window"); vazio sem saída.
    Q_PROPERTY(QString screenOutputDestination READ screenOutputDestination NOTIFY screenOutputStateChanged)

public:
    // `ndiMachine`: como o NDI chama este computador (NdiMachineName), no nome das saídas NDI.
    ExternalOutputController(Engine *engine, ScreenList *screens, const InputModel *inputs,
                             const QString &ndiMachine, QObject *parent = nullptr);

    void reset(const ExternalOutputs &outputs);
    const ExternalOutputs &settings() const { return m_outputs; }

    ExternalOutputModel *outputs() const { return m_model; }
    QVariantList sources() const;
    QVariantList destinations() const;
    bool screenOutputActive() const;
    void setScreenOutputActive(bool on);
    // Modo treino: nenhuma saída liga (o telão do rodapé incluso); desligar continua valendo.
    // A recusa sai pelo `refused` do TrainingMode.
    void setTrainingMode(TrainingMode *training);
    bool screenOutputShowing() const;
    QString screenOutputStatus() const;
    int screenOutputScreen() const;
    QString screenOutputDestination() const;
    // Menu do botão Tela cheia: manda o program para este destino (monitor, automático ou
    // janela) e liga. Monitor desligado ou destino do motor: nada muda.
    Q_INVOKABLE void showScreenOutputOn(const QString &destinationKey);

    // index de 0 a 3. Índice, chave ou input inválidos são ignorados.
    Q_INVOKABLE void setSource(int index, const QString &key);
    Q_INVOKABLE void setDestination(int index, const QString &key);
    Q_INVOKABLE void setActive(int index, bool on);
    Q_INVOKABLE void restoreDefaults();

signals:
    void sourcesChanged();
    void destinationsChanged();
    void screenOutputActiveChanged();
    void screenOutputStateChanged();

private:
    bool canChoose(const OutputDestination &destination) const;
    void update(int index, const ExternalOutput &output);
    bool refusedInTraining();
    void refresh();
    void notifyLists();
    void dropRemovedInputs();
    bool dropMissingInputs();
    const ExternalOutputRow *screenOutputRow() const;
    QList<ExternalOutputRow> buildRows(const OutputPlacements &placements, const QList<ScreenInfo> &screens) const;
    QVariantList missingScreens() const;

    QPointer<ScreenList> m_screens;
    const InputModel *m_inputs = nullptr;
    QPointer<TrainingMode> m_training;
    EngineOutputSync *m_engineOutputs = nullptr;
    ExternalOutputModel *m_model = nullptr;
    ExternalOutputs m_outputs = OutputSettings::defaultOutputs();
    QVariantList m_destinations;
    bool m_screenOutputActive = false;
    QString m_screenOutputStatus;
    int m_screenOutputScreen = 0;
    QString m_screenOutputDestination;
    bool m_refreshing = false;
};

} // namespace fourclip
