import QtQuick
import QtQuick.Layouts

// Propriedades do input › Geral: "Transição ao entrar". Como no vMix, o input pode ter uma
// transição própria para o Quick Play e o duplo clique; "Padrão" usa o botão 1 do painel.
// Fica no rascunho (chave "transition"); App.transitions monta e valida o mapa.
FormSection {
    id: section

    property InputDraftState form
    readonly property var own: form ? form.value("transition", ({})) : ({})
    // Ler `buttons` liga a descrição às mudanças nos botões (a padrão mostra o botão 1).
    readonly property var shown: App.transitions.buttons.length >= 0 ? App.transitions.describeOwn(own) : ({})

    function edit(field, value) {
        form.set("transition", App.transitions.editOwn(own, field, value))
    }

    title: qsTr("Transição ao entrar")
    info: qsTr("Como este input vai ao ar pelo Quick Play e pelo duplo clique. Os botões de transição do painel continuam com a configuração deles.")

    TransitionKindChoice {
        Layout.fillWidth: true
        extraChoices: [{ id: "", name: qsTr("Padrão") }]
        current: section.shown.isDefault ? "" : (section.shown.kind || "")
        onChosen: kind => section.edit("kind", kind)
    }

    Text {
        visible: section.shown.isDefault === true
        Layout.fillWidth: true
        text: qsTr("Usa o botão 1 do painel (%1).").arg(section.shown.name || "")
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    TransitionSpecFields {
        visible: section.shown.isDefault !== true
        Layout.fillWidth: true
        spec: section.shown
        onEdited: (field, value) => section.edit(field, value)
    }
}
