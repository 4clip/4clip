pragma ComponentBehavior: Bound

import QtQuick

// Sub-linhas de um input no "+ Adicionar" da Programação: o que o plugin dono do input oferece
// (hinos da fila do Hinário), na ordem. Com 2 ou mais, primeiro "Todos os N, em ordem".
// A linha do input (no RundownAddMenu) continua acrescentando o input sem pedido.
Column {
    id: rows

    required property int inputId
    // Muda quando o menu abre: as ofertas são lidas de novo só então, não a cada repintura.
    property int revision: 0
    readonly property var offers: revision >= 0 ? App.rundown.cueOffers(inputId) : []
    readonly property int indent: 20

    component CueRow: Rectangle {
        id: cueRow

        property string label
        signal activated()

        height: 28
        radius: 6
        color: cueHover.hovered ? Theme.button : "transparent"
        Accessible.role: Accessible.Button

        HoverHandler { id: cueHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: cueRow.activated() }

        Text {
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            width: cueRow.width - 36
            text: cueRow.label
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 12
            elide: Text.ElideRight
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            visible: cueHover.hovered
            text: "+"
            color: Theme.accentText
            font.family: Theme.sans
            font.pixelSize: 15
        }
    }

    CueRow {
        id: allRow
        x: rows.indent
        width: rows.width - rows.indent
        visible: rows.offers.length >= 2
        label: qsTr("Todos os %1, em ordem").arg(rows.offers.length)
        Accessible.name: allRow.label
        onActivated: App.rundown.addAllCues(rows.inputId)
    }

    Repeater {
        model: rows.offers

        delegate: CueRow {
            id: offerRow

            required property var modelData

            x: rows.indent
            width: rows.width - rows.indent
            label: offerRow.modelData.label
            Accessible.name: qsTr("Pôr %1 na programação").arg(offerRow.modelData.label)
            onActivated: App.rundown.addCue(rows.inputId, offerRow.modelData.key)
        }
    }
}
