#pragma once

#include "AudioDeviceWatch.h"
#include "AudioSettings.h"

#include <QObject>
#include <QPointer>
#include <QTimer>

namespace fourclip {

class Engine;

// Vigia as saídas de áudio que as configurações usam (monitoramento, buses com saída física,
// fones). Duas falhas. A lista de dispositivos é relida quando o Qt avisa que uma saída entrou
// ou saiu; o timer só confere se uma saída presente ficou calada (isso não enumera o WASAPI):
// - o dispositivo sumiu da lista (interface desligada): avisa e, quando volta, recria só o que
//   toca nele;
// - o dispositivo está na lista, mas a saída está calada (recusou abrir, ou a placa parou com
//   erro: USB que soltou e voltou, troca de taxa no sistema, repouso): tenta recriar e, se
//   continuar calada, avisa uma vez.
// Cada aviso sai uma vez por falha; o que toca em outros dispositivos nunca é recriado.
class AudioOutputGuard : public QObject
{
    Q_OBJECT

public:
    static constexpr int CheckIntervalMs = 3000;

    explicit AudioOutputGuard(Engine *engine, QObject *parent = nullptr);

    // Configurações novas (projeto aberto ou mudança): confere na hora o que elas usam.
    void follow(const AudioSettings &settings);
    // A próxima conferência relê a lista na libobs (o Qt avisou, ou o operador pediu).
    void invalidatePresent() { m_presentKnown = false; }
    // Confere agora. true se alguma saída usada sumiu ou voltou desde a última conferência.
    bool check();
    // O operador escolheu de novo a mesma saída: recria o que toca nela.
    void retry(const QString &device);

    QStringList presentDevices() const;

signals:
    // Algum dispositivo usado sumiu ou voltou (a lista de saídas muda de marcação).
    void devicesChanged();
    void errorOccurred(const QString &message);

private:
    void reapply(const QStringList &devices);
    void recoverSilentOutputs();
    QList<AudioOutputRoute> silentPresentOutputs() const;
    void reportMissing(const QString &device);
    void reportSilent(const AudioOutputRoute &route);
    void updateTimer();

    QPointer<Engine> m_engine;
    AudioSettings m_settings;
    AudioDeviceWatch m_watch;
    QList<AudioOutputRoute> m_reportedSilent;
    QStringList m_reapplied; // recriados desde o último retry (para não recriar duas vezes)
    QTimer m_timer;
    // presentDevices() é const e chamado a cada conferência: a enumeração da libobs fica guardada
    // até o Qt avisar que as saídas mudaram.
    mutable QStringList m_presentIds;
    mutable bool m_presentKnown = false;
};

} // namespace fourclip
