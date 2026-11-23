import QtQuick

// Faixa do tour dentro do diálogo "Adicionar input" (o cartão do passo fica sob o Popup): diz o
// que falta fazer ali, na mesma caixa azul do cartão (TourActionBox). Some fora do tour e nos
// passos sem dica (o layout do diálogo ignora item invisível).
TourActionBox {
    readonly property TourStepTexts texts: TourStepTexts {}
    readonly property string message: App.tour.active ? texts.step(App.tour.step).dialogHint : ""

    visible: message.length > 0
    text: message.length > 0 ? message.arg(App.tour.step + 1) : ""
}
