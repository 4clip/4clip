#pragma once

#include "Engine.h"
#include "PerformanceTestStore.h"

#include <QDateTime>
#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QSettings;

namespace fourclip {

class OnAirWatch;
class PerformanceResultModel;
class ReplayController;

// Teste de desempenho (Configurações › Vídeo): pede ao motor que meça 720p30, 1080p30, 1080p60
// e 4K30, mostra o andamento e guarda o resultado neste computador. Só testa com nada no ar
// (gravação, transmissão, MultiCorder, telão, saídas externas e replay): o teste divide a GPU
// com o program. Se algo entra no ar no meio, o teste é cancelado. Um teste interrompido não
// apaga o anterior.
class PerformanceTestController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("PerformanceResultModel.h")

    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    // Andamento (0 a 1), formato sendo testado ("1080p60") e segundos que faltam.
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString currentFormat READ currentFormat NOTIFY progressChanged)
    Q_PROPERTY(int secondsLeft READ secondsLeft NOTIFY progressChanged)
    // Por que não dá para testar agora: "" (dá), "onAir" ou "replay".
    Q_PROPERTY(QString blocker READ blocker NOTIFY blockerChanged)
    Q_PROPERTY(fourclip::PerformanceResultModel *results READ results CONSTANT)
    Q_PROPERTY(bool hasResults READ hasResults NOTIFY resultsChanged)
    Q_PROPERTY(QDateTime testedAt READ testedAt NOTIFY resultsChanged)

public:
    static constexpr int SecondsPerFormat = 7; // 4 formatos ≈ 30 s, como diz o botão

    struct Services
    {
        Engine *engine = nullptr;
        QSettings *settings = nullptr;
        const OnAirWatch *onAir = nullptr;
        const ReplayController *replay = nullptr; // pode faltar (testes)
        std::function<OutputEncoding()> encoding; // o encoder da gravação
        std::function<QDateTime()> clock;         // vazio = agora
    };

    explicit PerformanceTestController(const Services &services, QObject *parent = nullptr);

    // Os formatos do teste, na ordem do cartão.
    static QList<VideoFormat> testedFormats();

    bool running() const { return m_running; }
    double progress() const { return m_progress; }
    QString currentFormat() const { return m_currentFormat; }
    int secondsLeft() const { return m_secondsLeft; }
    QString blocker() const;
    PerformanceResultModel *results() const { return m_results; }
    bool hasResults() const;
    QDateTime testedAt() const { return m_testedAt; }
    const QList<FormatMeasurement> &samples() const;

    // Ignorado com um teste rodando ou com algo no ar (blocker diz o motivo).
    Q_INVOKABLE void start();
    Q_INVOKABLE void cancel();

signals:
    void runningChanged();
    void progressChanged();
    void blockerChanged();
    void resultsChanged();

private:
    void watchOnAir(const Services &services);
    void onProgress(int formatIndex, double fraction, int secondsLeft);
    void onSampled(const FormatMeasurement &sample);
    void onFinished(bool completed);
    void setProgress(double fraction, const QString &format, int secondsLeft);
    void endRun();
    void cancelIfBlocked();

    QPointer<Engine> m_engine;
    QPointer<const OnAirWatch> m_onAir;
    QPointer<const ReplayController> m_replay;
    std::function<OutputEncoding()> m_encoding;
    std::function<QDateTime()> m_clock;
    PerformanceTestStore m_store;
    PerformanceResultModel *m_results = nullptr;
    QList<VideoFormat> m_formats;     // do teste em andamento
    QList<FormatMeasurement> m_taken; // amostras do teste em andamento
    QDateTime m_testedAt;
    QString m_lastBlocker;
    bool m_running = false;
    double m_progress = 0.0;
    QString m_currentFormat;
    int m_secondsLeft = 0;
};

} // namespace fourclip
