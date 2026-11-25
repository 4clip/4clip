import QtQuick
import QtQuick.Layouts

import FourclipUi

// "Apagar a cópia local": desligado por padrão. Só apaga arquivos com o envio confirmado pela
// nuvem, depois de N dias (a regra fica no LocalCleanup, em C++).
ColumnLayout {
    id: field

    required property CloudSettingsController cloud
    readonly property bool on: cloud.settings.deleteLocal === true
    readonly property int days: cloud.settings.deleteLocalDays || 30

    spacing: 8

    TSwitchRow {
        Layout.fillWidth: true
        color: Theme.panel
        title: qsTr("Apagar a cópia do computador depois de enviada")
        info: qsTr("Só apaga arquivos que a nuvem confirmou por inteiro. Arquivos que falharam ou ainda não subiram nunca são apagados.")
        status: !field.on ? qsTr("Desligado: as gravações ficam no computador.")
              : field.days === 1 ? qsTr("Apaga 1 dia depois de confirmado o envio.")
                                 : qsTr("Apaga %1 dias depois de confirmado o envio.").arg(field.days)
        checked: field.on
        onToggled: on => field.cloud.update({ deleteLocal: on })
    }

    RowLayout {
        visible: field.on
        spacing: 8

        Text {
            text: qsTr("Apagar depois de")
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
        TTextField {
            id: daysInput
            Layout.preferredWidth: 80
            mono: true
            text: String(field.days)
            validator: IntValidator { bottom: 1; top: 3650 }
            Accessible.name: qsTr("Dias até apagar a cópia do computador")
            onEditingFinished: field.cloud.update({ deleteLocalDays: Number(text) })
            // "0" ou vazio não valem (e não disparam editingFinished): ao sair do campo, ele volta
            // ao valor que ficou valendo (depois do editingFinished, por isso o callLater).
            function showSaved() { text = Qt.binding(() => String(field.days)) }
            onActiveFocusChanged: if (!activeFocus) Qt.callLater(daysInput.showSaved)
        }
        Text {
            text: field.days === 1 ? qsTr("dia") : qsTr("dias")
            color: Theme.textSecondary
            font.family: Theme.sans
            font.pixelSize: 13
        }
    }
}
