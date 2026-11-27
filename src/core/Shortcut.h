#pragma once

#include "InputId.h"

#include <QList>
#include <QString>
#include <QVariantList>

namespace fourclip {

// Um atalho: entrada (tecla ou pad MIDI) → função do switcher. Os gerais valem em qualquer preset (ficam
// neste computador); os "só neste preset" ficam no .4clip e podem apontar para um input.
struct Shortcut
{
    enum class Action {
        Cut,            // preview ↔ program na hora
        QuickPlay,      // preview vai ao ar com a transição padrão
        Transition,     // `transition` (nome) com o preview
        PreviewInput,   // input da posição `number` da grade (ou `input`) vai para o preview
        CutInput,       // input da posição `number` (ou `input`) direto para o ar
        TakeInput,      // input `input` (ou posição) vai ao ar com Quick Play
        OverlayToggle,  // overlay `number` (1–3) liga/desliga com o input do preview (ou `input`)
        NextItem,       // próximo item/página do que está no ar (lista, slides)
        PreviousItem,
        FirstItem,      // volta ao primeiro item/página/tela do que está no ar ("Reiniciar")
        FadeToBlack,
        ToggleRecording, // parar pede confirmação
        ToggleStreaming, // encerrar pede confirmação
        ShowShortcuts,   // abre a lista dos atalhos (a "cola")
        PluginAction,    // ação registrada por um plugin (`pluginAction`), no `input` ou no que está no ar
        SaveReplay,      // grava os últimos segundos guardados pelo replay
        ToggleMultiCorder, // liga/desliga o MultiCorder (ISO); parar pede confirmação
    };

    QString id;    // estável (edição e remoção)
    // Entrada: texto portável do QKeySequence ("Space", "Ctrl+1", "Ctrl+Shift+L") ou gatilho
    // MIDI ("midi:note:1:60:APC mini mk2", veja MidiMessage).
    QString keys;
    Action action = Action::Cut;
    int number = 0;            // posição na grade (1…) ou canal de overlay (1–3)
    InputId input = NoInput;   // input específico (só em atalhos do preset)
    QString transition;        // nome, para Action::Transition
    bool presetScoped = false; // true: guardado no preset
    QString pluginAction;      // id da ação, para Action::PluginAction ("meuhinario.next")

    bool operator==(const Shortcut &) const = default;

    // Precisa de número (posição/canal)? De input? Valem para validação e para a tela.
    static bool usesNumber(Action action);
    static bool usesTransition(Action action);
    static bool usesPluginAction(Action action);
    static QString actionName(Action action); // estável: "cut", "overlayToggle"...
    static bool actionFromName(const QString &name, Action *action);
    // Chave da função para a tela: o nome ("cut") ou, para ações de plugin, "plugin:<id>".
    static QString actionKey(const Shortcut &shortcut);
    // Inverso de actionKey. false se a chave não é conhecida.
    static bool fromActionKey(const QString &key, Action *action, QString *pluginAction);

    // Lista de {id, keys, action, number, input, transition}. Itens inválidos são pulados.
    static QVariantList toList(const QList<Shortcut> &shortcuts);
    static QList<Shortcut> fromList(const QVariantList &list, bool presetScoped);

    // Atalhos de fábrica (gerais), no Mac: Espaço = CUT, Enter = Quick Play, 1–9 = preview,
    // ⌘1–9 = direto no ar, ⌃1–3 = overlays, → / ← = próximo/anterior item, B = FTB,
    // ⌘⇧R = gravar, ⌘⇧L = transmitir, ? = lista dos atalhos, F9 = salvar replay. O MultiCorder
    // não tem tecla de fábrica.
    static QList<Shortcut> defaults();
};

} // namespace fourclip
