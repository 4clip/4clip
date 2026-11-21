import QtQuick

// Selo do sinal de um input Stream: CONECTANDO (amarelo), RECEBENDO (verde), SEM SINAL, PORTA EM
// USO (vermelho: a porta em que ele escuta está com outro programa) e REDE AUSENTE (vermelho: o
// endereço de "Escutar em" não é deste computador). Invisível para os outros inputs
// (InputSignal.None).
Rectangle {
    id: badge

    property int signalState: InputSignal.None

    readonly property bool live: signalState === InputSignal.Live
    readonly property bool portInUse: signalState === InputSignal.PortInUse
    readonly property bool addressMissing: signalState === InputSignal.AddressMissing
    readonly property bool lost: signalState === InputSignal.Lost || portInUse || addressMissing

    visible: signalState !== InputSignal.None
    implicitWidth: label.implicitWidth + 12
    implicitHeight: 18
    radius: 4
    color: live ? Theme.successBg : lost ? Theme.dangerBg : Theme.warningBg
    border.color: live ? Theme.successBorder : lost ? Theme.dangerBorder : Theme.warningBorder
    Accessible.role: Accessible.StaticText
    Accessible.name: live ? qsTr("Sinal: recebendo")
        : portInUse ? qsTr("Sinal: porta em uso por outro programa")
        : addressMissing ? qsTr("Sinal: a rede de “Escutar em” não está ligada")
        : lost ? qsTr("Sinal: sem sinal") : qsTr("Sinal: conectando")

    Text {
        id: label
        anchors.centerIn: parent
        text: badge.live ? qsTr("● RECEBENDO")
            : badge.portInUse ? qsTr("● PORTA EM USO")
            : badge.addressMissing ? qsTr("● REDE AUSENTE")
            : badge.lost ? qsTr("● SEM SINAL") : qsTr("● CONECTANDO")
        color: badge.live ? Theme.success : badge.lost ? Theme.dangerText : Theme.warningText
        font.family: Theme.sans
        font.pixelSize: 10
        font.weight: Font.Bold
        font.letterSpacing: 0.5
    }
}
