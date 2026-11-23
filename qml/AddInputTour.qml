import QtQuick

// O tour dentro do diálogo "Adicionar input": pergunta ao C++ (App.tour.addInputHint, regra
// no TourDialogGuide) qual controle vem agora, registra os controles como alvos do tour e destaca
// o da vez (TourSpotlight), sem bloquear o diálogo. O texto vai na faixa do layout (TourDialogHint).
Item {
    id: guide

    required property InputDraftState form
    required property InputKindRail rail
    property Item sourceField: null
    property Item nameField: null
    property Item addButton: null
    // O diálogo está aberto (o destaque só procura o alvo assim).
    property bool opened: false

    // A dica do passo para o rascunho. Refeita quando o rascunho muda e quando muda o tipo que o
    // passo pede: suggestedKind muda com o passo, com o fim do tour e com as câmeras ligadas, e
    // é lido aqui só para o binding se refazer.
    readonly property tourGuide hint: {
        void App.tour.suggestedKind
        return App.tour.addInputHint(form.draft)
    }
    readonly property TourStepTexts texts: TourStepTexts {}
    readonly property string message: texts.addInputHint(hint.hint, hint.kind, kindName(hint.kind))

    function kindName(kind) {
        const found = App.inputLibrary.kinds.find(entry => entry.kind === kind)
        return found ? found.name : ""
    }

    // Dica → nome do TourTarget destacado (apresentação; a regra está no C++).
    function targetName(value) {
        const names = {}
        names[TourDialogGuide.ChooseKind] = "addInput.kind"
        names[TourDialogGuide.FillSource] = "addInput.source"
        names[TourDialogGuide.NameInput] = "addInput.name"
        names[TourDialogGuide.Confirm] = "addInput.confirm"
        return names[value] ?? ""
    }

    // O tipo pedido pode estar fora da vista no trilho (janela baixa).
    onHintChanged: if (hint.hint === TourDialogGuide.ChooseKind) rail.reveal(hint.kind)

    TourTarget { name: "addInput.kind"; item: guide.rail.buttonFor(guide.hint.kind) }
    TourTarget { name: "addInput.source"; item: guide.sourceField }
    TourTarget { name: "addInput.name"; item: guide.nameField }
    TourTarget { name: "addInput.confirm"; item: guide.addButton }

    TourSpotlight {
        anchors.fill: parent
        target: guide.targetName(guide.hint.hint)
        active: guide.opened
    }
}
