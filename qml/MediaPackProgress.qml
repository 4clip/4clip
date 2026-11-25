import QtQuick
import QtQuick.Layouts

// Rodapé do Salvar preset enquanto as mídias são copiadas: progresso e cancelar. O .4clip só
// é gravado no fim; cancelar deixa o preset como estava.
RowLayout {
    id: progressRow

    spacing: 12

    Text {
        text: qsTr("Copiando mídias… %1%").arg(Math.round(App.mediaPack.progress * 100))
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 13
        font.weight: Font.DemiBold
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 6
        radius: 3
        color: Theme.switchOff
        Accessible.role: Accessible.ProgressBar
        Accessible.name: qsTr("Progresso da cópia das mídias")

        Rectangle {
            width: parent.width * App.mediaPack.progress
            height: parent.height
            radius: parent.radius
            color: Theme.accent
        }
    }

    TButton {
        text: qsTr("Cancelar cópia")
        onClicked: App.mediaPack.cancel()
    }
}
