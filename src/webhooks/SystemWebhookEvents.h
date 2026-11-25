#pragma once

#include "PerformanceAlarm.h"

#include <QJsonObject>
#include <QObject>

#include <functional>

namespace fourclip {

class Engine;
class InputModel;
class PerformanceStats;
class PresetsController;
struct OutputStats;

// Eventos de webhook do projeto e do sistema: preset.loaded, preset.saved, app.started e
// performance.warning (regra em PerformanceAlarm).
class SystemWebhookEvents : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        Engine *engine = nullptr;
        PresetsController *presets = nullptr;
        PerformanceStats *stats = nullptr;
        InputModel *inputs = nullptr;
        std::function<QString()> projectName;
        QString fourclipVersion;
        // Verdadeiro enquanto o teste de desempenho roda: a carga é de propósito e não gera
        // performance.warning (vazio = nunca).
        std::function<bool()> benchmarking;
    };

    explicit SystemWebhookEvents(Parts parts, QObject *parent = nullptr);

    // "app.started": chamado uma vez, quando o 4clip terminou de abrir.
    void announceStartup();

signals:
    void occurred(const QString &event, const QJsonObject &data);

private:
    void onOpened(const QString &path);
    void onSaved(const QString &path, bool automatic);
    void onStats();
    void onOutputStats(const OutputStats &stats);

    PresetsController *m_presets = nullptr;
    PerformanceStats *m_stats = nullptr;
    InputModel *m_inputs = nullptr;
    std::function<QString()> m_projectName;
    QString m_fourclipVersion;
    std::function<bool()> m_benchmarking;
    PerformanceAlarm m_alarm;
    qint64 m_laggedFrames = 0;
};

} // namespace fourclip
