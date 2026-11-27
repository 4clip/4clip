import QtQuick
import QtQuick.Layouts

// Rodapé fixo do popover do canal. Canal novo: "Cancelar" e "Adicionar canal" (com o motivo
// quando desligado e o aviso de que entra mudo no ar). Edição: "Remover canal" e "Pronto".
// Remover pede confirmação aqui mesmo, sem diálogo no meio do culto.
ColumnLayout {
    id: footer

    property bool isNew: true
    property bool confirmingRemove: false
    property bool canAdd: false
    property string blockedReason: ""
    property string channelName
    property string routedLetters // "M, A"

    signal cancelRequested
    signal addRequested
    signal removeRequested
    signal removeConfirmed
    signal removeKept
    signal doneRequested

    spacing: 8

    Note {
        visible: footer.isNew && !footer.canAdd && footer.blockedReason.length > 0
        text: footer.blockedReason
    }
    Note {
        visible: footer.isNew && App.audioChannels.onAir
        text: qsTr("Entra no mixer mudo, para não estourar a transmissão. Tire o mudo quando estiver pronto.")
    }
    Note {
        visible: footer.confirmingRemove
        color: Theme.text
        text: footer.routedLetters.length > 0
              ? qsTr("Remover %1? O som dele sai da transmissão, da gravação e dos buses (%2).").arg(footer.channelName).arg(footer.routedLetters)
              : qsTr("Remover %1?").arg(footer.channelName)
    }
    Note {
        visible: footer.confirmingRemove && App.audioChannels.onAir
        color: Theme.warningText
        text: qsTr("A transmissão está no ar.")
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        FooterButton {
            visible: footer.isNew
            text: qsTr("Cancelar")
            onClicked: footer.cancelRequested()
        }
        FooterButton {
            visible: !footer.isNew && !footer.confirmingRemove
            text: qsTr("Remover canal")
            fill: "transparent"
            stroke: "transparent"
            ink: Theme.dangerText
            onClicked: footer.removeRequested()
        }
        FooterButton {
            visible: footer.confirmingRemove
            text: qsTr("Manter")
            onClicked: footer.removeKept()
        }
        Item { Layout.fillWidth: true }
        FooterButton {
            visible: footer.isNew
            enabled: footer.canAdd
            text: qsTr("Adicionar canal")
            fill: Theme.primary
            stroke: Theme.primary
            ink: Theme.textOnPrimary
            onClicked: footer.addRequested()
        }
        FooterButton {
            visible: !footer.isNew && !footer.confirmingRemove
            text: qsTr("Pronto")
            fill: Theme.primary
            stroke: Theme.primary
            ink: Theme.textOnPrimary
            onClicked: footer.doneRequested()
        }
        FooterButton {
            visible: footer.confirmingRemove
            text: qsTr("Remover")
            fill: Theme.dangerBg
            stroke: Theme.program
            ink: Theme.dangerText
            onClicked: footer.removeConfirmed()
        }
    }

    component Note: Text {
        Layout.fillWidth: true
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 11.5
        wrapMode: Text.WordWrap
    }
    component FooterButton: TButton {
        implicitHeight: 36
        textSize: 12
    }
}
