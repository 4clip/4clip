import QtQuick

// Selos no canto de baixo da miniatura: arquivo faltando (o painel de propriedades tem o
// "Localizar…") e o sinal de um input Stream. Numa Lista ou em Slides ficam logo acima do
// contador "1/3" (SequenceControls).
Column {
    id: badges

    property int missingFiles: 0
    property int signalState: InputSignal.None

    spacing: 4

    Rectangle {
        visible: badges.missingFiles > 0
        implicitWidth: missingLabel.implicitWidth + 12
        implicitHeight: 18
        radius: 4
        color: Theme.warningBg
        border.color: Theme.warningBorder
        Accessible.role: Accessible.StaticText
        Accessible.name: missingLabel.text
        Text {
            id: missingLabel
            anchors.centerIn: parent
            text: badges.missingFiles === 1 ? qsTr("⚠ ARQUIVO FALTANDO")
                                            : qsTr("⚠ %1 ARQUIVOS FALTANDO").arg(badges.missingFiles)
            color: Theme.warningText
            font.family: Theme.sans
            font.pixelSize: 10
            font.weight: Font.Bold
            font.letterSpacing: 0.5
        }
    }

    InputSignalBadge {
        signalState: badges.signalState
    }
}
