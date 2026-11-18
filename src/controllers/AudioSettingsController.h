#pragma once

#include "AudioSettings.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace take {

class Engine;

// Configurações › Áudio: saída de monitoramento, atraso de sincronia e mono dos canais do
// mixer, e o nível de referência dos medidores. Cada mudança vai ao motor na hora.
// Também vigia a saída de monitoramento: avisa quando ela não existe (preset de outro
// computador, interface desligada) e pede ao motor para recriá-la quando volta.
class AudioSettingsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Campos de AudioSettings::toMap.
    Q_PROPERTY(QVariantMap settings READ settingsMap NOTIFY changed)
    Q_PROPERTY(int referenceDb READ referenceDb NOTIFY changed)
    // [{id, name}] das saídas de áudio do computador. O dispositivo escolhido que sumiu
    // (interface desconectada) continua na lista, marcado com missing: true.
    Q_PROPERTY(QVariantList outputDevices READ outputDevices NOTIFY devicesChanged)

public:
    explicit AudioSettingsController(Engine *engine, QObject *parent = nullptr);

    // Projeto aberto: o motor já recebeu as configurações em loadProject.
    void reset(const AudioSettings &settings);
    const AudioSettings &settings() const { return m_settings; }

    QVariantMap settingsMap() const { return m_settings.toMap(); }
    int referenceDb() const { return m_settings.referenceDb; }
    QVariantList outputDevices() const;

    // Troca os campos presentes em `fields`. Valores fora da faixa são ajustados; um
    // dispositivo que o computador não tem é ignorado.
    Q_INVOKABLE void update(const QVariantMap &fields);
    Q_INVOKABLE void restoreDefaults();
    // As saídas de áudio podem ter mudado fora do Take (interface USB conectada).
    Q_INVOKABLE void refreshDevices();

    static constexpr int DeviceCheckIntervalMs = 3000;

signals:
    void changed();
    void devicesChanged();
    // Problema que o operador precisa ver (saída de monitoramento sumiu).
    void errorOccurred(const QString &message);

private:
    bool knownDevice(const QString &id) const;
    bool monitorAvailable() const;
    void apply(const AudioSettings &settings);
    // Devolve true se a saída sumiu ou voltou desde a última conferência.
    bool checkMonitorDevice();
    void reapplyMonitor();
    void reportMissingMonitor();
    void updateDeviceWatch();

    QPointer<Engine> m_engine;
    AudioSettings m_settings;
    bool m_monitorAvailable = true;
    QTimer m_deviceWatch;
};

} // namespace take
