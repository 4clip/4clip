#pragma once

#include "MidiPressDetector.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class MidiInput;
class ShortcutController;

// Controladores MIDI (Configurações › Atalhos e controladores): liga a porta MIDI aos atalhos.
// Cada toque de pad (MidiPressDetector) vira um gatilho para o ShortcutController, que executa
// o atalho ou, gravando, guarda o pad como entrada do atalho. Lista os aparelhos: os conectados
// e os que só aparecem em atalhos (desligados agora; os atalhos voltam a valer ao reconectar).
class MidiController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{name, connected, shortcutCount}]: conectados primeiro, na ordem do sistema.
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(QStringList connectedDevices READ connectedDevices NOTIFY devicesChanged)
    // "Procurar dispositivos" já foi usado nesta sessão (a tela diz "Procurado agora há pouco").
    Q_PROPERTY(bool scanned READ scanned NOTIFY scannedChanged)

public:
    MidiController(MidiInput *input, ShortcutController *shortcuts, QObject *parent = nullptr);

    QVariantList devices() const { return m_devices; }
    QStringList connectedDevices() const;
    bool scanned() const { return m_scanned; }

    Q_INVOKABLE void rescan();

signals:
    void devicesChanged();
    void scannedChanged();

private:
    void handleEvent(const MidiEvent &event);
    void refreshDevices();
    QHash<QString, int> shortcutsPerDevice() const;

    QPointer<MidiInput> m_input;
    ShortcutController *m_shortcuts = nullptr;
    MidiPressDetector m_detector;
    QVariantList m_devices;
    bool m_scanned = false;
};

} // namespace fourclip
