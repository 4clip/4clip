import QtQuick

// Faixa do tour dentro do diálogo "Adicionar input" (o cartão do passo fica sob o Popup): diz o
// que fazer no controle destacado (AddInputTour), na mesma caixa azul do cartão (TourActionBox).
// Some fora do tour e sem dica (o layout do diálogo ignora item invisível).
TourActionBox {
    // O texto da dica (TourStepTexts.addInputHint); vazio: sem faixa.
    property string message

    visible: message.length > 0
    text: message.length > 0 ? qsTr("Tour, passo %1: %2").arg(App.tour.step + 1).arg(message) : ""
}
