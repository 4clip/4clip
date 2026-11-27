#pragma once

#include "AudioOutputGuard.h"
#include "AudioSettings.h"

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <utility>

namespace fourclip {

class Engine;

// Configurações › Áudio: saída de monitoramento, atraso de sincronia e mono dos canais do
// mixer, nível de referência, buses A–E (nome, ativo, saída física) e saída dos fones. Cada
// mudança vai ao motor na hora (setAudioSettings e, para buses e fones, setAudioOutputs).
// As saídas escolhidas são vigiadas pelo AudioOutputGuard (sumiu, voltou, ficou calada).
class AudioSettingsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Campos de AudioSettings::toMap.
    Q_PROPERTY(QVariantMap settings READ settingsMap NOTIFY changed)
    Q_PROPERTY(int referenceDb READ referenceDb NOTIFY changed)
    // [{letter, mix, name, active, outputDevice}] dos buses A–E; name vazio: "Bus A" na tela.
    // Avisa só quando os buses mudam (não a cada passo do atraso de sincronia).
    Q_PROPERTY(QVariantList buses READ buses NOTIFY busesChanged)
    // Só os ativos (os botões de roteamento do mixer e a escolha da mixagem dos fones).
    Q_PROPERTY(QVariantList activeBuses READ activeBuses NOTIFY busesChanged)
    // Monitoramento e fones no mesmo dispositivo: o monitoramento fica desligado (AudioSettings).
    Q_PROPERTY(bool monitorSharesHeadphones READ monitorSharesHeadphones NOTIFY changed)
    // [{id, name}] das saídas de áudio do computador. Um dispositivo escolhido que sumiu
    // (interface desconectada) continua na lista, marcado com missing: true.
    Q_PROPERTY(QVariantList outputDevices READ outputDevices NOTIFY devicesChanged)

public:
    // Motivo para não desligar o bus `mix` agora (ele leva o som de uma saída no ar); vazio: pode.
    using BusLock = std::function<QString(int mix)>;

    explicit AudioSettingsController(Engine *engine, QObject *parent = nullptr);
    // A trava do desligamento de buses em uso (BusOutputUse::deactivationRefusal). Quem compõe
    // liga assim que as saídas existem (as saídas dependem destas configurações, pela mixagem
    // efetiva); sem trava (testes só de áudio), todo bus pode ser desligado.
    void setBusLock(BusLock busLock) { m_busLock = std::move(busLock); }

    // Projeto aberto: o motor recebe as saídas dos buses e fones (o resto vem em loadProject).
    // Um bus que o projeto desliga mas que leva o som de uma saída no ar continua ligado (aviso
    // em errorOccurred): abrir um preset no ar não cala a transmissão.
    void reset(const AudioSettings &settings);
    const AudioSettings &settings() const { return m_settings; }
    // Rotas que não vêm do preset (o "Som neste computador"), mandadas junto com as dos buses e
    // dos fones. Rota igual a uma do preset não toca duas vezes.
    void setExtraRoutes(const QList<AudioOutputRoute> &routes);
    // A mixagem que vale para uma saída que escolheu `mix` (bus desligado: Master).
    int effectiveMix(int mix) const { return m_settings.effectiveMix(mix); }

    QVariantMap settingsMap() const { return m_settings.toMap(); }
    int referenceDb() const { return m_settings.referenceDb; }
    QVariantList buses() const;
    QVariantList activeBuses() const;
    bool monitorSharesHeadphones() const { return m_settings.monitorSharesHeadphones(); }
    QVariantList outputDevices() const;

    // Troca os campos presentes em `fields` (menos buses). Valores fora da faixa são
    // ajustados; um dispositivo que o computador não tem é ignorado. Fones numa mixagem
    // indisponível ouvem o Master (AudioSettings::clamped).
    Q_INVOKABLE void update(const QVariantMap &fields);
    // Campos name, active e outputDevice do bus "A".."E". Letra desconhecida é ignorada.
    // Desligar o bus que os fones ouvem leva os fones ao Master. Desligar um bus travado (no ar)
    // é recusado com errorOccurred, e nada muda: vale também para setBusActive e restoreDefaults.
    Q_INVOKABLE void updateBus(const QString &letter, const QVariantMap &fields);
    // Vazio se aplicou; senão, o motivo da recusa.
    QString setBusActive(int mix, bool active);
    Q_INVOKABLE void restoreDefaults();
    // As saídas de áudio podem ter mudado fora do 4clip (interface USB conectada).
    Q_INVOKABLE void refreshDevices();

signals:
    void changed();
    void busesChanged();
    void devicesChanged();
    // Problema que o operador precisa ver (uma saída escolhida sumiu ou ficou calada).
    void errorOccurred(const QString &message);

private:
    bool knownDevice(const QString &id) const;
    QString keptDevice(const QString &chosen, const QString &current) const;
    // Vazio se aplicou (ou nada mudou); senão, o motivo da recusa (já emitido em errorOccurred).
    QString apply(const AudioSettings &settings);
    QString lockedBus(const AudioSettings &next) const;
    void keepLockedBusesActive(AudioSettings &next);
    void sendOutputs();
    void reapplyIfChosenAgain(const QVariantMap &fields, const QString &key, const QString &current);

    QPointer<Engine> m_engine;
    BusLock m_busLock;
    AudioSettings m_settings;
    QList<AudioOutputRoute> m_sentRoutes;
    QList<AudioOutputRoute> m_extraRoutes;
    AudioOutputGuard m_guard;
};

} // namespace fourclip
