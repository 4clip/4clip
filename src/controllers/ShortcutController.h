#pragma once

#include "MidiMessage.h"
#include "Shortcut.h"

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace fourclip {

class InputModel;
class PluginActions;
class ShortcutRunner;

// Atalhos (Configurações › Atalhos e controladores): os gerais ficam neste computador (QSettings); os
// "só neste preset" ficam no .4clip. A entrada de um atalho é uma tecla (do filtro global,
// ShortcutKeyFilter) ou um pad MIDI (do MidiController, como gatilho "midi:…"): os dois passam
// pelo mesmo caminho de gravação, conflito e prioridade do preset.
class ShortcutController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{id, keys, keysText, midiDevice, padText, action, actionLabel, number, input, transition,
    //   targetText, presetScoped, conflict}] — midiDevice e padText ("nota C3 (canal 1)") vazios
    //   para teclas — os do preset primeiro (eles ganham dos gerais).
    Q_PROPERTY(QVariantList shortcuts READ shortcuts NOTIFY changed)
    // [{action, label, needsNumber, needsTransition}] para a escolha de função.
    Q_PROPERTY(QVariantList actions READ actions NOTIFY actionsChanged)
    Q_PROPERTY(bool recording READ recording NOTIFY recordingChanged)
    // Entrada da última gravação: teclas (texto portável) ou gatilho MIDI.
    Q_PROPERTY(QString recordedKeys READ recordedKeys NOTIFY recordingChanged)
    // Diálogo aberto: os atalhos não disparam (a gravação continua valendo).
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)

public:
    ShortcutController(QSettings *settings, InputModel *inputs, ShortcutRunner *runner, QObject *parent = nullptr);

    void reset(const QList<Shortcut> &presetShortcuts);
    // Ações dos plugins entram na escolha de função como "plugin:<id>". Opcional.
    void setPluginActions(PluginActions *plugins);
    // Os plugins ativos mudaram: a lista de funções e os rótulos mudam.
    void pluginActionsChanged() { retranslate(); }
    QList<Shortcut> presetShortcuts() const { return m_preset; }

    QVariantList shortcuts() const;
    QVariantList actions() const;
    bool recording() const { return m_recording; }
    QString recordedKeys() const { return m_recordedKeys; }
    bool suspended() const { return m_suspended; }
    void setSuspended(bool on);

    // Uma tecla chegou (texto portável). true se foi usada (gravação ou atalho executado).
    bool handleKey(const QString &keys);
    // Um pad MIDI foi tocado: grava ou executa como uma tecla.
    bool handleMidi(const MidiMessage &message) { return handleKey(message.toTrigger()); }
    // A tecla é nossa antes dos atalhos fixos do QML e dos popups (gravando, ou atalho ativo)?
    bool wants(const QString &keys) const;

    Q_INVOKABLE void startRecording();
    Q_INVOKABLE void cancelRecording();
    // fields: keys, action, number, input, transition, presetScoped. Devolve o id ou "".
    Q_INVOKABLE QString add(const QVariantMap &fields);
    Q_INVOKABLE bool update(const QString &id, const QVariantMap &fields);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void restoreDefaults();
    // Quem já usa essas teclas (rótulo da função), sem contar `exceptId`; vazio se ninguém.
    Q_INVOKABLE QString conflictFor(const QString &keys, const QString &exceptId) const;
    // Teclas do atalho de uma função, para mostrar nos botões ("Espaço"); vazio se não há.
    // Pads MIDI não contam (a dica do botão é de teclado).
    Q_INVOKABLE QString keysFor(const QString &action, int number = 0) const;
    // Texto para mostrar ("⌘⇧L", "Espaço", "APC mini mk2 · nota C3 (canal 1)").
    Q_INVOKABLE static QString keysText(const QString &keys);
    // Os do preset primeiro (eles ganham dos gerais).
    QList<Shortcut> all() const;

    void retranslate()
    {
        emit actionsChanged();
        emit changed();
    }

signals:
    void changed();
    void actionsChanged();
    void recordingChanged();
    void suspendedChanged();
    // Parar gravação ("recording") ou transmissão ("streaming") pelo atalho: a tela confirma.
    void stopConfirmationRequested(const QString &output);
    // Atalho da lista de atalhos (?): a tela principal abre a cola.
    void cheatSheetRequested();

private:
    const Shortcut *find(const QString &keys) const;
    QList<Shortcut> *listOf(const QString &id);
    static void makeIdsUnique(QList<Shortcut> &list, const QList<Shortcut> &others);
    void dropRemovedInputs();
    bool fill(Shortcut &shortcut, const QVariantMap &fields) const;
    static bool targetIsValid(const Shortcut &shortcut);
    static QString reservedBy(const QString &keys);
    QVariantMap describe(const Shortcut &shortcut) const;
    static QString actionLabel(Shortcut::Action action);
    QString labelOf(const Shortcut &shortcut) const;
    void appendPluginActions(QVariantList &list) const;
    QString targetText(const Shortcut &shortcut) const;
    void saveGlobal();

    QSettings *m_settings = nullptr;
    InputModel *m_inputs = nullptr;
    ShortcutRunner *m_runner = nullptr;
    PluginActions *m_plugins = nullptr;
    QList<Shortcut> m_global;
    QList<Shortcut> m_preset;
    bool m_recording = false;
    QString m_recordedKeys;
    bool m_suspended = false;
};

} // namespace fourclip
